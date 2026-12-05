#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <direct.h>
#include <io.h>
#include <stdio.h>
#include "install.h"

#ifdef USE_DBWIN
#include "dbwin.h"
#endif

extern char *g_cwd;

static FILE *s_log = 0;

void log_init(void)
{
	char path[MAX_PATH];

	(void) fn_join(path, g_cwd, "install.log");
	s_log = fopen(path, "wt");
}

void log_close(void)
{
	if (s_log)
		fclose(s_log);
}

void log(int flags, char *fmt, ...)
{
	char buf[1024];
	va_list args;

	va_start(args, fmt);
	vsprintf(buf, fmt, args);
	va_end(args);

	if (s_log)
	{
		fputs(buf, s_log);
		fputc('\n', s_log);
	}

#ifdef USE_DBWIN
	dbwin("%s\n", buf);
#endif
}

char *eget(HWND h, int id, char *var)
{
	char tmp[1024];

	if (var)
	{
		free(var);
		var = 0;
	}
	if (GetDlgItemText(h, id, tmp, sizeof(tmp)) > 0)
	{
		var = (char *) malloc(strlen(tmp) + 1);
		strcpy(var, tmp);
	}
	return var;
}

void eset(HWND h, int id, char *val)
{
	SetDlgItemText(h, id, val);
}

int cbget(HWND h, int id)
{
	return (IsDlgButtonChecked(h, id) == BST_CHECKED);
}

void cbset(HWND h, int id, int checked)
{
	CheckDlgButton(h, id, checked ? BST_CHECKED : BST_UNCHECKED);
}

int rbget(HWND h, int *ids)
{
	int i;

	for (i = 0; ids[i]; i++)
		if (IsDlgButtonChecked(h, ids[i]) == BST_CHECKED)
			return ids[i];
	return 0;
}

void rbset(HWND h, int *ids, int id)
{
	int i;

	for (i = 0; ids[i]; i++)
		CheckDlgButton(h, ids[i],
			id == ids[i] ? BST_CHECKED : BST_UNCHECKED);
}

char *fn_join(char *out, char *f1, char *f2)
{
	int len;
	char *p;

	len = strlen(f1);
	if (f1[len - 1] == '/' || f1[len - 1] == '\\')
		(void) sprintf(out, "%s%s", f1, f2);
	else
		(void) sprintf(out, "%s\\%s", f1, f2);

	/* Hack -- Convert separators */
	for (p = out; *p; p++)
		if (*p == '/')
			*p = '\\';

	return out;
}

char *fn_parent(char *out, char *f)
{
	char *p, *p1;

	/* Parent of C:\ is itself */
	if ((strlen(f) == 3) &&
		(f[1] == ':') &&
		((f[2] == '/') || (f[2] == '\\')))
	{
		if (!out)
			return f;
		return strcpy(out, f);
	}

	p = strrchr(f, '/');
	p1 = strrchr(f, '\\');
	if (p1 > p)
		p = p1;

	/* Parent of Name is itself */
	if (!p)
	{
		if (!out)
			return f;
		return strcpy(out, f);
	}

	if (!out)
	{
		*p = '\0';
		return f;
	}

	(void) strncpy(out, f, p - f);
	out[p - f] = '\0';
	return out;
}

static int CALLBACK BrowseCallbackProc(
	HWND hwnd,
	UINT uMsg,
	LPARAM lParam,
	LPARAM lpData)
{
	switch (uMsg)
	{
		case BFFM_INITIALIZED:
			if (lpData)
			{
				SendMessage(hwnd, BFFM_SETSELECTION, TRUE, lpData);
			}
			break;
	}
	return 0;
}

BOOL ChooseDirectory(HWND h, CHAR name[MAX_PATH], CHAR *initial)
{
	BROWSEINFO bi;
	LPITEMIDLIST pidl;
	LPMALLOC pMalloc;
	BOOL result = FALSE;

	SHGetMalloc(&pMalloc);

	memset(&bi, 0, sizeof(bi));
	bi.hwndOwner = h;
	bi.pszDisplayName = name;
	bi.lpszTitle = "Select install directory";
	bi.ulFlags = BIF_RETURNONLYFSDIRS;
	bi.lpfn = BrowseCallbackProc;
	bi.lParam = (LPARAM) initial;

	pidl = SHBrowseForFolder(&bi);
	if (pidl)
	{
		if (SHGetPathFromIDList(pidl, name))
		{
			result = TRUE;
		}
		pMalloc->lpVtbl->Free(pMalloc, pidl);
	}

	pMalloc->lpVtbl->Release(pMalloc);

	return result;
}

int makedir(char *dir)
{
	char buf[MAX_PATH];
	int len;
	char *p;
	
	(void) strcpy(buf, dir);
	len = strlen(buf);
	if ((buf[len - 1] == '/') || (buf[len - 1] == '\\'))
	{
		buf[len - 1] = '\0';
	}

	p = buf + 1;
	while (1)
	{
		char ch;

		while (*p && *p != '/' && *p != '\\')
			p++;
		ch = *p;
		*p = 0;
		if (access(buf, 0))
		{
			if (mkdir(buf))
			{
				log(0, "mkdir %s failed", buf);
				return -1;
			}
			log(0, "mkdir %s", buf);
		}
		if (!ch)
			break;
		*p++ = ch;
	}

	return 0;
}

