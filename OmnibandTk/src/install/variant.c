#include <windows.h>
#include "install.h"

static int s_variant[] = {
	IDC_VARIANT_A, IDC_VARIANT_K, IDC_VARIANT_O, IDC_VARIANT_Z, 0
};

static void load_dialog(HWND hwndDlg)
{
	int i;
	for (i = 0; i < MAX_VARIANT; i++)
		cbset(hwndDlg, s_variant[i], g_variant[i]);
}

static void save_dialog(HWND hwndDlg)
{
	int i;
	for (i = 0; i < MAX_VARIANT; i++)
		g_variant[i] = cbget(hwndDlg, s_variant[i]);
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
			show_screen(SCREEN_VARIANT, FALSE);
			do_dir_download(g_hInstance);
			break;
		}
		case IDC_BACK:
		{
			save_dialog(hwndDlg);
			show_screen(SCREEN_VARIANT, FALSE);
			do_options(g_hInstance);
			break;
		}
		default:
			return FALSE;
	}

	return TRUE;
}

void do_variant(HINSTANCE hInstance)
{
	g_hwc = DialogCmd;

	load_dialog(g_hWnd);

	progress_set(PROGRESS_TITLE, 0, "Choose variant");
	EnableWindow(GetDlgItem(g_hWnd, IDC_BACK), TRUE);

	show_screen(SCREEN_VARIANT, TRUE);
}

