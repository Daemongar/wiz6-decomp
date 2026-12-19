/* WPCVW, third part: the item list on the sheet, what an item does, and putting
   equipment on. */
#include "wiz.h"
#define msg_buf msg_signed		/* this file wants it unsigned */
#include "cvw.h"
#undef msg_buf

extern unsigned char msg_buf[];
extern struct window *right_win, *left_win;

/* Same as set_cell, msg_at, msg_puts and glyph4_at in the first part: these two
   parts were separate files with their own copies. */
/* Put frame glyph c in the window's cell (x, y). */
cell_set(win, x, y, c)
struct window *win;
int x, y;
char c;
{
	win->cells[(win->w * y + x) * 2] = c;
}

text_at(msg, win, x, y, color)
int msg;
struct window *win;
int x, y, color;
{
	char buf[80];

	get_message(msg, buf);
	set_cursor(win, x, y);
	win_puts(win, buf, color);
}

text_puts(msg, win, color)
int msg;
struct window *win;
int color;
{
	char buf[80];

	get_message(msg, buf);
	win_puts(win, buf, color);
}

icon4_at(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	putc_font(win, c, 4);
}

/* Armor and first item list of member n, on the right half of the sheet. */
show_items(win, n)
struct window *win;
int n;
{
	int i, j, c, adj;
	char buf[80];
	int color;
	struct itemrec rec;
	struct enc e;
	int ac;

	e = burden(n);
	ac = party[n].ac[1] + e.ac;
	set_cursor(win, 0x15, 5);
	text_puts(0xd9, win, 0xf);
	win->cx++;
	print_int(win, party[n].ac[0] + ac, 2, 4);
	win_puts(win, " (", 0xf);
	if (ac >= 0) {
		color = ac == 0 ? 9 : 4;
		win_putc(win, '+', color);
		print_int(win, ac, 1, color);
	} else
		print_int(win, ac, 2, 6);
	win_putc(win, ')', 0xf);
	set_cursor(win, 0x15, 6);
	for (i = 0; i < 6; i++) {
		putc_font(win, ' ', 3);
		if (party[n].equip[i + 2] != 0xff)
			c = party[n].items[party[n].equip[i + 2]].glyph;
		else
			c = i == 0 ? 0x78 : i + 0x78;
		putc_font(win, (unsigned char)(c + 1), 4);
		if (i < 5)
			putc_font(win, 0x1c, 1);
		else
			putc_font(win, ' ', 3);
	}
	color = 0xb;
	for (i = 0; i < 6; i++) {
		adj = i == 0 ? 0 : party[n].ac[2] + ac;
		set_cursor(win, i * 3 + 0x15, 7);
		print_int(win, party[n].ac[i + 2] + adj, 3, (color + 8) % 16);
		color = 0xf;
	}
	for (i = 0; i < party[n].nitems; i++) {
		if (items_drawn == 0) {
			db_io(1, &rec, party[n].items[i].id, 0);
			strcpy(list_names[i], rec.name);
		}
		c = ' ';
		color = 9;
		for (j = 0; j < 8; j++)
			if (party[n].equip[j] == i) {
				c = 0x17;
				color = j < 2 ? 6 : j == 2 ? 3 : 7;
			}
		set_cursor(win, 0x15, i + 9);
		win_putc(win, (unsigned char)c, 4);
		item_color[i] = color;
		win_puts(win, list_names[i], color);
		pad_to(win, 0x22, 0);
		if (has_charges[party[n].items[i].kind] == 1) {
			set_cursor(win, 0x22, i + 9);
			print_int(win, party[n].items[i].charges, 3, 1);
		} else
			pad_to(win, 0x25, 0);
		set_cursor(win, 0x26, i + 9);
		putc_font(win, (unsigned char)(party[n].items[i].glyph + 1), 4);
	}
	if (party[n].nitems < 10)
		clear_lines(win, 0x15, party[n].nitems + 9, 0x24, 0x12);
	for (i = party[n].nitems; i < 10; i++) {
		set_cursor(win, 0x26, i + 9);
		putc_font(win, ' ', 3);
	}
	items_drawn = 1;
}

/* Print v as a code: four signs from message 0x1df for its digits, garbled. */
print_base10(win, v, color)
struct window *win;
int v, color;
{
	int i, d;

	get_message(0x1df, msg_buf);
	for (i = 0; i < 4; i++) {
		d = v % 10;
		d = (i * d + d) % 10;
		win_putc(win, msg_buf[d], color);
		v = v / 10 - d + 10;
	}
}

/* Describe item k of member n. power 0 (the ASSAY menu) shows what anyone can see:
   who can use it, the skill, the ways to attack. The identify spell gives damage,
   magic and curse if it is strong enough. */
item_info(win, n, k, power)
struct window *win;
int n, k, power;
{
	int i, m;
	struct window *box;
	struct itemrec rec;
	int unused;
	int hand, missile, armor, hands, shape, skill, ways, resists, magic, who, color;
	int dmg, regen, special;
	int res[6], type, spell;
	char str[40];
	int y, spin;

	db_io(1, &rec, party[n].items[k].id, 0);
	box = open_window(0x14, 8, 0x14, 0xc, 0x19, -1, 0, 0);
	win_fill(box, 0, 1, 0);
	cell_set(box, 0, 0, 0x15);
	cell_set(box, 0x13, 0, 8);
	cell_set(box, 0, 0xb, 0xb);
	cell_set(box, 0x13, 0xb, 8);
	for (i = 1; i < 0x13; i++) {
		cell_set(box, i, 0, 7);
		cell_set(box, i, 2, 0x12);
		cell_set(box, i, 0xb, 7);
	}
	for (i = 2; i < 0xb; i++) {
		cell_set(box, 0, i, 0xd);
		cell_set(box, 0x13, i, 5);
	}
	cell_set(box, 0, 2, 0x24);
	cell_set(box, 0x13, 2, 0x13);
	cell_set(box, 0, 5, 0xf);
	cell_set(box, 0, 7, 0xf);
	cell_set(box, 0, 9, 0xf);
	cell_set(box, 0, 1, 5);
	win_hide(box);
	set_cursor(box, 1, 1);
	for (i = 1; i < 0x14; i++)
		putc_font(box, ' ', 3);
	icon4_at(box, 1, 1, rec.glyph + 1);
	icon4_at(box, 0x12, 1, rec.glyph + 1);
	set_cursor(box, 10 - (strlen(&rec) + 1) / 2, 1);
	puts_font(box, &rec, 3);
	hand = 0;
	missile = 0;
	armor = 0;
	hands = 0;
	shape = 0;
	skill = 0;
	ways = 0;
	resists = 0;
	magic = 0;
	dmg = 0;
	special = 0;
	regen = 0;
	who = 1;
	color = 7;
	switch (rec.kind) {
	case 0:
	case 1:
	case 2:
	case 3:
		hand = 1;
		hands = 1;
		skill = 1;
		ways = 1;
		dmg = 1;
		special = 1;
		regen = 1;
		break;
	case 4:
		missile = 1;
		dmg = 1;
		special = 1;
		break;
	case 5:
		armor = 1;
		color = 3;
		resists = 1;
		regen = 1;
		break;
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
		armor = 1;
		shape = 1;
		resists = 1;
		regen = 1;
		break;
	case 11:
		armor = 1;
		resists = 1;
		regen = 1;
		break;
	case 12:
	case 16:
		who = 0;
		hand = 1;
		magic = 1;
		ways = 1;
		break;
	case 13:
		who = 0;
		missile = 1;
		magic = 1;
		break;
	case 14:
	case 15:
		missile = 1;
		ways = 1;
		regen = 1;
		break;
	}
	if (power == 0) {
		get_message(rec.kind + 0x60e, msg_buf);
		set_cursor(box, 10 - (strlen(msg_buf) + 1) / 2, 3);
		win_puts(box, msg_buf, 1);
		if (who) {
			set_cursor(box, 3, 4);
			get_message(0x1c6, msg_buf);
			for (i = 0; i < 11; i++)
				win_putc(box, msg_buf[i], get_bit(rec.races, i) == 1 ? 6 : 0xb);
			box->cx++;
			get_message(0x1c7, msg_buf);
			for (i = 0; i < 2; i++)
				win_putc(box, msg_buf[i], get_bit(&rec.sexes, i) == 1 ? 6 : 0xb);
			set_cursor(box, 3, 5);
			get_message(0x1c8, msg_buf);
			for (i = 0; i < 14; i++)
				win_putc(box, msg_buf[i], get_bit(rec.classes, i) == 1 ? 6 : 0xb);
		} else if (magic && rec.spell != 0) {
			spell = rec.spell % 256;
			get_message(spell + 0xfa0, msg_buf);
			set_cursor(box, 10 - (strlen(msg_buf) + 1) / 2, 5);
			win_puts(box, msg_buf, 4);
		}
		if (skill) {
			switch (rec.glyph) {
			case 0:
			case 0x12:
			case 0x59:
				type = 0;
				break;
			case 1:
			case 0xe:
			case 0xf:
			case 0x10:
			case 0x33:
			case 0x35:
			case 0x37:
			case 0x3a:
			case 0x3b:
				type = 1;
				break;
			case 2:
			case 3:
				type = 2;
				break;
			case 4:
			case 5:
			case 6:
			case 0x34:
			case 0x36:
			case 0x38:
			case 0x62:
				type = 3;
				break;
			case 7:
			case 8:
			case 9:
			case 0xa:
			case 0x11:
			case 0x13:
			case 0x39:
			case 0x5a:
				type = 4;
				break;
			case 0xb:
			case 0xc:
				type = 7;
				break;
			case 0xd:
				type = 6;
				break;
			case 0x18:
			case 0x26:
				type = 8;
				break;
			case 0x14:
			case 0x15:
				type = 5;
				break;
			}
			if (get_bit(rec.races, party[n].race) != 1 ||
			    get_bit(rec.classes, party[n].klass) != 1 ||
			    get_bit(&rec.sexes, party[n].sex) != 1) {
				get_message(0x61f, msg_buf);
				i = 9;
			} else {
				get_message(type + 0x157c, msg_buf);
				i = 2;
			}
			set_cursor(box, 10 - (strlen(msg_buf) + 1) / 2, 6);
			win_puts(box, msg_buf, i);
		}
		if (ways) {
			if (rec.kind == 3) {
				get_message(0xbf2, msg_buf);
				set_cursor(box, 3, 7);
				win_puts(box, msg_buf, 5);
			} else {
				m = 0;
				for (i = 0; i < 8; i++)
					if (get_bit(&rec.ways, i) == 1) {
						set_cursor(box, m / 3 * 8 + 3, m % 3 + 7);
						get_message(i + 0xbea, msg_buf);
						win_puts(box, msg_buf, 5);
						m++;
					}
			}
		}
		set_cursor(box, 1, 10);
		if (hand || missile) {
			get_message(0x1c3, msg_buf);
			win_putc(box, msg_buf[0], hand ? 6 : 0xe);
			win_putc(box, '/', 0xe);
			win_putc(box, msg_buf[1], rec.flags & 8 ? 6 : 0xe);
		} else if (armor) {
			get_message(0x1c4, msg_buf);
			win_puts(box, msg_buf, color + 8);
			box->cx++;
			itoa(0 - rec.ac, msg_buf);
			win_puts(box, msg_buf, color);
		}
		if (hands) {
			get_message(rec.flags & 4 ? 0x1ca : 0x1c9, msg_buf);
			set_cursor(box, 8, 10);
			win_puts(box, msg_buf, 4);
		} else if (shape) {
			get_message(rec.kind + 0x1c6, msg_buf);
			set_cursor(box, 8, 10);
			win_puts(box, msg_buf, 4);
		}
		set_cursor(box, 0xe, 10);
		print_int(box, rec.weight / 10, 3, 9);
		win_putc(box, '.', 9);
		print_int(box, rec.weight % 10, 1, 9);
	} else if (power * 3 > rec.hide) {
		y = 3;
		if (dmg) {
			set_cursor(box, 1, 3);
			get_message(0x1d2, msg_buf);
			win_puts(box, msg_buf, 0xe);
			itoa(rec.dmg.n, msg_buf);
			itoa(rec.dmg.sides, num_buf);
			itoa(rec.dmg.base, str);
			set_cursor(box, 0x13 - (strlen(msg_buf) + strlen(num_buf) + strlen(str) + 2), 3);
			win_puts(box, msg_buf, 5);
			get_message(0x1de, msg_buf);
			win_puts(box, msg_buf, 5);
			win_puts(box, num_buf, 5);
			win_putc(box, '+', 5);
			win_puts(box, str, 5);
			if (rec.hit != 0) {
				set_cursor(box, 1, 4);
				get_message(0x1d3, msg_buf);
				win_puts(box, msg_buf, 0xe);
				set_cursor(box, 7, 4);
				itoa(rec.hit, msg_buf);
				if (rec.hit >= 0)
					win_putc(box, '+', 5);
				win_puts(box, msg_buf, 5);
			}
			y = 5;
		}
		if (regen && rec.heal - rec.drain != 0) {
			y = dmg ? 4 : 3;
			set_cursor(box, 0xb, y);
			get_message(0x1d4, msg_buf);
			win_puts(box, msg_buf, 0xe);
			set_cursor(box, 0x11, y);
			itoa(rec.heal - rec.drain, msg_buf);
			if (rec.heal - rec.drain >= 0)
				win_putc(box, '+', 5);
			win_puts(box, msg_buf, 5);
			y = 5;
		}
		if (rec.curse != 0) {
			set_cursor(box, 1, y);
			get_message(0x1d1, msg_buf);
			win_puts(box, msg_buf, 3);
			set_cursor(box, 0xf, y);
			print_base10(box, rec.curse, 1);
			y++;
		}
		if (rec.spell != 0) {
			spell = rec.spell % 256;
			get_message(spell + 0xfa0, msg_buf);
			set_cursor(box, 1, y);
			win_puts(box, msg_buf, 4);
			set_cursor(box, 0x10, y);
			if (party[n].items[k].charges == 0) {
				get_message(0x1e0, msg_buf);
				win_puts(box, msg_buf, 1);
			} else
				print_int(box, party[n].items[k].charges, 3, 1);
			y++;
		}
		if (y > 3 && y < 8)
			y++;
		if (rec.gift != 0) {
			get_message(0x1d5, msg_buf);
			set_cursor(box, 1, y);
			win_puts(box, msg_buf, 7);
			set_cursor(box, 0xf, y);
			print_base10(box, rec.gift, 1);
			y++;
		}
		if (special) {
			m = 0;
			for (i = 0; i < 8; i++)
				if (rec.special[i] > 0) {
					set_cursor(box, m / 3 * 8 + 3, m % 3 + y);
					get_message(i + 0x1d6, msg_buf);
					win_puts(box, msg_buf, 5);
					m++;
				}
		} else if (resists) {
			res[0] = (rec.resist[1] + rec.resist[2]) / 2;
			res[1] = (rec.resist[3] + rec.resist[4]) / 2;
			res[2] = (rec.resist[5] + rec.resist[6]) / 2;
			res[3] = (rec.resist[7] + rec.resist[8]) / 2;
			res[4] = (rec.resist[9] + rec.resist[10]) / 2;
			res[5] = (rec.resist[11] + rec.resist[12]) / 2;
			for (i = 0; i < 6; i++) {
				res[i] = res[i] > 99 ? 99 : res[i];
				set_cursor(box, i / 3 * 9 + 1, i % 3 + y);
				get_message(i + 0xf6e, msg_buf);
				win_puts(box, msg_buf, school_colors[i]);
				set_cursor(box, i / 3 * 9 + 7, i % 3 + y);
				print_int(box, res[i], 2, 1);
				win_putc(box, '%', school_colors[i]);
			}
		}
	} else {
		get_message(0x1e2, msg_buf);
		set_cursor(box, 10 - (strlen(msg_buf) + 1) / 2, 4);
		win_puts(box, msg_buf, 1);
	}
	win_show(box);
	win_fill(win, 0x20, 3, 0);
	win_hide(win);
	get_message(0x261, msg_buf);
	set_cursor(win, 20 - (strlen(msg_buf) + 1) / 2, 1);
	puts_font(win, msg_buf, 3);
	win_show(win);
	win_draw(box);
	win_draw(win);
	spin = 1;
	do {
		if (any_click())
			spin = 0;
		if (key_ready(1) == 1 && (unsigned char)read_key(1) == '\r')
			spin = 0;
	} while (spin);
	close_window(box, 0);
}

/* Move what member n wears to the front of the first list. */
sort_items(n)
int n;
{
	struct item tmp;
	int i, j, dst;
	char name[16];
	int color;
	register int k, m;

	i = 0;
	dst = 0;
	while (i < 8) {
		k = party[n].equip[i];
		if (k != 0xff) {
			tmp = party[n].items[k];
			strcpy(name, list_names[k]);
			color = item_color[k];
			for (j = k; j > dst; j--) {
				party[n].items[j] = party[n].items[j - 1];
				strcpy(list_names[j], list_names[j - 1]);
				item_color[j] = item_color[j - 1];
				for (m = i + 1; m < 8; m++)
					if (party[n].equip[m] == j - 1)
						party[n].equip[m] = j;
			}
			party[n].items[dst] = tmp;
			party[n].equip[i] = dst;
			strcpy(list_names[dst], name);
			item_color[dst] = color;
			dst++;
		}
		i++;
	}
}

/* List the items member n could put in equipment slot `slot` (0 and 1 are the
   hands); returns how many. */
can_equip(n, slot, list)
int n, slot, *list;
{
	int i, j, s, cnt;
	struct itemrec rec;

	cnt = 0;
	for (i = 0; i < 10; i++)
		list[i] = -1;
	for (i = 0; i < party[n].nitems; i++) {
		s = -1;
		switch (party[n].items[i].kind) {
		case 0:
		case 1:
		case 2:
		case 3:
		case 12:
		case 16:
			if (slot == 0)
				s = 0;
			else if (slot == 1 && party[n].items[i].flags & 4)
				s = 1;
			break;
		case 4:
			s = 1;
			break;
		case 5:
			s = 2;
			break;
		case 6:
			s = 3;
			break;
		case 7:
			s = 4;
			break;
		case 8:
			s = 5;
			break;
		case 9:
			s = 6;
			break;
		case 10:
			s = 7;
			break;
		case 11:
			s = 1;
			break;
		case 13:
		case 14:
		case 15:
			if (party[n].items[i].flags & 4)
				s = 1;
			break;
		}
		if (slot == 1) {	/* ammunition has to fit the weapon */
			j = party[n].equip[0];
			if (j != 0xff) {
				if (party[n].items[j].kind == 3) {
					if (party[n].items[j].glyph == 0xb && party[n].items[i].glyph != 0x16 ||
					    party[n].items[j].glyph == 0xd && party[n].items[i].glyph != 0x17 ||
					    party[n].items[j].glyph == 0xc && party[n].items[i].glyph != 0x53)
						s = -1;
					else if (party[n].items[i].kind != 4)
						s = -1;
				} else if (party[n].items[i].kind == 4)
					s = -1;
			} else if (party[n].items[i].kind == 4)
				s = -1;
		}
		for (j = 0; j < 8; j++)
			if (party[n].equip[j] == i)
				s = -1;
		if (s == slot) {
			db_io(1, &rec, party[n].items[i].id, 0);
			if (get_bit(rec.classes, party[n].klass) == 1 &&
			    get_bit(rec.races, party[n].race) == 1 &&
			    get_bit(&rec.sexes, party[n].sex) == 1) {
				list[cnt] = i;
				cnt++;
			}
		}
	}
	return cnt;
}

/* Change resistance i by n, within 0-125. */
add_resist(n, i, amt)
int n, i, amt;
{
	int v;

	v = party[n].resist[i] + amt;
	v = v >= 0 ? (v > 125 ? 125 : v) : 0;
	party[n].resist[i] = v;
}

/* Resistances of member n by class: base is a letter per kind of magic, grow the
   gain per level. */
class_resist(n, base, grow)
int n;
char *base, *grow;
{
	int i, lvl;

	for (i = 0; i < 14; i++) {
		party[n].resist[i] = 0;
		if (party[n].level < party[n].old_level)
			lvl = party[n].old_level > 16 ? 16 : party[n].old_level - 1;
		else
			lvl = party[n].level > 16 ? 16 : party[n].level - 1;
		add_resist(n, i, (grow[i] - '0') * lvl + base[i] * 4 - 'A' * 4);
	}
}

/* Swings per attack and attacks per round of member n, at most max; they grow by
   one every div1 (div2) levels. */
set_attacks(n, max, div1, sub1, div2, sub2)
int n, max, div1, sub1, div2, sub2;
{
	int lvl;

	if (party[n].level < party[n].old_level)
		lvl = party[n].old_level > 20 ? 20 : party[n].old_level;
	else
		lvl = party[n].level > 20 ? 20 : party[n].level;
	party[n].swings = party[n].stats[4] / 6 + (lvl + div1 - sub1) / div1 - 1;
	if (party[n].swings < 1)
		party[n].swings = 1;
	party[n].swings = party[n].swings > max ? max : party[n].swings;
	party[n].attacks = party[n].stats[5] / 6 + (lvl + div2 - sub2) / div2 - 1;
	if (party[n].attacks < 1)
		party[n].attacks = 1;
	party[n].attacks = party[n].attacks > max ? max : party[n].attacks;
	party[n].init = party[n].stats[5] + lvl;
}

/* Resistances, bare-handed attacks and natural armor class. */
/* Resistances, attacks and unarmed combat values of member n. */
init_combat(n)
int n;
{
	int i, j;

	switch (party[n].klass) {
	case 0:
		class_resist(n, "ACBCBCCCCHCHBA", "02222232112230");
		break;
	case 4:
	case 8:
		class_resist(n, "ACCCCDCCCHHKDA", "02222232123230");
		break;
	case 10:
		class_resist(n, "ACCCCDCCCIFKEA", "02222232121230");
		break;
	case 11:
		class_resist(n, "ACHCHDCCCHFIDA", "02323232111230");
		break;
	case 13:
		class_resist(n, "ACKCHHGCCIECBA", "02322322121220");
		break;
	case 1:
	case 5:
		class_resist(n, "ACBCCDECCEEEGA", "02121212111330");
		break;
	case 7:
		class_resist(n, "ACICIBHCCFKFFA", "02323112113330");
		break;
	case 2:
	case 9:
		class_resist(n, "ACECCEGCCIFKFA", "02222222122220");
		break;
	case 12:
		class_resist(n, "ACKCGDHCCFKIDA", "02322212112320");
		break;
	case 3:
	case 6:
		class_resist(n, "ACHCHHGCCCECHA", "02322322112230");
		break;
	}
	switch (party[n].race) {
	case 0:
		add_resist(n, 11, 20);
		break;
	case 2:
	case 4:
		add_resist(n, 6, party[n].stats[3] / 5 * 5);
		/* fall through */
	case 3:
		add_resist(n, 12, party[n].stats[3] / 5 * 5);
		break;
	case 1:
		add_resist(n, 9, 20);
		break;
	case 5:
		add_resist(n, 12, 25);
		add_resist(n, 4, 25);
		add_resist(n, 7, 25);
		add_resist(n, 10, 25);
		add_resist(n, 11, 25);
		break;
	case 6:
	case 7:
		add_resist(n, 10, 25);
		add_resist(n, 8, 10);
		add_resist(n, 3, -20);
		break;
	case 8:
		add_resist(n, 7, 15);
		add_resist(n, 4, 20);
		/* fall through */
	case 9:
		add_resist(n, 3, 20);
		break;
	case 10:
		add_resist(n, 12, 25);
		add_resist(n, 3, 15);
		break;
	}
	if (party[n].stats[3] > 15) {
		add_resist(n, 6, 5);
		add_resist(n, 11, 5);
	}
	if (party[n].stats[1] > 15)
		add_resist(n, 9, 5);
	if (party[n].stats[5] > 15) {
		add_resist(n, 7, 5);
		add_resist(n, 4, 5);
	}
	switch (party[n].klass) {
	case 0:
	case 4:
	case 8:
	case 10:
	case 11:
	case 12:
	case 13:
		set_attacks(n, 4, 7, 5, 6, 3);
		break;
	case 1:
	case 5:
	case 7:
	case 9:
		set_attacks(n, 2, 12, 12, 7, 7);
		break;
	case 2:
	case 3:
	case 6:
		set_attacks(n, 3, 10, 8, 7, 5);
		break;
	}
	for (i = 0; i < 2; i++) {
		party[n].slots[i].range = 0;
		party[n].slots[i].poison = 0;
		for (j = 0; j < 8; j++)
			party[n].slots[i].special[j] = 0;
		party[n].slots[i].hit = 0;
		party[n].slots[i].dmg.n = 2;
		party[n].slots[i].dmg.sides = 2;
		party[n].slots[i].dmg.base = 0;
		party[n].slots[i].ways = 0x20;
	}
	i = party[n].skill[9] / 5;
	j = party[n].skill[0x1d] / 5;
	if (party[n].klass == 13 || party[n].klass == 12) {
		party[n].slots[0].dmg.sides = i / 3 + 2;
		party[n].slots[0].ways |= 0x40;
		party[n].slots[0].special[6] = j + 5;
	} else {
		if (i > 0) {
			party[n].slots[0].dmg.sides = i / 4 + 1;
			party[n].slots[0].ways |= 0x40;
		}
		if (j > 0)
			party[n].slots[0].special[6] = j;
	}
	if (party[n].stats[0] > 15)
		party[n].slots[0].dmg.base++;
	if (party[n].stats[0] > 17)
		party[n].slots[0].dmg.base++;
	if (party[n].stats[4] > 15)
		party[n].slots[0].hit -= 5;
	if (party[n].stats[4] > 17) {
		party[n].slots[0].hit -= 5;
		party[n].slots[1].hit -= 5;
	}
	party[n].ac[0] = 10;
	if (party[n].stats[5] > 15)
		party[n].ac[0]--;
	if (party[n].stats[5] > 17)
		party[n].ac[0]--;
	if (party[n].race == 5)
		party[n].ac[0] -= 2;
	if (party[n].klass == 13 || party[n].klass == 12) {
		i = party[n].level > 20 ? 20 : party[n].level / 2;
		i += party[n].skill[16] / 10;
		party[n].ac[0] -= i;
	}
	party[n].ac[1] = 0;
	party[n].ac[2] = 0;
	for (i = 3; i < 8; i++)
		party[n].ac[i] = party[n].ac[0];
}

/* Write the name of item k again after it was highlighted. */
show_name(win, k, color, bag)
struct window *win;
int k, color, bag;
{
	if (bag == 0) {
		set_cursor(win, 0x16, k + 9);
		win_puts(win, list_names[k], color);
	} else {
		set_cursor(win, 2, k + 3);
		win_puts(win, bag_names[k], 9);
	}
}

/* Take everything off, then ask for each equipment slot of member n in turn. */
equip_menu(win, win2, n)
struct window *win, *win2;
int n;
{
	int slot, i, c, k, sel, cnt;
	int list[10], gift[8];
	char buf[80], part[80], none[10];
	int px, py;
	struct itemrec rec;
	struct window *pwin;
	int flags[3];

	for (slot = 0; slot < 8; slot++) {
		party[n].equip[slot] = 0xff;
		gift[slot] = 0;
	}
	for (slot = 0; slot < party[n].nitems; slot++)
		party[n].items[slot].flags &= ~1;
	party[n].heal = 0;
	party[n].drain = 0;
	for (slot = 0; slot < 14; slot++)
		party[n].resist[slot] = 0;
	pwin = n % 2 == 0 ? left_win : right_win;
	set_cursor(pwin, 3, n / 2 * 4 + 1);
	putc_font(pwin, 0x25, 4);
	putc_font(pwin, 0x26, 4);
	init_combat(n);
	show_items(win, n);
	get_message(0x167, none);
	for (slot = 0; slot < 8; slot++) {
		if ((cnt = can_equip(n, slot, list)) > 0) {
			win_fill(win2, 0x20, 3, 0);
			win_draw(win2);
			get_message(0x15e, buf);
			get_message(slot + 0x15f, part);
			str_subst(buf, part, '$');
			set_cursor(win2, 2, 1);
			puts_font(win2, buf, 3);
			win2->cx++;
			px = win2->cx;
			py = win2->cy;
			if (mouse_on == 1)
				puts_font(win2, none, 3);
			else
				win_puts(win2, none, -5);
			for (i = 0; i < cnt; i++) {
				set_cursor(win, 0x15, list[i] + 9);
				win_putc(win, 'd', 5);
				win_puts(win, list_names[list[i]], 4);
				set_rect(i, win->x + 0x15, win->y + list[i] + 9,
				    win->x + 0x24, win->y + list[i] + 9);
			}
			set_rect(cnt, win2->x + px, win2->y + py,
			    strlen(none) + win2->x + px - 1, win2->y + py);
			set_rect(cnt + 1, 0xff, 0, 0, 0);
			sel = -1;
			do {
				if (mouse_on == 0) {
					if (sel == -1) {
						set_cursor(win2, px, py);
						win_puts(win2, none, -5);
					} else {
						set_cursor(win, 0x16, list[sel] + 9);
						win_puts(win, list_names[list[sel]], -5);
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
							show_name(win, list[sel], 4, 0);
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
							show_name(win, list[sel], 4, 0);
							if (sel + 1 < cnt)
								sel++;
							else
								sel = -1;
						}
						break;
					}
			} while (c != 5);
			if (sel != -1) {
				k = list[sel];
				party[n].equip[slot] = k;
				party[n].items[k].flags |= 1;
				db_io(1, &rec, party[n].items[k].id, 0);
				gift[slot] = rec.gift;
				if (slot == 0 || slot == 1) {
					party[n].ac[1] -= rec.ac;
					party[n].slots[slot].range = rec.range;
					for (i = 0; i < 8; i++)
						party[n].slots[slot].special[i] = rec.special[i];
					i = party[n].skill[0x1d] / 5;
					if (party[n].klass == 12 || party[n].klass == 13)
						party[n].slots[slot].special[6] = party[n].slots[slot].special[6] + i + 5;
					else if (i > 0)
						party[n].slots[slot].special[6] += i;
					party[n].slots[slot].poison = rec.poison;
					if (rec.kind == 4)
						party[n].slots[slot].hit = 0 - rec.hit * 5;
					else
						party[n].slots[slot].hit -= rec.hit * 5;
					party[n].slots[slot].dmg = rec.dmg;
					party[n].slots[slot].ways = rec.ways;
					set_cursor(pwin, slot + 3, n / 2 * 4 + 1);
					putc_font(pwin, (unsigned char)(party[n].items[k].glyph + 1), 4);
				} else
					party[n].ac[slot] -= rec.ac;
				for (i = 1; i < 14; i++)
					add_resist(n, i, rec.resist[i]);
				party[n].heal = party[n].heal < rec.heal ? rec.heal : party[n].heal;
				party[n].drain = party[n].drain < rec.drain ? rec.drain : party[n].drain;
				if (slot == 0 && party[n].items[k].flags & 8)
					slot++;
				sort_items(n);
			}
			show_items(win, n);
		}
	}
	for (slot = 0; slot < 8; slot++)
		if (gift[slot] > 0) {
			win_fill(win2, 0x20, 3, 0);
			win_draw(win2);
			get_message(0x17c, msg_buf);
			set_cursor(win2, 20 - (strlen(msg_buf) + 1) / 2, 1);
			puts_font(win2, msg_buf, 3);
			set_cursor(win2, 20 - (strlen(list_names[party[n].equip[slot]]) + 11) / 2, 2);
			puts_font(win2, list_names[party[n].equip[slot]], 3);
			win2->cx++;
			putc_font(win2, '?', 3);
			win2->cx += 2;
			flags[0] = 1;
			flags[1] = 1;
			flags[2] = -1;
			if ((sel = menu(win2, 0x17d, flags, win2->cx, 2, 3, 1, 5, 0)) == 1) {
				if (gift[slot] < 9) {
					i = gift[slot] - 1;
					if (party[n].stats[i] < 20)
						party[n].stats[i]++;
				} else
					switch (gift[slot]) {
					case 9:
						if (party[n].swings < 4)
							party[n].swings = 4;
						break;
					case 10:
						if (party[n].attacks < 4)
							party[n].attacks = 4;
						break;
					case 11:	/* all better */
						party[n].status = 0;
						for (i = 0; i < 10; i++)
							party[n].cond[i] = 0;
						party[n].hp = party[n].maxhp;
						party[n].sp = party[n].maxsp;
						break;
					case 12:	/* a year younger */
						if (party[n].age / 365 > 18)
							party[n].age -= 365;
						if (party[n].stats[3] < 18)
							party[n].stats[3]++;
						break;
					case 13:
						i = rnd(5) + 2;
						party[n].maxhp += i;
						party[n].hp += i;
						break;
					}
				use_charge(n, party[n].equip[slot]);
				reset_screen(win, win2, n);
			}
		}
}
