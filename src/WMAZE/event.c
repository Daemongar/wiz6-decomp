/* WMAZE: maze events (CS:98d7-dbd0) */
/* udata: 0x501a */
#include "wiz.h"
#include "maze.h"

extern int dat_3304, dat_3306;
extern long dat_07d2[], dat_080a[];
extern char scen_hdr[][10];
extern int dat_5036, anim_frame;

/* Copy the current map and its events back to far memory. */
store_maze()
{
	movmem(dat_4eec[game_state_arg], scen_hdr[game_state_arg], 10);
	far_move((char far *)dat_4faa, dat_07d2[game_state_arg], dat_3304);
	far_move((char far *)dat_4fa8, dat_080a[game_state_arg], dat_3306);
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

/* Maybe raise skill k of party member n. */
skill_up(n, k, mult)
int n, k, mult;
{
	if (party[n].skill[k] < 100
	    && rnd(party[n].skill[k]) - party[n].f24 * mult <= 0)
		party[n].skill[k]++;
}

/* Wait for a key, animating the view. */
get_key(n)
int n;
{
	while (sub_2643(n) == 0) {
		if (dat_5036 == 0) {
			anim_frame = (anim_frame + 1) % 2;
			show_maze();
		} else
			sub_4655();
		dat_5036 = (dat_5036 + 1) % 10;
	}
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

extern struct window *dat_522a;
extern int dat_522c, dat_4fca;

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
			if (dat_5036 == 0) {
				anim_frame = (anim_frame + 1) % 2;
				show_maze();
				if (blink < 2) {
					set_cursor(dat_522a, 0x27, 4);
					win_putc(dat_522a, ' ', 1);
				} else {
					set_cursor(dat_522a, 0x27, 4);
					sub_23e3(dat_522a, 0x7e, 1);
				}
				blink = (blink + 1) % 4;
			} else
				sub_4655();
			dat_5036 = (dat_5036 + 1) % 10;
		}
	} while (sub_2724(1) != 13);
}

sub_9cde(f)
int f;
{
	if (f == 1)
		sub_533b(dat_4fca);
	else {
		wait_enter();
		sub_02f0(dat_522a, 1);
		dat_522c = 0;
	}
}

extern int dat_522e, dat_5230, dat_0002, msg_missing;
extern struct window *active_window, *dat_4fb2;
struct window *open_window();

/* One line of event text; control codes:
   ! newline  % pause  # skip 2  & skip  ] clear  @ wait  ~n sound n.
   A line starting with $ is flush left, ^ lines up with the last one. */
print_text(s, f)
unsigned char *s;
int f;
{
	int x, k;

	while ((k = sub_3350("!%#&]@~", *s)) >= 0) {
		switch (k) {
		case 0:
			s++;
			dat_522c++;
			break;
		case 1:
			s++;
			sub_533b(dat_4fca);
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
			sub_02f0(dat_522a, 1);
			dat_522c = 0;
			break;
		case 5:
			s++;
			sub_9cde(0);
			break;
		case 6:
			s++;
			if (*s >= 14) {
				if (*s != cur_music)
					load_music(*s);
				play_sound(14);
			} else
				play_sound(*s);
			s++;
			break;
		}
	}
	if (dat_522c > 4)
		sub_9cde(0);
	x = 20 - (strlen(s) + 1) / 2;
	switch (*s) {
	case '$':
		s++;
		x = 0;
		break;
	case '^':
		s++;
		x = dat_522e;
		break;
	}
	set_cursor(dat_522a, x, dat_522c);
	dat_522e = x;
	dat_522c++;
	win_puts(dat_522a, s, dat_0002);
}

/* Show messages msg, msg+1, ... until one is missing. */
show_text(msg, f)
int msg, f;
{
	char buf[80];

	dat_522e = 0;
	dat_522c = 0;
	dat_5230 = 1;
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	dat_522a = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 1);
	do {
		get_message(msg, buf);
		if (msg_missing == 0) {
			print_text(buf, f);
			msg++;
		}
	} while (msg_missing == 0);
	sub_9cde(f);
	close_window(dat_522a, 0);
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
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

/* A random i in 0..3 with open[i] != 0. */
pick_open(open)
int *open;
{
	int i;

	i = rnd(4);
	while (open[i] == 0)
		i = (i + 1) % 4;
	return i;
}

extern int dat_4ee8, dat_4f9a, dat_4f9c, dat_4f9e, dat_4fa0, dat_4fa2, dat_4fa4;
extern int dat_4f8c, dat_4f8e, dat_4f90, dat_4f92, dat_4f94, dat_4f96, dat_5232;

/* Spinner / slide event dat_4ee8. */
spinner()
{
	int i, j;
	int open[4];
	int bits, count, dist, turns, dir, spin, step, random, pause;

	if (dat_4fa8->msg[dat_4ee8] > 0) {
		sub_53e5(dat_4fa8->msg[dat_4ee8]);
		sub_533b(dat_4fca);
		sub_09fb(active_window, 1);
	}
	pause = dat_4fa8->delay[dat_4ee8];
	bits = dat_4fa8->bits[dat_4ee8];
	for (i = 0; i < 4; i++)
		open[i] = sub_2962(bits, i + 8, 1);
	count = sub_2962(bits, 0, 8);
	dist = dat_4fa8->f630[dat_4ee8];
	spin = sub_2962(bits, 12, 1);
	step = sub_2962(bits, 13, 1) == 1 ? 1 : -1;
	random = sub_2962(bits, 14, 1);
	for (i = 0; i < count; i++) {
		dir = pick_open(open);
		if (spin == 1 && dir != dat_4f9a) {
			if (step == 1)
				turns = (dir - dat_4f9a + 4) % 4;
			else
				turns = (dat_4f9a - dir + 4) % 4;
			if (dist == 0)
				turns--;
			for (j = 0; j < turns; j++) {
				sub_533b(pause);
				dat_4f9a = (dat_4f9a + step + 4) % 4;
				show_maze();
			}
		}
		sub_533b(pause);
		dat_4f9a = dir;
		if (dist > 0) {
			dat_4f96 = dat_4fa4;
			dat_4f94 = dat_4fa2;
			dat_4f92 = dat_4fa0;
			dat_4f90 = dat_4f9e;
			dat_4f8e = dat_4f9c;
			dat_4f8c = dat_4f9a;
			if (random == 1)
				sub_55ef(dat_4f9a, rnd(dist) + 1);
			else
				sub_55ef(dat_4f9a, dist);
			if (locate(&dat_4fa0, &dat_4f9e, &dat_4f9c, dat_4fa4, dat_4fa2) == 1) {
				sub_5404(0x7e6, 4);
				return;
			}
			dat_4ee8 = dat_4fa8->first[dat_4f9c];
			dat_5232 = 0;
		}
		show_maze();
	}
	sub_533b(pause);
}

/* Set event dat_4ee8's flag: n > 0 in the map, n > 1 in the save too. */
set_flag(n)
int n;
{
	if (n > 0 && dat_4fa8->flag[dat_4ee8] > 0) {
		sub_2881(dat_4eec[game_state_arg], dat_4fa8->flag[dat_4ee8], 1);
		if (n > 1)
			sub_2881(scen_hdr[game_state_arg], dat_4fa8->flag[dat_4ee8], 1);
	}
}

extern int dat_5034, dat_503e;

/* Teleport to the square packed in event dat_4ee8. */
teleport()
{
	int bits, z;

	bits = dat_4fa8->bits[dat_4ee8];
	set_flag(sub_2962(bits, 10, 2));
	dat_4fa0 = sub_2962(bits, 0, 3);
	dat_4f9e = sub_2962(bits, 3, 3);
	dat_4f9c = sub_2962(bits, 6, 4);
	z = dat_4fa8->f630[dat_4ee8];
	if (z == 99)
		z = -1;
	dat_4fa4 = dat_4faa->ox[dat_4f9c] + dat_4fa0;
	dat_4fa2 = dat_4faa->oy[dat_4f9c] + dat_4f9e;
	dat_4ee8 = dat_4fa8->first[dat_4f9c];
	dat_5232 = 0;
	if (z == game_state_arg)
		show_maze();
	else {
		store_maze();
		sub_4937(z);
		if (game_state_arg >= 0)
			show_maze();
		dat_5034 = 1;
	}
}

warp_ev()
{
	int m;

	m = dat_4fa8->msg[dat_4ee8];
	switch (m) {
	case 0:
	case 1:
		teleport();
		break;
	case 2:
		sub_53e5(0x804);
		play_sound(8);
		sub_533b(dat_4fca / 4);
		dat_503e = 1;
		teleport();
		break;
	case 4:
	case 5:
	case 6:
		play_sound(8);
		teleport();
		break;
	}
}

sub_a385()
{
}

extern int dat_4f8a, dat_43c4;

/* A fixed encounter. */
fight_ev()
{
	int bits, x;

	bits = dat_4fa8->bits[dat_4ee8];
	if (sub_2962(bits, 14, 1) == 1) {
		dat_4f8a = sub_2962(bits, 12, 2);
		if (dat_4f8a != dat_4f9a)
			return;
	}
	if (dat_4fa8->msg[dat_4ee8] > 0)
		show_text(dat_4fa8->msg[dat_4ee8], 0);
	if (sub_2962(bits, 8, 1) == 1)
		return;
	dat_43c4 = dat_4fa8->f630[dat_4ee8];
	game_state = 0x15;
}

/* Member n notices something. */
notice(n)
int n;
{
	char buf[80];

	dat_5230 = 1;
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	dat_522a = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	sub_2a63();
	get_message(0x7f8, buf);
	str_subst(buf, party[n].name, '^');
	set_cursor(dat_522a, 20 - (strlen(buf) + 1) / 2, 1);
	win_puts(dat_522a, buf, 5);
	play_sound(0);
	sub_533b(dat_4fca);
	close_window(dat_522a, 0);
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
}

extern int dat_4ed0, dat_4ed2, dat_4f86;

/* Does anyone spot the secret here? */
search()
{
	int i, k;
	int tried[6];

	if (dat_4ed0 > 0 && rnd(100) < dat_4ed2)
		dat_4f86 = 1;
	for (i = 0; i < nparty; i++)
		tried[i] = 0;
	for (i = 0; i < nparty; i++) {
		do
			k = rnd(nparty);
		while (tried[k] != 0);
		tried[k] = 1;
		if (party[k].f1a1 != 0 || party[k].cond[2] != 0 || party[k].cond[3] != 0)
			;
		else if (rnd(game_state_arg * 10 + 0x6e) < party[k].skill[0xb]) {
			notice(k);
			return;
		}
	}
}

extern int dat_4ee0[];

/* Walls/doors event: sets the four sides from the event bits. */
wall_ev()
{
	int i, any, b;

	if (dat_4fa8->msg[dat_4ee8] > 0)
		show_text(dat_4fa8->msg[dat_4ee8], 0);
	any = 0;
	for (i = 0; i < 4; i++) {
		dat_4ee0[i] = sub_2962(dat_4fa8->bits[dat_4ee8], i * 2, 2);
		if (sub_2962(dat_4fa8->bits[dat_4ee8], i * 2 + 8, 2) == 2)
			any = 1;
	}
	if (any)
		search();
	b = dat_4fa8->f630[dat_4ee8];
	set_flag(sub_2962(b, 5, 2));
}

sub_a68d()
{
}

/* 2-bit field i of bits. */
field2(bits, i)
int bits, i;
{
	return sub_2962(bits, i * 2, 2);
}

/* Change the walls round a square given in the event bits. */
walls_ev()
{
	int cell, bits, x, y, z, lx, ly, show, fl;

	bits = dat_4fa8->bits[dat_4ee8];
	lx = sub_2962(bits, 0, 3);
	ly = sub_2962(bits, 3, 3);
	z = sub_2962(bits, 6, 4);
	show = sub_2962(bits, 10, 1);
	fl = sub_2962(bits, 11, 2);
	x = dat_4faa->ox[z] + lx;
	y = dat_4faa->oy[z] + ly;
	bits = dat_4fa8->f630[dat_4ee8];
	cell = z * 64 + ly * 8 + lx;
	sub_28da(dat_4faa->seen, cell, 2, field2(bits, 0));
	sub_28da(dat_4faa->f120, cell, 2, field2(bits, 1));
	if (locate(&lx, &ly, &z, x, y - 1) == 0) {
		cell = z * 64 + ly * 8 + lx;
		sub_28da(dat_4faa->seen, cell, 2, field2(bits, 2));
	}
	if (locate(&lx, &ly, &z, x - 1, y) == 0) {
		cell = z * 64 + ly * 8 + lx;
		sub_28da(dat_4faa->f120, cell, 2, field2(bits, 3));
	}
	if (show == 1)
		show_maze();
	if (dat_4fa8->msg[dat_4ee8] > 0)
		play_sound(dat_4fa8->msg[dat_4ee8]);
	set_flag(fl);
}

/* Set, clear or toggle a flag when two others both equal a value. */
switch_ev()
{
	int bits, flag, want, lvl;

	if (dat_4fa8->f630[dat_4ee8] > 0)
		play_sound(dat_4fa8->f630[dat_4ee8]);
	bits = dat_4fa8->bits[dat_4ee8];
	want = sub_2962(bits, 15, 1);
	if (sub_28af(dat_4eec[game_state_arg], dat_4fa8->msg[dat_4ee8]) != want
	    || sub_28af(dat_4eec[game_state_arg], dat_4fa8->delay[dat_4ee8]) != want)
		return;
	flag = sub_2962(bits, 0, 8);
	lvl = sub_2962(bits, 8, 4);
	switch (sub_2962(bits, 12, 2)) {
	case 0:
		sub_2881(dat_4eec[lvl], flag, 0);
		break;
	case 1:
		sub_2881(dat_4eec[lvl], flag, 1);
		break;
	case 2:
		sub_2881(dat_4eec[lvl], flag, (sub_28af(dat_4eec[lvl], flag) + 1) % 2);
		break;
	}
	if (sub_2962(bits, 14, 1) == 1)
		sub_2881(scen_hdr[lvl], flag, sub_28af(dat_4eec[lvl], flag));
}

/* "Name a b c" centred on line 1 of the event window. */
say_line(n, a, b, c, cn, ca, cb, cc)
int n;
char *a, *b, *c;
int cn, ca, cb, cc;
{
	int gaps;

	sub_02f0(dat_522a, 0);
	sub_2a63();
	gaps = (*a ? 1 : 0) + (*b ? 1 : 0) + (*c ? 1 : 0) + 1;
	set_cursor(dat_522a,
	    20 - (strlen(party[n].name) + strlen(a) + strlen(b) + strlen(c) + gaps) / 2, 1);
	win_puts(dat_522a, party[n].name, cn);
	dat_522a->cx++;
	if (*a) {
		win_puts(dat_522a, a, ca);
		dat_522a->cx++;
	}
	if (*b) {
		win_puts(dat_522a, b, cb);
		dat_522a->cx++;
	}
	if (*c) {
		win_puts(dat_522a, c, cc);
		dat_522a->cx++;
	}
}

/* Member n gets condition cond (message msg) unless saved by skill save. */
afflict(n, msg, save, cond)
int n, msg, save, cond;
{
	char buf[80];
	char s1[5], s2[5];

	if (save == 0 || rnd(100) > party[n].skill[save + 0x1e]) {
		if (party[n].f1a1 < cond) {
			party[n].f1a1 = cond;
			if (cond >= 3) {
				party[n].hp = 0;
				party[n].sp = 0;
				play_sound(party[n].race + 8);
			}
			get_message(msg, buf);
			s1[0] = 0;
			s2[0] = 0;
			say_line(n, buf, s1, s2, 1, 6, 0, 0);
			draw_member(n);
			sub_533b(dat_4fca);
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
		sub_533b(2);
		afflict(n, 0x1490, 0, 3);
	} else {
		play_sound(2);
		sub_533b(dat_4fca);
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
	if (save == 0 || rnd(100) > party[n].skill[save + 0x1e] - cnt * 3) {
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
		sub_533b(dat_4fca);
	}
}

extern int dat_4edc;

/* A trap: damage and conditions for the party. */
trap_ev()
{
	int i, kind, bits, cnt, sides, save, nosave, chk;
	char buf[80];

	bits = dat_4fa8->bits[dat_4ee8];
	if (sub_2962(bits, 8, 4) == 4) {
		sub_5404(10000, 4);
		return;
	}
	dat_5230 = 1;
	if (dat_4fa8->f630[dat_4ee8] > 0) {
		if (dat_4fa8->f630[dat_4ee8] >= 14) {
			if (dat_4fa8->f630[dat_4ee8] != cur_music)
				load_music(dat_4fa8->f630[dat_4ee8]);
			play_sound(14);
		} else
			play_sound(dat_4fa8->f630[dat_4ee8]);
	}
	if (dat_4fa8->msg[dat_4ee8] > 0)
		show_text(dat_4fa8->msg[dat_4ee8], 0);
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	dat_522a = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	kind = sub_2962(bits, 8, 4);
	sides = sub_2962(bits, 0, 4);
	cnt = sub_2962(bits, 4, 4);
	chk = sub_2962(bits, 12, 1);
	nosave = sub_2962(bits, 15, 1);
	if (chk != 0 && dat_4edc > 0) {
		nosave = 1;
		get_message(0x808, buf);
		sub_02f0(dat_522a, 0);
		sub_2a63();
		set_cursor(dat_522a, 20 - (strlen(buf) + 1) / 2, 1);
		win_puts(dat_522a, buf, 6);
		play_sound(0);
		sub_533b(dat_4fca);
	}
	save = dat_4fa8->delay[dat_4ee8];
	for (i = 0; i < nparty; i++) {
		if (rnd(0x36) > party[i].f130 - cnt) {
			if (nosave == 0 && (save == 0
			    || rnd(100) > party[i].skill[save + 0x1e] - cnt * 3))
				hurt(i, cnt, sides);
			if (kind > 0) {
				if (kind < 6)
					afflict(i, kind + 0x148d, save, kind);
				else
					add_cond(i, kind + 0x147c, save, kind - 6, cnt, 10, cnt);
			}
		}
	}
	set_flag(sub_2962(dat_4fa8->bits[dat_4ee8], 13, 2));
	close_window(dat_522a, 0);
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
}

/* Show the event's text. */
msg_ev()
{
	int bits;

	bits = dat_4fa8->bits[dat_4ee8];
	if (sub_2962(bits, 6, 1) == 1) {
		dat_4f8a = sub_2962(bits, 4, 2);
		if (dat_4f8a != dat_4f9a)
			return;
	}
	show_text(dat_4fa8->msg[dat_4ee8], sub_2962(dat_4fa8->bits[dat_4ee8], 2, 1));
	set_flag(sub_2962(dat_4fa8->bits[dat_4ee8], 0, 2));
}

extern int *dat_4f84, dat_4338, dat_4354;

/* Start a set or random encounter. */
encounter_ev()
{
	if (sub_2962(dat_4fa8->bits[dat_4ee8], 3, 1) == 1)
		*dat_4f84 = sub_467b(dat_4fa8->f630[dat_4ee8]);
	else
		*dat_4f84 = dat_4fa8->f630[dat_4ee8];
	dat_4338 = 1;
	dat_4354 = 1;
	game_state = 10;
	set_flag(sub_2962(dat_4fa8->bits[dat_4ee8], 4, 2));
	dat_4ee8++;
}

/* Meet a character. */
npc_ev()
{
	int bits;

	bits = dat_4fa8->bits[dat_4ee8];
	if (sub_2962(bits, 2, 1) == 1) {
		dat_4f8a = sub_2962(bits, 0, 2);
		if (dat_4f8a != dat_4f9a)
			return;
	}
	*dat_4f84 = dat_4fa8->f630[dat_4ee8];
	dat_4338 = 1;
	game_state = 0x12;
	dat_4ee8++;
}

/* Open (on == 0) or close the door at x, y; with force != 1 only an
   existing door / an empty side. */
set_door(x, y, dir, on, force)
int x, y, dir, on, force;
{
	int cell, lx, ly, z;

	if (locate(&lx, &ly, &z, x, y) == 0) {
		cell = z * 64 + ly * 8 + lx;
		if (on == 0) {
			if (force == 1 || sub_2925(dat_4faa->f1f8, cell, 4) == 7) {
				sub_28da(dat_4faa->f1f8, cell, 4, 0);
				sub_28da(dat_4faa->f378, cell, 2, 0);
			}
		} else if (force == 1 || sub_2925(dat_4faa->f1f8, cell, 4) == 0) {
			sub_28da(dat_4faa->f1f8, cell, 4, 7);
			sub_28da(dat_4faa->f378, cell, 2, dir);
		}
	}
}

extern int dat_0022[], dat_002a[], dat_0032[][2], dat_0052[][3];
extern char *dat_4fbc;

/* Slide door glyph k in or out over seven frames. */
anim_door(mode, side, k, snd)
int mode, side, k, snd;
{
	int i, slot, g;
	char str[10];
	int dx, dy;

	if (mode == 1) {
		dx = 0;
		dy = 0 - dat_0022[k];
	} else {
		dx = dat_002a[k];
		dy = dat_0022[k];
	}
	for (i = 0; i < 7; i++) {
		anim_frame = (anim_frame + 1) % 2;
		draw_maze();
		slot = 2;
		g = k + 10;
		str[0] = g;
		str[1] = 0;
		if (k > 0 || side == 1)
			sub_3670(slot,
			    dat_0052[k][side] + dat_36de[slot].hdr[g * 2 + 6] + i * dy - dx,
			    dat_36de[slot].f39[g],
			    dat_0052[k][side] + dat_0032[k][0],
			    dat_0052[k][side] + dat_0032[k][1], 0, 0, str);
		sub_36a0(dat_4fbc);
		if (snd > 0)
			play_sound(snd);
	}
}

/* n frames of sound snd. */
sub_b500(n, snd)
int n, snd;
{
	int i;

	for (i = 0; i < n; i++)
		if (snd > 0) {
			anim_frame = (anim_frame + 1) % 2;
			show_maze();
			play_sound(snd);
			sub_282f();
		}
}

/* Open or close a wall/door, animating it if the party can see it. */
door_ev()
{
	int u, cell, bits, x, y, z, lx, ly, val, vis, door, open, snd, rel;
	int b, a, side, face;

	bits = dat_4fa8->bits[dat_4ee8];
	a = dat_4fa8->msg[dat_4ee8] / 256;
	b = dat_4fa8->msg[dat_4ee8] % 256;
	side = dat_4fa8->delay[dat_4ee8] / 256;
	face = dat_4fa8->delay[dat_4ee8] % 256;
	rel = (dat_4f9a - side + 4) % 4;
	if (rel == 3)
		rel = -1;
	snd = dat_4fa8->f630[dat_4ee8];
	lx = sub_2962(bits, 0, 3);
	ly = sub_2962(bits, 3, 3);
	z = sub_2962(bits, 6, 4);
	door = sub_2962(bits, 10, 1);
	open = sub_2962(bits, 11, 1);
	vis = sub_2962(bits, 12, 1);
	x = dat_4faa->ox[z] + lx;
	y = dat_4faa->oy[z] + ly;
	val = open == 0 ? 1 : 2;
	cell = z * 64 + ly * 8 + lx;
	if (vis != 0 && door == 1 && rel == 0 && open == 1) {
		if (dat_4f9a == face)
			anim_door(0, a, b, snd);
		else
			sub_b500(7, snd);
	}
	switch (side) {
	case 0:
		sub_28da(dat_4faa->seen, cell, 2, val);
		if (door == 1) {
			set_door(x, y, 0, open, 0);
			set_door(x, y + 1, 2, open, 0);
		}
		break;
	case 1:
		sub_28da(dat_4faa->f120, cell, 2, val);
		if (door == 1) {
			set_door(x, y, 1, open, 0);
			set_door(x + 1, y, 3, open, 0);
		}
		break;
	case 2:
		if (door == 1) {
			set_door(x, y, 2, open, 0);
			set_door(x, y - 1, 0, open, 0);
		}
		if (locate(&lx, &ly, &z, x, y - 1) == 0) {
			cell = z * 64 + ly * 8 + lx;
			sub_28da(dat_4faa->seen, cell, 2, val);
		}
		break;
	case 3:
		if (door == 1) {
			set_door(x, y, 3, open, 0);
			set_door(x - 1, y, 1, open, 0);
		}
		if (locate(&lx, &ly, &z, x - 1, y) == 0) {
			cell = z * 64 + ly * 8 + lx;
			sub_28da(dat_4faa->f120, cell, 2, val);
		}
		break;
	}
	if (vis != 0) {
		if (door == 1) {
			if (rel == 0 && open == 0) {
				if (dat_4f9a == face)
					anim_door(1, a, b, snd);
				else
					sub_b500(7, snd);
			} else if (rel == 1 && open == 0 || rel == -1 && open == 1) {
				draw_maze();
				sub_b500(1, snd);
				sub_36a0(dat_4fbc);
				sub_b500(6, snd);
			} else if (rel == 1 && open == 1 || rel == -1 && open == 0) {
				draw_maze();
				sub_b500(6, snd);
				sub_36a0(dat_4fbc);
				sub_b500(1, snd);
			} else if (rel == 2)
				sub_b500(7, snd);
		} else {
			show_maze();
			if (snd > 0)
				play_sound(snd);
		}
	} else {
		if (door == 1)
			sub_b500(7, 3);
		else
			play_sound(4);
		sub_533b(2);
	}
	if (dat_4fa8->flag[dat_4ee8] > 0)
		set_flag(2);
}

/* Clear one of two flags at random. */
random_ev()
{
	int bits, range, v, thr, flag;

	sub_533b(5);
	bits = dat_4fa8->bits[dat_4ee8];
	range = sub_2962(bits, 0, 8);
	v = dat_4fa8->f630[dat_4ee8];
	if (v > 0)
		thr = v;
	else
		thr = rnd(range);
	flag = rnd(range) < thr ? dat_4fa8->msg[dat_4ee8] : dat_4fa8->delay[dat_4ee8];
	sub_2881(dat_4eec[game_state_arg], flag, 0);
	if (sub_2962(bits, 8, 1) == 1)
		sub_2881(scen_hdr[game_state_arg], flag, 0);
	if (game_state_arg == 7 && flag == 0x18) {
		sub_2881(dat_4eec[game_state_arg], 0x12, 1);
		sub_2881(scen_hdr[game_state_arg], 0x12, 1);
	}
	set_flag(sub_2962(dat_4fa8->bits[dat_4ee8], 9, 2));
}

/* Put a feature (kind msg, facing f630) on a square. */
feature_ev()
{
	int cell, bits, lx, ly, z;

	bits = dat_4fa8->bits[dat_4ee8];
	lx = sub_2962(bits, 0, 3);
	ly = sub_2962(bits, 3, 3);
	z = sub_2962(bits, 6, 4);
	cell = z * 64 + ly * 8 + lx;
	sub_28da(dat_4faa->f1f8, cell, 4, dat_4fa8->msg[dat_4ee8]);
	sub_28da(dat_4faa->f378, cell, 2, dat_4fa8->f630[dat_4ee8]);
	if (sub_2962(bits, 10, 1) == 1)
		show_maze();
	if (dat_4fa8->delay[dat_4ee8] > 0)
		play_sound(dat_4fa8->delay[dat_4ee8]);
	set_flag(sub_2962(bits, 11, 2));
}

/* Clear one of flags a, b and set the other, by which. */
swap_flags(a, b, which)
int a, b, which;
{
	int off, on;

	off = which == 0 ? a : b;
	on = which == 0 ? b : a;
	if (off) {
		sub_2881(dat_4eec[game_state_arg], off, 0);
		sub_2881(scen_hdr[game_state_arg], off, 0);
	}
	if (on) {
		sub_2881(dat_4eec[game_state_arg], on, 1);
		sub_2881(scen_hdr[game_state_arg], on, 1);
	}
}

/* A choice or combination puzzle built from menus. */
puzzle_ev()
{
	int i, pos, sel, bits, msg, n, len, snd, anyorder, single, once, wrong;
	int done, abort;
	unsigned char buf[80];
	char text[80];
	int avail[16];
	int flag;

	if (dat_4fa8->f630[dat_4ee8] > 0)
		show_text(dat_4fa8->msg[dat_4ee8] + dat_4fa8->f630[dat_4ee8], 0);
	bits = dat_4fa8->bits[dat_4ee8];
	n = sub_2962(bits, 0, 4);
	len = sub_2962(bits, 4, 4);
	snd = sub_2962(bits, 8, 4);
	anyorder = sub_2962(bits, 12, 1);
	single = sub_2962(bits, 13, 1);
	once = sub_2962(bits, 14, 1);
	abort = sub_2962(bits, 15, 1);
	dat_5230 = 1;
	msg = dat_4fa8->msg[dat_4ee8];
	sub_09fb(active_window, 0);
	sub_3118(active_window);
	if (single == 1)
		get_message(0x7f6, buf);
	else {
		get_message(msg, buf);
		msg++;
	}
	set_cursor(active_window, 20 - (strlen(buf) + 1) / 2, 0);
	sub_251d(active_window, buf, 3);
	sub_31d1(active_window);
	dat_522a = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	sub_32be(dat_522a, 0x20, 3, 0);
	sub_09fb(dat_4fb2, 0);
	sub_2a63();
	get_message(msg, buf);
	msg++;
	for (i = 0; i < n; i++)
		avail[i] = 1;
	avail[n] = -1;
	if (single == 1) {
		get_message(msg, text);
		sel = menu(dat_522a, msg, avail, 20 - (strlen(text) + 1) / 2, 1, 0x14, 4, 5, 0);
		flag = buf[sel * 2] * 10 + buf[sel * 2 + 1] - 528;
		if (flag > 0 && flag < 80)
			sub_2881(dat_4eec[game_state_arg], flag, 0);
	} else {
		wrong = 0;
		done = 0;
		for (i = 0; i < len; i++) {
			sub_32be(dat_522a, 0x20, 3, 0);
			sub_2b19(dat_522a);
			get_message(msg, text);
			sel = menu(dat_522a, msg, avail, 20 - (strlen(text) * 2 + 4) / 2, 1,
			    strlen(text) + 3, (n - 1) / 2 + 1, 5, 0);
			if (once == 1)
				avail[sel] = 0;
			if (n - 1 == sel) {
				i = len;
				if (wrong == 0)
					done = 1;
			} else {
				if (snd > 0)
					play_sound(snd);
				pos = sub_3350(buf, (unsigned char)(sel + '0'));
				if (pos == -1 || anyorder == 0 && buf[i] - '0' != sel) {
					wrong = 1;
					if (abort == 1)
						i = len;
				}
			}
		}
		if (done == 0) {
			bits = dat_4fa8->delay[dat_4ee8];
			swap_flags(sub_2962(bits, 0, 8), sub_2962(bits, 8, 8), wrong);
		}
	}
	sub_09fb(active_window, 0);
	close_window(dat_522a, 0);
	sub_0a42(dat_4fb2, 0);
}

item_ev()
{
	int i, j, id, ok;

	ok = 1;
	id = dat_4fa8->msg[dat_4ee8];
	for (i = 0; i < nparty; i++)
		for (j = 0; j < party[i].f1ac; j++)
			if (party[i].items[j].count == id
			    && ((unsigned char)party[i].items[j].f6[1] & 1))
				ok = 0;
	swap_flags(dat_4fa8->delay[dat_4ee8], dat_4fa8->f630[dat_4ee8], ok);
	if (ok == 0)
		set_flag(sub_2962(dat_4fa8->bits[dat_4ee8], 0, 2));
}

riddle_ev()
{
	int unused1, unused2, bits, msg;
	char answer[80], text[80];
	int ok, fl;

	bits = dat_4fa8->bits[dat_4ee8];
	if (sub_2962(bits, 11, 1) == 1
	    && (dat_4f8a = sub_2962(bits, 9, 2)) != dat_4f9a)
		return;
	show_text(dat_4fa8->msg[dat_4ee8], 0);
	fl = sub_2962(bits, 8, 1);
	msg = sub_2962(bits, 0, 8) + dat_4fa8->msg[dat_4ee8];
	sub_3118(active_window);
	sub_3118(dat_4fb2);
	dat_522a = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	sub_2a63();
	set_cursor(dat_522a, 2, 0);
	print_message(0x7f7, dat_522a, 1);
	read_line(dat_522a, answer, 20, 6, 0);
	ok = 1;
	get_message(msg, text);
	while (msg_missing == 0) {
		if (text[0] == '$') {
			strcpy(text, text + 1);
			if (sub_3384(answer, text) != -1)
				ok = 0;
		} else if (strcmp(answer, text) == 0)
			ok = 0;
		msg++;
		get_message(msg, text);
	}
	swap_flags(dat_4fa8->delay[dat_4ee8], dat_4fa8->f630[dat_4ee8], ok);
	if (ok == 0)
		set_flag(fl + 1);
	close_window(dat_522a, 0);
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
}

extern char dat_3498[];

flag_ev()
{
	int v;

	v = sub_28af(dat_3498, dat_4fa8->msg[dat_4ee8]);
	swap_flags(dat_4fa8->delay[dat_4ee8], dat_4fa8->f630[dat_4ee8], v);
	set_flag(sub_2962(dat_4fa8->bits[dat_4ee8], 0, 2));
}

clamp(v, lo, hi)
{
	return lo > v ? lo : v > hi ? hi : v;
}

banner(msg)
{
	char text[80];

	sub_3118(active_window);
	sub_09fb(active_window, 0);
	sub_0a42(active_window, 0);
	get_message(msg, text);
	set_cursor(active_window, 10 - (strlen(text) + 1) / 2, 0);
	sub_251d(active_window, text, 3);
	sub_31d1(active_window);
	sub_2b19(active_window);
	play_sound(0);
	sub_533b(dat_4fca);
}

fountain_ev()
{
	int i, j, who, bits, n, sides, amt, good, bad;

	if ((dat_4f8a = dat_4fa8->f630[dat_4ee8]) != dat_4f9a)
		return;
	if (dat_4fa8->msg[dat_4ee8] > 0)
		show_text(dat_4fa8->msg[dat_4ee8], 0);
	bits = dat_4fa8->bits[dat_4ee8];
	n = dat_4fa8->delay[dat_4ee8] / 16;
	sides = dat_4fa8->delay[dat_4ee8] % 16;
	while ((who = choose_member(0x7ff, 1)) != -1) {
		good = 0;
		bad = 0;
		if (party[who].f1a1 < 3) {
			amt = roll(mkdice(n, sides, n));
			for (i = 0; i < 16; i++) {
				if (sub_2962(bits, i, 1) != 1)
					continue;
				if (i < 7)
					good = 1;
				if (i > 7 && i < 15)
					bad = 2;
				switch (i) {
				case 0:
					party[who].sp = clamp(party[who].sp + amt, 0, party[who].maxsp);
					break;
				case 1:
					for (j = 0; j < 6; j++)
						party[who].f28[j].cur = clamp(roll(mkdice(n, sides, n))
						    + party[who].f28[j].cur, 0, party[who].f28[j].max);
					break;
				case 2:
					party[who].hp = clamp(party[who].hp + amt, 0, party[who].maxhp);
					break;
				case 3:
					party[who].f1a4 = 0;
					party[who].cond[5] = 0;
					break;
				case 4:
					party[who].cond[3] = 0;
					break;
				case 5:
					if (party[who].f1a1 == 2)
						party[who].f1a1 = 0;
					break;
				case 6:
					for (j = 1; j <= 9; j++)
						if (j == 1 || j == 2 || j == 4 || j == 8 || j == 9)
							party[who].cond[j] = 0;
					break;
				case 8:
					party[who].sp = clamp(party[who].sp - amt, 0, party[who].maxsp);
					if (party[who].sp <= 0)
						party[who].cond[2] += rnd(6) + 6;
					break;
				case 9:
					for (j = 0; j < 6; j++)
						party[who].f28[j].cur = clamp(party[who].f28[j].cur
						    - roll(mkdice(n, sides, n)), 0, party[who].f28[j].max);
					break;
				case 10:
					party[who].hp = clamp(party[who].hp - amt, 0, party[who].maxhp);
					if (party[who].hp <= 0) {
						party[who].f1a1 = 3;
						party[who].hp = 0;
						party[who].sp = 0;
						play_sound(party[who].race + 8);
					}
					break;
				case 11:
					if (party[who].f1a4 < n)
						party[who].f1a4 = n;
					if (party[who].cond[5] < amt)
						party[who].cond[5] = amt;
					break;
				case 12:
					if (party[who].cond[3] < amt)
						party[who].cond[3] = amt;
					break;
				case 13:
					if (party[who].f1a1 < 2)
						party[who].f1a1 = 2;
					break;
				case 14:
					if (party[who].cond[2] < amt)
						party[who].cond[2] = amt;
					break;
				}
			}
		}
		draw_member(who);
		banner(good + bad + 0x800);
	}
	sub_2a63();
}

run_events()
{
	dat_4f8a = -1;
	dat_5230 = 0;
	while ((dat_4ee8 = find_event(dat_4fa0, dat_4f9e, dat_4f9c, dat_4ee8)) != -1) {
		dat_5232 = 1;
		switch (dat_4fa8->n[dat_4ee8]) {
		case 1:
			warp_ev();
			break;
		case 2:
			if (dat_5034)
				spinner();
			break;
		case 3:
			fight_ev();
			break;
		case 4:
			encounter_ev();
			break;
		case 5:
			npc_ev();
			break;
		case 6:
			item_ev();
			break;
		case 7:
			wall_ev();
			break;
		case 8:
			if (dat_4fa8->msg[dat_4ee8] > 0)
				show_text(dat_4fa8->msg[dat_4ee8], 0);
			else
				search();
			break;
		case 9:
			trap_ev();
			break;
		case 10:
			walls_ev();
			break;
		case 11:
			switch_ev();
			break;
		case 12:
			puzzle_ev();
			break;
		case 13:
			riddle_ev();
			break;
		case 14:
		case 15:
			break;
		case 16:
			msg_ev();
			break;
		case 17:
			sub_a68d();
			break;
		case 18:
			sub_a385();
			break;
		case 19:
			break;
		case 20:
			break;
		case 21:
			door_ev();
			break;
		case 22:
			random_ev();
			break;
		case 23:
			feature_ev();
			break;
		case 24:
			flag_ev();
			break;
		case 25:
			fountain_ev();
			break;
		}
		if (game_state != 5)
			return;
		if (dat_5232 == 1)
			dat_4ee8++;
	}
	if (dat_5230 == 1)
		sub_2a63();
}

clear_bits(p, start)
char *p;
int start;
{
	register int i;

	for (i = start; i < start + 2; i++)
		p[i / 8] &= ~(1 << i % 8);
}

open_wall(ev)
{
	int bits, nx, ny, z, x, y, cell;

	bits = dat_4fa8->bits[dat_4ee8];
	x = dat_4fa0;
	y = dat_4f9e;
	z = dat_4f9c;
	nx = dat_4faa->ox[z] + x;
	ny = dat_4faa->oy[z] + y;
	cell = z * 64 + y * 8 + x;
	switch (dat_4f9a) {
	case 0:
		sub_28da(dat_4faa->seen, cell, 2, 1);
		break;
	case 1:
		sub_28da(dat_4faa->f120, cell, 2, 1);
		break;
	case 2:
		if (locate(&x, &y, &z, nx, ny - 1) == 0) {
			cell = z * 64 + y * 8 + x;
			sub_28da(dat_4faa->seen, cell, 2, 1);
		}
		break;
	case 3:
		if (locate(&x, &y, &z, nx - 1, ny) == 0) {
			cell = z * 64 + y * 8 + x;
			sub_28da(dat_4faa->f120, cell, 2, 1);
		}
		break;
	}
	set_door(nx, ny, 0, 0, 1);
	show_maze();
	play_sound(4);
	clear_bits(&dat_4fa8->bits[ev], dat_4f9a * 2 + 8);
}

use_switch(ev)
{
	int bits, fl, on;

	bits = dat_4fa8->bits[ev];
	if (sub_2962(bits, 14, 1) == 1 && sub_2962(bits, 12, 2) != dat_4f9a)
		return 0;
	fl = sub_2962(bits, 0, 8);
	on = sub_2962(bits, 10, 1);
	sub_2881(dat_4eec[game_state_arg], fl, on);
	dat_4ee8 = ev;
	fl = sub_2962(bits, 8, 2);
	set_flag(fl);
	dat_4ee8 = ev + 1;
	dat_5034 = 1;
	return 1;
}

use_wall()
{
	int cell, ev, fail;

	cell = dat_4f9c * 64 + dat_4f9e * 8 + dat_4fa0;
	if (sub_2925(dat_4faa->f1f8, cell, 4) == 5
	    && sub_2925(dat_4faa->f378, cell, 2) == dat_4f9a) {
		sub_53e5(0x7fc);
		play_sound(4);
		sub_533b(2);
		fail = 0;
	} else {
		sub_53e5(0x7fb);
		sub_533b(dat_4fca);
		fail = 1;
	}
	ev = dat_4fa8->first[dat_4f9c];
	while ((ev = find_event(dat_4fa0, dat_4f9e, dat_4f9c, ev)) != -1) {
		if (dat_4fa8->n[ev] == 7
		    && sub_2962(dat_4fa8->bits[ev], dat_4f9a * 2 + 8, 2) == 2) {
			open_wall(ev);
			return;
		}
		if (dat_4fa8->n[ev] == 8 && use_switch(ev) == 1)
			return;
		ev++;
	}
	if (fail == 1) {
		sub_53e5(0x7fd);
		play_sound(0);
		sub_533b(dat_4fca / 2);
	}
	sub_09fb(active_window, 1);
}

set_bits(ev)
{
	int b;
	char *p;

	p = (char *)&dat_4fa8->bits[ev];
	b = dat_4f9a * 2;
	p[b / 8] &= ~(1 << b % 8);
	p[(b + 1) / 8] |= 1 << (b + 1) % 8;
}

close_wall(ev)
{
	dat_4ee0[dat_4f9a] = 0;
	clear_bits(&dat_4fa8->bits[ev], dat_4f9a * 2);
	play_sound(4);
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

/* Lock picking: fill a bar toward the target until Enter is pressed. */
pick_lock(who, ev)
{
	int i, bits, chance, lvl, delay;
	struct window *win;
	char text[40];
	int result, target, got, locked, again;

	sub_0bd1();
	win = open_window(0x14, 0x13, 0x14, 5, 0x14, -1, 0, 0);
	sub_32be(win, 0x20, 1, 0);
	put_cell(win, 0, 0, 0x11);
	put_cell(win, 0x13, 0, 0x13);
	put_cell(win, 0, 1, 4);
	put_cell(win, 0x13, 1, 5);
	put_cell(win, 0, 2, 9);
	put_cell(win, 0x13, 2, 10);
	put_cell(win, 0, 3, 4);
	put_cell(win, 0x13, 3, 5);
	put_cell(win, 0, 4, 6);
	put_cell(win, 0x13, 4, 8);
	for (i = 1; i < 0x13; i++) {
		put_cell(win, i, 0, 0x12);
		put_cell(win, i, 2, 0xc);
		put_cell(win, i, 4, 7);
	}
	delay = dat_4fa8->delay[ev];
	bits = dat_4fa8->f630[ev];
	lvl = sub_2962(bits, 0, 5);
	locked = 0;
	bits = dat_4fa8->bits[ev];
	if (sub_2962(bits, dat_4f9a * 2, 2) == 2)
		locked = 1;
	get_message(0x840, text);
	set_cursor(active_window, 0x15, 0);
	sub_251d(active_window, text, 3);
	target = 0x12 - ((unsigned char)party[who].f12c - lvl) + lvl;
	if (target < 1)
		target = 1;
	if (target > 0x12)
		target = 0x12;
	if (locked)
		target = 0x12;
	sub_3118(win);
	set_cursor(win, 1, 3);
	for (i = 0; i < target; i++)
		win_putc(win, 'a', 0xc);
	sub_31d1(win);
	again = 1;
	do {
		sub_3118(win);
		chance = party[who].sp * 100L / party[who].maxsp
		    * (unsigned char)party[who].f12c / 100;
		if (chance <= 0 || rnd(50) == 0) {
			party[who].sp--;
			if (chance <= 0 || party[who].sp <= 0) {
				party[who].cond[2] = rnd(6) + 6;
				party[who].sp = 0;
				draw_member(who);
				close_window(win, 0);
				return locked + 1;
			}
			draw_member(who);
		}
		got = (rnd(chance) + rnd(chance) + rnd(chance) + rnd(chance)) / 4;
		if (got < 1)
			got = 1;
		if (got > 0x12)
			got = 0x12;
		set_cursor(win, 1, 1);
		for (i = 0; i < got; i++)
			win_putc(win, 'a', locked == 1 ? 4 : 6);
		clear_lines(win, win->cx, 1, 0x12, 1);
		sub_31d1(win);
		sub_2b19(win);
		if (sub_2643(1) && sub_2724(1) == '\r')
			again = 0;
	} while (again == 1 && sub_0c42() == 0);
	result = got >= target ? 0 : 1;
	if (locked)
		result = 2;
	if (result) {
		if (rnd(3) == 0)
			set_bits(ev);
	} else
		close_wall(ev);
	sub_09fb(active_window, 1);
	get_message(result + 0x841, text);
	set_cursor(active_window, 20 - (strlen(text) + 1) / 2, 0);
	sub_251d(active_window, text, 3);
	sub_533b(dat_4fca);
	close_window(win, 0);
	return result;
}

extern int dat_5234[];

/* Tumbler lock: every tumbler must roll above its threshold. */
force_lock(who, ev)
{
	int i, bits, skill, lvl, delay;
	struct window *win;
	char text[40];
	int result;
	int vals[6];
	int n, locked, color, again;

	sub_0bd1();
	win = open_window(0x14, 0x13, 0x14, 5, 0x14, -1, 0, 0);
	sub_32be(win, 0x20, 1, 0);
	put_cell(win, 0, 0, 0x11);
	put_cell(win, 0x12, 0, 0x13);
	put_cell(win, 0, 1, 4);
	put_cell(win, 0x12, 1, 5);
	put_cell(win, 0, 2, 9);
	put_cell(win, 0x12, 2, 10);
	put_cell(win, 0, 3, 4);
	put_cell(win, 0x12, 3, 5);
	put_cell(win, 0, 4, 6);
	put_cell(win, 0x12, 4, 8);
	for (i = 1; i < 0x12; i++) {
		put_cell(win, i, 0, 0x12);
		put_cell(win, i, 2, 0xc);
		put_cell(win, i, 4, 7);
	}
	for (i = 3; i < 0x12; i += 3) {
		put_cell(win, i, 0, 0x22);
		put_cell(win, i, 1, 0xd);
		put_cell(win, i, 2, 0x10);
		put_cell(win, i, 3, 0xd);
		put_cell(win, i, 4, 0xb);
	}
	sub_3118(win);
	for (i = 0; i < 5; i++) {
		set_cursor(win, 0x13, i);
		sub_23e3(win, 0x20, 3);
	}
	sub_31d1(win);
	delay = dat_4fa8->delay[ev];
	bits = dat_4fa8->f630[ev];
	lvl = sub_2962(bits, 0, 5);
	skill = party[who].f24 + party[who].skill[15];
	if (skill > 0x5f)
		skill = 0x5f;
	n = lvl / 3 + 1;
	if (n > 6)
		n = 6;
	locked = 0;
	bits = dat_4fa8->bits[ev];
	if (sub_2962(bits, dat_4f9a * 2, 2) == 2) {
		dat_5234[(dat_4fa4 + dat_4fa2) % n] = 100;
		locked = 1;
	}
	get_message(0x83f, text);
	set_cursor(active_window, 0x15, 0);
	sub_251d(active_window, text, 3);
	text[0] = 'c';
	text[1] = 'c';
	text[2] = 0;
	again = 1;
	do {
		result = 0;
		sub_3118(win);
		for (i = 0; i < n; i++) {
			vals[i] = rnd(skill);
			set_cursor(win, i * 3 + 1, 3);
			print_int(win, vals[i], 2, 1);
			set_cursor(win, i * 3 + 1, 1);
			if (vals[i] > dat_5234[i])
				color = 6;
			else {
				color = 0xc;
				result = locked + 1;
			}
			win_puts(win, text, color);
		}
		sub_31d1(win);
		sub_2b19(win);
		if (sub_2643(1) && sub_2724(1) == '\r')
			again = 0;
	} while (again == 1 && sub_0c42() == 0);
	if (result) {
		if (result == 1 && (party[who].klass == 3 || party[who].klass == 6
		    || party[who].klass == 13))
			skill_up(who, 0xf, 1);
		if (rnd(3) == 0)
			set_bits(ev);
	} else {
		close_wall(ev);
		if (party[who].klass == 3 || party[who].klass == 6
		    || party[who].klass == 13)
			skill_up(who, 0xf, 4);
	}
	sub_09fb(active_window, 1);
	get_message(result + 0x841, text);
	set_cursor(active_window, 20 - (strlen(text) + 1) / 2, 0);
	sub_251d(active_window, text, 3);
	sub_533b(dat_4fca);
	close_window(win, 0);
	return result;
}

extern struct window *dat_4fb0;

lock_menu(ev)
{
	int i, who;
	struct window *win;
	int avail[10];
	int sel, bits, lvl, delay;

	delay = dat_4fa8->delay[ev];
	bits = dat_4fa8->f630[ev];
	lvl = sub_2962(bits, 0, 5);
	for (i = 0; i < 6; i++)
		dat_5234[i] = rnd(lvl * 5);
	for (i = 0; i <= 2; i++)
		avail[i] = 1;
	avail[3] = -1;
	sub_3118(dat_4fb0);
	win = open_window(0, 0x13, 0x13, 5, 0xa, -4, 0, 0);
	do {
		sub_32be(win, 0x20, 3, 0);
		sub_09fb(active_window, 0);
		sub_0a42(active_window, 0);
		set_cursor(active_window, 3, 0);
		sub_3118(active_window);
		print_message(0x7d2, active_window, 0x12);
		sub_31d1(active_window);
		sub_2a63();
		sel = menu(win, 0x834, avail, 1, 1, 7, 1, 5, 0);
		switch (sel) {
		case 0:
			if ((who = choose_member(0x83e, 1)) != -1 && can_act(who)
			    && pick_lock(who, ev) == 0)
				sel = 2;
			break;
		case 1:
			if ((who = choose_member(0x83e, 1)) != -1 && can_act(who)
			    && force_lock(who, ev) == 0)
				sel = 2;
			break;
		}
	} while (sel != 2);
	close_window(win, 0);
	sub_31d1(dat_4fb0);
	sub_09fb(active_window, 0);
}

fight_here(ev)
{
	int bits;

	bits = dat_4fa8->bits[ev];
	if (sub_2962(bits, 14, 1) == 1 && sub_2962(bits, 12, 2) != dat_4f9a)
		return 0;
	if (sub_2962(bits, 8, 1) == 0)
		return 0;
	dat_4ee8 = ev;
	dat_43c4 = dat_4fa8->f630[ev];
	game_state = 0x15;
	return 1;
}

open_ev()
{
	int ev;

	ev = dat_4fa8->first[dat_4f9c];
	while ((ev = find_event(dat_4fa0, dat_4f9e, dat_4f9c, ev)) != -1) {
		if (dat_4fa8->n[ev] == 3 && fight_here(ev) == 1)
			return;
		if (dat_4fa8->n[ev] == 7
		    && (sub_2962(dat_4fa8->bits[ev], dat_4f9a * 2, 2) == 1
		    || sub_2962(dat_4fa8->bits[ev], dat_4f9a * 2, 2) == 2)) {
			lock_menu(ev);
			return;
		}
		ev++;
	}
}
