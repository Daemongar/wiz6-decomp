/* WPOPS: a combat round's commands. The party picks its actions, then the
   monsters and allies choose theirs (game_state 12 -> 13). */
/* udata: 0x5010 */
#include "wiz.h"
#include "combat.h"

struct rect { unsigned char x1, y1, x2, y2; };
extern struct rect dat_3598[];
extern struct window *active_window, *dat_4fae, *dat_4fb2, *dat_4fb6, *dat_4fbc;
extern int dat_0846, dat_3596, dat_4fc4;
struct window *open_window();

/* The choice being flashed: position, window, which of its two texts is next. */
extern int dat_5010, dat_5012, dat_5016;
extern struct window *dat_5014;
extern int dat_5018[];
extern char dat_501c[][24];

ovmain()
{
	if (game_state == 12)
		command_round();
	return 0;
}

draw_title()
{
	sub_3118(active_window);
	set_cursor(active_window, 0x16, 0);
	print_message(0xdaf, active_window, 0x12);
	sub_31d1(active_window);
}

/* Centre str, leaving room for extra more characters. */
prompt(str, extra)
char *str;
int extra;
{
	sub_09fb(active_window, 0);
	sub_0a42(active_window, 0);
	draw_title();
	sub_3118(active_window);
	set_cursor(active_window, 10 - (strlen(str) + extra + 1) / 2, 0);
	sub_251d(active_window, str, 3);
	sub_31d1(active_window);
}

/* List the monster groups: size, name, members able to act. */
draw_groups(win, flush)
struct window *win;
int flush;
{
	int g, i;

	draw_title();
	sub_3118(win);
	sub_02f0(win, 1);
	for (g = 1; g <= dat_4360; g++) {
		dat_43a8[g]->nable[0] = 0;
		for (i = 0; i < dat_43a8[g]->count; i++)
			if (dat_43a8[g]->m[i].status < 2 && dat_43a8[g]->m[i].cond[3] == 0
			    && dat_43a8[g]->m[i].cond[2] == 0)
				dat_43a8[g]->nable[0]++;
		set_cursor(win, 0, g - 1);
		win_putc(win, (unsigned char)(dat_43a8[g]->count + '0'), 6);
		win->cx++;
		win_puts(win, dat_43b6[g]->name[dat_43a8[g]->vague][dat_43a8[g]->count == 1 ? 0 : 1], 14);
		set_cursor(win, 0x13, g - 1);
		win_putc(win, (unsigned char)(dat_43a8[g]->nable[0] + '0'), 9);
	}
	sub_31d1(win);
	if (flush == 1) {
		sub_2b19(active_window);
		sub_2b19(win);
	}
}

/* The same line for the allies (group 6), in their own window. */
draw_allies()
{
	int unused, i;

	sub_3118(dat_4fae);
	sub_32be(dat_4fae, 0x1c, 3, 0);
	set_cursor(dat_4fae, 4, 0);
	print_message(0xdbc, dat_4fae, 0x12);
	clear_lines(dat_4fae, 0, 1, 0x15, 1);
	dat_43a8[6]->nable[0] = 0;
	for (i = 0; i < dat_43a8[6]->count; i++)
		if (dat_43a8[6]->m[i].status < 2 && dat_43a8[6]->m[i].cond[3] == 0
		    && dat_43a8[6]->m[i].cond[2] == 0)
			dat_43a8[6]->nable[0]++;
	set_cursor(dat_4fae, 1, 1);
	win_putc(dat_4fae, (unsigned char)(dat_43a8[6]->count + '0'), 4);
	dat_4fae->cx++;
	win_puts(dat_4fae, dat_43b6[6]->name[dat_43a8[6]->vague][dat_43a8[6]->count == 1 ? 0 : 1], 12);
	set_cursor(dat_4fae, 0x14, 1);
	win_putc(dat_4fae, (unsigned char)(dat_43a8[6]->nable[0] + '0'), 9);
	sub_31d1(dat_4fae);
}

/* Step the animation of group g at position row; glyphs into buf. */
step_anim(g, row, buf)
int g, row;
char *buf;
{
	int a, b, c, i, found, n;
	register int s, j;

	s = dat_43a8[g]->slot;
	found = 0;
	for (i = 0; i < dat_43a8[g]->count; i++)
		if (dat_43a8[g]->m[i].pos == row)
			found = i;
	n = 0;
	for (j = 0; j < dat_36de[s].nparts; j++) {
		if (dat_43a8[g]->m[found].status == 2 || dat_43a8[g]->m[found].cond[3] > 0
		    || dat_43a8[g]->m[found].cond[2] > 0) {
			a = dat_3648[row][j].anim;
			b = dat_36de[s].cel[a];
		} else {
			b = dat_3648[row][j].cel;
			c = dat_3648[row][j].ticks;
			if (--c <= 0) {
				a = dat_3648[row][j].anim;
				b++;
				if (dat_36de[s].cel[a] + dat_36de[s].ncels[a] - 1 < b) {
					a = rnd(dat_36de[s].nanims[j]) + dat_36de[s].anim[j];
					dat_3648[row][j].anim = a;
					b = dat_36de[s].cel[a];
				}
				dat_3648[row][j].cel = b;
				c = rnd(dat_36de[s].cels[b].range) + dat_36de[s].cels[b].base;
			}
			dat_3648[row][j].ticks = c;
		}
		buf[n] = dat_36de[s].cels[b].glyph;
		if (dat_432c[s] == 0x28 && j == 4)
			buf[n] = 0;
		if (buf[n] != 0)
			n++;
	}
	buf[n] = 0;
}

/* Insert a sprite into the draw list, kept sorted by key. */
add_sprite(key, slot, x, y, c, d, e, str)
int key, slot, x, y, c, d, e;
char *str;
{
	int i, k;

	i = 0;
	while (i < nsprites && sprites[i]->key <= key)
		i++;
	for (k = nsprites; k > i; k--)
		*sprites[k] = *sprites[k - 1];
	if (i >= 12)
		for (;;)
			play_sound(0);
	sprites[i]->key = key;
	sprites[i]->slot = slot;
	sprites[i]->x = x;
	sprites[i]->y = y;
	sprites[i]->left = c;
	sprites[i]->right = d;
	sprites[i]->flip = e;
	strcpy(sprites[i]->str, str);
	nsprites++;
}

/* Queue the monster at row, col. */
queue_monster(row, col)
int row, col;
{
	int g, s, h, x0, lim;
	unsigned char buf[12];
	int k, key, f, xx;

	buf[0] = 0;
	g = grid[row][col];
	if (g == 0 || row > dat_433c)
		return;
	s = dat_43a8[g]->slot;
	x0 = 0x48;
	lim = 0xf8;
	if (row == 0)
		step_anim(g, col, buf);
	else {
		buf[0] = dat_36de[s].back_frame;
		buf[1] = 0;
	}
	if (buf[0] == 0)
		return;
	h = col % 2;
	if (rnd(10) == 9) {
		dat_4348[row][col] = rnd(dat_36de[s].jitter_x);
		dat_433e[row][col] = rnd(dat_36de[s].jitter_y);
	}
	k = buf[0];
	f = dat_36de[s].hdr[6 + h % 2 + k * 2];
	key = dat_36de[s].cels[k].key;
	if (key == 0)
		key = dat_00b0[row][col] - g;
	xx = dat_36de[s].off[row][col][0] + dat_4348[row][col] + f;
	if (xx < 0)
		xx = 0;
	else if (xx >= lim)
		return;
	add_sprite(key, s, xx, dat_36de[s].off[row][col][1] + dat_433e[row][col]
	    + dat_36de[s].fy[k], x0, lim, h, buf);
}

/* Draw sprite n. Some monsters are drawn glyph by glyph. */
draw_sprite(n)
int n;
{
	int x, y, u;
	unsigned char str[2];
	unsigned char first;
	register int i, s;

	if (sprites[n]->key == 0xff) {
		sub_2858();
		sub_2858();
	} else if (dat_432c[sprites[n]->slot] == 0x14 || dat_432c[sprites[n]->slot] == 0x23
	    || dat_432c[sprites[n]->slot] == 0x36 || dat_432c[sprites[n]->slot] == 0x39) {
		s = sprites[n]->slot;
		str[1] = 0;
		first = sprites[n]->str[0];
		for (i = 0; sprites[n]->str[i] != 0; i++) {
			str[0] = sprites[n]->str[i];
			if (dat_432c[sprites[n]->slot] == 0x36 && str[0] == 8) {
				sprites[n]->str[i] = 9;
				i--;
			}
			x = sprites[n]->x - dat_36de[s].hdr[6 + sprites[n]->flip % 2 + first * 2]
			    + dat_36de[s].hdr[6 + sprites[n]->flip % 2 + str[0] * 2];
			y = sprites[n]->y - dat_36de[s].fy[first] + dat_36de[s].fy[str[0]];
			sub_3670(s, x, y, sprites[n]->left, sprites[n]->right, sprites[n]->flip, 0, str);
		}
	} else
		sub_3670(sprites[n]->slot, sprites[n]->x, sprites[n]->y, sprites[n]->left,
		    sprites[n]->right, sprites[n]->flip, 0, sprites[n]->str);
}

/* Show the current choice, alternating between its two texts. */
flash_pick()
{
	set_cursor(dat_5014, dat_5012, dat_5010);
	if (dat_5018[dat_5016] >= 16)
		sub_251d(dat_5014, dat_501c[dat_5016], dat_5018[dat_5016] - 15);
	else
		win_puts(dat_5014, dat_501c[dat_5016], dat_5018[dat_5016]);
	dat_5016 = (dat_5016 + 1) % 2;
}

/* One animation tick: -3 flip, -2 clear the sprite list, -1 queue the
   monsters, 0..11 draw a sprite. */
anim_step()
{
	int r, c, unused;

	switch (dat_4358) {
	case -3:
		sub_36a0(dat_4fbc);
		anim_frame = (anim_frame + 1) % 2;
		break;
	case -2:
		draw_maze();
		for (r = 0; r < 12; r++)
			sprites[r]->key = 0xff;
		nsprites = 0;
		break;
	case -1:
		for (r = 0; r < 2; r++)
			for (c = 0; c < 5; c++)
				queue_monster(r, c);
		break;
	default:
		draw_sprite(dat_4358);
		break;
	}
	if (++dat_4358 == 12)
		dat_4358 = -3;
}

/* Run the animation through a whole frame. */
anim_cycle()
{
	dat_4358 = -2;
	do
		anim_step();
	while (dat_4358 != -2);
}

/* Wait for a key from keys or a click in rects, animating the monsters. */
get_choice(keys, rects)
char *keys;
struct rect *rects;
{
	int r, old;

	sub_280c();
	old = anim_frame;
	if (dat_5016 != -1)
		flash_pick();
	dat_4fc4 = 0;
	for (;;) {
		while (sub_2643(1) == 0) {
			r = sub_0bd8(rects);
			if (dat_3596 == 1) {
				dat_4fc4 = 1;
				return r - 1;
			}
			anim_step();
			if (dat_4358 == -2 && dat_5016 != -1 && anim_frame == old)
				flash_pick();
		}
		if ((r = sub_3350(keys, (unsigned char)sub_2724(1))) >= 0)
			return r;
	}
}

/* Menu of the messages msg + i whose flags[i] is 1 (-1 ends the list), in
   columns of `rows` lines dx apart. Returns the i picked. */
pick_option(win, msg, flags, x, y, dx, rows, color, sel)
struct window *win;
int msg, *flags, x, y, dx, rows, color, sel;
{
	int c, n, idx[15];
	char text[15][20];
	int px, py;

	n = 0;
	c = 0;
	while (flags[c] != -1) {
		if (flags[c] == 1) {
			px = n / rows * dx + x;
			py = n % rows + y;
			set_cursor(win, px, py);
			get_message(msg + c, text[n]);
			if (dat_0846 == 0 && sel == n)
				win_puts(win, text[n], 0 - color);
			else
				sub_251d(win, text[n], 3);
			idx[n] = c;
			sub_0c16(n, win->x + px, win->y + py,
			    strlen(text[n]) + win->x + px - 1, win->y + py);
			n++;
		}
		c++;
	}
	sub_0c16(n, 0xff, 0, 0, 0);
	do {
		if (dat_0846 == 0) {
			set_cursor(win, sel / rows * dx + x, sel % rows + y);
			win_puts(win, text[sel], 0 - color);
		}
		c = get_choice(dat_4376, dat_3598);
		if (dat_4fc4 == 1) {
			sel = c;
			c = 5;
		} else
			switch (c) {
			case 1:
				if (sel - rows >= 0) {
					set_cursor(win, sel / rows * dx + x, sel % rows + y);
					sub_251d(win, text[sel], 3);
					sel -= rows;
				}
				break;
			case 2:
				if (sel % rows > 0) {
					set_cursor(win, sel / rows * dx + x, sel % rows + y);
					sub_251d(win, text[sel], 3);
					sel--;
				}
				break;
			case 3:
				if (sel + rows < n) {
					set_cursor(win, sel / rows * dx + x, sel % rows + y);
					sub_251d(win, text[sel], 3);
					sel += rows;
				}
				break;
			case 4:
				if (sel % rows < rows - 1 && sel + 1 < n) {
					set_cursor(win, sel / rows * dx + x, sel % rows + y);
					sub_251d(win, text[sel], 3);
					sel++;
				}
				break;
			}
	} while (c != 5);
	return idx[sel];
}

/* Pick a monster group for action msg; range limits how far back it may be.
   Returns the group, -1 = back. */
pick_group(win, msg, range, sel)
struct window *win;
int msg, range, sel;
{
	char text[80], name[80], back[10];
	int i, n;

	if (dat_4360 == 1)
		return 1;
	sub_32be(win, 0x20, 3, 0);
	sub_2a63();
	get_message(0xe10, text);
	get_message(msg, name);
	str_subst(text, name, '$');
	i = 10 - (strlen(text) + 1) / 2;
	set_cursor(win, i, 1);
	sub_251d(win, text, 3);
	get_message(0xe16, back);
	set_cursor(win, 7, 3);
	sub_251d(win, back, 3);
	n = 5;
	switch (range) {
	case 0:
	case 1:
		n = 2;
		break;
	case 2:
		n = 3;
		break;
	case 3:
		n = 5;
		break;
	}
	n = n > dat_4360 ? dat_4360 : n;
	for (i = 0; i < n; i++)
		sub_0c16(i, dat_438c->x, dat_438c->y + i, dat_438c->x + 0x13, dat_438c->y + i);
	sub_0c16(n, win->x + 7, win->y + 3, strlen(back) + win->x + 6, win->y + 3);
	sub_0c16(n + 1, 0xff, 0, 0, 0);
	do {
		if (dat_0846 == 0) {
			if (sel == -1) {
				set_cursor(win, 7, 3);
				win_puts(win, back, -7);
			} else {
				set_cursor(dat_438c, 0, sel);
				win_putc(dat_438c, (unsigned char)(dat_43a8[sel + 1]->count + '0'), -7);
				win_putc(dat_438c, 0x20, -7);
				win_puts(dat_438c, dat_43b6[sel + 1]->name[dat_43a8[sel + 1]->vague][dat_43a8[sel + 1]->count == 1 ? 0 : 1], -7);
				while (dat_438c->cx < 0x13)
					win_putc(dat_438c, 0x20, -7);
				win_putc(dat_438c, (unsigned char)(dat_43a8[sel + 1]->nable[0] + '0'), -7);
			}
		}
		i = get_choice(dat_4376, dat_3598);
		if (dat_4fc4 == 1) {
			sel = i < n ? i : -1;
			i = 5;
		} else
			switch (i) {
			case 1:
				if (sel != -1) {
					draw_groups(dat_438c, 1);
					sel = -1;
				}
				break;
			case 2:
				if (sel == -1) {
					set_cursor(win, 7, 3);
					sub_251d(win, back, 3);
					sel = 0;
				} else {
					draw_groups(dat_438c, 1);
					if (sel - 1 >= 0)
						sel--;
					else
						sel = -1;
				}
				break;
			case 3:
				if (sel == -1) {
					set_cursor(win, 7, 3);
					sub_251d(win, back, 3);
					sel = 0;
				}
				break;
			case 4:
				if (sel == -1) {
					set_cursor(win, 7, 3);
					sub_251d(win, back, 3);
					sel = 0;
				} else {
					draw_groups(dat_438c, 1);
					if (sel + 1 < n)
						sel++;
					else
						sel = -1;
				}
				break;
			}
	} while (i != 5);
	if (sel == -1)
		return -1;
	return sel + 1;
}

member_name(win, n)
struct window *win;
int n;
{
	set_cursor(win, n % 2 * 9 + 2, n / 2 + 1);
	sub_251d(win, party[n].name, 3);
}

choose_member(msg)
int msg;
{
	int c;
	struct window *win;
	int sel;
	char text[40];
	char lbl1[50];
	char lbl2[10];
	int px, py, x, y;
	register int i;

	if (nparty < 2)
		return 0;
	win = open_window(0, 0x13, 0x13, 5, 0x19, -4, 0, 0);
	sub_32be(win, 0x20, 3, 0);
	get_message(0xe17, lbl1);
	get_message(0xe18, lbl2);
	get_message(msg, text);
	prompt(text, 5);
	active_window->cx++;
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
		c = get_choice(dat_4376, dat_3598);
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

extern unsigned char dat_504c[][9];	/* [group - 1][member]: already targeted */
extern unsigned char dat_0092[][5];	/* columns in reach order, by party position */

/* Party member n's target in group g: the nearest one nobody else has picked. */
pick_target(n, g)
int n, g;
{
	int row, col, i, k, flag;

	flag = 1;
	for (i = 0; i < dat_43a8[g]->count; i++)
		if (dat_43a8[g]->m[i].pos != -1)
			flag = 0;
	if (flag == 1) {
		k = 0;
		for (;;)
			for (i = 0; i < dat_43a8[g]->count; i++) {
				if (dat_504c[g - 1][i] == 0 || k == n) {
					dat_504c[g - 1][i] = 1;
					return i;
				}
				k++;
			}
	}
	k = 0;
	flag = 0;
	while (flag < 10) {
		flag++;
		for (row = 0; row < 2; row++)
			for (col = 0; col < 5; col++)
				if (grid[row][dat_0092[n][col]] == g)
					for (i = 0; i < dat_43a8[g]->count; i++)
						if (row * 10 + dat_0092[n][col] == dat_43a8[g]->m[i].pos) {
							if (dat_504c[g - 1][i] == 0 || k == n) {
								dat_504c[g - 1][i] = 1;
								return i;
							}
							k++;
						}
	}
	for (;;)
		play_sound(0);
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
		print_int(win, party[n].mana[i].cur, 3, dat_0004[i]);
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

/* Pick a school, a spell and a power level for member n.
 * Returns power * 256 + spell, or -1. */
choose_spell(win, n)
struct window *win;
int n;
{
	struct window *win1, *win2;
	int c, u1, cnt;
	int list[20];
	int spell, power, maxpow, pos, back, u2, school, cost, g, who, redraw;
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
		dat_5014 = win1;
		do {
			if (redraw == 1) {
				dat_5016 = 1;
				if (school == -1) {
					dat_5012 = 0xd;
					dat_5010 = 3;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(0xf74, win1, 9);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = -1;
					draw_frame(win2, 1);
				} else {
					dat_5012 = school / 3 * 6 + 1;
					dat_5010 = school % 3 * 2 + 1;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(school + 0xf6e, win1, dat_0004[school]);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = known_spells(n, school, list);
					draw_spell_list(win2, n, school, 0, 0, cnt, list);
				}
				dat_501c[1][0] = 'c';
				dat_501c[1][1] = 0;
				dat_5018[1] = 5;
				dat_501c[0][0] = school + 0x23;
				dat_501c[0][1] = 0;
				dat_5018[0] = 0x11;
				redraw = 0;
			}
			c = get_choice(dat_4376, dat_3598);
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
			dat_5016 = -1;
			close_window(win1, 0);
			close_window(win2, 0);
			return -1;
		}
		draw_slot(win1, school);
		pos = 0;
		back = 0;
		dat_5014 = win2;
		dat_5012 = 2;
		dat_5010 = 2;
		strcpy(dat_501c[0], "               ");
		dat_5018[0] = 0;
		sub_0c16(7, win2->x + 1, win2->y, win2->x + 1, win2->y);
		sub_0c16(8, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
		sub_0c16(9, win2->x + 2, win2->y + 2, win2->x + 0x13, win2->y + 2);
		sub_0c16(10, 0xff, 0, 0, 0);
		do {
			dat_5016 = 1;
			get_message(list[pos] + 0xfa0, dat_501c[1]);
			dat_5018[1] = dat_0004[school];
			draw_spell_list(win2, n, school, pos, 1, cnt, list);
			cost = dat_00de[list[pos]].cost;
			set_cursor(win1, 0x12, 5);
			if (party[n].mana[school].cur < cost)
				win_puts(win1, "***", dat_0004[school]);
			else
				print_int(win1, cost, 3, dat_0004[school]);
			c = get_choice(dat_4376, dat_3598);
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
					dat_5016 = -1;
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
	dat_5014 = win1;
	power = 1;
	maxpow = party[n].level - dat_00de[spell].lvl + 1;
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
			dat_5016 = 1;
			if (power == 0) {
				dat_5012 = 0xd;
				dat_5010 = 3;
				dat_501c[1][0] = 'c';
				dat_501c[1][1] = 0;
				dat_5018[1] = 5;
				dat_501c[0][0] = 0x22;
				dat_501c[0][1] = 0;
				dat_5018[0] = 0x11;
				clear_lines(win1, 0xd, 1, 0x14, 1);
				set_cursor(win1, 0xd, 1);
				print_message(0xf74, win1, 9);
				clear_lines(win1, 0x12, 5, 0x14, 5);
			} else {
				dat_5012 = power + 0xe;
				dat_5010 = 3;
				dat_501c[1][0] = power + 0x17;
				dat_501c[1][1] = 0;
				dat_5018[1] = 7;
				dat_501c[0][0] = 0x20;
				dat_501c[0][1] = 0;
				dat_5018[0] = 0;
				set_cursor(win1, 0x12, 5);
				if (party[n].mana[school].cur < cost)
					win_puts(win1, "***", dat_0004[school]);
				else
					print_int(win1, cost, 3, dat_0004[school]);
			}
		}
		c = get_choice(dat_4376, dat_3598);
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
	} while (c != 5 || party[n].mana[school].cur < cost);
	dat_5016 = -1;
	close_window(win1, 0);
	close_window(win2, 0);
	if (power == 0)
		return -1;
	if (dat_00de[spell].target == 1) {
		sub_32be(win, 0x20, 3, 0);
		sub_2a63();
		dat_43a8[0]->m[n].tgroup = 0;
		if ((who = choose_member(0xe19)) == -1)
			return -1;
		dat_43a8[0]->m[n].tmember = who;
	} else if (dat_00de[spell].target == 2) {
		if ((g = pick_group(win, 0xe13, 3, 0)) == -1)
			return -1;
		dat_43a8[0]->m[n].tgroup = g;
	}
	return (power << 8) + spell;
}

put_option(win, k, str, color)
struct window *win;
int k;
char *str;
int color;
{
	set_cursor(win, k / 5 * 20 + 2, k % 5);
	win_puts(win, str, color);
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

/* Draw the items around pos; names and charge counts come from the caller. */
draw_item_list(win, n, pos, active, names, qty)
struct window *win;
int n, pos, active;
char (*names)[16];
int *qty;
{
	register int i;

	draw_frame(win, 0);
	sub_3118(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < party[n].nitems) {
			set_cursor(win, 2, i + 2);
			if (active == 1 && i == 0) {
				win_puts(win, names[pos + i], 3);
				if (qty[pos + i] > 0) {
					while (win->cx < 0xf)
						win_putc(win, 0x20, 3);
					print_int(win, qty[pos + i], 3, 1);
				} else
					while (win->cx < 0x12)
						win_putc(win, 0x20, 3);
			} else {
				sub_251d(win, names[pos + i], 3);
				if (qty[pos + i] > 0) {
					set_cursor(win, 0xf, i + 2);
					print_int(win, qty[pos + i], 3, 0x12);
				}
			}
			set_cursor(win, 0x12, i + 2);
			sub_23e3(win, (unsigned char)(party[n].items[pos + i].glyph + 1), 4);
		}
	}
	sub_31d1(win);
	sub_2b19(win);
}


/* Choose an item for member n to use, and its target. Returns the item, -1 = back. */
choose_item(win, n)
struct window *win;
int n;
{
	struct window *win1, *win2;
	int c, k, mode;
	struct itemrec rec;
	char names[10][16];
	int qty[10];
	char text[10];
	int spell, power, g, who;

	win1 = open_window(0, 0x13, 0x13, 5, 0xc, -4, 0, 0);
	sub_32be(win1, 0x20, 3, 0);
	win2 = open_window(0x14, 0x13, 0x14, 5, 0x14, -5, 0, 0);
	sub_32be(win2, 0x20, 3, 0);
	sub_3118(win1);
	set_cursor(win1, 2, 1);
	print_message(0xdb0, win1, 0x12);
	sub_31d1(win1);
	draw_frame(win2, 0);
	sub_2a63();
	for (k = 0; k < party[n].nitems; k++) {
		db_io(1, &rec, party[n].items[k].id, 0);
		strcpy(names[k], rec.name);
		if (dat_00cc[party[n].items[k].kind] == 1)
			qty[k] = party[n].items[k].charges;
		else
			qty[k] = 0;
	}
	get_message(0xdb1, text);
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
			draw_item_list(win2, n, k, 0, names, qty);
		} else {
			set_cursor(win1, 7, 3);
			sub_251d(win1, text, 3);
			draw_item_list(win2, n, k, 1, names, qty);
		}
		c = get_choice(dat_4376, dat_3598);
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
			else if (k + 1 < party[n].nitems)
				k++;
			break;
		}
	} while (c != 5);
	close_window(win1, 0);
	close_window(win2, 0);
	if (mode == 1)
		return -1;
	db_io(1, &rec, party[n].items[k].id, 0);
	if (rec.spell != 0) {
		power = rec.spell / 256;
		spell = rec.spell % 256;
		if (dat_00de[spell].target == 1) {
			sub_32be(win, 0x20, 3, 0);
			sub_2a63();
			dat_43a8[0]->m[n].tgroup = 0;
			if ((who = choose_member(0xe1a)) == -1)
				return -1;
			dat_43a8[0]->m[n].tmember = who;
		} else if (dat_00de[spell].target == 2) {
			if ((g = pick_group(win, 0xe14, 3, 0)) == -1)
				return -1;
			dat_43a8[0]->m[n].tgroup = g;
		}
	}
	return k;
}

/* A random set bit among the first eight of bits. */
rnd_bit(bits)
unsigned char *bits;
{
	int i, n, tries;

	i = -1;
	tries = 0;
	n = rnd(8) + 1;
	do {
		i = (i + 1) % 8;
		if (sub_28af(bits, i) == 1)
			n--;
		else
			tries++;
	} while (n > 0 && tries < 100);
	return i;
}

/* Ask each party member for an action: f1e what, fa how, f1f/f20 at whom.
   Going back rebuilds dat_504c wrongly: it uses f1f, not f1f - 1, as the row, and
   f1f is 0xff for a member with no target, so it writes a 1 at DS:5943, far
   outside the table. */
party_actions(win)
struct window *win;
{
	int i, k, n, act, tries, opts[15], opt2[15], cnt;
	char text[80], name[8];
	int arg, tgt, unused, redo, back, j;
	int init, step, natt;
	struct member *m;
	int w1, w2, nopt, range, nstack, stack[6];

	for (n = 0; n < nparty; n++) {
		m = &dat_43a8[0]->m[n];
		if ((init = rnd(10) + party[n].init + dat_43a8[0]->m[n].speed_mod) < 1)
			init = 1;
		step = init / party[n].attacks;
		if (m->blink > 0)
			m->blink_at = rnd(init / 2) + rnd(20) + init / 2;
		m->nact = 0;
		m->hand[0] = 0;
		m->hand[1] = 1;
		if ((natt = party[n].attacks + dat_43a8[0]->m[n].speed_mod / 10) < 1)
			natt = 1;
		if (natt > 4)
			natt = 4;
		for (j = 0; j < 4; j++)
			if (j >= natt || party[n].status >= 2 || party[n].cond[3] > 0
			    || party[n].cond[2] > 0)
				m->init[j] = 0;
			else {
				m->init[j] = init;
				init -= step;
			}
	}
	setmem(dat_504c, 45, 0);
	nstack = 0;
	n = 0;
	while (n < nparty) {
		if (party[n].status < 2 && party[n].cond[3] == 0 && party[n].cond[2] == 0) {
			stack[nstack] = n;
			nstack++;
			m = &dat_43a8[0]->m[n];
			for (i = 0; i < 11; i++)
				opts[i] = 1;
			if (party[n].race != 7)
				opts[8] = 0;
			if (dat_43a8[0]->m[n].away != 0 || party[n].klass != 3 && party[n].klass != 13
			    && party[n].klass != 4 && party[n].klass != 6 && party[n].klass != 12
			    && party[n].skill[16] == 0)
				opts[6] = 0;
			if (party[n].nitems == 0)
				opts[4] = 0;
			if (nstack < 2) {
				opts[9] = 0;
				opts[10] = 0;
			}
			/* a missile weapon needs its own kind of ammunition */
			if ((w1 = party[n].equip[0]) != 0xff && party[n].items[w1].kind == 3) {
				if ((w2 = party[n].equip[1]) != 0xff) {
					if (party[n].items[w2].kind != 4)
						opts[0] = 0;
					else if (party[n].items[w1].glyph == 11 && party[n].items[w2].glyph != 0x16
					    || party[n].items[w1].glyph == 13 && party[n].items[w2].glyph != 0x17
					    || party[n].items[w1].glyph == 12 && party[n].items[w2].glyph != 0x53)
						opts[0] = 0;
				} else
					opts[0] = 0;
			}
			if (n >= 3 && party[n].slots[0].range == 0 && dat_43a8[0]->m[n].away != 1)
				opts[0] = 0;
			opts[11] = -1;
			str_lower(party[n].name, name);
			do {
				draw_groups(dat_438c, 0);
				sub_32be(win, 0x20, 3, 0);
				get_message(0xdac, text);
				str_subst(text, name, '$');
				prompt(text, 0);
				sub_2a63();
				cnt = 0;
				k = 0;
				while (opts[k] != -1) {
					if (opts[k] == 1)
						cnt++;
					k++;
				}
				act = pick_option(win, 0xbb8, opts, 1, 1, 6, cnt > 9 ? 4 : 3, 5, 0);
				arg = -1;
				dat_43a8[0]->m[n].tgroup = -1;
				dat_43a8[0]->m[n].tmember = 0;
				redo = 0;
				back = 0;
				switch (act) {
				case 0:
				sub_32be(win, 0x20, 3, 0);
				get_message(0xdad, text);
				str_subst(text, name, '$');
				prompt(text, 0);
					if ((w1 = party[n].equip[0]) != 0xff && party[n].items[w1].kind == 3) {
						nopt = 1;
						arg = 8;
					}
					if (arg == -1) {
						nopt = 0;
						for (i = 0; i < 8; i++) {
							opt2[i] = sub_28af(&party[n].slots[0].ways, i);
							if (i != 4 && n >= 3 && w1 != 0xff
							    && party[n].items[w1].kind == 2)
								opt2[i] = 0;
							if (opt2[i] == 1) {
								nopt++;
								arg = i;
							}
						}
						opt2[8] = -1;
					}
					if (nopt > 1) {
						sub_2a63();
						arg = pick_option(win, 0xbea, opt2, 3, 1, 8, 3, 5, 0);
					}
					if (arg != -1) {
						if ((range = party[n].slots[0].range) == 2 && arg != 4)
							range = 0;
						if (range == 0 && n >= 3 && dat_43a8[0]->m[n].away != 1) {
							play_sound(0);
							tgt = -1;
						} else
							tgt = pick_group(win, 0xe12, range, 0);
					}
					if (arg == -1 || tgt == -1)
						redo = 1;
					else
						dat_43a8[0]->m[n].tgroup = tgt;
					break;
				case 1:
				sub_32be(win, 0x20, 3, 0);
				get_message(0xdae, text);
				str_subst(text, name, '$');
				prompt(text, 0);
					sub_2a63();
					for (i = 0; i < 4; i++)
						opts[i] = 1;
					if (party[n].items[party[n].equip[1]].kind != 11)
						opts[0] = 0;
					opts[4] = -1;
					if ((arg = pick_option(win, 0xc1c, opts, 3, 1, 9, 2, 5, 0)) == -1)
						redo = 1;
					break;
				case 2:
					break;
				case 3:
					arg = choose_spell(win, n);
					dat_5016 = -1;
					if (arg == -1)
						redo = 1;
					break;
				case 4:
					if ((arg = choose_item(win, n)) == -1)
						redo = 1;
					break;
				case 5:
					if ((arg = choose_member(0xe1b)) == -1)
						redo = 1;
					break;
				case 6:
					break;
				case 8:
					tgt = pick_group(win, 0xe15, 1, 0);
					arg = 8;
					if (tgt == -1)
						redo = 1;
					else
						dat_43a8[0]->m[n].tgroup = tgt;
					break;
				case 7:
					break;
				case 9:
					setmem(dat_504c, 45, 0);
					for (tgt = 0; tgt < n - 1; tgt++)
					if (dat_43a8[0]->m[tgt].tgroup > 0)
						dat_504c[dat_43a8[0]->m[tgt].tgroup][dat_43a8[0]->m[tgt].tmember] = 1;
					n = stack[nstack - 2] - 1;
					nstack -= 2;
					back = 1;
					break;
				case 10:
					setmem(dat_504c, 45, 0);
					n = -1;
					back = 1;
					nstack = 0;
					break;
				}
			} while (redo == 1);
			if (back == 0) {
				dat_43a8[0]->m[n].arg[0] = arg;
				dat_43a8[0]->m[n].arg[1] = -1;
				dat_43a8[0]->m[n].action = act;
				if ((tgt = dat_43a8[0]->m[n].tgroup) >= 1 && tgt <= 5)
					dat_43a8[0]->m[n].tmember = pick_target(n, (unsigned char)tgt);
				w1 = party[n].equip[1];
				if (act == 0) {
					if (w1 == 0xff && party[n].equip[0] == 0xff) {
						if ((i = rnd_bit(&party[n].slots[0].ways)) != -1)
							dat_43a8[0]->m[n].arg[1] = i;
					} else if (w1 != 0xff) {
						if (party[n].items[w1].kind == 2 || party[n].items[w1].kind == 12
						    || party[n].items[w1].kind == 16)
							dat_43a8[0]->m[n].arg[1] = 4;
						else if (party[n].items[w1].kind < 2
						    && (party[n].slots[1].range == 1 || n < 3 && tgt < 3)) {
							tries = 0;
							do {
								i = rnd_bit(&party[n].slots[1].ways);
								tries++;
							} while (i == 4 && tries < 10);
							if (i == 4)
								i = -1;
							if (i != -1)
								dat_43a8[0]->m[n].arg[1] = i;
						}
					}
				}
			}
		}
		n++;
		if (n == nparty) {
			draw_groups(dat_438c, 0);
			sub_32be(win, 0x20, 3, 0);
			get_message(0xdb2, text);
			prompt(text, 0);
			sub_2a63();
			for (i = 0; i < 3; i++)
				opts[i] = 1;
			if (nstack == 0) {
				opts[2] = 0;
				opts[1] = 0;
			}
			opts[3] = -1;
			if ((i = pick_option(win, 0xdb3, opts, 3, 1, 14, 4, 5, 0)) == 2) {
				setmem(dat_504c, 45, 0);
				n = 0;
				nstack = 0;
			} else if (i == 1) {
				setmem(dat_504c, 45, 0);
				for (tgt = 0; tgt < nparty - 1; tgt++)
					if (dat_43a8[0]->m[tgt].tgroup > 0)
						dat_504c[dat_43a8[0]->m[tgt].tgroup][dat_43a8[0]->m[tgt].tmember] = 1;
				n = stack[nstack - 1];
				nstack--;
			}
		}
	}
	for (n = 0; n < nparty; n++) {
		if (dat_43a8[0]->m[n].cond[1] > 0 && rnd(100) > party[n].stats[6] + 80)
			dat_43a8[0]->m[n].action = 7;
		if (dat_43a8[0]->m[n].action == 1 || dat_43a8[0]->m[n].action == 5)
			dat_43a8[0]->m[n].init[0] = 1;
		if (dat_43a8[0]->m[n].action == 0) {
			if (dat_43a8[0]->m[n].arg[1] == -1) {
				dat_43a8[0]->m[n].init[1] = 0;
				dat_43a8[0]->m[n].init[3] = 0;
			}
		} else
			for (i = 1; i < 4; i++)
				dat_43a8[0]->m[n].init[i] = 0;
	}
}

/* Aim m's healing at the worst hurt of group g; returns the hp it lacks. */
find_hurt(m, g)
struct member *m;
int g;
{
	int i, most;

	most = 0;
	for (i = 0; i < dat_43a8[g]->count; i++)
		if (dat_43a8[g]->m[i].maxhp - dat_43a8[g]->m[i].hp > most && rnd(2) == 0) {
			m->tgroup = g;
			m->tmember = i;
			most = dat_43a8[g]->m[i].maxhp - dat_43a8[g]->m[i].hp;
		}
	return most;
}

/* A random one of group g's attacks. */
pick_attack(g)
int g;
{
	int i;

	i = 0;
	while (dat_43b6[g]->att_kind[i] == 0 || rnd(2) == 1)
		i = (i + 1) % 3;
	return i;
}

/* Choose actions for group g against group target. */
group_actions(g, target)
int g, target;
{
	int i, j, unused;
	struct member *m;
	int init, step, k, cnt, t, a, n, act, spell;

	for (i = 0; i < dat_43a8[g]->count; i++) {
		m = &dat_43a8[g]->m[i];
		if ((init = rnd(10) + dat_43a8[g]->m[i].speed_mod + dat_43b6[g]->init) < 1)
			init = 1;
		step = init / dat_43b6[g]->attacks;
		if (dat_43b6[g]->flags & 2)
			m->blink = 1;
		if (m->blink > 0)
			m->blink_at = rnd(init / 2) + rnd(20) + init / 2;
		m->nact = 0;
		m->hand[0] = pick_attack(g);
		n = 0;
		do {
			m->hand[1] = pick_attack(g);
			n++;
		} while (m->hand[1] == m->hand[0] && n < 3);
		for (k = 0; k < 4; k++)
			if (dat_43b6[g]->attacks <= k || m->status >= 2 || m->cond[3] > 0 || m->cond[2] > 0)
				m->init[k] = 0;
			else {
				m->init[k] = init;
				init -= step;
			}
		act = -1;
		m->tgroup = target;
		do
			m->tmember = rnd(dat_43a8[target]->count);
		while (dat_43a8[m->tgroup]->m[m->tmember].status >= 3);
		if (rnd(100) < dat_43b6[g]->cast_pct) {
			act = 3;
			m->action = 3;
			t = rnd(100);
			n = 5;
			cnt = 0;
			spell = -1;
			do {
				if (t < n)
					spell = dat_43b6[g]->spells[cnt];
				cnt++;
				if (n < 15)
					n += 5;
				else if (n < 55)
					n += 10;
				else
					n += 15;
			} while (spell == -1);
			if (dat_00de[spell].target == 1) {
				if (g == 6) {
					if (find_hurt(m, 0) == 0 && find_hurt(m, 6) == 0)
						act = -1;
				} else if (find_hurt(m, g) == 0 && find_hurt(m, rnd(dat_4360) + 1) == 0)
					act = -1;
			}
			t = m->level - dat_00de[spell].lvl + 1;
			t = t < 1 ? 1 : t > 6 ? 6 : t;
			while (rnd(m->level) + 1 < t)
				t--;
			m->arg[0] = (t << 8) + spell;
		}
		if (act == -1 && rnd(100) < dat_43b6[g]->breath_pct) {
			act = 8;
			m->action = 8;
			m->arg[0] = dat_43b6[g]->breath;
		}
		if (act == -1) {
			t = 0;
			if (m->status < 2 && m->cond[3] == 0 && m->cond[2] == 0) {
				a = m->hand[0];
				if (g == 6)
					t = 9;
				else if (g < 3 || dat_43b6[g]->att[a].range > 1) {
					t = 3;
					if ((g < 3 ? 0 : 2) < dat_43b6[g]->att[a].range)
						t = 6;
				}
			}
			if (dat_43a8[target]->count < t)
				t = dat_43a8[target]->count;
			cnt = 0;
			for (n = 0; n < t; n++)
				if (dat_43a8[target]->m[n].status < 3)
					cnt++;
			if (cnt > 0) {
				m->action = 0;
				m->tgroup = target;
				m->tmember = rnd(cnt);
				a = m->hand[0];
				if (dat_43b6[g]->att_kind[a] == 2)
					m->arg[0] = 4;
				else if (dat_43b6[g]->att_kind[a] == 3)
					m->arg[0] = 8;
				else
					m->arg[0] = rnd_bit(&dat_43b6[g]->att[a].ways);
			} else
				m->init[0] = 0;
		}
		m->arg[1] = -1;
		if (m->action == 0) {
			a = m->hand[1];
			if (g < 3 || dat_43b6[g]->att[a].range > 1) {
				if (dat_43b6[g]->att_kind[a] == 2)
					m->arg[1] = 4;
				else if (dat_43b6[g]->att_kind[a] == 3)
					m->arg[1] = 8;
				else
					m->arg[1] = rnd_bit(&dat_43b6[g]->att[a].ways);
			} else {
				m->init[1] = 0;
				m->init[3] = 0;
			}
		} else
			for (j = 1; j < 4; j++)
				m->init[j] = 0;
	}
}

/* The monsters fight the party or its allies; the allies fight the monsters. */
monster_actions()
{
	int g;

	dat_43a8[0]->count = nparty;
	for (g = 1; g <= dat_4360; g++)
		if (dat_43a8[6]->count <= 0 || rnd(4) != 1 || dat_43b6[g]->type == 0x16)
			group_actions(g, 0);
		else
			group_actions(g, 6);
	if (dat_43a8[6]->count > 0) {
		g = 1;
		while (g < dat_4360 && rnd(3) == 0)
			g++;
		group_actions(6, g);
	}
}

/* game_state 12 */
command_round()
{
	int unused;

	dat_5016 = -1;
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
	draw_groups(dat_438c, 0);
	sub_31d1(dat_438a);
	sub_31d1(dat_438c);
	sub_0a42(active_window, 0);
	sub_0a42(dat_4fb2, 0);
	if (dat_43a8[6]->count > 0) {
		close_window(dat_4fbc, 0);
		dat_4fbc = open_window(9, 4, 0x16, 12, 2, -1, 2, 0);
		dat_4fae = open_window(9, 0x10, 0x16, 2, 0x10, -1, 0, 0);
		draw_allies();
	}
	party_actions(dat_438a);
	if (dat_4fae != 0) {
		close_window(dat_4fae, 0);
		dat_4fae = 0;
		close_window(dat_4fbc, 0);
		dat_4fbc = open_window(9, 4, 0x16, 14, 2, -1, 2, 0);
		dat_4358 = -2;
		do
			anim_step();
		while (dat_4358 != -3);
	}
	sub_3118(dat_438a);
	sub_3118(dat_438c);
	sub_09fb(active_window, 0);
	sub_09fb(dat_4fb2, 0);
	sub_02f0(dat_4fb6, 0);
	monster_actions();
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	game_state = 13;
}
