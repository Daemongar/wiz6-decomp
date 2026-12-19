/* WDOPT */
/* udata: 0x5026 */
#include "wiz.h"
#include "maze.h"

extern int cur_member, anim_frame, dat_4fc4, dat_3596, dat_506a;
struct rect { unsigned char a, b, c, d; };
extern struct window *active_window;

extern int dat_502a, dat_502c, dat_502e, dat_5030, dat_5032;
extern struct window *dat_5034;
extern int dat_5036[];
extern char dat_503a[][24];

ovmain()
{
	dat_502a = 0;
	dat_502c = 0;
	dat_502e = -1;
	if (game_state == 0x13)
		cast_menu(cur_member);
	if (game_state == 0x14)
		use_item(cur_member);
	game_state = 5;
	return 0;
}

load_music(n)
int n;
{
	char name[20];
	struct sound tmp;
	int fd;

	cur_music = n;
	sub_3640();
	db_io(9, &music, n, 0);
	if (music.len == 0) {
		n = music.data;
		db_io(9, &tmp, n, 0);
		music.len = tmp.len;
	}
	strcpy(name, "SOUND00.SND");
	name[5] = n / 10 + '0';
	name[6] = n % 10 + '0';
	if ((fd = open(make_path(name, 1), 0)) == -1)
		die(15);
	if (sub_33e9(fd, 0L, music.len, 14))
		die(16);
	close(fd);
}

sub_4688()
{
	if (rnd(40) > 0) {
		sub_2858();
		sub_2858();
	} else
		play_sound(rnd(3) + 10);
}

sub_46ae()
{
	set_cursor(dat_5034, dat_5032, dat_5030);
	if (dat_5036[dat_502e] >= 16)
		sub_251d(dat_5034, dat_503a[dat_502e], dat_5036[dat_502e] - 15);
	else
		win_puts(dat_5034, dat_503a[dat_502e], dat_5036[dat_502e]);
	dat_502e = (dat_502e + 1) % 2;
}

/* Wait for a key from keys or a click in rects, animating the portrait. */
get_choice(keys, rects)
char *keys;
struct rect *rects;
{
	int r, old;

	old = anim_frame;
	if (dat_502e != -1)
		sub_46ae();
	dat_4fc4 = 0;
	for (;;) {
		while (sub_2643(1) == 0) {
			r = sub_0bd8(rects);
			if (dat_3596 == 1) {
				dat_4fc4 = 1;
				return r - 1;
			}
			if (dat_506a == 0) {
				anim_frame = (anim_frame + 1) % 2;
				show_maze();
				if (dat_502e != -1 && anim_frame == old)
					sub_46ae();
			} else
				sub_4688();
			dat_506a = (dat_506a + 1) % 10;
		}
		if ((r = sub_3350(keys, (unsigned char)sub_2724(1))) >= 0)
			return r;
	}
}

/* Wait n/2 seconds or until Enter or a click. */
pause(n)
{
	sub_280c();
	n *= 5;
	while (n > 0) {
		if (sub_0c42())
			return;
		if (sub_2643(1) && sub_2724(1) == 13)
			return;
		if (dat_506a == 0) {
			anim_frame = (anim_frame + 1) % 2;
			show_maze();
		} else
			sub_4688();
		dat_506a = (dat_506a + 1) % 10;
		n--;
	}
}

prompt(str, x)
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

member_name(win, n)
struct window *win;
int n;
{
	set_cursor(win, n % 2 * 9 + 2, n / 2 + 1);
	sub_251d(win, party[n].name, 3);
}

extern char dat_506c[], dat_50bc[];
extern int dat_0846;
extern struct rect dat_3598[];
struct window *open_window();

choose_member(msg)
int msg;
{
	int c;
	struct window *win;
	int sel;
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
	get_message(msg, dat_506c);
	prompt(dat_506c, 10 - (strlen(dat_506c) + 6) / 2);
	px = active_window->cx;
	py = active_window->cy;
	sub_2b19(active_window);
	sub_2b19(win);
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
		c = get_choice(dat_50bc, dat_3598);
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
						sel = sel - 2;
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
	return sel;
}

struct dice { int base; unsigned char n, sides; };	/* base + n d sides */

roll(d)
struct dice d;
{
	int r;

	r = d.base;
	while (d.n > 0) {
		r = rnd(d.sides) + r + 1;
		d.n--;
	}
	return r;
}

str_lower(src, dst)
unsigned char *src, *dst;
{
	while (*dst = *src) {
		if (*dst >= 'A' && *dst <= 'Z')
			*dst += 0x20;
		src++;
		dst++;
	}
}

init_slot(n, s)
{
	int a, i;

	party[n].slots[s].fd = 0;
	party[n].slots[s].fc = 0;
	for (i = 0; i < 8; i++)
		party[n].slots[s].f4[i] = 0;
	party[n].slots[s].fe = 0;
	party[n].slots[s].f2 = 2;
	party[n].slots[s].f3 = 2;
	party[n].slots[s].f0 = 0;
	party[n].slots[s].ff = 0x20;
	a = party[n].skill[9] / 5;
	i = party[n].skill[0x1d] / 5;
	if (party[n].klass == 13 || party[n].klass == 12) {
		party[n].slots[s].f3 = a / 3 + 2;
		party[n].slots[s].ff |= 0x40;
		party[n].slots[s].f4[6] = i + 5;
	} else {
		if (a > 0) {
			party[n].slots[s].f3 = a / 4 + 1;
			party[n].slots[s].ff |= 0x40;
		}
		if (i > 0)
			party[n].slots[s].f4[6] = i;
	}
}

/* Remove item k from member n, closing the gap. */
remove_item(n, k)
{
	int i, j;

	if (k < 10) {
		for (j = 0; j < 8; j++) {
			if (party[n].equip[j] == k) {
				switch (j) {
				case 0:
				case 1:
					init_slot(n, j);
					break;
				case 2:
					party[n].skill[0x2e] = 0;
					break;
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					party[n].skill[0x2c + j] = party[n].skill[0x2c];
					break;
				}
				party[n].equip[j] = 0xff;
			}
		}
		party[n].items[k].count = 0;
		party[n].f1ac--;
		for (i = k; i < party[n].f1ac; i++) {
			party[n].items[i] = party[n].items[i + 1];
			for (j = 0; j < 8; j++)
				if (party[n].equip[j] == i + 1)
					party[n].equip[j] = i;
		}
	} else {
		party[n].f1ad--;
		for (i = k; i < party[n].f1ad + 10; i++)
			party[n].items[i] = party[n].items[i + 1];
	}
}

/* Use one charge of item k; it is removed when the last is gone. */
use_charge(n, k)
{
	if (party[n].items[k].f6[0] > 0 && --party[n].items[k].f6[0] == 0)
		remove_item(n, k);
}

struct dice
mkdice(n, sides, base)
int n, sides, base;
{
	struct dice d;

	d.n = n;
	d.sides = sides;
	d.base = base;
	return d;
}

clear_bits(p, start)
char *p;
int start;
{
	register int i;

	for (i = start; i < start + 2; i++)
		p[i / 8] &= ~(1 << i % 8);
}

extern int dat_4ee0[], dat_4f9a;

close_wall(ev)
{
	dat_4ee0[dat_4f9a] = 0;
	clear_bits(&dat_4fa8->bits[ev], dat_4f9a * 2);
	play_sound(4);
}

extern int dat_4fca;

show_msg(msg)
{
	sub_09fb(active_window, 0);
	sub_2a63();
	get_message(msg, dat_506c);
	center_text(active_window, dat_506c, 0, 0x12);
	if (dat_502c)
		play_sound(0);
	pause(dat_4fca / 2);
	sub_09fb(active_window, 0);
}

extern int dat_4f9c, dat_4f9e, dat_4fa0;

/* The locked or jammed door event facing the party, or -1. */
find_lock()
{
	int ev;

	ev = dat_4fa8->first[dat_4f9c];
	while ((ev = find_event(dat_4fa0, dat_4f9e, dat_4f9c, ev)) != -1) {
		if (dat_4fa8->n[ev] == 7
		    && (sub_2962(dat_4fa8->bits[ev], dat_4f9a * 2, 2) == 1
		    || sub_2962(dat_4fa8->bits[ev], dat_4f9a * 2, 2) == 2))
			return ev;
		ev++;
	}
	return -1;
}

/* Unlock spell of the given power on the door ahead. */
spell_unlock(power)
{
	int bits, lvl, delay, r, locked, result, ev;

	if ((ev = find_lock()) == -1)
		return -1;
	delay = dat_4fa8->delay[ev];
	bits = dat_4fa8->f630[ev];
	lvl = sub_2962(bits, 0, 5);
	locked = 0;
	bits = dat_4fa8->bits[ev];
	if (sub_2962(bits, dat_4f9a * 2, 2) == 2 && lvl == 0)
		locked = 1;
	result = 0;
	r = (rnd(power * 2) + rnd(power * 2) + rnd(power * 2) + 3) / 2;
	if (r < lvl)
		result = 1;
	if (locked)
		result = 2;
	if (result == 0)
		close_wall(ev);
	dat_502a = result + 0x841;
	dat_502c = result;
	return 0;
}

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

extern int dat_50c6[5][5];

/* Store val in the 5x5 grid one step from x, y in direction dir. */
grid_set(dir, val, x, y)
{
	switch (dir) {
	case 0:
		y--;
		break;
	case 1:
		x++;
		break;
	case 2:
		y++;
		break;
	case 3:
		x--;
		break;
	}
	if (x >= 0 && x < 5 && y >= 0 && y < 5)
		dat_50c6[x][y] = val;
}

/* Map bit of the given kind at x, y in region z. */
map_bit(kind, z, x, y, a, b)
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

extern int dat_50f8, dat_50fa, dat_50fc, dat_50fe[5][5], dat_5130, dat_5132[5][5];
extern int dat_5164, dat_5166, dat_5168, dat_516a, dat_516c, dat_516e;
extern int dat_5170, dat_5172, dat_5174, dat_5176;

/* Fill grid cell gx, gy with the icons for map square px, py. */
map_cell(px, py, gx, gy)
{
	int a, b, unused, x, y, z, icon, icon2, k, dir;
	register int cell;

	icon = -1;
	x = dat_4fa0;
	y = dat_4f9e;
	z = dat_4f9c;
	if (locate(&x, &y, &z, px, py)) {
		if (game_state_arg == 10 || game_state_arg == 12) {
			dat_50c6[gx][gy] = dat_50f8;
			return;
		}
		dat_50c6[gx][gy] = dat_50fa;
		dat_50fe[gx][gy] = dat_50fc;
		dat_5132[gx][gy] = dat_5130;
		return;
	}
	cell = z * 64 + y * 8 + x;
	if (sub_2925(dat_4faa->f1f8, cell, 4) == 1) {
		dir = sub_2925(dat_4faa->f378, cell, 2);
		grid_set(dir, dat_5164, gx, gy);
	}
	if (sub_2925(dat_4faa->f1f8, cell, 4) == 2) {
		dir = sub_2925(dat_4faa->f378, cell, 2);
		grid_set(dir, dat_5166, gx, gy);
	}
	if (sub_2925(dat_4faa->f1f8, cell, 4) == 13)
		icon = dat_50f8;
	if (sub_2925(dat_4faa->f1f8, cell, 4) == 14)
		icon = dat_5168;
	if ((a = sub_28af(dat_4faa->f43a, cell)) == 1)
		icon = dat_516a;
	if ((b = sub_28af(dat_4faa->f49a, cell)) == 1)
		icon = dat_50fa;
	if (a == 1)
		switch (game_state_arg) {
		case 0:
		case 4:
		case 5:
		case 12:
			if (game_state_arg == 12 && z < 9)
				icon = dat_50f8;
			else
				icon = dat_516a;
			break;
		case 1:
			icon = dat_5168;
			break;
		case 2:
		case 3:
		case 6:
		case 11:
			icon = dat_5168;
			break;
		case 8:
		case 10:
			icon = dat_50f8;
			break;
		}
	if (b == 1)
		switch (game_state_arg) {
		case 0:
		case 1:
		case 3:
		case 4:
		case 6:
		case 8:
		case 10:
		case 11:
		case 12:
			break;
		}
	if (icon != -1)
		dat_50c6[gx][gy] = icon;
	icon2 = -1;
	switch (k = map_bit(0, z, x, y, px, py)) {
	case 1:
		icon2 = dat_516c;
		break;
	case 2:
		icon2 = dat_50fc;
		break;
	case 3:
		icon2 = dat_516e;
		break;
	}
	if (sub_2925(dat_4faa->f1f8, cell, 4) == 7
	    && sub_2925(dat_4faa->f378, cell, 2) == 0)
		icon2 = dat_5170;
	if (icon2 != -1)
		dat_50fe[gx][gy] = icon2;
	icon2 = -1;
	switch (k = map_bit(3, z, x, y, px, py)) {
	case 1:
		icon2 = dat_5172;
		break;
	case 2:
		icon2 = dat_5130;
		break;
	case 3:
		icon2 = dat_5174;
		break;
	}
	if (sub_2925(dat_4faa->f1f8, cell, 4) == 7
	    && sub_2925(dat_4faa->f378, cell, 2) == 3)
		icon2 = dat_5176;
	if (icon2 != -1)
		dat_5132[gx][gy] = icon2;
}

extern int dat_5178, dat_517a[5][5];

/* Pick the wall joint icon for grid cell gx, gy. */
grid_joint(gx, gy)
{
	int icon, a, b, lx, ly;

	icon = -1;
	a = 1;
	b = 2;
	if (dat_50fe[gx][gy] != -1)
		icon = dat_5178;
	if (dat_5132[gx][gy] != -1) {
		icon = dat_5178;
		b = 0;
	}
	if ((lx = gx - 1) >= 0 && dat_50fe[lx][gy] != -1) {
		icon = dat_5178;
		a = 0;
	}
	if ((ly = gy - 1) >= 0 && dat_5132[gx][ly] != -1)
		icon = dat_5178;
	if (icon != -1)
		dat_517a[gx][gy] = icon + a + b;
}

extern int dat_51ac, dat_51ae;

/* Draw the party's markers in map cell x, y. */
draw_party(x, y, c)
int x, y;
unsigned char c;
{
	int i;
	char buf[10];
	int px, py;

	for (i = 0; i < nparty; i++) {
		px = dat_51ac * 8 + x * 16;
		py = dat_51ac * 8 + x * 16 + 16 - (i + 1) % 2 * 6;
		buf[0] = i / 2 + c;
		buf[1] = 0;
		sub_3670(4, dat_51ac * 8 + x * 16, dat_51ae * 8 + y * 16, px, py, 0, 0, buf);
	}
}

draw_glyph(x, y, c)
int x, y;
char c;
{
	char buf[10];
	int a, b;

	a = dat_51ac * 8 + 1;
	b = 0xef;
	buf[0] = c;
	buf[1] = 0;
	sub_3670(4, dat_51ac * 8 + x * 16, dat_51ae * 8 + y * 16, a, b, 0, 0, buf);
}

/* Draw the cell glyph, its east wall and its south wall. */
draw_cell(x, y, cell, east, south)
int x, y, cell, east, south;
{
	char buf[10];
	int a, b;

	a = dat_51ac * 8 + 1;
	b = 0xef;
	if (cell != -1) {
		buf[0] = cell;
		buf[1] = 0;
		sub_3670(4, dat_51ac * 8 + x * 16 + 3, dat_51ae * 8 + y * 16, a, b, 0, 0, buf);
	}
	if (east != -1) {
		buf[0] = east;
		buf[1] = 0;
		sub_3670(4, dat_51ac * 8 + x * 16, dat_51ae * 8 + y * 16 + 2, a, b, 0, 0, buf);
	}
	if (south != -1) {
		buf[0] = south;
		buf[1] = 0;
		sub_3670(4, dat_51ac * 8 + x * 16, dat_51ae * 8 + y * 16, a, b, 0, 0, buf);
	}
}

extern int dat_51b0;

/* Top and bottom borders of a w x h map. */
draw_hborder(w, h)
{
	int i;
	char buf[10];

	buf[0] = dat_51b0;
	buf[1] = 0;
	for (i = 0; i < w * 2; i++) {
		sub_3670(4, (dat_51ac + i) * 8, dat_51ae * 8 - 1, 0x48, 0xf8, 0, 0, buf);
		sub_3670(4, (dat_51ac + i) * 8, (h * 2 + dat_51ae) * 8, 0x48, 0xf8, 0, 0, buf);
	}
}

extern int dat_51b2, dat_51b4, dat_4fbc, dat_4fa2, dat_4fa4;
extern unsigned char dat_4330;
extern char dat_4326;

/* Show the map of the party's surroundings (mode 1-6). */
show_map(mode)
{
	int i, j;
	struct window *win;
	int w, h, c, go;

	w = mode > 3 ? 5 : 3;
	h = mode > 3 ? 5 : 3;
	c = mode > 3 ? 2 : 1;
	dat_51ac = 30 - w * 2;
	dat_51ae = 5;
	dat_5178 = mode != 1 && mode != 4 ? 1 : -1;
	dat_50fc = mode != 1 && mode != 4 ? 5 : -1;
	dat_516c = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 5 : 6;
	dat_516e = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 5 : 7;
	dat_5170 = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 5 : 8;
	dat_5130 = mode != 1 && mode != 4 ? 9 : -1;
	dat_5172 = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 9 : 10;
	dat_5174 = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 9 : 11;
	dat_5176 = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 9 : 12;
	dat_51b2 = 13;
	dat_50fa = 14;
	dat_50f8 = 15;
	dat_5168 = 16;
	dat_5164 = mode == 3 || mode == 6 ? 0x11 : 0xd;
	dat_5166 = mode == 3 || mode == 6 ? 0x12 : 0xd;
	dat_51b0 = 0x13;
	dat_516a = dat_5168;
	dat_51b4 = 0x14;
	for (i = 0; i < 5; i++)
		for (j = 0; j < 5; j++) {
			dat_50c6[i][j] = dat_51b2;
			dat_50fe[i][j] = -1;
			dat_5132[i][j] = -1;
			dat_517a[i][j] = -1;
		}
	load_pic(0, 4);
	win = open_window(dat_51ac, dat_51ae, w * 2, h * 2, 0x14, -1, 2, 0);
	sub_0bd1();
	sub_280c();
	go = 1;
	do {
		anim_frame = (anim_frame + 1) % 2;
		draw_maze();
		sub_3694(win, 0);
		draw_hborder(w, h);
		for (j = 0; j < h; j++)
			for (i = 0; i < w; i++)
				map_cell(dat_4fa4 + i - c, dat_4fa2 - j + c, i, j);
		for (j = 0; j < h; j++)
			for (i = 0; i < w; i++)
				grid_joint(i, j);
		for (j = 0; j < h; j++)
			for (i = 0; i < w; i++)
				draw_glyph(i, j, dat_50c6[i][j]);
		for (j = 0; j < h; j++)
			for (i = 0; i < w; i++)
				draw_cell(i, j, dat_50fe[i][j], dat_5132[i][j], dat_517a[i][j]);
		draw_party(c, c, dat_51b4);
		sub_36a0(dat_4fbc);
		if (sub_0c42())
			go = 0;
		if (sub_2643(1) && sub_2724(1) == '\r')
			go = 0;
	} while (go);
	close_window(win, 0);
	show_maze();
	dat_506a = 0;
	dat_4330 = 0xff;
	dat_4326 = 0;
}

/* Move v toward amt: mode 1 lowers a positive v, mode 0 raises a negative one. */
adjust(amt, v, mode)
{
	if (mode == 1) {
		if (v > 0)
			v -= amt;
		else if (0 - amt < v)
			v = 0 - amt;
	} else if (mode == 0) {
		if (v < 0)
			v += amt;
		else if (v < amt)
			v = amt;
	}
	return v;
}

extern int dat_4ec8, dat_4ecc, dat_4ece, dat_4ed0, dat_4ed2, dat_4ed4, dat_4ed6;
extern int dat_4ed8, dat_4eda, dat_4edc;

/* Effect of a non-combat spell. */
cast_effect(caster, spell, power, target)
{
	int a, b;

	switch (spell) {
	case 0x35:
		dat_4ed0 += power * 50;
		dat_4ed2 = adjust(power * 5 + 0x46, dat_4ed2, 0);
		break;
	case 0x44:
		dat_4ed4 += power * 35;
		dat_4ed6 = adjust((power - 1) / 2 + 1, dat_4ed6, 0);
		break;
	case 0x29:
		dat_4ecc += power * 50;
		dat_4ece = adjust((power - 1) / 2 + 1, dat_4ece, 0);
		break;
	case 0x1e:
		dat_4edc += power * 5;
		break;
	case 0x26:
		dat_4ec8 += 100 * power;
		break;
	case 0x46:
		dat_4ed8 += power * 50;
		dat_4eda = adjust(power * 5, dat_4eda, 0);
		break;
	case 0xa:
		a = roll(mkdice(power * 2, 8, power));
		party[target].sp += a;
		if (party[target].sp > party[target].maxsp)
			party[target].sp = party[target].maxsp;
		break;
	case 0xf:
		a = party[target].cond[3] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[3] = a;
		break;
	case 0x1a:
		a = party[target].f1a4 - power;
		if (a <= 0) {
			a = 0;
			party[target].cond[5] = 0;
		}
		party[target].f1a4 = a;
		a = party[target].cond[5] - power * 5;
		if (a <= 0) {
			a = 0;
			party[target].f1a4 = 0;
		}
		party[target].cond[5] = a;
		break;
	case 0x2e:
		if (party[target].f1a1 == 2 && power * 3 > 0x15 - party[target].stats[3]) {
			party[target].stats[3]--;
			if (rnd(0x15) > party[target].stats[3]) {
				party[target].f1a1 = 3;
				party[target].hp = 0;
				party[target].sp = 0;
			} else
				party[target].f1a1 = 0;
		}
		break;
	case 0x39:
		a = party[target].cond[7] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[7] = a;
		break;
	case 0x33:
		for (b = 1; b <= 9; b++)
			if (b == 1 || b == 2 || b == 4 || b == 8 || b == 9) {
				a = party[target].cond[b] - power * 2;
				if (a < 0)
					a = 0;
				party[target].cond[b] = a;
			}
		break;
	case 0x40:
		a = roll(mkdice(power, 7, power));
		party[target].hp += a;
		if (party[target].hp > party[target].maxhp)
			party[target].hp = party[target].maxhp;
		break;
	case 0x4d:
		if (party[target].f1a1 == 3 && power * 3 > 0x12 - party[target].stats[3]) {
			party[target].stats[3]--;
			party[target].f1a1 = 0;
			party[target].hp = 1;
			party[target].sp = party[target].maxsp / 10;
			party[target].f26++;
		}
		break;
	case 0x27:
		if (spell_unlock(power) == -1)
			;
		break;
	case 0x3c:
		show_map(power);
		break;
	case 0x3e:
		break;
	case 0x50:
		a = roll(mkdice(power, 8, power));
		party[caster].sp += a;
		if (party[caster].sp > party[caster].maxsp)
			party[caster].sp = party[caster].maxsp;
		a = roll(mkdice(power, 2, 0));
		party[caster].hp += a;
		if (party[caster].hp > party[caster].maxhp)
			party[caster].hp = party[caster].maxhp;
		break;
	case 0x51:
		for (a = 0; a < 6; a++) {
			b = roll(mkdice(power, 10, 0));
			party[caster].f28[a].cur += b;
			if (party[caster].f28[a].cur > party[caster].f28[a].max)
				party[caster].f28[a].cur = party[caster].f28[a].max;
		}
		break;
	}
}

extern int dat_4ee8;

/* Use item k of member n on the square: keyed events and locked doors. */
item_here(n, k)
{
	int u1, u2, key, ev, fl;

	ev = dat_4fa8->first[dat_4f9c];
	while ((ev = find_event(dat_4fa0, dat_4f9e, dat_4f9c, ev)) != -1) {
		if (dat_4fa8->n[ev] == 0x13
		    && party[n].items[k].count == dat_4fa8->msg[ev]) {
			fl = sub_2962(dat_4fa8->bits[ev], 0, 8);
			sub_2881(dat_4eec[game_state_arg], fl, 0);
			if ((fl = sub_2962(dat_4fa8->bits[ev], 8, 8)) != 0)
				sub_2881(dat_4eec[game_state_arg], fl, 1);
			if (dat_4fa8->f630[ev] > 0) {
				if (dat_4fa8->f630[ev] >= 14) {
					if (dat_4fa8->f630[ev] != cur_music)
						load_music(dat_4fa8->f630[ev]);
					play_sound(14);
				} else
					play_sound(dat_4fa8->f630[ev]);
			}
			dat_4ee8 = ev + 1;
			return 1;
		}
		if (dat_4fa8->n[ev] == 7
		    && (sub_2962(dat_4fa8->bits[ev], dat_4f9a * 2, 2) == 1
		    || sub_2962(dat_4fa8->bits[ev], dat_4f9a * 2, 2) == 2)) {
			key = dat_4fa8->delay[ev];
			if (party[n].items[k].count == key) {
				close_wall(ev);
				dat_502a = 0x841;
				dat_502c = 0;
				return 1;
			}
		}
		ev++;
	}
	return 0;
}

put_char(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	win_putc(win, c, 5);
}

put_glyph(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	sub_23e3(win, c, 2);
}

/* Draw slot k of the 3x3 grid (-1 is the centre). */
draw_slot(win, k)
struct window *win;
int k;
{
	if (k == -1)
		put_glyph(win, 0xd, 3, 0x22);
	else
		put_glyph(win, k / 3 * 6 + 1, k % 3 * 2 + 1, k + 0x23);
}

draw_frame(win, flush)
struct window *win;
int flush;
{
	register int i;

	sub_32be(win, 0x20, 3, 0);
	sub_3118(win);
	put_glyph(win, 1, 0, 0x45);
	for (i = 1; i < 4; i++)
		put_glyph(win, 1, i, 0x47);
	put_glyph(win, 1, 4, 0x46);
	sub_31d1(win);
	if (flush)
		sub_2b19(win);
}

struct grid {
	unsigned char w;
	char f1[15];
	char cell[1][2];
};

put_cell(g, x, y, c)
struct grid *g;
int x, y;
char c;
{
	g->cell[g->w * y + x][0] = c;
}

struct seg { unsigned char x, y, c, n; };	/* n: length, +128 vertical */
extern struct seg dat_02ca[];

/* Draw the 49 line segments of the compass frame. */
draw_shape(win)
struct window *win;
{
	int len, dir;
	register int i, k;

	for (k = 0; k < 49; k++) {
		len = dat_02ca[k].n % 128;
		dir = dat_02ca[k].n / 128;
		if (len == 0)
			put_cell(win, dat_02ca[k].x, dat_02ca[k].y, dat_02ca[k].c);
		else if (dir == 0)
			for (i = dat_02ca[k].x; i < len; i++)
				put_cell(win, i, dat_02ca[k].y, dat_02ca[k].c);
		else
			for (i = dat_02ca[k].y; i < len; i++)
				put_cell(win, dat_02ca[k].x, i, dat_02ca[k].c);
	}
}

extern int dat_0004[];

/* The member's attribute panel. */
draw_stats(win, n)
struct window *win;
int n;
{
	register int i;

	sub_3118(win);
	sub_32be(win, 0, 1, 0);
	draw_shape(win);
	put_glyph(win, 1, 1, 0x23);
	put_glyph(win, 1, 3, 0x24);
	put_glyph(win, 1, 5, 0x25);
	put_glyph(win, 7, 1, 0x26);
	put_glyph(win, 7, 3, 0x27);
	put_glyph(win, 7, 5, 0x28);
	put_glyph(win, 0xd, 3, 0x22);
	for (i = 0; i < 6; i++) {
		set_cursor(win, i < 3 ? 3 : 9, i % 3 * 2 + 1);
		print_int(win, party[n].f28[i].cur, 3, dat_0004[i]);
	}
	for (i = 0; i < 6; i++)
		put_char(win, i + 0xf, 3, i + 0x18);
	set_cursor(win, 0xd, 5);
	print_message(0xf75, win, 0x12);
	set_cursor(win, 0xd, 6);
	for (i = 0; i < 4; i++)
		sub_23e3(win, 0x20, 3);
	sub_31d1(win);
	sub_2b19(win);
}

struct spell {
	unsigned char school, lvl, cost, f3, target, f5;
};
extern struct spell dat_00de[];

/* List the spells of a school that member n knows; returns the count. */
known_spells(n, school, out)
int n, school, *out;
{
	int cnt;
	register int i;

	cnt = 0;
	for (i = 0; i < 0x52; i++)
		if (dat_00de[i].school == school && sub_28af(party[n].spells, i) == 1) {
			out[cnt] = i;
			cnt++;
		}
	return cnt;
}

/* Five lines of a spell list around entry pos; the middle one is highlighted. */
draw_spell_list(win, unused, c, pos, active, cnt, list)
struct window *win;
int unused, c, pos, active, cnt, *list;
{
	register int i;

	draw_frame(win, 0);
	sub_3118(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < cnt) {
			set_cursor(win, 2, i + 2);
			print_message(list[pos + i] + 0xfa0, win,
			    active == 1 && i == 0 ? dat_0004[c] : 0x12);
			if (active == 1 && i == 0)
				while (win->cx < 0x11)
					win_putc(win, 0x20, dat_0004[c]);
		}
	}
	sub_31d1(win);
	sub_2b19(win);
}

extern int dat_51b6;

/* Pick a school, a spell and a power level for member n.
 * Returns power * 256 + spell, or -1. */
choose_spell(unused0, n)
struct window *unused0;
int n;
{
	struct window *win1, *win2;
	int c, u1, cnt;
	int list[20];
	int spell, power, maxpow, pos, back, u2, school, cost, u3, u4, redraw;
	int x, y;

	win1 = open_window(0, 0x12, 0x17, 7, 0x19, -1, 0, 0);
	win2 = open_window(0x16, 0x13, 0x12, 6, 0x1a, -5, 0, 0);
	draw_stats(win1, n);
	draw_frame(win2, 1);
	school = 0;
	for (c = 0; c < 6; c++) {
		x = c / 3 * 6 + 1;
		y = c % 3 * 2 + 1;
		sub_0c16(c, win1->x + x, win1->y + y, win1->x + x, win1->y + y);
	}
	sub_0c16(6, win1->x + 0xd, win1->y + 3, win1->x + 0xd, win1->y + 3);
	do {
		sub_0c16(7, 0xff, 0, 0, 0);
		redraw = 1;
		dat_5034 = win1;
		do {
			if (redraw == 1) {
				dat_502e = 1;
				if (school == -1) {
					dat_5032 = 0xd;
					dat_5030 = 3;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(0xf74, win1, 9);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = -1;
					draw_frame(win2, 1);
				} else {
					dat_5032 = school / 3 * 6 + 1;
					dat_5030 = school % 3 * 2 + 1;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(school + 0xf6e, win1, dat_0004[school]);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = known_spells(n, school, list);
					draw_spell_list(win2, n, school, 0, 0, cnt, list);
				}
				dat_503a[1][0] = 'c';
				dat_503a[1][1] = 0;
				dat_5036[1] = 5;
				dat_503a[0][0] = school + 0x23;
				dat_503a[0][1] = 0;
				dat_5036[0] = 0x11;
				redraw = 0;
			}
			c = get_choice(dat_50bc, dat_3598);
			if (dat_4fc4 == 1) {
				if (c == school)
					c = 5;
				else {
					draw_slot(win1, school);
					if (c < 6) {
						school = c;
						c = 0;
					} else {
						school = -1;
						c = 5;
						cnt = -1;
					}
				}
				redraw = 1;
			} else
				switch (c) {
				case 1:
					if (school == -1) {
						draw_slot(win1, school);
						school = 4;
						redraw = 1;
					} else if (school - 3 >= 0) {
						draw_slot(win1, school);
						school -= 3;
						redraw = 1;
					}
					break;
				case 2:
					if (school != -1 && school % 3 > 0) {
						draw_slot(win1, school);
						school--;
						redraw = 1;
					}
					break;
				case 3:
					if (school != -1) {
						draw_slot(win1, school);
						redraw = 1;
						if (school + 3 < 6)
							school = school + 3;
						else
							school = -1;
					}
					break;
				case 4:
					if (school != -1 && school % 3 + 1 < 3) {
						draw_slot(win1, school);
						school++;
						redraw = 1;
					}
					break;
				}
		} while (c != 5 || cnt == 0);
		if (school == -1) {
			dat_502e = -1;
			close_window(win1, 0);
			close_window(win2, 0);
			return -1;
		}
		draw_slot(win1, school);
		pos = 0;
		back = 0;
		dat_5034 = win2;
		dat_5032 = 2;
		dat_5030 = 2;
		strcpy(dat_503a[0], "               ");
		dat_5036[0] = 0;
		sub_0c16(7, win2->x + 1, win2->y, win2->x + 1, win2->y);
		sub_0c16(8, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
		sub_0c16(9, win2->x + 2, win2->y + 2, win2->x + 0x13, win2->y + 2);
		sub_0c16(10, 0xff, 0, 0, 0);
		do {
			dat_502e = 1;
			get_message(list[pos] + 0xfa0, dat_503a[1]);
			dat_5036[1] = dat_0004[school];
			draw_spell_list(win2, n, school, pos, 1, cnt, list);
			cost = dat_00de[list[pos]].cost;
			set_cursor(win1, 0x12, 5);
			if (party[n].f28[school].cur < cost)
				win_puts(win1, "***", dat_0004[school]);
			else
				print_int(win1, cost, 3, dat_0004[school]);
			c = get_choice(dat_50bc, dat_3598);
			if (dat_4fc4 == 1)
				switch (c) {
				case 0:
				case 1:
				case 2:
				case 3:
				case 4:
				case 5:
					school = c;
					c = 1;
					break;
				case 6:
					dat_502e = -1;
					close_window(win1, 0);
					close_window(win2, 0);
					return -1;
				case 7:
					c = 2;
					break;
				case 8:
					c = 4;
					break;
				case 9:
					c = 5;
					break;
				}
			switch (c) {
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
		} while (c != 5 && back != 1);
	} while (back == 1);
	spell = list[pos];
	draw_frame(win2, 0);
	sub_3118(win2);
	set_cursor(win2, 2, 2);
	print_message(spell + 0xfa0, win2, 0x12);
	sub_31d1(win2);
	sub_2b19(win2);
	dat_5034 = win1;
	power = 1;
	maxpow = party[n].f24 - dat_00de[spell].lvl + 1;
	maxpow = maxpow < 1 ? 1 : maxpow > 6 ? 6 : maxpow;
	for (c = 0; c < maxpow; c++)
		sub_0c16(c, win1->x + c + 0xf, win1->y + 3, win1->x + c + 0xf, win1->y + 3);
	sub_0c16(maxpow, win1->x + 0xd, win1->y + 3, win1->x + 0xd, win1->y + 3);
	sub_0c16(maxpow + 1, 0xff, 0, 0, 0);
	redraw = 1;
	do {
		cost = dat_00de[spell].cost * power;
		if (redraw == 1) {
			redraw = 0;
			dat_502e = 1;
			if (power == 0) {
				dat_5032 = 0xd;
				dat_5030 = 3;
				dat_503a[1][0] = 'c';
				dat_503a[1][1] = 0;
				dat_5036[1] = 5;
				dat_503a[0][0] = 0x22;
				dat_503a[0][1] = 0;
				dat_5036[0] = 0x11;
				clear_lines(win1, 0xd, 1, 0x14, 1);
				set_cursor(win1, 0xd, 1);
				print_message(0xf74, win1, 9);
				clear_lines(win1, 0x12, 5, 0x14, 5);
			} else {
				dat_5032 = power + 0xe;
				dat_5030 = 3;
				dat_503a[1][0] = power + 0x17;
				dat_503a[1][1] = 0;
				dat_5036[1] = 7;
				dat_503a[0][0] = 0x20;
				dat_503a[0][1] = 0;
				dat_5036[0] = 0;
				set_cursor(win1, 0x12, 5);
				if (party[n].f28[school].cur < cost)
					win_puts(win1, "***", dat_0004[school]);
				else
					print_int(win1, cost, 3, dat_0004[school]);
			}
		}
		c = get_choice(dat_50bc, dat_3598);
		if (dat_4fc4 == 1) {
			if (c + 1 == power)
				c = 5;
			else {
				set_cursor(win1, power + 0xe, 3);
				win_putc(win1, (unsigned char)(power + 0x17), 5);
				power = c < maxpow ? c + 1 : 0;
				c = power == 0 ? 5 : 0;
			}
			redraw = 1;
		} else
			switch (c) {
			case 1:
				if (power > 0) {
					set_cursor(win1, power + 0xe, 3);
					win_putc(win1, (unsigned char)(power + 0x17), 5);
					power--;
					redraw = 1;
				}
				break;
			case 3:
				if (power == 0) {
					draw_slot(win1, -1);
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(school + 0xf6e, win1, dat_0004[school]);
					power = 1;
					redraw = 1;
				} else if (power < maxpow) {
					set_cursor(win1, power + 0xe, 3);
					win_putc(win1, (unsigned char)(power + 0x17), 5);
					power++;
					redraw = 1;
				}
				break;
			}
	} while (c != 5 || party[n].f28[school].cur < cost);
	dat_502e = -1;
	close_window(win1, 0);
	close_window(win2, 0);
	if (power == 0)
		return -1;
	if (dat_00de[spell].target == 1) {
		sub_2a63();
		if ((dat_51b6 = choose_member(0x7ee)) == -1)
			return -1;
	}
	return (power << 8) + spell;
}

extern int dat_51b8, dat_51ba[], dat_5346[];
extern char dat_51e6[][16];

/* Five lines of the usable-item list around pos. */
draw_item_list(win, n, pos, active)
struct window *win;
int n, pos, active;
{
	int k;
	register int i;

	draw_frame(win, 0);
	sub_3118(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < dat_51b8) {
			set_cursor(win, 2, i + 2);
			k = dat_51ba[pos + i];
			if (active == 1 && i == 0) {
				win_puts(win, dat_51e6[k], 3);
				if (dat_5346[k] > 0) {
					while (win->cx < 0xf)
						win_putc(win, 0x20, 3);
					print_int(win, dat_5346[k], 3, 1);
				} else
					while (win->cx < 0x12)
						win_putc(win, 0x20, 3);
			} else {
				sub_251d(win, dat_51e6[k], 3);
				if (dat_5346[k] > 0) {
					set_cursor(win, 0xf, i + 2);
					print_int(win, dat_5346[k], 3, 0x12);
				}
			}
			set_cursor(win, 0x12, i + 2);
			sub_23e3(win, (unsigned char)(party[n].items[k].glyph + 1), 4);
		}
	}
	sub_31d1(win);
	sub_2b19(win);
}

struct itemrec {			/* item database record, 0x4a bytes */
	char name[0x18];
	int lvl;			/* +18 */
	unsigned char fl1, fl2;		/* +1a */
	int spell;			/* +1c: power * 256 + spell */
	char f1e[0x27];
	unsigned char kind;		/* +45 */
	char f46[4];
};

extern unsigned char dat_00cc[];
extern struct window *dat_4fb0, *dat_4fb2;
extern char scen_hdr[][10];
extern int dat_4eca;

/* The Use menu for member n. */
use_item(n)
{
	char lname[8];
	struct window *win1, *win2;
	int c, k, mode;
	struct itemrec rec;
	char text[10];
	int spell, power, idx;

	get_message(0x7d1, dat_50bc);
	dat_506a = 0;
	sub_3118(dat_4fb0);
	win1 = open_window(0, 0x13, 0x13, 5, 0xa, -4, 0, 0);
	sub_32be(win1, 0x20, 3, 0);
	win2 = open_window(0x14, 0x13, 0x14, 5, 0x14, -5, 0, 0);
	sub_32be(win2, 0x20, 3, 0);
	str_lower(party[n].name, lname);
	get_message(0x7f1, dat_506c);
	str_subst(dat_506c, lname, '$');
	prompt(dat_506c, 10 - (strlen(dat_506c) + 1) / 2);
	sub_0a42(dat_4fb2, 0);
	sub_3118(win1);
	set_cursor(win1, 2, 1);
	print_message(0x7f2, win1, 0x12);
	sub_31d1(win1);
	draw_frame(win2, 0);
	sub_2a63();
	dat_51b8 = 0;
	for (k = 0; k < party[n].f1ac; k++) {
		db_io(1, &rec, party[n].items[k].count, 0);
		strcpy(dat_51e6[k], rec.name);
		if (dat_00cc[party[n].items[k].f2[2]] == 1)
			dat_5346[k] = party[n].items[k].f6[0];
		else
			dat_5346[k] = 0;
		dat_51ba[dat_51b8] = k;
		dat_51b8++;
	}
	for (k = 0; k < party[n].f1ad; k++) {
		idx = k + 10;
		db_io(1, &rec, party[n].items[idx].count, 0);
		strcpy(dat_51e6[idx], rec.name);
		if (dat_00cc[party[n].items[idx].f2[2]] == 1)
			dat_5346[idx] = party[n].items[idx].f6[0];
		else
			dat_5346[idx] = 0;
		dat_51ba[dat_51b8] = idx;
		dat_51b8++;
	}
	get_message(0x7f3, text);
	k = 0;
	mode = 0;
	sub_0c16(0, win2->x + 2, win2->y + 2, win2->x + 0x13, win2->y + 2);
	sub_0c16(1, win2->x + 1, win2->y, win2->x + 1, win2->y);
	sub_0c16(2, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
	sub_0c16(3, win1->x + 7, win1->y + 3, strlen(text) + win1->x + 6, win1->y + 3);
	sub_0c16(4, 0xff, 0, 0, 0);
	do {
		if (mode == 1) {
			set_cursor(win1, 7, 3);
			win_puts(win1, text, -3);
			draw_item_list(win2, n, k, 0);
		} else {
			set_cursor(win1, 7, 3);
			sub_251d(win1, text, 3);
			draw_item_list(win2, n, k, 1);
		}
		c = get_choice(dat_50bc, dat_3598);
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
				mode = 1;
				c = 5;
				break;
			}
		switch (c) {
		case 1:
			if (mode != 1)
				mode = 1;
			break;
		case 2:
			if (mode == 1)
				mode = 0;
			else if (k > 0)
				k--;
			break;
		case 3:
			if (mode == 1)
				mode = 0;
			break;
		case 4:
			if (mode == 1)
				mode = 0;
			else if (k + 1 < dat_51b8)
				k++;
			break;
		}
	} while (c != 5);
	k = dat_51ba[k];
	if (mode == 0) {
		if (item_here(n, k) == 0) {
			db_io(1, &rec, party[n].items[k].count, 0);
			if (rec.spell != 0) {
				power = rec.spell / 256;
				spell = rec.spell % 256;
				if (dat_00de[spell].target == 1) {
					sub_2a63();
					if ((dat_51b6 = choose_member(0x7f0)) == -1)
						spell = -1;
				}
				if (spell != -1) {
					use_charge(n, k);
					cast_effect(n, spell, power, dat_51b6);
				}
			} else if (rec.kind == 4 && game_state_arg == rec.lvl) {
				sub_2881(dat_4eec[rec.lvl], rec.fl1, 0);
				sub_2881(scen_hdr[rec.lvl], rec.fl1, 0);
				sub_2881(dat_4eec[rec.lvl], rec.fl2, 1);
				sub_2881(scen_hdr[rec.lvl], rec.fl2, 1);
				use_charge(n, k);
			} else if (rec.kind == 5) {
				if (game_state_arg == 8)
					dat_4eca = 1;
				else {
					dat_502a = 0x807;
					dat_502c = 1;
				}
			} else {
				dat_502a = 0x7fe;
				dat_502c = 1;
			}
		} else
			use_charge(n, k);
	}
	close_window(win1, 0);
	close_window(win2, 0);
	sub_31d1(dat_4fb0);
	sub_09fb(active_window, 0);
	sub_0a42(dat_4fb2, 0);
	if (dat_502a > 0)
		show_msg(dat_502a);
}

/* The Cast menu for member n. */
cast_menu(n)
{
	struct window *win;
	int spell, power;

	get_message(0x7d1, dat_50bc);
	dat_506a = 0;
	sub_3118(dat_4fb0);
	win = open_window(0, 0x13, 0x13, 5, 0xa, -4, 0, 0);
	sub_32be(win, 0x20, 3, 0);
	spell = choose_spell(win, n);
	dat_502e = -1;
	if (spell != -1) {
		power = spell / 256;
		spell = spell % 256;
		party[n].f28[dat_00de[spell].school].cur -= dat_00de[spell].cost * power;
		cast_effect(n, spell, power, dat_51b6);
		party[n].sp -= rnd(power) + dat_00de[spell].lvl + power;
		if (party[n].sp < 0) {
			party[n].sp = 0;
			party[n].cond[2] = rnd(6) + 6;
		}
	}
	close_window(win, 0);
	sub_31d1(dat_4fb0);
	sub_09fb(active_window, 0);
	sub_0a42(dat_4fb2, 0);
	if (dat_502a > 0)
		show_msg(dat_502a);
}
