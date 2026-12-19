/* WMELE overlay: combat */

#include "wiz.h"

extern int dat_500e, dat_5010, dat_5012;

ovmain()
{
	dat_500e = 0;
	dat_5010 = 0;
	dat_5012 = 0;
	if (game_state == 10)
		combat_start();
	if (game_state == 14)
		round_end();
	if (game_state == 11)
		approach();
	return 0;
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

struct dice { int base; unsigned char n, sides; };	/* base + n d sides */

struct member {			/* one monster of a group, 0x2c bytes */
	int f0, hp, maxhp, sp, maxsp;
	char fa[4];
	unsigned char cond[10];	/* +0e */
	char f18[10];
	unsigned char f22;	/* 3 = dead */
	unsigned char f23, f24;
	char f25, f26, f27, f28, f29;
	char pos;		/* +2a: row*10 + col, -1 = none */
	char f2b;
};

struct group {			/* 0x1a0 bytes, DS:43a8 */
	struct member m[9];
	unsigned char f18c[6];	/* timed effects */
	unsigned char f192[4];
	char f196[4];
	unsigned char mon;	/* +19a */
	unsigned char slot;	/* +19b picture slot */
	unsigned char f19c;
	unsigned char count;	/* +19d */
	char f19e[2];
};

struct monster {		/* MONSTERS database record (db_io 4) */
	char name[2][2][16];	/* [identified][plural] */
	char f40[0x34];
	struct dice num;	/* +74 group size */
	struct dice hp;		/* +78 */
	struct dice f7c;
	char f80[0x22];
	unsigned char fa2[2];
	unsigned char ally[2];	/* +a4 */
	unsigned char ally_pct[2];
	unsigned char fa8, fa9, faa, fab;
	char fac[0x25];
	unsigned char pic;	/* +d1 */
	unsigned char music;	/* +d2 */
	char fd3[4];
	unsigned char fd7;
	char fd8[2];
	unsigned char fda, fdb, fdc, fdd;
};				/* 0xde bytes */

extern struct group *dat_43a8[];
extern int grid[][5];			/* DS:4362: group at row, col */
extern char dat_4376[];
extern int dat_4360, dat_4356, dat_4358;

clear_groups()
{
	char buf[0x1a0];
	register int i;

	get_message(0xf3c, dat_4376);
	setmem(grid, 0x14, 0);
	for (i = 0; i < 7; i++)
		setmem(dat_43a8[i], 0x1a0, 0);
	for (i = 0; i < 7; i++)
		dat_43a8[i]->count = 0;
	dat_4360 = 0;
	dat_4356 = 0;
	dat_4358 = -2;
}

/* base + n rolls of 1..sides */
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

/* Find (or load into) a picture slot for monster `mon`. */
pic_slot(mon)
int mon;
{
	int i, j, found, w, ok, free;

	w = 0;
	switch (mon) {
	case 9: case 13: case 27: case 28: case 32:
	case 34: case 45: case 47: case 50: case 54:
		w = 1;
		break;
	}
	found = -1;
	for (i = 4; i < 7 - w; i++) {
		ok = 1;
		for (j = 0; j <= w; j++)
			if (dat_432c[i + j] != mon || dat_4322[i + j] != 1)
				ok = 0;
		if (ok == 1)
			return i;
		free = 1;
		for (j = 0; j <= w; j++)
			if (dat_4322[i + j] != 0)
				free = 0;
		if (free == 1)
			found = i;
	}
	if (found != -1) {
		dat_432c[found] = 0xff;
		load_pic(mon, found);
	}
	return found;
}

extern struct monster *dat_43b6[];
extern unsigned char dat_3593;
extern int dat_4338;

/* Roll monster `mon` into group g, then maybe an ally group after it. */
roll_group(mon, g)
int mon, g;
{
	int i, chance;

	dat_4360++;
	db_io(4, dat_43b6[g], mon, 0);
	dat_43a8[g]->mon = mon;
	dat_43a8[g]->slot = pic_slot(dat_43b6[g]->pic);
	if (g == 1) {
		if (dat_43b6[g]->music > 0)
			load_music(dat_43b6[g]->music);
		else
			cur_music = -1;
	}
	switch (dat_3593) {
	case 1:
		if (dat_43b6[g]->num.base > 0)
			dat_43b6[g]->num.base--;
		break;
	case 2:
		dat_43b6[g]->num.base++;
		break;
	}
	dat_43a8[g]->count = roll(dat_43b6[g]->num);
	if (dat_43a8[g]->count < 1)
		dat_43a8[g]->count = 1;
	if (dat_43a8[g]->count > 9)
		dat_43a8[g]->count = 9;
	dat_43a8[g]->f19c = 1;
	for (i = 0; i < 6; i++)
		dat_43a8[g]->f18c[i] = 0;
	for (i = 0; i < 4; i++)
		dat_43a8[g]->f192[i] = 0;
	if (dat_3593 == 2)
		dat_43b6[g]->hp.n++;
	for (i = 0; i < dat_43a8[g]->count; i++) {
		dat_43a8[g]->m[i].f0 = dat_43b6[g]->hp.n;
		dat_43a8[g]->m[i].maxhp = roll(dat_43b6[g]->hp);
		dat_43a8[g]->m[i].hp = dat_43a8[g]->m[i].maxhp;
		dat_43a8[g]->m[i].maxsp = roll(dat_43b6[g]->f7c);
		dat_43a8[g]->m[i].sp = dat_43a8[g]->m[i].maxsp;
		dat_43a8[g]->m[i].pos = 0xff;
		switch (dat_3593) {
		case 1:
			dat_43a8[g]->m[i].f26 = 2;
			dat_43a8[g]->m[i].f27 = 2;
			dat_43a8[g]->m[i].f29 = -5;
			break;
		case 2:
			dat_43a8[g]->m[i].f26 = -2;
			dat_43a8[g]->m[i].f27 = -2;
			dat_43a8[g]->m[i].f29 = 5;
			break;
		}
	}
	i = (game_state_arg + 1) / 2 + 1;
	if (dat_4338 > 0)
		i++;
	i = i < 5 ? i : 5;
	chance = dat_3593 == 1 ? 150 : dat_3593 == 2 ? 75 : 100;
	if (g < i) {
		i = 0;
		mon = -1;
		do {
			if (dat_43b6[g]->ally_pct[i] > 0
			    && rnd(chance) < dat_43b6[g]->ally_pct[i])
				mon = dat_43b6[g]->ally[i];
			i++;
		} while (i < 2 && mon == -1);
		if (mon != -1)
			roll_group(mon, g + 1);
	}
}

extern int dat_4ed8;
extern int dat_4eda;

/* Group 0 is the party. */
party_group()
{
	register int i, g;

	g = 0;
	dat_43a8[g]->count = nparty;
	for (i = 0; i < 6; i++)
		dat_43a8[g]->f18c[i] = 0;
	if (dat_4ed8 > 0)
		dat_43a8[g]->f18c[4] = dat_4eda;
	for (i = 0; i < 4; i++)
		dat_43a8[g]->f192[i] = 0;
	for (i = 0; i < nparty; i++) {
		dat_43a8[g]->m[i].f0 = party[i].f24;
		dat_43a8[g]->m[i].maxhp = party[i].maxhp;
		dat_43a8[g]->m[i].hp = party[i].hp;
		dat_43a8[g]->m[i].maxsp = party[i].maxsp;
		dat_43a8[g]->m[i].sp = party[i].sp;
		dat_43a8[g]->m[i].f22 = party[i].f1a1;
		movmem(party[i].cond, dat_43a8[g]->m[i].cond, 10);
		dat_43a8[g]->m[i].f23 = party[i].f1a4;
		dat_43a8[g]->m[i].pos = 0xff;
	}
}

struct frame { unsigned char a, b, c; };
extern struct frame dat_3648[][10];

/* Pick picture frames for the members of group g, into row `row`. */
pick_frames(g, row)
int g, row;
{
	int a, b;
	register int s, j;

	s = dat_43a8[g]->slot;
	for (j = 0; j < dat_36de[s].f138; j++) {
		if (dat_36de[s].f135 > 0 && dat_36de[s].f135 != 0xff
		    && dat_432c[s] != 0x2e && dat_432c[s] != 0x24) {
			a = dat_36de[s].f135 / 25;
			b = dat_36de[s].f135 % 25;
			if (dat_432c[s] == 0x36 && j == 0) {
				a = 0;
				b = 0;
			}
		} else {
			a = rnd(dat_36de[s].f5e[j]) + dat_36de[s].f54[j];
			b = rnd(dat_36de[s].f72[a]) + dat_36de[s].f68[a];
		}
		dat_3648[row][j].a = a;
		dat_3648[row][j].b = b;
		dat_3648[row][j].c = rnd(dat_36de[s].cels[b].range) + dat_36de[s].cels[b].base;
	}
}

extern unsigned char dat_4348[][5], dat_433e[][5];
extern char dat_00ba[][5];		/* where each position advances to */

/* Close up the ranks of group g. */
close_ranks(g)
int g;
{
	int i, pos, row, col, nrow, ncol;

	for (i = 0; i < dat_43a8[g]->count; i++) {
		if ((pos = dat_43a8[g]->m[i].pos) == -1)
			continue;
		row = pos / 10;
		col = pos % 10;
		grid[row][col] = 0;
		dat_4348[row][col] = 0;
		dat_433e[row][col] = 0;
		dat_43a8[g]->m[i].pos = 0xff;
		nrow = dat_00ba[row][col] / 10;
		ncol = dat_00ba[row][col] % 10;
		if (row == 1 && col == 0) {
			nrow = 1;
			ncol = rnd(2) + 1;
			if (grid[nrow][ncol] != 0)
				ncol = ncol % 2 + 1;
		}
		if (dat_00ba[row][col] != -1 && grid[nrow][ncol] == 0) {
			grid[nrow][ncol] = g;
			dat_43a8[g]->m[i].pos = nrow * 10 + ncol;
			if (nrow == 0)
				pick_frames(g, ncol);
		}
	}
	anim_cycle();
	anim_delay(4);
}

extern char dat_3498[];

/* Apply a, less b and armour, to member i of group g; tick its conditions.
   Returns 1 if it died. */
damage(g, i, a, b)
int g, i, a, b;
{
	int t;
	struct member *m;
	int d, j, dead, row, col;

	m = &dat_43a8[g]->m[i];
	dead = 0;
	if (m->cond[2] > 0) {
		t = (long)m->maxsp * 5 / 100;
		m->sp += rnd(t) + 1;
		if (m->sp > m->maxsp)
			m->sp = m->maxsp;
	}
	if (m->sp <= 0) {
		m->sp = 0;
		m->cond[2] = rnd(6) + 6;
	}
	d = a - b - m->f23;
	m->hp += d;
	if (m->hp > m->maxhp)
		m->hp = m->maxhp;
	if (m->hp <= 0) {
		m->hp = 0;
		m->sp = 0;
		m->f22 = 3;
		dead = 1;
		if (g != 0) {
			if (m->pos != -1) {
				row = m->pos / 10;
				col = m->pos % 10;
				dat_4348[row][col] = 0;
				dat_433e[row][col] = 0;
				grid[row][col] = 0;
				m->pos = 0xff;
			}
			if (dat_43b6[g]->fdc & 1)
				sub_2881(dat_3498, dat_43b6[g]->fda, 1);
		}
	}
	for (j = 0; j < 10; j++)
		if (m->cond[j] > 0 && m->cond[j] != 0xff)
			m->cond[j]--;
	if (m->cond[5] == 0)
		m->f23 = 0;
	j = m->f29;
	m->f29 = j < 0 ? j + 1 : j > 0 ? j - 1 : j;
	if (m->f24 > 0)
		m->f24--;
	if (m->f2b == 3)
		m->f2b = 0;
	return dead;
}

/* Tick group g and drop its dead members. */
drop_dead(g)
int g;
{
	int n, i;

	n = 0;
	for (i = 0; i < dat_43a8[g]->count; i++) {
		if (dat_43a8[g]->m[i].f22 < 3)
			if (damage(g, i, dat_43b6[g]->fd7, 0) == 1)
				;
		if (dat_43a8[g]->m[i].f22 < 3) {
			dat_43a8[g]->m[n] = dat_43a8[g]->m[i];
			n++;
		}
	}
	dat_43a8[g]->count = n;
}

/* Maybe raise skill k of party member n. */
skill_up(n, k, mult)
int n, k, mult;
{
	if (party[n].skill[k] < 100
	    && rnd(party[n].skill[k]) - party[n].f24 * mult <= 0)
		party[n].skill[k]++;
}

/* Can anyone in the party spot the monster groups? */
spot_check()
{
	int g, i, r;

	for (g = 1; g <= dat_4360; g++)
		for (i = 0; i < nparty; i++) {
			r = rnd(100);
			if (dat_43a8[g]->f19c == 1
			    && (party[i].skill[23] - game_state_arg * 3 > r
				|| party[i].f12d > r)) {
				dat_43a8[g]->f19c = 0;
				skill_up(i, 23, 0);
			}
		}
}

/* Reload the pictures and music of the groups. */
reload_pics()
{
	int g, i;

	for (i = 0; i < 3; i++)
		dat_4322[i + 4] = 0;
	for (g = 1; g <= dat_4360; g++)
		dat_43a8[g]->slot = pic_slot(dat_43b6[g]->pic);
	if (dat_43b6[1]->music > 0 && dat_43b6[1]->music != cur_music)
		load_music(dat_43b6[1]->music);
}

extern int dat_4fce;

/* End of round: drop dead monsters and empty groups. */
tidy_groups()
{
	int g, i, n, a, b, c;

	n = 0;
	for (g = 1; g <= dat_4360; g++) {
		drop_dead(g);
		if (dat_43a8[g]->count > 0) {
			n++;
			if (n != g) {
				*dat_43a8[n] = *dat_43a8[g];
				*dat_43b6[n] = *dat_43b6[g];
				close_ranks(n);
				dat_43a8[g]->count = 0;
			} else
				for (i = 0; i < dat_43a8[n]->count; i++) {
					if (dat_43a8[n]->m[i].pos == 11 && grid[0][3] == 0) {
						grid[1][1] = 0;
						grid[0][3] = n;
						dat_43a8[n]->m[i].pos = 3;
						pick_frames(n, 3);
					}
					if (dat_43a8[n]->m[i].pos == 12 && grid[0][4] == 0) {
						grid[1][2] = 0;
						grid[0][4] = n;
						dat_43a8[n]->m[i].pos = 4;
						pick_frames(n, 4);
					}
				}
		}
	}
	dat_4360 = n;
	if (dat_4360 == 0) {
		if (dat_4fce != 8)
			dat_4fce = 15;
		dat_4356 = 1;
	}
	reload_pics();
	spot_check();
}

extern struct window *active_window, *dat_4fb2, *dat_4fb6;
extern char dat_5014[], dat_5064[];
extern int dat_50b4[][5];

/* Stronger groups behind may push forward past weaker ones. */
advance()
{
	int g, i, row, col, j, sum, power[7];
	char unused[0x322];

	sub_3118(active_window);
	sub_3118(dat_4fb2);
	for (g = 1; g <= dat_4360; g++) {
		power[g] = 0;
		for (i = 0; i < dat_43a8[g]->count; i++) {
			if (dat_43a8[g]->m[i].f22 == 0 && dat_43a8[g]->m[i].cond[2] == 0
			    && dat_43a8[g]->m[i].cond[3] == 0) {
				sum = 0;
				for (j = 0; j < 10; j++)
					if (dat_43a8[g]->m[i].cond[j] > 0)
						sum += dat_43a8[g]->m[i].hp / 4;
				if (dat_43a8[g]->m[i].hp > sum)
					power[g] += dat_43a8[g]->m[i].hp - sum;
			}
		}
		if (dat_43b6[g]->fa8 > 0)
			power[g] /= dat_43b6[g]->fa8 / 10 + 1;
		if (dat_43b6[g]->faa > 0)
			power[g] = (long)power[g] * dat_43b6[g]->faa / 100 + power[g];
		if (dat_43b6[g]->fab > 0)
			power[g] = (long)power[g] * dat_43b6[g]->fab / 100 + power[g];
		if (dat_36de[dat_43a8[g]->slot].f135 != 0)
			power[g] = 0;
	}
	for (g = dat_4360; g >= 2; g--) {
		if (rnd(power[g]) > rnd(power[g - 1])) {
			sub_02f0(dat_4fb6, 0);
			sub_2a63();
			anim_delay(1);
			strcpy(dat_5014, dat_43b6[g]->name[0][0] + ((dat_43a8[g]->count == 1 ? 0 : 1) * 16
			    + dat_43a8[g]->f19c * 32));
			get_message(dat_43a8[g]->count == 1 ? 0xdb6 : 0xdb7, dat_5064);
			set_cursor(dat_4fb6, 20 - (strlen(dat_5014) + strlen(dat_5064) + 1) / 2, 0);
			win_puts(dat_4fb6, dat_5014, 6);
			win_puts(dat_4fb6, dat_5064, 14);
			play_sound(0);
			for (i = 0; i < dat_43a8[g - 1]->count; i++)
				if (dat_43a8[g - 1]->m[i].pos != -1) {
					row = dat_43a8[g - 1]->m[i].pos / 10;
					col = dat_43a8[g - 1]->m[i].pos % 10;
					dat_50b4[row][col] = 1;
				}
			slide_monsters(1);
			for (i = 0; i < dat_43a8[g - 1]->count; i++)
				if (dat_43a8[g - 1]->m[i].pos != -1) {
					row = dat_43a8[g - 1]->m[i].pos / 10;
					col = dat_43a8[g - 1]->m[i].pos % 10;
					grid[row][col] = 0;
					dat_43a8[g - 1]->m[i].pos = 0xff;
				}
			anim_cycle();
			row = power[g];
			power[g] = power[g - 1];
			power[g - 1] = row;
			swapmem(dat_43a8[g], dat_43a8[g - 1], 0x1a0);
			swapmem(dat_43b6[g], dat_43b6[g - 1], 0xde);
			reload_pics();
			close_ranks(g - 1);
			deploy();
			slide_monsters(0);
		}
	}
}

/* Copy party member n's combat state back to the party. */
sync_member(n)
int n;
{
	party[n].hp = dat_43a8[0]->m[n].hp;
	party[n].sp = dat_43a8[0]->m[n].sp;
	party[n].f1a1 = dat_43a8[0]->m[n].f22;
	movmem(dat_43a8[0]->m[n].cond, party[n].cond, 10);
	party[n].f1a4 = dat_43a8[0]->m[n].f23;
}

extern struct window *dat_4fb8, *dat_4fba;
extern int dat_43d0[], dat_43dc[];

/* End of round for the party: tick, re-sort by status, check for defeat. */
party_tick()
{
	int i, j;
	struct pc tp;
	struct member tm;
	int t, flag;

	for (i = 0; i < nparty; i++) {
		if (dat_43a8[0]->m[i].f22 < 3) {
			if (damage(0, i, party[i].f1a2, party[i].f1a3) == 1) {
				draw_member(i);
				play_sound(party[i].race + 8);
				set_cursor(i % 2 == 0 ? dat_4fba : dat_4fb8, 0, i / 2 * 4);
				win_puts(i % 2 == 0 ? dat_4fba : dat_4fb8, party[i].name, -4);
			}
		}
	}
	for (i = 0; i < nparty; i++)
		sync_member(i);
	for (i = 0; i < nparty - 1; i++)
		for (j = i + 1; j < nparty; j++)
			if (party[i].f1a1 > party[j].f1a1) {
				swapmem(&party[i], &party[j], sizeof(struct pc));
				swapmem(&dat_43a8[0]->m[i], &dat_43a8[0]->m[j], sizeof(struct member));
				t = dat_43dc[i];
				dat_43dc[i] = dat_43dc[j];
				dat_43dc[j] = t;
				t = dat_43d0[i];
				dat_43d0[i] = dat_43d0[j];
				dat_43d0[j] = t;
			}
	j = 0;
	flag = 0;
	for (i = 0; i < nparty; i++) {
		if (party[i].f1a1 >= 2)
			j++;
		if (dat_43a8[0]->m[i].f2b == 2)
			flag = 1;
	}
	if (j == nparty) {
		dat_4fce = 8;
		dat_4356 = 1;
	} else if (flag > 0) {
		dat_4fce = 0x17;
		dat_4356 = 1;
	}
}

/* Draw an hp/sp gauge three cells tall; WBASE has a looped copy. */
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
	set_cursor(win, x, y);
	sub_23e3(win, g[0], 1);
	set_cursor(win, x, y + 1);
	sub_23e3(win, g[1], 1);
	set_cursor(win, x, y + 2);
	sub_23e3(win, g[2], 1);
}

extern int dat_0526[], dat_0532[];

draw_member(n)
int n;
{
	int status, x, y;
	char unused[80];
	struct window *win;
	int pic;
	register int k, m;

	sync_member(n);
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

extern int dat_43c8, dat_43c6, dat_43c4, dat_433a, dat_4354;

/* Start a fight against encounter dat_433a. */
encounter()
{
	int a, b;

	dat_43c8 = 0;
	dat_43c6 = 0;
	if (dat_433a == 0x80 || dat_433a == 0x97 || dat_433a == 0x99)
		dat_4354 = 1;
	clear_groups();
	roll_group(dat_433a, 1);
	dat_43c4 = dat_43b6[1]->fa2[dat_4338];
	spot_check();
	party_group();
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
	for (j = 0; j < dat_36de[s].f138; j++) {
		if (dat_43a8[g]->m[found].f22 == 2 || dat_43a8[g]->m[found].cond[3] > 0
		    || dat_43a8[g]->m[found].cond[2] > 0) {
			a = dat_3648[row][j].a;
			b = dat_36de[s].f68[a];
		} else {
			b = dat_3648[row][j].b;
			c = dat_3648[row][j].c;
			if (--c <= 0) {
				a = dat_3648[row][j].a;
				b++;
				if (dat_36de[s].f68[a] + dat_36de[s].f72[a] - 1 < b) {
					a = rnd(dat_36de[s].f5e[j]) + dat_36de[s].f54[j];
					dat_3648[row][j].a = a;
					b = dat_36de[s].f68[a];
				}
				dat_3648[row][j].b = b;
				c = rnd(dat_36de[s].cels[b].range) + dat_36de[s].cels[b].base;
			}
			dat_3648[row][j].c = c;
		}
		buf[n] = dat_36de[s].cels[b].glyph;
		if (dat_432c[s] == 0x28 && j == 4)
			buf[n] = 0;
		if (buf[n] != 0)
			n++;
	}
	buf[n] = 0;
}

struct sprite {			/* draw list entry, 0x18 bytes */
	int x, y, f4, f6;
	char str[12];
	unsigned char key, f15, f16, f17;
};
extern int nsprites;			/* DS:438e */
extern struct sprite *sprites[];	/* DS:4390 */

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
	sprites[i]->f15 = slot;
	sprites[i]->x = x;
	sprites[i]->y = y;
	sprites[i]->f4 = c;
	sprites[i]->f6 = d;
	sprites[i]->f16 = e;
	strcpy(sprites[i]->str, str);
	nsprites++;
}

extern int dat_433c;
extern unsigned char dat_00b0[][5];

/* Queue the monster at row, col, shifted dx pixels. */
queue_monster(row, col, dx)
int row, col, dx;
{
	int g, s, h, x0, lim;
	unsigned char buf[12];
	int k, key, f, xx;

	buf[0] = 0;
	g = grid[row][col];
	if (g < 1 || g > 3 || row > dat_433c)
		return;
	s = dat_43a8[g]->slot;
	x0 = 0x48;
	lim = 0xf8;
	if (row == 0)
		step_anim(g, col, buf);
	else {
		buf[0] = dat_36de[s].f132;
		buf[1] = 0;
	}
	if (buf[0] == 0)
		return;
	h = col % 2;
	if (rnd(10) == 9) {
		dat_4348[row][col] = rnd(dat_36de[s].f136);
		dat_433e[row][col] = rnd(dat_36de[s].f137);
	}
	k = buf[0];
	f = dat_36de[s].hdr[6 + h % 2 + k * 2];
	if (dat_36de[s].f135 != 0)
		dx = 0;
	key = dat_36de[s].cels[k].key;
	if (key == 0)
		key = dat_00b0[row][col] - g;
	xx = dat_36de[s].off[row][col][0] + dat_4348[row][col] + dx + f;
	if (xx < 0)
		xx = 0;
	else if (xx >= lim)
		return;
	add_sprite(key, s, xx, dat_36de[s].off[row][col][1] + dat_433e[row][col]
	    + dat_36de[s].f39[k], x0, lim, h, buf);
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
	} else if (dat_432c[sprites[n]->f15] == 0x14 || dat_432c[sprites[n]->f15] == 0x23
	    || dat_432c[sprites[n]->f15] == 0x36 || dat_432c[sprites[n]->f15] == 0x39) {
		s = sprites[n]->f15;
		str[1] = 0;
		first = sprites[n]->str[0];
		for (i = 0; sprites[n]->str[i] != 0; i++) {
			str[0] = sprites[n]->str[i];
			if (dat_432c[sprites[n]->f15] == 0x36 && str[0] == 8) {
				sprites[n]->str[i] = 9;
				i--;
			}
			x = sprites[n]->x - dat_36de[s].hdr[6 + sprites[n]->f16 % 2 + first * 2]
			    + dat_36de[s].hdr[6 + sprites[n]->f16 % 2 + str[0] * 2];
			y = sprites[n]->y - dat_36de[s].f39[first] + dat_36de[s].f39[str[0]];
			sub_3670(s, x, y, sprites[n]->f4, sprites[n]->f6, sprites[n]->f16, 0, str);
		}
	} else
		sub_3670(sprites[n]->f15, sprites[n]->x, sprites[n]->y, sprites[n]->f4,
		    sprites[n]->f6, sprites[n]->f16, 0, sprites[n]->str);
}

/* Put a free member of group g at row, col. */
place_member(g, row, col)
int g, row, col;
{
	register int i;

	if (g > dat_4360)
		return -1;
	if (row == 1 && dat_36de[dat_43a8[g]->slot].f132 == 0)
		return -1;
	for (i = 0; i < dat_43a8[g]->count; i++)
		if (dat_43a8[g]->m[i].pos == -1) {
			dat_50b4[row][col] = 1;
			grid[row][col] = g;
			dat_43a8[g]->m[i].pos = row * 10 + col;
			if (row == 0)
				pick_frames(g, col);
			return 0;
		}
	return -1;
}

/* Place a member of group g, or failing that a later group, at row, col. */
place_any(g, row, col)
int g, row, col;
{
	for (; g <= 3; g++)
		if (place_member(g, row, col) == 0)
			return;
}

extern int dat_5010;

/* Deploy the groups across the positions in random order. */
deploy()
{
	int j, used[5];
	register int row, col;

	for (row = 0; row <= dat_433c; row++) {
		for (j = 0; j < 5; j++) {
			dat_50b4[row][j] = 0;
			used[j] = 0;
		}
		for (j = 0; j < 5; j++) {
			do
				col = rnd(5);
			while (used[col] == 1);
			if (used[0] == 0 && dat_5010 == 1)
				col = 0;
			used[col] = 1;
			if (grid[row][col] == 0)
				switch (row) {
				case 0:
					if (col < 3 || dat_4360 == 1)
						place_any(1, row, col);
					else if (col == 3 || dat_433c == 1 || dat_4360 == 2)
						place_any(2, row, col);
					else
						place_any(3, row, col);
					break;
				case 1:
					if (dat_4360 == 1)
						place_any(1, row, col);
					else if (col == 1 || col == 2 || dat_4360 == 2)
						place_any(2, row, col);
					else
						place_any(3, row, col);
					break;
				}
		}
	}
}

extern int anim_frame;			/* DS:3646 */
extern char *dat_4fbc;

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

extern unsigned char dat_00c4[][4];	/* slide offsets per direction, step */

/* Slide the monsters in (dir 1) or back (dir 0). */
slide_monsters(dir)
int dir;
{
	int step, r, c, snd, dx;

	if (dat_500e == 1) {
		get_message(0x7e9, dat_5014);
		sub_09fb(active_window, 1);
		center_text(active_window, dat_5014, 0, 0x12);
		dat_500e = 0;
	}
	snd = rnd(4);
	for (step = 0; step < 4; step++) {
		if ((rnd(8) == 0 || step == snd) && dat_43b6[1]->music > 0)
			play_sound(14);
		dat_4358 = -2;
		anim_step();
		for (r = 0; r < 2; r++)
			for (c = 0; c < 5; c++) {
				dx = c % 2 == 1 || c == 0 ? 0 - dat_00c4[dir][step] : dat_00c4[dir][step];
				dx = dat_50b4[r][c] == 1 ? dx : 0;
				if (r == 0 && c == 0 && dat_5010 == 1)
					dx = 0;
				queue_monster(r, c, dx);
			}
		dat_4358 = 0;
		do
			anim_step();
		while (dat_4358 != -2);
	}
	for (r = 0; r < 2; r++)
		for (c = 0; c < 5; c++)
			dat_50b4[r][c] = 0;
	dat_5010 = 0;
}

extern struct window *dat_438a, *dat_438c, *dat_4fb0;

/* Close the combat windows and free the combat buffers. */
end_combat()
{
	int i, j;

	close_window(dat_438a, 0);
	close_window(dat_438c, 0);
	sub_31d1(active_window);
	sub_31d1(dat_4fb2);
	sub_31d1(dat_4fb0);
	sub_09fb(active_window, 0);
	sub_3118(dat_4fb6);
	sub_32be(dat_4fb6, 0x1a, 3, 0);
	for (i = 0; i < 5; i++) {
		set_cursor(dat_4fb6, 0x13, i);
		sub_23e3(dat_4fb6, 0x1b, 3);
	}
	sub_31d1(dat_4fb6);
	sub_0a42(dat_4fb2, 0);
	for (i = 0; i < 7; i++) {
		free(dat_43b6[i]);
		free(dat_43a8[i]);
	}
	for (i = 0; i < 12; i++)
		free(sprites[i]);
	for (j = 0; j < 3; j++)
		dat_4322[j + 4] = 0;
}

/* The monsters approach. */
approach()
{
	int i;

	for (i = 0; i < nparty; i++)
		draw_member(i);
	deploy();
	slide_monsters(0);
	if (dat_5012 == 0)
		advance();
	dat_5012 = 0;
	game_state = 12;
}

/* Wear off the groups' timed effects. */
wear_off()
{
	int g, i, d, v;

	for (g = 0; g < 7; g++) {
		for (i = 0; i < 6; i++) {
			if ((v = dat_43a8[g]->f18c[i]) > 0) {
				switch (i) {
				case 0:
					d = v / 10;
					break;
				case 1:
					d = v / 10;
					break;
				case 2:
					d = v / 12;
					break;
				case 3:
					d = v / 12;
					break;
				case 4:
					d = v / 20;
					break;
				case 5:
					d = 1;
					break;
				}
				if (d < 1)
					d = 1;
				v -= d;
				if (v < 0)
					v = 0;
				dat_43a8[g]->f18c[i] = v;
			}
		}
		for (i = 0; i < 4; i++)
			if (dat_43a8[g]->f192[i] > 0)
				dat_43a8[g]->f192[i]--;
	}
	if (dat_4ed8 > 0)
		dat_4eda = dat_43a8[0]->f18c[4];
	if (dat_4eda <= 0) {
		dat_4ed8 = 0;
		dat_4eda = 0;
	}
}

/* End of a combat round. */
round_end()
{
	int i;

	party_tick();
	tidy_groups();
	drop_dead(6);
	wear_off();
	sub_32be(dat_438a, 0x20, 3, 0);
	sub_02f0(dat_438c, 0);
	sub_02f0(dat_4fb6, 0);
	if (dat_4356 == 1) {
		for (i = 0; i < nparty; i++)
			draw_member(i);
		end_combat();
		game_state = dat_4fce;
	} else {
		game_state = 11;
		sub_2a63();
	}
}

struct window *open_window();
char *malloc();
extern int dat_4352, dat_4fae;

/* Start of combat. */
combat_start()
{
	int i, j;
	char unused[0x296];

	dat_5012 = 1;
	dat_4352 = 0;
	for (i = 0; i < 7; i++) {
		dat_43b6[i] = (struct monster *)malloc(0xde);
		dat_43a8[i] = (struct group *)malloc(0x1a0);
	}
	for (i = 0; i < 12; i++) {
		sprites[i] = (struct sprite *)malloc(0x18);
		sprites[i]->key = 0xff;
	}
	for (i = 0; i < 3; i++)
		dat_4322[i + 4] = 0;
	for (i = 0; i < 1; i++)
		for (j = 0; j < 5; j++) {
			dat_4348[i][j] = 0;
			dat_433e[i][j] = 0;
		}
	sub_3118(dat_4fb0);
	dat_438a = open_window(0, 0x13, 0x13, 5, 0xb, -4, 0, 0);
	dat_438c = open_window(0x14, 0x13, 0x14, 5, 10, -1, 0, 0);
	dat_4fae = 0;
	sub_3118(dat_438c);
	sub_3118(dat_438a);
	sub_02f0(dat_4fb6, 0);
	encounter();
	dat_500e = dat_4fce == 0x12 ? 0 : 1;
	dat_5010 = dat_4fce == 0x12 ? 1 : 0;
	if (dat_4fce == 0x12 && dat_4360 > 1) {
		sub_3118(active_window);
		sub_3118(dat_4fb2);
		sub_02f0(dat_4fb6, 0);
		sub_2a63();
		anim_delay(1);
		strcpy(dat_5014, dat_43b6[1]->name[0]);
		get_message(0xdb8, dat_5064);
		set_cursor(dat_4fb6, 20 - (strlen(dat_5014) + strlen(dat_5064) + 1) / 2, 0);
		win_puts(dat_4fb6, dat_5014, 6);
		win_puts(dat_4fb6, dat_5064, 14);
		play_sound(0);
	}
	party_tick();
	game_state = 11;
}

struct maze {			/* DS:4faa -> */
	char f0[0x60];
	unsigned char seen[0xc0];	/* +060 automap bits */
	unsigned char f120[0xc0];	/* +120 bits */
	unsigned char ox[12];	/* +1e0 region origins */
	unsigned char oy[12];	/* +1ec */
	unsigned char f1f8[0x180];	/* +1f8 4-bit fields */
	unsigned char f378[0xc0];	/* +378 2-bit fields */
	char f438[2];
	unsigned char f43a[0x60];	/* +43a bits */
	unsigned char f49a[0x60];	/* +49a bits */
};
extern struct maze *dat_4faa;

struct mevents {		/* DS:4fa8 -> */
	char f0[0x360];
	unsigned char n[0x90];	/* +360 */
	unsigned char x[0x90];	/* +3f0 */
	unsigned char y[0x90];	/* +480 */
	unsigned char z[0x90];	/* +510 */
	unsigned char flag[0x90];	/* +5a0 */
};
extern struct mevents *dat_4fa8;
extern int dat_4fa6;
extern char dat_4eec[][10];

/* i if region i contains x, y; else -1. */
in_region(i, x, y)
int i, x, y;
{
	if (dat_4faa->ox[i] <= x && dat_4faa->ox[i] + 7 >= x
	    && dat_4faa->oy[i] <= y && dat_4faa->oy[i] + 7 >= y)
		return i;
	return -1;
}

/* Find the region holding x, y; make x, y local to it. */
locate(px, py, pz, x, y)
int *px, *py, *pz, x, y;
{
	register int i, r;

	if ((r = in_region(*pz, x, y)) == -1 && (r = in_region(dat_4fa6, x, y)) == -1) {
		i = (*pz + 1) % 12;
		while ((r = in_region(i, x, y)) == -1) {
			i = (i + 1) % 12;
			if (i == *pz)
				return 1;
		}
	}
	*px = x - dat_4faa->ox[r];
	*py = y - dat_4faa->oy[r];
	*pz = r;
	dat_4fa6 = r;
	return 0;
}

/* The next live event at x, y, z from event i on, or -1. */
find_event(x, y, z, i)
int x, y, z;
register int i;
{
	for (; i < 0x90; i++) {
		if (dat_4fa8->z[i] != z)
			return -1;
		if (dat_4fa8->x[i] == x && dat_4fa8->y[i] == y && dat_4fa8->n[i] > 0
		    && sub_28af(dat_4eec[game_state_arg], dat_4fa8->flag[i]) == 0)
			return i;
	}
	return -1;
}

/* Automap bit for a, b. */
seen_bit(a, b, x, y, z)
int a, b, x, y, z;
{
	if (locate(&x, &y, &z, a, b - 1) != 0)
		return game_state_arg != 10 && game_state_arg != 12 ? 2 : 0;
	return sub_2925(dat_4faa->seen, z * 64 + y * 8 + x, 2);
}

/* The +120 bit for a, b. */
map_bit2(a, b, x, y, z)
int a, b, x, y, z;
{
	if (locate(&x, &y, &z, a - 1, b) != 0)
		return game_state_arg != 10 && game_state_arg != 12 ? 2 : 0;
	return sub_2925(dat_4faa->f120, z * 64 + y * 8 + x, 2);
}

extern int dat_4f9a;			/* facing: 0-3 */

/* Move *px, *py by fwd ahead and side to the right, then locate it. */
step_pos(px, py, x, y, z, fwd, side)
int *px, *py, *x, *y, *z, fwd, side;
{
	switch (dat_4f9a) {
	case 0:
		*px += fwd;
		*py += side;
		break;
	case 1:
		*px += side;
		*py -= fwd;
		break;
	case 2:
		*px -= fwd;
		*py -= side;
		break;
	case 3:
		*px -= side;
		*py += fwd;
		break;
	}
	return locate(x, y, z, *px, *py);
}

extern int dat_5118;
extern char dat_511a[][3], dat_513e[][3], dat_5182[][3];	/* [depth][side + 1] */
extern int dat_5126[][3], dat_518e[][3];
extern char dat_514a[][8];

/* Look at the square off to the side (-1, 0, 1) at depth dat_5118 and
   note what to draw there. */
look_side(mx, my, x, y, z, off)
int mx, my, x, y, z, off;
{
	int u, r, f, d;
	register int bit, v;

	if (off != 0 && step_pos(&mx, &my, &x, &y, &z, off, 0) != 0) {
		if (dat_5118 == 0 && off == 0)
			dat_433c = 0;
		if (game_state_arg == 10 || game_state_arg == 12) {
			dat_511a[dat_5118][off + 1] = 1;
			dat_5126[dat_5118][off + 1] = 1;
			return 0;
		}
		return 2;
	}
	bit = z * 64 + y * 8 + x;
	if (sub_28af(dat_4faa->f43a, bit) == 1) {
		switch (game_state_arg) {
		case 0: case 4: case 5: case 12:
			if (game_state_arg == 12 && z < 9)
				dat_5126[dat_5118][off + 1] = 1;
			else {
				dat_513e[dat_5118][off + 1] = 1;
				switch (off) {
				case -1:
					dat_514a[0][dat_5118] = 0;
					dat_514a[1][dat_5118] = 0;
					dat_514a[2][dat_5118] = 0;
					break;
				case 0:
					dat_514a[3][dat_5118] = 0;
					break;
				case 1:
					dat_514a[4][dat_5118] = 0;
					dat_514a[5][dat_5118] = 0;
					dat_514a[6][dat_5118] = 0;
					break;
				}
				return 0;
			}
			break;
		case 1:
			dat_5182[dat_5118][off + 1] = 1;
			dat_511a[dat_5118][off + 1] = 1;
			break;
		case 2: case 3: case 6: case 11: case 13:
			dat_5182[dat_5118][off + 1] = 1;
			break;
		case 8: case 10:
			dat_5126[dat_5118][off + 1] = 1;
			break;
		}
	}
	if (sub_28af(dat_4faa->f49a, bit) == 1) {
		switch (game_state_arg) {
		case 0: case 1: case 3: case 4: case 6: case 8:
		case 10: case 11: case 12: case 13:
			dat_511a[dat_5118][off + 1] = 1;
			break;
		}
	}
	r = 0;
	switch (dat_4f9a) {
	case 0:
		r = sub_2925(dat_4faa->seen, bit, 2);
		break;
	case 1:
		r = sub_2925(dat_4faa->f120, bit, 2);
		break;
	case 2:
		r = seen_bit(mx, my, x, y, z);
		break;
	case 3:
		r = map_bit2(mx, my, x, y, z);
		break;
	}
	f = sub_2925(dat_4faa->f1f8, bit, 4);
	d = sub_2925(dat_4faa->f378, bit, 2);
	if (d == dat_4f9a || f == 6 || f > 12) {
		switch (f) {
		case 1: r = 5; break;
		case 2: r = 6; break;
		case 3: r = 8; break;
		case 4: r = 9; break;
		case 5: r = 14; break;
		case 6:
			dat_518e[dat_5118][off + 1] = 1;
			break;
		case 7: r = 4; break;
		case 8: r = 7; break;
		case 9: r = 10; break;
		case 10: r = 11; break;
		case 11: r = 12; break;
		case 12: r = 13; break;
		case 13:
			dat_5126[dat_5118][off + 1] = 1;
			break;
		case 14:
			dat_5182[dat_5118][off + 1] = 1;
			break;
		case 15:
			dat_511a[dat_5118][off + 1] = 1;
			break;
		}
	}
	if (r != 0 && dat_5118 == 0 && off == 0)
		dat_433c = 0;
	return r;
}

/* What is drawn facing the square off to the side at this depth. */
sub_7b86(mx, my, x, y, z, off)
int mx, my, x, y, z, off;
{
	int f, d;
	register int bit, r;

	if (off != 0 && step_pos(&mx, &my, &x, &y, &z, off, 0) != 0) {
		if (game_state_arg == 10 || game_state_arg == 12)
			return 0;
		return 2;
	}
	bit = z * 64 + y * 8 + x;
	if (sub_28af(dat_4faa->f43a, bit) == 1)
		switch (game_state_arg) {
		case 0: case 4: case 5: case 12:
			if (game_state_arg != 12 || z > 8)
				return 0;
			break;
		}
	r = 0;
	switch (dat_4f9a) {
	case 0:
		r = map_bit2(mx, my, x, y, z);
		break;
	case 1:
		r = sub_2925(dat_4faa->seen, bit, 2);
		break;
	case 2:
		r = sub_2925(dat_4faa->f120, bit, 2);
		break;
	case 3:
		r = seen_bit(mx, my, x, y, z);
		break;
	}
	f = sub_2925(dat_4faa->f1f8, bit, 4);
	d = (sub_2925(dat_4faa->f378, bit, 2) + 1) % 4;
	if (d == dat_4f9a)
		switch (f) {
		case 1: r = 5; break;
		case 2: r = 6; break;
		case 3: r = 8; break;
		case 4: r = 9; break;
		case 7: r = 4; break;
		case 8: r = 7; break;
		case 9: r = 10; break;
		case 10: r = 11; break;
		case 11: r = 12; break;
		case 12: r = 13; break;
		}
	return r;
}

/* The same, seen from the other side. */
sub_7d43(mx, my, x, y, z, off)
int mx, my, x, y, z, off;
{
	int f, d;
	register int bit, r;

	if (off != 0 && step_pos(&mx, &my, &x, &y, &z, off, 0) != 0) {
		if (game_state_arg == 10 || game_state_arg == 12)
			return 0;
		return 2;
	}
	bit = z * 64 + y * 8 + x;
	if (sub_28af(dat_4faa->f43a, bit) == 1)
		switch (game_state_arg) {
		case 0: case 4: case 5: case 12:
			if (game_state_arg != 12 || z > 8)
				return 0;
			break;
		}
	r = 0;
	switch (dat_4f9a) {
	case 0:
		r = sub_2925(dat_4faa->f120, bit, 2);
		break;
	case 1:
		r = seen_bit(mx, my, x, y, z);
		break;
	case 2:
		r = map_bit2(mx, my, x, y, z);
		break;
	case 3:
		r = sub_2925(dat_4faa->seen, bit, 2);
		break;
	}
	f = sub_2925(dat_4faa->f1f8, bit, 4);
	d = (sub_2925(dat_4faa->f378, bit, 2) + 3) % 4;
	if (d == dat_4f9a)
		switch (f) {
		case 1: r = 5; break;
		case 2: r = 6; break;
		case 3: r = 8; break;
		case 4: r = 9; break;
		case 7: r = 4; break;
		case 8: r = 7; break;
		case 9: r = 10; break;
		case 10: r = 11; break;
		case 11: r = 12; break;
		case 12: r = 13; break;
		}
	return r;
}

struct dq {			/* maze draw queue entry, 11 bytes */
	int x, y, a, b;
	unsigned char slot, glyph, c;
};
extern int ndq;				/* DS:51a6 */
extern struct dq dq[];			/* DS:51a8, 30 entries */

/* Queue glyph g of picture slot at x, y. */
queue_glyph(slot, x, y, g, a, b, c)
int slot, x, y;
unsigned char g;
int a, b, c;
{
	dq[ndq].slot = slot;
	dq[ndq].x = x;
	dq[ndq].y = y;
	if (slot != 0xff) {
		dq[ndq].x += dat_36de[slot].hdr[6 + g * 2];
		dq[ndq].y += dat_36de[slot].f39[g];
	}
	dq[ndq].glyph = g;
	dq[ndq].a = a;
	dq[ndq].b = b;
	dq[ndq].c = c;
	if (++ndq >= 30)
		for (;;)
			play_sound(0);
}

extern int dat_52f2, dat_52f4, dat_363e;
extern int dat_0052[][3];

/* Draw the walls, doors and specials of the square at depth d, side off. */
draw_square(d, kind, off, x, y, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10,
    w11, w12, w13, w14, w15, w16, w17, w18, w19, w20, w21, w22, w23, w24,
    w25, w26, w27, w28, w29)
int d, kind, off, x, y, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10;
int w11, w12, w13, w14, w15, w16, w17, w18, w19, w20, w21, w22, w23, w24;
int w25, w26, w27, w28, w29;
{
	if (dat_511a[d][off] == 0)
		sub_36ac(dat_52f2 ? w1 + d : w0 + d, 1, dat_52f2 ? w0 + d : -1);
	if (d < 3) {
		if (kind == 2 || kind >= 7)
			sub_36ac(dat_52f4 ? w3 + d : w2 + d, 1, dat_52f4 ? w2 + d : -1);
		switch (kind) {
		case 1: case 3: case 4:
			if (kind == 3) {
				if (off == 1) {
					if (d == 0 && dat_363e > 0)
						queue_glyph(2, 0, 0, dat_363e + 15, x, y, d);
					else if (d > 0 || dat_363e == 0)
						queue_glyph(0xff, w4 + d, -1, 0, -1, -1, d);
				} else if (d > 0)
					queue_glyph(0xff, w4 + d, -1, 0, -1, -1, d);
			} else if (kind == 4) {
				if (d > 0 || off == 1)
					queue_glyph(2, dat_0052[d][off], 0, d + 10, x, y, d);
			}
			queue_glyph(0xff, w5 + d, w7 + d, 0, w6 + d, w8 + d, d);
			queue_glyph(0xff, w9 + d, w11 + d, 0, w10 + d, w12 + d, d);
			if (d > 0 || off == 1)
				queue_glyph(2, dat_0052[d][off], 0, d + 13, x, y, d + 1);
			break;
		case 5:
			sub_36ac(dat_52f4 ? w14 + d : w13 + d, 1, dat_52f4 ? w13 + d : -1);
			break;
		case 6:
			sub_36ac(dat_52f4 ? w16 + d : w15 + d, 1, dat_52f4 ? w15 + d : -1);
			break;
		case 7:
			sub_36ac(dat_52f4 ? w18 + d : w17 + d, 0, -1);
			break;
		case 8:
			if (d > 0 || off == 1)
				queue_glyph(1, dat_0052[d][off], 0,
				    (dat_52f4 && d < 2 ? 18 : 0) + d * 2 + anim_frame + 1, x, y, d);
			break;
		case 9:
			if (d > 0 || off == 1)
				queue_glyph(2, dat_0052[d][off], 0, d + 1, x, y, d);
			break;
		case 10: case 11: case 12: case 13:
			sub_36ac(dat_52f4 ? w20 + d : w19 + d, 0, dat_52f4 ? w19 + d : -1);
			if (kind == 11)
				sub_36ac(dat_52f4 ? w22 + d : w21 + d, 0, dat_52f4 ? w21 + d : -1);
			else if (kind == 12)
				sub_36ac(dat_52f4 ? w24 + d : w23 + d, 0, dat_52f4 ? w23 + d : -1);
			else if (kind == 13)
				sub_36ac(w25 + d, 0, -1);
			break;
		case 14:
			if (d == 0 && off == 1)
				sub_36ac(0x158, 0, dat_52f4 ? 0x158 : -1);
			break;
		}
	}
	if (dat_5182[d][off] == 0) {
		if (dat_5126[d][off] == 0) {
			sub_36ac(dat_52f2 ? w27 + d : w26 + d, 1, dat_52f2 ? w26 + d : -1);
			if (d == 1 && off == 1 && dat_518e[d][off] == 1)
				sub_36ac(0x159, 0, dat_52f2 ? 0x159 : -1);
		} else
			sub_36ac((dat_52f2 + anim_frame) % 2 ? w29 + d : w28 + d, 1,
			    (dat_52f2 + anim_frame) % 2 ? w28 + d : -1);
	}
}

/* Draw the square straight ahead at depth d. */
draw_ahead(d, kind, a, b, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11)
int d, kind, a, b, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11;
{
	if (d == 3 && kind != 0 || kind == 2 || kind >= 7)
		sub_36ac(dat_52f2 ? w1 + d : w0 + d, 1, dat_52f2 ? w0 + d : -1);
	if (d < 3)
		switch (kind) {
		case 1: case 3: case 4:
			sub_36ac(dat_52f2 ? w3 + d : w2 + d, 1, dat_52f2 ? w2 + d : -1);
			if (kind == 3)
				sub_36ac(w4 + d, d < 3 ? 0 : 1, -1);
			else if (kind == 4)
				sub_36ac(w5 + d, d < 3 ? 0 : 1, -1);
			break;
		case 5: case 6:
			sub_36ac(dat_52f2 ? w7 + d : w6 + d, 1, dat_52f2 ? w6 + d : -1);
			break;
		case 7:
			sub_36ac(dat_52f2 ? w9 + d : w8 + d, 0, dat_52f2 ? w8 + d : -1);
			break;
		case 8:
			queue_glyph(1, 0, 0, d * 2 + a + anim_frame, 0x48, 0xf8, d);
			break;
		case 9:
			queue_glyph(2, 0, 0, d + b, 0x48, 0xf8, d);
			break;
		case 10: case 11: case 12: case 13:
			sub_36ac(dat_52f2 ? w11 + d : w10 + d, 0, dat_52f2 ? w10 + d : -1);
			break;
		}
}

/* Draw the side wall and door of the square at depth d. */
draw_sidewall(d, off, w0, w1, w2, w3, w4, w5)
int d, off, w0, w1, w2, w3, w4, w5;
{
	if (dat_511a[d][off] == 0)
		sub_36ac(dat_52f2 ? w1 + d : w0 + d, 1, dat_52f2 ? w0 + d : -1);
	if (dat_5182[d][off] == 0) {
		if (dat_5126[d][off] == 0)
			sub_36ac(dat_52f2 ? w3 + d : w2 + d, 1, dat_52f2 ? w2 + d : -1);
		else
			sub_36ac((dat_52f2 + anim_frame) % 2 ? w5 + d : w4 + d, 1,
			    (dat_52f2 + anim_frame) % 2 ? w4 + d : -1);
	}
}

extern int dat_52f6;

/* A wall ahead at depth d hides what is behind it. */
sub_8807(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || dat_513e[d][1] == 1) {
		dat_514a[3][d + 1] = 0;
		dat_514a[3][d + 2] = 0;
		dat_514a[3][d + 3] = 0;
		dat_514a[1][d + 1] = 0;
		dat_514a[4][d + 1] = 0;
		dat_514a[0][d + 2] = 0;
		dat_514a[1][d + 2] = 0;
		dat_514a[4][d + 2] = 0;
		dat_514a[5][d + 2] = 0;
		if (d + 3 < dat_52f6)
			dat_52f6 = d + 3;
	}
}

/* Left side wall at depth d. */
sub_886a(d, kind)
int d, kind;
{
	if (kind != 0 || dat_513e[d][1] == 1) {
		dat_514a[1][d] = 0;
		dat_514a[0][d + 1] = 0;
		dat_514a[2][d + 2] = 0;
	}
}

/* Right side wall at depth d. */
sub_889b(d, kind)
int d, kind;
{
	if (kind != 0 || dat_513e[d][1] == 1) {
		dat_514a[4][d] = 0;
		dat_514a[5][d + 1] = 0;
		dat_514a[6][d + 2] = 0;
	}
}

/* Wall ahead-left at depth d. */
sub_88cc(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || dat_513e[d][0] == 1)
		dat_514a[2][d + 1] = 0;
}

/* Wall ahead-left, one further. */
sub_88f9(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || dat_513e[d][0] == 1) {
		dat_514a[0][d + 1] = 0;
		dat_514a[2][d + 2] = 0;
	}
}

/* Wall ahead-right, one further. */
sub_892b(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || dat_513e[d][2] == 1) {
		dat_514a[5][d + 1] = 0;
		dat_514a[6][d + 2] = 0;
	}
}

/* Wall ahead-right at depth d. */
sub_895d(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || dat_513e[d][2] == 1)
		dat_514a[6][d + 1] = 0;
}

extern int dat_4ec8[][2], dat_4f86;
extern char *dat_4fac;

/* Draw the active-spell icons. */
draw_icons()
{
	int i, g, f;

	for (i = 0; i < 6; i++) {
		switch (i) {
		case 3:
			g = 0x15a;
			f = anim_frame + 1;
			break;
		case 1:
			g = 0x15d;
			f = anim_frame + 1;
			break;
		case 4:
			g = 0x160;
			f = anim_frame + 1;
			break;
		case 0:
			g = 0x169;
			f = dat_4f9a + 1;
			break;
		case 2:
			g = 0x163;
			f = anim_frame * dat_4f86 + 1;
			break;
		case 5:
			g = 0x166;
			f = anim_frame + 1;
			break;
		}
		if (dat_4ec8[i][0] > 0)
			g += f;
		sub_36ac(g, 0, -1);
	}
	sub_36a0(dat_4fac);
}

extern int dat_4fa4, dat_4fa2, dat_4fa0, dat_4f9e, dat_4f9c;	/* party position */
extern int dat_52f8, dat_52fa, dat_52fc, dat_52fe, dat_5300;
extern int dat_0042[], dat_004a[];

/* Draw the maze view, far to near. */
draw_maze()
{
	int mx, my, x, y, z, z2;
	struct dq *p;
	char str[2];
	register int i;

	mx = dat_4fa4;
	my = dat_4fa2;
	x = dat_4fa0;
	y = dat_4f9e;
	z = dat_4f9c;
	dat_4fa6 = 0;
	dat_433c = 1;
	sub_3694(dat_4fbc, 0);
	if (sub_28af(dat_4faa->f43a, z * 64 + y * 8 + x) == 1)
		switch (game_state_arg) {
		case 0: case 4: case 5:
			draw_icons();
			return;
		}
	for (i = 0; i < 4; i++) {
		dat_514a[3][i] = 1;
		dat_514a[0][i] = 1;
		dat_514a[1][i] = 1;
		dat_514a[4][i] = 1;
		dat_514a[5][i] = 1;
		dat_514a[2][i] = 1;
		dat_514a[6][i] = 1;
	}
	setmem(dat_513e, 12, 0);
	setmem(dat_511a, 12, 0);
	setmem(dat_5182, 12, 0);
	setmem(dat_5126, 0x18, 0);
	setmem(dat_518e, 0x18, 0);
	setmem(dq, 0x14a, 0);
	ndq = 0;
	dat_514a[0][0] = 0;
	dat_514a[5][0] = 0;
	dat_514a[2][0] = 0;
	dat_514a[2][1] = 0;
	dat_514a[6][0] = 0;
	dat_514a[6][1] = 0;
	z2 = z;
	step_pos(&mx, &my, &x, &y, &z2, 0, -1);
	dat_52f6 = 4;
	dat_52f2 = (dat_4fa4 + dat_4fa2 + dat_4f9a) % 2;
	dat_5118 = 0;
	while (dat_5118 < dat_52f6) {
		dat_52f4 = (dat_4fa4 + dat_4fa2 + dat_4f9a + dat_5118) % 2;
		if (step_pos(&mx, &my, &x, &y, &z, 0, 1) != 0) {
			if (game_state_arg == 10 || game_state_arg == 12) {
				dat_511a[dat_5118][1] = 1;
				dat_5126[dat_5118][1] = 1;
				dat_52f8 = 0;
				dat_52fa = 0;
				dat_52fc = 0;
			} else {
				dat_52f8 = 2;
				dat_52fa = 2;
				dat_52fc = 2;
			}
		} else {
			dat_52f8 = look_side(mx, my, x, y, z, 0);
			dat_52fa = sub_7b86(mx, my, x, y, z, 0);
			dat_52fc = sub_7d43(mx, my, x, y, z, 0);
		}
		dat_52fe = look_side(mx, my, x, y, z, -1);
		dat_5300 = look_side(mx, my, x, y, z, 1);
		if (dat_514a[3][dat_5118] == 1)
			draw_square(dat_5118, dat_52f8, 1, 0x48, 0xf8, 0x7a, 0x7a, 0, 0, 0x5b,
			    0x17, 0x17, 0x1a, 0x1a, 0x1d, 0x20, 0x20, 0x1d, 0xb2, 0xb2,
			    0xc7, 0xc7, 0xf2, 0x101, 0x116, 0x116, 0x12b, 0x12b, 0x13a,
			    0x13a, 0x149, 0x96, 0x96, 0xd6, 0xd6);
		sub_8807(dat_5118, dat_52f8);
		if (dat_514a[3][dat_5118] == 1)
			draw_ahead(dat_5118, dat_52fa, 7, 4, 0xf, 0x13, 0x53, 0x57, 0x6a,
			    0x72, 0xc1, 0xc4, 0x110, 0x113, 0x125, 0x128);
		sub_886a(dat_5118, dat_52fa);
		if (dat_514a[3][dat_5118] == 1)
			draw_ahead(dat_5118, dat_52fc, 0xd, 7, 0x13, 0xf, 0x57, 0x53, 0x6e,
			    0x76, 0xc4, 0xc1, 0x113, 0x110, 0x128, 0x125);
		sub_889b(dat_5118, dat_52fc);
		if (dat_514a[2][dat_5118] == 1)
			draw_sidewall(dat_5118, 0, 0x7e, 0x92, 0x9a, 0xae, 0xda, 0xee);
		if (dat_514a[0][dat_5118] == 1)
			draw_square(dat_5118, dat_52fe, 0, 0x48, dat_0042[dat_5118], 0x82,
			    0x8e, 3, 0xc, 0x5e, 0x23, 0x3e, 0x29, 0x44, 0x2f, 0x50, 0x35,
			    0x4a, 0xb5, 0xbe, 0xca, 0xd3, 0xf5, 0x104, 0x119, 0x122,
			    0x12e, 0x137, 0x13d, 0x146, 0x14c, 0x9e, 0xaa, 0xde, 0xea);
		sub_88cc(dat_5118, dat_52fe);
		if (dat_514a[1][dat_5118] == 1)
			draw_square(dat_5118, dat_52fe, 0, dat_0042[dat_5118], 0xf8, 0x86,
			    0x8a, 6, 9, 0x61, 0x26, 0x3b, 0x2c, 0x41, 0x32, 0x4d, 0x38,
			    0x47, 0xb8, 0xbb, 0xcd, 0xd0, 0xf8, 0x107, 0x11c, 0x11f,
			    0x131, 0x134, 0x140, 0x143, 0x14f, 0xa2, 0xa6, 0xe2, 0xe6);
		sub_88f9(dat_5118, dat_52fe);
		if (dat_514a[4][dat_5118] == 1)
			draw_square(dat_5118, dat_5300, 2, 0x48, dat_004a[dat_5118], 0x8a,
			    0x86, 9, 6, 0x64, 0x3b, 0x26, 0x41, 0x2c, 0x47, 0x38, 0x4d,
			    0x32, 0xbb, 0xb8, 0xd0, 0xcd, 0xfb, 0x10a, 0x11f, 0x11c,
			    0x134, 0x131, 0x143, 0x140, 0x152, 0xa6, 0xa2, 0xe6, 0xe2);
		sub_892b(dat_5118, dat_5300);
		if (dat_514a[5][dat_5118] == 1)
			draw_square(dat_5118, dat_5300, 2, dat_004a[dat_5118], 0xf8, 0x8e,
			    0x82, 0xc, 3, 0x67, 0x3e, 0x23, 0x44, 0x29, 0x4a, 0x35, 0x50,
			    0x2f, 0xbe, 0xb5, 0xd3, 0xca, 0xfe, 0x10d, 0x122, 0x119,
			    0x137, 0x12e, 0x146, 0x13d, 0x155, 0xaa, 0x9e, 0xea, 0xde);
		sub_895d(dat_5118, dat_5300);
		if (dat_514a[6][dat_5118] == 1)
			draw_sidewall(dat_5118, 2, 0x92, 0x7e, 0xae, 0x9a, 0xee, 0xda);
		dat_5118++;
	}
	for (dat_5118 = dat_52f6; dat_5118 >= 0; dat_5118--) {
		for (i = ndq - 1; i >= 0; i--) {
			p = &dq[i];
			dat_52f4 = (p->c + dat_4fa4 + dat_4fa2 + dat_4f9a) % 2;
			if (p->c == dat_5118 && p->slot == 0xff) {
				if (p->x != -1) {
					if (p->a != -1)
						sub_36ac(dat_52f4 ? p->a : p->x, p->glyph,
						    dat_52f4 ? p->x : -1);
					else
						sub_36ac(p->x, p->glyph, -1);
				}
				if (p->y != -1) {
					if (p->b != -1)
						sub_36ac(dat_52f4 ? p->b : p->y, p->glyph,
						    dat_52f4 ? p->y : -1);
					else
						sub_36ac(p->y, p->glyph, -1);
				}
			}
		}
		for (i = ndq - 1; i >= 0; i--) {
			p = &dq[i];
			if (p->c == dat_5118 && p->slot != 0xff) {
				str[0] = p->glyph;
				str[1] = 0;
				sub_3670(p->slot, p->x, p->y, p->a, p->b, 0, 0, str);
			}
		}
	}
	draw_icons();
}

/* Draw the maze view and show it. */
show_maze()
{
	draw_maze();
	sub_36a0(dat_4fbc);
}
