/* WPCMK: character creation */
#include "wiz.h"

extern int dat_4fc4, dat_3596, dat_0846;
struct rect { unsigned char a, b, c, d; };
extern struct rect dat_3598[];
extern char dat_541e[];
extern struct window *dat_546e;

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
	set_cursor(dat_546e, 0x15, 5);
	do
		sub_23e3(dat_546e, ' ', 3);
	while (dat_546e->cx < 0x27);
}

/* Show message msg centered on the status line. */
show_title(msg)
int msg;
{
	char buf[40];

	clear_status();
	get_message(msg, buf);
	set_cursor(dat_546e, 30 - (strlen(buf) + 1) / 2, 5);
	sub_251d(dat_546e, buf, 3);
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
