/* WPCVW, fourth part: the skill screen and gaining levels. */
#include "wiz.h"
#include "cvw.h"

extern int skill_ok[];

/* Mark the skills of each group the class may learn ('1') or already has. */
skill_flags(n, a, b, c, d)
int n;
char *a, *b, *c, *d;
{
	int i;

	for (i = 0; i < strlen(a); i++)
		skill_ok[i] = a[i] == '1' || party[n].skill[i] > 0 ? 1 : 0;
	for (i = 0; i < strlen(b); i++)
		skill_ok[i + 10] = b[i] == '1' || party[n].skill[i + 10] > 0 ? 1 : 0;
	for (i = 0; i < strlen(c); i++)
		skill_ok[i + 0x11] = c[i] == '1' || party[n].skill[i + 0x11] > 0 ? 1 : 0;
	for (i = 0; i < strlen(d); i++)
		skill_ok[i + 0x16] = d[i] == '1' || party[n].skill[i + 0x16] > 0 ? 1 : 0;
}

print_at16(win, y, n)
struct window *win;
int y, n;
{
	set_cursor(win, 0x10, y);
	print_int(win, n, 3, 1);
}

/* Share out the skill points of member n; idx[cnt] are the skills on show. */
spend_points(win, win2, n, unused, idx, cnt)
struct window *win, *win2;
int n, unused, *idx, cnt;
{
	int key, sel, added[10], points, col;

	points = party[n].points;
	win_fill(win, 0x20, 3, 0);
	win_draw(win);
	set_cursor(win, 2, 1);
	print_message(0x25e, win, 0x12);
	win->cx += 3;
	print_message(0x25f, win, 0x12);
	for (sel = 0; sel < 10; sel++)
		added[sel] = 0;
	sel = 0;
	set_rect(0, win->x + 2, win->y + 1, win->x + 2, win->y + 1);
	set_rect(1, win->x + 3, win->y + 1, win->x + 3, win->y + 1);
	set_rect(2, win->x + 0x16, win->y + 1, win->x + 0x16, win->y + 1);
	set_rect(3, win->x + 0x17, win->y + 1, win->x + 0x17, win->y + 1);
	set_rect(4, win->x + 0xd, win->y + 2, win->x + 0xd, win->y + 2);
	set_rect(5, 0xff, 0, 0, 0);
	set_cursor(win2, 0xf, sel + 3);
	win_putc(win2, 'd', 4);
	do {
		set_cursor(win, 7, 2);
		print_message(points > 0 ? 0x260 : 0x261, win, 0x12);
		col = points > 0 ? 0xd : 0x12;
		set_rect(4, win->x + col, win->y + 2, win->x + col, win->y + 2);
		key = get_choice(menu_keys, click_rects);
		if (by_mouse == 1)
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
				party[n].skill[idx[sel]]--;
				added[sel]--;
				points++;
				play_sound(1);
				print_at16(win2, sel + 3, party[n].skill[idx[sel]]);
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
				sel = cnt - 1;
			set_cursor(win2, 0xf, sel + 3);
			win_putc(win2, 'd', 4);
			break;
		case 3:
			if (party[n].skill[idx[sel]] < 100 && points > 0) {
				party[n].skill[idx[sel]]++;
				added[sel]++;
				points--;
				play_sound(1);
				print_at16(win2, sel + 3, party[n].skill[idx[sel]]);
				print_at16(win2, 0xe, points);
			} else
				play_sound(0);
			break;
		case 4:
			set_cursor(win2, 0xf, sel + 3);
			win_putc(win2, ' ', 7);
			if (sel + 1 < cnt)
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
	party[n].points = points;
}

/* Draw skill group `group` in win; idx[] gets the skill of each line. */
list_skills(win, unused, n, group, idx)
struct window *win, *unused;
int n, group, *idx;
{
	int i, g1, g2, first, last, color, cnt;

	switch (party[n].klass) {
	case 0:
		skill_flags(n, "1111111110", "0100000", "00000", "11100000");
		break;
	case 1:
		skill_flags(n, "1000111100", "0101000", "00000", "11100010");
		break;
	case 2:
		skill_flags(n, "0001101010", "0101000", "00000", "11101000");
		break;
	case 3:
		skill_flags(n, "1111111110", "0101111", "00000", "11100000");
		break;
	case 4:
		skill_flags(n, "1111111110", "0100111", "00000", "11110000");
		break;
	case 5:
		skill_flags(n, "1001110000", "0100000", "00000", "11110000");
		break;
	case 6:
		skill_flags(n, "1111111110", "0111111", "00000", "11100010");
		break;
	case 7:
		skill_flags(n, "1001111000", "0101000", "00000", "11100100");
		break;
	case 8:
		skill_flags(n, "1111111110", "0101000", "00000", "11101000");
		break;
	case 9:
		skill_flags(n, "0001101010", "0101000", "00000", "11101010");
		break;
	case 10:
		skill_flags(n, "1111111110", "0101000", "00000", "11101000");
		break;
	case 11:
		skill_flags(n, "1111111110", "0101000", "00000", "11100011");
		break;
	case 12:
		skill_flags(n, "1001111101", "0101001", "00000", "11100101");
		break;
	case 13:
		skill_flags(n, "1111111111", "0100111", "00000", "11110001");
		break;
	}
	win_fill(win, 0, 1, 0);
	cell_set(win, 0, 0, 0xe);
	cell_set(win, 0x13, 0, 0xa);
	cell_set(win, 0, 0xf, 0xb);
	cell_set(win, 0x13, 0xf, 8);
	for (i = 1; i < 0x13; i++) {
		cell_set(win, i, 0, 0xc);
		cell_set(win, i, 2, 0xc);
		cell_set(win, i, 0xd, 0xc);
		cell_set(win, i, 0xf, 7);
	}
	for (i = 1; i < 0xf; i++) {
		cell_set(win, 0, i, 0xd);
		cell_set(win, 0x13, i, 5);
	}
	cell_set(win, 0, 2, 0x21);
	cell_set(win, 0, 9, 0xf);
	cell_set(win, 0, 0xb, 0xf);
	cell_set(win, 0, 0xd, 0x10);
	cell_set(win, 0x13, 2, 0xa);
	cell_set(win, 0x13, 0xd, 0xa);
	win_hide(win);
	set_cursor(win, 1, 1);
	setmem(msg_buf, 0x14, ' ');
	msg_buf[0x12] = 0;
	puts_font(win, msg_buf, 3);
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
	icon4_at(win, 2, 1, g1 + 1);
	icon4_at(win, 0x11, 1, g2 + 1);
	cnt = 0;
	for (i = first; i <= last; i++) {
		if (skill_ok[i] == 1) {
			set_cursor(win, 1, cnt + 3);
			print_message(i + 0x157c, win, color);
			set_cursor(win, 0x10, cnt + 3);
			print_int(win, party[n].skill[i], 3, 1);
			idx[cnt] = i;
			cnt++;
		}
	}
	set_cursor(win, 1, 0xe);
	print_message(0x159a, win, 9);
	set_cursor(win, 0x10, 0xe);
	print_int(win, party[n].points, 3, 1);
	win_show(win);
	win_draw(win);
	return cnt;
}

/* Show a line and wait a little; a sound if beep is set. */
say_line(win, s, beep)
struct window *win;
char *s;
int beep;
{
	win_fill(win, 0x20, 3, 0);
	win_draw(win);
	set_cursor(win, 20 - (strlen(s) + 1) / 2, 1);
	puts_font(win, s, 3);
	if (beep > 0)
		play_sound(0);
	delay(text_delay);
}

/* Member n spends the skill points, one group of skills after another. */
skills_screen(win, n)
struct window *win;
int n;
{
	int i;
	struct window *win2;
	int cnt, idx[10], group, acad;

	win_fill(win, 0x20, 3, 0);
	win_draw(win);
	get_message(0x25d, msg_buf);
	say_line(win, msg_buf, 1);
	win2 = open_window(0x14, 4, 0x14, 0x10, 0x19, -1, 0, 0);
	acad = 0;
	for (i = 0x11; i < 0x16; i++)
		if (party[n].skill[i] > 0)
			acad = 1;
	group = 0;
	do {
		cnt = list_skills(win2, win, n, group, idx);
		spend_points(win, win2, n, group, idx, cnt);
		group = (group + 1) % 4;
		if (group == 2 && acad == 0)
			group++;
	} while (party[n].points > 0);
	close_window(win2, 0);
}

/* A skill member n's class practises goes up with the level. */
skill_up(n, stat, div, range, k)
int n, stat, div, range, k;
{
	int v;

	v = rnd(range) + stat / div - party[n].level / 3;
	if (v < 0 || party[n].skill[k] > 50)
		v = 0;
	party[n].skill[k] += v;
	return v;
}

/* The same for all skills of the class; the rest is points to spend. */
class_skills(n)
int n;
{
	int intl, pie, dex, spd, vit, used;

	intl = party[n].stats[1];
	pie = party[n].stats[2];
	vit = party[n].stats[3];
	dex = party[n].stats[4];
	spd = party[n].stats[5];
	party[n].points = rnd(6) + 5;
	used = 0;
	switch (party[n].klass) {
	case 1:
		used = skill_up(n, intl, 3, 3, 28);
		break;
	case 2:
		used = skill_up(n, pie, 3, 3, 26);
		break;
	case 3:
		used = skill_up(n, (intl + dex) / 2, 4, 3, 15);
		used += skill_up(n, (dex + spd) / 2, 4, 2, 14);
		break;
	case 4:
		used = skill_up(n, (dex + spd) / 2, 4, 2, 7);
		used += skill_up(n, (intl + vit) / 2, 4, 2, 11);
		break;
	case 6:
		used = skill_up(n, (intl + dex) / 2, 3, 3, 12);
		break;
	case 5:
		used = skill_up(n, intl, 3, 3, 25);
		break;
	case 7:
		used = skill_up(n, (intl + pie) / 2, 3, 3, 27);
		break;
	case 9:
		used = skill_up(n, intl, 4, 2, 28);
		used += skill_up(n, pie, 4, 2, 26);
		break;
	case 11:
		used = skill_up(n, (dex + spd) / 2, 3, 3, 1);
		break;
	case 13:
		used = skill_up(n, (dex + spd) / 2, 4, 3, 9);
		used += skill_up(n, (dex + spd) / 2, 4, 2, 16);
		break;
	}
	if (party[n].points > used)
		party[n].points -= used;
	else
		party[n].points = 0;
}

/* More hit points and stamina for member n. */
raise_vitals(win, win2, n)
struct window *win, *win2;
int n;
{
	int unused, hp, sta, str, vit, pct;

	str = party[n].stats[0];
	vit = party[n].stats[3];
	switch (party[n].klass) {
	case 0:
	case 4:
	case 10:
		hp = rnd(5) + 6;
		break;
	case 1:
		hp = rnd(3) + 2;
		break;
	case 2:
	case 5:
	case 12:
		hp = rnd(4) + 4;
		break;
	case 3:
		hp = rnd(4) + 3;
		break;
	case 6:
	case 7:
	case 9:
		hp = rnd(3) + 3;
		break;
	case 8:
	case 11:
		hp = rnd(5) + 5;
		break;
	case 13:
		hp = rnd(5) + 4;
		break;
	}
	sta = rnd(4) + (str + vit) / 6;
	if (vit < 8)
		hp--;
	if (vit > 15)
		hp++;
	if (vit > 17)
		hp++;
	if (hp < 1)
		hp = 1;
	if (party[n].level < party[n].old_level) {
		hp = 1;
		sta = 1;
	}
	party[n].hp += hp;
	party[n].maxhp += hp;
	party[n].sp += sta;
	party[n].maxsp += sta;
	get_message(0x1395, msg_buf);
	set_cursor(win, 0xf, 8);
	pct = party[n].sp * 100 / party[n].maxsp;
	if (pct < 1 && party[n].sp > 0)
		pct = 1;
	print_int(win, pct, 3, -6);
	say_line(win2, msg_buf, 1);
	set_cursor(win, 0xf, 8);
	print_int(win, pct, 3, 6);
	get_message(hp == 1 ? 0x1393 : 0x1394, msg_buf);
	itoa(hp, num_buf);
	str_subst(msg_buf, num_buf, '$');
	set_cursor(win, 0xe, 5);
	print_int(win, party[n].hp, 4, -6);
	set_cursor(win, 0xe, 6);
	print_int(win, party[n].maxhp, 4, -6);
	say_line(win2, msg_buf, 1);
	set_cursor(win, 0xe, 5);
	print_int(win, party[n].hp, 4, 6);
	set_cursor(win, 0xe, 6);
	print_int(win, party[n].maxhp, 4, 6);
}

/* To-hit, attacks and natural armor class of member n. */
raise_combat(n)
int n;
{
	int i, d, dex, ac, diff;

	if (party[n].level > 20)
		return;
	dex = party[n].stats[4];
	d = 0;
	switch (party[n].klass) {
	case 0:
	case 4:
	case 8:
	case 10:
	case 12:
		d = rnd(4) + 2;
		break;
	case 1:
	case 5:
	case 7:
	case 9:
		d = rnd(3) + 1;
		break;
	case 2:
	case 3:
	case 6:
		d = rnd(4) + 1;
		break;
	case 11:
	case 13:
		d = rnd(4) + 3;
		break;
	}
	if (dex < 8)
		d--;
	if (party[n].level < party[n].old_level)
		d = 0;
	party[n].hit_pen -= d;
	if (party[n].hit_pen < 0)
		party[n].hit_pen = 0;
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
	ac = 10;
	if (party[n].stats[5] > 15)
		ac--;
	if (party[n].stats[5] > 17)
		ac--;
	if (party[n].race == 5)
		ac -= 2;
	if (party[n].klass == 13 || party[n].klass == 12) {
		i = party[n].level > 20 ? 20 : party[n].level / 2;
		i += party[n].skill[16] / 10;
		ac -= i;
	}
	diff = ac - party[n].ac[0];
	if (diff != 0) {
		party[n].ac[0] = ac;
		for (i = 3; i < 8; i++)
			party[n].ac[i] += diff;
	}
}

/* A spell to learn and more spell points for member n, if the class casts. */
raise_spells(n)
int n;
{
	int i, intl, pie, vit, per, avg, bonus, cnt, kind, skill, from;

	intl = party[n].stats[1];
	pie = party[n].stats[2];
	vit = party[n].stats[3];
	per = party[n].stats[6];
	switch (party[n].klass) {
	case 1:
		avg = (intl + pie) / 2;
		kind = 0;
		skill = 28;
		from = 1;
		break;
	case 2:
		avg = (pie + vit) / 2;
		kind = 1;
		skill = 26;
		from = 1;
		break;
	case 4:
		avg = (intl + pie) / 2;
		kind = 2;
		skill = 25;
		from = 3;
		break;
	case 5:
		avg = (intl + pie) / 2;
		kind = 2;
		skill = 25;
		from = 1;
		break;
	case 6:
		avg = (intl + pie) / 2;
		kind = 0;
		skill = 28;
		from = 3;
		break;
	case 7:
		avg = (intl + pie) / 2;
		kind = 3;
		skill = 27;
		from = 1;
		break;
	case 8:
		avg = (pie + vit) / 2;
		kind = 1;
		skill = 26;
		from = 3;
		break;
	case 9:
		avg = (intl + pie) / 2;
		kind = party[n].level % 2;
		skill = kind == 0 ? (skill = 28) : 26;
		from = 1;
		break;
	case 10:
		avg = (per + pie) / 2;
		kind = 1;
		skill = 26;
		from = 3;
		break;
	case 11:
		avg = (intl + pie) / 2;
		kind = 0;
		skill = 28;
		from = 3;
		break;
	case 12:
		avg = (intl + pie) / 2;
		kind = 3;
		skill = 27;
		from = 3;
		break;
	case 13:
		avg = (intl + pie) / 2;
		kind = 2;
		skill = 25;
		from = 5;
		break;
	default:
		from = 0;
		break;
	}
	if (from == 0)
		return;
	if (party[n].level >= from) {
		party[n].picks[kind]++;
		for (i = 0; i < 6; i++) {
			cnt = 0;
			if (party[n].mana[i].max > 0)
				for (intl = 0; intl < 0x52; intl++)
					if (spells[intl].school == i &&
					    get_bit(party[n].spells, intl) == 1)
						cnt++;
			if (cnt > 0) {
				bonus = 0;
				if (avg > 13)
					bonus++;
				if (avg > 16)
					bonus++;
				if (party[n].level < party[n].old_level)
					party[n].mana[i].max++;
				else
					party[n].mana[i].max = rnd(party[n].skill[skill] / 20) +
					    party[n].mana[i].max + party[n].mana_regen[i] + cnt * 2 + bonus;
			}
		}
	}
}

/* One or more stats of member n go up. */
raise_stats(win, win2, n)
struct window *win, *win2;
int n;
{
	int i, tries, done[8];

	for (i = 0; i < 8; i++)
		done[i] = 0;
	do {
		tries = 0;
		do {
			i = rnd(7);
			tries++;
		} while ((party[n].stats[i] >= 18 || done[i] != 0) && tries < 3);
		if (party[n].stats[i] < 18 && done[i] == 0) {
			done[i] = 1;
			party[n].stats[i]++;
			get_message(0x1396, msg_buf);
			get_message(i + 0x13ba, num_buf);
			str_subst(msg_buf, num_buf, '$');
			text_at(i + 0xcc, win, 1, i + 5, -5);
			win->cx++;
			print_int(win, party[n].stats[i], 2, -1);
			say_line(win2, msg_buf, 1);
			text_at(i + 0xcc, win, 1, i + 5, 5);
			win->cx++;
			print_int(win, party[n].stats[i], 2, 1);
		}
	} while (rnd(2) != 0);
}

/* Title of member n by level. */
rank_up(n)
int n;
{
	int i, rank, lvl;

	rank = 0;
	for (i = 0; i < 7; i++) {
		switch (i) {
		case 0:
			lvl = 2;
			break;
		case 1:
			lvl = 4;
			break;
		case 2:
			lvl = 7;
			break;
		case 3:
			lvl = 10;
			break;
		case 4:
			lvl = 14;
			break;
		case 5:
			lvl = 18;
			break;
		case 6:
			lvl = 24;
			break;
		}
		if (party[n].level >= lvl)
			rank++;
	}
	if (party[n].title < rank)
		party[n].title = rank;
}

level_up(win, win2, n)
struct window *win, *win2;
int n;
{
	int i, unused;

	party[n].level++;
	if (party[n].old_level <= party[n].level)
		party[n].old_level = 0;
	rank_up(n);
	reset_screen(win, win2, n);
	win_fill(win2, 0x20, 3, 0);
	win_draw(win2);
	get_message(0x1392, msg_buf);
	str_subst(msg_buf, party[n].name, '^');
	get_message(party[n].klass + 0x78, num_buf);
	str_subst(msg_buf, num_buf, '$');
	say_line(win2, msg_buf, 1);
	raise_stats(win, win2, n);
	raise_vitals(win, win2, n);
	raise_combat(n);
	class_skills(n);
	if (party[n].points > 0)
		skills_screen(win2, n);
	raise_spells(n);
	for (i = 0; i < 4; i++)
		while (party[n].picks[i] > 0)
			learn_spell(win, win2, n, i);
}

/* Level up as often as the experience of member n allows. */
check_level(n)
int n;
{
	long need, table[16];
	int over;
	struct window *win, *win2;

	win = open_window(0, 0, 0x28, 0x14, 0x14, -1, 0, 0);
	win2 = open_window(0, 0x14, 0x28, 4, 0xf, -1, 0, 0);
	win_show(bottom_win);
	win_pattern(bottom_win, 0);
	db_io(0, table, party[n].klass, 0);
	items_drawn = 0;
	while (1) {
		if (party[n].level < 16)
			need = table[party[n].level - 1];
		else {
			over = party[n].level - 16;
			need = (table[15] - table[14]) * over + table[15];
		}
		if (party[n].exp >= need)
			level_up(win, win2, n);
		else {
			close_window(win2, 0);
			close_window(win, 0);
			return;
		}
	}
}

/* After a fight or a reward: everyone goes up who can. */
level_check()
{
	int i, j;

	next_state = 5;
	game_state = 5;
	get_message(0x12c, menu_keys);
	for (i = 0; i < nparty; i++)
		check_level(i);
	win_show(cmd_win);
	win_show(active_window);
	win_show(bottom_win);
	win_pattern(active_window, 0);
	win_fill(msg_win, 0x1a, 3, 0);
	win_hide(msg_win);
	for (j = 0; j < 5; j++) {
		set_cursor(msg_win, 0x13, j);
		putc_font(msg_win, 0x1b, 3);
	}
	win_show(msg_win);
	win_ornament(bottom_win, 0);
}
