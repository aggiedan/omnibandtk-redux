#include <windows.h>
#include <io.h>
#include "install.h"

static void load_dialog(HWND hwndDlg)
{
	eset(hwndDlg, IDC_DIR_TEXT, g_dir_download);
}

static void save_dialog(HWND hwndDlg)
{
	g_dir_download = eget(hwndDlg, IDC_DIR_TEXT, g_dir_download);
}

static int validate(HWND hwndDlg)
{
	char *p;

	if (!g_dir_download)
	{
		MessageBox(g_hWnd, "No directory chosen", "Error", MB_OK | MB_ICONERROR);
		return -1;
	}
	for (p = g_dir_download; *p; p++)
		if (*p == '/')
			*p = '\\';
	if (access(g_dir_download, 0))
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
			do_variant(g_hInstance);
			break;
		}
		case IDC_NEXT:
		{
			save_dialog(hwndDlg);
			if (validate(hwndDlg) < 0)
				break;
			show_screen(SCREEN_DIRECTORY, FALSE);
			do_dir_install(g_hInstance);
			break;
		}
		case IDC_DIR_BROWSE:
		{
			CHAR name[MAX_PATH];
			save_dialog(hwndDlg);
			if (ChooseDirectory(hwndDlg, name, g_dir_download))
			{
				eset(hwndDlg, IDC_DIR_TEXT, name);
			}
		}
		default:
			return FALSE;
	}

	return TRUE;
}

void do_dir_download(HINSTANCE hInstance)
{
	g_hwc = DialogCmd;
	progress_set(PROGRESS_TITLE, 0, "Download to...");
	EnableWindow(GetDlgItem(g_hWnd, IDC_BACK), TRUE);
	SetWindowText(GetDlgItem(g_hWnd, IDC_DIR_LABEL), "Select download &directory");
	load_dialog(g_hWnd);
	show_screen(SCREEN_DIRECTORY, TRUE);
}
