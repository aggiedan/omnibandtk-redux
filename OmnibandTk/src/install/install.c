#include <windows.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include "unzip.h"
#include "install.h"

#define BUFSZ 8192

void mtime(char *file, uLong dosdate, tm_unz tmu_date)
{
	HANDLE hFile;
	FILETIME ftm, ftLocal, ftCreate, ftLastAcc, ftLastWrite;

	hFile = CreateFile(file, GENERIC_READ | GENERIC_WRITE,
		0, NULL, OPEN_EXISTING, 0, NULL);
	GetFileTime(hFile, &ftCreate, &ftLastAcc, &ftLastWrite);
	DosDateTimeToFileTime((WORD)(dosdate >> 16), (WORD)dosdate,
		&ftLocal);
	LocalFileTimeToFileTime(&ftLocal, &ftm);
	SetFileTime(hFile, &ftm, &ftLastAcc, &ftm);
	CloseHandle(hFile);
}

int install(char *zipfile, char *dir)
{
	unzFile uf;
	unz_global_info gi;
	unz_file_info fi;
	int i;
	int err;
	char *buf = 0;
	int curfile = 0;
	FILE *fp = 0;
	char text[256];

	log(0, "install \"%s\"", zipfile);

	sprintf(text, "Installing %s...", strrchr(zipfile, '\\') + 1);
	progress_set(PROGRESS_TITLE, 0, text);
	progress_set(PROGRESS_RATE, 0, "");

	/* Open the zip file */
	uf = unzOpen(zipfile);
	if (!uf)
	{
		log(0, "can't open %s for reading", zipfile);
		return -1;
	}

	/* Get info about the zip file */
	err = unzGetGlobalInfo(uf, &gi);
	if (err != UNZ_OK)
	{
		log(0, "unzGetGlobalInfo() failed");
		goto error;
	}

	progress_set(PROGRESS_CUR, 0, NULL);
	progress_set(PROGRESS_MAX, gi.number_entry, NULL);

	/* Create a buffer for reading/writing */
	buf = malloc(BUFSZ);
	if (!buf)
	{
		log(0, "malloc() failed");
		goto error;
	}

	/* Loop over each zip entry */
	for (i = 0; i < gi.number_entry; i++)
	{
		char path[MAX_PATH];
		char nameInZip[256];
		char ch;

		/* Get info about the current entry */
		err = unzGetCurrentFileInfo(uf, &fi, nameInZip, sizeof(nameInZip),
			NULL, 0, NULL, 0);
		if (err != UNZ_OK)
		{
			log(0, "unzGetCurrentFileInfo() failed");
			goto error;
		}

		progress_set(PROGRESS_TEXT, 0, nameInZip);

		/* Build the output file name */
		(void) fn_join(path, dir, nameInZip);

		/* Get the last character in the name */
		ch = nameInZip[strlen(nameInZip) - 1];

		/* This is a directory */
		if (ch == '/' || ch == '\\')
		{
			/* Create the directory */
			err = makedir(path);
			if (err < 0)
				goto error;
		}

		/* This is a file */
		else
		{
			char parent[MAX_PATH];
#if 0
			/* Never overwrite existing */
			if (!access(path, 0))
			{
				log(0, "can't write %s: it exists", path);
				goto error;
			}
#endif
			/* Open the current entry */
			err = unzOpenCurrentFile(uf);
			if (err != UNZ_OK)
			{
				log(0, "unzOpenCurrentFile() failed");
				goto error;
			}

			/* Remember current entry is open */
			curfile = 1;

			/* Strip off file */
			(void) fn_parent(parent, path);
			if (strcmp(parent, path))
			{
				/* Recursively create directory */
				err = makedir(parent);
				if (err < 0)
					goto error;
			}
			
			fp = fopen(path, "wb");
			if (!fp)
			{
				log(0, "can't open %s for writing", path);
				goto error;
			}
			log(0, "opened %s for writing", path);

			while (1)
			{
				int count = unzReadCurrentFile(uf, buf, BUFSZ);
				if (count < 0)
				{
					log(0, "unzReadCurrentFile() failed");
					goto error;
				}
				if (!count) break;
				if (fwrite(buf, 1, count, fp) != count)
				{
					log(0, "fwrite() failed");
					goto error;
				}
			}

			fclose(fp);
			fp = 0;

			/* Set the file modification time */
			mtime(path, fi.dosDate, fi.tmu_date);
		}

		progress_set(PROGRESS_CUR, i + 1, NULL);

		/* This is not the last entry */
		if (i < gi.number_entry - 1)
		{
			err = unzGoToNextFile(uf);
			if (err != UNZ_OK)
			{
				log(0, "unzGoToNextFile() failed");
				goto error;
			}
		}
	}

	if (fp)
		fclose(fp);
	if (curfile)
		unzCloseCurrentFile(uf);
	unzClose(uf);
	free(buf);
	return 0;

error:
	if (fp)
		fclose(fp);
	if (curfile)
		unzCloseCurrentFile(uf);
	if (uf)
		unzClose(uf);
	if (buf)
		free(buf);
	return -1;
}
