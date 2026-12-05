#include <windows.h>
#include <io.h>
#include "install.h"

static void load_dialog(HWND hwndDlg)
{
	eset(hwndDlg, IDC_DIR_TEXT, g_dir_install);
}

static void save_dialog(HWND hwndDlg)
{
	g_dir_install = eget(hwndDlg, IDC_DIR_TEXT, g_dir_install);
}

static int validate(HWND hwndDlg)
{
	char *p;

	if (!g_dir_install)
	{
		MessageBox(g_hWnd, "No directory chosen", "Error", MB_OK | MB_ICONERROR);
		return -1;
	}
	for (p = g_dir_install; *p; p++)
		if (*p == '/')
			*p = '\\';
	if (strchr(g_dir_install, ' '))
	{
		MessageBox(g_hWnd, "Please choose a directory without spaces", "Error", MB_OK | MB_ICONERROR);
		return -1;
	}
	if (access(g_dir_install, 0))
	{
		int rv = MessageBox(g_hWnd,
			"The directory does not exist. Do you want it to be created?",
			"No such directory", MB_YESNO | MB_ICONQUESTION);
		if (rv != IDYES)
			return -1;
	}
	return 0;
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
			save_dialog(hwndDlg);
			show_screen(SCREEN_DIRECTORY, FALSE);
			do_dir_download(g_hInstance);
			break;
		}
		case IDC_NEXT:
		{
			save_dialog(hwndDlg);
			if (validate(hwndDlg) < 0)
				break;
			show_screen(SCREEN_DIRECTORY, FALSE);
			do_filelist(g_hInstance);
			break;
		}
		case IDC_DIR_BROWSE:
		{
			CHAR name[MAX_PATH];
			save_dialog(hwndDlg);
			if (ChooseDirectory(hwndDlg, name, g_dir_install))
			{
				eset(hwndDlg, IDC_DIR_TEXT, name);
			}
			break;
		}
		default:
			return FALSE;
	}

	return TRUE;
}

void do_dir_install(HINSTANCE hInstance)
{
	/* Skip if not installing */
	if (g_option == IDC_OPT_DOWNLOAD)
	{
		do_filelist(hInstance);
		return;
	}

	g_hwc = DialogCmd;
	progress_set(PROGRESS_TITLE, 0, "Install to...");
	SetWindowText(GetDlgItem(g_hWnd, IDC_DIR_LABEL), "Select install &directory");
	load_dialog(g_hWnd);
	show_screen(SCREEN_DIRECTORY, TRUE);
}
