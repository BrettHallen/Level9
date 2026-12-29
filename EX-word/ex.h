/* ex.h - what the files of the EX-word port share */
#ifndef EX_H
#define EX_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "lcd.h"
#include "big.h"

int sys_open(const char *, int); int sys_close(int); int sys_read(int, void *, int); int sys_get_filesize(int);
int sys_create(const char *, int); int sys_delete(const char *); int sys_write(int, const void *, int);
int sys_seek(int, int, int);
int sys_findfirst(const char *, int *, char *, u32 *); int sys_findnext(int, char *, u32 *); int sys_findclose(int);

extern const struct big_env *E;

/* ex_term.c: screen, keys, touch pad, clock */
#define COLS 80
#define ROWS 25
enum { E_UP = 128, E_DOWN, E_LEFT, E_RIGHT, E_PGUP, E_PGDN, E_HOME, E_END, E_DEL = 127, E_ESC = 27, E_STOP = 256 };
struct screen { u8 ch[ROWS][COLS], at[ROWS][COLS]; int x, y, attr; };
extern struct screen S;                 /* what should be on the screen */
extern int S_shape;                     /* cursor: 0 none, 1 block (waiting for a key) */
extern int S_top;                       /* the first line for text: a picture is above it */
extern bool S_edit;                     /* the page keys are the program's own, and nothing is kept for looking back */
void ex_help(const char *s);            /* other text for the line below the screen; 0: the usual one */
bool ex_open(void);                     /* key map, screen, touch pad. false: no key map, and it has said so */
void ex_close(void);
void ex_putc(int c);                    /* with BS, CR, LF, TAB and a few ANSI codes */
void ex_at(int x, int y);
void ex_roll(void);                     /* the screen moves up a line */
void ex_show(void);
void ex_top(int rows);                  /* so many lines at the top are for a picture. The text moves down or up */
void ex_picture(const u16 *colours, const u8 *pixels, int w, int h);    /* there. h < 0: -h lines high, on the whole screen */
void ex_redraw(void);                   /* everything, after such a big picture */
void ex_key_only(void);                 /* waits for a key and draws nothing */
int ex_key(void);                       /* waits. A character, an E_ code, or E_STOP for the back key */
bool ex_key_ready(void);
void ex_forget(void);                   /* keys and lines typed so far */
extern bool ex_stop;                    /* the back key was pressed and nobody has taken it yet */
u32 ex_now(void);                       /* 1/128 seconds since midnight; never goes back while the program runs */
void ex_clock(int t[6]);                /* year, month, day, hour, minute, second */
int ex_accept(char *to, int max, bool keep);    /* a line from the keyboard, not ended with a zero. -1: SHIFT + the back key.
                                         * keep: the up key brings it back later */

/* ex_card.c: files in \LEVEL9\ and the folders in it */
#define DIR "\\\\crd0\\LEVEL9\\"
#define MAXNAME 64                      /* longest name of a file or a folder */
extern char ex_dir[];                   /* the folder of the game that is being played, with a \ at its end */
bool ex_path(char *to, const char *name);       /* the full path of a name that the player typed. false: not a usable name */
int ex_write(const char *path, const void *data, size_t size);  /* 0, or what went wrong */
int ex_read(const char *path, u8 **data, size_t *size);         /* the same. The caller frees data */
const char *ex_error(int e);

/* ex_pic.c: pictures */
void ex_pic_start(void);                /* before a game is loaded, and after it has ended */
void ex_pic_ready(void);                /* before the player types something */
void ex_pic_key(void);                  /* the player wants pictures, or no pictures */

/* exword.c */
extern int ex_lines;                    /* new lines since the player last did something */
void ex_more(void);                     /* [MORE] */
#endif
