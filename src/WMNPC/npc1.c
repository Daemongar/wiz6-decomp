/* WMNPC, first part: pictures, windows, menus and the party's items.
   The overlay runs a meeting with a person in the maze. */
#include "wiz.h"
#include "combat.h"
#include "npc.h"

extern char *dat_4fbc;
extern int dat_3596;
extern int dat_0526[], dat_0532[], dat_43d0[];
extern unsigned char dat_00c4[][4];

extern int dat_5226, dat_5228;		/* label that blinks in the spell menu */
extern struct window *dat_522a;
extern int dat_522c;			/* which of the two is next, -1 = none */
extern int dat_522e[];
extern char dat_5232[][24];

/* Start picture slot s, shown in column col, on random frames. */
pick_frames(s, col)
int s, col;
{
	int b;
	register int j, a;

	for (j = 0; j < dat_36de[s].nparts; j++) {
		if (dat_36de[s].fixed > 0 && dat_36de[s].fixed != 0xff) {
			a = dat_36de[s].fixed / 25;
			b = dat_36de[s].fixed % 25;
			if (dat_432c[s] == 0x36 && j == 0) {
				a = 0;
				b = 0;
			}
		} else {
			a = rnd(dat_36de[s].nanims[j]) + dat_36de[s].anim[j];
			b = rnd(dat_36de[s].ncels[a]) + dat_36de[s].cel[a];
		}
		dat_3648[col][j].anim = a;
		dat_3648[col][j].cel = b;
		dat_3648[col][j].ticks = rnd(dat_36de[s].cels[b].range) + dat_36de[s].cels[b].base;
	}
}

/* Advance the animation in column col; buf gets the glyphs to draw. */
step_anim(s, col, buf)
int s, col;
char *buf;
{
	int b, c, n;
	register int j, a;

	n = 0;
	for (j = 0; j < dat_36de[s].nparts; j++) {
		b = dat_3648[col][j].cel;
		c = dat_3648[col][j].ticks;
		if (--c <= 0) {
			a = dat_3648[col][j].anim;
			b++;
			if (dat_36de[s].cel[a] + dat_36de[s].ncels[a] - 1 < b) {
				if (pose[s][col] > 0)
					a = pose[s][col];
				else
					a = rnd(dat_36de[s].nanims[j]) + dat_36de[s].anim[j];
				dat_3648[col][j].anim = a;
				b = dat_36de[s].cel[a];
			}
			dat_3648[col][j].cel = b;
			c = rnd(dat_36de[s].cels[b].range) + dat_36de[s].cels[b].base;
		}
		dat_3648[col][j].ticks = c;
		buf[n] = dat_36de[s].cels[b].glyph;
		switch (dat_432c[s]) {
		case 0x28:
			if (j == 4) {
				if (hide_part == 1)
					buf[n] = buf[n - 1] + 5;
				else
					buf[n] = 0;
			}
			break;
		case 0x36:
			if (j == 0 && hide_part == 1)
				buf[n] = 0;
			break;
		}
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

/* Put the picture at row, col (grid holds its slot), dx to the side, on the draw list. */
queue_monster(row, col, dx)
int row, col, dx;
{
	int s, h, x0, lim;
	unsigned char buf[12];
	int k, key, f, xx;

	buf[0] = 0;
	if ((s = grid[row][col]) == 0)
		return;
	x0 = 0x48;
	lim = 0xf8;
	if (row == 0)
		step_anim(s, col, buf);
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
	if (dat_36de[s].fixed != 0)
		dx = 0;
	key = dat_36de[s].cels[k].key;
	if (key == 0)
		key = dat_00b0[row][col];
	xx = dat_36de[s].off[row][col][0] + dat_4348[row][col] + dx + f;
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

/* Move the text of win up a line. */
scroll(win)
struct window *win;
{
	int i;

	sub_3118(win);
	for (i = 0; i < win->h - 1; i++)
		movmem(win->cells + (i + 1) * (win->w * 2), win->cells + win->w * 2 * i, win->w * 2);
	clear_lines(win, 0, win->h - 1, win->w - 1, win->h - 1);
	sub_31d1(win);
	sub_2b19(win);
	set_cursor(win, text_margin, win->h - 1);
}

next_line(win)
struct window *win;
{
	if (win->cy >= win->h - 1)
		scroll(win);
	else
		set_cursor(win, text_margin, win->cy + 1);
}

/* Vertical 3-glyph gauge for cur/max, glyphs from base. */
gauge(win, x, y, cur, max, base)
struct window *win;
int x, y, cur, max, base;
{
	unsigned char g[3];
	register int n;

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

/* Draw party member n's panel. */
draw_member(n, gold)
int n, gold;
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
	if (gold == 0) {
		sub_251d(win, party[n].name, 3);
		for (k = strlen(party[n].name); k < 7; k++)
			sub_23e3(win, ' ', 3);
	} else
		print_long(win, party[n].gold, 7, 5);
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

/* Give all of the party's gold to member n. */
pool_gold(n)
int n;
{
	long sum;
	int i;

	sum = 0;
	for (i = 0; i < nparty; i++) {
		sum += party[i].gold;
		party[i].gold = 0;
	}
	party[n].gold = sum;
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

/* Show the npc's name in win. */
npc_title(win)
struct window *win;
{
	int unused1, unused2;

	draw_title();
	sub_3118(win);
	sub_02f0(win, 1);
	set_cursor(win, 0, 0);
	win_putc(win, 0x31, 6);
	win->cx++;
	win_puts(win, npc.name, 14);
	set_cursor(win, 0x13, 0);
	win_putc(win, 0x31, 9);
	sub_31d1(win);
}

load_monster_pic(mon, slot)
int mon, slot;
{
	int i;
	char name[20];

	sub_3640();
	db_io(8, &dat_36de[slot], mon, 0);
	strcpy(name, "MON00.PIC");
	name[3] = mon / 10 + '0';
	name[4] = mon % 10 + '0';
	if ((pic_fd = open(make_path(name, 1), 0)) == -1)
		die(21);
	sub_3664(pic_fd, 0L, dat_36de[slot].buf, slot);
	close(pic_fd);
	for (i = 0; i <= dat_36de[slot].n; i++) {
		dat_432c[slot + i] = mon;
		dat_4322[slot + i] = 1;
	}
}

/* One animation tick: -3 flip, -2 clear the sprite list, -1 queue the
   monsters, 0..11 draw a sprite. */
anim_step()
{
	int r, c;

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
				queue_monster(r, c, 0);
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

/* Let the npc step in from the side (dir 0) or away (1). */
slide_npc(dir)
int dir;
{
	int i, n, dx, left;

	if (dir == 0) {
		get_message(0x7e9, msg_buf);
		sub_09fb(active_window, 1);
		center_text(active_window, msg_buf, 0, 0x12);
	}
	left = rnd(2);
	n = rnd(4);
	for (i = 0; i < 4; i++) {
		if ((rnd(8) == 0 || i == n) && npc_sound > 0)
			play_sound(npc_sound);
		dat_4358 = -2;
		anim_step();
		dx = left == 0 ? 0 - dat_00c4[dir][i] : dat_00c4[dir][i];
		queue_monster(0, 0, dx);
		dat_4358 = 0;
		do
			anim_step();
		while (dat_4358 != -2);
	}
}

/* Wait for a key, keeping the picture moving. */
get_key(n)
int n;
{
	while (sub_2643(n) == 0)
		anim_step();
	return (unsigned char)sub_2724(n);
}

/* Read a line of at most max characters into buf; numeric == 1 takes
   digits only. */
read_line(win, buf, max, color, numeric)
struct window *win;
char *buf;
int max, color, numeric;
{
	int c, n, x, y;

	x = win->cx;
	y = win->cy;
	n = 0;
	buf[0] = 0;
	win_putc(win, 'a', 1);
	sub_280c();
	while ((c = get_key(1)) != 13) {
		set_cursor(win, x, y);
		win_putc(win, ' ', 1);
		set_cursor(win, x, y);
		if (c == 8) {
			if (n > 0) {
				n--;
				buf[n] = 0;
				x--;
				set_cursor(win, x, y);
				win_putc(win, ' ', 1);
				set_cursor(win, x, y);
			} else
				play_sound(0);
		} else if (n >= max)
			play_sound(0);
		else if (numeric == 0 && c >= 0x20 && c <= 0x7f
		    || numeric == 1 && c >= '0' && c <= '9') {
			buf[n] = c;
			n++;
			buf[n] = 0;
			win_putc(win, (unsigned char)c, color);
			x++;
		}
		win_putc(win, 'a', 1);
	}
	set_cursor(win, x, y);
	win_putc(win, ' ', 1);
}

sub_591a()
{
	set_cursor(dat_522a, dat_5228, dat_5226);
	if (dat_522e[dat_522c] >= 16)
		sub_251d(dat_522a, dat_5232[dat_522c], dat_522e[dat_522c] - 15);
	else
		win_puts(dat_522a, dat_5232[dat_522c], dat_522e[dat_522c]);
	dat_522c = (dat_522c + 1) % 2;
}

/* Wait for one of keys or a click in one of rects; returns its number. */
get_choice(keys, rects)
char *keys;
struct rect *rects;
{
	int r, old;

	old = anim_frame;
	if (dat_522c != -1)
		sub_591a();
	sub_280c();
	dat_4fc4 = 0;
	for (;;) {
		while ((r = sub_2643(1)) == 0) {
			r = sub_0bd8(rects);
			if (dat_3596 == 1) {
				dat_4fc4 = 1;
				return r - 1;
			}
			anim_step();
			if (dat_4358 == -2 && dat_522c != -1 && anim_frame == old)
				sub_591a();
		}
		if ((r = sub_3350(keys, (unsigned char)sub_2724(1))) >= 0)
			return r;
	}
}

/* Wait n*10 ticks; Enter or a click cuts it short. */
anim_delay(n)
int n;
{
	sub_280c();
	n *= 10;
	while (n > 0) {
		if (sub_0c42())
			return;
		if (sub_2643(1) && sub_2724(1) == '\r')
			return;
		anim_step();
		n--;
	}
}

/* Wait for Enter or a click, blinking a marker. */
wait_enter()
{
	int blink;

	blink = 3;
	sub_280c();
	do {
		while (sub_2643(1) == 0) {
			if (sub_0c42())
				return;
			anim_step();
			if (dat_4358 == -2) {
				set_cursor(text_win, 0x27, text_bottom);
				if (blink < 2)
					win_putc(text_win, ' ', 1);
				else
					sub_23e3(text_win, 0x7e, 1);
				blink = (blink + 1) % 4;
			}
		}
	} while (sub_2724(1) != 13);
}

sub_5af3(f)
int f;
{
	if (f == 1)
		anim_delay(dat_4fca);
	else {
		wait_enter();
		sub_02f0(text_win, 1);
		text_row = 0;
	}
}

/* One line of event text; control codes:
   ! newline  % anim_delay  # skip 2  & skip  ] clear  @ wait  ~n sound n.
   A line starting with $ is flush left, ^ lines up with the last one. */
print_text(s, f)
unsigned char *s;
int f;
{
	int x, k;

	while ((k = sub_3350("!%#&]@", *s)) >= 0) {
		switch (k) {
		case 0:
			s++;
			text_row++;
			break;
		case 1:
			s++;
			anim_delay(dat_4fca);
			break;
		case 2:
			s++;
			load_monster_pic(*s, 4);
			grid[0][0] = 4;
			pick_frames(4, 0);
			anim_cycle();
			s++;
			break;
		case 3:
			s++;
			grid[0][0] = 0;
			anim_cycle();
			break;
		case 4:
			s++;
			sub_02f0(text_win, 1);
			text_row = 0;
			break;
		case 5:
			s++;
			sub_5af3(0);
			break;
		}
	}
	if (text_row > text_bottom)
		sub_5af3(0);
	x = 20 - (strlen(s) + 1) / 2;
	switch (*s) {
	case '$':
		s++;
		x = 0;
		break;
	case '^':
		s++;
		x = text_col;
		break;
	}
	set_cursor(text_win, x, text_row);
	text_col = x;
	text_row++;
	win_puts(text_win, s, dat_0002);
}

/* Show messages msg, msg+1, ... until one is missing. */
show_text(msg, f)
int msg, f;
{
	char buf[80];

	text_col = 0;
	text_row = 0;
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	text_win = open_window(0, 0x13, 0x28, 5, 0x1e, -1, 0, 1);
	text_bottom = 4;
	do {
		get_message(msg, buf);
		if (msg_missing == 0) {
			print_text(buf, f);
			msg++;
		}
	} while (msg_missing == 0);
	sub_5af3(f);
	close_window(text_win, 0);
	text_win = 0;
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
}

/* Show a line of text for a while. */
notice(str, beep)
char *str;
int beep;
{
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	text_win = open_window(0, 0x13, 0x28, 5, 0x1e, -1, 0, 1);
	center_text(text_win, str, 1, 5);
	if (beep != 0)
		play_sound(0);
	anim_delay(dat_4fca);
	close_window(text_win, 0);
	text_win = 0;
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
}

/* The same for message msg, with the npc's name in it. */
npc_notice(msg, beep)
int msg, beep;
{
	char buf[80];

	get_message(msg, buf);
	str_subst(buf, npc.name, '^');
	notice(buf, beep);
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
menu(win, first, avail, x0, y0, colw, rows, hilite, cancel, sel)
struct window *win;
int first, *avail, x0, y0, colw, rows, hilite, cancel, sel;
{
	int i, n;
	int map[15];
	char text[15][15];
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
			if (dat_0846 == 0 && cancel == 0 && n == sel)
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
	sel = cancel == 1 ? -1 : sel;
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
		i = get_choice(menu_keys, dat_3598);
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

/* Member n's name in the chooser grid, normal colour. */
member_name(win, n)
struct window *win;
int n;
{
	set_cursor(win, n % 2 * 9 + 2, n / 2 + 1);
	sub_251d(win, party[n].name, 3);
}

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
	int px, py, x, y;
	register int i;

	if (nparty < 2)
		return 0;
	win = open_window(0, 0x13, 0x13, 5, 0x19, -4, 0, 0);
	sub_32be(win, 0x20, 3, 0);
	sub_09fb(active_window, 0);
	sub_0a42(active_window, 0);
	get_message(msg, msg_buf);
	prompt(msg_buf, cancel == 1 ? 5 : 0);
	sub_2a63();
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
		c = get_choice(menu_keys, dat_3598);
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

init_slot(n, s)
{
	int a, i;

	party[n].slots[s].range = 0;
	party[n].slots[s].poison = 0;
	for (i = 0; i < 8; i++)
		party[n].slots[s].special[i] = 0;
	party[n].slots[s].hit = 0;
	party[n].slots[s].dmg.n = 2;
	party[n].slots[s].dmg.sides = 2;
	party[n].slots[s].dmg.base = 0;
	party[n].slots[s].ways = 0x20;
	a = party[n].skill[9] / 5;
	i = party[n].skill[0x1d] / 5;
	if (party[n].klass == 13 || party[n].klass == 12) {
		party[n].slots[s].dmg.sides = a / 3 + 2;
		party[n].slots[s].ways |= 0x40;
		party[n].slots[s].special[6] = i + 5;
	} else {
		if (a > 0) {
			party[n].slots[s].dmg.sides = a / 4 + 1;
			party[n].slots[s].ways |= 0x40;
		}
		if (i > 0)
			party[n].slots[s].special[6] = i;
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
					party[n].ac[2] = 0;
					break;
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					party[n].ac[j] = party[n].ac[0];
					break;
				}
				party[n].equip[j] = 0xff;
			}
		}
		party[n].items[k].id = 0;
		party[n].nitems--;
		for (i = k; i < party[n].nitems; i++) {
			party[n].items[i] = party[n].items[i + 1];
			for (j = 0; j < 8; j++)
				if (party[n].equip[j] == i + 1)
					party[n].equip[j] = i;
		}
	} else {
		party[n].nbag--;
		for (i = k; i < party[n].nbag + 10; i++)
			party[n].items[i] = party[n].items[i + 1];
	}
}

/* Use one charge of item k; it is removed when the last is gone. */
use_charge(n, k)
{
	if (party[n].items[k].charges > 0 && --party[n].items[k].charges == 0)
		remove_item(n, k);
}

/* Weight of item k of member n, counting its charges if it is a stack. */
item_weight(k, n)
int k, n;
{
	int q;

	q = 1;
	if (dat_00cc[party[n].items[k].kind] == 1) {
		q = party[n].items[k].charges;
		if (q < 1)
			q = 1;
	}
	return party[n].items[k].weight * q;
}
