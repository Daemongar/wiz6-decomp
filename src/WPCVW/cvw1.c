/* WPCVW, first part: the character sheet, the item lists and spell casting.
   The overlay shows a party member and lets the player manage them. */
/* udata: 0x552a */
#include "wiz.h"
#include "cvw.h"

extern int mouse_click, puff_tick, anim_frame, msg_missing, event_color;



extern int label_next;			/* the label that blinks in the spell menu: */
extern struct window *label_win;	/* which of the two is next, -1 = none */
extern int label_x, label_y, label_color[];
extern char label_text[][24];

ovmain()
{
	label_next = -1;
	if (game_state == 0x11)
		view_member(cur_member);
	if (game_state == 0x16)
		level_check();
	return 0;
}

/* Redraw menu item i (normal colour) in a rows-high column layout. */
draw_menu_item(win, i, colw, rows, x0, y0, str)
struct window *win;
int i, colw, rows, x0, y0;
char *str;
{
	set_cursor(win, i / rows * colw + x0, i % rows + y0);
	puts_font(win, str, 3);
}

/* Menu of messages first.. in columns of `rows` lines; avail[i] is 1 if line i is
   offered, -1 ends the list. Returns the index chosen. */
menu(win, first, avail, x0, y0, colw, rows, hilite, sel)
struct window *win;
int first, *avail, x0, y0, colw, rows, hilite, sel;
{
	int i, n;
	int map[15];
	char text[15][25];
	int cx, cy;

	n = 0;
	i = 0;
	while (avail[i] != -1) {
		if (avail[i] == 1) {
			cx = n / rows * colw + x0;
			cy = n % rows + y0;
			set_cursor(win, cx, cy);
			get_message(first + i, text[n]);
			if (mouse_on == 0 && sel == n)
				win_puts(win, text[n], 0 - hilite);
			else
				puts_font(win, text[n], 3);
			map[n] = i;
			set_rect(n, win->x + cx, win->y + cy,
			    strlen(text[n]) + win->x + cx - 1, win->y + cy);
			n++;
		}
		i++;
	}
	set_rect(n, 0xff, 0, 0, 0);
	do {
		if (mouse_on == 0) {
			set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
			win_puts(win, text[sel], 0 - hilite);
		}
		i = get_choice(menu_keys, click_rects);
		if (by_mouse == 1) {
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
		putc_font(win, g[n], 1);
	}
}

/* Draw party member n's panel. */
draw_member(win, n)
struct window *win;
int n;
{
	int status, x, y;
	char unused[80];
	int pic;
	register int k, m;

	x = n % 2 * 9 + 2;
	y = n / 2 * 4 + 2;
	set_cursor(win, x, y);
	puts_font(win, party[n].name, 3);
	for (k = strlen(party[n].name); k < 7; k++)
		putc_font(win, ' ', 3);
	pic = face_slot[n] * 9 + 0x48;
	for (k = 0; k < 3; k++) {
		set_cursor(win, x, y + k + 1);
		for (m = 0; m < 3; m++)
			putc_font(win, (unsigned char)(k * 3 + pic + m), 2);
	}
	status = status_icon[party[n].status];
	status = status == 0 && party[n].cond[2] > 0 ? 1 : status;
	status = status < 2 && party[n].cond[3] > 0 ? 2 : status;
	set_cursor(win, x + 3, y + 3);
	putc_font(win, (unsigned char)(status + 0x25), 1);
	status = -1;
	for (k = 0; k < 10; k++)
		if (party[n].cond[k] > 0 && cond_icon[k] > status)
			status = cond_icon[k];
	if (status != -1)
		putc_font(win, (unsigned char)(status + 0x25), 1);
	else
		putc_font(win, ' ', 3);
	set_cursor(win, x + 3, y + 2);
	for (k = 0; k < 2; k++)
		putc_font(win, (unsigned char)(party[n].klass * 2 + k + 0x3a), 1);
	set_cursor(win, x + 3, y + 1);
	for (k = 0; k < 2; k++) {
		if (party[n].equip[k] != 0xff &&
		    party[n].items[party[n].equip[k]].id > 0)
			putc_font(win, (unsigned char)(party[n].items[party[n].equip[k]].glyph + 1), 4);
		else
			putc_font(win, (unsigned char)(k + 0x25), 4);
	}
	gauge(win, x + 5, y + 1, party[n].hp, party[n].maxhp, 0x56);
	gauge(win, x + 6, y + 1, party[n].sp, party[n].maxsp, 0x63);
}

/* Lines between the parts of the sheet. */
sheet_frame(win)
struct window *win;
{
	int i;

	set_cell(win, 0, 0, 1);
	set_cell(win, 0x27, 0, 3);
	set_cell(win, 0, 0x13, 6);
	set_cell(win, 0x27, 0x13, 8);
	for (i = 1; i < 0x27; i++) {
		set_cell(win, i, 0, 2);
		set_cell(win, i, 0x13, 7);
	}
	for (i = 1; i < 0x13; i++) {
		set_cell(win, 0, i, 4);
		set_cell(win, 0x27, i, 5);
	}
	set_cell(win, 0, 4, 9);
	set_cell(win, 0, 0xd, 9);
	set_cell(win, 0, 0xf, 9);
	set_cell(win, 0, 0x11, 9);
	set_cell(win, 0x27, 4, 0xa);
	set_cell(win, 2, 0x13, 0xb);
	set_cell(win, 0xa, 0x13, 0xb);
	set_cell(win, 0xc, 0x13, 0xb);
	set_cell(win, 0x14, 0x13, 0xb);
	set_cell(win, 0x27, 8, 0xa);
	set_cell(win, 0x25, 0x13, 0xb);
	for (i = 1; i < 0x27; i++)
		set_cell(win, i, 4, 0xc);
	for (i = 0x15; i < 0x27; i++)
		set_cell(win, i, 8, 0xc);
	set_cell(win, 0x14, 4, 0xe);
	for (i = 5; i < 0x13; i++)
		set_cell(win, 0x14, i, 0xd);
	for (i = 8; i < 0x13; i++)
		set_cell(win, 0x25, i, 0xd);
	set_cell(win, 0x14, 8, 0x21);
	set_cell(win, 0x14, 0xd, 0xf);
	set_cell(win, 0x14, 0xf, 0xf);
	set_cell(win, 0x14, 0x11, 0xf);
	set_cell(win, 0x25, 8, 0xe);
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

glyph_at(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	putc_font(win, c, 2);
}

glyph4_at(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	putc_font(win, c, 4);
}

/* Effects of the load party member n carries. */
struct enc
burden(n)
int n;
{
	struct enc e;
	long v;

	e.ac = 0;
	e.hit1 = 0;
	e.hit2 = 0;
	e.swings = party[n].swings;
	e.attacks = party[n].attacks;
	e.sp = 0;
	e.regen = 9;
	v = (long)party[n].load * 100 / party[n].maxload;
	if (v <= 50)
		;
	else if (v <= 66) {
		e.hit1 = 5;
		e.hit2 = 10;
		if (e.swings > 3)
			e.swings = 3;
		if (e.attacks > 3)
			e.attacks = 3;
	} else if (v <= 75) {
		e.ac = 1;
		e.hit1 = 10;
		e.hit2 = 20;
		if (e.swings > 2)
			e.swings = 2;
		if (e.attacks > 2)
			e.attacks = 2;
		e.sp = party[n].maxsp / 100;
		e.regen = -7;
	} else if (v <= 90) {
		e.ac = 2;
		e.hit1 = 20;
		e.hit2 = 40;
		e.swings = 1;
		e.attacks = 1;
		e.sp = party[n].maxsp / 50;
		e.regen = -5;
	} else {
		e.ac = 4;
		e.hit1 = 40;
		e.hit2 = 80;
		e.swings = 1;
		e.attacks = 1;
		e.sp = party[n].maxsp / 25;
		e.regen = -4;
	}
	return e;
}

/* Weight of item k of member n, counting its charges if it is a stack. */
item_weight(k, n)
int k, n;
{
	int q;

	q = 1;
	if (has_charges[party[n].items[k].kind] == 1) {
		q = party[n].items[k].charges;
		if (q < 1)
			q = 1;
	}
	return party[n].items[k].weight * q;
}

sum_load(n)
int n;
{
	int i;

	party[n].load = 0;
	for (i = 0; i < party[n].nitems; i++)
		party[n].load += item_weight(i, n);
	for (i = 0; i < party[n].nbag; i++)
		party[n].load += item_weight(i + 10, n);
}

/* The six pools, cur/max. */
show_pools(win, n)
struct window *win;
int n;
{
	int i;

	for (i = 0; i < 6; i++) {
		set_cursor(win, i < 3 ? 3 : 0xd, i % 3 * 2 + 0xe);
		print_int(win, party[n].mana[i].cur, 3, school_colors[i]);
		win_putc(win, '/', 9);
		print_int(win, party[n].mana[i].max, 3, school_colors[i]);
	}
}

/* Left half and top of the sheet. */
draw_sheet(win, n)
struct window *win;
int n;
{
	int status, v;
	char buf[80];
	int pic, unused;
	struct enc e;
	register int i, j;

	pic = face_slot[n] * 9 + 0x48;
	for (i = 0; i < 3; i++) {
		set_cursor(win, 1, i + 1);
		for (j = 0; j < 3; j++)
			putc_font(win, (unsigned char)(i * 3 + pic + j), 2);
	}
	puts_at(win, 4, 1, party[n].name, 5);
	set_cursor(win, 0xd, 1);
	get_message(party[n].sex + 0x8c, buf);
	win_putc(win, (unsigned char)buf[0], 1);
	win_putc(win, '-', 1);
	msg_puts(party[n].race + 0x64, win, 1);
	set_cursor(win, 4, 2);
	win_putc(win, 0x1e, 5);
	print_int(win, (int)(party[n].age / 365), 3, 0xe);
	win->cx++;
	if (get_bit(party[n].endings, 0) == 1 || get_bit(party[n].endings, 1) == 1 ||
	    get_bit(party[n].endings, 2) == 1)
		win_putc(win, '\n', 5);
	msg_at(party[n].klass + 0x78, win, 0xd, 2, 1);
	set_cursor(win, 4, 3);
	win_putc(win, 0x1f, 5);
	print_int(win, party[n].lives, 3, 0xc);
	msg_at(0xc8, win, 0xd, 3, 8);
	win->cx++;
	print_int(win, party[n].level, 3, 9);
	msg_at(0xc9, win, 0x19, 1, 0xb);
	get_message(party[n].klass * 10 + party[n].title + 0x320, msg_buf);
	set_cursor(win, 0x27 - strlen(msg_buf), 1);
	win_puts(win, msg_buf, 3);
	msg_at(0xca, win, 0x19, 2, 0xe);
	win->cx++;
	print_long(win, party[n].exp, 10, 6);
	msg_at(0xcb, win, 0x19, 3, 0xe);
	win->cx++;
	print_long(win, party[n].kills, 10, 6);
	for (i = 0; i < 8; i++) {
		msg_at(i + 0xcc, win, 1, i + 5, 5);
		win->cx++;
		print_int(win, party[n].stats[i], 2, 1);
	}
	msg_at(0xd4, win, 0xa, 5, 4);
	win->cx++;
	print_int(win, party[n].hp, 4, 6);
	win_putc(win, '/', 8);
	set_cursor(win, 0xe, 6);
	print_int(win, party[n].maxhp, 4, 6);
	msg_at(0xd5, win, 0xa, 8, 4);
	win->cx += 2;
	v = party[n].sp * 100 / party[n].maxsp;
	if (v < 1 && party[n].sp > 0)
		v = 1;
	print_int(win, v, 3, 6);
	win_putc(win, '%', 4);
	msg_at(0xd6, win, 0xa, 9, 4);
	win->cx++;
	v = win->cx;
	status = status_icon[party[n].status];
	status = status == 0 && party[n].cond[2] > 0 ? 1 : status;
	status = status < 2 && party[n].cond[3] > 0 ? 2 : status;
	if (status != 0)
		putc_font(win, (unsigned char)(status + 0x2f), 1);
	if (party[n].cond[9] > 0)
		putc_font(win, (unsigned char)(cond_icon[9] + 0x2f), 1);
	if (party[n].cond[4] > 0)
		putc_font(win, (unsigned char)(cond_icon[4] + 0x2f), 1);
	if (party[n].cond[5] > 0 || party[n].cond[6] > 0 || party[n].cond[8] > 0)
		putc_font(win, (unsigned char)(cond_icon[5] + 0x2f), 1);
	if (win->cx == v)
		putc_font(win, (unsigned char)(status_icon[0] + 0x2f), 1);
	msg_at(0xd7, win, 0xa, 0xb, 0xd);
	win->cx++;
	print_long(win, party[n].gold, 7, 5);
	sum_load(n);
	e = burden(n);
	party[n].tiring = e.sp;
	v = e.regen;
	msg_at(0xd8, win, 0xa, 0xc, v == 9 ? 8 : v);
	print_int(win, party[n].load / 10, 3, v);
	win_putc(win, '/', v == 9 ? 8 : v);
	print_int(win, party[n].maxload / 10, 3, v);
	glyph_at(win, 1, 0xe, 0x23);
	glyph_at(win, 1, 0x10, 0x24);
	glyph_at(win, 1, 0x12, 0x25);
	glyph_at(win, 0xb, 0xe, 0x26);
	glyph_at(win, 0xb, 0x10, 0x27);
	glyph_at(win, 0xb, 0x12, 0x28);
	show_pools(win, n);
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

/* Take item k of the first list away from member n. */
remove_item(n, k)
int n, k;
{
	int i, j;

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
		strcpy(list_names[i], list_names[i + 1]);
		item_color[i] = item_color[i + 1];
		for (j = 0; j < 8; j++)
			if (party[n].equip[j] == i + 1)
				party[n].equip[j] = i;
	}
}

/* The same for item k of the second list. */
drop_bagged(n, k)
int n, k;
{
	int i, unused, j;

	party[n].nbag--;
	for (i = k; i < party[n].nbag; i++) {
		j = i + 10;
		party[n].items[j] = party[n].items[j + 1];
		strcpy(bag_names[i], bag_names[i + 1]);
	}
}

/* Use one charge of item k; it is removed when the last is gone. */
use_charge(n, k)
{
	if (party[n].items[k].charges > 0 && --party[n].items[k].charges == 0)
		remove_item(n, k);
}

/* Put frame glyph c in the window's cell (x, y). */
set_cell(win, x, y, c)
struct window *win;
int x, y;
char c;
{
	win->cells[(win->w * y + x) * 2] = c;
}

/* Ask for an item of member n: of the first list, or if `bag` is set the second.
   Returns its place in the list, -1 = none. */
pick_item(win, win2, msg, n, bag)
struct window *win, *win2;
int msg, n, bag;
{
	int i, u1, c, sel;
	char buf[80], none[10];
	int px, py;
	struct itemrec unused;
	int cnt;

	if (bag == 0) {
		show_items(win, n);
		cnt = party[n].nitems;
	} else
		cnt = party[n].nbag;
	win_fill(win2, 0x20, 3, 0);
	win_draw(win2);
	get_message(msg, buf);
	get_message(0x191, none);
	set_cursor(win2, 2, 1);
	puts_font(win2, buf, 3);
	win2->cx++;
	px = win2->cx;
	py = win2->cy;
	if (mouse_on == 1)
		puts_font(win2, none, 3);
	else
		win_puts(win2, none, -5);
	sel = -1;
	for (i = 0; i < cnt; i++)
		if (bag == 0)
			set_rect(i, win->x + 0x16, win->y + i + 9, win->x + 0x25, win->y + i + 9);
		else
			set_rect(i, win->x + 2, win->y + i + 3, win->x + 0x11, win->y + i + 3);
	set_rect(cnt, win2->x + px, win2->y + py,
	    strlen(none) + win2->x + px - 1, win2->y + py);
	set_rect(cnt + 1, 0xff, 0, 0, 0);
	do {
		if (mouse_on == 0) {
			if (sel == -1) {
				set_cursor(win2, px, py);
				win_puts(win2, none, -5);
			} else if (bag == 0) {
				set_cursor(win, 0x16, sel + 9);
				win_puts(win, list_names[sel], -5);
			} else {
				set_cursor(win, 2, sel + 3);
				win_puts(win, bag_names[sel], -5);
			}
		}
		c = get_choice(menu_keys, click_rects);
		if (by_mouse == 1) {
			sel = c < cnt ? c : -1;
			c = 5;
		} else
			switch (c) {
			case 2:
				if (sel == -1) {
					set_cursor(win2, px, py);
					puts_font(win2, none, 3);
					sel = 0;
				} else {
					show_name(win, sel, item_color[sel], bag);
					if (sel - 1 >= 0)
						sel--;
					else
						sel = -1;
				}
				break;
			case 4:
				if (sel == -1) {
					set_cursor(win2, px, py);
					puts_font(win2, none, 3);
					sel = 0;
				} else {
					show_name(win, sel, item_color[sel], bag);
					if (sel + 1 < cnt)
						sel++;
					else
						sel = -1;
				}
				break;
			}
	} while (c != 5);
	if (bag == 0)
		show_items(win, n);
	return sel;
}

/* The swag bag (the second item list): move items to and from it or drop them. */
bag_menu(win, win2, n)
struct window *win, *win2;
int n;
{
	int i;
	struct window *bag;
	int c, flags[10], j, k, loaded;
	struct itemrec rec;

	loaded = 0;
	bag = open_window(0x14, 4, 0x14, 0x10, 0x19, -1, 0, 0);
	while (1) {
		win_fill(bag, 0, 1, 0);
		set_cell(bag, 0, 0, 0xe);
		set_cell(bag, 0x13, 0, 0xa);
		set_cell(bag, 0, 0xf, 0xb);
		set_cell(bag, 0x13, 0xf, 8);
		for (i = 1; i < 0x13; i++) {
			set_cell(bag, i, 0, 0xc);
			set_cell(bag, i, 2, 0xc);
			set_cell(bag, i, 0xf, 7);
		}
		for (i = 1; i < 0xf; i++) {
			set_cell(bag, 0, i, 0xd);
			set_cell(bag, 0x13, i, 5);
		}
		set_cell(bag, 0, 2, 0x21);
		set_cell(bag, 0, 9, 0xf);
		set_cell(bag, 0, 0xb, 0xf);
		set_cell(bag, 0, 0xd, 0xf);
		set_cell(bag, 0x13, 2, 0xa);
		set_cell(bag, 0x11, 2, 0xe);
		set_cell(bag, 0x11, 0xf, 0xb);
		for (i = 3; i < 0xf; i++)
			set_cell(bag, 0x11, i, 0xd);
		win_hide(bag);
		set_cursor(bag, 1, 1);
		print_message(0x2ee, bag, 0x12);
		glyph4_at(bag, 2, 1, 'd');
		glyph4_at(bag, 0x11, 1, 'd');
		for (i = 0; i < party[n].nbag; i++) {
			j = i + 10;
			if (loaded == 0) {
				db_io(1, &rec, party[n].items[j].id, 0);
				strcpy(bag_names[i], rec.name);
			}
			set_cursor(bag, 2, i + 3);
			win_puts(bag, bag_names[i], 9);
			pad_to(bag, 0xe, 0);
			if (has_charges[party[n].items[j].kind] == 1) {
				set_cursor(bag, 0xe, i + 3);
				print_int(bag, party[n].items[j].charges, 3, 1);
			} else
				pad_to(bag, 0x11, 0);
			set_cursor(bag, 0x12, i + 3);
			putc_font(bag, (unsigned char)(party[n].items[j].glyph + 1), 4);
		}
		if (party[n].nbag < 12)
			clear_lines(bag, 1, party[n].nbag + 3, 0x10, 0xe);
		for (i = party[n].nbag; i < 12; i++) {
			set_cursor(bag, 0x12, i + 3);
			putc_font(bag, ' ', 3);
		}
		loaded = 1;
		win_show(bag);
		win_fill(win2, 0x20, 3, 0);
		win_draw(bag);
		win_draw(win2);
		for (i = 0; i <= 3; i++)
			flags[i] = 1;
		if (party[n].nbag >= 12 || party[n].nitems == 0)
			flags[0] = 0;
		if (party[n].nbag == 0 || party[n].nitems >= 10)
			flags[1] = 0;
		if (party[n].nbag == 0)
			flags[2] = 0;
		flags[4] = -1;
		win_fill(win2, 0x20, 3, 0);
		win_draw(win2);
		c = menu(win2, 0x2ef, flags, 2, 1, 8, 2, 5, menu_pos(flags, 3));
		switch (c) {
		case 0:
			win_hide(bag);
			win_fill(win2, 0x20, 3, 0);
			redraw_all();
			if ((cur_item = pick_item(win, win2, 0x2f8, n, 0)) != -1) {
				if (party[n].items[cur_item].flags & 1)
					play_sound(0);
				else {
					j = party[n].nbag + 10;
					party[n].items[j] = party[n].items[cur_item];
					strcpy(bag_names[party[n].nbag], list_names[cur_item]);
					party[n].nbag++;
					remove_item(n, cur_item);
					win_hide(win);
					show_items(win, n);
					win_show(win);
				}
			}
			win_show(bag);
			break;
		case 1:
			if ((k = pick_item(bag, win2, 0x2f9, n, 1)) != -1) {
				j = k + 10;
				party[n].items[party[n].nitems] = party[n].items[j];
				strcpy(list_names[party[n].nitems], bag_names[k]);
				party[n].nitems++;
				drop_bagged(n, k);
				show_items(win, n);
			}
			break;
		case 2:
			if ((k = pick_item(bag, win2, 0x2fa, n, 1)) != -1) {
				j = k + 10;
				if (party[n].items[j].flags & 0x40)
					play_sound(0);
				else
					drop_bagged(n, k);
			}
			break;
		case 3:
			win_fill(win2, 0x20, 3, 0);
			close_window(bag, 1);
			return;
		}
	}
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

/* Redraw member n of the party panel and show it for a moment. */
flash_member(win, n)
struct window *win;
int n;
{
	win_show(win);
	draw_member(win, n);
	delay(4);
	win_hide(win);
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

cast_effect(caster, spell, power, target, win, win2)
int caster, spell, power, target;
struct window *win, *win2;
{
	int a, b;

	switch (spell) {
	case 0x35:
		effects[DETECT].time += power * 50;
		effects[DETECT].power = adjust(power * 5 + 0x46, effects[DETECT].power, 0);
		break;
	case 0x44:
		effects[ARMORPLATE].time += power * 35;
		effects[ARMORPLATE].power = adjust((power - 1) / 2 + 1, effects[ARMORPLATE].power, 0);
		break;
	case 0x29:
		effects[BLADE].time += power * 50;
		effects[BLADE].power = adjust((power - 1) / 2 + 1, effects[BLADE].power, 0);
		break;
	case 0x1e:
		effects[LEVITATE].time += power * 5;
		break;
	case 0x26:
		effects[DIRECTION].time += 100 * power;
		break;
	case 0x46:
		effects[SCREEN].time += power * 50;
		effects[SCREEN].power = adjust(power * 5, effects[SCREEN].power, 0);
		break;
	case 0xa:
		a = roll(mkdice(power * 2, 8, power));
		party[target].sp += a;
		if (party[target].sp > party[target].maxsp)
			party[target].sp = party[target].maxsp;
		flash_member(party_win, target);
		break;
	case 0xf:
		a = party[target].cond[3] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[3] = a;
		flash_member(party_win, target);
		break;
	case 0x1a:
		a = party[target].poison - power;
		if (a <= 0) {
			a = 0;
			party[target].cond[5] = 0;
		}
		party[target].poison = a;
		a = party[target].cond[5] - power * 5;
		if (a <= 0) {
			a = 0;
			party[target].poison = 0;
		}
		party[target].cond[5] = a;
		flash_member(party_win, target);
		break;
	case 0x2e:
		if (party[target].status == 2 && power * 3 > 0x15 - party[target].stats[3]) {
			party[target].stats[3]--;
			if (rnd(0x15) > party[target].stats[3]) {
				party[target].status = 3;
				party[target].hp = 0;
				party[target].sp = 0;
			} else
				party[target].status = 0;
			flash_member(party_win, target);
		}
		break;
	case 0x39:
		a = party[target].cond[7] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[7] = a;
		flash_member(party_win, target);
		break;
	case 0x33:
		for (b = 1; b <= 9; b++)
			if (b == 1 || b == 2 || b == 4 || b == 8 || b == 9) {
				a = party[target].cond[b] - power * 2;
				if (a < 0)
					a = 0;
				party[target].cond[b] = a;
			}
		flash_member(party_win, target);
		break;
	case 0x40:
		a = roll(mkdice(power, 7, power));
		party[target].hp += a;
		if (party[target].hp > party[target].maxhp)
			party[target].hp = party[target].maxhp;
		flash_member(party_win, target);
		break;
	case 0x4d:
		if (party[target].status == 3 && power * 3 > 0x12 - party[target].stats[3]) {
			party[target].stats[3]--;
			party[target].status = 0;
			party[target].hp = 1;
			party[target].sp = party[target].maxsp / 10;
			party[target].lives++;
			flash_member(party_win, target);
		}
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
			party[caster].mana[a].cur += b;
			if (party[caster].mana[a].cur > party[caster].mana[a].max)
				party[caster].mana[a].cur = party[caster].mana[a].max;
		}
		break;
	case 0x36:	/* identify */
		if (party[caster].nitems > 0) {
			redraw_all();
			if ((cur_item = pick_item(win, win2, 0x1e1, caster, 0)) != -1)
				item_info(win2, caster, cur_item, power);
		}
		break;
	case 0x49:	/* remove curse */
		for (a = 0; a < party[target].nitems; a++)
			if (party[target].items[a].flags & 2)
				remove_item(target, a);
		break;
	}
}

put_char(win, x, y, c)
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
		glyph_at(win2, 1, 0xc, 0x22);
	else
		glyph_at(win, n / 3 * 10 + 1, n % 3 * 2 + 0xe, n + 0x23);
}

/* A vertical bar of glyphs down the window's left edge. */
draw_bar(win, show)
struct window *win;
int show;
{
	register int i;

	win_fill(win, 0x20, 3, 0);
	win_hide(win);
	glyph_at(win, 0, 0, 0x45);
	for (i = 1; i < 6; i++)
		glyph_at(win, 0, i, 0x47);
	glyph_at(win, 0, 6, 0x46);
	win_show(win);
	if (show)
		win_draw(win);
}

/* The frame of the portrait and stat window. */
stat_frame(win)
struct window *win;
{
	register int i;

	win_hide(win);
	win_fill(win, 0, 1, 0);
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
	glyph_at(win, 1, 12, 34);
	for (i = 0; i < 6; i++)
		put_char(win, i + 3, 12, i + 0x18);
	set_cursor(win, 1, 14);
	print_message(3957, win, 18);
	set_cursor(win, 10, 14);
	for (i = 0; i < 10; i++)
		putc_font(win, ' ', 3);
	set_cursor(win, 1, 15);
	for (i = 0; i < 4; i++)
		putc_font(win, ' ', 3);
	set_cursor(win, 10, 15);
	for (i = 0; i < 10; i++)
		putc_font(win, ' ', 3);
	win_show(win);
	win_draw(win);
}

/* List the spells of a school that member n knows; returns the count. */
known_spells(n, school, out)
int n, school, *out;
{
	int cnt;
	register int i;

	cnt = 0;
	for (i = 0; i < 0x52; i++)
		if (spells[i].school == school && get_bit(party[n].spells, i) == 1) {
			out[cnt] = i;
			cnt++;
		}
	return cnt;
}

/* The spells around list[pos]; the middle line is marked if `active` is 1. */
draw_spell_list(win, unused, school, pos, active, cnt, list)
struct window *win;
int unused, school, pos, active, cnt, *list;
{
	register int i;

	draw_bar(win, 0);
	win_hide(win);
	for (i = -3; i <= 3; i++) {
		if (pos + i >= 0 && pos + i < cnt) {
			set_cursor(win, 1, i + 3);
			print_message(list[pos + i] + 0xfa0, win,
			    active == 1 && i == 0 ? school_colors[school] : 0x12);
			if (active == 1 && i == 0)
				while (win->cx < 0x12)
					win_putc(win, ' ', school_colors[school]);
		}
	}
	win_show(win);
	win_draw(win);
}

/* Choose a spell of member n and, if `cast` is set, its power and target.
   Returns power * 256 + spell, -1 = none. */
choose_spell(win, win2, n, cast)
struct window *win, *win2;
int n, cast;
{
	struct window *info, *names;
	int c, u1, cnt, list[20];
	int spell, power, maxpow, pos, back, u2, school, cost, u3, u4, redraw;
	int x, y;

	info = open_window(0x14, 4, 0x14, 0x10, 0x16, -1, 0, 0);
	names = open_window(0x15, 7, 0x13, 8, 0x17, -1, 0, 0);
	win_fill(names, 0x20, 3, 0);
	stat_frame(info, n);
	draw_bar(names, 1);
	win_draw(win2);
	school = 0;
	for (c = 0; c < 6; c++) {
		x = c / 3 * 10 + 1;
		y = c % 3 * 2 + 0xe;
		set_rect(c, win->x + x, win->y + y, win->x + x, win->y + y);
	}
	set_rect(6, info->x + 1, info->y + 0xc, info->x + 1, info->y + 0xc);
	do {
		set_rect(7, 0xff, 0, 0, 0);
		redraw = 1;
		do {
			if (redraw == 1) {
				label_next = 1;
				if (school == -1) {
					label_win = info;
					label_x = 1;
					label_y = 0xc;
					clear_lines(info, 0xb, 0xc, 0x12, 0xc);
					set_cursor(info, 0xb, 0xc);
					print_message(0xf74, info, 9);
					clear_lines(info, 6, 0xe, 8, 0xe);
					cnt = -1;
					draw_bar(names, 1);
				} else {
					label_win = win;
					label_x = school / 3 * 10 + 1;
					label_y = school % 3 * 2 + 0xe;
					clear_lines(info, 0xb, 0xc, 0x12, 0xc);
					set_cursor(info, 0xb, 0xc);
					print_message(school + 0xf6e, info, school_colors[school]);
					clear_lines(info, 6, 0xe, 8, 0xe);
					cnt = known_spells(n, school, list);
					draw_spell_list(names, n, school, 0, 0, cnt, list);
				}
				label_text[1][0] = 'c';
				label_text[1][1] = 0;
				label_color[1] = 5;
				label_text[0][0] = school + 0x23;
				label_text[0][1] = 0;
				label_color[0] = 0x11;
				redraw = 0;
			}
			c = get_choice(menu_keys, click_rects);
			if (by_mouse == 1) {
				if (c == school)
					c = 5;
				else {
					pool_mark(win, info, school);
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
						pool_mark(win, info, school);
						school = 4;
						redraw = 1;
					} else if (school - 3 >= 0) {
						pool_mark(win, info, school);
						school -= 3;
						redraw = 1;
					}
					break;
				case 2:
					if (school != -1 && school % 3 > 0) {
						pool_mark(win, info, school);
						school--;
						redraw = 1;
					}
					break;
				case 3:
					if (school != -1) {
						pool_mark(win, info, school);
						redraw = 1;
						if (school + 3 < 6)
							school = school + 3;
						else
							school = -1;
					}
					break;
				case 4:
					if (school != -1 && school % 3 + 1 < 3) {
						pool_mark(win, info, school);
						school++;
						redraw = 1;
					}
					break;
				}
		} while (c != 5 || cnt == 0);
		if (school == -1) {
			label_next = -1;
			close_window(info, 0);
			close_window(names, 0);
			return -1;
		}
		pool_mark(win, info, school);
		pos = 0;
		back = 0;
		label_win = names;
		label_x = 1;
		label_y = 3;
		strcpy(label_text[0], "               ");
		label_color[0] = 0;
		set_rect(7, names->x, names->y, names->x, names->y);
		set_rect(8, names->x, names->y + 6, names->x, names->y + 6);
		set_rect(9, names->x + 1, names->y + 3, names->x + 0x12, names->y + 3);
		set_rect(10, 0xff, 0, 0, 0);
		do {
			label_next = 1;
			get_message(list[pos] + 0xfa0, label_text[1]);
			label_color[1] = school_colors[school];
			draw_spell_list(names, n, school, pos, 1, cnt, list);
			cost = spells[list[pos]].cost;
			set_cursor(info, 6, 0xe);
			if (party[n].mana[school].cur < cost)
				win_puts(info, "***", school_colors[school]);
			else
				print_int(info, cost, 3, school_colors[school]);
			c = get_choice(menu_keys, click_rects);
			if (by_mouse == 1)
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
					label_next = -1;
					close_window(info, 0);
					close_window(names, 0);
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
	if (cast == 0) {
		label_next = -1;
		close_window(info, 0);
		close_window(names, 0);
		return spell;
	}
	draw_bar(names, 0);
	win_hide(names);
	set_cursor(names, 1, 3);
	print_message(spell + 0xfa0, names, 0x12);
	win_show(names);
	win_draw(names);
	power = 1;
	maxpow = party[n].level - spells[spell].lvl + 1;
	maxpow = maxpow < 1 ? 1 : maxpow > 6 ? 6 : maxpow;
	for (c = 0; c < maxpow; c++)
		set_rect(c, info->x + c + 3, info->y + 0xc, info->x + c + 3, info->y + 0xc);
	set_rect(maxpow, info->x + 1, info->y + 0xc, info->x + 1, info->y + 0xc);
	set_rect(maxpow + 1, 0xff, 0, 0, 0);
	redraw = 1;
	label_win = info;
	do {
		cost = spells[spell].cost * power;
		if (redraw == 1) {
			label_next = 1;
			redraw = 0;
			if (power == 0) {
				label_x = 1;
				label_y = 0xc;
				label_text[1][0] = 'c';
				label_text[1][1] = 0;
				label_color[1] = 5;
				label_text[0][0] = 0x22;
				label_text[0][1] = 0;
				label_color[0] = 0x11;
				clear_lines(info, 0xb, 0xc, 0x12, 0xc);
				set_cursor(info, 0xb, 0xc);
				print_message(0xf74, info, 9);
				clear_lines(info, 6, 0xe, 8, 0xe);
			} else {
				label_x = power + 2;
				label_y = 0xc;
				label_text[1][0] = power + 0x17;
				label_text[1][1] = 0;
				label_color[1] = 7;
				label_text[0][0] = 0x20;
				label_text[0][1] = 0;
				label_color[0] = 0;
				set_cursor(info, 6, 0xe);
				if (party[n].mana[school].cur < cost)
					win_puts(info, "***", school_colors[school]);
				else
					print_int(info, cost, 3, school_colors[school]);
			}
		}
		c = get_choice(menu_keys, click_rects);
		if (by_mouse == 1) {
			if (c + 1 == power)
				c = 5;
			else {
				set_cursor(info, power + 2, 0xc);
				win_putc(info, (unsigned char)(power + 0x17), 5);
				power = c < maxpow ? c + 1 : 0;
				c = power == 0 ? 5 : 0;
			}
			redraw = 1;
		} else
			switch (c) {
			case 1:
				if (power > 0) {
					set_cursor(info, power + 2, 0xc);
					win_putc(info, (unsigned char)(power + 0x17), 5);
					power--;
					redraw = 1;
				}
				break;
			case 3:
				if (power == 0) {
					pool_mark(win, info, -1);
					clear_lines(info, 0xb, 0xc, 0x12, 0xc);
					set_cursor(info, 0xb, 0xc);
					print_message(school + 0xf6e, info, school_colors[school]);
					power = 1;
					redraw = 1;
				} else if (power < maxpow) {
					set_cursor(info, power + 2, 0xc);
					win_putc(info, (unsigned char)(power + 0x17), 5);
					power++;
					redraw = 1;
				}
				break;
			}
	} while (c != 5 || party[n].mana[school].cur < cost);
	label_next = -1;
	close_window(info, 0);
	close_window(names, 0);
	if (power == 0)
		return -1;
	if (spells[spell].target == 1) {
		if ((spell_target = choose_member(win, win2, 0x1f6, -1)) == -1)
			return -1;
	}
	return (power << 8) + spell;
}

/* Member n picks a new spell of caster kind `kind` (see picks in struct pc). */
learn_spell(win, win2, n, kind)
struct window *win, *win2;
int n, kind;
{
	int i, cnt, spell, lvl, mask, skill;
	char saved[16];
	int pools[6];

	switch (kind) {
	case 0:
		mask = 8;
		skill = 0x1c;
		break;
	case 1:
		mask = 4;
		skill = 0x1a;
		break;
	case 3:
		mask = 2;
		skill = 0x1b;
		break;
	case 2:
		mask = 1;
		skill = 0x19;
		break;
	}
	movmem(party[n].spells, saved, 12);
	setmem(party[n].spells, 12, 0);
	lvl = party[n].skill[skill] / 18 + 1;
	if (party[n].skill[skill] >= 98)
		lvl = 7;
	cnt = 0;
	for (i = 0; i < 0x52; i++)
		if ((mask & spells[i].casters) && spells[i].lvl <= lvl &&
		    get_bit(saved, i) == 0) {
			set_bit(party[n].spells, i, 1);
			cnt++;
		}
	if (cnt == 0) {
		party[n].picks[kind] = 0;
		movmem(saved, party[n].spells, 12);
		return;
	}
	win_fill(win2, 0x20, 3, 0);
	win_draw(win2);
	get_message(0x2be, msg_buf);
	get_message(party[n].klass + 0x78, num_buf);
	str_subst(msg_buf, num_buf, '$');
	say_line(win2, msg_buf, 1);
	win_fill(win2, 0x20, 3, 0);
	win_hide(win2);
	set_cursor(win2, 1, 1);
	print_message(0x2bf, win2, 0x12);
	win_show(win2);
	for (i = 0; i < 6; i++) {
		pools[i] = party[n].mana[i].cur;
		party[n].mana[i].cur = 999;
	}
	while ((spell = choose_spell(win, win2, n, 0)) == -1)
		;
	label_next = -1;
	movmem(saved, party[n].spells, 12);
	for (i = 0; i < 6; i++)
		party[n].mana[i].cur = pools[i];
	set_bit(party[n].spells, spell, 1);
	i = rnd(party[n].skill[skill] / 20) + spells[spell].lvl * 2 + 1;
	cnt = spells[spell].school;
	if (party[n].mana[cnt].max + i < spells[spell].cost)
		i = spells[spell].cost - party[n].mana[cnt].max;
	party[n].mana[cnt].max += i;
	party[n].mana[cnt].cur += i;
	party[n].picks[kind]--;
	show_pools(win, n);
}

/* Cast a spell; if `cast` is 0 only look at the spells known. */
cast_menu(win, win2, n, cast)
struct window *win, *win2;
int n, cast;
{
	int r, spell, power;

	win_fill(win2, 0x20, 3, 0);
	win_hide(win2);
	set_cursor(win2, 8, 1);
	print_message(0x2bd, win2, 0x12);
	win_show(win2);
	if (cast == 0) {
		choose_spell(win, win2, n, 0);
		label_next = -1;
	} else if ((r = choose_spell(win, win2, n, 1)) != -1) {
		label_next = -1;
		power = r / 256;
		spell = r % 256;
		party[n].mana[spells[spell].school].cur -= spells[spell].cost * power;
		party[n].sp -= rnd(power) + spells[spell].lvl + power;
		if (party[n].sp < 0) {
			party[n].sp = 0;
			party[n].cond[2] = rnd(6) + 6;
		}
		cast_effect(n, spell, power, spell_target, win, win2);
	}
}

blink_label()
{
	set_cursor(label_win, label_x, label_y);
	if (label_color[label_next] >= 16)
		puts_font(label_win, label_text[label_next], label_color[label_next] - 15);
	else
		win_puts(label_win, label_text[label_next], label_color[label_next]);
	label_next = (label_next + 1) % 2;
}
