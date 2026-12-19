/* WPCMK: character creation */
#include "wiz.h"

extern int dat_4fc4, dat_3596, dat_0846;
struct rect { unsigned char a, b, c, d; };
extern struct rect dat_3598[];
extern char dat_541e[];
extern struct window *sheet;		/* DS:546e */
extern struct pc newpc;			/* DS:5470 */
extern int dat_0004[];
extern char dat_5620[];
extern int skill_ok[];			/* DS:5670, 30 skills */

ovmain()
{
	sub_9f44();
	game_state = 4;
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

/* Wait for a key that sub_3350 accepts from `keys`, or a click in `rects`. */
choose_key(keys, rects)
char *keys;
struct rect *rects;
{
	int r;

	dat_4fc4 = 0;
	while (1) {
		if (sub_2643(1) == 0) {
			r = sub_0bd8(rects);
			if (dat_3596 == 1) {
				dat_4fc4 = 1;
				return r - 1;
			}
			continue;
		}
		if ((r = sub_3350(keys, (unsigned char)sub_2724(1))) >= 0)
			return r;
	}
}

/* Read a line into buf: mode 0 any printable, mode 1 digits only. */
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

/* Count the entries of flags[0..n) that are 1; 0 if a -1 ends it first. */
count_on(flags, n)
int *flags, n;
{
	int i, cnt;

	i = 0;
	cnt = 0;
	while (i != n) {
		if (flags[i] == -1)
			return 0;
		if (flags[i] == 1)
			cnt++;
		i++;
	}
	return cnt;
}

/* Menu of the messages msg+i for which flags[i] is 1 (flags ends at -1),
   laid out in columns of `rows`; returns the chosen i. */
menu(win, msg, flags, x0, y0, colw, rows, color, sel)
struct window *win;
int msg, *flags, x0, y0, colw, rows, color, sel;
{
	int i, n, map[15];
	char names[15][25];
	int x, y;

	n = 0;
	i = 0;
	while (flags[i] != -1) {
		if (flags[i] == 1) {
			x = n / rows * colw + x0;
			y = n % rows + y0;
			set_cursor(win, x, y);
			get_message(msg + i, names[n]);
			if (dat_0846 == 0 && sel == n)
				win_puts(win, names[n], 0 - color);
			else
				sub_251d(win, names[n], 3);
			map[n] = i;
			sub_0c16(n, win->x + x, win->y + y,
			    strlen(names[n]) + win->x + x - 1, win->y + y);
			n++;
		}
		i++;
	}
	sub_0c16(n, 0xff, 0, 0, 0);
	do {
		if (dat_0846 == 0) {
			set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
			win_puts(win, names[sel], 0 - color);
		}
		i = choose_key(dat_541e, dat_3598);
		if (dat_4fc4 == 1) {
			sel = i;
			i = 5;
		} else switch (i) {
		case 1:
			if (sel - rows >= 0) {
				set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
				sub_251d(win, names[sel], 3);
				sel -= rows;
			}
			break;
		case 2:
			if (sel % rows > 0) {
				set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
				sub_251d(win, names[sel], 3);
				sel--;
			}
			break;
		case 3:
			if (sel + rows < n) {
				set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
				sub_251d(win, names[sel], 3);
				sel += rows;
			}
			break;
		case 4:
			if (sel % rows < rows - 1 && sel + 1 < n) {
				set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
				sub_251d(win, names[sel], 3);
				sel++;
			}
			break;
		}
	} while (i != 5);
	return map[sel];
}

/* Blank the status line of the sheet. */
clear_status()
{
	set_cursor(sheet, 0x15, 5);
	do
		sub_23e3(sheet, ' ', 3);
	while (sheet->cx < 0x27);
}

/* Show message msg centered on the status line. */
show_title(msg)
int msg;
{
	char buf[40];

	clear_status();
	get_message(msg, buf);
	set_cursor(sheet, 30 - (strlen(buf) + 1) / 2, 5);
	sub_251d(sheet, buf, 3);
}

/* Put frame glyph c in the window's cell (x, y). */
set_cell(win, x, y, c)
struct window *win;
int x, y;
char c;
{
	win->f10[(win->w * y + x) * 2] = c;
}

/* Draw the frame of the character sheet. */
sheet_frame(win)
struct window *win;
{
	int i;

	set_cell(win, 0, 0, 1);
	set_cell(win, 0x27, 0, 3);
	set_cell(win, 0, 0x13, 6);
	for (i = 1; i < 0x27; i++)
		set_cell(win, i, 0, 2);
	for (i = 1; i < 0x14; i++)
		set_cell(win, i, 0x13, 7);
	for (i = 1; i < 0x13; i++)
		set_cell(win, 0, i, 4);
	for (i = 1; i < 6; i++)
		set_cell(win, 0x27, i, 5);
	set_cell(win, 0, 4, 9);
	set_cell(win, 0, 0xd, 9);
	set_cell(win, 0, 0xf, 9);
	set_cell(win, 0, 0x11, 9);
	set_cell(win, 0x27, 4, 0xa);
	set_cell(win, 2, 0x13, 0xb);
	set_cell(win, 0xa, 0x13, 0xb);
	set_cell(win, 0xc, 0x13, 0xb);
	set_cell(win, 0x14, 0x13, 8);
	for (i = 1; i < 0x27; i++)
		set_cell(win, i, 4, 0xc);
	for (i = 0x15; i < 0x27; i++)
		set_cell(win, i, 6, 7);
	set_cell(win, 0x14, 4, 0xe);
	set_cell(win, 0x14, 5, 0xd);
	for (i = 7; i < 0x13; i++)
		set_cell(win, 0x14, i, 5);
	set_cell(win, 0x14, 6, 0x15);
	set_cell(win, 0x14, 0xd, 0xa);
	set_cell(win, 0x14, 0xf, 0xa);
	set_cell(win, 0x14, 0x11, 0xa);
	set_cell(win, 0x27, 6, 8);
	for (i = 1; i < 0x14; i++) {
		set_cell(win, i, 0xd, 0xc);
		set_cell(win, i, 0xf, 0xc);
		set_cell(win, i, 0x11, 0xc);
	}
	set_cell(win, 2, 0xd, 0xe);
	set_cell(win, 0xa, 0xd, 0xe);
	set_cell(win, 0xc, 0xd, 0xe);
	for (i = 0xe; i < 0x13; i++) {
		set_cell(win, 2, i, 0xd);
		set_cell(win, 0xa, i, 0xd);
		set_cell(win, 0xc, i, 0xd);
	}
	set_cell(win, 2, 0xf, 0x10);
	set_cell(win, 2, 0x11, 0x10);
	set_cell(win, 0xa, 0xf, 0x10);
	set_cell(win, 0xa, 0x11, 0x10);
	set_cell(win, 0xc, 0xf, 0x10);
	set_cell(win, 0xc, 0x11, 0x10);
	clear_status();
}

puts_at(win, x, y, s, color)
struct window *win;
int x, y;
char *s;
int color;
{
	set_cursor(win, x, y);
	win_puts(win, s, color);
}

msg_at(msg, win, x, y, color)
int msg;
struct window *win;
int x, y, color;
{
	char buf[80];

	get_message(msg, buf);
	set_cursor(win, x, y);
	win_puts(win, buf, color);
}

msg_puts(msg, win, color)
int msg;
struct window *win;
int color;
{
	char buf[80];

	get_message(msg, buf);
	win_puts(win, buf, color);
}

glyph2_at(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	sub_23e3(win, c, 2);
}

glyph4_at(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	sub_23e3(win, c, 4);
}

/* The six pools, cur/max. */
show_pools()
{
	int i;

	for (i = 0; i < 6; i++) {
		set_cursor(sheet, i < 3 ? 3 : 0xd, i % 3 * 2 + 0xe);
		print_int(sheet, newpc.f28[i].cur, 3, dat_0004[i]);
		win_putc(sheet, '/', 9);
		print_int(sheet, newpc.f28[i].max, 3, dat_0004[i]);
	}
}

/* The 3x3 glyph block starting at character 0x48. */
draw_face(win, x, y)
struct window *win;
int x, y;
{
	int c;

	c = 0x48;
	set_cursor(win, x, y);
	sub_23e3(win, (unsigned char)c, 2);
	sub_23e3(win, (unsigned char)(c + 1), 2);
	sub_23e3(win, (unsigned char)(c + 2), 2);
	set_cursor(win, x, y + 1);
	sub_23e3(win, (unsigned char)(c + 3), 2);
	sub_23e3(win, (unsigned char)(c + 4), 2);
	sub_23e3(win, (unsigned char)(c + 5), 2);
	set_cursor(win, x, y + 2);
	sub_23e3(win, (unsigned char)(c + 6), 2);
	sub_23e3(win, (unsigned char)(c + 7), 2);
	sub_23e3(win, (unsigned char)(c + 8), 2);
}

clear_face()
{
	int i;

	for (i = 0; i < 3; i++) {
		set_cursor(sheet, 1, i + 1);
		sub_251d(sheet, "   ", 3);
	}
}

/* Name, race initial, alignment and class. */
show_ident()
{
	char buf[10];

	puts_at(sheet, 4, 1, newpc.name, 5);
	set_cursor(sheet, 0xd, 1);
	get_message(newpc.race + 0x8c, buf);
	win_putc(sheet, (unsigned char)buf[0], 1);
	win_putc(sheet, '-', 1);
	msg_puts(newpc.align + 0x64, sheet, 1);
	msg_at(newpc.klass + 0x78, sheet, 0xd, 2, 1);
}

/* The whole character sheet. */
show_sheet()
{
	register int r;
	char unused[84];

	puts_at(sheet, 4, 1, newpc.name, 5);
	set_cursor(sheet, 4, 2);
	win_putc(sheet, 0x1e, 5);
	print_int(sheet, (int)(newpc.age / 365), 3, 0xe);
	set_cursor(sheet, 4, 3);
	win_putc(sheet, 0x1f, 5);
	print_int(sheet, newpc.f26, 3, 0xc);
	msg_at(0xc8, sheet, 0xd, 3, 8);
	sheet->cx++;
	print_int(sheet, newpc.f24, 3, 9);
	msg_at(0xc9, sheet, 0x19, 1, 0xb);
	get_message(newpc.klass * 10 + newpc.f1a0 + 0x320, dat_5620);
	set_cursor(sheet, 0x27 - strlen(dat_5620), 1);
	win_puts(sheet, dat_5620, 3);
	msg_at(0xca, sheet, 0x19, 2, 0xe);
	sheet->cx++;
	print_long(sheet, newpc.exp, 10, 6);
	msg_at(0xcb, sheet, 0x19, 3, 0xe);
	sheet->cx++;
	print_long(sheet, newpc.gold, 10, 6);
	glyph2_at(sheet, 1, 0xe, 0x23);
	glyph2_at(sheet, 1, 0x10, 0x24);
	glyph2_at(sheet, 1, 0x12, 0x25);
	glyph2_at(sheet, 0xb, 0xe, 0x26);
	glyph2_at(sheet, 0xb, 0x10, 0x27);
	glyph2_at(sheet, 0xb, 0x12, 0x28);
	show_pools(sheet);
}

/* Mark the skills of each group the class may learn ('1') or already has. */
skill_flags(a, b, c, d)
char *a, *b, *c, *d;
{
	int i;

	for (i = 0; i < strlen(a); i++)
		skill_ok[i] = a[i] == '1' || newpc.skill[i] > 0 ? 1 : 0;
	for (i = 0; i < strlen(b); i++)
		skill_ok[i + 10] = b[i] == '1' || newpc.skill[i + 10] > 0 ? 1 : 0;
	for (i = 0; i < strlen(c); i++)
		skill_ok[i + 0x11] = c[i] == '1' || newpc.skill[i + 0x11] > 0 ? 1 : 0;
	for (i = 0; i < strlen(d); i++)
		skill_ok[i + 0x16] = d[i] == '1' || newpc.skill[i + 0x16] > 0 ? 1 : 0;
}

print_at16(win, y, n)
struct window *win;
int y, n;
{
	set_cursor(win, 0x10, y);
	print_int(win, n, 3, 1);
}

/* Spend bonus points on the n skills idx[] (shown in win2). */
spend_points(win, win2, unused, idx, n)
struct window *win, *win2;
int unused, *idx, n;
{
	int key, sel, added[10], points, col;

	points = newpc.points;
	sub_32be(win, 0x20, 3, 0);
	sub_2b19(win);
	set_cursor(win, 7, 1);
	print_message(0x262, win, 0x12);
	set_cursor(win, 2, 2);
	print_message(0x25e, win, 0x12);
	win->cx += 3;
	print_message(0x25f, win, 0x12);
	for (sel = 0; sel < 10; sel++)
		added[sel] = 0;
	sel = 0;
	sub_0c16(0, win->x + 2, win->y + 2, win->x + 2, win->y + 2);
	sub_0c16(1, win->x + 3, win->y + 2, win->x + 3, win->y + 2);
	sub_0c16(2, win->x + 0x16, win->y + 2, win->x + 0x16, win->y + 2);
	sub_0c16(3, win->x + 0x17, win->y + 2, win->x + 0x17, win->y + 2);
	sub_0c16(4, win->x + 0xd, win->y + 3, win->x + 0xd, win->y + 3);
	sub_0c16(5, 0xff, 0, 0, 0);
	set_cursor(win2, 0xf, sel + 3);
	win_putc(win2, 'd', 4);
	do {
		set_cursor(win, 7, 3);
		print_message(points > 0 ? 0x260 : 0x261, win, 0x12);
		col = points > 0 ? 0xd : 0x12;
		sub_0c16(4, win->x + col, win->y + 3, win->x + col, win->y + 3);
		key = choose_key(dat_541e, dat_3598);
		if (dat_4fc4 == 1)
			switch (key) {
			case 0:
				key = 1;
				break;
			case 1:
				key = 3;
				break;
			case 2:
				key = 2;
				break;
			case 3:
				key = 4;
				break;
			case 4:
				key = 5;
				break;
			}
		switch (key) {
		case 1:
			if (added[sel] > 0) {
				newpc.skill[idx[sel]]--;
				added[sel]--;
				points++;
				play_sound(1);
				print_at16(win2, sel + 3, newpc.skill[idx[sel]]);
				print_at16(win2, 0xe, points);
			} else
				play_sound(0);
			break;
		case 2:
			set_cursor(win2, 0xf, sel + 3);
			win_putc(win2, ' ', 7);
			if (sel > 0)
				sel--;
			else
				sel = n - 1;
			set_cursor(win2, 0xf, sel + 3);
			win_putc(win2, 'd', 4);
			break;
		case 3:
			if (newpc.skill[idx[sel]] < 100 && points > 0) {
				newpc.skill[idx[sel]]++;
				added[sel]++;
				points--;
				play_sound(1);
				print_at16(win2, sel + 3, newpc.skill[idx[sel]]);
				print_at16(win2, 0xe, points);
			} else
				play_sound(0);
			break;
		case 4:
			set_cursor(win2, 0xf, sel + 3);
			win_putc(win2, ' ', 7);
			if (sel + 1 < n)
				sel++;
			else
				sel = 0;
			set_cursor(win2, 0xf, sel + 3);
			win_putc(win2, 'd', 4);
			break;
		}
	} while (key != 5);
	set_cursor(win2, 0xf, sel + 3);
	win_putc(win2, ' ', 7);
	newpc.points = points;
}

/* Draw skill group `group` in win; idx[] gets the skill of each line. */
list_skills(win, unused, group, idx)
struct window *win;
int unused, group, *idx;
{
	int i, g1, g2, first, last, color, n;

	switch (newpc.klass) {
	case 0:
		skill_flags("1111111110", "0100000", "00000", "11100000");
		break;
	case 1:
		skill_flags("1000111100", "0101000", "00000", "11100010");
		break;
	case 2:
		skill_flags("0001101010", "0101000", "00000", "11101000");
		break;
	case 3:
		skill_flags("1111111110", "0101111", "00000", "11100000");
		break;
	case 4:
		skill_flags("1111111110", "0100111", "00000", "11110000");
		break;
	case 5:
		skill_flags("1001110000", "0100000", "00000", "11110000");
		break;
	case 6:
		skill_flags("1111111110", "0111111", "00000", "11100010");
		break;
	case 7:
		skill_flags("1001111000", "0101000", "00000", "11100100");
		break;
	case 8:
		skill_flags("1111111110", "0101000", "00000", "11101000");
		break;
	case 9:
		skill_flags("0001101010", "0101000", "00000", "11101010");
		break;
	case 10:
		skill_flags("1111111110", "0101000", "00000", "11101000");
		break;
	case 11:
		skill_flags("1111111110", "0101000", "00000", "11100011");
		break;
	case 12:
		skill_flags("1001111101", "0101001", "00000", "11100101");
		break;
	case 13:
		skill_flags("1111111111", "0100111", "00000", "11110001");
		break;
	}
	sub_32be(win, 0, 1, 0);
	set_cell(win, 0, 0, 0xe);
	set_cell(win, 0x13, 0, 0xa);
	set_cell(win, 0, 0xf, 0xb);
	set_cell(win, 0x13, 0xf, 8);
	for (i = 1; i < 0x13; i++) {
		set_cell(win, i, 0, 0xc);
		set_cell(win, i, 2, 0xc);
		set_cell(win, i, 0xd, 0xc);
		set_cell(win, i, 0xf, 7);
	}
	for (i = 1; i < 0xf; i++) {
		set_cell(win, 0, i, 0xd);
		set_cell(win, 0x13, i, 5);
	}
	set_cell(win, 0, 2, 0x21);
	set_cell(win, 0, 9, 0xf);
	set_cell(win, 0, 0xb, 0xf);
	set_cell(win, 0, 0xd, 0x10);
	set_cell(win, 0x13, 2, 0xa);
	set_cell(win, 0x13, 0xd, 0xa);
	sub_3118(win);
	set_cursor(win, 1, 1);
	setmem(dat_5620, 0x14, ' ');
	dat_5620[0x12] = 0;
	sub_251d(win, dat_5620, 3);
	set_cursor(win, 6, 1);
	print_message(group + 0x258, win, 0x12);
	switch (group) {
	case 0:
		g1 = 1;
		g2 = 1;
		first = 0;
		last = 9;
		color = 2;
		break;
	case 1:
		g1 = 0x24;
		g2 = 0x25;
		first = 10;
		last = 0x10;
		color = 0xe;
		break;
	case 2:
		g1 = 0x24;
		g2 = 0x25;
		first = 0x11;
		last = 0x15;
		color = 0xc;
		break;
	case 3:
		g1 = 0x21;
		g2 = 0x21;
		first = 0x16;
		last = 0x1d;
		color = 0xb;
		break;
	}
	glyph4_at(win, 2, 1, g1 + 1);
	glyph4_at(win, 0x11, 1, g2 + 1);
	n = 0;
	for (i = first; i <= last; i++) {
		if (skill_ok[i] == 1) {
			set_cursor(win, 1, n + 3);
			print_message(i + 0x157c, win, color);
			set_cursor(win, 0x10, n + 3);
			print_int(win, newpc.skill[i], 3, 1);
			idx[n] = i;
			n++;
		}
	}
	set_cursor(win, 1, 0xe);
	print_message(0x159a, win, 9);
	set_cursor(win, 0x10, 0xe);
	print_int(win, newpc.points, 3, 1);
	sub_31d1(win);
	sub_2b19(win);
	return n;
}
