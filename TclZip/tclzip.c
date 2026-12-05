/*
 * This is a Tcl package. It provides an interpreter with the "zip"
 * command. Syntax:
 *		zip zipCmd
 *
 * The zipCmd argument is the name of a new Tcl command that will
 * be created. ZipCmd can be called with various options to manipulate
 * an in-memory zip file manager (ZFM).
 * Syntax:
 *
 *	zipCmd add diskFile ?zipName?
 *		Creates a new entry in the ZFM. If zipName is given, it is the
 *		name to call diskFile in the archive. Otherwise zipName is the
 *		same as diskFile.
 *
 *	zipCmd extract zipName ?diskFile?
 *		Extracts an entry from an existing disk archive to the specified
 *		file, or to the same file as "zipName". DOES NOT CREATE DIRECTORIES.
 *		The zipName entry must have been added by "zipCmd read", not by
 *		"zipCmd add".
 *
 *	zipCmd glob ?pattern?
 *		Returns a Tcl list of names of entries matching pattern.
 *
 *	zipCmd read archive
 *		Read a disk archive for entries, and adds the entries to
 *		the ZFM list of entries.
 *
 *	zipCmd write archive ?script?
 *		Creates a new zip archive from the ZFM entries. If script is
 *		given, it is evaluated before each file is written to the
 *		new archive.
 */

#ifdef WIN32
#include <windows.h>
#endif
#ifdef unix
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <utime.h>
#define MAXFILENAME 256
#endif
#include <tcl.h>
#include "zip.h"
#include "unzip.h"

#ifdef USE_DBWIN
#include "dbwin.h"
#endif /* USE_DBWIN */

DLLEXPORT int Zip_Init(Tcl_Interp *interp);

/*
 * The "zipCmd read $archive1" command will read entries from a zip archive.
 * When "zipCmd write $archive2" is called, entries are unzipped from
 * archive1 and written into archive2, possibly under a different name.
 */
#define ALLOW_ARCHIVE

#if 0

set zipId [zip create]
set myDiskFile [file join C:/ Programming TclZip target tclzip.dll]
set myZipFile [file join TclZip bin tclzip.dll]
zip add $zipId myDiskFile myZipFile
zip write $zipId [file join C: Programming TclZip distrib tclzip-1.0.zip]


zip $zipCmd
	-- create an in-memory zip archive (IZA)
zipCmd add $diskFile ?$archiveFile?
	-- add a disk file to an IZA
zipCmd forget ?$archiveFile?
	-- delete info about an archive file from IZA, or all the archive files
zipCmd write $zipFile
	-- write IZA to a zip archive on disk (ie, create a new zip file)

zipCmd read $zipFile
	-- read contents of a disk zip archive into an IZA

zipCmd glob ?$pattern?
	-- get a list of archive files matching a pattern

#endif /* 0 */

/*
 * Foreward declarations.
 */
typedef struct ZipEntry ZipEntry;
typedef struct ZipManager ZipManager;

/*
 * Zip entry. There is a list of these in each zip manager.
 */
struct ZipEntry {
#ifdef ALLOW_ARCHIVE
	const char *archive; /* The archive to get diskFile from, or NULL */
#endif /* ALLOW_ARCHIVE */
	const char *diskFile; /* The real disk file */
	const char *zipName; /* The name to call diskFile in the zip archive */
	ZipManager *managerPtr; /* Owner */
	ZipEntry *nextPtr; /* Linked list */
};

/*
 * Zip manager.
 */
struct ZipManager {
	Tcl_Interp *interp;
	int count; /* Number of entries */
	ZipEntry *entry; /* Linked list of entries */
};

const char *string_make(const char *str)
{
	int len = 0;
	const char *t = str;
	char *s, *res;

	if (!str) return (str);
	while (str[len++]) ;
	s = res = (char *) Tcl_Alloc(len);
	while ((*s++ = *t++) != '\0') ;
	return (res);
}

void string_free(const char *str)
{
	if (str) Tcl_Free((char *) str);
}

static void ZipFreeEntry(ZipEntry *entryPtr)
{
#ifdef ALLOW_ARCHIVE
	string_free(entryPtr->archive);
#endif /* ALLOW_ARCHIVE */
	string_free(entryPtr->diskFile);
	string_free(entryPtr->zipName);
	Tcl_Free((char *) entryPtr);
}

static int ZipAddEntry(ZipManager *managerPtr, ZipEntry *entryPtr)
{
	Tcl_Interp *interp = managerPtr->interp;
	ZipEntry *workPtr = managerPtr->entry;

	if (!workPtr)
	{
		managerPtr->entry = entryPtr;
	}
	else
	{
		while (workPtr)
		{
			if (!strcmp(workPtr->zipName, entryPtr->zipName))
			{
				Tcl_Obj *resultPtr = Tcl_GetObjResult(interp);
				Tcl_AppendStringsToObj(resultPtr, "file \"",
					entryPtr->zipName, "\" exists in archive", NULL);
				return TCL_ERROR;
			}
			if (!workPtr->nextPtr) break;
			workPtr = workPtr->nextPtr;
		}
		workPtr->nextPtr = entryPtr;
	}

	managerPtr->count++;

#ifdef USE_DBWIN
	dbwin("added entry #%d \"%s\"\n", managerPtr->count, entryPtr->zipName);
#endif /* USE_DBWIN */

	return TCL_OK;
}

static int ZipForgetEntry(ZipManager *managerPtr, ZipEntry *entryPtr)
{
	ZipEntry *workPtr = managerPtr->entry;

	if (workPtr == entryPtr)
	{
		managerPtr->entry = entryPtr->nextPtr;
	}
	else
	{
		while (workPtr->nextPtr != entryPtr)
			workPtr = workPtr->nextPtr;
		workPtr->nextPtr = entryPtr->nextPtr;
	}

	ZipFreeEntry(entryPtr);
	managerPtr->count--;

	return TCL_OK;
}

#ifdef WIN32

static void change_file_date(filename,dosdate,tmu_date)
	const char *filename;
	uLong dosdate;
	tm_unz tmu_date;
{
  HANDLE hFile;
  FILETIME ftm, ftLocal, ftCreate, ftLastAcc, ftLastWrite;

  hFile = CreateFile(filename, GENERIC_READ | GENERIC_WRITE,
                      0, NULL, OPEN_EXISTING, 0, NULL);
  GetFileTime(hFile, &ftCreate, &ftLastAcc, &ftLastWrite);
  DosDateTimeToFileTime((WORD)(dosdate>>16), (WORD)dosdate, &ftLocal);
  LocalFileTimeToFileTime(&ftLocal, &ftm);
  SetFileTime(hFile, &ftm, &ftLastAcc, &ftm);
  CloseHandle(hFile);
}

static int filetime(char *f, tm_zip *tmzip, unsigned long *dt)
{
	int result = TCL_ERROR;
	FILETIME ftLocal;
	HANDLE hFind;
	WIN32_FIND_DATA ff32;

	hFind = FindFirstFile(f, &ff32);
	if (hFind != INVALID_HANDLE_VALUE)
	{
		FileTimeToLocalFileTime(&(ff32.ftLastWriteTime), &ftLocal);
		FileTimeToDosDateTime(&ftLocal,((LPWORD)dt)+1, ((LPWORD)dt)+0);
		FindClose(hFind);
		result = TCL_OK;
	}

	return result;
}

#endif /* WIN32 */

#ifdef unix

/* change_file_date : change the date/time of a file
    filename : the filename of the file where date/time must be modified
    dosdate : the new date at the MSDos format (4 bytes)
    tmu_date : the SAME new date at the tm_unz format */
void change_file_date(filename,dosdate,tmu_date)
	const char *filename;
	uLong dosdate;
	tm_unz tmu_date;
{
  struct utimbuf ut;
  struct tm newdate;
  newdate.tm_sec = tmu_date.tm_sec;
  newdate.tm_min=tmu_date.tm_min;
  newdate.tm_hour=tmu_date.tm_hour;
  newdate.tm_mday=tmu_date.tm_mday;
  newdate.tm_mon=tmu_date.tm_mon;
  if (tmu_date.tm_year > 1900)
      newdate.tm_year=tmu_date.tm_year - 1900;
  else
      newdate.tm_year=tmu_date.tm_year ;
  newdate.tm_isdst=-1;

  ut.actime=ut.modtime=mktime(&newdate);
  utime(filename,&ut);
}

uLong filetime(f, tmzip, dt)
    char *f;                /* name of file to get info on */
    tm_zip *tmzip;             /* return value: access, modific. and creation times */
    uLong *dt;             /* dostime */
{
  int ret=0;
  struct stat s;        /* results of stat() */
  struct tm* filedate;
  time_t tm_t=0;
  
  if (strcmp(f,"-")!=0)
  {
    char name[MAXFILENAME];
    int len = strlen(f);
    strcpy(name, f);
    if (name[len - 1] == '/')
      name[len - 1] = '\0';
    /* not all systems allow stat'ing a file with / appended */
    if (stat(name,&s)==0)
    {
      tm_t = s.st_mtime;
      ret = 1;
    }
  }
  filedate = localtime(&tm_t);

  tmzip->tm_sec  = filedate->tm_sec;
  tmzip->tm_min  = filedate->tm_min;
  tmzip->tm_hour = filedate->tm_hour;
  tmzip->tm_mday = filedate->tm_mday;
  tmzip->tm_mon  = filedate->tm_mon ;
  tmzip->tm_year = filedate->tm_year;

  return ret;
}

#endif /* unix */

static int ZipWriteEntry(zipFile zipFileRef, ZipEntry *entryPtr)
{
	Tcl_Interp *interp = entryPtr->managerPtr->interp;
	FILE *fin;
	int size_read;
	zip_fileinfo zi;
	int err, result = TCL_OK;
    int size_buf;
    char *buf;

#ifdef USE_DBWIN
	dbwin("ZipWriteEntry: diskFile=\"%s\" zipName=\"%s\"\n",
		entryPtr->diskFile, entryPtr->zipName);
#endif /* USE_DBWIN */

	size_buf = 16384;
	buf = Tcl_Alloc(size_buf);
	if (buf == NULL)
		return TCL_ERROR;

	zi.tmz_date.tm_sec = zi.tmz_date.tm_min = zi.tmz_date.tm_hour = 
	zi.tmz_date.tm_mday = zi.tmz_date.tm_min = zi.tmz_date.tm_year = 0;
	zi.dosDate = 0;
	zi.internal_fa = 0;
	zi.external_fa = 0;
	filetime((char *) entryPtr->diskFile, &zi.tmz_date, &zi.dosDate);
#ifdef USE_DBWIN
	dbwin("ZipWriteEntry: filetime okay\n");
#endif /* USE_DBWIN */

	err = zipOpenNewFileInZip(zipFileRef, entryPtr->zipName, &zi,
		NULL, 0, NULL, 0, NULL /* comment*/,
		Z_DEFLATED, Z_DEFAULT_COMPRESSION);

	if (err != ZIP_OK)
	{
		Tcl_Free(buf);
		Tcl_SetStringObj(Tcl_GetObjResult(interp),
			"error opening file in zipfile", -1);
		return TCL_ERROR;
	}

	fin = fopen(entryPtr->diskFile, "rb");
	if (fin == NULL)
	{
		Tcl_Free(buf);
		Tcl_SetStringObj(Tcl_GetObjResult(interp),
			"error opening file for reading", -1);
		return TCL_ERROR;
	}
#ifdef USE_DBWIN
	dbwin("ZipWriteEntry: fopen() okay\n");
#endif /* USE_DBWIN */

	do
	{
		err = ZIP_OK;
		size_read = fread(buf, 1, size_buf, fin);
#ifdef USE_DBWIN
		dbwin("ZipWriteEntry: read %d bytes\n", size_read);
#endif /* USE_DBWIN */
		if (size_read < size_buf)
		{
			if (feof(fin) == 0)
			{
				Tcl_SetStringObj(Tcl_GetObjResult(interp),
					"error reading file", -1);
				err = ZIP_ERRNO;
			}
		}
#ifdef USE_DBWIN
dbwin("ZipWriteEntry: size_read is now %d bytes\n", size_read);
#endif /* USE_DBWIN */
		if ((err == ZIP_OK) && (size_read > 0))
		{
			err = zipWriteInFileInZip(zipFileRef, buf, size_read);
			if (err < 0)
			{
				Tcl_SetStringObj(Tcl_GetObjResult(interp),
					"error writing file", -1);
			}
		}
#ifdef USE_DBWIN
		dbwin("ZipWriteEntry: size_read is %d bytes, err is %d\n", size_read, err);
#endif /* USE_DBWIN */
	}
	while ((err == ZIP_OK) && (size_read > 0));
	
#ifdef USE_DBWIN
	dbwin("ZipWriteEntry: after while, err=%d size_read=%d\n", err, size_read);
#endif /* USE_DBWIN */

	Tcl_Free(buf);

	fclose(fin);

	if (err < 0)
		result = TCL_ERROR;
	else
	{                    
		err = zipCloseFileInZip(zipFileRef);
		if (err != ZIP_OK)
		{
			Tcl_SetStringObj(Tcl_GetObjResult(interp),
				"error closing file", -1);
			result = TCL_ERROR;
		}
	}

	return result;
}

/*
 * zipCmd add diskFile ?zipName?
 */
static int ZipAdd_ObjCmd(ClientData clientData, Tcl_Interp *interp,
	int objc, Tcl_Obj *CONST objv[])
{
	ZipManager *managerPtr = (ZipManager *) clientData;
	char *diskFile, *zipName = NULL;
	ZipEntry *entryPtr;
	
	if ((objc < 3) || (objc > 4))
	{
		Tcl_WrongNumArgs(interp, 2, objv, "diskFile ?zipName?");
		return TCL_ERROR;
	}

	diskFile = Tcl_GetStringFromObj(objv[2], NULL);
	if (objc == 4)
		zipName = Tcl_GetStringFromObj(objv[3], NULL);
	else
		zipName = diskFile;

	entryPtr = (ZipEntry *) Tcl_Alloc(sizeof(ZipEntry));
	entryPtr->managerPtr = managerPtr;
#ifdef ALLOW_ARCHIVE
	entryPtr->archive = NULL;
#endif /* ALLOW_ARCHIVE */
	entryPtr->diskFile = string_make(diskFile);
	entryPtr->zipName = string_make(zipName);
	entryPtr->nextPtr = NULL;

	if (ZipAddEntry(managerPtr, entryPtr) != TCL_OK)
	{
		ZipFreeEntry(entryPtr);
		return TCL_ERROR;
	}

	return TCL_OK;
}

/*
 * zipCmd glob ?pattern?
 */
static int ZipGlob_ObjCmd(ClientData clientData, Tcl_Interp *interp,
	int objc, Tcl_Obj *CONST objv[])
{
	ZipManager *managerPtr = (ZipManager *) clientData;
	ZipEntry *entryPtr = managerPtr->entry;
	Tcl_Obj *listObjPtr;

	listObjPtr = Tcl_NewListObj(0, NULL);
	while (entryPtr)
	{
		Tcl_ListObjAppendElement(interp, listObjPtr,
			Tcl_NewStringObj((char *) entryPtr->zipName, -1));
		entryPtr = entryPtr->nextPtr;
	}
	Tcl_SetObjResult(interp, listObjPtr);

	return TCL_OK;
}

/*
 * zipCmd read archive
 */
static int ZipRead_ObjCmd(ClientData clientData, Tcl_Interp *interp,
	int objc, Tcl_Obj *CONST objv[])
{
	ZipManager *managerPtr = (ZipManager *) clientData;
	ZipEntry *entryPtr;
	char *archive;
	int i, result = TCL_OK;
	unzFile unzipFileRef;
	unz_global_info archiveInfo;
	char filename_inzip[256];
	unz_file_info file_info;

	if (objc != 3)
	{
		Tcl_WrongNumArgs(interp, 2, objv, "archive");
		return TCL_ERROR;
	}

	/* Name of archive to read */
	archive = Tcl_GetStringFromObj(objv[2], NULL);

	/* Open the archive */
	unzipFileRef = unzOpen(archive);
	if (unzipFileRef == NULL)
	{
		Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
			"error opening archive \"", archive, "\"", NULL);
		return TCL_ERROR;
	}

	/* Get info about the archive */
	result = unzGetGlobalInfo(unzipFileRef, &archiveInfo);
	if (result != UNZ_OK)
	{
		unzClose(unzipFileRef);
		Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
			"error getting info for \"", archive, "\"", NULL);
		return TCL_ERROR;
	}

	/* Check each entry */
	for (i = 0; i < archiveInfo.number_entry; i++)
	{
		result = unzGetCurrentFileInfo(unzipFileRef, &file_info,
			filename_inzip, sizeof(filename_inzip), NULL, 0, NULL, 0);
		if (result != UNZ_OK)
		{
			Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
				"error getting info for archive entry", NULL);
			result = TCL_ERROR;
			break;
		}

		entryPtr = (ZipEntry *) Tcl_Alloc(sizeof(ZipEntry));
		entryPtr->managerPtr = managerPtr;
#ifdef ALLOW_ARCHIVE
		entryPtr->archive = string_make(archive);
#endif /* ALLOW_ARCHIVE */
		entryPtr->diskFile = NULL;
		entryPtr->zipName = string_make(filename_inzip);
		entryPtr->nextPtr = NULL;
	
		if (ZipAddEntry(managerPtr, entryPtr) != TCL_OK)
		{
			ZipFreeEntry(entryPtr);
			result = TCL_ERROR;
			break;
		}

		if ((i + 1) < archiveInfo.number_entry)
		{
			result = unzGoToNextFile(unzipFileRef);
			if (result != UNZ_OK)
			{
				Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
					"error getting next archive entry", NULL);
				result = TCL_ERROR;
				break;
			}
		}
	}
	
	/* Close the archive */
	unzClose(unzipFileRef);

	return result;
}

/*
 * zipCmd write fileName ?script?
 */
static int ZipWrite_ObjCmd(ClientData clientData, Tcl_Interp *interp,
	int objc, Tcl_Obj *CONST objv[])
{
	Tcl_Obj *scriptObjPtr = NULL;
	ZipManager *managerPtr = (ZipManager *) clientData;
	ZipEntry *entryPtr = managerPtr->entry;
	zipFile zipFileRef;
	char *fileName;
	int result = TCL_OK;

	if ((objc < 3) || (objc > 4))
	{
		Tcl_WrongNumArgs(interp, 2, objv, "fileName ?script?");
		return TCL_ERROR;
	}

	fileName = Tcl_GetStringFromObj(objv[2], NULL);
	{
		FILE *fp = fopen(fileName, "rb");
		if (fp)
		{
			fclose(fp);
			Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
				"file \"", fileName, "\" exists", NULL);
			return TCL_ERROR;
		}
	}

	if (objc == 4)
		scriptObjPtr = objv[3];
	
	zipFileRef = zipOpen(fileName, 0);
	if (zipFileRef == NULL)
	{
		Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
			"error opening archive \"", fileName, "\"", NULL);
		return TCL_ERROR;
	}

	while (entryPtr)
	{
		if (scriptObjPtr)
		{
			result = Tcl_EvalObj(interp, scriptObjPtr);
			if (result == TCL_ERROR)
			{
				Tcl_AddObjErrorInfo(interp, "\n    in zipCmd write", -1);
				goto done;
			}
		}
		result = ZipWriteEntry(zipFileRef, entryPtr);
		if (result != TCL_OK) goto done;
		entryPtr = entryPtr->nextPtr;
	}

done:
	if (zipClose(zipFileRef, NULL) != ZIP_OK)
	{
		Tcl_SetStringObj(Tcl_GetObjResult(interp),
			"error closing archive", -1);
		result = TCL_ERROR;
	}

	return result;
}

/*
 * Convert all '\r\n' and '\r' to '\n'.
 */
static int CopyAndTranslateBuffer(char *in, char *out, int inLen)
{
	int i;
	int curByte, copied = 0;

	for (i = 0; i < inLen; i++) {
		curByte = in[i];
		if (curByte == '\r') {
			out[copied] = '\n';
			copied++;
			if (i + 1 < inLen) {
				if (in[i+1] == '\n') {
					i++;
				}
			}
		} else {
			out[copied] = curByte;
			copied++;
		}
	}

	return (copied);
}

#define CASESENSITIVITY 0

static int ZipExtractEntry(unzFile unzipFileRef, ZipEntry *entryPtr, int binary)
{
	Tcl_Interp *interp = entryPtr->managerPtr->interp;
	char filename_inzip[256], *writeBuf;
	unz_file_info file_info;
	int toMemory = (entryPtr->diskFile == NULL);
	int result = TCL_OK;
	int writeBufLength, bytesRead, byteArrayLength = 0;
	FILE *fout = NULL;
	Tcl_Obj *byteArrayObj = NULL, *stringObj = NULL;
	
	if (unzLocateFile(unzipFileRef, entryPtr->zipName, CASESENSITIVITY) != UNZ_OK)
	{
		Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
			"file \"", entryPtr->zipName, "\" not found in archive", NULL);
		return TCL_ERROR;
	}

	result = unzGetCurrentFileInfo(unzipFileRef, &file_info,
		filename_inzip, sizeof(filename_inzip), NULL, 0, NULL, 0);
	if (result != UNZ_OK)
	{
		Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
			"error getting info for \"", entryPtr->zipName, "\"", NULL);
		return TCL_ERROR;
	}

	/* Open the archive entry for reading */
	result = unzOpenCurrentFile(unzipFileRef);
	if (result != UNZ_OK)
	{
		Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
			"error opening \"", entryPtr->zipName, "\"", NULL);
		return TCL_ERROR;
	}

	if (toMemory)
	{
		if (binary)
		{
			byteArrayObj = Tcl_NewByteArrayObj(NULL, 0);
		}
		else
		{
			stringObj = Tcl_NewStringObj(NULL, 0);
		}
	}
	else
	{
		/* Open the disk file for writing */
		fout = fopen(entryPtr->diskFile, "wb");
		if (!fout)
		{
			(void) unzCloseCurrentFile(unzipFileRef);
			Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
				"error opening \"", entryPtr->diskFile, "\" for writing", NULL);
			return TCL_ERROR;
		}
	}

	/* Extract and write */
	writeBufLength = 8192;
	writeBuf = Tcl_Alloc(writeBufLength);
	while (1)
	{
		bytesRead = unzReadCurrentFile(unzipFileRef, writeBuf, writeBufLength);
		if (bytesRead < 0)
		{
			Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
				"error extracting \"", entryPtr->zipName, "\"", NULL);
			result = TCL_ERROR;
			break;
		}
		if (!bytesRead) break;
		if (toMemory)
		{
			if (binary)
			{
				unsigned char *bytes;
				int i;
				bytes = Tcl_SetByteArrayLength(byteArrayObj,
					byteArrayLength + bytesRead);
				for (i = 0; i < bytesRead; i++)
					bytes[byteArrayLength + i] = writeBuf[i];
				byteArrayLength += bytesRead;
			}
			else
			{
				/* EOL conversion (okay for text files...) */
				bytesRead = CopyAndTranslateBuffer(writeBuf, writeBuf, bytesRead);
				Tcl_AppendToObj(stringObj, writeBuf, bytesRead);
			}
		}
		else
		{
			if (fwrite(writeBuf, 1, bytesRead, fout) != bytesRead)
			{
				Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
					"error writing to \"", entryPtr->diskFile, "\"", NULL);
				result = TCL_ERROR;
				break;
			}
		}
	}

	/* Clean up */
	if (!toMemory) fclose(fout);
	Tcl_Free(writeBuf);

	if (result == TCL_OK)
	{
		if (!toMemory)
		{
			change_file_date(entryPtr->diskFile, file_info.dosDate,
				file_info.tmu_date);
		}
		result = unzCloseCurrentFile(unzipFileRef);
		if (result != TCL_OK)
		{
			Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
				"error closing archive entry \"", entryPtr->zipName, "\"",
				NULL);
		}
		if (toMemory)
		{
			if (binary)
			{
				Tcl_SetObjResult(interp, byteArrayObj);
			}
			else
			{
				Tcl_SetObjResult(interp, stringObj);
			}
		}
	}
	else
	{
		if (toMemory)
		{
			if (binary)
			{
				Tcl_DecrRefCount(byteArrayObj);
			}
			else
			{
				Tcl_DecrRefCount(stringObj);
			}
		}
		(void) unzCloseCurrentFile(unzipFileRef);
	}

	return result;
}

/*
 * zipCmd extract ?-binary? ?-tomemory? zipName ?diskFile?
 */
static int ZipExtract_ObjCmd(ClientData clientData, Tcl_Interp *interp,
	int objc, Tcl_Obj *CONST objv[])
{
	Tcl_Obj *resultPtr = Tcl_GetObjResult(interp);
	ZipManager *managerPtr = (ZipManager *) clientData;
	ZipEntry *entryPtr = managerPtr->entry;
	unzFile unzipFileRef;
	char *zipName, *diskFile;
	int index, result, binary = 0, toMemory = 0;

	if ((objc < 3) || (objc > 6))
	{
		Tcl_WrongNumArgs(interp, 2, objv, "?options...? zipName ?diskFile?");
		return TCL_ERROR;
	}

	index = 2;
#if 1
	while (index < objc)
	{
		char *switchStr = Tcl_GetStringFromObj(objv[index], NULL);
		if (switchStr[0] != '-') break;
		
		if (strcmp(switchStr, "--") == 0)
		{
			index++;
			break;
		}
		else if (strcmp(switchStr, "-binary") == 0)
		{
			binary = 1;
		}
		else if (strcmp(switchStr, "-tomemory") == 0)
		{
			toMemory = 1;
		}
		else
		{
			Tcl_AppendStringsToObj(resultPtr, "unknown switch \"",
				switchStr, "\": must be -binary or -tomemory", NULL);
			return TCL_ERROR;
		}
		index++;
	}
	if (index >= objc)
	{
		Tcl_WrongNumArgs(interp, 2, objv, "?options...? zipName ?diskFile?");
		return TCL_ERROR;
	}
#else
	if (objc > 3)
	{
		char *switchStr = Tcl_GetStringFromObj(objv[2], NULL);
		if (switchStr[0] == '-')
		{
			if (strcmp(switchStr, "-tomemory"))
			{
				Tcl_AppendStringsToObj(resultPtr, "unknown switch \"",
					switchStr, "\": must be -tomemory", NULL);
				return TCL_ERROR;
			}
			toMemory = 1;
			index++;
		}
	}
#endif

	/* Entry to extract */
	zipName = Tcl_GetStringFromObj(objv[index], NULL);
	while (entryPtr)
	{
		/* This is the entry */
		if (!strcmp(entryPtr->zipName, zipName))
		{
			/* Not from an existing archive! */
			if (!entryPtr->archive)
			{
				Tcl_AppendStringsToObj(resultPtr, "entry \"",
					zipName, "\" is not from an archive", NULL);
				return TCL_ERROR;
			}
			break;
		}
		entryPtr = entryPtr->nextPtr;
	}

	/* No such entry */
	if (!entryPtr)
	{
		Tcl_AppendStringsToObj(resultPtr, "entry \"",
			zipName, "\" not found", NULL);
		return TCL_ERROR;
	}

	/* Where to extract the entry */
	if (toMemory)
		diskFile = NULL;
	else if (index < objc - 1)
		diskFile = Tcl_GetStringFromObj(objv[index + 1], NULL);
	else
		diskFile = zipName;

	/* Check for existing diskFile */
	if (diskFile)
	{
		FILE *fp = fopen(diskFile, "rb");
		if (fp)
		{
			fclose(fp);
			Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
				"file \"", diskFile, "\" exists", NULL);
			return TCL_ERROR;
		}
	}

	/* Open the archive */
	unzipFileRef = unzOpen(entryPtr->archive);
	if (unzipFileRef == NULL)
	{
		Tcl_AppendStringsToObj(Tcl_GetObjResult(interp),
			"error opening archive \"", entryPtr->archive, "\"", NULL);
		return TCL_ERROR;
	}

	entryPtr->diskFile = diskFile;
	result = ZipExtractEntry(unzipFileRef, entryPtr, binary);
	entryPtr->diskFile = NULL;

	/* Close the archive */
	unzClose(unzipFileRef);

	return result;
}

/*
 * zipCmd option ?arg ...?
 */
static int Zip_ObjCmd(ClientData clientData, Tcl_Interp *interp,
	int objc, Tcl_Obj *CONST objv[])
{
	static char *cmdOptions[] = {"add", "forget",
		"glob", "read", "write", "extract", NULL};

	enum {
		ZIP_ADD, ZIP_FORGET, ZIP_GLOB, ZIP_READ, ZIP_WRITE, ZIP_EXTRACT
	} option;
	
	if (objc < 2)
	{
		Tcl_WrongNumArgs(interp, 1, objv, "option ?arg ...?");
		return TCL_ERROR;
	}

	if (Tcl_GetIndexFromObj(interp, objv[1], cmdOptions, "option", 0, 
		(int *) &option) != TCL_OK)
	{
		return TCL_ERROR;
	}

	switch (option)
	{
		case ZIP_ADD:
			return ZipAdd_ObjCmd(clientData, interp, objc, objv);
			break;

		case ZIP_FORGET:
//			return ZipForget_ObjCmd(clientData, interp, objc, objv);
			break;

		case ZIP_GLOB:
			return ZipGlob_ObjCmd(clientData, interp, objc, objv);
			break;

		case ZIP_READ:
			return ZipRead_ObjCmd(clientData, interp, objc, objv);
			break;

		case ZIP_WRITE:
			return ZipWrite_ObjCmd(clientData, interp, objc, objv);
			break;

		case ZIP_EXTRACT:
			return ZipExtract_ObjCmd(clientData, interp, objc, objv);
			break;
	}

	return TCL_OK;
}

/*
 * Called when a zipCmd Tcl command is deleted.
 */
static void DeleteZipCmd(ClientData clientData)
{
	ZipManager *managerPtr = (ZipManager *) clientData;

#ifdef USE_DBWIN
	dbwin("DeleteZipCmd\n");
#endif /* USE_DBWIN */

	while (managerPtr->count)
		ZipForgetEntry(managerPtr, managerPtr->entry);

	Tcl_Free((char *) managerPtr);
}

/*
 * Implements the "zip" Tcl command.
 */
static int ZipCreate_ObjCmd(ClientData clientData, Tcl_Interp *interp,
	int objc, Tcl_Obj *CONST objv[])
{
	Tcl_Command token;
	ZipManager *managerPtr;
	char *commandName;
	
	if (objc != 2)
	{
		Tcl_WrongNumArgs(interp, 1, objv, "commandName");
		return TCL_ERROR;
	}

	commandName = Tcl_GetStringFromObj(objv[1], NULL);
	
	managerPtr = (ZipManager *) Tcl_Alloc(sizeof(ZipManager));
	managerPtr->interp = interp;
	managerPtr->count = 0;
	managerPtr->entry = NULL;

    token = Tcl_CreateObjCommand(interp, commandName, Zip_ObjCmd,
    	(ClientData) managerPtr, DeleteZipCmd);
	if (!token) return TCL_ERROR;
	
	Tcl_SetStringObj(Tcl_GetObjResult(interp),
		Tcl_GetCommandName(interp,token), -1);

    return TCL_OK;
}

/*
 * Called when Tcl loads the package.
 */
int Zip_Init(Tcl_Interp *interp)
{
#ifdef USE_TCL_STUBS

	if (Tcl_InitStubs(interp, "8.0", 0) == NULL)
	{
		return TCL_ERROR;
	}

#endif /* USE_TCL_STUBS */

	if (strcmp(zlibVersion(), ZLIB_VERSION))
	{
		char buf[80];
		(void) sprintf(buf, "expected zlib %s, got %s", ZLIB_VERSION,
			zlibVersion());
		Tcl_SetStringObj(Tcl_GetObjResult(interp), buf, -1);
		return TCL_ERROR;
	}
	
    Tcl_CreateObjCommand(interp, "zip", ZipCreate_ObjCmd, NULL, NULL);
    return Tcl_PkgProvide(interp, "zip", "1.0");
}
