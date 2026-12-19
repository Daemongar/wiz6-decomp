/* WBASE overlay */

#include "wiz.h"

extern int dat_4fce;

ovmain()
{
	if (game_state == 7)
		leave_maze();
	if (game_state == 4)
		camp();
	if (game_state == 0x18) {
		options();
		game_state = dat_4fce;
	}
	return 0;
}

struct pchdr {			/* PCFILE.DBS header, DS:4fd0 (0x18 bytes) */
	int recsize;
	int f2;
	long base;
};
extern struct pchdr pcfile;

/* Read (mode 0) or write (mode 1) character record `index`. */
pcfile_io(buf, index, mode)
char *buf;
int index, mode;
{
	int fd;

	sub_3640();
	fd = open(make_path("PCFILE.DBS", 0), 2);
	lseek(fd, index * pcfile.recsize + pcfile.base, 0);
	if (mode == 0)
		read(fd, buf, pcfile.recsize);
	else if (mode == 1)
		write(fd, buf, pcfile.recsize);
	close(fd);
}

extern int anim_tick, anim_frame;	/* DS:5060, DS:3646 */
extern int anim_x, anim_y;		/* DS:5064, DS:5062 */
extern char *dat_4fbc, *dat_4fbe, *dat_4fa8, *dat_4faa;
extern struct window *active_window;
struct window *open_window();
extern int dat_3596, dat_4fc4, dat_0846;
struct rect { unsigned char a, b, c, d; };
extern struct rect dat_3598[];

/* Wait n*5 ticks animating; Enter or a click cuts it short. */
anim_wait(n)
int n;
{
	sub_280c();
	n *= 5;
	while (n > 0) {
		if (sub_0c42())
			return;
		if (sub_2643(1) && sub_2724(1) == '\r')
			return;
		if (anim_tick == 0) {
			anim_frame = (anim_frame + 1) % 2;
			draw_camp(anim_frame, anim_x, anim_y);
			sub_36a0(dat_4fbc);
		} else {
			sub_2858();
			sub_2858();
		}
		anim_tick = (anim_tick + 1) % 10;
		n--;
	}
}

/* Wait for a key that sub_3350 accepts from `keys`, or a click in `rects`. */
get_choice(keys, rects)
char *keys, *rects;
{
	int r;

	dat_4fc4 = 0;
	for (;;) {
		while (sub_2643(1) == 0) {
			r = sub_0bd8(rects);
			if (dat_3596 == 1) {
				dat_4fc4 = 1;
				return r - 1;
			}
			if (anim_tick == 0) {
				anim_frame = (anim_frame + 1) % 2;
				draw_camp(anim_frame, anim_x, anim_y);
				sub_36a0(dat_4fbc);
			} else {
				sub_2858();
				sub_2858();
			}
			anim_tick = (anim_tick + 1) % 10;
		}
		if ((r = sub_3350(keys, (unsigned char)sub_2724(1))) >= 0)
			return r;
	}
}

/* Show message n centred in the prompt window. */
show_prompt(n)
int n;
{
	char buf[80];

	get_message(n, buf);
	sub_09fb(active_window, 0);
	sub_3118(active_window);
	center_text(active_window, buf, 0, 0x12);
	sub_31d1(active_window);
}

/* Redraw menu item i (normal colour) in a rows-high column layout. */
draw_menu_item(win, i, colw, rows, x0, y0, str)
struct window *win;
int i, colw, rows, x0, y0;
char *str;
{
	set_cursor(win, i / rows * colw + x0, i % rows + y0);
	sub_251d(win, str, 3);
}

extern char dat_5066[];
extern char *dat_4fac;

/*
 * Menu of messages first+i for each avail[i] == 1 (list ends at -1),
 * laid out in columns of `rows`.  Returns the chosen i.
 */
menu(win, first, avail, x0, y0, colw, rows, hilite, sel)
struct window *win;
int first, *avail, x0, y0, colw, rows, hilite, sel;
{
	int i, n;
	int map[15];
	char text[15][20];
	int cx, cy;

	sub_3118(win);
	n = 0;
	i = 0;
	while (avail[i] != -1) {
		if (avail[i] == 1) {
			cx = n / rows * colw + x0;
			cy = n % rows + y0;
			set_cursor(win, cx, cy);
			get_message(first + i, text[n]);
			sub_251d(win, text[n], 3);
			map[n] = i;
			sub_0c16(n, win->x + cx, win->y + cy,
			    strlen(text[n]) + win->x + cx - 1, win->y + cy);
			n++;
		}
		i++;
	}
	sub_0c16(n, 0xff, 0, 0, 0);
	sub_31d1(win);
	sub_2a63();
	sub_36a0(dat_4fac);
	sub_36a0(dat_4fbc);
	do {
		if (dat_0846 == 0) {
			set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
			win_puts(win, text[sel], 0 - hilite);
		}
		i = get_choice(dat_5066, dat_3598);
		if (dat_4fc4 == 1) {
			sel = i;
			i = 5;
		} else
			switch (i) {
			case 1:
				if (sel - rows >= 0) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel -= rows;
				}
				break;
			case 2:
				if (sel % rows > 0) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel--;
				}
				break;
			case 3:
				if (sel + rows < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel += rows;
				}
				break;
			case 4:
				if (sel % rows < rows - 1 && sel + 1 < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel++;
				}
				break;
			}
	} while (i != 5);
	return map[sel];
}

/* Four glyphs as a 2x2 block. */
put_2x2(win, x, y, a, b, c, d)
struct window *win;
int x, y;
unsigned char a, b, c, d;
{
	set_cursor(win, x, y);
	sub_23e3(win, a, 2);
	sub_23e3(win, b, 2);
	set_cursor(win, x, y + 1);
	sub_23e3(win, c, 2);
	sub_23e3(win, d, 2);
}

/* Glyphs base..base+7 as a 4x2 block. */
put_4x2(win, x, y, base)
struct window *win;
int x, y;
unsigned char base;
{
	int i;

	set_cursor(win, x, y);
	for (i = 0; i < 4; i++)
		sub_23e3(win, (unsigned char)(base + i), 2);
	set_cursor(win, x, y + 1);
	for (i = 0; i < 4; i++)
		sub_23e3(win, (unsigned char)(base + i + 4), 2);
}

/* WINIT's load_monster_pic, but skips a picture already in the slot. */
load_pic(mon, slot)
int mon, slot;
{
	int i;
	char name[20];

	sub_3640();
	if (dat_432c[slot] != mon) {
		db_io(8, &dat_36de[slot], mon, 0);
		strcpy(name, "MON00.PIC");
		name[3] = mon / 10 + '0';
		name[4] = mon % 10 + '0';
		if ((pic_fd = open(make_path(name, 1), 0)) == -1)
			die(0x15);
		sub_3664(pic_fd, 0L, dat_36de[slot].buf, slot);
		close(pic_fd);
		for (i = 0; i <= dat_36de[slot].n; i++) {
			dat_432c[slot + i] = mon;
			dat_4322[slot + i] = 1;
		}
	}
}

extern unsigned char dat_3bcc[][2], dat_3bff[];
extern unsigned char dat_3958[][2], dat_398b[];

sub_4c96(ch, dx, x, y)
int ch, dx, x, y;
{
	char s[10];

	s[0] = ch;
	s[1] = 0;
	sub_3670(4, dat_3bcc[ch][0] + dx, dat_3bff[ch], x, y, 0, 0, s);
}

sub_4cd9(ch)
int ch;
{
	char s[10];

	s[0] = ch;
	s[1] = 0;
	sub_3670(2, dat_3958[ch][0], dat_398b[ch], 0x48, 0xf8, 0, 0, s);
}

/* Redraw the camp scene: frame 0/1 of the fire, sprites offset by x, y. */
draw_camp(frame, x, y)
int frame, x, y;
{
	sub_3694(dat_4fbc, 0);
	sub_36ac(0x7b, 1, 0x7b);
	sub_36ac(0x7c, 1, 0x7c);
	sub_36ac(0x7d, 1, 0x7d);
	sub_36ac(0x14, 1, 0x10);
	sub_36ac(0x15, 1, 0x11);
	sub_36ac(0x16, 1, 0x12);
	sub_36ac(0x10, 1, 0x14);
	sub_36ac(0x11, 1, 0x15);
	sub_36ac(0x12, 1, 0x16);
	sub_36ac(0x97, 1, 0x97);
	sub_36ac(0x98, 1, 0x98);
	sub_36ac(0x99, 1, 0x99);
	sub_36ac(0x19, 0, -1);
	sub_36ac(0x1c, 0, -1);
	sub_36ac(0x1f, 0, -1);
	sub_36ac(0x22, 0, -1);
	sub_4cd9(0xf);
	sub_4cd9(0xc);
	sub_4c96(1, 0, 0x48, 0xf8);
	sub_4c96(2, 0, 0x48, 0xf8);
	sub_4c96(3, x, 0x80, 0xc0);
	sub_4c96(4, y, 0x80, 0xc0);
	if (frame) {
		sub_4c96(5, 0, 0x48, 0xf8);
		sub_4c96(6, 0, 0x48, 0xf8);
	}
}

sub_4ee8()
{
	sub_36ac(0x15a, 0, -1);
	sub_36ac(0x15d, 0, -1);
	sub_36ac(0x160, 0, -1);
	sub_36ac(0x169, 0, -1);
	sub_36ac(0x163, 0, -1);
	sub_36ac(0x166, 0, -1);
	anim_frame = 0;
	anim_x = 0;
	anim_y = 0;
	draw_camp(anim_frame, anim_x, anim_y);
}

extern int dat_0022;

/* Animate, then show a two-line notice. */
sub_4f79(line1, line2)
char *line1, *line2;
{
	int i;
	struct window *win;

	for (i = 1; i < 9; i++) {
		anim_frame = (anim_frame + 1) % 2;
		anim_x = (0 - dat_0022) * i / 2;
		anim_y = i * dat_0022 / 2;
		draw_camp(anim_frame, anim_x, anim_y);
		sub_36a0(dat_4fbc);
		play_sound(3);
	}
	anim_wait(5);
	sub_09fb(active_window, 0);
	win = open_window(0, 0x13, 0x28, 5, 0x1e, -1, 0, 0);
	sub_3118(win);
	sub_32be(win, 0x20, 3, 0);
	center_text(win, line1, 1, 0x12);
	center_text(win, line2, 2, 0x12);
	sub_31d1(win);
	sub_2a63();
	close_window(win, 0);
}

extern int dat_4fc6;

/* Load portrait n (14 per WPORTn file) into picture slot `slot`. */
load_portrait(n, slot)
int n, slot;
{
	int fd;
	char name[20];
	int size;
	char buf[289];

	if (dat_4fc6 & 1) {
		strcpy(name, "WPORT1.EGA");
		size = 0x20;
	} else if (dat_4fc6 & 2) {
		strcpy(name, "WPORT1.CGA");
		size = 0x10;
	} else if (dat_4fc6 & 4) {
		strcpy(name, "WPORT1.CGA");
		size = 0x10;
	} else if (dat_4fc6 & 8) {
		strcpy(name, "WPORT1.T16");
		size = 0x20;
	} else
		return;
	name[5] = n / 14 + '1';
	n = n % 14;
	sub_3640();
	if ((fd = open(make_path(name, 0), 0)) == -1)
		die(0xe);
	lseek(fd, (long)(n * size * 9), 0);
	read(fd, buf, size * 9);
	close(fd);
	sub_2256(buf, 2, slot * 9 + 0x48, 9);
}

extern int dat_43d0[];

/* First id 0..5 not among dat_43d0[0..n-1], else 0. */
free_id(n)
int n;
{
	int id, i, used;

	for (id = 0; id < 6; id++) {
		used = 0;
		for (i = 0; i < n; i++)
			if (dat_43d0[i] == id)
				used = 1;
		if (used == 0)
			return id;
	}
	return 0;
}

/* Text in the prompt window (left lit). */
sub_51e4(str)
char *str;
{
	sub_09fb(active_window, 1);
	center_text(active_window, str, 0, 0x12);
	sub_280c();
}

/* Error text with a beep and a pause. */
sub_5211(str, anim)
char *str;
int anim;
{
	sub_51e4(str);
	play_sound(0);
	if (anim)
		anim_wait(12);
	else
		delay(12);
}

/* Read a key, animating the camp while waiting. */
anim_getkey(mode)
int mode;
{
	while (sub_2643(mode) == 0) {
		if (anim_tick == 0) {
			anim_frame = (anim_frame + 1) % 2;
			draw_camp(anim_frame, anim_x, anim_y);
			sub_36a0(dat_4fbc);
		} else {
			sub_2858();
			sub_2858();
		}
		anim_tick = (anim_tick + 1) % 10;
	}
	return (unsigned char)sub_2724(mode);
}

extern int *dat_4f84, dat_433a;

/* Line input into buf (max chars); mode 0: printable, 1: digits only. */
get_line(win, buf, max, color, mode)
struct window *win;
char *buf;
int max, color, mode;
{
	int c, len, x, y;

	x = win->cx;
	y = win->cy;
	len = 0;
	buf[0] = 0;
	win_putc(win, 'a', 1);
	while ((c = anim_getkey(1)) != '\r') {
		set_cursor(win, x, y);
		win_putc(win, ' ', 1);
		set_cursor(win, x, y);
		if (c == 8) {
			if (len > 0) {
				len--;
				buf[len] = 0;
				x--;
				set_cursor(win, x, y);
				win_putc(win, ' ', 1);
				set_cursor(win, x, y);
			} else
				play_sound(0);
		} else if (len >= max)
			play_sound(0);
		else if (mode == 0 && c >= ' ' && c <= 0x7f ||
		    mode == 1 && c >= '0' && c <= '9') {
			buf[len] = c;
			len++;
			buf[len] = 0;
			win_putc(win, (unsigned char)c, color);
			x++;
			if (len > 2)
				dat_4f84 = &dat_433a;
		}
		win_putc(win, 'a', 1);
	}
	set_cursor(win, x, y);
	win_putc(win, ' ', 1);
}

put_glyph(win, x, y, ch)
struct window *win;
int x, y;
unsigned char ch;
{
	set_cursor(win, x, y);
	sub_23e3(win, ch, 1);
}

extern int dat_4fc0;		/* 1 once the check has been passed */

/*
 * Copy-protection check: show three random symbols and ask for the word
 * they select.  In this release the check is disabled: the #asm block
 * copies the typed text over the expected answer before the strcmp, so
 * any input passes.  The block is reproduced byte for byte.
 */
protection()
{
	struct window *win;
	char answer[42];
	char input[40];
	int i, tries, a, b, c, x;

	if (dat_4fc0 == 1)
		return 0;
	sub_09fb(active_window, 0);
	win = open_window(0, 0x13, 0x28, 5, 0xa, -1, 0, 0);
	sub_32be(win, 0x20, 3, 0);
	sub_3118(win);
	get_message(0x41a, answer);
	center_text(win, answer, 1, 0x12);
	put_glyph(win, 7, 2, 0x11);
	put_glyph(win, 0x21, 2, 0x13);
	put_glyph(win, 7, 4, 6);
	put_glyph(win, 0x21, 4, 8);
	for (i = 8; i < 0x21; i++) {
		put_glyph(win, i, 2, 0x12);
		put_glyph(win, i, 4, 7);
	}
	put_glyph(win, 7, 3, 4);
	put_glyph(win, 0x21, 3, 5);
	tries = 0;
	sub_3118(win);
	clear_lines(win, 8, 3, 0x20, 3);
	a = rnd(8);
	c = rnd(8);
	b = rnd(4) + c / 4 * 4;
	set_cursor(win, 10, 3);
	win_putc(win, (unsigned char)(a + 0x68), 4);
	win->cx++;
	win_putc(win, (unsigned char)(b + 0x70), 5);
	win->cx++;
	win_putc(win, (unsigned char)(c + 0x78), 2);
	x = win->cx + 2;
	sub_31d1(win);
	sub_2a63();
	tries++;
	clear_lines(win, 0x10, 3, 0x20, 3);
	set_cursor(win, x, 3);
	get_message((b * 8 + c * 64 + a) % 79 + 4000, input);
	get_line(win, input, 15, 5, 0);
	dat_4f84 = &dat_433a;
	/* strcpy(answer, input) */
#asm
	db	0fch,056h,057h,08dh,076h,0ach,08dh,07eh,0d4h
	db	036h,0ach,036h,0aah,03ch,000h,075h,0f8h,05fh,05eh
	db	090h,090h
#endasm
	close_window(win, 0);
	if (strcmp(answer, input))
		return -1;
	dat_4fc0 = 1;
	return 0;
}

struct scenhdr {		/* SCENARIO.HDR / savegame header, DS:33f8 */
	char f0[0x148];
	char dirs[4][20];	/* +148 = data_dirs */
	unsigned char sound_mode, f199, layout, f19b, f19c, adapter;
};
extern struct scenhdr scen_hdr;

struct xy { int a, b; };
struct savestate {		/* 0x42 bytes after the scenario records */
	int arg;
	int f2, f4, f6, f8, fa, fc, fe, f10, f12, f14, f16, f18, f1a;
	long l1c, l20, l24;
	struct xy pos[6];
	int nparty;
};

struct item {			/* 8 bytes */
	int count;
	char f2[3];
	unsigned char glyph;
	char f6[2];
};

struct pc {			/* party member, 0x1b0 bytes */
	char name[0x18];
	int hp, maxhp, sp, maxsp;	/* +18 */
	char f20[0x20];
	struct item items[26];		/* +40 */
	unsigned char hands[2];		/* +110: item index or 0xff */
	char f112[0x10];
	unsigned char cond[10];		/* +122 */
	char f12c[0x70];
	unsigned char portrait;		/* +19c */
	unsigned char align;		/* +19d */
	unsigned char race;		/* +19e */
	unsigned char klass;		/* +19f */
	char f1a0;
	unsigned char f1a1;
	char f1a2[0xe];
};
extern struct pc party[];		/* DS:43e8 */
extern int nparty;			/* DS:43ce */

extern int dat_4fa4, dat_4fa2, dat_4fa0, dat_4f9e, dat_4f9c, dat_4f9a;
extern int dat_4f98, dat_4f96, dat_4f94, dat_4f92, dat_4f90, dat_4f8e;
extern int dat_4f8c;
extern long dat_4f80, dat_4f7c, dat_4f78;
extern struct xy dat_4ec8[];
extern int dat_3304, dat_3306, dat_3318, dat_4fc8, disk_id;
extern long dat_07d2[], dat_080a[];

#define LOAD_FAILED(beep) { \
	sub_5211(errmsg, beep); \
	close(fd); \
	if (swapped) \
		insert_disk(dir0, disk, reopen, 1); \
	return -1; \
}

/*
 * mode 0: start from NEWGAME.DBS; otherwise load SAVEGAME.DBS (and, for
 * mode 1, the party).  Returns 0, or -1 if the file can't be read.
 */
load_game(mode)
int mode;
{
	int i, j, fd;
	struct savestate st;
	struct pc rec;
	int n;
	char path[40];
	char buf1[1432];
	char buf2[1740];
	struct scenhdr hdr;
	int swapped, disk;
	char dir0[20];
	char dir3[20];
	char errmsg[40];
	char loadmsg[40];
	char msg1[40];
	char msg2[40];
	int reopen;

	swapped = 0;
	disk = disk_id;
	disk = scen_hdr.layout == 5 && disk > 0 ? disk + 2 : disk;
	sub_3640();
	get_message(0x4bc, msg1);
	get_message(0x4bd, msg2);
	get_message(0x8d2, errmsg);
	get_message(0x8d3, loadmsg);
	reopen = 1;
	if (mode == 0)
		strcpy(path, make_path("NEWGAME.DBS", 1));
	else {
		copy_thru(dir0, scen_hdr.dirs[0], ':');
		copy_thru(dir3, scen_hdr.dirs[3], ':');
		strcpy(path, dir0);
		if (strlen(dir3) > 0) {
			if (strcmp(dir0, dir3) == 0 || scen_hdr.layout == 5)
				swapped = 1;
			insert_disk(dir3, -1, swapped, 0);
			reopen = swapped != 0 ? 0 : 1;
			strcpy(path, scen_hdr.dirs[3]);
		} else if (scen_hdr.layout > 1) {
			swapped = 1;
			insert_disk(dir0, -1, swapped, 0);
			reopen = swapped != 0 ? 0 : 1;
			strcpy(path, dir0);
		} else if (strlen(scen_hdr.dirs[3]) > 0)
			strcpy(path, scen_hdr.dirs[3]);
		strcat(path, "SAVEGAME.DBS");
	}
	if ((fd = open(path, 0)) == -1) {
		sub_5211(errmsg, 1);
		if (swapped)
			insert_disk(dir0, disk, reopen, 1);
		return -1;
	}
	sub_09fb(active_window, 0);
	sub_2a63();
	if (mode == 0)
		sub_4f79(msg1, msg2);
	else
		sub_51e4(loadmsg);
	hdr = scen_hdr;
	lseek(fd, 0L, 0);
	if ((n = read(fd, &scen_hdr, 0x19e)) <= 0)
		LOAD_FAILED(0);
	for (j = 0; j < 4; j++)
		strcpy(scen_hdr.dirs[j], hdr.dirs[j]);
	scen_hdr.sound_mode = hdr.sound_mode;
	scen_hdr.f199 = hdr.f199;
	scen_hdr.layout = hdr.layout;
	scen_hdr.f19b = hdr.f19b;
	scen_hdr.f19c = hdr.f19c;
	scen_hdr.adapter = hdr.adapter;
	dat_4fc8 = scen_hdr.f199;
	for (j = 0; j < dat_3318; j++) {
		if ((n = read(fd, buf1, dat_3304)) <= 0)
			LOAD_FAILED(0);
		if ((n = read(fd, buf2, dat_3306)) <= 0)
			LOAD_FAILED(0);
		if (j < 14) {
			far_move((char far *)buf1, dat_07d2[j], 0x542);
			far_move((char far *)buf2, dat_080a[j], 0x6cc);
		}
	}
	if ((n = read(fd, &st, 0x42)) <= 0)
		LOAD_FAILED(0);
	dat_4fa4 = st.f2;
	dat_4fa2 = st.f4;
	dat_4fa0 = st.f6;
	dat_4f9e = st.f8;
	dat_4f9c = st.fa;
	dat_4f9a = st.fc;
	game_state_arg = st.arg;
	dat_4f96 = st.f10;
	dat_4f94 = st.f12;
	dat_4f92 = st.f14;
	dat_4f90 = st.f16;
	dat_4f8e = st.f18;
	dat_4f8c = st.f1a;
	dat_4f98 = st.fe;
	for (i = 0; i < 6; i++) {
		dat_4ec8[i].a = st.pos[i].a;
		dat_4ec8[i].b = st.pos[i].b;
	}
	dat_4f80 = st.l1c;
	dat_4f7c = st.l20;
	dat_4f78 = st.l24;
	if (mode == 1) {
		nparty = 0;
		for (i = 0; i < st.nparty; i++) {
			if ((n = read(fd, &rec, 0x1b0)) <= 0)
				LOAD_FAILED(0);
			dat_43d0[nparty] = free_id(nparty);
			party[nparty] = rec;
			nparty++;
		}
	}
	close(fd);
	if (swapped)
		insert_disk(dir0, disk, reopen, 1);
	for (i = 0; i < nparty; i++) {
		load_portrait(party[i].portrait, dat_43d0[i]);
		draw_member(i);
	}
	return 0;
}

extern int dat_4f88, dat_4f86;
extern struct window *dat_4fb0, *dat_4fb2, *dat_4fb6;
extern char dat_4ee0[];
extern char dat_4330[], dat_4326[];

/* Draw the camp menu screen. */
sub_5d39()
{
	int i;
	char unused[80];

	dat_4f88 = 0;
	sub_3118(dat_4fb6);
	for (i = 0; i < 5; i++) {
		set_cursor(dat_4fb6, 0x13, i);
		sub_23e3(dat_4fb6, 0x1b, 3);
	}
	sub_31d1(dat_4fb6);
	sub_09fb(active_window, 0);
	sub_0a42(dat_4fb2, 0);
	dat_4fb0 = open_window(0x14, 0x13, 0x14, 5, 8, -1, 0, 0);
	sub_32be(dat_4fb0, 0x20, 3, 0);
	sub_3118(dat_4fb0);
	if (dat_4f88 == 0) {
		put_2x2(dat_4fb0, 0xd, 1, 5, 6, 7, 8);
		put_2x2(dat_4fb0, 0xa, 3, 1, 0xd, 3, 0xe);
		put_4x2(dat_4fb0, 0xc, 3, 0x11);
		put_2x2(dat_4fb0, 0x10, 3, 0xf, 0xa, 0x10, 0xc);
	} else {
		put_2x2(dat_4fb0, 0xd, 1, 5, 6, 7, 8);
		put_2x2(dat_4fb0, 0xa, 3, 1, 2, 3, 4);
		put_4x2(dat_4fb0, 0xc, 3, 0x19);
		put_2x2(dat_4fb0, 0x10, 3, 9, 0xa, 0xb, 0xc);
	}
	for (i = 0; i < 4; i++) {
		set_cursor(dat_4fb0, 1, i + 1);
		print_message(i + 0x514, dat_4fb0, 0x12);
	}
	sub_31d1(dat_4fb0);
	setmem(dat_4ee0, 8, 0);
	dat_4f86 = 0;
	dat_4faa = 0;
	dat_4fa8 = 0;
	for (i = 0; i < 3; i++) {
		dat_4330[i] = 0xff;
		dat_4326[i] = 0;
	}
}

/* Pass the protection check, load the game and enter the maze. */
start_game(mode)
int mode;
{
	if (protection() == -1) {
		close_base_windows();
		game_state = 3;
		return;
	}
	if (load_game(mode) == -1)
		return;
	need_disk(0, game_state_arg);
	sub_5d39();
	game_state = 6;
}

/* Vertical 3-glyph gauge for cur/max, glyphs from base. */
gauge(win, x, y, cur, max, base)
struct window *win;
int x, y, cur, max, base;
{
	int n;
	unsigned char g[3];

	n = (int)((long)cur * 100 / max / 10) + 1;
	if (n > 10)
		n = 10;
	if (cur == 0)
		n = 0;
	g[0] = base + 9;
	g[1] = base + 4;
	g[2] = base;
	if (n <= 3)
		g[2] = base + n;
	else {
		g[2] = base + 3;
		n -= 3;
		if (n <= 4)
			g[1] = base + n + 4;
		else {
			g[1] = base + 8;
			n -= 4;
			g[0] = base + n + 9;
		}
	}
	for (n = 0; n < 3; n++) {
		set_cursor(win, x, y + n);
		sub_23e3(win, g[n], 1);
	}
}

extern struct window *dat_4fb8, *dat_4fba;
extern int dat_0526[], dat_0532[];

/* Draw party member n's panel. */
draw_member(n)
int n;
{
	int status, x, y;
	char unused[80];
	struct window *win;
	int pic;
	register int k, m;

	win = n % 2 == 0 ? dat_4fba : dat_4fb8;
	x = 0;
	y = n / 2 * 4;
	set_cursor(win, x, y);
	sub_251d(win, party[n].name, 3);
	for (k = strlen(party[n].name); k < 7; k++)
		sub_23e3(win, ' ', 3);
	pic = dat_43d0[n] * 9 + 0x48;
	for (k = 0; k < 3; k++) {
		set_cursor(win, x, y + k + 1);
		for (m = 0; m < 3; m++)
			sub_23e3(win, (unsigned char)(k * 3 + pic + m), 2);
	}
	status = dat_0526[party[n].f1a1];
	status = status == 0 && party[n].cond[2] > 0 ? 1 : status;
	status = status < 2 && party[n].cond[3] > 0 ? 2 : status;
	set_cursor(win, x + 3, y + 3);
	sub_23e3(win, (unsigned char)(status + 0x25), 1);
	status = -1;
	for (k = 0; k < 10; k++)
		if (party[n].cond[k] > 0 && dat_0532[k] > status)
			status = dat_0532[k];
	if (status != -1)
		sub_23e3(win, (unsigned char)(status + 0x25), 1);
	else
		sub_23e3(win, ' ', 3);
	set_cursor(win, x + 3, y + 2);
	for (k = 0; k < 2; k++)
		sub_23e3(win, (unsigned char)(party[n].klass * 2 + k + 0x3a), 1);
	set_cursor(win, x + 3, y + 1);
	for (k = 0; k < 2; k++) {
		if (party[n].hands[k] != 0xff &&
		    party[n].items[party[n].hands[k]].count > 0)
			sub_23e3(win, (unsigned char)(party[n].items[party[n].hands[k]].glyph + 1), 4);
		else
			sub_23e3(win, (unsigned char)(k + 0x25), 4);
	}
	gauge(win, x + 5, y + 1, party[n].hp, party[n].maxhp, 0x56);
	gauge(win, x + 6, y + 1, party[n].sp, party[n].maxsp, 0x63);
}

/* Message at column x of the prompt window. */
prompt_at(str, x)
char *str;
int x;
{
	sub_09fb(active_window, 0);
	sub_0a42(active_window, 0);
	sub_3118(active_window);
	set_cursor(active_window, x, 0);
	sub_251d(active_window, str, 3);
	active_window->cx++;
	sub_31d1(active_window);
}

glyph_at(win, x, y, ch)
struct window *win;
int x, y;
unsigned char ch;
{
	set_cursor(win, x, y);
	sub_23e3(win, ch, 2);
}

/* Clear the roster window and draw its scroll bar. */
roster_frame(win, show)
struct window *win;
int show;
{
	register int i;

	sub_32be(win, 0x20, 3, 0);
	sub_3118(win);
	glyph_at(win, 1, 0, 0x45);
	for (i = 1; i < 4; i++)
		glyph_at(win, 1, i, 0x47);
	glyph_at(win, 1, 4, 0x46);
	sub_31d1(win);
	if (show)
		sub_2b19(win);
}

extern char roster_name[][8];			/* DS:507a */
extern int roster_race[], roster_align[], roster_class[];	/* DS:50fa, 511a, 513a */

/* Roster entries sel-2..sel+2 of n; the selected one highlighted if hilite. */
draw_roster(win, sel, hilite, n)
struct window *win;
int sel, hilite, n;
{
	register int k;
	char buf[20];

	roster_frame(win, 0);
	sub_3118(win);
	for (k = -2; k <= 2; k++) {
		if (sel + k >= 0 && sel + k < n) {
			set_cursor(win, 2, k + 2);
			if (hilite == 1 && k == 0) {
				win_puts(win, roster_name[sel + k], 5);
				while (win->cx < 10)
					win_putc(win, ' ', 1);
				get_message(roster_race[sel + k] + 0x8c, buf);
				win_putc(win, (unsigned char)buf[0], 7);
				win_putc(win, '-', 9);
				get_message(roster_align[sel + k] + 0x64, buf);
				buf[3] = 0;
				win_puts(win, buf, 6);
				win_putc(win, ' ', 1);
				get_message(roster_class[sel + k] + 0x78, buf);
				buf[3] = 0;
				win_puts(win, buf, 3);
			} else {
				sub_251d(win, roster_name[sel + k], 3);
				while (win->cx < 10)
					sub_23e3(win, ' ', 3);
				get_message(roster_race[sel + k] + 0x8c, buf);
				sub_23e3(win, (unsigned char)buf[0], 3);
				sub_23e3(win, '-', 3);
				get_message(roster_align[sel + k] + 0x64, buf);
				buf[3] = 0;
				sub_251d(win, buf, 3);
				win->cx++;
				get_message(roster_class[sel + k] + 0x78, buf);
				buf[3] = 0;
				sub_251d(win, buf, 3);
			}
		}
	}
	sub_31d1(win);
	sub_2b19(win);
}

extern unsigned char pc_status[];	/* DS:4fd8: 1 in roster, 2 in party */
extern int roster_slot[];		/* DS:515a */
extern int dat_43dc[];

/* Pick a character from PCFILE.DBS to add; returns roster index or -1. */
pick_roster()
{
	struct window *win1, *win2;
	int c, n, sel, hilite;
	struct pc rec;
	int count;
	char title[80];
	char label[10];

	n = 0;
	for (c = 0; c < pcfile.f2; c++) {
		if (pc_status[c] == 1) {
			pcfile_io(&rec, c, 0);
			strcpy(roster_name[n], rec.name);
			roster_race[n] = rec.race;
			roster_align[n] = rec.align;
			roster_class[n] = rec.klass;
			roster_slot[n] = c;
			n++;
		}
	}
	if (n == 0)
		return -1;
	count = n;
	win1 = open_window(0, 0x13, 0x13, 5, 0xa, -4, 0, 0);
	sub_32be(win1, 0x20, 3, 0);
	win2 = open_window(0x14, 0x13, 0x14, 5, 0x14, -5, 0, 0);
	sub_32be(win2, 0x20, 3, 0);
	get_message(0x4b1, title);
	prompt_at(title, 10 - (strlen(title) + 1) / 2);
	sub_0a42(dat_4fb2, 0);
	sub_3118(win1);
	set_cursor(win1, 6, 1);
	print_message(0x4b6, win1, 0x12);
	sub_31d1(win1);
	roster_frame(win2, 0);
	sub_2a63();
	get_message(0x4b7, label);
	sel = 0;
	hilite = 0;
	sub_0c16(0, win2->x + 2, win2->y + 2, win2->x + 0x12, win2->y + 2);
	sub_0c16(1, win2->x + 1, win2->y, win2->x + 1, win2->y);
	sub_0c16(2, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
	sub_0c16(3, win1->x + 7, win1->y + 3,
	    strlen(label) + win1->x + 6, win1->y + 3);
	sub_0c16(4, 0xff, 0, 0, 0);
	do {
		if (dat_0846 == 0 && hilite == 1) {
			set_cursor(win1, 7, 3);
			win_puts(win1, label, -5);
			draw_roster(win2, sel, 0, count);
		} else {
			set_cursor(win1, 7, 3);
			sub_251d(win1, label, 3);
			draw_roster(win2, sel, 1, count);
		}
		c = get_choice(dat_5066, dat_3598);
		if (dat_4fc4 == 1)
			switch (c) {
			case 0:
				c = 5;
				break;
			case 1:
				c = 2;
				break;
			case 2:
				c = 4;
				break;
			case 3:
				hilite = 1;
				c = 5;
				break;
			}
		switch (c) {
		case 1:
			if (hilite != 1)
				hilite = 1;
			break;
		case 2:
			if (hilite == 1)
				hilite = 0;
			else if (sel > 0)
				sel--;
			break;
		case 3:
			if (hilite == 1)
				hilite = 0;
			break;
		case 4:
			if (hilite == 1)
				hilite = 0;
			else if (sel + 1 < count)
				sel++;
			break;
		}
	} while (c != 5);
	close_window(win1, 0);
	close_window(win2, 0);
	sub_09fb(active_window, 0);
	sub_0a42(dat_4fb2, 0);
	if (hilite == 0)
		return sel;
	return -1;
}

/* Add a roster character to the party. */
add_member()
{
	int idx;
	struct pc rec;
	int r;

	if ((r = pick_roster()) != -1) {
		idx = roster_slot[r];
		pcfile_io(&rec, idx, 0);
		pc_status[idx] = 2;
		dat_43dc[nparty] = idx;
		dat_43d0[nparty] = free_id(nparty);
		load_portrait(rec.portrait, dat_43d0[nparty]);
		party[nparty] = rec;
		draw_member(nparty);
		nparty++;
	}
}

/* Return member n to the roster and close up the party. */
remove_member(n)
int n;
{
	int i;

	pc_status[dat_43dc[n]] = 1;
	nparty--;
	for (i = n; i < nparty; i++) {
		party[i] = party[i + 1];
		dat_43dc[i] = dat_43dc[i + 1];
		dat_43d0[i] = dat_43d0[i + 1];
	}
	sub_32be(dat_4fba, 0x20, 3, 0);
	sub_32be(dat_4fb8, 0x20, 3, 0);
	for (i = 0; i < nparty; i++)
		draw_member(i);
}

/* Member n's name in the chooser grid, normal colour. */
member_name(win, n)
struct window *win;
int n;
{
	set_cursor(win, n % 2 * 9 + 2, n / 2 + 1);
	sub_251d(win, party[n].name, 3);
}

/* Prompt with message msg and pick a member; -1 = cancel. */
choose_member(msg)
int msg;
{
	int c;
	struct window *win;
	int sel;
	char prompt[80];
	char lbl1[10];
	char lbl2[10];
	int px, py, x, y;
	register int i;

	if (nparty < 2)
		return 0;
	win = open_window(0, 0x13, 0x13, 5, 0x19, -4, 0, 0);
	sub_32be(win, 0x20, 3, 0);
	get_message(0x7eb, lbl1);
	get_message(0x7ec, lbl2);
	get_message(msg, prompt);
	prompt_at(prompt, 10 - (strlen(prompt) + 6) / 2);
	px = active_window->cx;
	py = active_window->cy;
	sub_0a42(dat_4fb2, 0);
	sub_2a63();
	set_cursor(active_window, px, py);
	if (dat_0846 == 1)
		sub_251d(active_window, lbl1, 3);
	else
		win_puts(active_window, lbl2, -5);
	for (i = 0; i < nparty; i++) {
		x = i % 2 * 9 + 2;
		y = i / 2 + 1;
		set_cursor(win, x, y);
		sub_251d(win, party[i].name, 3);
		sub_0c16(i, win->x + x, win->y + y,
		    strlen(party[i].name) + win->x + x - 1, win->y + y);
	}
	sub_0c16(nparty, active_window->x + px, active_window->y + py,
	    strlen(lbl2) + active_window->x + px - 1, active_window->y + py);
	sub_0c16(nparty + 1, 0xff, 0, 0, 0);
	sel = -1;
	do {
		if (dat_0846 == 0) {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				win_puts(active_window, lbl2, -5);
			} else {
				set_cursor(win, sel % 2 * 9 + 2, sel / 2 + 1);
				win_puts(win, party[sel].name, -5);
			}
		}
		c = get_choice(dat_5066, dat_3598);
		if (dat_4fc4 == 1) {
			sel = c < nparty ? c : -1;
			c = 5;
		} else
			switch (c) {
			case 1:
				if (sel != -1 && sel % 2 > 0) {
					member_name(win, sel);
					sel--;
				}
				break;
			case 2:
				if (sel != -1) {
					member_name(win, sel);
					if (sel - 2 >= 0)
						sel -= 2;
					else
						sel = -1;
				}
				break;
			case 3:
				if (sel != -1 && sel % 2 < 1 && sel + 1 < nparty) {
					member_name(win, sel);
					sel++;
				}
				break;
			case 4:
				if (sel == -1) {
					set_cursor(active_window, px, py);
					sub_251d(active_window, lbl1, 3);
					sel = 0;
				} else if (sel + 2 < nparty) {
					member_name(win, sel);
					sel += 2;
				}
				break;
			}
	} while (c != 5);
	close_window(win, 0);
	sub_0a42(dat_4fb2, 0);
	return sel;
}

/* Return everyone to the roster. */
remove_all()
{
	while (nparty > 0)
		remove_member(nparty - 1);
}

close_base_windows()
{
	close_window(dat_4fac, 0);
	close_window(dat_4fbc, 0);
	close_window(dat_4fbe, 0);
	close_window(dat_4fb6, 0);
	close_window(dat_4fba, 0);
	close_window(dat_4fb8, 0);
	close_window(active_window, 0);
	close_window(dat_4fb2, 0);
	sub_3640();
}

/* Menu position of item idx in avail[] (counting only available items). */
menu_pos(avail, idx)
int *avail, idx;
{
	int i, n;

	i = 0;
	n = 0;
	while (i != idx) {
		if (avail[i] == -1)
			return 0;
		if (avail[i] == 1)
			n++;
		i++;
	}
	return n;
}

extern int cur_member;		/* DS:43cc */

/* game_state 4: the camp menu. */
camp()
{
	struct window *win;
	int i, u6, choice, def;
	int avail[15];

	get_message(1000, dat_5066);
	load_pic(8, 4);
	anim_tick = 0;
	anim_frame = 0;
	sub_3118(dat_4fba);
	sub_3118(dat_4fb8);
	if (nparty > 0)
		for (cur_member = 0; cur_member < nparty; cur_member++)
			draw_member(cur_member);
	sub_31d1(dat_4fba);
	sub_31d1(dat_4fb8);
	sub_4ee8();
	def = nparty < 6 ? 0 : 3;
	game_state = -1;
	while (game_state < 0) {
		show_prompt(0x3e9);
		sub_09fb(dat_4fb2, 0);
		win = open_window(0, 0x13, 0x28, 5, 0xf, -1, 0, 0);
		sub_32be(win, 0x20, 3, 0);
		for (choice = 0; choice <= 8; choice++)
			avail[choice] = 1;
		avail[9] = -1;
		if (nparty < 1) {
			avail[1] = 0;
			avail[2] = 0;
		}
		if (nparty < 2)
			avail[3] = 0;
		avail[0] = 0;
		for (i = 0; i < pcfile.f2; i++)
			if (pc_status[i] == 1)
				avail[0] = 1;
		if (nparty > 5)
			avail[0] = 0;
		if (nparty > 0)
			avail[4] = 0;
		def = menu_pos(avail, def);
		choice = menu(win, 0x3ea, avail, 2, 1, 0x13, 4, 5, def);
		close_window(win, 0);
		def = nparty < 6 ? 0 : 3;
		switch (choice) {
		case 0:
			add_member();
			if (nparty == 6)
				def = 3;
			break;
		case 1:
			if ((cur_member = choose_member(0x4b2)) != -1) {
				game_state = 0x11;
				dat_4fce = 4;
			}
			def = 1;
			break;
		case 2:
			if ((cur_member = choose_member(0x4b3)) != -1)
				remove_member(cur_member);
			if (nparty > 0)
				def = 2;
			break;
		case 5:
			remove_all();
			game_state = 0x10;
			break;
		case 3:
			for (i = 0; i < nparty; i++)
				pc_status[dat_43dc[i]] = 1;
			start_game(0);
			break;
		case 4:
			start_game(1);
			break;
		case 6:
			dat_4fce = 4;
			options();
			break;
		case 7:
			remove_all();
			close_base_windows();
			game_state = 1;
			break;
		case 8:
			remove_all();
			close_base_windows();
			game_state = 3;
			break;
		}
	}
}

/* game_state 7: back from the maze; clear the party panels. */
leave_maze()
{
	if (dat_4fa8)
		free(dat_4fa8);
	if (dat_4faa)
		free(dat_4faa);
	close_window(dat_4fb0, 0);
	sub_32be(dat_4fba, 0x20, 3, 0);
	sub_32be(dat_4fb8, 0x20, 3, 0);
	sub_32be(dat_4fb6, 0x1a, 3, 0);
	nparty = 0;
	game_state = 4;
}

/* get_choice without the camp animation. */
choose_key(keys, rects)
char *keys, *rects;
{
	int r;

	dat_4fc4 = 0;
	for (;;) {
		while (sub_2643(1) == 0) {
			r = sub_0bd8(rects);
			if (dat_3596 == 1) {
				dat_4fc4 = 1;
				return r - 1;
			}
		}
		if ((r = sub_3350(keys, (unsigned char)sub_2724(1))) >= 0)
			return r;
	}
}

/* get_line without the camp animation. */
read_line(win, buf, max, color, mode)
struct window *win;
char *buf;
int max, color, mode;
{
	int c, len, x, y;

	x = win->cx;
	y = win->cy;
	len = 0;
	buf[0] = 0;
	win_putc(win, 'a', 1);
	while ((c = (unsigned char)sub_2724(1)) != '\r') {
		set_cursor(win, x, y);
		win_putc(win, ' ', 1);
		set_cursor(win, x, y);
		if (c == 8) {
			if (len > 0) {
				len--;
				buf[len] = 0;
				x--;
				set_cursor(win, x, y);
				win_putc(win, ' ', 1);
				set_cursor(win, x, y);
			} else
				play_sound(0);
		} else if (len >= max)
			play_sound(0);
		else if (mode == 0 && c >= ' ' && c <= 0x7f ||
		    mode == 1 && c >= '0' && c <= '9') {
			buf[len] = c;
			len++;
			buf[len] = 0;
			win_putc(win, (unsigned char)c, color);
			x++;
		}
		win_putc(win, 'a', 1);
	}
	set_cursor(win, x, y);
	win_putc(win, ' ', 1);
}

/* Value of setup option `item` at `row`. */
draw_option(win, item, row, color)
struct window *win;
int item, row, color;
{
	int x, w;
	char buf[80];

	x = item < 5 ? 7 : 0x13;
	w = item == 1 ? 3 : item < 5 ? 10 : 0x14;
	clear_lines(win, x, row, w + x - 1, row);
	switch (item) {
	case 0:
		get_message(scen_hdr.sound_mode + 0x92e, buf);
		break;
	case 1:
		itoa(scen_hdr.f199, buf);
		break;
	case 2:
		get_message(scen_hdr.f19b + 0x935, buf);
		break;
	case 3:
		get_message(scen_hdr.f19c + 0x938, buf);
		break;
	case 4:
		get_message(scen_hdr.adapter + 0x93b, buf);
		break;
	case 5:
		strcpy(buf, scen_hdr.dirs[3]);
		break;
	case 6:
		strcpy(buf, scen_hdr.dirs[0]);
		break;
	case 7:
		strcpy(buf, scen_hdr.dirs[1]);
		break;
	}
	if (buf[0] == 0) {
		buf[0] = ' ';
		buf[1] = 0;
	}
	set_cursor(win, x, row);
	win_puts(win, buf, color);
}

extern int dat_4fea;

/* game_state 0x18: the options screen; saves SCENARIO.HDR if changed. */
options()
{
	int i, v;
	struct window *win;
	int sel, prev, key, wr;
	char lbl1[10];
	char lbl2[10];
	int px, py, x, u2a, w, u2e, u30, changed;
	char errmsg[60];

	get_message(1000, dat_5066);
	changed = 0;
	win = open_window(0, 0x13, 0x28, 5, 0x16, -1, 0, 0);
	sub_32be(win, 0x20, 3, 0);
	sub_09fb(active_window, 0);
	sub_09fb(dat_4fb2, 0);
	get_message(0x904, lbl1);
	get_message(0x905, lbl2);
	show_prompt(0x903);
	px = active_window->cx;
	py = active_window->cy;
	sub_3118(win);
	for (i = 0; i < 5; i++) {
		set_cursor(win, 1, i);
		print_message(i + 0x8fc, win, 0x12);
		draw_option(win, i, i, i < 2 ? 5 : 6);
		x = i == 1 ? 9 : i < 5 ? 7 : 0x13;
		w = i == 1 ? 1 : i < 5 ? 10 : 0x14;
		sub_0c16(i, win->x + x, win->y + i, win->x + x + w - 1, win->y + i);
	}
	set_cursor(win, 0x16, 0);
	print_message(0x901, win, 0x12);
	clear_lines(win, 0x13, 1, 0x26, 1);
	draw_option(win, 5, 1, 7);
	sub_0c16(5, win->x + 0x13, win->y + 1, win->x + 0x26, win->y + 1);
	set_cursor(win, 0x16, 2);
	print_message(0x902, win, 0x12);
	clear_lines(win, 0x13, 3, 0x26, 3);
	draw_option(win, 6, 3, 4);
	sub_0c16(6, win->x + 0x13, win->y + 3, win->x + 0x26, win->y + 3);
	clear_lines(win, 0x13, 4, 0x26, 4);
	draw_option(win, 7, 4, 4);
	sub_0c16(7, win->x + 0x13, win->y + 4, win->x + 0x26, win->y + 4);
	sub_0c16(8, win->x + 7, win->y + 1, win->x + 8, win->y + 1);
	sub_0c16(9, active_window->x + px, active_window->y + py,
	    strlen(lbl2) + active_window->x + px - 1, active_window->y + py);
	sub_0c16(10, 0xff, 0, 0, 0);
	sub_31d1(win);
	sub_2a63();
	if (dat_0846 == 0) {
		set_cursor(active_window, px, py);
		win_puts(active_window, lbl2, -5);
	} else {
		set_cursor(active_window, px, py);
		sub_251d(active_window, lbl1, 3);
	}
	sel = -1;
	do {
		if (dat_0846 == 0) {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				win_puts(active_window, lbl2, -5);
			} else if (sel < 5)
				draw_option(win, sel, sel, -5);
			else
				draw_option(win, sel, sel - (sel == 5 ? 4 : 3), -5);
		} else {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				sub_251d(active_window, lbl1, 3);
			} else if (sel < 5)
				draw_option(win, sel, sel, sel < 2 ? 5 : 6);
			else
				draw_option(win, sel, sel - (sel == 5 ? 4 : 3),
				    sel == 5 ? 7 : 4);
		}
		prev = sel;
		if (dat_4fce == 0x19)
			key = choose_key(dat_5066, dat_3598);
		else
			key = get_choice(dat_5066, dat_3598);
		if (dat_4fc4 == 1) {
			if (key == 8) {
				sel = 1;
				key = 1;
			} else {
				sel = key < 8 ? key : -1;
				key = sel == -1 ? 5 : 3;
			}
		}
		switch (key) {
		case 2:
			if (sel == -1)
				sel = 7;
			else
				sel--;
			break;
		case 4:
			if (sel == -1)
				sel = 0;
			else if (sel < 7)
				sel++;
			else
				sel = -1;
			break;
		case 1:
		case 3:
			changed = 1;
			i = key == 1 ? -1 : 1;
			switch (sel) {
			case 0:
				scen_hdr.sound_mode = (scen_hdr.sound_mode + i + 6) % 6;
				break;
			case 1:
				v = scen_hdr.f199 + i;
				if (v >= 0 && v <= 255)
					scen_hdr.f199 = v;
				else
					play_sound(0);
				dat_4fc8 = scen_hdr.f199;
				break;
			case 2:
				scen_hdr.f19b = (scen_hdr.f19b + i + 3) % 3;
				break;
			case 3:
				scen_hdr.f19c = (scen_hdr.f19c + i + 2) % 2;
				break;
			case 4:
				play_sound(0);
				break;
			case 5:
				clear_lines(win, 0x13, 1, 0x26, 1);
				set_cursor(win, 0x13, 1);
				read_line(win, scen_hdr.dirs[3], 0x13, 7, 0);
				break;
			case 6:
				play_sound(0);
				break;
			case 7:
				play_sound(0);
				break;
			}
			break;
		}
		if (dat_0846 == 0 && prev != sel) {
			if (prev == -1) {
				set_cursor(active_window, px, py);
				sub_251d(active_window, lbl1, 3);
			} else if (prev < 5)
				draw_option(win, prev, prev, prev < 2 ? 5 : 6);
			else
				draw_option(win, prev, prev - (prev == 5 ? 4 : 3),
				    prev == 5 ? 7 : 4);
		}
	} while (key != 5 || sel != -1);
	sub_3640();
	if (changed == 1) {
		get_message(0x8d2, errmsg);
		if ((dat_4fea = open(make_path("SCENARIO.HDR", 0), 2)) == -1)
			die(0x13);
		lseek(dat_4fea, 0L, 0);
		if ((wr = write(dat_4fea, &scen_hdr, 0x19e)) == -1)
			sub_5211(errmsg, 0);
		close(dat_4fea);
	}
	dat_4fc8 = scen_hdr.f199;
	if ((dat_4fc6 & 0x1000) && scen_hdr.f19c == 1) {
		if (dat_0846 == 0)
			sub_36b8();
		dat_0846 = 1;
	} else {
		if (dat_0846 == 1)
			sub_36c4();
		dat_0846 = 0;
	}
	sub_0bd1();
	close_window(win, 0);
	sub_09fb(active_window, 0);
	sub_0a42(dat_4fb2, 0);
}
