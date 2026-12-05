#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

BOOL CALLBACK HandlerRoutine(DWORD dwCtrlType)
{
	puts("execit-start: HandlerRoutine"); fflush(stdout);
	return FALSE;
}

static int Launch(char **argv)
{
	HANDLE hProc;
	PROCESS_INFORMATION	pInfo;
	STARTUPINFO sInfo;
	int status = 0;
	BOOL doMessage = FALSE;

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
	sInfo.dwFlags = STARTF_USESHOWWINDOW;
	sInfo.wShowWindow = SW_HIDE;

	if (CreateProcess(
		NULL,
		cmdLine,
		NULL,
		NULL,
		FALSE,
		0,
		NULL,
		NULL,
		&sInfo,
		&pInfo)
	   )
	{
		DWORD dwExitCode;

		hProc = pInfo.hProcess;

		if (WaitForSingleObject(hProc, INFINITE) != WAIT_FAILED)
		{
			GetExitCodeProcess(hProc, &dwExitCode);
			status = (int) dwExitCode;
#ifdef NOISE
			printf("execit-start: status %d\n", status); fflush(stdout);
#endif
		}
		else
		{
			/* Wait failed */
			status = -1;

			doMessage = TRUE;
		}

		/* Don't trash virtual memory */
		WaitForInputIdle(hProc, 5000);

		CloseHandle(pInfo.hThread);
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

		FormatMessage( 
		    FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
		    NULL,
		    GetLastError(),
		    MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), /* Default language */
		    (LPTSTR) &lpMsgBuf,
		    0,
		    NULL 
		);

		fprintf(stderr, "%s", (char *) lpMsgBuf);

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
		fprintf(stderr, "execit-start: SetConsoleCtrlHandler failed\n");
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
