/*
 * execit -- Run a program, redirecting stderr to stdout.
 * Copyright (c) Tim Baker 2000
 *
 * I wrote this because there seems to be no way to do it in Tcl when
 * using "open" on a pipe. You can redirect stderr to a file, but not
 * to stdout.
 */

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

BOOL CALLBACK HandlerRoutine(DWORD dwCtrlType)
{
	puts("execit: HandlerRoutine"); fflush(stdout);
	return FALSE;
}

static int Launch(char **argv)
{
	HANDLE hProc;
	HANDLE hEvent;
	PROCESS_INFORMATION	pInfo;
	STARTUPINFO sInfo;
	int status = 0;
	BOOL doMessage = FALSE;
#if 0
DWORD dwMode;
HANDLE hCon;
#endif

	/* Join argv[] into single string */
	int len = 0;
	char *cmdLine, **s;
	s = argv;
	while (*s)
	{
		len += strlen(*s) + 1;
		s++;
	}
	cmdLine = malloc(len);
	cmdLine[0] = '\0';
	s = argv;
	while (*s)
	{
		strcat(cmdLine, *s);
		strcat(cmdLine, " ");
		s++;
	}
	cmdLine[len - 1] = '\0';

	memset(&sInfo, 0, sizeof(sInfo));
	sInfo.cb = sizeof(sInfo);
	sInfo.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
	sInfo.wShowWindow = SW_HIDE;

	/* Redirect stderr to stdout */
	sInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
	sInfo.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
	sInfo.hStdError = GetStdHandle(STD_OUTPUT_HANDLE);

#if 0
hCon = CreateFileA ("CONIN$", GENERIC_READ|GENERIC_WRITE,
   FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
   OPEN_EXISTING, 0, 0);
if (hCon && GetConsoleMode(hCon, &dwMode))
{
	fprintf(stdout, "dwMode is 0x%lx\n", dwMode);
}
#endif

	/*
	 * Another process can signal this event object, then Execit
	 * will send Ctrl+C to the child process.
	 */
	hEvent = CreateEvent(NULL, FALSE, FALSE, "EXECIT_EVENT");
	if (!hEvent)
		puts("CreateEvent() failed: interrupt disabled");

	if (CreateProcess(
		NULL,
		cmdLine,
		NULL,
		NULL,
		TRUE, /* Inherit handles */
		CREATE_NEW_PROCESS_GROUP, /* Needed for GenerateConsoleCtrlEvent() */
		NULL,
		NULL,
		&sInfo,
		&pInfo)
	   )
	{
		DWORD dwExitCode;

		hProc = pInfo.hProcess;

		if (hEvent)
		{
			DWORD dwEvent;
			HANDLE objects[2];
			int waiting = 1;

			objects[0] = hEvent;
			objects[1] = hProc;

			while (waiting)
			{
				dwEvent = WaitForMultipleObjects(2, objects, FALSE, INFINITE);
				switch (dwEvent)
				{
					/* EXECIT_EVENT was signalled */
					case WAIT_OBJECT_0 + 0:
#ifdef NOISE
						puts("execit: EXECIT_EVENT"); fflush(stdout);
#endif
						/*
						 * This process (us) is the root of the group.
						 * It does not receive the Ctrl+C event, only
						 * its children.
						 */
						if (!GenerateConsoleCtrlEvent(CTRL_C_EVENT,
							/* GetCurrentProcessId() */ pInfo.dwProcessId))
						{
							fprintf(stderr,
								"GenerateConsoleCtrlEvent() failed: "
								"GetLastError() is %ld\n", GetLastError());
							 fflush(stderr);
						}
						
						/* ResetEvent(hEvent); */
						break;
	
					/* Child process is finished */
					case WAIT_OBJECT_0 + 1:
#if 0
puts(">>> Child finished"); fflush(stdout);
#endif
						GetExitCodeProcess(hProc, &dwExitCode);
						status = (int) dwExitCode;
#ifdef NOISE
						printf("execit: status %d\n", status); fflush(stdout);
#endif
						waiting = 0;
						break;
	
					/* Other error */
					default:
						status = -1;
						doMessage = TRUE;
						waiting = 0;
						break;
				}
			}
		}
		else
		{
			if (WaitForSingleObject(hProc, INFINITE) != WAIT_FAILED)
			{
				GetExitCodeProcess(hProc, &dwExitCode);
				status = (int) dwExitCode;
			}
			else
			{
				/* Wait failed */
				status = -1;
	
				doMessage = TRUE;
			}
		}

		/* Don't trash virtual memory */
		WaitForInputIdle(hProc, 5000);

		CloseHandle(pInfo.hThread);
		CloseHandle(hProc);
		if (hEvent)
			CloseHandle(hEvent);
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

		FormatMessage( 
		    FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
		    NULL,
		    GetLastError(),
		    MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), /* Default language */
		    (LPTSTR) &lpMsgBuf,
		    0,
		    NULL 
		);

		fprintf(stderr, "execit: error running `%s': %s",
			argv[0], (char *) lpMsgBuf);

		LocalFree(lpMsgBuf);
	}

	return status;
}

int main(int argc, char **argv)
{
	char *argV[64];
	int i;

	if (argc == 1)
	{
		fprintf(stderr, "Usage: %s name arg0 arg1 ... argN\n", argv[0]);
		return 0;
	}

	/* Debug */
	/* SetConsoleCtrlHandler(NULL, TRUE); */
	if (!SetConsoleCtrlHandler(HandlerRoutine, TRUE))
	{
		fprintf(stderr, "execit: SetConsoleCtrlHandler failed\n");
		return -1;
	}

	/* Get a copy of the arguments list. */
	for (i = 0; i < argc - 1; i++)
	{
		argV[i] = argv[i + 1];
	}

	/* Terminate */
	argV[i] = NULL;

	return Launch(argV);
}
