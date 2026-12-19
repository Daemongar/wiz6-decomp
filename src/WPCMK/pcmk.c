/* WPCMK: character creation */
#include "wiz.h"

extern int dat_4fc4, dat_3596, dat_0846;
struct rect { unsigned char a, b, c, d; };
extern struct rect dat_3598[];
extern char dat_541e[];
struct window *open_window();
extern struct window *prompt_win, *menu_win;	/* DS:56ca, 56cc */
extern int bonus;			/* DS:56ac: stat points to place */
extern int class_ok[];			/* DS:56ae */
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

/* Name, sex initial, race and class. */
show_ident()
{
	char buf[10];

	puts_at(sheet, 4, 1, newpc.name, 5);
	set_cursor(sheet, 0xd, 1);
	get_message(newpc.sex + 0x8c, buf);
	win_putc(sheet, (unsigned char)buf[0], 1);
	win_putc(sheet, '-', 1);
	msg_puts(newpc.race + 0x64, sheet, 1);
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

/* Spend the bonus points over the skill groups. */
skills_screen(win)
struct window *win;
{
	int i;
	struct window *win2;
	int n, idx[10], group, acad;

	sub_32be(win, 0x20, 3, 0);
	sub_2b19(win);
	win2 = open_window(0x14, 4, 0x14, 0x10, 0x19, -1, 0, 0);
	acad = 0;
	for (i = 0x11; i < 0x16; i++)
		if (newpc.skill[i] > 0)
			acad = 1;
	group = 0;
	do {
		n = list_skills(win2, win, group, idx);
		spend_points(win, win2, group, idx, n);
		group = (group + 1) % 4;
		if (group == 2 && acad == 0)
			group++;
	} while (newpc.points > 0);
	close_window(win2, 0);
}

putc5_at(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	win_putc(win, c, 5);
}

/* The pool marker for pool n (-1: none). */
pool_mark(win, win2, n)
struct window *win, *win2;
int n;
{
	if (n == -1)
		glyph2_at(win2, 1, 0xc, 0x22);
	else
		glyph2_at(win, n / 3 * 10 + 1, n % 3 * 2 + 0xe, n + 0x23);
}

/* A vertical bar of glyphs down the window's left edge. */
draw_bar(win, show)
struct window *win;
int show;
{
	register int i;

	sub_32be(win, 0x20, 3, 0);
	sub_3118(win);
	glyph2_at(win, 0, 0, 0x45);
	for (i = 1; i < 6; i++)
		glyph2_at(win, 0, i, 0x47);
	glyph2_at(win, 0, 6, 0x46);
	sub_31d1(win);
	if (show)
		sub_2b19(win);
}

/* The frame of the portrait and stat window. */
stat_frame(win)
struct window *win;
{
	register int i;

	sub_3118(win);
	sub_32be(win, 0, 1, 0);
	set_cell(win, 0, 0, 14);
	set_cell(win, 19, 0, 10);
	set_cell(win, 0, 2, 21);
	set_cell(win, 19, 2, 8);
	for (i = 1; i < 19; i++) {
		set_cell(win, i, 0, 12);
		set_cell(win, i, 2, 7);
	}
	set_cell(win, 0, 1, 13);
	set_cell(win, 19, 1, 5);
	set_cursor(win, 1, 1);
	print_message(700, win, 18);
	glyph4_at(win, 2, 1, 34);
	glyph4_at(win, 17, 1, 34);
	for (i = 3; i < 9; i++)
		set_cell(win, 0, i, 5);
	set_cell(win, 0, 9, 10);
	set_cell(win, 0, 10, 5);
	set_cell(win, 0, 11, 22);
	set_cell(win, 0, 12, 13);
	set_cell(win, 0, 13, 23);
	set_cell(win, 0, 14, 5);
	set_cell(win, 0, 15, 8);
	set_cell(win, 1, 11, 18);
	set_cell(win, 1, 13, 7);
	set_cell(win, 2, 11, 34);
	set_cell(win, 2, 12, 13);
	set_cell(win, 2, 13, 11);
	for (i = 3; i < 6; i++) {
		set_cell(win, i, 11, 18);
		set_cell(win, i, 13, 7);
	}
	for (i = 6; i < 9; i++) {
		set_cell(win, i, 11, 18);
		set_cell(win, i, 13, 12);
		set_cell(win, i, 15, 7);
	}
	for (i = 11; i < 19; i++) {
		set_cell(win, i, 11, 18);
		set_cell(win, i, 13, 7);
	}
	set_cell(win, 5, 13, 24);
	set_cell(win, 5, 14, 4);
	set_cell(win, 5, 15, 6);
	set_cell(win, 9, 11, 19);
	set_cell(win, 9, 12, 5);
	set_cell(win, 9, 13, 10);
	set_cell(win, 9, 14, 5);
	set_cell(win, 9, 15, 8);
	set_cell(win, 10, 11, 17);
	set_cell(win, 10, 12, 4);
	set_cell(win, 10, 13, 6);
	set_cell(win, 19, 11, 19);
	set_cell(win, 19, 12, 5);
	set_cell(win, 19, 13, 8);
	glyph2_at(win, 1, 12, 34);
	for (i = 0; i < 6; i++)
		putc5_at(win, i + 3, 12, i + 0x18);
	set_cursor(win, 1, 14);
	print_message(3957, win, 18);
	set_cursor(win, 10, 14);
	for (i = 0; i < 10; i++)
		sub_23e3(win, ' ', 3);
	set_cursor(win, 1, 15);
	for (i = 0; i < 4; i++)
		sub_23e3(win, ' ', 3);
	set_cursor(win, 10, 15);
	for (i = 0; i < 10; i++)
		sub_23e3(win, ' ', 3);
	sub_31d1(win);
	sub_2b19(win);
}

struct spell {
	unsigned char school, lvl, cost, f3, target, f5;
};
extern struct spell dat_00de[];

/* List the spells of a school that the new character knows. */
known_spells(school, out)
int school, *out;
{
	int cnt;
	register int i;

	cnt = 0;
	for (i = 0; i < 0x52; i++)
		if (dat_00de[i].school == school && sub_28af(newpc.spells, i) == 1) {
			out[cnt] = i;
			cnt++;
		}
	return cnt;
}

/* Seven lines of a spell list around entry pos. */
spell_lines(win, school, pos, active, cnt, list)
struct window *win;
int school, pos, active, cnt, *list;
{
	register int i;

	draw_bar(win, 0);
	sub_3118(win);
	for (i = -3; i <= 3; i++) {
		if (pos + i >= 0 && pos + i < cnt) {
			set_cursor(win, 1, i + 3);
			print_message(list[pos + i] + 0xfa0, win,
			    active == 1 && i == 0 ? dat_0004[school] : 0x12);
			if (active == 1 && i == 0)
				while (win->cx < 0x12)
					win_putc(win, ' ', dat_0004[school]);
		}
	}
	sub_31d1(win);
	sub_2b19(win);
}

/* Choose a school, then one of its known spells; -1 if cancelled. */
pick_spell(win, win2)
struct window *win, *win2;
{
	struct window *w1, *w2;
	int key, u1, cnt, list[20], result, u2, u3, pos, back, u4, school, cost;
	int u5, u6, redraw, x, y;

	w1 = open_window(0x14, 4, 0x14, 0x10, 0x16, -1, 0, 0);
	w2 = open_window(0x15, 7, 0x13, 8, 0x17, -1, 0, 0);
	sub_32be(w2, 0x20, 3, 0);
	stat_frame(w1);
	draw_bar(w2, 1);
	sub_2b19(win2);
	school = 0;
	for (key = 0; key < 6; key++) {
		x = key / 3 * 10 + 1;
		y = key % 3 * 2 + 0xe;
		sub_0c16(key, win->x + x, win->y + y, win->x + x, win->y + y);
	}
	sub_0c16(6, w1->x + 1, w1->y + 0xc, w1->x + 1, w1->y + 0xc);
	do {
		sub_0c16(7, 0xff, 0, 0, 0);
		redraw = 1;
		do {
			if (redraw == 1) {
				if (school == -1) {
					putc5_at(w1, 1, 0xc, 'c');
					clear_lines(w1, 0xb, 0xc, 0x12, 0xc);
					set_cursor(w1, 0xb, 0xc);
					print_message(0xf74, w1, 9);
					clear_lines(w1, 6, 0xe, 8, 0xe);
					cnt = -1;
					draw_bar(w2, 1);
				} else {
					putc5_at(win, school / 3 * 10 + 1, school % 3 * 2 + 0xe, 'c');
					clear_lines(w1, 0xb, 0xc, 0x12, 0xc);
					set_cursor(w1, 0xb, 0xc);
					print_message(school + 0xf6e, w1, dat_0004[school]);
					clear_lines(w1, 6, 0xe, 8, 0xe);
					cnt = known_spells(school, list);
					spell_lines(w2, school, 0, 0, cnt, list);
				}
				redraw = 0;
			}
			key = choose_key(dat_541e, dat_3598);
			if (dat_4fc4 == 1) {
				if (key == school)
					key = 5;
				else {
					pool_mark(win, w1, school);
					if (key < 6) {
						school = key;
						key = 0;
					} else {
						school = -1;
						key = 5;
						cnt = -1;
					}
				}
				redraw = 1;
			} else switch (key) {
			case 1:
				if (school == -1) {
					pool_mark(win, w1, school);
					school = 4;
					redraw = 1;
				} else if (school - 3 >= 0) {
					pool_mark(win, w1, school);
					school -= 3;
					redraw = 1;
				}
				break;
			case 2:
				if (school != -1 && school % 3 > 0) {
					pool_mark(win, w1, school);
					school--;
					redraw = 1;
				}
				break;
			case 3:
				if (school != -1) {
					pool_mark(win, w1, school);
					redraw = 1;
					if (school + 3 < 6)
						school = school + 3;
					else
						school = -1;
				}
				break;
			case 4:
				if (school != -1 && school % 3 + 1 < 3) {
					pool_mark(win, w1, school);
					school++;
					redraw = 1;
				}
				break;
			}
		} while (key != 5 || cnt == 0);
		if (school == -1) {
			close_window(w1, 0);
			close_window(w2, 0);
			return -1;
		}
		pool_mark(win, w1, school);
		pos = 0;
		back = 0;
		sub_0c16(7, w2->x, w2->y, w2->x, w2->y);
		sub_0c16(8, w2->x, w2->y + 6, w2->x, w2->y + 6);
		sub_0c16(9, w2->x + 1, w2->y + 3, w2->x + 0x12, w2->y + 3);
		sub_0c16(10, 0xff, 0, 0, 0);
		do {
			spell_lines(w2, school, pos, 1, cnt, list);
			cost = dat_00de[list[pos]].cost;
			set_cursor(w1, 6, 0xe);
			if (newpc.f28[school].cur < cost)
				win_puts(w1, "***", dat_0004[school]);
			else
				print_int(w1, cost, 3, dat_0004[school]);
			key = choose_key(dat_541e, dat_3598);
			if (dat_4fc4 == 1)
				switch (key) {
				case 0:
				case 1:
				case 2:
				case 3:
				case 4:
				case 5:
					school = key;
					key = 1;
					break;
				case 6:
					close_window(w1, 0);
					close_window(w2, 0);
					return -1;
				case 7:
					key = 2;
					break;
				case 8:
					key = 4;
					break;
				case 9:
					key = 5;
					break;
				}
			switch (key) {
			case 1:
				back = 1;
				break;
			case 2:
				if (pos > 0)
					pos--;
				break;
			case 4:
				if (pos + 1 < cnt)
					pos++;
				break;
			}
		} while (key != 5 && back != 1);
	} while (back == 1);
	result = list[pos];
	close_window(w1, 0);
	close_window(w2, 0);
	return result;
}

/* Let the new character learn a first-level spell of caster kind `kind`. */
learn_spell(win, win2, kind)
struct window *win, *win2;
int kind;
{
	int i, n, spell, lvl, mask, glyph;
	char saved[12];
	int pools[6];

	switch (kind) {
	case 0:
		mask = 8;
		glyph = 0x1c;
		break;
	case 1:
		mask = 4;
		glyph = 0x1a;
		break;
	case 3:
		mask = 2;
		glyph = 0x1b;
		break;
	case 2:
		mask = 1;
		glyph = 0x19;
		break;
	}
	movmem(newpc.spells, saved, 12);
	setmem(newpc.spells, 12, 0);
	lvl = 1;
	n = 0;
	for (i = 0; i < 0x52; i++)
		if ((mask & dat_00de[i].f5) && dat_00de[i].lvl <= lvl &&
		    sub_28af(saved, i) == 0) {
			sub_2881(newpc.spells, i, 1);
			n++;
		}
	if (n == 0) {
		movmem(saved, newpc.spells, 12);
		return;
	}
	sub_32be(win2, 0x20, 3, 0);
	sub_3118(win2);
	set_cursor(win2, 1, 1);
	print_message(0x2bf, win2, 0x12);
	sub_31d1(win2);
	for (i = 0; i < 6; i++) {
		pools[i] = newpc.f28[i].cur;
		newpc.f28[i].cur = 999;
	}
	while ((spell = pick_spell(win, win2, 0)) == -1)
		;
	movmem(saved, newpc.spells, 12);
	for (i = 0; i < 6; i++)
		newpc.f28[i].cur = pools[i];
	sub_2881(newpc.spells, spell, 1);
	i = dat_00de[spell].lvl * 2 + 1;
	n = dat_00de[spell].school;
	if (dat_00de[spell].cost > newpc.f28[n].max + i)
		i = dat_00de[spell].cost - newpc.f28[n].max;
	newpc.f28[n].max += i;
	newpc.f28[n].cur += i;
	newpc.f118[kind]--;
	show_pools(win);
}

/* The eight stats, the bonus points left, hit points and stamina. */
show_stats()
{
	register int i;

	for (i = 0; i < 8; i++) {
		msg_at(i + 0xcc, sheet, 1, i + 5, 5);
		sheet->cx++;
		print_int(sheet, newpc.stats[i], 2, 1);
	}
	if (bonus >= 0) {
		set_cursor(sheet, 10, 11);
		print_message(0x453, sheet, -7);
		sheet->cx++;
		print_int(sheet, bonus, 2, 7);
	}
	msg_at(0xd4, sheet, 10, 5, 4);
	sheet->cx++;
	print_int(sheet, newpc.hp, 4, 6);
	win_putc(sheet, '/', 8);
	set_cursor(sheet, 14, 6);
	print_int(sheet, newpc.maxhp, 4, 6);
	msg_at(0xd5, sheet, 10, 8, 4);
	sheet->cx += 2;
	print_int(sheet, newpc.sp, 3, 6);
	win_putc(sheet, '/', 8);
	set_cursor(sheet, 15, 9);
	print_int(sheet, newpc.maxsp, 3, 6);
}

/* Raise each stat to the minimum in tab ('A' = 0). */
raise_stats(tab)
char *tab;
{
	register int i;

	for (i = 0; i < 8; i++)
		if (newpc.stats[i] < tab[i] - 'A')
			newpc.stats[i] = tab[i] - 'A';
}

/* Can the bonus points meet class k's minimum stats in tab? With apply set,
   spend them. */
need_stats(k, tab, apply)
int k;
char *tab;
int apply;
{
	int v, left;
	register int i;

	left = bonus;
	for (i = 0; i < 8; i++) {
		v = newpc.stats[i];
		while (tab[i] - 'A' > v) {
			v++;
			left--;
			if (apply == 1) {
				newpc.stats[i]++;
				bonus--;
				show_stats();
			}
		}
	}
	class_ok[k] = left >= 0 ? 1 : 0;
}

/* Which classes are open to the new character? */
open_classes()
{
	int k;

	for (k = 0; k <= 13; k++)
		switch (k) {
		case 0:
			need_stats(k, "MAAAAAAA", 0);
			break;
		case 1:
			need_stats(k, "AMAAAAAA", 0);
			break;
		case 2:
			need_stats(k, "AAMAAAIA", 0);
			break;
		case 3:
			need_stats(k, "AAAAMIAA", 0);
			break;
		case 4:
			need_stats(k, "KIILKIIA", 0);
			break;
		case 5:
			need_stats(k, "ANAANAAA", 0);
			break;
		case 6:
			need_stats(k, "AKAAMIMA", 0);
			break;
		case 7:
			need_stats(k, "KOAOAAKA", 0);
			break;
		case 8:
			if (newpc.sex == 1)
				need_stats(k, "KALLKLIA", 0);
			else
				class_ok[k] = 0;
			break;
		case 9:
			need_stats(k, "APPAAAIA", 0);
			break;
		case 10:
			need_stats(k, "MJMMJJOA", 0);
			break;
		case 11:
			need_stats(k, "MLAJMOIA", 0);
			break;
		case 12:
			need_stats(k, "NINAKNIA", 0);
			break;
		case 13:
			need_stats(k, "MKKMMMAA", 0);
			break;
		}
}

/* Spend bonus points on the minimum stats of class k. */
class_stats(k)
int k;
{
	switch (k) {
	case 0:
		need_stats(k, "MAAAAAAA", 1);
		break;
	case 1:
		need_stats(k, "AMAAAAAA", 1);
		break;
	case 2:
		need_stats(k, "AAMAAAIA", 1);
		break;
	case 3:
		need_stats(k, "AAAAMIAA", 1);
		break;
	case 4:
		need_stats(k, "KIILKIIA", 1);
		break;
	case 5:
		need_stats(k, "ANAANAAA", 1);
		break;
	case 6:
		need_stats(k, "AKAAMIMA", 1);
		break;
	case 7:
		need_stats(k, "KOAOAAKA", 1);
		break;
	case 8:
		need_stats(k, "KALLKLIA", 1);
		break;
	case 9:
		need_stats(k, "APPAAAIA", 1);
		break;
	case 10:
		need_stats(k, "MJMMJJOA", 1);
		break;
	case 11:
		need_stats(k, "MLAJMOIA", 1);
		break;
	case 12:
		need_stats(k, "NINAKNIA", 1);
		break;
	case 13:
		need_stats(k, "MKKMMMAA", 1);
		break;
	}
}

/* Base stats of race r. */
race_stats(r)
int r;
{
	switch (r) {
	case 0:
		raise_stats("JIIJJIIA");
		break;
	case 1:
		raise_stats("HKKHJJIA");
		break;
	case 2:
		raise_stats("LGKMHHHA");
		break;
	case 3:
		raise_stats("KHNKIGGA");
		break;
	case 4:
		raise_stats("IHGJKHNA");
		break;
	case 5:
		raise_stats("FLGGKOMA");
		break;
	case 6:
		raise_stats("MFFOIKDA");
		break;
	case 7:
		raise_stats("KHGMKIGA");
		break;
	case 8:
		raise_stats("HKHHKMKA");
		break;
	case 9:
		raise_stats("IGMKIIKA");
		break;
	case 10:
		raise_stats("KKGKHHJA");
		break;
	}
}

sex_stats(sex)
int sex;
{
	if (sex == 1) {
		newpc.stats[0] = newpc.stats[0] - 2;
		newpc.stats[6]++;
		newpc.stats[7]++;
	}
}

pick_race()
{
	int r, i, flags[20];

	for (i = 0; i <= 10; i++)
		flags[i] = 1;
	flags[11] = -1;
	sub_32be(prompt_win, 0x20, 3, 0);
	sub_2b19(prompt_win);
	set_cursor(prompt_win, 9, 1);
	print_message(0x450, prompt_win, 0x12);
	sub_32be(menu_win, 0x20, 3, 0);
	sub_2b19(menu_win);
	show_title(0x45c);
	r = menu(menu_win, 0x64, flags, 1, 1, 10, 11, 5, 0);
	clear_status();
	sub_32be(menu_win, 0x20, 3, 0);
	sub_2b19(menu_win);
	newpc.race = r;
	set_cursor(sheet, 15, 1);
	msg_puts(newpc.race + 0x64, sheet, 1);
	race_stats(r);
	show_stats();
}

pick_sex()
{
	int r, i;
	char buf[80];
	int flags[20];

	for (i = 0; i <= 1; i++)
		flags[i] = 1;
	flags[2] = -1;
	sub_32be(prompt_win, 0x20, 3, 0);
	sub_2b19(prompt_win);
	set_cursor(prompt_win, 10, 1);
	print_message(0x451, prompt_win, 0x12);
	sub_32be(menu_win, 0x20, 3, 0);
	sub_2b19(menu_win);
	show_title(0x45d);
	r = menu(menu_win, 0x8c, flags, 1, 1, 10, 11, 5, 0);
	clear_status();
	sub_32be(menu_win, 0x20, 3, 0);
	sub_2b19(menu_win);
	newpc.sex = r;
	set_cursor(sheet, 13, 1);
	get_message(newpc.sex + 0x8c, buf);
	win_putc(sheet, (unsigned char)buf[0], 1);
	win_putc(sheet, '-', 1);
	sex_stats(r);
	show_stats();
}

pick_class()
{
	int k, i, flags[20];

	open_classes();
	for (i = 0; i <= 13; i++)
		if (class_ok[i] == 1)
			flags[i] = 1;
		else
			flags[i] = 0;
	flags[14] = -1;
	sub_32be(prompt_win, 0x20, 3, 0);
	sub_2b19(prompt_win);
	set_cursor(prompt_win, 7, 1);
	print_message(0x452, prompt_win, 0x12);
	sub_32be(menu_win, 0x20, 3, 0);
	sub_2b19(menu_win);
	show_title(0x45e);
	k = menu(menu_win, 0x78, flags, 1, 1, 10, 11, 5, 0);
	clear_status();
	sub_32be(menu_win, 0x20, 3, 0);
	sub_2b19(menu_win);
	newpc.klass = k;
	msg_at(newpc.klass + 0x78, sheet, 13, 2, 1);
	class_stats(k);
	show_stats();
}

/* Distribute the remaining bonus points over the stats. */
place_bonus()
{
	int key, i, added[8];

	sub_32be(prompt_win, 0x20, 3, 0);
	sub_2b19(prompt_win);
	set_cursor(prompt_win, 7, 1);
	print_message(0x460, prompt_win, 0x12);
	set_cursor(prompt_win, 1, 2);
	print_message(0x454, prompt_win, 0x12);
	prompt_win->cx += 2;
	print_message(0x455, prompt_win, 0x12);
	setmem(added, 16, 0);
	i = 0;
	set_cursor(sheet, 7, i + 5);
	win_putc(sheet, 'b', 7);
	sub_0c16(0, prompt_win->x + 1, prompt_win->y + 2, prompt_win->x + 1, prompt_win->y + 2);
	sub_0c16(1, prompt_win->x + 2, prompt_win->y + 2, prompt_win->x + 2, prompt_win->y + 2);
	sub_0c16(2, prompt_win->x + 0x15, prompt_win->y + 2, prompt_win->x + 0x15, prompt_win->y + 2);
	sub_0c16(3, prompt_win->x + 0x16, prompt_win->y + 2, prompt_win->x + 0x16, prompt_win->y + 2);
	sub_0c16(4, 0xff, 0, 0, 0);
	do {
		set_cursor(prompt_win, 12, 3);
		if (bonus == 0) {
			print_message(0x456, prompt_win, 0x12);
			sub_0c16(4, prompt_win->x + 0x12, prompt_win->y + 3,
			    prompt_win->x + 0x12, prompt_win->y + 3);
			sub_0c16(5, 0xff, 0, 0, 0);
		} else {
			while (prompt_win->cx < 0x26)
				sub_23e3(prompt_win, ' ', 3);
			sub_0c16(4, 0xff, 0, 0, 0);
		}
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
			if (added[i] > 0) {
				newpc.stats[i]--;
				added[i]--;
				bonus++;
				play_sound(1);
				show_stats();
			} else
				play_sound(0);
			break;
		case 2:
			set_cursor(sheet, 7, i + 5);
			win_putc(sheet, ' ', 7);
			if (i > 0)
				i--;
			else
				i = 6;
			set_cursor(sheet, 7, i + 5);
			win_putc(sheet, 'b', 7);
			break;
		case 3:
			if (newpc.stats[i] < 18 && bonus > 0) {
				newpc.stats[i]++;
				added[i]++;
				bonus--;
				play_sound(1);
				show_stats();
			} else
				play_sound(0);
			break;
		case 4:
			set_cursor(sheet, 7, i + 5);
			win_putc(sheet, ' ', 7);
			if (i < 6)
				i++;
			else
				i = 0;
			set_cursor(sheet, 7, i + 5);
			win_putc(sheet, 'b', 7);
			break;
		}
		if (key == 5 && bonus > 0)
			play_sound(0);
	} while (key != 5 || bonus > 0);
	set_cursor(sheet, 7, i + 5);
	win_putc(sheet, ' ', 7);
}

/* Spin the karma value until Enter or a click stops it. */
roll_karma()
{
	int spin;

	sub_32be(prompt_win, 0x20, 3, 0);
	sub_2b19(prompt_win);
	set_cursor(prompt_win, 9, 1);
	print_message(0x457, prompt_win, 0x12);
	spin = 1;
	do {
		newpc.stats[7] = rnd(19);
		if (newpc.sex == 1)
			newpc.stats[7]++;
		set_cursor(sheet, 5, 12);
		print_int(sheet, newpc.stats[7], 2, 1);
		if (sub_0c42())
			spin = 0;
		if (sub_2643(1) == 1 && (unsigned char)sub_2724(1) == '\r')
			spin = 0;
	} while (spin);
	show_stats();
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* The closer the karma is to k, the better the reaction. */
set_react(i, k)
int i, k;
{
	newpc.react[i] = 40 - ABS(newpc.stats[7] - k) * 4;
}

init_react()
{
	set_react(0, 9);
	set_react(1, 9);
	set_react(2, 9);
	set_react(3, 9);
	set_react(4, 9);
	set_react(5, 9);
	set_react(6, 9);
	set_react(7, 9);
	set_react(8, 9);
	set_react(9, 9);
	set_react(10, 9);
	set_react(11, 9);
	set_react(12, 9);
	set_react(13, 9);
	set_react(14, 9);
	set_react(15, 9);
	set_react(16, 9);
	set_react(17, 9);
	set_react(18, 9);
	set_react(19, 9);
	set_react(20, 9);
	set_react(21, 9);
	set_react(22, 9);
	set_react(23, 9);
	set_react(24, 9);
	set_react(25, 9);
	set_react(26, 9);
	set_react(27, 9);
	set_react(28, 9);
	set_react(29, 9);
	set_react(30, 9);
	set_react(31, 9);
}
