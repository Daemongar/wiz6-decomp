/* WMAZE: walking the maze */
#include "wiz.h"
#include "save.h"
#include "maze.h"

char *malloc();
extern int dat_3304, dat_3306;
extern long dat_07d2[], dat_080a[];
extern char dat_4eeb, dat_4eea;
extern int dat_4f9c, dat_4f9e, dat_4fa0, dat_4fa2, dat_4fa4;
extern unsigned char dat_4e08[], dat_4e68[];
extern char scen_hdr[][10];
extern int dat_4fce, dat_4f8a, dat_4ee8, dat_4eca;

ovmain()
{
	if (game_state == 0x17)
		flee(rnd(10) + 4);
	if (game_state == 6)
		sub_4937(game_state_arg);
	if (game_state == 5)
		maze_loop();
	return 0;
}

sub_45a6()
{
	if (dat_4faa == 0) {
		dat_4faa = (struct maze *)malloc(dat_3304);
		dat_4eeb = 1;
	}
	if (dat_4fa8 == 0) {
		dat_4fa8 = (struct mevents *)malloc(dat_3306);
		dat_4eea = 1;
	}
	if (dat_4eeb == 1)
		far_move(dat_07d2[game_state_arg], (char far *)dat_4faa, dat_3304);
	if (dat_4eea == 1)
		far_move(dat_080a[game_state_arg], (char far *)dat_4fa8, dat_3306);
	dat_4eeb = 0;
	dat_4eea = 0;
	dat_4fa4 = dat_4faa->ox[dat_4f9c] + dat_4fa0;
	dat_4fa2 = dat_4faa->oy[dat_4f9c] + dat_4f9e;
}

sub_4655()
{
	if (rnd(40) > 0) {
		sub_2858();
		sub_2858();
	} else
		play_sound(rnd(3) + 10);
}

sub_467b(a)
{
	int i, r, k;

	i = rnd(100) % 4;
	r = rnd(100);
	k = r < 74 ? 0 : r < 92 ? 1 : 2;
	return dat_4faa->mons[a * 12 + i * 3 + k];
}

sub_46e8(a)
{
	int k;

	k = rnd(100) < dat_4faa->group_pct[a] ? 0 : 1;
	return sub_2925(dat_4faa->groups, a * 2 + k, 4);
}

sub_4735(z, x, y, v)
{
	register int i, cell;
	int a, b;

	x = (x + 8) % 8;
	y = (y + 8) % 8;
	cell = z * 64 + y * 8 + x;
	if (sub_28af(dat_4e08, cell) == v)
		return;
	sub_2881(dat_4e08, cell, v);
	if (v == 0) {
		for (i = 0; i < 5; i++) {
			a = sub_2925(dat_4faa->lair_x, z * 5 + i, 3);
			b = sub_2925(dat_4faa->lair_y, z * 5 + i, 3);
			if (a == x && b == y) {
				sub_28da(dat_4faa->lair_x, z * 5 + i, 3, 0);
				sub_28da(dat_4faa->lair_y, z * 5 + i, 3, 0);
			}
		}
	}
	if (sub_2925(dat_4faa->north, cell, 2) == 0 && y < 7)
		sub_4735(z, x, y + 1, v);
	if (sub_2925(dat_4faa->east, cell, 2) == 0 && x < 7)
		sub_4735(z, x + 1, y, v);
	if (y > 0 && sub_2925(dat_4faa->north, z * 64 + y * 8 + x - 8, 2) == 0)
		sub_4735(z, x, y - 1, v);
	if (x > 0 && sub_2925(dat_4faa->east, z * 64 + y * 8 + x - 1, 2) == 0)
		sub_4735(z, x - 1, y, v);
}

sub_4937(n)
{
	register int i, j;
	int a, b, c, d;

	need_disk(2, game_state_arg = n);
	if (game_state_arg < 0) {
		game_state = 7;
		return;
	}
	dat_4eeb = 1;
	dat_4eea = 1;
	sub_45a6();
	movmem(scen_hdr[game_state_arg], dat_4eec[game_state_arg], 10);
	dat_4fce = 5;
	dat_4f8a = -1;
	setmem(dat_4e68, 0x60, 0);
	dat_4ee8 = dat_4fa8->first[dat_4f9c];
	for (i = 0; i < 12; i++) {
		j = dat_4fa8->first[i];
		while (j < 0x90 && dat_4fa8->z[j] == i) {
			if (dat_4fa8->kind[j] > 0)
				sub_2881(dat_4e68, i * 64 + dat_4fa8->y[j] * 8 + dat_4fa8->x[j], 1);
			j++;
		}
	}
	setmem(dat_4e08, 0x60, 0);
	for (j = 0; j < 5; j++)
		for (i = 0; i < 12; i++) {
			a = sub_2925(dat_4faa->lair_x, i * 5 + j, 3);
			b = sub_2925(dat_4faa->lair_y, i * 5 + j, 3);
			if (a + b > 0)
				sub_4735(i, a, b, 1);
		}
	if (game_state_arg != 8)
		dat_4eca = 0;
	game_state = 5;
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
extern int dat_0526[], dat_0532[], dat_43d0[];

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
	status = dat_0526[party[n].status];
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
		if (party[n].equip[k] != 0xff &&
		    party[n].items[party[n].equip[k]].id > 0)
			sub_23e3(win, (unsigned char)(party[n].items[party[n].equip[k]].glyph + 1), 4);
		else
			sub_23e3(win, (unsigned char)(k + 0x25), 4);
	}
	gauge(win, x + 5, y + 1, party[n].hp, party[n].maxhp, 0x56);
	gauge(win, x + 6, y + 1, party[n].sp, party[n].maxsp, 0x63);
}

extern char dat_501e[], dat_5028[];
extern int dat_5032, dat_5034, dat_5036, dat_5038, anim_frame, dat_363e;

sub_4e89()
{
	int i;

	get_message(0x7d0, dat_501e);
	get_message(0x7d1, dat_5028);
	for (i = 0; i < nparty; i++)
		draw_member(i);
	dat_5032 = 1;
	dat_5034 = 1;
	dat_5036 = 0;
	anim_frame = 0;
	dat_363e = 0;
}

/* Member n's name in the chooser grid, normal colour. */
member_name(win, n)
struct window *win;
int n;
{
	set_cursor(win, n % 2 * 9 + 2, n / 2 + 1);
	sub_251d(win, party[n].name, 3);
}

extern struct window *active_window;
struct window *open_window();
extern int dat_4fc4, dat_0846;
struct rect { unsigned char x1, y1, x2, y2; };
extern struct rect dat_3598[];

/* Prompt with message msg and pick a member; with cancel == 1 the
   choice may also be "cancel" (-1). */
choose_member(msg, cancel)
int msg, cancel;
{
	int c;
	struct window *win;
	int sel;
	char lbl1[10];
	char lbl2[10];
	char prompt[80];
	int px, py, x, y;
	register int i;

	if (nparty < 2)
		return 0;
	win = open_window(0, 0x13, 0x13, 5, 0x19, -4, 0, 0);
	sub_32be(win, 0x20, 3, 0);
	sub_09fb(active_window, 0);
	sub_0a42(active_window, 0);
	sub_2a63();
	get_message(msg, prompt);
	set_cursor(active_window, 10 - (strlen(prompt) + (cancel == 1 ? 5 : 0) + 1) / 2, 0);
	sub_251d(active_window, prompt, 3);
	if (cancel == 1) {
		active_window->cx++;
		px = active_window->cx;
		py = active_window->cy;
		get_message(0x7eb, lbl1);
		get_message(0x7ec, lbl2);
		if (dat_0846 == 1)
			sub_251d(active_window, lbl1, 3);
		else
			win_puts(active_window, lbl2, -5);
	}
	for (i = 0; i < nparty; i++) {
		x = i % 2 * 9 + 2;
		y = i / 2 + 1;
		set_cursor(win, x, y);
		sub_251d(win, party[i].name, 3);
		sub_0c16(i, win->x + x, win->y + y,
		    strlen(party[i].name) + win->x + x - 1, win->y + y);
	}
	sub_0c16(nparty, 0xff, 0, 0, 0);
	if (cancel == 1) {
		sub_0c16(nparty, active_window->x + px, active_window->y + py,
		    strlen(lbl2) + active_window->x + px - 1, active_window->y + py);
		sub_0c16(nparty + 1, 0xff, 0, 0, 0);
	}
	sel = cancel == 1 ? -1 : 0;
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
		c = get_choice(dat_5028, dat_3598);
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
					if (sel - 2 >= 0) {
						member_name(win, sel);
						sel -= 2;
					} else if (cancel == 1) {
						member_name(win, sel);
						sel = -1;
					}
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
	sub_09fb(active_window, 0);
	close_window(win, 0);
	return sel;
}

/* Wait n/2 seconds or so, animating; a key or click sets dat_5038. */
sub_533b(n)
{
	sub_280c();
	n *= 5;
	while (n > 0) {
		if (sub_0c42()) {
			dat_5038 = 1;
			return;
		}
		if (sub_2643(1) && sub_2724(1) == 13) {
			dat_5038 = 1;
			return;
		}
		if (dat_5036 == 0) {
			anim_frame = (anim_frame + 1) % 2;
			show_maze();
		} else
			sub_4655();
		dat_5036 = (dat_5036 + 1) % 10;
		n--;
	}
}

/* Show str centred in the prompt window. */
sub_53b8(str)
char *str;
{
	sub_09fb(active_window, 1);
	center_text(active_window, str, 0, 0x12);
	sub_280c();
}

/* Show message msg centred in the prompt window. */
sub_53e5(msg)
{
	char buf[80];

	get_message(msg, buf);
	sub_53b8(buf);
}

extern int dat_4fca;

/* The party dies: message msg, everyone to condition 3. */
sub_5404(msg)
{
	int i;

	show_maze();
	sub_53e5(msg);
	for (i = 0; i < nparty; i++) {
		if (party[i].status < 3)
			play_sound(party[i].sex + 8);
		party[i].status = 3;
		party[i].hp = 0;
		party[i].sp = 0;
		draw_member(i);
		sub_533b(2);
	}
	sub_533b(dat_4fca * 2);
	sub_09fb(active_window, 1);
	game_state = 8;
}

/* The wall on side kind (0 north - 3 west) of square x, y in region z. */
sub_548e(kind, z, x, y, a, b)
{
	switch (kind) {
	case 0:
		return sub_2925(dat_4faa->north, z * 64 + y * 8 + x, 2);
	case 1:
		return sub_2925(dat_4faa->east, z * 64 + y * 8 + x, 2);
	case 2:
		return south_wall(a, b, x, y, z);
	case 3:
		return west_wall(a, b, x, y, z);
	}
}

extern int dat_3596;

/* Wait for a key from keys or a click in rects, animating the view. */
get_choice(keys, rects)
char *keys;
struct rect *rects;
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
			if (dat_5036 == 0) {
				anim_frame = (anim_frame + 1) % 2;
				show_maze();
			} else
				sub_4655();
			dat_5036 = (dat_5036 + 1) % 10;
		}
		if ((r = sub_3350(keys, (unsigned char)sub_2724(1))) >= 0)
			return r;
	}
}

extern struct timed dat_4ec8[];

sub_55b7(n)
{
	register int i;

	for (i = 0; i < 6; i++) {
		dat_4ec8[i].time -= n;
		if (dat_4ec8[i].time <= 0) {
			dat_4ec8[i].time = 0;
			if (i != 0)
				dat_4ec8[i].power = 0;
		}
	}
}

extern int dat_4ee0[];
extern int dat_4f86, dat_4f8c, dat_4f8e, dat_4f90, dat_4f92, dat_4f94, dat_4f96;
extern int dat_4f98, dat_4f9a, dat_503a;

/* Move n squares in direction dir. */
sub_55ef(dir, n)
{
	dat_5034 = 1;
	setmem(dat_4ee0, 8, 0);
	dat_4f86 = 0;
	switch (dir) {
	case 0:
		dat_4fa2 += n;
		break;
	case 1:
		dat_4fa4 += n;
		break;
	case 2:
		dat_4fa2 -= n;
		break;
	case 3:
		dat_4fa4 -= n;
		break;
	}
}

/* Remember the party's position. */
save_pos()
{
	dat_4f96 = dat_4fa4;
	dat_4f94 = dat_4fa2;
	dat_4f92 = dat_4fa0;
	dat_4f90 = dat_4f9e;
	dat_4f8e = dat_4f9c;
	dat_4f98 = game_state_arg;
	dat_4f8c = dat_4f9a;
}

/* Message msg, sound snd, pause t. */
sub_567c(msg, snd, t)
{
	sub_53e5(msg);
	sub_280c();
	play_sound(snd);
	sub_533b(t);
	sub_09fb(active_window, 1);
}

/* Go back to the position save_pos remembered. */
restore_pos()
{
	dat_4fa4 = dat_4f96;
	dat_4fa2 = dat_4f94;
	dat_4fa0 = dat_4f92;
	dat_4f9e = dat_4f90;
	dat_4f9c = dat_4f8e;
	dat_4f9a = dat_4f8c;
	locate(&dat_4fa0, &dat_4f9e, &dat_4f9c, dat_4fa4, dat_4fa2);
	dat_503a = 0x805;
	dat_5034 = 0;
}

/* Step one square in direction dir; 1 if the party died. */
step(dir)
int dir;
{
	int a, b, c;
	register int cell;

	save_pos();
	cell = dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0;
	dat_5032 = 1;
	c = sub_2925(dat_4faa->feature, cell, 4);
	if ((c == 1 || c == 2) && sub_2925(dat_4faa->facing, cell, 2) == dir)
		dat_5032 = 0;
	sub_55ef(dir, 1);
	if (locate(&dat_4fa0, &dat_4f9e, &dat_4f9c, dat_4fa4, dat_4fa2)) {
		if (game_state_arg == 10 || game_state_arg == 12) {
			restore_pos();
			return 0;
		}
		sub_5404(0x7e6, 4);
		return 1;
	}
	cell = dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0;
	a = sub_28af(dat_4faa->pit, cell);
	b = sub_28af(dat_4faa->noceil, cell);
	if (dat_4eca == 1 && a == 0)
		dat_4eca = 0;
	if (a == 1) {
		switch (game_state_arg) {
		case 0:
		case 2:
		case 3:
		case 4:
		case 6:
		case 11:
			sub_5404(10000, 4);
			return 1;
		case 1:
			if (dat_4f9c == 10) {
				show_maze();
				play_sound(8);
				if (dat_4fa0 < 4) {
					dat_4f9c = 4;
					dat_4fa0 += 4;
					dat_4f9e += 3;
				} else {
					dat_4f9c = 5;
					dat_4fa0 -= 4;
					dat_4f9e += 3;
				}
				dat_4fa4 = dat_4faa->ox[dat_4f9c] + dat_4fa0;
				dat_4fa2 = dat_4faa->oy[dat_4f9c] + dat_4f9e;
				locate(&dat_4fa0, &dat_4f9e, &dat_4f9c, dat_4fa4, dat_4fa2);
				a = 0;
				b = 0;
				save_pos();
			} else {
				sub_5404(10000, 4);
				return 1;
			}
			break;
		case 5:
			break;
		case 8:
		case 10:
		case 12:
			if ((game_state_arg != 12 || dat_4f9c < 9) && dat_4eca == 0) {
				restore_pos();
				return 0;
			}
			break;
		}
	}
	if (b == 1) {
		switch (game_state_arg) {
		case 2:
			sub_5404(0x7e6, 4);
			return 1;
		}
	}
	dat_4ee8 = dat_4fa8->first[dat_4f9c];
	return 0;
}

/* Try to move in direction rel (relative to facing). */
sub_5949(rel)
int rel;
{
	int k, dir;

	dat_503a = 0x7e4;
	dir = (dat_4f9a + rel + 4) % 4;
	k = sub_548e(dir, dat_4f9c, dat_4fa0, dat_4f9e, dat_4fa4, dat_4fa2);
	switch (dat_4ee0[dir]) {
	case 0:
		if (k < 2) {
			if (step(dir))
				return;
		} else if (k == 3 && dir == dat_4f9a) {
			play_sound(4);
			dat_363e = 1;
			show_maze();
			play_sound(13);
			delay(2);
			dat_363e = 2;
			show_maze();
			delay(2);
			dat_363e = 0;
			if (step(dir))
				return;
		}
		if (dat_5034 == 0)
			sub_567c(dat_503a, dat_503a == 0x7e4 ? 2 : 0, 2);
		break;
	case 1:
	case 2:
		if (k == 3 && dir == dat_4f9a)
			sub_567c(0x7e5, 2, dat_4fca / 2);
		else
			sub_567c(dat_503a, 2, 2);
		break;
	case 3:
		if (k == 2) {
			if (step(dir))
				return;
		} else
			sub_567c(dat_503a, 2, 2);
		break;
	}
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

/*
 * Menu of messages first+i for each avail[i] == 1 (list ends at -1),
 * laid out in columns of `rows`.  Returns the chosen i; with
 * cancel == 1 the choice may also be "cancel" (-1).
 */
menu(win, first, avail, x0, y0, colw, rows, hilite, cancel)
struct window *win;
int first, *avail, x0, y0, colw, rows, hilite, cancel;
{
	int i, n, sel;
	int map[15];
	char text[15][40];
	char lbl1[10];
	char lbl2[10];
	int px, py, cx, cy;

	if (cancel == 1) {
		px = active_window->cx;
		py = active_window->cy;
		get_message(0x7eb, lbl1);
		get_message(0x7ec, lbl2);
		if (dat_0846 == 1)
			sub_251d(active_window, lbl1, 3);
		else
			win_puts(active_window, lbl2, 0 - hilite);
	}
	n = 0;
	i = 0;
	while (avail[i] != -1) {
		if (avail[i] == 1) {
			cx = n / rows * colw + x0;
			cy = n % rows + y0;
			set_cursor(win, cx, cy);
			get_message(first + i, text[n]);
			if (dat_0846 == 0 && cancel == 0 && n == 0)
				win_puts(win, text[n], 0 - hilite);
			else
				sub_251d(win, text[n], 3);
			map[n] = i;
			sub_0c16(n, win->x + cx, win->y + cy,
			    strlen(text[n]) + win->x + cx - 1, win->y + cy);
			n++;
		}
		i++;
	}
	sub_0c16(n, 0xff, 0, 0, 0);
	if (cancel == 1) {
		sub_0c16(n, active_window->x + px, active_window->y + py,
		    strlen(lbl2) + active_window->x + px - 1, active_window->y + py);
		sub_0c16(n + 1, 0xff, 0, 0, 0);
	}
	sel = cancel == 1 ? -1 : 0;
	do {
		if (dat_0846 == 0) {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				win_puts(active_window, lbl2, 0 - hilite);
			} else {
				set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
				win_puts(win, text[sel], 0 - hilite);
			}
		}
		i = get_choice(dat_5028, dat_3598);
		if (dat_4fc4 == 1) {
			sel = i < n ? i : -1;
			i = 5;
		} else
			switch (i) {
			case 1:
				if (sel != -1 && sel - rows >= 0) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel -= rows;
				}
				break;
			case 2:
				if (sel != -1) {
					if (sel % rows > 0) {
						draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
						sel--;
					} else if (cancel == 1) {
						draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
						sel = -1;
					}
				}
				break;
			case 3:
				if (sel != -1 && sel + rows < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel += rows;
				}
				break;
			case 4:
				if (sel == -1) {
					set_cursor(active_window, px, py);
					sub_251d(active_window, lbl1, 3);
					sel = 0;
				} else if (sel % rows < rows - 1 && sel + 1 < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel++;
				}
				break;
			}
	} while (i != 5);
	if (sel == -1)
		return -1;
	return map[sel];
}

/* Swap order[a] and order[b] and redraw both names in the grid. */
sub_5fa1(win, a, b, order)
struct window *win;
int a, b, *order;
{
	int t;

	t = order[a];
	order[a] = order[b];
	order[b] = t;
	set_cursor(win, a % 2 * 9 + 2, a / 2 + 1);
	sub_251d(win, party[order[a]].name, 3);
	set_cursor(win, b % 2 * 9 + 2, b / 2 + 1);
	sub_251d(win, party[order[b]].name, 3);
}

extern int cur_member, dat_43dc[];

/* Pick the members one by one to put the party in a new order. */
reorder()
{
	int j;
	struct pc tmp[6];
	int a[6], b[6];
	int i, n;

	n = nparty;
	for (i = 0; i < n - 1; i++) {
		cur_member = choose_member(0x7f5, 0);
		tmp[i] = party[cur_member];
		a[i] = dat_43dc[cur_member];
		b[i] = dat_43d0[cur_member];
		nparty--;
		for (j = cur_member; j < nparty; j++) {
			party[j] = party[j + 1];
			dat_43dc[j] = dat_43dc[j + 1];
			dat_43d0[j] = dat_43d0[j + 1];
		}
	}
	tmp[n - 1] = party[0];
	a[n - 1] = dat_43dc[0];
	b[n - 1] = dat_43d0[0];
	nparty = n;
	for (j = 0; j < nparty; j++) {
		party[j] = tmp[j];
		dat_43dc[j] = a[j];
		dat_43d0[j] = b[j];
		draw_member(j);
	}
}

/* Member n recovers: hp by rnd(r) and the heal, drain and poison rates times d, sp by
   s percent, conditions wear off by d, and with k > 0 mana. */
sub_61f8(n, r, s, d, k)
int n, r, s, d, k;
{
	int x, i, t;

	if (party[n].status < 3) {
		party[n].hp += rnd(r) + party[n].heal * d - party[n].drain * d - party[n].poison * d;
		if (party[n].hp > party[n].maxhp)
			party[n].hp = party[n].maxhp;
		if (party[n].hp <= 0) {
			party[n].hp = 0;
			party[n].sp = 0;
			party[n].status = 3;
			play_sound(party[n].sex + 8);
		} else {
			if (party[n].sp <= 0) {
				party[n].sp = 0;
				party[n].cond[2] = rnd(6) + 6;
			}
			if (s > 0) {
				t = (long)party[n].maxsp * s / 100;
				party[n].sp += rnd(t / 2) + t / 2 + 1;
				if (party[n].sp > party[n].maxsp)
					party[n].sp = party[n].maxsp;
			}
			for (i = 0; i < 10; i++) {
				t = party[n].cond[i];
				if (t > 0 && t != 0xff) {
					t -= d;
					if (t < 0)
						t = 0;
					party[n].cond[i] = t;
				}
			}
			if (party[n].cond[5] == 0 || party[n].poison == 0) {
				party[n].cond[5] = 0;
				party[n].poison = 0;
			}
			if (k > 0) {
				for (i = 0; i < 6; i++) {
					if (party[n].mana_regen[i] < 1)
						party[n].mana_regen[i] = 1;
					party[n].mana[i].cur += rnd(party[n].mana_regen[i] + 1);
					if (party[n].mana[i].cur > party[n].mana[i].max)
						party[n].mana[i].cur = party[n].mana[i].max;
				}
			}
		}
		draw_member(n);
	}
}

extern long dat_4f78, dat_4f7c, dat_4f80;
extern unsigned char dat_3593;

/* Rest up to 8 hours; 1 if something interrupts. */
rest()
{
	int i, x1, x2, left, t, k, chance;

	sub_53e5(0x7f4);
	dat_5038 = 0;
	left = 8;
	dat_4f78 += dat_4f80 - dat_4f7c;
	t = dat_4f78 / 60;
	k = 0;
	while (t >= 4) {
		k++;
		t -= 4;
		dat_4f78 -= 240;
	}
	dat_4f7c = dat_4f80;
	while (left > 0 && dat_5038 == 0 && game_state == 5) {
		for (i = 0; i < nparty; i++) {
			party[i].cond[2] = 10;
			draw_member(i);
		}
		sub_533b(10);
		left--;
		dat_4f80 += 60;
		sub_55b7(60);
		for (i = 0; i < nparty; i++) {
			sub_61f8(i, k > 0 ? party[i].rest_hp + 1 : 0, party[i].rest_sp, 6, 1);
			party[i].cond[2] = rnd(5);
			if (party[i].poison > 0)
				party[i].poison--;
		}
		k--;
		party[rnd(nparty)].cond[2] = 0;
		chance = dat_3593 == 1 ? 0x3de : 0x3cf;
		if (rnd(1000) >= chance)
			return 1;
		if (sub_2643(1) && sub_2724(1) == 13)
			dat_5038 = 1;
	}
	for (i = 0; i < nparty; i++) {
		if (party[i].sp > (long)party[i].maxsp * 3 / 4)
			party[i].cond[2] = 0;
		draw_member(i);
	}
	return 0;
}

/* 1 if member n can act; else beeps. */
can_act(n)
int n;
{
	int ok;

	ok = 1;
	if (party[n].status != 0)
		ok = 0;
	if (party[n].cond[2] > 0 || party[n].cond[3] > 0)
		ok = 0;
	if (ok == 0)
		play_sound(0);
	return ok;
}

/* Error message str with a beep. */
sub_6631(str)
char *str;
{
	sub_53b8(str);
	play_sound(0);
	sub_533b(dat_4fca);
}

extern int dat_3318, disk_id;
extern struct window *dat_4fb0, *dat_4fb2;

#define SAVE_FAILED { \
	sub_6631(errmsg); \
	close(fd); \
	if (swapped) \
		insert_disk(dir0, disk, reopen, 1); \
	return -1; \
}

/* Write SAVEGAME.DBS. Returns 0, or -1 on error. */
save_game()
{
	int i, j, fd;
	struct savestate st;
	struct pc rec;
	char buf1[0x542];
	char buf2[0x6cc];
	int n;
	char path[40];
	char unused[82];
	int swapped, disk;
	char dir0[20];
	char dir3[20];
	char errmsg[40];
	char msg[40];
	int reopen;

	swapped = 0;
	disk = disk_id;
	disk = dat_3592 == 5 && disk > 0 ? disk + 2 : disk;
	get_message(0x8d1, msg);
	get_message(0x8d2, errmsg);
	sub_09fb(active_window, 0);
	sub_3640();
	copy_thru(dir0, data_dirs[0], ':');
	copy_thru(dir3, data_dirs[3], ':');
	reopen = 1;
	strcpy(path, dir0);
	if (strlen(dir3) > 0) {
		if (strcmp(dir0, dir3) == 0 || dat_3592 == 5)
			swapped = 1;
		insert_disk(dir3, -1, swapped, 0);
		reopen = swapped != 0 ? 0 : 1;
		strcpy(path, data_dirs[3]);
	} else if (dat_3592 > 1) {
		swapped = 1;
		insert_disk(dir0, -1, swapped, 0);
		reopen = swapped != 0 ? 0 : 1;
		strcpy(path, dir0);
	} else if (strlen(data_dirs[3]) > 0)
		strcpy(path, data_dirs[3]);
	strcat(path, "SAVEGAME.DBS");
	sub_0a42(dat_4fb2, 0);
	sub_31d1(dat_4fb0);
	sub_2a63();
	if ((fd = open(path, 0x301)) == -1) {
		sub_6631(errmsg);
		if (swapped)
			insert_disk(dir0, disk, reopen, 1);
		return -1;
	}
	lseek(fd, 0L, 0);
	sub_53b8(msg);
	far_move((char far *)dat_4faa, dat_07d2[game_state_arg], dat_3304);
	far_move((char far *)dat_4fa8, dat_080a[game_state_arg], dat_3306);
	movmem(dat_4eec[game_state_arg], scen_hdr[game_state_arg], 10);
	if ((n = write(fd, scen_hdr, 0x19e)) <= 0)
		SAVE_FAILED;
	for (j = 0; j < dat_3318; j++) {
		if (j < 14) {
			far_move(dat_07d2[j], (char far *)buf1, dat_3304);
			far_move(dat_080a[j], (char far *)buf2, dat_3306);
		} else {
			setmem(buf1, 0x542, 0);
			setmem(buf2, 0x6cc, 0);
		}
		if ((n = write(fd, buf1, dat_3304)) <= 0)
			SAVE_FAILED;
		if ((n = write(fd, buf2, dat_3306)) <= 0)
			SAVE_FAILED;
	}
	st.x = dat_4fa4;
	st.y = dat_4fa2;
	st.lx = dat_4fa0;
	st.ly = dat_4f9e;
	st.region = dat_4f9c;
	st.facing = dat_4f9a;
	st.map = game_state_arg;
	st.old_x = dat_4f96;
	st.old_y = dat_4f94;
	st.old_lx = dat_4f92;
	st.old_ly = dat_4f90;
	st.old_region = dat_4f8e;
	st.old_facing = dat_4f8c;
	st.last_map = dat_4f98;
	for (i = 0; i < 6; i++) {
		st.effects[i].time = dat_4ec8[i].time;
		st.effects[i].power = dat_4ec8[i].power;
	}
	st.clock = dat_4f80;
	st.last_rest = dat_4f7c;
	st.rested = dat_4f78;
	st.nparty = nparty;
	if ((n = write(fd, &st, 0x42)) <= 0)
		SAVE_FAILED;
	for (i = 0; i < nparty; i++) {
		rec = party[i];
		if ((n = write(fd, &rec, 0x1b0)) <= 0)
			SAVE_FAILED;
	}
	close(fd);
	if (swapped)
		insert_disk(dir0, disk, reopen, 1);
	return 0;
}

extern int dat_503c;

/* The disk options menu. */
sub_6bcd()
{
	int a, b, i;
	int avail[15];
	struct window *win;

	win = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	sub_32be(win, 0x20, 3, 0);
	sub_09fb(active_window, 0);
	sub_09fb(dat_4fb2, 0);
	sub_2a63();
	dat_503c = 1;
	sub_53e5(0x898);
	for (i = 0; i <= 5; i++)
		avail[i] = 1;
	avail[3] = 0;
	avail[6] = -1;
	i = menu(win, 0x899, avail, 1, 1, 0x14, 3, 5, 0);
	close_window(win, 0);
	switch (i) {
	case 0:
		save_game();
		break;
	case 1:
		if (save_game() != -1)
			game_state = 7;
		break;
	case 2:
		game_state = 7;
		break;
	case 3:
		break;
	case 4:
		game_state = 0x18;
		dat_4fce = 0x19;
		break;
	case 5:
		break;
	}
	sub_0a42(dat_4fb2, 0);
}

extern int *dat_4f84, dat_4338, dat_4354;

/* The camp menu. */
camp_menu()
{
	int a, b, i;
	int avail[15];
	struct window *win;
	char unused[20];

	sub_3118(dat_4fb0);
	win = open_window(0, 0x13, 0x13, 5, 0x14, -4, 0, 0);
	sub_32be(win, 0x20, 3, 0);
	sub_09fb(active_window, 0);
	sub_0a42(active_window, 0);
	sub_2a63();
	dat_503c = 1;
	set_cursor(active_window, 3, 0);
	print_message(0x7d2, active_window, 0x12);
	active_window->cx++;
	for (i = 0; i <= 8; i++)
		avail[i] = 1;
	if (nparty < 2)
		avail[5] = 0;
	avail[9] = -1;
	i = menu(win, 0x7d5, avail, 1, 1, 7, 3, 5, 0);
	close_window(win, 0);
	switch (i) {
	case 0:
		sub_ccd2();
		sub_55b7(1);
		break;
	case 1:
		if ((cur_member = choose_member(0x7ea, 1)) != -1) {
			sub_55b7(1);
			game_state = 0x11;
			dat_4fce = 5;
		}
		break;
	case 2:
		if ((cur_member = choose_member(0x7ed, 1)) != -1 && can_act(cur_member)) {
			sub_55b7(1);
			game_state = 0x13;
			dat_4fce = 5;
		}
		break;
	case 3:
		if ((cur_member = choose_member(0x7ef, 1)) != -1 && can_act(cur_member)
		    && party[cur_member].nitems > 0) {
			sub_55b7(1);
			game_state = 0x14;
			dat_4fce = 5;
		}
		break;
	case 4:
		sub_db1e();
		sub_55b7(1);
		break;
	case 5:
		reorder();
		break;
	case 6:
		if (rest() == 1) {
			*dat_4f84 = sub_467b(sub_46e8(dat_4f9c));
			dat_4338 = 0;
			dat_4354 = 0;
			game_state = 10;
		}
		break;
	case 7:
		sub_6bcd();
		break;
	case 8:
		break;
	}
	sub_31d1(dat_4fb0);
	sub_09fb(active_window, 0);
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

extern int dat_503e, dat_4f88;

/* Walk the maze until something changes game_state. */
maze_loop()
{
	int c, i, u, t, hit, alive, out;

	if (dat_4ee8 >= 0 && dat_4fa8->first[dat_4f9c] > dat_4ee8)
		dat_4ee8 = dat_4fa8->first[dat_4f9c];
	if (dat_4fce != 0x17)
		sub_4735(dat_4f9c, dat_4fa0, dat_4f9e, 0);
	sub_4e89();
	sub_2a63();
	dat_4fce = 5;
	game_state = 5;
	dat_503e = 1;
	do {
		if (dat_5032 == 1)
			show_maze();
		hit = sub_28af(dat_4e08, dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0);
		if (hit == 1) {
			*dat_4f84 = sub_467b(sub_46e8(dat_4f9c));
			dat_4338 = hit;
			dat_4354 = 0;
			game_state = 10;
			return;
		}
		if (sub_28af(dat_4e68, dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0) == 1
		    && dat_5034 == 1) {
			sub_c8eb();
			if (game_state != 5)
				return;
		}
		dat_4f80++;
		if (dat_4f80 % 10 == 5) {
			for (i = 0; i < nparty; i++) {
				if (party[i].status < 3) {
					t = dat_4f80 % 60 / 10 == i ? 1 : 0;
					if (t) {
						party[i].sp -= party[i].tiring + 1;
						if (party[i].sp < 0)
							party[i].sp = 0;
					}
					sub_61f8(i, 0, 0, 1, t);
				}
			}
		}
		alive = 0;
		out = 0;
		for (i = 0; i < nparty; i++) {
			if (party[i].status == 0)
				alive++;
			if (party[i].cond[2] > 0 || party[i].cond[3] > 0)
				out++;
		}
		if (alive == 0) {
			game_state = 8;
			return;
		}
		if (out == nparty && rest() == 1) {
			*dat_4f84 = sub_467b(sub_46e8(dat_4f9c));
			dat_4338 = 0;
			dat_4354 = 0;
			game_state = 10;
			return;
		}
		dat_5032 = 0;
		dat_5034 = 0;
		if (rnd(1000) >= 995) {
			*dat_4f84 = sub_467b(sub_46e8(dat_4f9c));
			dat_4338 = 0;
			dat_4354 = 0;
			game_state = 10;
			return;
		}
		if (dat_503c == 1) {
			sub_2a63();
			dat_503c = 0;
		}
		if ((game_state_arg == 5 || game_state_arg == 12 && dat_4f9c > 8)
		    && sub_28af(dat_4faa->pit, dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0) == 1) {
			sub_09fb(active_window, 1);
			sub_282f();
			sub_53e5(0x7e7);
			dat_503e = 1;
		} else if (game_state_arg == 8 && dat_4eca == 1) {
			sub_09fb(active_window, 1);
			sub_282f();
			sub_53e5(0x806);
			dat_503e = 1;
		} else if (dat_503e == 1) {
			sub_09fb(active_window, 1);
			dat_503e = 0;
		}
		sub_0c16(0, 0x21, 0x14, 0x22, 0x15);
		sub_0c16(1, 0x24, 0x16, 0x25, 0x17);
		sub_0c16(2, 0x20, 0x16, 0x23, 0x17);
		sub_0c16(3, 0x1e, 0x16, 0x1f, 0x17);
		sub_0c16(4, 0x15, 0x14, 0x1b, 0x17);
		sub_0c16(5, 0xff, 0, 0, 0);
		c = get_choice(dat_501e, dat_3598);
		switch (c) {
		case 0:
			dat_5036 = 0;
			sub_5949(0);
			sub_55b7(1);
			break;
		case 1:
		case 3:
			dat_5036 = 0;
			if (dat_4f88 == 0) {
				dat_4f9a = (dat_4f9a + c) % 4;
				dat_5032 = 1;
				if (dat_4f9a == dat_4f8a) {
					dat_5034 = 1;
					dat_4ee8 = dat_4fa8->first[dat_4f9c];
				}
			} else
				sub_5949(c == 3 ? -1 : 1);
			sub_55b7(1);
			break;
		case 2:
			dat_4f88 = (dat_4f88 + 1) % 2;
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
			sub_31d1(dat_4fb0);
			sub_2b19(dat_4fb0);
			dat_5032 = 1;
			break;
		case 4:
			camp_menu();
			break;
		}
	} while (game_state == 5);
}

/* Put the party at x, y. */
move_to(x, y)
{
	dat_4fa4 = x;
	dat_4fa2 = y;
	locate(&dat_4fa0, &dat_4f9e, &dat_4f9c, dat_4fa4, dat_4fa2);
}

/* Flee one square in direction dir, avoiding squares set in visited;
   1 if blocked (the party stays put). */
flee_step(dir, visited)
int dir;
char *visited;
{
	int a, b, c, ox, oy;
	register int cell;

	cell = dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0;
	c = sub_2925(dat_4faa->feature, cell, 4);
	if ((c == 1 || c == 2) && sub_2925(dat_4faa->facing, cell, 2) == dir)
		return 1;
	ox = dat_4fa4;
	oy = dat_4fa2;
	sub_55ef(dir, 1);
	if (locate(&dat_4fa0, &dat_4f9e, &dat_4f9c, dat_4fa4, dat_4fa2)) {
		move_to(ox, oy);
		return 1;
	}
	cell = dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0;
	if (sub_28af(visited, cell) == 1 || sub_28af(dat_4e08, cell) == 1) {
		move_to(ox, oy);
		return 1;
	}
	a = sub_28af(dat_4faa->pit, cell);
	b = sub_28af(dat_4faa->noceil, cell);
	if (a == 1) {
		switch (game_state_arg) {
		case 0:
		case 1:
		case 2:
		case 3:
		case 4:
		case 6:
		case 8:
		case 10:
		case 12:
			if (game_state_arg != 12 || dat_4f9c < 9) {
				move_to(ox, oy);
				return 1;
			}
			break;
		}
	}
	if (b == 1) {
		switch (game_state_arg) {
		case 2:
			move_to(ox, oy);
			return 1;
		}
	}
	dat_4ee8 = dat_4fa8->first[dat_4f9c];
	return 0;
}

/* Flee one square ahead; 1 if blocked. */
flee_ahead(visited)
char *visited;
{
	int k;

	k = sub_548e(dat_4f9a, dat_4f9c, dat_4fa0, dat_4f9e, dat_4fa4, dat_4fa2);
	if (k < 2)
		return flee_step(dat_4f9a, visited);
	return 1;
}

/* Show the view from the remembered position for a moment. */
sub_77ea()
{
	int x, y, a, b, c;

	x = dat_4fa4;
	y = dat_4fa2;
	a = dat_4fa0;
	b = dat_4f9e;
	c = dat_4f9c;
	dat_4fa4 = dat_4f96;
	dat_4fa2 = dat_4f94;
	dat_4fa0 = dat_4f92;
	dat_4f9e = dat_4f90;
	dat_4f9c = dat_4f8e;
	show_maze();
	sub_533b(2);
	dat_4fa4 = x;
	dat_4fa2 = y;
	dat_4fa0 = a;
	dat_4f9e = b;
	dat_4f9c = c;
}

sub_7859()
{
	sub_2a63();
	sub_53e5(0x7f9);
	return 1;
}

/* Run away up to n squares. */
flee(n)
int n;
{
	int back, turn, shown, dir, moved;
	char visited[0x60];

	setmem(visited, 0x60, 0);
	dat_4fce = 0x17;
	game_state = 5;
	sub_09fb(active_window, 0);
	shown = 0;
	sub_2881(visited, dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0, 1);
	back = dat_4f9a;
	if (game_state_arg == dat_4f98)
		back = (dat_4f8c + 2) % 4;
	turn = (dat_4f9a + 3) % 4 == back ? 3 : 1;
	while (dat_4f9a != back) {
		dat_4f9a = (dat_4f9a + turn) % 4;
		show_maze();
		if (shown == 0)
			shown = sub_7859();
		sub_533b(2);
	}
	dir = -1;
	do {
		moved = 0;
		save_pos();
		if (dir != -1 && rnd(4) == 0) {
			dat_4f9a = (dat_4f9a + dir) % 4;
			if (flee_ahead(visited) == 0) {
				if (shown == 0)
					shown = sub_7859();
				sub_77ea();
				moved = 1;
			} else {
				dat_4f9a = (dat_4f9a + 2) % 4;
				if (flee_ahead(visited) == 0) {
					if (shown == 0)
						shown = sub_7859();
					sub_77ea();
					moved = 1;
				} else
					dat_4f9a = dat_4f8c;
			}
		}
		if (moved == 0 && flee_ahead(visited) == 1) {
			dat_4f9a = ((rnd(2) == 0 ? 1 : 3) + dat_4f9a) % 4;
			if (flee_ahead(visited) == 0)
				sub_77ea();
			else {
				dat_4f9a = (dat_4f9a + 2) % 4;
				if (flee_ahead(visited) == 0)
					sub_77ea();
				else {
					dat_4f9a = dat_4f8c;
					sub_09fb(active_window, 1);
					return;
				}
			}
		}
		sub_2881(visited, dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0, 1);
		show_maze();
		if (shown == 0)
			shown = sub_7859();
		sub_533b(2);
		dir = rnd(2) ? 1 : 3;
		n--;
	} while (n > 0 && find_event(dat_4fa0, dat_4f9e, dat_4f9c, dat_4ee8) == -1);
	sub_55b7(2);
	sub_533b(dat_4fca / 4);
	sub_09fb(active_window, 1);
}
