/*
 * Copyright 1993, 1995 Christopher Seiwald.
 *
 * This file is part of Jam - see jam.c for Copyright information.
 */

# include "jam.h"
# include "lists.h"
# include "execcmd.h"
# include <errno.h>

# ifdef USE_EXECNT

# define WIN32_LEAN_AND_MEAN
# include <windows.h> /* do the ugly deed */
# include <process.h>

/*
 * execwin.c - execute a shell command on Windows NT and Windows 95/98
 *
 * If $(JAMSHELL) is defined, uses that to formulate execvp()/spawnvp().
 * The default is:
 *
 *	/bin/sh -c %		[ on UNIX/AmigaOS ]
 *	cmd.exe /c %		[ on Windows NT ]
 *
 * Each word must be an individual element in a jam variable value.
 *
 * In $(JAMSHELL), % expands to the command string and ! expands to 
 * the slot number (starting at 1) for multiprocess (-j) invocations.
 * If $(JAMSHELL) doesn't include a %, it is tacked on as the last
 * argument.
 *
 * Don't just set JAMSHELL to /bin/sh or cmd.exe - it won't work!
 *
 * External routines:
 *	execcmd() - launch an async command execution
 * 	execwait() - wait and drive at most one execution completion
 *
 * Internal routines:
 *	onintr() - bump intr to note command interruption
 *
 * 04/08/94 (seiwald) - Coherent/386 support added.
 * 05/04/94 (seiwald) - async multiprocess interface
 * 01/22/95 (seiwald) - $(JAMSHELL) support
 * 06/02/97 (gsar)    - full async multiprocess support for Win32
 */

static int intr = 0;
static void (*istat) (int);

static struct {
	int pid; /* on win32, a real process handle */
	void (*func) (void *closure, int status);
	void *closure;
	char *tempfile;

} cmdtab[MAXJOBS] = {{0}};

/*
 * onintr() - bump intr to note command interruption
 */

void onintr(int disp)
{
	intr++;
#if defined(SPECIAL)
	if (globs.special)
	{
		printf("@jam interrupt\n");
	}
#endif /* SPECIAL */
	printf("...interrupted\n");
}

static int Launch(char *cmdLine)
{
	HANDLE hProc;
	PROCESS_INFORMATION ProcessInformation;
	STARTUPINFO StartupInfo;
	int status = 0;
	BOOL doMessage = FALSE;

	int len = strlen(cmdLine);
	while (isspace(cmdLine[len - 1]))
	{
		cmdLine[len] = '\0';
		len -= 1;
	}

	memset(&StartupInfo, 0, sizeof(StartupInfo));
	StartupInfo.cb = sizeof(StartupInfo);
	StartupInfo.dwFlags = STARTF_USESHOWWINDOW| STARTF_FORCEOFFFEEDBACK;
	StartupInfo.wShowWindow = SW_HIDE ;

	if (CreateProcess(NULL, cmdLine, NULL, NULL, FALSE, 0, NULL, NULL,
			&StartupInfo, &ProcessInformation))
	{
		hProc = ProcessInformation.hProcess;

		if ((WaitForSingleObject(hProc, INFINITE) != WAIT_FAILED) && !intr)
		{
			GetExitCodeProcess(hProc, (DWORD *) & status);
		}
		else if (!intr)
		{
			/* Wait failed */
			status = -1;

			doMessage = TRUE;
		}
		else
		{
			/* Interrupt */
			status = -1;
		}

		/* Don't trash virtual memory */
		WaitForInputIdle(hProc, 5000);

		CloseHandle(ProcessInformation.hThread);
		CloseHandle(hProc);
	}
	else
	{
		/* CreateProcess failed */
		status = -1;

		doMessage = TRUE;
	}

	if (doMessage)
	{
		LPVOID lpMsgBuf;

		FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER |
			FORMAT_MESSAGE_FROM_SYSTEM, NULL, GetLastError(),
			MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), /* Default language */
			(LPTSTR) & lpMsgBuf, 0, NULL);

		fprintf(stderr, "%s", lpMsgBuf);

		LocalFree(lpMsgBuf);
	}

	return status;
}

/*
 * execcmd() - launch an async command execution
 */

void execcmd(char *string, void (*func)(void *closure, int status),
	void *closure, LIST * shell)
{
	int slot;
	char *argv[MAXARGC + 1]; /* +1 for NULL */
	char *p;
	int result, rstat;

	/* Only 1 command at a time */
	slot = 0;

	if (!cmdtab[slot].tempfile)
	{
		char *tempdir;

		if (!(tempdir = getenv("TEMP")) && !(tempdir = getenv("TMP")))
			tempdir = "\\temp";

		cmdtab[slot].tempfile = malloc(strlen(tempdir) + 14);

		sprintf(cmdtab[slot].tempfile, "%s\\jamtmp%02d.bat", tempdir,
			slot);
	}

	/* Trim leading, ending white space */

	while (isspace(*string))
		++string;

	p = strchr(string, '\n');

	while (p && isspace(*p))
		++p;

	/* If multi line, or too long, or JAMSHELL is set, write to bat file. */
	/* Otherwise, exec directly. */
	/* Frankly, if it is a single long line I don't think the */
	/* command interpreter will do any better -- it will fail. */

	if (p && *p || strlen(string) > MAXLINE || shell)
	{
		FILE *f;

		/* Write command to bat file. */

		f = fopen(cmdtab[slot].tempfile, "w");
		fputs("@echo off\n", f);
		fputs(string, f);
		fclose(f);

		string = cmdtab[slot].tempfile;
	}

#if 0

	/* Forumulate argv */
	/* If shell was defined, be prepared for % and ! subs. */
	/* Otherwise, use stock /bin/sh (on unix) or cmd.exe (on NT). */

	if (shell)
	{
		int i;
		char jobno[4];
		int gotpercent = 0;

		sprintf(jobno, "%d", slot + 1);

		for (i = 0; shell && i < MAXARGC; i++, shell = list_next(shell))
		{
			switch (shell->string[0])
			{
				case '%':
					argv[i] = string;
					gotpercent++;
					break;
				case '!':
					argv[i] = jobno;
					break;
				default:
					argv[i] = shell->string;
			}
			if (DEBUG_EXECCMD)
				printf("argv[%d] = '%s'\n", i, argv[i]);
		}

		if (!gotpercent)
			argv[i++] = string;

		argv[i] = 0;
	}
	else
	{
		/* don't worry, this is ignored on Win95/98, see later.. */
		argv[0] = "cmd.exe";
		argv[1] = "/Q/C"; /* anything more is non-portable */
		argv[2] = string;
		argv[3] = 0;
	}

#endif

	/* Catch interrupts whenever commands are running. */
	istat = signal(SIGINT, onintr);

	/* Start the command */
	result = Launch(string);

	/* Restore interrupts */
	signal(SIGINT, istat);

	if (intr)
		rstat = EXEC_CMD_INTR;
	else if (result != 0)
		rstat = EXEC_CMD_FAIL;
	else
		rstat = EXEC_CMD_OK;

	func(closure, rstat);
}

/*
 * execwait() - wait and drive at most one execution completion
 */

int execwait()
{
	return 0;
}

# endif	/* USE_EXECNT */
