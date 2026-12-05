#include "resource.h"

enum {
VARIANT_A,
VARIANT_K,
VARIANT_O,
VARIANT_Z,
MAX_VARIANT
};

extern int g_next_dialog;
extern int g_option;
extern int g_variant[MAX_VARIANT];
extern char *g_dir_download;
extern char *g_dir_install;
extern BOOL (*g_hwc)(HWND, int, HWND, UINT);

extern void do_options(HINSTANCE hInstance);
extern void do_variant(HINSTANCE hInstance);
extern void do_dir_download(HINSTANCE hInstance);
extern void do_dir_install(HINSTANCE hInstance);
extern void do_progress(HINSTANCE hInstance);
extern void do_filelist(HINSTANCE hInstance);
extern void do_info(HINSTANCE hInstance);

/* install.c */
extern int install(char *zipfile, char *dir);

/* download.c */
extern int download(char *url, char *filename, int length);

/* main.c */
enum {
SCREEN_OPTIONS,
SCREEN_VARIANT,
SCREEN_DIRECTORY,
SCREEN_PROGRESS,
SCREEN_INFO
};
extern HINSTANCE g_hInstance;
extern HWND g_hWnd;
extern void show_screen(int n, int s);
extern void exit_app(int code);

/* net.c */
extern int g_file_size;
extern void net_init(void);
extern void net_close(void);
extern int net_open(char *pUrl);
extern void net_set_url(char *pUrl);
extern int http_open(void);
extern int net_get(char *url, char *filename);

/* progress.c */
enum {
PROGRESS_TITLE,
PROGRESS_TEXT,
PROGRESS_CUR,
PROGRESS_MAX,
PROGRESS_RATE
};
extern void progress_set(int what, int iVal, char *cVal);

/* socket.c */
extern void socket_init(void);
extern void socket_done(void);
extern int socket_open(char *hostname, int port);
extern void socket_close(void);
extern int socket_printf(char *fmt, ...);
extern int socket_fill(void);
extern char *socket_gets(void);
extern int socket_read(char *ubuf, int ulen);

/* util.c */
extern void log_init(void);
extern void log_close(void);
extern void log(int flags, char *fmt, ...);
extern char *eget(HWND h, int id, char *var);
extern void eset(HWND h, int id, char *val);
extern int cbget(HWND h, int id);
extern void cbset(HWND h, int id, int checked);
extern int rbget(HWND h, int *ids);
extern void rbset(HWND h, int *ids, int id);
extern char *fn_join(char *out, char *f1, char *f2);
extern char *fn_parent(char *out, char *f);
extern BOOL ChooseDirectory(HWND h, CHAR name[MAX_PATH], CHAR *initial);
extern int makedir(char *dir);

