/* ex_pic.c - the pictures. makecard.py puts all pictures of a game in one file, PICTURES.L9P, and says there how it is made up.
 * The multiple-choice games have other pictures for each part, so PICTURE2.L9P goes with GAMEDAT2.DAT.
 *
 * A picture is at the top of the screen, and the text has the lines below it. Without a file of pictures nothing changes. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "ex.h"
#include "../level9.h"

extern char LastGame[];                         /* level9.c: the path of the game file */
extern int l9textmode;
extern FILE *scriptfile;
void os_show_picture(int num);

#define WIDE 320
#define HIGH 256
#define NONE -1
struct entry { u16 num, w, h, colours; u32 at, size; };         /* as in the file */
static struct entry *list; static int count;
static char file[MAX_PATH];                     /* the file that `list` is from */
static char game[MAX_PATH];                     /* the game file that it was looked for with */
static struct { u16 pal[256]; u8 pix[WIDE * HIGH]; } pic;       /* unpacked: only `colours` colours, then the pixels right after them */
static struct entry now;                        /* what is in `pic` */
static int want, have;                          /* the picture that the game asked for, and the one in `pic` */
static bool game_on, player_on, titled;

/* ---------- raw deflate (RFC 1951) ---------- */
struct bits { const u8 *p, *end; u32 hold; int n; bool bad; };
static u32 take(struct bits *b, int n)
{
	u32 v;
	while (b->n < n) {
		if (b->p == b->end) { b->bad = true; return 0; }
		b->hold |= (u32)*b->p++ << b->n;
		b->n += 8;
	}
	v = b->hold & ((1u << n) - 1);
	b->hold >>= n;
	b->n -= n;
	return v;
}
struct codes { u16 many[16], sym[288]; };       /* how many codes there are of each length, and their symbols in order */
static void make_codes(struct codes *c, const u8 *len, int n)
{
	u16 at[16]; int i;
	memset(c->many, 0, sizeof c->many);
	for (i = 0; i < n; i++) c->many[len[i]]++;
	c->many[0] = 0;
	for (at[1] = 0, i = 1; i < 15; i++) at[i + 1] = at[i] + c->many[i];
	for (i = 0; i < n; i++) if (len[i]) c->sym[at[len[i]]++] = (u16)i;
}
static int symbol(struct bits *b, const struct codes *c)
{
	int len, code = 0, first = 0, at = 0;
	for (len = 1; len < 16; len++) {
		code |= (int)take(b, 1);
		if (code - first < c->many[len]) return c->sym[at + code - first];
		at += c->many[len];
		first = (first + c->many[len]) << 1;
		code <<= 1;
	}
	b->bad = true;
	return 256;
}
static bool unpack(u8 *to, size_t size, const u8 *from, size_t packed)
{
	static const u16 len_base[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
	static const u8 len_more[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
	static const u16 far_base[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
	static const u8 order[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
	static struct codes lit, far;
	struct bits b = { from, from + packed, 0, 0, false }; size_t at = 0, n, back; u8 len[320]; int i, s, nl, nf, nc; bool last;
	do {
		last = take(&b, 1);
		switch (take(&b, 2)) {
		case 0:
			b.hold = 0; b.n = 0;
			n = take(&b, 16);
			take(&b, 16);
			if (b.bad || n > (size_t)(b.end - b.p) || n > size - at) return false;
			memcpy(to + at, b.p, n);
			b.p += n; at += n;
			continue;
		case 1:
			for (i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
			make_codes(&lit, len, 288);
			memset(len, 5, 30);
			make_codes(&far, len, 30);
			break;
		case 2:
			nl = (int)take(&b, 5) + 257; nf = (int)take(&b, 5) + 1; nc = (int)take(&b, 4) + 4;
			if (nl > 286 || nf > 30) return false;
			memset(len, 0, 19);
			for (i = 0; i < nc; i++) len[order[i]] = (u8)take(&b, 3);
			make_codes(&lit, len, 19);
			for (i = 0; i < nl + nf && !b.bad; ) {
				s = symbol(&b, &lit);
				if (s < 16) { len[i++] = (u8)s; continue; }
				if (s > 18 || (s == 16 && !i)) return false;
				n = s == 16 ? 3 + take(&b, 2) : s == 17 ? 3 + take(&b, 3) : 11 + take(&b, 7);
				if ((int)n > nl + nf - i) return false;
				memset(len + i, s == 16 ? len[i - 1] : 0, n);
				i += (int)n;
			}
			if (b.bad) return false;
			make_codes(&far, len + nl, nf);
			make_codes(&lit, len, nl);
			break;
		default: return false;
		}
		while ((s = symbol(&b, &lit)) != 256) {
			if (s < 256) { if (at == size) return false; to[at++] = (u8)s; continue; }
			if ((s -= 257) > 28) return false;
			n = len_base[s] + take(&b, len_more[s]);
			if ((s = symbol(&b, &far)) > 29) return false;
			back = far_base[s] + take(&b, s < 4 ? 0 : s / 2 - 1);
			if (back > at || n > size - at) return false;
			for (; n; n--, at++) to[at] = to[at - back];
		}
		if (b.bad) return false;
	} while (!last);
	return at == size;
}

/* ---------- the file ---------- */
static bool open_list(const char *name)         /* in the game's folder */
{
	u8 head[8]; int fd, n; bool ok;
	strcpy(file, ex_dir);
	strcat(file, name);
	if ((fd = sys_open(file, 1)) < 0) return false;
	ok = sys_read(fd, head, 8) == 8 && !memcmp(head, "L9PC\0\1", 6);
	if (ok) {
		count = head[6] << 8 | head[7];
		n = count * (int)sizeof *list;
		list = malloc((size_t)n + 1);
		ok = list && sys_read(fd, list, n) == n;
	}
	sys_close(fd);
	if (!ok) { free(list); list = 0; count = 0; }
	return ok;
}
static void find_file(void)                     /* the game may have gone on to its next part */
{
	char name[] = "PICTURE1.L9P"; const char *p;
	if (!strcmp(game, LastGame)) return;
	strcpy(game, LastGame);
	free(list);
	list = 0; count = 0; have = NONE;
	for (p = game + strlen(game); p > game && p[-1] != '\\'; p--) if (isdigit((u8)p[-1])) {
		name[7] = p[-1];
		if (open_list(name)) return;
		break;
	}
	open_list("PICTURES.L9P");
}
static bool load(int num)                       /* into `pic` */
{
	int i, fd, n, got; u8 *packed; bool ok = false;
	for (i = 0; i < count && list[i].num != num; i++) ;
	if (i == count) return false;
	if (have == num) return true;
	have = NONE;
	now = list[i];
	if (!now.w || now.w > WIDE || !now.h || now.h > HIGH || !now.colours || now.colours > 256 || now.size > sizeof pic * 2) return false;
	if (!(packed = malloc(now.size + 1))) return false;
	if ((fd = sys_open(file, 1)) >= 0) {
		ok = sys_seek(fd, (int)now.at, 0) >= 0;
		for (n = 0; ok && n < (int)now.size; n += got) if ((got = sys_read(fd, packed + n, (int)now.size - n)) <= 0) ok = false;
		sys_close(fd);
	}
	ok = ok && unpack((u8 *)&pic, now.colours * 2u + now.w * now.h, packed, now.size);
	free(packed);
	if (ok) have = num;
	return ok;
}

/* ---------- on the screen ---------- */
static void put(void) { ex_picture(pic.pal, (const u8 *)(pic.pal + now.colours), now.w, now.h); }
static void show(void)
{
	if (scriptfile) return;                     /* #play: only the last one, when it is over */
	find_file();
	if (want == NONE || !game_on || !player_on || !count) { ex_top(0); return; }
	if (want == have && S_top) return;
	if (!load(want)) {
		/* some games ask for picture 0 where it is dark, others for pictures that never existed: then the last one stays */
		if (want || have == NONE) return;
		memset(&pic, 0, sizeof pic);
		have = 0;
	}
	if (ROWS - (now.h + 11) / 12 <= ex_lines + 1 && !S_top) ex_more();      /* the text that is there now may not fit below it */
	ex_top((now.h + 11) / 12);
	put();
}
static void title(void)                         /* the title picture has the whole screen until a key is pressed */
{
	titled = true;
	find_file();
	if (scriptfile || !player_on || !load(0)) return;
	ex_top(0);
	ex_show();
	ex_picture(pic.pal, (const u8 *)(pic.pal + now.colours), now.w, -now.h);
	ex_key_only();
	have = NONE;
	ex_redraw();
	os_show_picture(1);                         /* where the game starts. Knight Orc doesn't ask for it */
}
void ex_pic_start(void) { free(list); list = 0; count = 0; game[0] = 0; want = have = NONE; game_on = player_on = true; titled = false; ex_top(0); }
void ex_pic_ready(void) { static bool was; if (was && !scriptfile) show(); was = scriptfile; }
void ex_pic_key(void) { find_file(); if (count) { player_on = !player_on; show(); } }

void os_show_picture(int num) { want = num; show(); }           /* line-drawn in the original: games of versions 2 and 3 */
void os_show_bitmap(int num, int x, int y)
{
	(void)x; (void)y;
	if (!num && !titled) title();
	else os_show_picture(num);
}
void os_graphics(int mode) { (void)mode; game_on = l9textmode; show(); }        /* mode is 0 when the engine itself has no pictures */
