/* wincmds.c -- rm, cp, mkdir, mv commands */

#include <windows.h>
#include <stdio.h>

void WinError(char *s)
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

/*	fprintf(stderr, "%s: GetLastError() is %ld\n", s, GetLastError()); */
	fprintf(stderr, "%s: %s", s, lpMsgBuf);
	exit(-1);
}

/* rm [option] file file ... */
int cmd_remove(int argc, char **argv)
{
	int i;

	for (i = 1; i < argc; i++)
	{
		/* ignore non-existent files */
		if (GetFileAttributes(argv[i]) == 0xFFFFFFFF)
			continue;

		if (!DeleteFile(argv[i]))
			WinError(argv[0]);
	}

	return 0;
}

/* cp [option] source dest */
/* cp [option] source ... directory */
int cmd_copy(int argc, char **argv)
{
	if (!CopyFile(argv[1], argv[2], FALSE))
		WinError(argv[0]);

	return 0;
}

int cmd_makedir(int argc, char **argv)
{
	if (!CreateDirectory(argv[1], NULL))
		WinError(argv[0]);

	return 0;
}

int cmd_move(int argc, char **argv)
{
	if (!MoveFileEx(argv[1], argv[2],
		MOVEFILE_COPY_ALLOWED | MOVEFILE_REPLACE_EXISTING))
		WinError(argv[0]);

	return 0;
}

typedef struct
{
	char *name;
	int (*cmd)(int argc, char **argv);
	int minargs;
	char *argstr;
} t_cmd;

static t_cmd g_cmd[] = {
	{"rm", cmd_remove, 2, "file ..."},
	{"cp", cmd_copy, 3, "source dest"},
	{"mkdir", cmd_makedir, 2, "directory"},
	{"mv", cmd_move, 3, "source dest"},
	{NULL, NULL, -1, NULL}
};

int main(int argc, char **argv)
{
	int i;

	if (argc < 2)
	{
		printf("Usage: %s command ...\n", argv[0]);
		return 0;
	}

	for (i = 0; g_cmd[i].name; i++)
	{
		if (!strcmp(g_cmd[i].name, argv[1]))
		{
			if (argc - 1 < g_cmd[i].minargs)
			{
				fprintf(stderr, "Usage: %s %s\n", argv[1], g_cmd[i].argstr);
				return -1;
			}
			return (*g_cmd[i].cmd)(argc - 1, argv + 1);
		}
	}

	fprintf(stderr, "unknown command \"%s\"\n", argv[1]);

	return -1;
}

