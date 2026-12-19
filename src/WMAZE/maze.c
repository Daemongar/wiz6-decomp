/* WMAZE: walking the maze */
#include "wiz.h"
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
		sub_7868(rnd(10) + 4);
	if (game_state == 6)
		sub_4937(game_state_arg);
	if (game_state == 5)
		sub_7020();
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
	return dat_4faa->f0[a * 12 + i * 3 + k];
}

sub_46e8(a)
{
	int k;

	k = rnd(100) < dat_4faa->f536[a] ? 0 : 1;
	return sub_2925(dat_4faa->f52a, a * 2 + k, 4);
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
			a = sub_2925(dat_4faa->f4fa, z * 5 + i, 3);
			b = sub_2925(dat_4faa->f512, z * 5 + i, 3);
			if (a == x && b == y) {
				sub_28da(dat_4faa->f4fa, z * 5 + i, 3, 0);
				sub_28da(dat_4faa->f512, z * 5 + i, 3, 0);
			}
		}
	}
	if (sub_2925(dat_4faa->seen, cell, 2) == 0 && y < 7)
		sub_4735(z, x, y + 1, v);
	if (sub_2925(dat_4faa->f120, cell, 2) == 0 && x < 7)
		sub_4735(z, x + 1, y, v);
	if (y > 0 && sub_2925(dat_4faa->seen, z * 64 + y * 8 + x - 8, 2) == 0)
		sub_4735(z, x, y - 1, v);
	if (x > 0 && sub_2925(dat_4faa->f120, z * 64 + y * 8 + x - 1, 2) == 0)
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
			if (dat_4fa8->n[j] > 0)
				sub_2881(dat_4e68, i * 64 + dat_4fa8->y[j] * 8 + dat_4fa8->x[j], 1);
			j++;
		}
	}
	setmem(dat_4e08, 0x60, 0);
	for (j = 0; j < 5; j++)
		for (i = 0; i < 12; i++) {
			a = sub_2925(dat_4faa->f4fa, i * 5 + j, 3);
			b = sub_2925(dat_4faa->f512, i * 5 + j, 3);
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
struct rect { unsigned char a, b, c, d; };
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
		if (party[i].f1a1 < 3)
			play_sound(party[i].race + 8);
		party[i].f1a1 = 3;
		party[i].hp = 0;
		party[i].sp = 0;
		draw_member(i);
		sub_533b(2);
	}
	sub_533b(dat_4fca * 2);
	sub_09fb(active_window, 1);
	game_state = 8;
}

/* Map bit of the given kind at x, y in region z. */
sub_548e(kind, z, x, y, a, b)
{
	switch (kind) {
	case 0:
		return sub_2925(dat_4faa->seen, z * 64 + y * 8 + x, 2);
	case 1:
		return sub_2925(dat_4faa->f120, z * 64 + y * 8 + x, 2);
	case 2:
		return seen_bit(a, b, x, y, z);
	case 3:
		return map_bit2(a, b, x, y, z);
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

struct xy { int a, b; };
extern struct xy dat_4ec8[];

sub_55b7(n)
{
	register int i;

	for (i = 0; i < 6; i++) {
		dat_4ec8[i].a -= n;
		if (dat_4ec8[i].a <= 0) {
			dat_4ec8[i].a = 0;
			if (i != 0)
				dat_4ec8[i].b = 0;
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
	c = sub_2925(dat_4faa->f1f8, cell, 4);
	if ((c == 1 || c == 2) && sub_2925(dat_4faa->f378, cell, 2) == dir)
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
	a = sub_28af(dat_4faa->f43a, cell);
	b = sub_28af(dat_4faa->f49a, cell);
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
