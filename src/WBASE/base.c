/* WBASE overlay */

#include "wiz.h"

extern int dat_4fce;

ovmain()
{
	if (game_state == 7)
		sub_7345();
	if (game_state == 4)
		sub_709a();
	if (game_state == 0x18) {
		sub_76b5();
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
extern char *dat_4fbc;
extern struct window *active_window;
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
			sub_4d1b(anim_frame, anim_x, anim_y);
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
				sub_4d1b(anim_frame, anim_x, anim_y);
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
