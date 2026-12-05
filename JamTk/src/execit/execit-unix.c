/*
 * execit -- Run a program, redirecting stderr to stdout.
 * Copyright (c) Tim Baker 2000
 *
 * I wrote this because there seems to be no way to do it in Tcl when
 * using "open" on a pipe. You can redirect stderr to a file, but not
 * to stdout.
 */

#include <stdio.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	char *argV[64];
	int i;

	if (argc == 1)
	{
		fprintf(stderr, "Usage: %s name arg0 arg1 ... argN\n", argv[0]);
		return 0;
	}

	/* Get a copy of the arguments list. */
	for (i = 0; i < argc - 1; i++)
	{
		argV[i] = argv[i + 1];
	}

	/* Terminate */
	argV[i] = NULL;

	/*
	 * The whole point: redirect stderr to write to stdout.
	 */
	dup2(STDOUT_FILENO, STDERR_FILENO);

	/* Overlay the process */
	return execvp(argv[1], argV);
}
