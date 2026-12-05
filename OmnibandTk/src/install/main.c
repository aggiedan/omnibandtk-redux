#include <windows.h>
#include <windowsx.h>
#include "install.h"

HINSTANCE g_hInstance;
HWND g_hWnd;
char *g_cwd;
BOOL (*g_hwc)(HWND, int, HWND, UINT);
int g_option = IDC_OPT_DANDS;
int g_variant[MAX_VARIANT] = { 0 };
char *g_dir_download = 0;
char *g_dir_install = 0;

static BOOL CALLBACK DialogProc(
	HWND hwndDlg,
	UINT uMsg,
	WPARAM wParam,
	LPARAM lParam)
{
	switch (uMsg)
	{
		case WM_INITDIALOG:
			break;
		case WM_CLOSE:
			PostQuitMessage(0);
			break;
		case WM_COMMAND:
			if (g_hwc)
				return HANDLE_WM_COMMAND(hwndDlg, wParam, lParam, g_hwc);
	}

	return FALSE;
}

int g_screen[][20] = {
	{ IDC_OPT_DANDS, IDC_OPT_DOWNLOAD, IDC_OPT_INSTALL, 0 },
	{ IDC_VARIANT_A, IDC_VARIANT_K, IDC_VARIANT_O, IDC_VARIANT_Z, 0 },
	{ IDC_DIR_LABEL, IDC_DIR_TEXT, IDC_DIR_BROWSE, 0 },
	{ IDC_PROGRESS_TEXT, IDC_PROGRESS_BAR, IDC_PROGRESS_RATE, 0 },
	{ IDC_INFO_TEXT, 0 }
};

void show_screen(int n, int s)
{
	int i;

	for (i = 0; g_screen[n][i]; i++)
		ShowWindow(GetDlgItem(g_hWnd, g_screen[n][i]), s);
}

int WINAPI
WinMain(
	HINSTANCE hInstance,
	HINSTANCE hPrevInstance,
	LPSTR lpCmdLine,
	int lpCmdShow)
{
	MSG msg;
	char path[MAX_PATH];

	/* Get the full path of the executable */
	GetModuleFileName(NULL, path, MAX_PATH);
	(void) fn_parent(NULL, path);
	g_cwd = strdup(path);
	
	log_init();

	g_hInstance = hInstance;

	g_hWnd = CreateDialog(g_hInstance, MAKEINTRESOURCE(IDD_DIALOG),
		0, DialogProc);

	show_screen(SCREEN_OPTIONS, FALSE);
	show_screen(SCREEN_VARIANT, FALSE);
	show_screen(SCREEN_DIRECTORY, FALSE);
	show_screen(SCREEN_PROGRESS, FALSE);
	show_screen(SCREEN_INFO, FALSE);

	net_init();

	do_options(hInstance);

	ShowWindow(g_hWnd, TRUE);

	while (GetMessage(&msg, NULL, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	exit_app(0);
	return 0;
}

void exit_app(int code)
{
	log(0, "exit_app: code is %d", code);
	if (code)
		MessageBox(g_hWnd, "See install.log for details", "Error", MB_OK | MB_ICONERROR);
	net_close();
	log_close();
	ExitProcess(code);
}

