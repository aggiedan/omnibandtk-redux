#include <windows.h>
#include <windowsx.h>
#include <stdlib.h>
#include <stdio.h>
#include <io.h>
#include "install.h"

extern char *g_cwd;

typedef struct t_file t_file;
struct t_file
{
	int variant; /* VARIANT_x or -1 */
	char *url; /* download from */
	char *dir; /* root to extract to */
	char *test; /* path to test existence */
	char *file; /* download to */
	int exist_test;
	int exist_file;
	int do_download;
	int do_install;
	t_file *next;
};

t_file *g_files = 0;
t_file *g_tail = 0;

int read_filelist_aux(FILE *fp)
{
	char buf[1024];
	t_file *f = 0;

	while (fgets(buf, 1024, fp))
	{
		/* Zap newline */
		buf[strlen(buf) - 1] = '\0';

		if (!buf[0] || buf[0] == '#')
		{
			f = 0;
			continue;
		}

		if (!buf[1] || buf[1] != ':')
		{
			log(0, "expected ':'");
			return -1;
		}

		/* v:variant */
		if (buf[0] == 'v')
		{
			f = malloc(sizeof(t_file));
			if (buf[2])
			{
				switch (buf[2])
				{
					case 'a': f->variant = VARIANT_A; break;
					case 'k': f->variant = VARIANT_K; break;
					case 'o': f->variant = VARIANT_O; break;
					case 'z': f->variant = VARIANT_Z; break;
					default: return -1;
				}
			}
			else
			{
				/* Needed by all variants */
				f->variant = -1;
			}
			f->url = 0;
			f->dir = 0;
			f->test = 0;
			f->file = 0;
			f->exist_test = 0;
			f->exist_file = 0;
			f->do_download = 0;
			f->do_install = 0;
			f->next = 0;

			if (!g_files)
				g_files = f;
			if (!g_tail)
				g_tail = f;
			else
				g_tail->next = f;
			g_tail = f;

			continue;
		}

		if (!f)
		{
			log(0, "missing 'v' declaration");
			return -1;
		}

		/* u:url */
		if (buf[0] == 'u')
		{
			f->url = strdup(buf + 2);

			continue;
		}

		/* d:dir */
		if (buf[0] == 'd')
		{
			f->dir = strdup(buf + 2);

			continue;
		}

		/* e:test */
		if (buf[0] == 'e')
		{
			f->test = strdup(buf + 2);

			continue;
		}

		return -1;
	}

	return 0;
}

int read_filelist(char *filename)
{
	FILE *fp;
	int rv;

	fp = fopen(filename, "rt");
	if (!fp)
	{
		log(0, "can't open %s for reading", filename);
		return -1;
	}
	rv = read_filelist_aux(fp);
	fclose(fp);

	return rv;
}

int think(void)
{
	t_file *f;
	int opt_install = FALSE;
	int opt_download = FALSE;

	if (g_option == IDC_OPT_DANDS)
	{
		opt_download = TRUE;
		opt_install = TRUE;
	}
	else if (g_option == IDC_OPT_DOWNLOAD)
	{
		opt_download = TRUE;
	}
	else if (g_option == IDC_OPT_INSTALL)
	{
		opt_install = TRUE;
	}
	
	for (f = g_files; f; f = f->next)
	{
		char *name = strrchr(f->url, '/') + 1;
		char path[1024];

		/* Skip unless required or asked for */
		if ((f->variant >= 0) && !g_variant[f->variant])
		{
			log(0, "skipping %s (wrong variant)", name);
			continue;
		}

		if (opt_install)
		{
			/* Check install\test */
			fn_join(path, g_dir_install, f->test);
			f->exist_test = (access(path, 0) == 0);
		}

		/* Check download\file */
		fn_join(path, g_dir_download, name);
		f->file = strdup(path);
		f->exist_file = (access(f->file, 0) == 0);

		if (f->exist_test)
		{
			log(0, "skipping %s (already installed)", name);
			continue;
		}

		if (f->exist_file)
		{
			log(0, "no download %s (exists)", name);
		}
		else if (opt_download)
		{
			log(0, "download:\n   %s\n   %s", f->url, f->file);
			f->do_download = 1;
		}

		if (opt_install)
		{
			log(0, "extract:\n   %s\n   %s", f->file, g_dir_install);
			f->do_install = 1;
		}
	}

	return 0;
}

void do_filelist(HINSTANCE hInstance)
{
	char *name = "filelist.txt";
	char path[MAX_PATH];

	log(0, "download directory is \"%s\"", g_dir_download);
	if (g_dir_install)
		log(0, "install directory is \"%s\"", g_dir_install);

	progress_set(PROGRESS_TITLE, 0, "Thinking...");
	do_progress(hInstance);

	/* Look for filelist.txt in the download directory */
	(void) fn_join(path, g_dir_download, name);

	if (g_option != IDC_OPT_INSTALL)
	{
		/* Create the download directory */
		makedir(g_dir_download);
		
		/* Download filelist.txt if asked */
		if (download("http://persweb.direct.ca/dbaker/filelist.txt", path, 0) < 0)
		{
			exit_app(1);
		}
	}
	else if (access(path, 0))
	{
		MessageBox(g_hWnd, "The list of files to install can't be found.",
			"Error", MB_OK | MB_ICONERROR);
		exit_app(1);
	}

	/* Read filelist.txt */
	if (read_filelist(path) < 0)
	{
		exit_app(1);
	}

	/* Determine which files to download and/or install */
	if (think() < 0)
	{
		exit_app(1);
	}

	show_screen(SCREEN_PROGRESS, FALSE);

	do_info(hInstance);
}

void do_install(HINSTANCE hInstance)
{
	t_file *f;

	progress_set(PROGRESS_TITLE, 0, "Installing...");

	makedir(g_dir_install);

	for (f = g_files; f; f = f->next)
	{
		if (f->do_install)
		{
			char path[1024];

			if (f->dir)
				fn_join(path, g_dir_install, f->dir);
			else
				(void) strcpy(path, g_dir_install);

			if (install(f->file, path) < 0)
				exit_app(1);
		}
	}

	MessageBox(g_hWnd, "Installation complete", "Finished!",
		MB_OK | MB_ICONINFORMATION);

	PostQuitMessage(0);
}

void do_download(HINSTANCE hInstance)
{
	t_file *f;
	int numInstall = 0;

	progress_set(PROGRESS_TITLE, 0, "Downloading...");
	EnableWindow(GetDlgItem(g_hWnd, IDC_BACK), FALSE);
	EnableWindow(GetDlgItem(g_hWnd, IDC_NEXT), FALSE);
	show_screen(SCREEN_PROGRESS, TRUE);

	for (f = g_files; f; f = f->next)
	{
		if (f->do_download)
		{
			if (download(f->url, f->file, 0) < 0)
				exit_app(1);
		}

		numInstall += f->do_install;
	}

	if (numInstall)
	{
		do_install(hInstance);
		return;
	}

	MessageBox(g_hWnd,
		"If you want to install later, make sure you keep filelist.txt",
		"Download complete",
		MB_OK | MB_ICONINFORMATION);

	PostQuitMessage(0);
}

static BOOL DialogCmd(
	HWND hwndDlg,
	int wID,
	HWND hwndCtl,
	UINT code)
{
	switch (wID)
	{
		case IDCANCEL:
		{
			PostQuitMessage(0);
			break;
		}
		case IDC_BACK:
		{
			t_file *f, *f2;
			for (f = g_files; f; )
			{
				f2 = f->next;
				if (f->url) free(f->url);
				if (f->test) free(f->test);
				if (f->file) free(f->file);
				free(f);
				f = f2;
			}
			g_files = 0;
			
			show_screen(SCREEN_INFO, FALSE);
			if (g_option != IDC_OPT_DOWNLOAD)
				do_dir_install(g_hInstance);
			else
				do_dir_download(g_hInstance);
			break;
		}
		case IDC_NEXT:
		{
			show_screen(SCREEN_INFO, FALSE);
			do_download(g_hInstance);
			break;
		}
		default:
			return FALSE;
	}

	return TRUE;
}

void do_info(HINSTANCE hInstance)
{
	HWND w = GetDlgItem(g_hWnd, IDC_INFO_TEXT);
	t_file *f;

	g_hwc = DialogCmd;

	progress_set(PROGRESS_TITLE, 0, "Info");
	EnableWindow(GetDlgItem(g_hWnd, IDC_BACK), TRUE);
	EnableWindow(GetDlgItem(g_hWnd, IDC_NEXT), TRUE);

	SendMessage(w, WM_SETTEXT, 0, (LPARAM) "These files will be downloaded:\r\n");
	Edit_SetSel(w, 1000, 1000);

	for (f = g_files; f; f = f->next)
	{
		if (f->do_download)
		{
			char buf[256];
			char *name = strrchr(f->url, '/') + 1;
			sprintf(buf, "    %s\r\n", name);
			Edit_ReplaceSel(w, buf);
		}
	}

	Edit_ReplaceSel(w, "\r\nThese files will be installed:\r\n");

	for (f = g_files; f; f = f->next)
	{
		if (f->do_install)
		{
			char buf[256];
			char *name = strrchr(f->url, '/') + 1;
			sprintf(buf, "    %s\r\n", name);
			Edit_ReplaceSel(w, buf);
		}
	}

	/* FIXME: Delete trailing \r\n */

	show_screen(SCREEN_INFO, TRUE);
}

