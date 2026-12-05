/* lccwrap.c -- Wrapper for lcclib, lrc, lcclnk, implib */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <direct.h>
#include <process.h>

int dryRun = 0;
int noise = 1;

char *stralloc(char *str)
{
	char *s = malloc(strlen(str) + 1);
	return strcpy(s, str);
}

char *strnalloc(char *str, int n)
{
	char *s = malloc(n + 1);
	strncpy(s, str, n);
	s[n] = '\0';
	return s;
}

static void split(char **dir, char **file, char *path)
{
	char *p;

	p = strrchr(path, '\\');
	if (p)
	{
		(*dir) = strnalloc(path, p - path);
		(*file) = stralloc(p + 1);
	}
	else
	{
		(*dir) = stralloc("");
		(*file) = stralloc(path);
	}
}

static char *join(char *path, char *dir, char *file)
{
	if (dir[0] != '\0' && file[0] != '\0')
		sprintf(path, "%s\\%s", dir, file);
	else if (dir[0] != '\0')
		strcpy(path, dir);
	else
		strcpy(path, file);
	return path;
}

static void setSuffix(char *file, char *suffix)
{
	char *p;

	p = strrchr(file, '.');
	if (!p)
	{
		p = file + strlen(file);
	}
	strcpy(p, suffix);
}

static int rmfile(char *file)
{
	if (noise) printf("  remove %s\n", file);
	if (!dryRun) remove(file);
	return 0; /* FIXME */
}

static int movefile(char *from, char *to)
{
	struct stat statBuf;

	if (!stat(to, &statBuf))
	{
		rmfile(to);
	}

	if (noise) printf("  move %s -> %s\n", from, to);
	if (dryRun) return 0;

	return rename(from, to);
}

static int changedir(char *dir)
{
	if (noise) printf("  cd %s\n", dir);
	return chdir(dir);
}

/*
 * implib file.lib file.dll
 */
int wrap_implib(int argc, char **argv)
{
	int i, argsc = 0;
	char *dir = NULL, *file = NULL;
	char *args[3];
	char path[1024];
	char lib[128], *cwd;

	cwd = getcwd(NULL, 1024);
	if (noise) printf("cwd is \"%s\"\n", cwd);

	/* Set directory to dll parent */
	split(&dir, &file, argv[2]);
	if (dir[0]) changedir(dir);

	/* implib */
	args[argsc++] = argv[0];

	/* file.dll */
	args[argsc++] = file;

	/* Terminate */
	args[argsc] = NULL;

	if (noise)
	{
		for (i = 0; i < argsc; i++)
		{
			printf("%s ", args[i]);
		}
		printf("\n");
	}

	/* exec implib */
	fflush(stdout);
	if (!dryRun && spawnvp(P_WAIT, args[0], args))
		return -1;

	if (dir[0]) changedir(cwd);

	/* file.dll -> file.lib */
	strcpy(lib, file);
	setSuffix(lib, ".lib");
	join(path, dir, lib);

	if (movefile(path, argv[1]))
	{
		fprintf(stderr, "error rename %s to %s\n", path, argv[1]);
		return -1;
	}

	return 0;
}

/*
 * lcclib library object object ...
 */
int wrap_lcclib(int argc, char **argv)
{
	char *cwd, buf[1024];
	char *lib[2], *libcur[2]; /* dir, name */
	char libpath[1024];
	char *dir[256], *file[256];
	char *obj[256];
	char *args[256];
	int i, j, d, n, pass;
	
	cwd = getcwd(NULL, 1024);
	if (noise) printf("cwd is \"%s\"\n", cwd);

	/* Where the library should end up */
	split(&lib[0], &lib[1], argv[1]);
	if (noise) printf("library is \"%s\" \"%s\"\n", lib[0], lib[1]);
	libcur[0] = lib[0];
	libcur[1] = lib[1];
	strcpy(libpath, argv[1]);
	
	for (i = 2; i < argc; i++)
	{
		split(&dir[i-2], &file[i-2], argv[i]);
		if (noise) printf("object %d is \"%s\" \"%s\"\n", i - 2, dir[i - 2], file[i - 2]);
	}

	i = 0;
	pass = 1;
	while (i < argc - 2)
	{
		d = i;
		n = 0;

		/* Collect all .obj with same directory */
		while ((i < argc - 2) && !strcmp(dir[d], dir[i]))
		{
			obj[n++] = file[i++];
		}

		if (noise) printf("pass %d:\n", pass);

		if (changedir(cwd))
		{
			fprintf(stderr, "error chdir %s\n", cwd);
			return -1;
		}

		/* If .obj dir != .lib dir */
		if (strcmp(dir[d], libcur[0]))
		{
			struct stat statBuf;
			char newpath[1024];

			libcur[0] = dir[d];
			join(newpath, libcur[0], libcur[1]);

			/* If .lib exists */
			if (!stat(libpath, &statBuf))
			{
				/* Move .lib to .obj dir */
				if (movefile(libpath, newpath))
				{
					fprintf(stderr, "error rename %s\n", libpath);
					return -1;
				}
			}
			strcpy(libpath, newpath);
		}

		if (libcur[0][0] != '\0')
		{
			if (changedir(libcur[0]))
			{
				fprintf(stderr, "error chdir %s\n", libcur[0]);
				return -1;
			}
		}

		args[0] = argv[0];
		sprintf(buf, "/out:%s", libcur[1]);
		args[1] = buf; /* Careful! */

		if (noise) printf("  lcclib /out:%s ", libcur[1]);
		for (j = 0; j < n; j++)
		{
			if (noise) printf("%s ", obj[j]);
			args[j + 2] = obj[j];
		}
		args[j + 2] = NULL;
		if (noise) puts("");

		fflush(stdout);
		if (!dryRun && spawnvp(P_WAIT, args[0], args))
			return -1;

		pass++;
	}

	if (noise) printf("final:\n");

	if (strcmp(libcur[0], lib[0]))
	{
		if (changedir(cwd))
		{
			fprintf(stderr, "error chdir %s\n", libpath);
			return -1;
		}

		/* Move .lib to original location */
		if (movefile(libpath, join(buf, lib[0], lib[1])))
		{
			fprintf(stderr, "error rename %s\n", libpath);
			return -1;
		}
	}

	return 0;
}

/*
 * lcclnk args
 *
 * lccwrap lcclnk -dll -o <dir1>foo.dll -outlib <dir2>foo.dll.lib -outexp <dir3>foo.dll.exp
 * 	foo.dll ==> <dir1>foo.dll
 * 	foo.lib ==> <dir2>foo.dll.lib
 * 	foo.exe ==> <dir3>foo.dll.exp
 * 
 * if -outlib not given, move foo.lib to <dir1>
 * if -outexp not given, move foo.exp to <dir1>
 */
int wrap_lcclnk(int argc, char **argv)
{
	int i;
	int is_dll = 0;
	char *out, *dir = NULL, *file = NULL;
	char *exp = NULL, *dirExp = NULL, *fileExp = NULL, lnkExp[128];
	char *lib = NULL, *dirLib = NULL, *fileLib = NULL, lnkLib[128];
	int killExp = 0, killLib = 0;
	char *args[256], **argp;
	char buf[1024];

	for (i = 1; i < argc; i++)
	{
		if (!strcmp(argv[i], "-dll"))
			is_dll = 1;

		else if (!strcmp(argv[i], "-o"))
		{
			out = argv[i + 1];
			split(&dir, &file, out);
		}

		else if (!strcmp(argv[i], "-outexp"))
		{
			exp = argv[i + 1];
			split(&dirExp, &fileExp, exp);
		}

		else if (!strcmp(argv[i], "-outlib"))
		{
			lib = argv[i + 1];
			split(&dirLib, &fileLib, lib);
		}

		else if (!strcmp(argv[i], "-noexp"))
			killExp = 1;

		else if (!strcmp(argv[i], "-nolib"))
			killLib = 1;
	}

	argp = args;

	if (!is_dll)
	{
		for (i = 1; i < argc; i++)
		{
			*argp++ = argv[i];
		}
		*argp++ = NULL;

		fflush(stdout);
		if (dryRun) return 0;
		return spawnvp(P_WAIT, args[0], args);
	}

	*argp++ = argv[0];
	
	for (i = 1; i < argc; i++)
	{
		if (!strcmp(argv[i], "-o"))
		{
			*argp++ = "-o";
			*argp++ = file;
			i++;
			continue;
		}

		if (!strcmp(argv[i], "-outexp"))
		{
			i++;
			continue;
		}

		if (!strcmp(argv[i], "-outlib"))
		{
			i++;
			continue;
		}

		*argp++ = argv[i];
	}

	*argp++ = NULL;

	for (i = 0; args[i]; i++)
	{
		printf("%s ", args[i]);
	}
	printf("\n");

	/* Interesting. Without this, stderr from spawned process appears
	 * *before* previous stdout msgs */
	fflush(stdout);
	if (!dryRun && spawnvp(P_WAIT, args[0], args))
		return -1;

	/* Move foo.dll to <dir>foo.dll */
	/* Note: We never rename a DLL (unless a .def is given?) */
	if (dir[0])
	{
		if (movefile(file, out))
		{
			fprintf(stderr, "error rename %s to %s\n", file, out);
			return -1;
		}
	}

	/* foo.dll -> foo.exp */
	strcpy(lnkExp, file);
	setSuffix(lnkExp, ".exp");

	/* -outexp specified */
	if (exp)
	{
		if (dirExp[0] || strcmp(lnkExp, exp))
		{
			if (movefile(lnkExp, exp))
			{
				fprintf(stderr, "error rename %s to %s\n", lnkExp, exp);
				return -1;
			}
		}
	}

	/* -noexp */
	else if (killExp)
	{
		rmfile(lnkExp);
	}
	else if (dir[0])
	{
		join(buf, dir, lnkExp);
		if (movefile(lnkExp, buf))
		{
			fprintf(stderr, "error rename %s to %s\n", lnkExp, buf);
			return -1;
		}
	}

	/* foo.dll -> foo.lib */
	strcpy(lnkLib, file);
	setSuffix(lnkLib, ".lib");

	/* -outlib specified */
	if (lib)
	{
		if (dirLib[0] || strcmp(lnkLib, lib))
		{
			if (movefile(lnkLib, lib))
			{
				fprintf(stderr, "error rename %s to %s\n", lnkLib, lib);
				return -1;
			}
		}
	}

	/* -nolib */
	else if (killLib)
	{
		rmfile(lnkLib);
	}
	else if (dir[0])
	{
		join(buf, dir, lnkLib);
		if (movefile(lnkLib, buf))
		{
			fprintf(stderr, "error rename %s to %s\n", lnkLib, buf);
			return -1;
		}
	}

	return 0;
}

/*
 * lrc ?options? file.rc
 */
int wrap_lrc(int argc, char **argv)
{
	int i, argsc = 0;
	char *dir = NULL, *file = NULL;
	char *out = NULL;
	char *args[64];
	char buf[128];

	args[argsc++] = argv[0];

	for (i = 1; i < argc - 1; i++)
	{
		/* An option */
		if (argv[i][0] == '-')
		{
			/* -o is output pathname */
			if (argv[i][1] == 'o')
			{
				out = argv[i + 1];
				split(&dir, &file, out);
				(void) sprintf(buf, "-o%s", file);
				args[argsc++] = stralloc(buf);
				i++;
				continue;
			}
		}

		args[argsc++] = argv[i];
	}

	/* file.rc */
	args[argsc++] = argv[i];

	/* Terminate */
	args[argsc] = NULL;

	if (noise)
	{
		for (i = 0; i < argsc; i++)
		{
			printf("%s ", args[i]);
		}
		printf("\n");
	}

	/* exec lrc */
	fflush(stdout);
	if (!dryRun && spawnvp(P_WAIT, args[0], args))
		return -1;

	/* Output directory was given, not current dir */
	if ((dir != NULL) && dir[0])
	{
		if (movefile(file, out))
		{
			fprintf(stderr, "error rename %s to %s\n", file, out);
			return -1;
		}
	}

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
	{"implib", wrap_implib, 2, "file.lib file.dll"},
	{"lcclib", wrap_lcclib, 3, "file.lib file1.obj file2.obj ..."},
	{"lcclnk", wrap_lcclnk, 2, "?options? files"},
	{"lrc", wrap_lrc, 2, "?options? file.rc"},
	{NULL, NULL, -1, NULL}
};

int main(int argc, char **argv)
{
	int i;

	if (argc == 1)
	{
		printf("Usage: lccwrap prog args\n");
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
