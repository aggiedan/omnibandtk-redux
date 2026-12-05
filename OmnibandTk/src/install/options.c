#include <windows.h>
#include "install.h"

static int s_option[] = {
	IDC_OPT_DANDS, IDC_OPT_DOWNLOAD, IDC_OPT_INSTALL, 0
};

static void load_dialog(HWND hwndDlg)
{
	rbset(hwndDlg, s_option, g_option);
}

static void save_dialog(HWND hwndDlg)
{
	g_option = rbget(hwndDlg, s_option);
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
		case IDC_NEXT:
		{
			save_dialog(hwndDlg);
			show_screen(SCREEN_OPTIONS, FALSE);
			do_variant(g_hInstance);
			break;
		}
		case IDC_BACK:
		{
			break;
		}
		default:
			return FALSE;
	}

	return TRUE;
}

void do_options(HINSTANCE hInstance)
{
	g_hwc = DialogCmd;

	load_dialog(g_hWnd);

	progress_set(PROGRESS_TITLE, 0, "Options");
	EnableWindow(GetDlgItem(g_hWnd, IDC_BACK), FALSE);

	show_screen(SCREEN_OPTIONS, TRUE);
}

