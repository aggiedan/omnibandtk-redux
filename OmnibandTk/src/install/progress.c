#include <windows.h>
#include <commctrl.h>
#include "install.h"

void progress_set(int what, int iVal, char *cVal)
{
	switch (what)
	{
		case PROGRESS_TITLE:
			SetWindowText(g_hWnd, cVal);
			break;
		case PROGRESS_TEXT:
			SetWindowText(GetDlgItem(g_hWnd, IDC_PROGRESS_TEXT), cVal);
			break;
		case PROGRESS_CUR:
			SendMessage(GetDlgItem(g_hWnd, IDC_PROGRESS_BAR), PBM_SETPOS, (WPARAM) iVal, 0);
			break;
		case PROGRESS_MAX:
	  		SendMessage(GetDlgItem(g_hWnd, IDC_PROGRESS_BAR), PBM_SETRANGE, 0, MAKELPARAM(0, iVal));
			break;
		case PROGRESS_RATE:
			SetWindowText(GetDlgItem(g_hWnd, IDC_PROGRESS_RATE), cVal);
			break;
	}
}

void do_progress(HINSTANCE hInstance)
{
	EnableWindow(GetDlgItem(g_hWnd, IDC_BACK), FALSE);
	EnableWindow(GetDlgItem(g_hWnd, IDC_NEXT), FALSE);
	show_screen(SCREEN_PROGRESS, TRUE);
}
