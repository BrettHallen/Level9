/***********************************************************************\
*
* Level 9 interpreter
* Version 5.3
* Copyright (c) 1996-2026 Glen Summers and contributors.
* Contributions from David Kinder, Alan Staniforth, Simon Baldwin,
* Dieter Baron and Andreas Scherrer.
*
* EX-word (XD-N4800) text interface by Brett Hallen.
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software
* Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111, USA.
*
\***********************************************************************/

/* exword.c - the os_ functions of ../porting.txt, the list of games, and the start and end of the program */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "ex.h"
#include "../level9.h"

const struct big_env *E;
extern FILE *scriptfile;                        /* level9.c: open while #play runs */

/* ---------- text ---------- */
static char word[COLS + 1]; static int word_n;  /* letters since the last space, not on the screen yet */
int ex_lines;                                   /* new lines since the player last did something */

void ex_more(void)
{
	int attr = S.attr;
	S.attr = 9;
	for (const char *s = "[MORE]"; *s; ) ex_putc(*s++);
	S.attr = attr;
	ex_key();
	for (int i = 0; i < 6; i++) { ex_putc(8); ex_putc(' '); ex_putc(8); }
	ex_lines = 0;
}
static void new_line(void)
{
	ex_putc('\n');
	if (scriptfile) { ex_key_ready(); ex_lines = 0; return; }          /* #play: show how it goes, without stopping */
	if (++ex_lines >= ROWS - S_top - 1) ex_more();
}
static void put_word(void)
{
	if (S.x + word_n > COLS && S.x) new_line();
	for (int i = 0; i < word_n; i++) ex_putc(word[i]);
	word_n = 0;
}
void os_printchar(char c)
{
	if (c == '\r') { put_word(); new_line(); }
	else if (c == ' ') {
		put_word();
		if (S.x < COLS) ex_putc(' ');           /* at the end of a line the line break is the space */
	}
	else if (isprint((unsigned char)c)) {
		if (word_n == COLS) put_word();
		word[word_n++] = c;
	}
}
void os_flush(void) { put_word(); }
static void say(const char *s) { while (*s) os_printchar(*s == '\n' ? '\r' : *s), s++; os_flush(); }

/* ---------- input ---------- */
static bool yes(const char *question)
{
	int k;
	say(question);
	do k = toupper(ex_key()); while (k != 'Y' && k != 'N' && k != 13 && k != E_STOP && k != E_ESC);
	ex_putc(k == 'Y' ? 'Y' : 'N');
	ex_lines = 0;
	return k == 'Y';
}
/* a line of at most size - 1 characters. false: SHIFT + the back key */
static bool line(char *to, int size, bool keep)
{
	int n;
	os_flush();
	ex_lines = 0;
	n = ex_accept(to, size - 1 < 255 ? size - 1 : 255, keep);
	to[n < 0 ? 0 : n] = 0;
	return n >= 0;
}
L9BOOL os_input(char *ibuff, int size)
{
	ex_pic_ready();
	while (!line(ibuff, size, true)) {
		if (yes("\nLeave this game? What you haven't saved is lost. (Y/N) ")) { strcpy(ibuff, "#quit"); return TRUE; }
		say("\n> ");
	}
	return TRUE;
}
char os_readchar(int millis)
{
	u32 from = ex_now(), n = millis <= 0 ? 0 : (u32)millis * 128 / 1000 + 1; int k;
	os_flush();
	ex_pic_ready();
	while (!ex_key_ready()) if (ex_now() - from >= n) return 0;
	k = ex_key();
	if (k == E_ESC && yes("\nLeave this game? (Y/N) ")) { StopGame(); return 0; }
	ex_lines = 0;
	return k > 0 && k < 127 ? (char)k : 0;
}
L9BOOL os_stoplist(void) { return ex_key_ready() ? (ex_key(), TRUE) : FALSE; }

/* ---------- files ---------- */
static char game[MAXNAME + 1];                  /* the game's file name without its extension */

/* asks for a file name. Without an extension it gets `ext`. An empty answer means `usual`, if there is one */
static bool ask_name(char *path, const char *what, const char *usual, const char *ext)
{
	char name[MAXNAME + 8];
	for (;;) {
		say(what);
		if (*usual) { say(" (Enter = "); say(usual); say(")"); }
		say(": ");
		if (!line(name, MAXNAME - 4, false)) return false;
		new_line();
		if (!*name) { if (!*usual) return false; strcpy(name, usual); }
		if (!strchr(name, '.')) strcat(name, ext);
		if (ex_path(path, name)) return true;
		say("That can't be a file name.\n");
	}
}
L9BOOL os_save_file(L9BYTE *Ptr, int Bytes)
{
	char path[MAX_PATH]; int e, fd;
	say("\n");
	do {
		if (!ask_name(path, "Save as", game, ".SAV")) return FALSE;
		if (strlen(path) < 4 || strcasecmp(path + strlen(path) - 4, ".SAV")) { say("A saved game has to end in .SAV.\n"); continue; }
		if ((fd = sys_open(path, 1)) < 0) break;
		sys_close(fd);
		if (yes("Replace the older saved game? (Y/N) ")) { say("\n"); break; }
		say("\n");
	} while (1);
	if ((e = ex_write(path, Ptr, (size_t)Bytes))) { say(ex_error(e)); say(".\n"); }
	return !e;
}
L9BOOL os_load_file(L9BYTE *Ptr, int *Bytes, int Max)
{
	char path[MAX_PATH]; u8 *data; size_t n; int e;
	say("\n");
	if (!ask_name(path, "Restore", game, ".SAV")) return FALSE;
	if ((e = ex_read(path, &data, &n))) { say(ex_error(e)); say(".\n"); return FALSE; }
	if (n > (size_t)Max) n = (size_t)Max;
	memcpy(Ptr, data, n);
	free(data);
	*Bytes = (int)n;
	return TRUE;
}
L9BOOL os_get_game_file(char *NewName, int Size)
{
	char path[MAX_PATH];
	if (!ask_name(path, "File of the next part", "", ".DAT")) return FALSE;
	if ((int)strlen(path) >= Size) return FALSE;
	strcpy(NewName, path);
	return TRUE;
}
void os_set_filenumber(char *NewName, int Size, int n)
{
	char *p = strrchr(NewName, '\\'); int i; (void)Size;
	if (!p) p = NewName;
	for (i = (int)strlen(p) - 1; i >= 0; i--) if (isdigit((unsigned char)p[i])) { p[i] = (char)('0' + n); return; }
}
FILE *os_open_script_file(void)
{
	char path[MAX_PATH];
	say("\n");
	return ask_name(path, "Script file", "", ".TXT") ? fopen(path, "rb") : NULL;
}
L9BOOL os_find_file(char *NewName)
{
	int fd = sys_open(NewName, 1);
	if (fd >= 0) sys_close(fd);
	return fd >= 0;
}

/* ---------- graphics: ex_pic.c shows ready-made pictures, so the engine draws no lines ---------- */
void os_cleargraphics(void) { }
void os_setcolour(int colour, int index) { (void)colour; (void)index; }
void os_drawline(int x1, int y1, int x2, int y2, int colour1, int colour2) { (void)x1; (void)y1; (void)x2; (void)y2; (void)colour1; (void)colour2; }
void os_fill(int x, int y, int colour1, int colour2) { (void)x; (void)y; (void)colour1; (void)colour2; }

/* ---------- the list of games ---------- */
#define MAXGAMES 200
#define SHOWN 17
static struct entry { char name[MAXNAME + 1]; bool folder; } list[MAXGAMES]; static int count;

/* games have no fixed extension, so everything is listed that can't be something else */
static bool is_game(const char *name)
{
	static const char *const not[] = { ".SAV", ".TMP", ".TXT", ".PIC", ".BIN", ".BIG", ".PNG", ".JPG", ".PDF", ".ZIP", ".NEX", ".BAT", ".SPR", ".L9P", ".NXI" };
	const char *dot = strrchr(name, '.');
	if (!strcasecmp(name, "PICTURE.DAT")) return false;
	for (unsigned i = 0; dot && i < sizeof not / sizeof *not; i++) if (!strcasecmp(dot, not[i])) return false;
	return true;
}
/* fills the list from ex_dir. In \LEVEL9\ itself every folder is a game, and so is a file that is not in a folder */
static void find_games(bool folders)
{
	char pattern[sizeof DIR + MAXNAME + 8], name[300]; int h = -1, r, i; u32 attr = 0; bool folder;
	count = 0;
	strcpy(pattern, ex_dir);
	strcat(pattern, "*.*");
	for (r = sys_findfirst(pattern, &h, name, &attr); r == 0; attr = 0, r = sys_findnext(h, name, &attr)) {
		folder = attr & 0x14;                   /* the OS says 5 for a folder and 1 for a file; 0x10 is the card's own mark */
		if ((u8)name[0] <= ' ' || strchr("._\xe5", name[0]) || strlen(name) > MAXNAME || count == MAXGAMES) continue;
		if (folder ? !folders : !is_game(name)) continue;
		for (i = count++; i && strcasecmp(name, list[i - 1].name) < 0; i--) list[i] = list[i - 1];
		strcpy(list[i].name, name);
		list[i].folder = folder;
	}
	if (h >= 0) sys_findclose(h);
}
static void row(int y, const char *s, int attr)
{
	ex_at(2, y);
	S.attr = attr;
	while (*s && S.x < COLS - 1) ex_putc((u8)*s++);
	S.attr = 7;
}
static void clear(void) { S.attr = 7; for (const char *s = "\033[2J"; *s; ) ex_putc(*s++); ex_at(0, 0); ex_lines = 0; word_n = 0; }

/* the player chooses from the list. true: list[*sel], false: its last line, `back` */
static bool choose(int *sel, const char *title, const char *none, const char *back)
{
	int top, i, k;
	if (*sel > count) *sel = count;
	S_edit = true;                              /* the page keys move in the list */
	ex_help("Up, down, page keys = choose   Enter = start");
	for (;;) {
		top = *sel - SHOWN / 2;
		if (top > count + 1 - SHOWN) top = count + 1 - SHOWN;
		if (top < 0) top = 0;
		clear();
		row(0, "Level 9 interpreter 5.3 for the EX-word", 3);
		row(1, "(c) 1996-2026 Glen Summers and contributors. GNU GPL version 2 or later.", 8);
		row(3, count ? title : none, count ? 3 : 12);
		for (i = top; i <= count && i < top + SHOWN; i++) {
			row(5 + i - top, i == *sel ? "> " : "  ", 9);
			ex_at(4, 5 + i - top);
			S.attr = i == *sel ? 9 : 7;
			for (const char *s = i < count ? list[i].name : back; *s; s++) ex_putc((u8)*s < ' ' || (u8)*s > 126 ? '?' : *s);
			S.attr = 7;
		}
		if (top) row(4, "  (more)", 8);
		if (top + SHOWN <= count) row(5 + SHOWN, "  (more)", 8);
		ex_at(2, 5 + *sel - top);
		k = ex_key();
		if (k == E_UP) *sel = *sel ? *sel - 1 : count;
		else if (k == E_DOWN) *sel = *sel < count ? *sel + 1 : 0;
		else if (k == E_PGUP || k == E_LEFT) *sel = *sel > SHOWN ? *sel - SHOWN : 0;
		else if (k == E_PGDN || k == E_RIGHT) *sel = *sel + SHOWN < count ? *sel + SHOWN : count;
		else if (k == 13) break;
		else if (k == E_ESC) { *sel = count; break; }
	}
	S_edit = false;
	ex_help(0);
	clear();
	return *sel < count;
}
/* the player chooses a game. Sets ex_dir and gives the name of the game's file, or 0 to go back to the launcher */
static const char *pick(void)
{
	static int sel; static char title[MAXNAME + 1]; int part;
	for (;;) {
		strcpy(ex_dir, DIR);
		find_games(true);
		if (!choose(&sel, "", "No games found. Put each game in a folder of its own in LEVEL9 on the card.", "[ Back to the launcher ]")) return 0;
		if (!list[sel].folder) return list[sel].name;
		strcpy(title, list[sel].name);
		strcat(ex_dir, title);
		strcat(ex_dir, "\\");
		find_games(false);
		part = 0;
		if (count == 1 || choose(&part, title, "There is no game file in this folder.", "[ Back to the games ]")) return list[part].name;
	}
}

/* ---------- start and end ---------- */
void _exit(int code) { ex_show(); ex_key(); ex_close(); E->exit(code); for (;;) ; }  /* the interpreter ran out of memory */

int big_main(const struct big_env *env)
{
	char path[MAX_PATH], *dot; const char *name;
	E = env;
	if (!ex_open()) return 1;
	srand(ex_now());
	while ((name = pick())) {
		strcpy(path, ex_dir);
		strcat(path, name);
		strcpy(game, name);
		if ((dot = strrchr(game, '.'))) *dot = 0;
		ex_forget();
		ex_pic_start();
		say("Looking for the game in ");
		say(path + sizeof DIR - 1);
		say(" ...");
		ex_show();
		if (LoadGame(path, NULL)) {
			clear();
			while (RunGame()) ;
			StopGame();
		}
		ex_pic_start();
		FreeMemory();
		say("\n[Press a key]");
		ex_key();
	}
	ex_close();
	return 0;
}
