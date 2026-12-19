/* WTREA: after a won fight (game_state 15) and treasure in the maze (21):
   the chest and its trap, then sharing out gold, experience and items. */
/* udata: 0x5018 */
#include "wiz.h"
#include "combat.h"
#include "maze.h"

extern struct window *active_window, *open_window();
extern struct window *dat_4fb0, *dat_4fb2, *dat_4fb8, *dat_4fba;
extern struct window *dat_4fb6;		/* message window */
extern char *dat_4fbc;
extern struct window *dat_502e;		/* show_text's window, its line and column */
extern int dat_5030, dat_5032;
extern int anim_frame, msg_missing;
extern int dat_0002, dat_0004[], dat_0526[], dat_0532[], dat_43d0[];
extern int dat_0846, dat_3596, dat_4fc4, dat_4fca, dat_4fce, dat_4ee8;
extern char scen_hdr[][10];
extern long ltoa();
extern struct dice mkdice();

struct rect { unsigned char a, b, c, d; };
extern struct rect dat_3598[];

struct chest {			/* treasure database record (db_io 7), 0x28 bytes */
	struct {
		int a, b;
		unsigned char kind;	/* 1 gold b to a, 2 item a + rnd(b), 4 experience a * b */
		unsigned char pct;
	} loot[6];
	char traps[2];			/* +24: bit set of possible traps */
	unsigned char f26;
	unsigned char pic;		/* +27: 0 = not in a chest */
};

extern int dat_43c4;			/* treasure number, -1 = none */
extern long dat_43c6;			/* experience won in the fight */
extern int chest_open, puff_step, trap_step, chest_pic, chest_frame, trap_pic, victim;
extern int msg_row, dat_5280;
extern char dat_506e[], dat_50be[], dat_50f2[], dat_5142[];
extern char trap_name[], trap_left[];
extern int trap, letter_ok[], nletters, knock_result;
extern unsigned char letters[];

extern int dat_501c;			/* label that blinks in the spell menu, -1 = none */
extern int dat_5034, dat_5036;
extern struct window *dat_5038;
extern int dat_503a[];
extern char dat_503e[][24];
extern int dat_502c;			/* animation clock */
extern int spell_target;

extern int nloot, loot_id[], loot_count[], loot_icon[], loot_weight[], loot_quest[];
extern char loot_name[][18];

ovmain()
{
	dat_501c = -1;
	chest_open = 0;
	puff_step = -1;
	trap_step = -1;
	if (game_state == 15) {
		game_state = 0x16;
		won_fight();
	} else if (game_state == 0x15) {
		game_state = 0x16;
		chest_ev();
	} else
		game_state = 0x16;
	return 0;
}

sub_45b8()
{
	if (rnd(40) > 0) {
		sub_2858();
		sub_2858();
	} else
		play_sound(rnd(3) + 10);
}

/* Draw step n of the puff from an opened chest; returns the next, -1 at the end. */
draw_puff(n)
int n;
{
	int flip;
	char str[12];
	int g;

	flip = 0;
	switch (n) {
	case 0:
		g = 5;
		break;
	case 1:
		g = 3;
		break;
	case 2:
		g = 3;
		flip = 1;
		break;
	case 3:
		g = 2;
		break;
	case 4:
		g = 2;
		flip = 1;
		break;
	case 5:
		g = 1;
		break;
	case 6:
		g = 1;
		flip = 1;
		break;
	case 7:
		return -1;
	}
	str[0] = g;
	str[1] = 0;
	sub_3670(0, dat_36de[0].hdr[6 + g * 2], dat_36de[0].f39[g] - 8, 0x48, 0xf8, flip, 0, str);
	return n + 1;
}

extern unsigned char dat_038e[][2][2][3][2];

/* Draw step n of trap picture pic striking party member who (-1 = everyone). */
show_trap(who, pic, n)
int who, pic, n;
{
	int first, g, flip, k, seq[3], slot, side, row;
	char str[12];

	if (n == 3)
		return -1;
	slot = pic < 5 ? 7 : pic < 13 ? 8 : 9;
	k = pic < 5 ? pic : pic < 13 ? pic - 5 : pic - 13;
	row = 1;
	seq[0] = 0;
	seq[1] = 1;
	seq[2] = 2;
	if (who == -1 || who % 2 == 0) {
		side = 0;
		flip = pic == 6 || pic == 8 || pic >= 10 && pic <= 13 || pic == 15 ? 0 : 1;
	} else {
		side = 1;
		flip = pic == 6 || pic == 8 || pic >= 10 && pic <= 13 || pic == 15 ? 1 : 0;
	}
	first = dat_36de[slot].f68[k];
	g = dat_36de[slot].cels[first].glyph + seq[n];
	str[0] = g;
	str[1] = 0;
	sub_3670(slot, dat_038e[pic][row][side][n][0], dat_038e[pic][row][side][n][1],
	    0x48, 0xf8, flip, 0, str);
	return n + 1;
}

/* Draw the maze view with the chest, the puff and the trap. */
show_chest()
{
	int g;
	char str[10];

	if (chest_pic == 0)
		chest_frame = (chest_frame + 1) % 3;
	else if (chest_pic == 1)
		chest_frame = (chest_frame + 1) % 2;
	draw_maze();
	if (chest_open == 1) {
		g = chest_pic * 3 + chest_frame + 1;
		str[0] = g;
		str[1] = 0;
		sub_3670(3, dat_36de[3].hdr[6 + g * 2], dat_36de[3].f39[g], 0x48, 0xf8, 0, 0, str);
	}
	if (puff_step >= 0)
		puff_step = draw_puff(puff_step);
	if (trap_step >= 0)
		trap_step = show_trap(victim, trap_pic, trap_step);
	sub_36a0(dat_4fbc);
	if (puff_step == 1)
		play_sound(5);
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
		if (dat_502c == 0) {
			anim_frame = (anim_frame + 1) % 2;
			show_chest();
		} else
			sub_45b8();
		dat_502c = (dat_502c + 1) % 10;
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
			if (dat_502c == 0) {
				anim_frame = (anim_frame + 1) % 2;
				show_chest();
				set_cursor(dat_502e, 0x27, 4);
				if (blink < 2)
					win_putc(dat_502e, ' ', 1);
				else
					sub_23e3(dat_502e, 0x7e, 1);
				blink = (blink + 1) % 4;
			} else
				sub_45b8();
			dat_502c = (dat_502c + 1) % 10;
		}
	} while (sub_2724(1) != 13);
}

sub_4a03(f)
int f;
{
	if (f == 1)
		pause(dat_4fca);
	else {
		wait_enter();
		sub_02f0(dat_502e, 1);
		dat_5030 = 0;
	}
}

/* One line of event text; control codes:
   ! newline  % pause  # skip 2  & skip  ] clear  @ wait  ~n sound n.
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
			dat_5030++;
			break;
		case 1:
			s++;
			pause(dat_4fca);
			break;
		case 2:
			s++;
			s++;
			break;
		case 3:
			s++;
			break;
		case 4:
			s++;
			sub_02f0(dat_502e, 1);
			dat_5030 = 0;
			break;
		case 5:
			s++;
			sub_4a03(0);
			break;
		}
	}
	if (dat_5030 > 4)
		sub_4a03(0);
	x = 20 - (strlen(s) + 1) / 2;
	switch (*s) {
	case '$':
		s++;
		x = 0;
		break;
	case '^':
		s++;
		x = dat_5032;
		break;
	}
	set_cursor(dat_502e, x, dat_5030);
	dat_5032 = x;
	dat_5030++;
	win_puts(dat_502e, s, dat_0002);
}

/* Show messages msg, msg+1, ... until one is missing. */
show_text(msg, f)
int msg, f;
{
	char buf[80];

	dat_5032 = 0;
	dat_5030 = 0;
	dat_502e = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 1);
	do {
		get_message(msg, buf);
		if (msg_missing == 0) {
			print_text(buf, f);
			msg++;
		}
	} while (msg_missing == 0);
	sub_4a03(f);
	close_window(dat_502e, 0);
}

sub_4bb5()
{
	set_cursor(dat_5038, dat_5036, dat_5034);
	if (dat_503a[dat_501c] >= 16)
		sub_251d(dat_5038, dat_503e[dat_501c], dat_503a[dat_501c] - 15);
	else
		win_puts(dat_5038, dat_503e[dat_501c], dat_503a[dat_501c]);
	dat_501c = (dat_501c + 1) % 2;
}

/* Wait for a key from keys or a click in rects, animating the portrait. */
get_choice(keys, rects)
char *keys;
struct rect *rects;
{
	int r, old;

	old = anim_frame;
	if (dat_501c != -1)
		sub_4bb5();
	dat_4fc4 = 0;
	for (;;) {
		while (sub_2643(1) == 0) {
			r = sub_0bd8(rects);
			if (dat_3596 == 1) {
				dat_4fc4 = 1;
				return r - 1;
			}
			if (dat_502c == 0) {
				anim_frame = (anim_frame + 1) % 2;
				show_chest();
				if (dat_501c != -1 && anim_frame == old)
					sub_4bb5();
			} else
				sub_45b8();
			dat_502c = (dat_502c + 1) % 10;
		}
		if ((r = sub_3350(keys, (unsigned char)sub_2724(1))) >= 0)
			return r;
	}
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
		if (party[n].equip[k] != 0xff &&
		    party[n].items[party[n].equip[k]].id > 0)
			sub_23e3(win, (unsigned char)(party[n].items[party[n].equip[k]].glyph + 1), 4);
		else
			sub_23e3(win, (unsigned char)(k + 0x25), 4);
	}
	gauge(win, x + 5, y + 1, party[n].hp, party[n].maxhp, 0x56);
	gauge(win, x + 6, y + 1, party[n].sp, party[n].maxsp, 0x63);
}

/* Clear the prompt window and show message msg at column x. */
prompt_msg(msg, x)
int msg, x;
{
	sub_09fb(active_window, 0);
	sub_0a42(active_window, 0);
	sub_3118(active_window);
	setmem(dat_506e, 0x14, 0x20);
	dat_506e[0x14] = 0;
	set_cursor(active_window, 0x14, 0);
	sub_251d(active_window, dat_506e, 3);
	set_cursor(active_window, x, 0);
	print_message(msg, active_window, 0x12);
	active_window->cx++;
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
		i = get_choice(dat_50be, dat_3598);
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

/* Prompt with message msg and pick a member; -1 = cancel. */
choose_member(msg, flush)
int msg, flush;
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
	get_message(0x7eb, lbl1);
	get_message(0x7ec, lbl2);
	get_message(msg, prompt);
	prompt_msg(msg, 10 - (strlen(prompt) + 6) / 2);
	px = active_window->cx;
	py = active_window->cy;
	if (flush == 0) {
		sub_2b19(active_window);
		sub_2b19(win);
	} else
		sub_2a63();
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
		c = get_choice(dat_50be, dat_3598);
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
						sel -= 2;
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

/* Show str in a row of a window, centred, and wait; snd: with a beep. */
say_row(win, row, str, snd, color)
struct window *win;
int row;
char *str;
int snd, color;
{
	clear_lines(win, 0, row, 0x27, row);
	pause(1);
	set_cursor(win, 20 - (strlen(str) + 1) / 2, row);
	win_puts(win, str, color);
	if (snd)
		play_sound(0);
	pause(dat_4fca);
}

/* Maybe raise skill k of party member n. */
skill_up(n, k, mult)
int n, k, mult;
{
	if (party[n].skill[k] < 100
	    && rnd(party[n].skill[k]) - party[n].f24 * mult <= 0)
		party[n].skill[k]++;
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

/* "Name a b c" centred on line 1 of the event window. */
say_line(n, a, b, c, cn, ca, cb, cc)
int n;
char *a, *b, *c;
int cn, ca, cb, cc;
{
	int gaps;

	sub_02f0(dat_4fb6, 1);
	gaps = (*a ? 1 : 0) + (*b ? 1 : 0) + (*c ? 1 : 0) + 1;
	set_cursor(dat_4fb6,
	    20 - (strlen(party[n].name) + strlen(a) + strlen(b) + strlen(c) + gaps) / 2, 1);
	win_puts(dat_4fb6, party[n].name, cn);
	dat_4fb6->cx++;
	if (*a) {
		win_puts(dat_4fb6, a, ca);
		dat_4fb6->cx++;
	}
	if (*b) {
		win_puts(dat_4fb6, b, cb);
		dat_4fb6->cx++;
	}
	if (*c) {
		win_puts(dat_4fb6, c, cc);
		dat_4fb6->cx++;
	}
}

/* Member n gets condition cond (message msg) unless saved by skill save. */
afflict(n, msg, save, cond)
int n, msg, save, cond;
{
	char buf[80];
	char s1[5], s2[5];

	if (save == 0 || rnd(100) > party[n].resist[save]) {
		if (party[n].f1a1 < cond) {
			party[n].f1a1 = cond;
			if (cond >= 3) {
				party[n].hp = 0;
				party[n].sp = 0;
				play_sound(party[n].sex + 8);
			}
			get_message(msg, buf);
			s1[0] = 0;
			s2[0] = 0;
			say_line(n, buf, s1, s2, 1, 6, 0, 0);
			draw_member(n);
			pause(dat_4fca);
		}
	}
}

/* Member n takes cnt d sides damage. */
hurt(n, cnt, sides)
int n, cnt, sides;
{
	int dmg;
	char a[20], b[20], c[20];

	dmg = roll(mkdice(cnt, sides, 0));
	if (dmg == 0 || party[n].f1a1 >= 3)
		return;
	itoa(dmg, b);
	get_message(0x146f, a);
	get_message(0x1470, c);
	if (party[n].hp < dmg)
		dmg = party[n].hp;
	party[n].hp -= dmg;
	say_line(n, a, b, c, 1, 5, 5, 5);
	draw_member(n);
	if (party[n].hp <= 0) {
		pause(4);
		afflict(n, 0x1490, 0, 3);
	} else {
		play_sound(2);
		pause(dat_4fca);
	}
}

/* Member n gets cnt d sides + base of condition k unless saved. */
add_cond(n, msg, save, k, cnt, sides, base)
int n, msg, save, k, cnt, sides, base;
{
	int x, y, amt;
	char buf[80], s1[80], s2[80];

	if (party[n].f1a1 >= 2)
		return;
	amt = roll(mkdice(cnt, sides, base));
	if (save == 0 || rnd(100) > party[n].resist[save]) {
		if (base == 0xff)
			party[n].cond[k] = 0xff;
		else {
			if (party[n].cond[k] + amt > 250)
				amt = 250 - party[n].cond[k];
			party[n].cond[k] += amt;
		}
		if (k == 5)
			party[n].f1a4 = cnt;
		get_message(msg, buf);
		s1[0] = 0;
		s2[0] = 0;
		say_line(n, buf, s1, s2, 1, 6, 0, 0);
		draw_member(n);
		pause(dat_4fca);
	}
}

/* The chest opens: start the puff and trap picture pic (-1 = none), and name the trap. */
start_trap(who, pic)
int who, pic;
{
	char buf[80];

	puff_step = 0;
	if (pic >= 0) {
		trap_step = 0;
		victim = who;
		trap_pic = pic;
	}
	get_message(0x146b, buf);
	say_row(dat_4fb6, msg_row, buf, 0, 7);
	say_row(dat_4fb6, msg_row, trap_name, 0, 1);
}

/* Trap n goes off on party member who. */
run_trap(n, who)
int n, who;
{
	char buf[80];
	int i;

	sub_02f0(dat_4fb6, 0);
	sub_2a63();
	if (n == 0) {
		get_message(0x146c, buf);
		say_row(dat_4fb6, msg_row, buf, 1, 7);
		return;
	}
	switch (n) {
	case 1:
		start_trap(0, 15);
		for (i = 0; i < nparty; i++)
			hurt(i, game_state_arg + 1, 8);
		break;
	case 2:
		start_trap(0, 16);
		for (i = 0; i < nparty; i++)
			add_cond(i, 0x1485, 10, 3, 10, 10, 50);
		break;
	case 3:
		start_trap(0, -1);
		break;
	case 4:
		start_trap(who, 6);
		hurt(who, 1, 6);
		add_cond(who, 0x1487, 0, 5, game_state_arg + 2, 10, 50);
		break;
	case 5:
		start_trap(0, 2);
		for (i = 0; i < nparty; i++)
			if (rnd(100) > party[i].resist[2])
				switch (rnd(6)) {
				case 0:
					hurt(i, game_state_arg + 1, 8);
					break;
				case 1:
					add_cond(i, 0x1486, 2, 4, 10, 10, 50);
					break;
				case 2:
					add_cond(i, 0x1484, 9, 2, 10, 10, 50);
					break;
				case 3:
					add_cond(i, 0x1485, 4, 3, 10, 10, 50);
					break;
				case 4:
					afflict(i, 0x148c, 11, 3);
					break;
				case 5:
					afflict(i, 0x148f, 11, 2);
					break;
				}
		break;
	case 6:
		start_trap(0, 16);
		for (i = 0; i < nparty; i++) {
			add_cond(i, 0x1491, 11, 9, 10, 10, 50);
			if (rnd(100) > party[i].resist[11] + 75 && party[i].stats[0] > 3
			    && party[i].f1a1 < 3) {
				party[i].stats[0]--;
				get_message(0x1492, buf);
				get_message(0x1493, dat_50f2);
				dat_5142[0] = 0;
				say_line(i, buf, dat_50f2, dat_5142, 1, 5, 5, 0);
				pause(dat_4fca);
			} else if (rnd(100) > party[i].resist[11] + 75 && party[i].stats[3] > 3
			    && party[i].f1a1 < 3) {
				party[i].stats[3]--;
				get_message(0x1492, buf);
				get_message(0x1494, dat_50f2);
				dat_5142[0] = 0;
				say_line(i, buf, dat_50f2, dat_5142, 1, 5, 5, 0);
				pause(dat_4fca);
			}
		}
		break;
	case 7:
		start_trap(0, 16);
		break;
	case 8:
		start_trap(0, 2);
		for (i = 0; i < nparty; i++)
			if (rnd(100) > party[i].resist[11] + 50 && party[i].f1a1 < 3) {
				party[i].maxhp -= rnd(4) + 1;
				if (party[i].maxhp < 1)
					party[i].maxhp = 1;
				if (party[i].hp > party[i].maxhp)
					party[i].hp = party[i].maxhp;
				get_message(0x1492, buf);
				get_message(0x1495, dat_50f2);
				dat_5142[0] = 0;
				say_line(i, buf, dat_50f2, dat_5142, 1, 5, 5, 0);
				pause(dat_4fca);
			}
		break;
	case 9:
		start_trap(0, -1);
		break;
	case 10:
		start_trap(0, 16);
		for (i = 0; i < nparty; i++)
			afflict(i, 0x148f, 11, 2);
		break;
	case 11:
		start_trap(0, 4);
		break;
	case 12:
		do
			i = rnd(nparty);
		while (party[i].f1a1 >= 3);
		start_trap(i, 4);
		get_message(0x1496, buf);
		sub_02f0(dat_4fb6, 1);
		center_text(dat_4fb6, buf, msg_row, 5);
		play_sound(0);
		pause(dat_4fca);
		get_message(0x1497, buf);
		dat_50f2[0] = 0;
		dat_5142[0] = 0;
		say_line(i, buf, dat_50f2, dat_5142, 1, 6, 0, 0);
		pause(dat_4fca);
		hurt(i, game_state_arg + 1, 8);
		if (party[i].f1a1 < 3 && rnd(21) > party[i].stats[7]) {
			get_message(0x1498, buf);
			dat_50f2[0] = 0;
			dat_5142[0] = 0;
			say_line(i, buf, dat_50f2, dat_5142, 1, 6, 0, 0);
			pause(dat_4fca);
			hurt(i, game_state_arg * 2 + 2, 8);
			if (rnd(21) > party[i].stats[7])
				afflict(i, 0x1499, 11, 3);
		}
		get_message(0x149a, buf);
		sub_02f0(dat_4fb6, 1);
		center_text(dat_4fb6, buf, msg_row, 5);
		play_sound(0);
		pause(dat_4fca);
		break;
	case 13:
		start_trap(0, 3);
		for (i = 0; i < nparty; i++) {
			hurt(i, game_state_arg + 1, 8);
			add_cond(i, 0x149b, 5, 8, 10, 10, 50);
		}
		break;
	case 14:
		start_trap(0, 0);
		for (i = 0; i < nparty; i++)
			hurt(i, game_state_arg + 1, 10);
		break;
	case 15:
		start_trap(0, 4);
		for (i = 0; i < nparty; i++)
			afflict(i, 0x148c, 11, 3);
		break;
	}
}

/* Choose one of the chest's possible traps. */
pick_trap(p)
struct chest *p;
{
	int k, tries;

	trap = 0;
	k = rnd(100) + 1;
	tries = 0;
	while (k > 0 && tries < 100) {
		trap++;
		if (trap > 15) {
			trap = 0;
			tries++;
		}
		if (sub_28af(p->traps, trap) == 1)
			k--;
	}
	get_message(trap + 0x14b4, trap_name);
	strcpy(trap_left, trap_name);
}

/* Look at the trap: cnt tries, each right with chance pct. Right and wrong
   letters of its name pile up in letters[]. */
reveal(win, n, cnt, pct)
struct window *win;
int n, cnt, pct;
{
	int i, k, color, p, left;

	for (k = 0; k < nletters && cnt > 0; k++)
		if (letter_ok[k] == 0 && rnd(100) > 50) {
			if (rnd(100) < pct) {
				if ((p = sub_3350(trap_left, letters[k])) >= 0) {
					letter_ok[k] = 1;
					trap_left[p] = '$';
				} else
					letters[k] = '*';
			}
			cnt--;
		}
	while (cnt > 0) {
		left = 0;
		for (i = 0; i < strlen(trap_left); i++)
			if (trap_left[i] != '$')
				left++;
		if (rnd(100) < pct) {
			if (left > 0 && nletters < 18) {
				do
					k = rnd(strlen(trap_left));
				while (trap_left[k] == '$');
				letters[nletters] = trap_left[k];
				letter_ok[nletters] = 1;
				nletters++;
				trap_left[k] = '$';
			}
		} else if (left > 0 && rnd(100) > 50 && nletters < 18) {
			letters[nletters] = rnd(26) + 'A';
			letter_ok[nletters] = 0;
			nletters++;
		}
		cnt--;
	}
	sub_3118(win);
	clear_lines(win, 1, 2, 0x12, 2);
	set_cursor(win, 1, 2);
	if (trap == 0)
		win_puts(win, trap_name, 6);
	else
		for (i = 0; i < nletters; i++) {
			color = letter_ok[i] == 1 ? 6 : 12;
			win_putc(win, letters[i], color);
		}
	sub_31d1(win);
	sub_2b19(win);
}

/* Party member n inspects the chest; thieves are best at it. */
inspect(win, n)
struct window *win;
int n;
{
	int cnt, pct, lvl;

	lvl = party[n].f24 / 5;
	lvl = lvl > 6 ? 6 : lvl;
	if (party[n].klass == 3) {
		cnt = party[n].skill[15] / 10 + lvl - game_state_arg + 5;
		pct = party[n].skill[15] / 2 + lvl + 50 - game_state_arg * 2;
	} else if (party[n].klass == 13 || party[n].klass == 4 || party[n].klass == 6) {
		cnt = party[n].skill[15] / 10 + lvl - game_state_arg + 3;
		pct = party[n].skill[15] / 2 + lvl + 35 - game_state_arg * 3 / 2;
	} else {
		cnt = party[n].skill[15] / 10 + lvl - game_state_arg + 1;
		pct = party[n].skill[15] / 2 + lvl + 15 - game_state_arg;
	}
	if (cnt < 1)
		cnt = 1;
	if (pct < 5)
		pct = 5;
	if (pct > 95)
		pct = 95;
	reveal(win, n, cnt, pct);
}

/* Five trap names around entry pos of list; the middle one is highlighted. */
list_traps(win, pos, active, cnt, list)
struct window *win;
int pos, active, cnt, *list;
{
	register int i;

	draw_frame(win, 0);
	sub_3118(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < cnt) {
			set_cursor(win, 2, i + 2);
			print_message(list[pos + i] + 0x14b4, win, active == 1 && i == 0 ? 6 : 0x12);
			if (active == 1 && i == 0)
				while (win->cx < 0x11)
					win_putc(win, 0x20, 6);
		}
	}
	sub_31d1(win);
	sub_2b19(win);
}

/* Party member n names the trap and tries to disarm it.
   Returns 1 disarmed, 0 nothing happened, -1 it goes off. */
disarm(n, p)
int n;
struct chest *p;
{
	int i, r;
	struct window *win;
	int pct, pos, cnt, list[16];

	if (trap == 0)
		return -1;
	win = open_window(0x14, 0x13, 0x14, 5, 0x19, -5, 0, 0);
	cnt = 0;
	for (i = 0; i < 16; i++)
		if (sub_28af(p->traps, i) == 1) {
			list[cnt] = i;
			cnt++;
		}
	pos = 0;
	sub_0c16(0, win->x + 2, win->y + 2, win->x + 0x13, win->y + 2);
	sub_0c16(1, win->x + 1, win->y, win->x + 1, win->y);
	sub_0c16(2, win->x + 1, win->y + 4, win->x + 1, win->y + 4);
	sub_0c16(3, 0xff, 0, 0, 0);
	do {
		list_traps(win, pos, 1, cnt, list);
		i = get_choice(dat_50be, dat_3598);
		if (dat_4fc4 == 1)
			switch (i) {
			case 0:
				i = 5;
				break;
			case 1:
				i = 2;
				break;
			case 2:
				i = 4;
				break;
			}
		switch (i) {
		case 2:
			if (pos > 0)
				pos--;
			break;
		case 4:
			if (pos + 1 < cnt)
				pos++;
			break;
		}
	} while (i != 5);
	close_window(win, 0);
	if (list[pos] != trap)
		return -1;
	pct = party[n].skill[15] / 2 + party[n].stats[4] / 2 + party[n].f24 - game_state_arg * 2;
	if (party[n].klass == 3) {
		pct += party[n].stats[4] * 3;
		skill_up(n, 15, 3);
	} else if (party[n].klass == 13 || party[n].klass == 4 || party[n].klass == 6) {
		pct += party[n].stats[4] * 2;
		skill_up(n, 15, 2);
	}
	if (pct > 95)
		pct = 95;
	if (pct < 5)
		pct = 5;
	if ((r = rnd(100)) < pct)
		return 1;
	if (100 - (100 - pct) / 3 < r)
		return -1;
	return 0;
}

/* The Knock-Knock spell on the chest; the outcome goes to knock_result. */
knock(win1, win2, n, power)
struct window *win1, *win2;
int n, power;
{
	int r, pct;

	sub_3118(win1);
	sub_3118(win2);
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	sub_02f0(dat_4fb6, 0);
	sub_2a63();
	pct = power * 10 + 50 - game_state_arg * 5;
	if (pct > 95)
		pct = 95;
	if (pct < 5)
		pct = 5;
	if ((r = rnd(100)) < pct) {
		trap = 0;
		knock_result = 1;
		chest_open = 1;
		get_message(0x1472, dat_506e);
		say_row(dat_4fb6, msg_row, dat_506e, 1, 7);
	} else if (100 - (100 - pct) / 3 < r)
		knock_result = -1;
	else {
		knock_result = 0;
		get_message(0x1473, dat_506e);
		say_row(dat_4fb6, msg_row, dat_506e, 1, 7);
	}
	sub_31d1(win1);
	sub_31d1(win2);
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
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

/* Effect of a spell cast at the chest. */
cast_effect(caster, spell, power, target, win1, win2)
int caster, spell, power, target;
struct window *win1, *win2;
{
	int a, b, cnt, pct, lvl;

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
	case 0x27:
		knock(win1, win2, caster, power);
		break;
	case 0x34:
		lvl = party[caster].f24 > 12 ? 12 : party[caster].f24;
		cnt = power + 4;
		pct = power * 5 + 65 - game_state_arg * 2 + lvl;
		if (pct > 95)
			pct = 95;
		reveal(win2, caster, cnt, pct);
		break;
	case 0xa:
		a = roll(mkdice(power * 2, 8, power));
		party[target].sp += a;
		if (party[target].sp > party[target].maxsp)
			party[target].sp = party[target].maxsp;
		draw_member(target);
		break;
	case 0xf:
		a = party[target].cond[3] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[3] = a;
		draw_member(target);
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
		draw_member(target);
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
			draw_member(target);
		}
		break;
	case 0x39:
		a = party[target].cond[7] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[7] = a;
		draw_member(target);
		break;
	case 0x33:
		for (b = 1; b <= 9; b++)
			if (b == 1 || b == 2 || b == 4 || b == 8 || b == 9) {
				a = party[target].cond[b] - power * 2;
				if (a < 0)
					a = 0;
				party[target].cond[b] = a;
			}
		draw_member(target);
		break;
	case 0x40:
		a = roll(mkdice(power, 7, power));
		party[target].hp += a;
		if (party[target].hp > party[target].maxhp)
			party[target].hp = party[target].maxhp;
		draw_member(target);
		break;
	case 0x4d:
		if (party[target].f1a1 == 3 && power * 3 > 0x12 - party[target].stats[3]) {
			party[target].stats[3]--;
			party[target].f1a1 = 0;
			party[target].hp = 1;
			party[target].sp = party[target].maxsp / 10;
			party[target].f26++;
			draw_member(target);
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
		draw_member(caster);
		break;
	case 0x51:
		for (a = 0; a < 6; a++) {
			b = roll(mkdice(power, 10, 0));
			party[caster].f28[a].cur += b;
			if (party[caster].f28[a].cur > party[caster].f28[a].max)
				party[caster].f28[a].cur = party[caster].f28[a].max;
		}
		draw_member(caster);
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
		dat_5038 = win1;
		do {
			if (redraw == 1) {
				dat_501c = 1;
				if (school == -1) {
					dat_5036 = 0xd;
					dat_5034 = 3;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(0xf74, win1, 9);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = -1;
					draw_frame(win2, 1);
				} else {
					dat_5036 = school / 3 * 6 + 1;
					dat_5034 = school % 3 * 2 + 1;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(school + 0xf6e, win1, dat_0004[school]);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = known_spells(n, school, list);
					draw_spell_list(win2, n, school, 0, 0, cnt, list);
				}
				dat_503e[1][0] = 'c';
				dat_503e[1][1] = 0;
				dat_503a[1] = 5;
				dat_503e[0][0] = school + 0x23;
				dat_503e[0][1] = 0;
				dat_503a[0] = 0x11;
				redraw = 0;
			}
			c = get_choice(dat_50be, dat_3598);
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
			dat_501c = -1;
			close_window(win1, 0);
			close_window(win2, 0);
			return -1;
		}
		draw_slot(win1, school);
		pos = 0;
		back = 0;
		dat_5038 = win2;
		dat_5036 = 2;
		dat_5034 = 2;
		strcpy(dat_503e[0], "               ");
		dat_503a[0] = 0;
		sub_0c16(7, win2->x + 1, win2->y, win2->x + 1, win2->y);
		sub_0c16(8, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
		sub_0c16(9, win2->x + 2, win2->y + 2, win2->x + 0x13, win2->y + 2);
		sub_0c16(10, 0xff, 0, 0, 0);
		do {
			dat_501c = 1;
			get_message(list[pos] + 0xfa0, dat_503e[1]);
			dat_503a[1] = dat_0004[school];
			draw_spell_list(win2, n, school, pos, 1, cnt, list);
			cost = dat_00de[list[pos]].cost;
			set_cursor(win1, 0x12, 5);
			if (party[n].f28[school].cur < cost)
				win_puts(win1, "***", dat_0004[school]);
			else
				print_int(win1, cost, 3, dat_0004[school]);
			c = get_choice(dat_50be, dat_3598);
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
					dat_501c = -1;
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
	dat_5038 = win1;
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
			dat_501c = 1;
			if (power == 0) {
				dat_5036 = 0xd;
				dat_5034 = 3;
				dat_503e[1][0] = 'c';
				dat_503e[1][1] = 0;
				dat_503a[1] = 5;
				dat_503e[0][0] = 0x22;
				dat_503e[0][1] = 0;
				dat_503a[0] = 0x11;
				clear_lines(win1, 0xd, 1, 0x14, 1);
				set_cursor(win1, 0xd, 1);
				print_message(0xf74, win1, 9);
				clear_lines(win1, 0x12, 5, 0x14, 5);
			} else {
				dat_5036 = power + 0xe;
				dat_5034 = 3;
				dat_503e[1][0] = power + 0x17;
				dat_503e[1][1] = 0;
				dat_503a[1] = 7;
				dat_503e[0][0] = 0x20;
				dat_503e[0][1] = 0;
				dat_503a[0] = 0;
				set_cursor(win1, 0x12, 5);
				if (party[n].f28[school].cur < cost)
					win_puts(win1, "***", dat_0004[school]);
				else
					print_int(win1, cost, 3, dat_0004[school]);
			}
		}
		c = get_choice(dat_50be, dat_3598);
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
	dat_501c = -1;
	close_window(win1, 0);
	close_window(win2, 0);
	if (power == 0)
		return -1;
	if (dat_00de[spell].target == 1) {
		if ((spell_target = choose_member(0x7ee, 1)) == -1)
			return -1;
	}
	return (power << 8) + spell;
}

/* Party member n casts a spell. */
cast_menu(win1, win2, n)
struct window *win1, *win2;
int n;
{
	int spell, power;

	spell = choose_spell(win2, n);
	dat_501c = -1;
	if (spell != -1) {
		power = spell / 256;
		spell = spell % 256;
		party[n].f28[dat_00de[spell].school].cur -= dat_00de[spell].cost * power;
		cast_effect(n, spell, power, spell_target, win1, win2);
		party[n].sp -= rnd(power) + dat_00de[spell].lvl + power;
		if (party[n].sp < 0) {
			party[n].sp = 0;
			party[n].cond[2] = rnd(6) + 6;
		}
		draw_member(n);
	}
}

/* Weight of item k of member n, counting its charges if it is a stack. */
item_weight(k, n)
int k, n;
{
	int q;

	q = 1;
	if (dat_00cc[party[n].items[k].kind] == 1) {
		q = party[n].items[k].f6[0];
		if (q < 1)
			q = 1;
	}
	return party[n].items[k].weight * q;
}

/* Give loot k to party member n; returns -1 if there's no room. */
take_item(n, k)
int n, k;
{
	int i, id;
	struct itemrec rec;
	struct item *p;
	unsigned char cnt;
	int slot, j, fresh;
	char unused;

	id = loot_id[k];
	db_io(1, &rec, id, 0);
	if (dat_00cc[rec.kind] == 1)
		cnt = loot_count[k];
	else
		cnt = roll(rec.charges);
	fresh = 1;
	slot = party[n].f1ac;
	for (i = party[n].f1ac - 1; i >= 0; i--)
		if (party[n].items[i].id == id && dat_00cc[party[n].items[i].kind] == 1
		    && party[n].items[i].f6[0] + cnt <= 250) {
			slot = i;
			fresh = 0;
		}
	if (slot >= 10) {
		fresh = 2;
		slot = party[n].f1ad + 10;
		for (i = party[n].f1ad - 1; i >= 0; i--) {
			j = i + 10;
			if (party[n].items[j].id == id && dat_00cc[party[n].items[j].kind] == 1
			    && party[n].items[j].f6[0] + cnt <= 250) {
				slot = j;
				fresh = 0;
			}
		}
		if (slot >= 22)
			return -1;
	}
	p = &party[n].items[slot];
	if (fresh > 0) {
		p->f6[0] = 0;
		if (fresh == 1)
			party[n].f1ac++;
		else
			party[n].f1ad++;
	}
	p->id = id;
	p->kind = rec.kind;
	p->glyph = rec.glyph;
	p->weight = rec.weight;
	p->f6[0] += cnt;
	p->f6[1] = 0;
	if (rec.flags & 8)
		p->f6[1] |= 4;
	if (rec.flags & 4)
		p->f6[1] |= 8;
	if (rec.flags & 0x10)
		p->f6[1] |= 0x10;
	if (rec.flags & 0x20)
		p->f6[1] |= 0x20;
	if (rec.flags & 2)
		p->f6[1] |= 0x40;
	party[n].f20 = 0;
	for (i = 0; i < party[n].f1ac; i++)
		party[n].f20 += item_weight(i, n);
	for (i = 0; i < party[n].f1ad; i++)
		party[n].f20 += item_weight(i + 10, n);
	return 0;
}

draw_loot(win, k)
struct window *win;
int k;
{
	set_cursor(win, 1, k);
	sub_251d(win, loot_name[k], 3);
	set_cursor(win, 0x12, k);
	sub_23e3(win, (unsigned char)(loot_icon[k] + 1), 4);
}

put_border(win, x, y, ch)
struct window *win;
int x, y;
unsigned char ch;
{
	set_cursor(win, x, y);
	sub_23e3(win, ch, 1);
}

/* Take entry k off the loot list. */
drop_loot(k)
int k;
{
	int i;

	nloot--;
	for (i = k; i < nloot; i++) {
		loot_id[i] = loot_id[i + 1];
		strcpy(loot_name[i], loot_name[i + 1]);
		loot_count[i] = loot_count[i + 1];
		loot_weight[i] = loot_weight[i + 1];
		loot_icon[i] = loot_icon[i + 1];
		loot_quest[i] = loot_quest[i + 1];
	}
}

/* Hand out the items; the player leaves the rest behind. */
share_loot()
{
	int i, u1, who, c, sel;
	struct window *win1, *win2;
	int px, py;
	char lbl[10];
	int u2, quest;

	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
	sub_0a42(dat_4fb2, 0);
	win1 = open_window(0, 0x13, 0x13, 5, 0x14, -4, 0, 0);
	sub_32be(win1, 0x20, 3, 0);
	win2 = open_window(0x14, 0x13, 0x14, 5, 0x15, -5, 0, 0);
	sub_32be(win2, 0x20, 3, 0);
	sub_3118(win1);
	set_cursor(win1, 2, 1);
	print_message(0x13ee, win1, 0x12);
	win1->cx++;
	px = win1->cx;
	py = win1->cy;
	get_message(0x13ef, lbl);
	sub_251d(win1, lbl, 3);
	put_border(win1, 1, 2, 0x11);
	put_border(win1, 0x12, 2, 0x13);
	put_border(win1, 1, 4, 6);
	put_border(win1, 0x12, 4, 8);
	for (i = 2; i < 0x12; i++) {
		put_border(win1, i, 2, 0x12);
		put_border(win1, i, 4, 7);
	}
	put_border(win1, 1, 3, 4);
	put_border(win1, 0x12, 3, 5);
	clear_lines(win1, 2, 3, 0x11, 3);
	sub_31d1(win1);
	sel = 0;
	do {
		while (sel >= nloot)
			sel--;
		prompt_msg(0x13ed, 2);
		sub_3118(win2);
		sub_32be(win2, 0x20, 3, 0);
		for (i = 0; i < nloot; i++) {
			draw_loot(win2, i);
			sub_0c16(i, win2->x + 1, win2->y + i, win2->x + 0x13, win2->y + i);
		}
		sub_31d1(win2);
		sub_0c16(nloot, win1->x + px, win1->y + py,
		    strlen(lbl) + win1->x + px - 1, win1->y + py);
		sub_0c16(nloot + 1, 0xff, 0, 0, 0);
		sub_2a63();
		do {
			if (sel == -1) {
				if (dat_0846 == 0) {
					set_cursor(win1, px, py);
					win_puts(win1, lbl, -3);
				}
				clear_lines(win1, 2, 3, 0x11, 3);
			} else {
				set_cursor(win2, 0x15, sel);
				win_puts(win2, loot_name[sel], -3);
				set_cursor(win1, 2, 3);
				print_message(0x13f0, win1, 11);
				set_cursor(win1, 12, 3);
				print_int(win1, loot_weight[sel] / 10, 4, 3);
				win_putc(win1, '.', 3);
				print_int(win1, loot_weight[sel] % 10, 1, 3);
			}
			c = get_choice(dat_50be, dat_3598);
			if (dat_4fc4 == 1) {
				if (c == sel)
					c = 5;
				else {
					if (sel != -1)
						draw_loot(win2, sel);
					sel = c < nloot ? c : -1;
					c = sel == -1 ? 5 : 0;
				}
			} else
				switch (c) {
				case 1:
					if (sel != -1) {
						draw_loot(win2, sel);
						sel = -1;
					}
					break;
				case 2:
					if (sel == -1) {
						set_cursor(win1, px, py);
						sub_251d(win1, lbl, 3);
						sel = 0;
					} else {
						draw_loot(win2, sel);
						if (sel > 0)
							sel--;
						else
							sel = -1;
					}
					break;
				case 3:
					if (sel == -1) {
						set_cursor(win1, px, py);
						sub_251d(win1, lbl, 3);
						sel = 0;
					}
					break;
				case 4:
					if (sel == -1) {
						set_cursor(win1, px, py);
						sub_251d(win1, lbl, 3);
						sel = 0;
					} else {
						draw_loot(win2, sel);
						if (sel + 1 < nloot)
							sel++;
						else
							sel = -1;
					}
					break;
				}
		} while (c != 5);
		if (sel != -1 && (who = choose_member(0x13f1, 0)) != -1 && loot_id[sel] > 0) {
			if (take_item(who, sel) != -1)
				drop_loot(sel);
			else {
				prompt_msg(0x13f4, 6);
				sub_2b19(active_window);
				play_sound(0);
				pause(dat_4fca);
			}
		}
		if (sel == -1) {
			quest = 0;
			for (i = 0; i < nloot; i++)
				if (loot_quest[i] == 1)
					quest = 1;
			if (quest == 1) {
				prompt_msg(0x13f5, 1);
				sub_2b19(active_window);
				play_sound(0);
				pause(dat_4fca);
			}
		}
	} while (nloot > 0 && (sel != -1 || quest == 1));
	close_window(win2, 0);
	close_window(win1, 0);
	sub_3118(active_window);
	sub_3118(dat_4fb2);
}

/* The maze event's flags change once its treasure is taken. */
loot_flags()
{
	int bits, k;

	bits = dat_4fa8->bits[dat_4ee8];
	if (dat_4fa8->delay[dat_4ee8] > 0)
		show_text(dat_4fa8->delay[dat_4ee8], 0);
	k = sub_2962(bits, 0, 8);
	sub_2881(dat_4eec[game_state_arg], k, 0);
	if (sub_2962(bits, 11, 1) == 1)
		sub_2881(scen_hdr[game_state_arg], k, 0);
	if ((k = sub_2962(bits, 9, 2)) > 0) {
		sub_2881(dat_4eec[game_state_arg], dat_4fa8->flag[dat_4ee8], 1);
		if (k > 1)
			sub_2881(scen_hdr[game_state_arg], dat_4fa8->flag[dat_4ee8], 1);
	}
}

/* 1 if member n can act; else beeps. */
can_act(n)
int n;
{
	int ok;

	ok = 1;
	if (party[n].f1a1 != 0)
		ok = 0;
	if (party[n].cond[2] > 0 || party[n].cond[3] > 0)
		ok = 0;
	if (ok == 0)
		play_sound(0);
	return ok;
}

close_panels(win1, win2)
struct window *win1, *win2;
{
	close_window(win2, 0);
	close_window(win1, 0);
	sub_3118(active_window);
	sub_3118(dat_4fb2);
}

/* The chest menu. Returns 0 once it's open, -1 if the party leaves it. */
open_chest(p)
struct chest *p;
{
	int i, u1, who, c;
	struct window *win1, *win2;
	int u2, u3, u4, u5;
	int avail[6], tried[6];
	char buf[80];

	chest_frame = 0;
	switch (p->pic) {
	case 0:
		chest_pic = -1;
		break;
	case 1:
		chest_pic = 0;
		break;
	case 2:
		chest_pic = 1;
		break;
	}
	pick_trap(p);
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
	sub_0a42(dat_4fb2, 0);
	win1 = open_window(0, 0x13, 0x13, 5, 0x14, -4, 0, 0);
	sub_32be(win1, 0x20, 3, 0);
	win2 = open_window(0x14, 0x13, 0x14, 5, 0x15, -5, 0, 0);
	sub_32be(win2, 0x20, 3, 0);
	sub_3118(win2);
	set_cursor(win2, 4, 0);
	print_message(0x146a, win2, 0x12);
	put_border(win2, 0, 1, 0x11);
	put_border(win2, 0x13, 1, 0x13);
	put_border(win2, 0, 3, 6);
	put_border(win2, 0x13, 3, 8);
	for (i = 1; i < 0x13; i++) {
		put_border(win2, i, 1, 0x12);
		put_border(win2, i, 3, 7);
	}
	put_border(win2, 0, 2, 4);
	put_border(win2, 0x13, 2, 5);
	clear_lines(win2, 1, 2, 0x12, 2);
	sub_31d1(win2);
	nletters = 0;
	for (i = 0; i < 20; i++) {
		letters[i] = 0;
		letter_ok[i] = 0;
	}
	for (i = 0; i < nparty; i++)
		tried[i] = 0;
	for (i = 0; i <= 4; i++)
		avail[i] = 1;
	avail[5] = -1;
	while (1) {
		prompt_msg(0x1450, 2);
		sub_32be(win1, 0x20, 3, 0);
		sub_2a63();
		c = menu(win1, 0x1451, avail, 2, 1, 10, 3, 5, 0);
		switch (c) {
		case 2:
			if ((who = choose_member(0x1469, 0)) != -1 && can_act(who)) {
				chest_open = 1;
				close_panels(win1, win2);
				run_trap(trap, who);
				return 0;
			}
			break;
		case 0:
			if ((who = choose_member(0x1467, 0)) != -1) {
				if (tried[who] == 0) {
					if (can_act(who)) {
						inspect(win2, who);
						tried[who] = 1;
					}
				} else
					play_sound(0);
			}
			break;
		case 1:
			if ((who = choose_member(0x1464, 0)) != -1 && can_act(who)) {
				i = disarm(who, p);
				sub_3118(win1);
				sub_3118(win2);
				sub_3118(active_window);
				sub_3118(dat_4fb2);
				sub_02f0(dat_4fb6, 0);
				sub_2a63();
				if (i == 1) {
					chest_open = 1;
					get_message(0x146d, buf);
					say_row(dat_4fb6, msg_row, buf, 1, 7);
					close_panels(win1, win2);
					return 0;
				}
				if (i == -1) {
					chest_open = 1;
					close_panels(win1, win2);
					run_trap(trap, who);
					return 0;
				}
				get_message(0x146e, buf);
				say_row(dat_4fb6, msg_row, buf, 1, 7);
				sub_31d1(win1);
				sub_31d1(win2);
				sub_31d1(active_window);
				sub_31d1(dat_4fb2);
			}
			break;
		case 3:
			if ((who = choose_member(0x1468, 0)) != -1 && can_act(who)) {
				knock_result = 0;
				cast_menu(win1, win2, who);
				if (knock_result == 1) {
					chest_open = 1;
					close_panels(win1, win2);
					return 0;
				}
				if (knock_result == -1) {
					chest_open = 1;
					close_panels(win1, win2);
					run_trap(trap, who);
					return 0;
				}
			}
			break;
		case 4:
			close_panels(win1, win2);
			return -1;
		}
	}
}

/* Roll treasure dat_43c4, open its chest and share it out. */
treasure()
{
	int i, n;
	struct chest rec;
	struct itemrec item;
	int cnt;
	long gold, exp;
	int amt;
	char note[20];
	int u1, u2;

	db_io(7, &rec, dat_43c4, 0);
	dat_43c4 = -1;
	if (rec.pic > 0) {
		msg_row = 1;
		if (open_chest(&rec) == -1)
			return;
		sub_02f0(dat_4fb6, 0);
	}
	if (dat_4fce == 0x15)
		loot_flags();
	sub_2a63();
	gold = 0;
	exp = 0;
	nloot = 0;
	for (i = 0; i < 6; i++)
		if (rnd(100) < rec.loot[i].pct)
			switch (rec.loot[i].kind) {
			case 1:
				amt = rnd(rec.loot[i].a - rec.loot[i].b) + rec.loot[i].b;
				gold += amt;
				break;
			case 4:
				exp += (long)rec.loot[i].a * rec.loot[i].b;
				break;
			case 2:
				if ((loot_id[nloot] = rnd(rec.loot[i].b) + rec.loot[i].a) > 0)
					nloot++;
				break;
			}
	cnt = 0;
	for (i = 0; i < nparty; i++)
		if (party[i].f1a1 == 0)
			cnt++;
	if (cnt == 0) {
		game_state = 8;
		return;
	}
	gold = gold / cnt;
	for (i = 0; i < nloot; i++) {
		get_message(0x138c, dat_506e);
		get_message(0x138d, loot_name[i]);
		if (loot_id[i] > 0) {
			db_io(1, &item, loot_id[i], 0);
			str_subst(loot_name[i], item.name, '^');
			if (dat_00cc[item.kind] == 1)
				loot_count[i] = (unsigned char)roll(item.charges);
			else
				loot_count[i] = 1;
			loot_weight[i] = loot_count[i] * item.weight;
			loot_icon[i] = item.glyph;
			loot_quest[i] = item.flags & 2 ? 1 : 0;
			switch (item.kind) {
			case 12:
				get_message(0x138e, note);
				break;
			case 13:
				get_message(0x138f, note);
				break;
			case 16:
				get_message(0x1390, note);
				break;
			default:
				note[0] = 0;
				break;
			}
		}
		itoa(loot_count[i], dat_5142);
		str_subst(loot_name[i], dat_5142, '$');
		str_subst(dat_506e, loot_name[i], '%');
		str_subst(dat_506e, note, '@');
		n = strlen(dat_506e);
		while (n > 0 && dat_506e[n - 1] == ' ') {
			dat_506e[n - 1] = 0;
			n--;
		}
		say_row(dat_4fb6, msg_row, dat_506e, 1, 1);
	}
	if (gold > 0) {
		get_message(0x138a, dat_506e);
		ltoa(gold, dat_50f2);
		str_subst(dat_506e, dat_50f2, '$');
		say_row(dat_4fb6, msg_row, dat_506e, 0, 5);
	}
	if (exp > 0) {
		get_message(0x138b, dat_506e);
		ltoa(exp, dat_50f2);
		str_subst(dat_506e, dat_50f2, '$');
		say_row(dat_4fb6, msg_row, dat_506e, 1, 4);
	}
	for (i = 0; i < nparty; i++)
		if (party[i].f1a1 == 0) {
			party[i].exp += exp;
			party[i].gold += gold;
		}
	if (nloot > 0)
		share_loot();
	chest_open = 0;
	show_chest();
	pause(2);
}

/* Divide the fight's experience among the members able to act. */
share_exp()
{
	int i, cnt;
	long each;

	cnt = 0;
	for (i = 0; i < nparty; i++)
		if (party[i].f1a1 == 0)
			cnt++;
	each = dat_43c6 / cnt;
	get_message(0x1389, dat_506e);
	ltoa(each, dat_50f2);
	str_subst(dat_506e, dat_50f2, '$');
	say_row(dat_4fb6, 2, dat_506e, 0, 6);
	for (i = 0; i < nparty; i++)
		if (party[i].f1a1 == 0)
			party[i].exp += each;
}

/* After a won fight. */
won_fight()
{
	int unused;

	chest_pic = -1;
	dat_5280 = 2;
	msg_row = 2;
	get_message(0x1388, dat_506e);
	get_message(0x13ec, dat_50be);
	dat_502c = 0;
	sub_280c();
	sub_3118(dat_4fb0);
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	sub_02f0(dat_4fb6, 0);
	sub_2a63();
	say_row(dat_4fb6, 0, dat_506e, 1, 3);
	if (dat_43c6 > 0)
		share_exp();
	if (dat_43c4 != -1) {
		dat_4fce = 15;
		treasure();
	}
}

/* Treasure found in the maze. */
chest_ev()
{
	int unused;

	chest_pic = -1;
	dat_5280 = 2;
	msg_row = 1;
	get_message(0x13ec, dat_50be);
	dat_502c = 0;
	sub_280c();
	sub_3118(dat_4fb0);
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	sub_02f0(dat_4fb6, 0);
	if (dat_43c4 != -1) {
		dat_4fce = 0x15;
		treasure();
	}
	dat_4ee8++;
}
