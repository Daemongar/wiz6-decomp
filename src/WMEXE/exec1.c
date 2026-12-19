/* WMEXE: carries out a combat round. This file: the physical attack and the
   display routines it needs. */
/* udata: 0x4ff8 */
#include "wiz.h"
#include "combat.h"

extern int say_lines;			/* message window line for effects */
extern char who_buf[], what_buf[], verb_buf[];
extern int backfired;			/* 1: the spell comes from a weapon */
extern int puff_step[][5];		/* puff of smoke: frame by position, -1 = none */
extern int puff_sound;			/* 1: puff done, redraw */
extern int bolt_sound;			/* spell sound */
extern int puff_tick;			/* frame counter, mod 3 */
extern int init_count;			/* initiative count */
extern int act_member, act_group;		/* acting member and group */
extern struct window *msg_win;		/* message window */
extern int msg_delay;			/* message delay */
extern int cracked;
extern int hit_ghosts;

extern int puff_x[][5], puff_y[][5];
extern unsigned char bolt_xy[][2][2][3][2];

struct enc {
	int ac;			/* penalties */
	int hit1, hit2;		/* to hit, by hand */
	int swings, attacks;
	int sp, regen;
};
struct dice mkdice();

/* Penalty for lost stamina: mode 0 to hit, 1 to ac. */
fatigue(mode, cur, max)
int mode, cur, max;
{
	long v;

	v = 100 - (long)cur * 100 / max;
	if (v <= 50)
		return 0;
	else if (v <= 66)
		return mode == 0 ? 5 : 0;
	else if (v <= 75)
		return mode == 0 ? 10 : 1;
	else if (v <= 90)
		return mode == 0 ? 20 : 2;
	else
		return mode == 0 ? 40 : 4;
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

/* Special effects of a hit by m with weapon w on member i of group g. */
side_effects(m, w, g, i)
struct member *m;
struct slot *w;
int g, i;
{
	int k, lvl, p, n, msg;

	say_lines = 4;
	lvl = (m->level - groups[g]->m[i].level) * 3;
	for (k = 0; k < 8; k++)
		if (rnd(100) < w->special[k]) {
			p = m->level / 3 + 1;
			switch (k) {
			case 0:
				afflict(g, i, 0xd92, 9, 2, lvl, p, 2, p, 0xd50, 0);
				break;
			case 1:
				afflict(g, i, 0xd93, 4, 3, lvl, p * p * 2, 5, p, 0xd50, 0);
				break;
			case 2:
				afflict(g, i, 0xd95, 6, 5, lvl, p * 10, 2, w->poison, 0xd50, 0);
				break;
			case 3:
				inflict(g, i, 0xd9d, 11, 2, lvl, 14, 6, 0xd50, 0);
				break;
			case 4:
				break;
			case 5:
				if (act_group != 0) {
					n = 0;
					switch (mon_recs[act_group]->special) {
					case 3:
						n = roll(mkdice(p * 2, 5, p * 3));
						spend_sp(&groups[g]->m[i], n);
						msg = 0xea7;
						break;
					case 11:
						if (rnd(100) > mon_recs[g]->resist[13]) {
							n = roll(mkdice(1, 4, 0));
							groups[g]->m[i].maxhp -= n;
							groups[g]->m[i].hp -= n;
							if (groups[g]->m[i].maxhp < 1)
								groups[g]->m[i].maxhp = 1;
							if (g == 0) {
								party[i].hp = groups[g]->m[i].hp;
								party[i].maxhp = groups[g]->m[i].maxhp;
							}
							msg = 0xea8;
						}
						break;
					}
					if (n > 0) {
						get_name(who_buf, g, i);
						get_message(msg, what_buf);
						if (n > 0) {
							itoa(n, verb_buf);
							str_subst(what_buf, verb_buf, '$');
						}
						get_message(0xea6, verb_buf);
						clear_msg(4);
						sentence(who_buf, verb_buf, what_buf, g == 0 ? 1 : 5, 5, 5);
						if (g == 0) {
							play_sound(party[i].sex + 8);
							draw_member(i, 1);
						}
						pause(msg_delay / 2);
						if (groups[g]->m[i].hp <= 0)
							inflict(g, i, 0xd9e, 0, 3, lvl, 6, 6, 0xd50, 0);
					}
				}
				break;
			case 6:
				msg = g == 0 ? 11 : 13;
				if (rnd(100) > mon_recs[g]->resist[msg] - lvl) {
					clear_msg(4);
					say_msg(0xda7, 5, 4);
					pause(msg_delay / 4);
					inflict(g, i, 0xd9e, 0, 3, lvl, 6, 6, 0xd50, 0);
				}
				break;
			case 7:
				afflict(g, i, 0xd9c, 9, 2, lvl, p * 2, 3, p, 0xd50, 0);
				break;
			}
		}
}

/* m attacks its target. hand picks the weapon; mode is the way of attacking:
   4 uses up the thing itself, 8 fires the second hand's ammunition. */
strike(m, hand, mode)
struct member *m;
int hand, mode;
{
	struct itemrec rec;
	int k, g, i;
	struct slot *w;
	int diff, hit, acb, nac, ac, pac, r, n, swings;
	int unused, unused2, dmg, part;
	struct dice d;
	int k1, k2, fx, unused3, unused4, skill, bonus, strong;
	struct enc e;
	int hb, acp, b, spell, sp, pow, mult, snd, t;

	g = m->tgroup;
	i = m->tmember;
	fx = -1;
	spell = -1;
	snd = 0;
	say_lines = 4;
	get_name(who_buf, act_group, act_member);
	verb_buf[0] = 0;
	what_buf[0] = 0;
	if (act_group == 0) {
		get_message(mode + 0xd16, verb_buf);
		k = party[act_member].equip[hand];
		if (mode == 8)
			k = party[act_member].equip[1];
		if (m->away != 0 && mode != 4 && mode != 8)
			get_message(rnd(2) + 0xd39, verb_buf);
		if (k != 0xff) {
			db_io(1, &rec, party[act_member].items[k].id, 0);
			strcpy(what_buf, rec.name);
			if (mode == 4 || mode == 8) {
				if (mode == 4 && rec.spell != 0) {
					spell = rec.spell;
					get_message(0xd38, verb_buf);
				}
				switch (party[act_member].items[k].glyph) {
				case 0:
					fx = 5;
					break;
				case 0x14:
					fx = 11;
					break;
				case 6:
					fx = 10;
					break;
				case 0x12:
					fx = 13;
					break;
				case 0x15:
					fx = 12;
					break;
				case 0x16:
				case 0x53:
					fx = 7;
					break;
				case 0x17:
					fx = 9;
					break;
				case 0x20:
				case 0x64:
				case 0x65:
					fx = 14;
					break;
				case 0x22:
					fx = 3;
					break;
				}
			}
		}
	} else if (mon_recs[act_group]->att_kind[hand] <= 3) {
		get_message(mode + 0xd16, verb_buf);
		if (m->away != 0 && mode != 4 && mode != 8)
			get_message(rnd(2) + 0xd39, verb_buf);
		if (mode == 4 || mode == 8) {
			d = mon_recs[act_group]->att[hand].dmg;
			switch (mon_recs[act_group]->weapon[hand]) {
			case 2:
				fx = 6;
				break;
			case 7:
				fx = 9;
				break;
			case 9:
			case 10:
				fx = 10;
				break;
			case 13:
			case 0x12:
			case 0x13:
			case 0x18:
				fx = 8;
				break;
			case 0x1c:
				fx = 12;
				break;
			case 0x20:
				fx = 14;
				spell = d.n * 0x100 + d.sides;
				break;
			}
			if (spell != -1)
				get_message(0xd38, verb_buf);
		}
		if (mon_recs[act_group]->weapon[hand] > 0)
			get_message(mon_recs[act_group]->weapon[hand] + 0xed7, what_buf);
	} else
		get_message(mon_recs[act_group]->att_kind[hand] + 0xd2b, verb_buf);
	sentence(who_buf, verb_buf, what_buf, act_group == 0 ? 1 : 6, 14, 11);
	if (spell == -1) {
		get_name(who_buf, g, i);
		center(who_buf, g == 0 ? 1 : 6, 2);
	}
	if (fx != -1) {
		start_fx(g, i, fx, spell == -1 ? 0 : 1);
		snd = 1;
	}
	diff = (mon_recs[g]->stats[3] + mon_recs[g]->stats[2] + mon_recs[g]->stats[1]
	    - (mon_recs[act_group]->stats[3] + mon_recs[act_group]->stats[2]
	    + mon_recs[act_group]->stats[1])) / 2;
	bonus = m->dmg_mod;
	if (act_group == 0) {
		if (mode == 4)
			skill = 5;
		else if (party[act_member].equip[hand] != 0xff)
			switch (party[act_member].items[party[act_member].equip[hand]].glyph) {
			case 0:
			case 0x12:
			case 0x59:
				skill = 0;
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
				skill = 1;
				break;
			case 2:
			case 3:
			case 0x14:
				skill = 2;
				break;
			case 4:
			case 5:
			case 6:
			case 0x34:
			case 0x36:
			case 0x38:
			case 0x62:
				skill = 3;
				break;
			case 7:
			case 8:
			case 9:
			case 10:
			case 0x11:
			case 0x13:
			case 0x39:
			case 0x5a:
				skill = 4;
				break;
			case 11:
			case 12:
				skill = 7;
				break;
			case 13:
				skill = 6;
				break;
			case 0x18:
			case 0x26:
				skill = 8;
				break;
			default:
				skill = 0;
				break;
			}
		else
			skill = 9;
		if (skill != 9 || party[act_member].skill[9] > 0 || party[act_member].klass == 12
		    || party[act_member].klass == 13)
			skill_up(act_member, skill, 2);
		e = burden(act_member);
		hb = hand == 0 ? e.hit1 : e.hit2;
		hit = fatigue(0, m->sp, m->maxsp) + party[act_member].hit_pen
		    + party[act_member].slots[hand].hit + m->hit_mod * 5 + diff + hb
		    - party[act_member].skill[skill] / 3;
		d = party[act_member].slots[hand].dmg;
		w = &party[act_member].slots[hand];
		k1 = party[act_member].equip[hand];
		if (mode == 8) {
			k2 = party[act_member].equip[1];
			if (party[act_member].equip[1] != 0xff
			    && party[act_member].items[party[act_member].equip[1]].kind == 4) {
				d = party[act_member].slots[1].dmg;
				w = &party[act_member].slots[1];
				hit += party[act_member].slots[1].hit;
				bonus = 0;
				use_charge(k2);
			}
		} else if (mode == 4) {
			if (party[act_member].items[k1].kind == 14
			    || party[act_member].items[k1].kind < 12
			    && party[act_member].items[k1].kind != 2)
				party[act_member].items[k1].charges = 1;
			bonus = 0;
			use_charge(k1);
		}
		acb = fatigue(1, groups[g]->m[i].sp, groups[g]->m[i].maxsp)
		    + groups[g]->m[i].ac_mod;
		if (effects[ARMORPLATE].time > 0)
			acb += effects[ARMORPLATE].power;
		nac = mon_recs[g]->ac[0] + acb;
		ac = mon_recs[g]->way_ac[mode] + acb;
	} else {
		hit = fatigue(0, m->sp, m->maxsp) + m->hit_mod * 5
		    + mon_recs[act_group]->att[hand].hit + diff;
		d = mon_recs[act_group]->att[hand].dmg;
		w = &mon_recs[act_group]->att[hand];
		if (mode == 4 || mode == 8)
			bonus = 0;
		if (g == 0) {
			e = burden(i);
			acp = e.ac;
		} else
			acp = 0;
		acb = fatigue(1, groups[g]->m[i].sp, groups[g]->m[i].maxsp)
		    + groups[g]->m[i].ac_mod;
		if (g == 0 && effects[BLADE].time > 0)
			acb -= effects[BLADE].power;
		nac = mon_recs[g]->ac[0] + acb + acp;
		ac = acb + acp;
		if (g != 0)
			ac += mon_recs[g]->way_ac[mode];
	}
	mult = 1;
	if (m->away != 0) {
		nac = nac > 10 ? nac : 10;
		mult = 2;
	}
	if (m->cond[4] > 0) {
		hit = hit < 90 ? 90 : hit;
		nac = nac > 0 ? 0 : nac;
	}
	if (m->cond[8] > 0 || m->cond[1] > 0 || m->cond[9] > 0)
		hit += 25;
	if (groups[g]->m[i].cond[4] > 0 || groups[g]->m[i].cond[2] > 0
	    || groups[g]->m[i].cond[3] > 0 || groups[g]->m[i].status == 2) {
		nac = 15;
		mult = 2;
	}
	if (groups[g]->m[i].cond[8] > 0 || groups[g]->m[i].cond[1] > 0)
		nac += 4;
	strong = 0;
	if (mon_recs[act_group]->stats[0] > 15)
		strong++;
	if (mon_recs[act_group]->stats[0] > 17)
		strong++;
	bonus += strong;
	swings = rnd(mon_recs[act_group]->swings - groups[g]->m[i].speed_mod / 10) + 1;
	if (swings < 1)
		swings = 1;
	if (swings > 4)
		swings = 4;
	switch (mode) {
	case 0:
		break;
	case 1:
		nac -= 2;
		ac++;
		bonus++;
		break;
	case 2:
		ac -= 2;
		bonus = bonus + strong + 2;
		break;
	case 3:
		nac -= 4;
		ac -= 4;
		mult = 2;
		break;
	case 4:
		swings = 1;
		mult = 1;
		nac--;
		ac++;
		break;
	case 5:
		nac++;
		ac--;
		break;
	case 6:
		nac -= 2;
		bonus = bonus + strong + 2;
		break;
	case 7:
		nac += 2;
		ac -= 2;
		mult = 1;
		break;
	case 8:
		swings = 1;
		mult = 1;
		ac += 2;
		break;
	}
	if (groups[g]->m[i].action == 7) {
		nac = nac > 10 ? nac : 10;
		mult = 2;
	}
	if (groups[g]->m[i].cond[4] == 0 && groups[g]->m[i].cond[2] == 0
	    && groups[g]->m[i].cond[3] == 0 && groups[g]->m[i].status == 0) {
		if (groups[g]->m[i].action == 1) {
			switch (groups[g]->m[i].arg[0]) {
			case 0:
				if (g == 0) {
					nac -= party[i].skill[8] / 10 + 1;
					skill_up(i, 8, 2);
				} else
					nac -= groups[g]->m[i].level / 4 + 1;
				mult = 1;
				break;
			case 1:
				nac -= 2;
				mult = 1;
				break;
			case 2:
				if (mode != 4 && mode != 8) {
					groups[g]->m[i].action = 0;
					groups[g]->m[i].nact = 0;
					groups[g]->m[i].init[0] = init_count - 1;
					groups[g]->m[i].tgroup = act_group;
					groups[g]->m[i].tmember = act_member;
					groups[g]->m[i].arg[1] = -1;
					groups[g]->m[i].arg[0] = 0xff;
					if (g == 0) {
						for (b = 7; b >= 0; b--)
							if (get_bit(&party[i].slots[0].ways, b) == 1)
								groups[g]->m[i].arg[0] = b;
					} else
						for (b = 7; b >= 0; b--)
							if (get_bit(&mon_recs[g]->att[0].ways, b) == 1)
								groups[g]->m[i].arg[0] = b;
					if (groups[g]->m[i].arg[0] == 0xff)
						groups[g]->m[i].arg[0] = 8;
					groups[g]->m[i].hand[0] = 0;
				}
				break;
			case 3:
				nac = 15;
				break;
			}
		} else if (g == 0 && party[i].equip[1] != 0xff
		    && party[i].items[party[i].equip[1]].kind == 11)
			skill_up(i, 8, 0);
	}
	if (act_group != 0 && snd == 0 && mon_recs[1]->music > 0 && mon_recs[1]->music != 6
	    && mon_recs[act_group]->music == mon_recs[1]->music)
		play_sound(14);
	pause(msg_delay / 4);
	for (n = 0; n < swings && groups[g]->m[i].status < 3; n++) {
		r = cracked == 0 ? rnd(100) : 0;
		if (g == 0) {
			part = pick_part(mon_recs[act_group]->part[1]);
			pac = mon_recs[g]->ac[part] + ac;
		} else {
			part = pick_part(mon_recs[g]->part[0]);
			pac = mon_recs[g]->ac[part] + ac;
		}
		if (groups[g]->m[i].status == 2)
			pac = pac > 0 ? 0 : pac;
		clear_lines(msg_win, 0, 3, 0x27, 4);
		if (snd == 0)
			play_sound(6);
		if (mon_recs[g]->type == 0x16 && spell == -1) {
			if (act_group == 0) {
				if (party[act_member].equip[hand] != 0xff) {
					if (party[act_member].items[party[act_member].equip[hand]].id != 0x1ca
					    || hit_ghosts == 0)
						r = 0;
					else
						mult = 1;
				} else
					r = 0;
			} else
				r = 0;
		}
		if ((mode == 4 || mode == 8) && rnd(100) < groups[g]->wards[2]) {
			say_msg(0xc8e, 14, 3);
			play_sound(7);
		} else if (r >= 5 && (r >= 95 || hit - nac * 5 < r || spell != -1)) {
			if (spell != -1) {
				pow = spell / 256;
				sp = spell % 256;
				backfired = 1;
				cast_spell(m, sp, pow);
			} else {
				say_msg(0xce6, 4, 3);
				play_sound(7);
				if (mon_recs[g]->type == 0x11)
					get_message(part + 0xd02, who_buf);
				else
					get_message(part + 0xcf8, who_buf);
				unused++;
				if (m->away == 1)
					m->away = -1;
				dmg = (roll(d) + bonus) * mult;
				if (dmg > 0 && (r >= 95 || hit - pac * 5 < r)) {
					itoa(dmg, verb_buf);
					get_message(0xcea, what_buf);
					set_cursor(msg_win, 0, 4);
					sentence(who_buf, verb_buf, what_buf, 4, 5, 5);
					groups[g]->m[i].hp -= dmg;
					groups[g]->m[i].cond[2] = 0;
					t = groups[g]->m[i].cond[3] - (rnd(3) + 2);
					if (t < 0)
						t = 0;
					if (t > 255)
						t = 255;
					groups[g]->m[i].cond[3] = t;
					if (groups[g]->m[i].hp <= 0) {
						pause(msg_delay / 4);
						inflict(g, i, 0xd9e, 0, 3, 0, 6, 6, 0xd50, 0);
						if (m->away == -1)
							m->away = 1;
					} else {
						if (g == 0) {
							play_sound(2);
							draw_member(i, 1);
						}
						pause(msg_delay / 4);
						if (mon_recs[g]->type != 0x16)
							side_effects(m, w, g, i);
					}
				} else {
					get_message(0xce7, verb_buf);
					set_cursor(msg_win, 0, 4);
					what_buf[0] = 0;
					sentence(who_buf, verb_buf, what_buf, 4, 14, 0);
				}
			}
		} else
			say_msg(0xce5, 14, 3);
		pause(msg_delay / 4);
	}
	if (m->away == -1)
		m->away = 0;
	if (g == 0)
		draw_member(i, 0);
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

/* Copy party member n's combat state back to the party. */
sync_member(n)
int n;
{
	party[n].hp = groups[0]->m[n].hp;
	party[n].sp = groups[0]->m[n].sp;
	party[n].status = groups[0]->m[n].status;
	movmem(groups[0]->m[n].cond, party[n].cond, 10);
	party[n].poison = groups[0]->m[n].poison;
}

/* Step the animation of group g at position row; glyphs into buf. */
step_anim(g, row, buf)
int g, row;
char *buf;
{
	int a, b, c, i, found, n;
	register int s, j;

	s = groups[g]->slot;
	found = 0;
	for (i = 0; i < groups[g]->count; i++)
		if (groups[g]->m[i].pos == row)
			found = i;
	n = 0;
	for (j = 0; j < picslots[s].nparts; j++) {
		if (groups[g]->m[found].status == 2 || groups[g]->m[found].cond[3] > 0
		    || groups[g]->m[found].cond[2] > 0) {
			a = anim_state[row][j].anim;
			b = picslots[s].cel[a];
		} else {
			b = anim_state[row][j].cel;
			c = anim_state[row][j].ticks;
			if (--c <= 0) {
				a = anim_state[row][j].anim;
				b++;
				if (picslots[s].cel[a] + picslots[s].ncels[a] - 1 < b) {
					a = rnd(picslots[s].nanims[j]) + picslots[s].anim[j];
					anim_state[row][j].anim = a;
					b = picslots[s].cel[a];
				}
				anim_state[row][j].cel = b;
				c = rnd(picslots[s].cels[b].range) + picslots[s].cels[b].base;
			}
			anim_state[row][j].ticks = c;
		}
		buf[n] = picslots[s].cels[b].glyph;
		if (slot_pic[s] == 0x28 && j == 4)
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
	int k, key, f;

	buf[0] = 0;
	g = grid[row][col];
	if (g == 0 || row > back_row)
		return;
	s = groups[g]->slot;
	x0 = 0x48;
	lim = 0xf8;
	if (row == 0)
		step_anim(g, col, buf);
	else {
		buf[0] = picslots[s].back_frame;
		buf[1] = 0;
	}
	if (buf[0] == 0)
		return;
	h = col % 2;
	if (rnd(10) == 9) {
		mon_dx[row][col] = rnd(picslots[s].jitter_x);
		mon_dy[row][col] = rnd(picslots[s].jitter_y);
	}
	k = buf[0];
	f = picslots[s].hdr[6 + h % 2 + k * 2];
	key = picslots[s].cels[k].key;
	if (key == 0)
		key = draw_key[row][col] - g;
	add_sprite(key, s, picslots[s].off[row][col][0] + mon_dx[row][col] + f,
	    picslots[s].off[row][col][1] + mon_dy[row][col] + picslots[s].fy[k],
	    x0, lim, h, buf);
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
		wait_short();
		wait_short();
	} else if (slot_pic[sprites[n]->slot] == 0x14 || slot_pic[sprites[n]->slot] == 0x23
	    || slot_pic[sprites[n]->slot] == 0x36 || slot_pic[sprites[n]->slot] == 0x39) {
		s = sprites[n]->slot;
		str[1] = 0;
		first = sprites[n]->str[0];
		for (i = 0; sprites[n]->str[i] != 0; i++) {
			str[0] = sprites[n]->str[i];
			if (slot_pic[sprites[n]->slot] == 0x36 && str[0] == 8) {
				sprites[n]->str[i] = 9;
				i--;
			}
			x = sprites[n]->x - picslots[s].hdr[6 + sprites[n]->flip % 2 + first * 2]
			    + picslots[s].hdr[6 + sprites[n]->flip % 2 + str[0] * 2];
			y = sprites[n]->y - picslots[s].fy[first] + picslots[s].fy[str[0]];
			put_frames(s, x, y, sprites[n]->left, sprites[n]->right, sprites[n]->flip, 0, str);
		}
	} else
		put_frames(sprites[n]->slot, sprites[n]->x, sprites[n]->y, sprites[n]->left,
		    sprites[n]->right, sprites[n]->flip, 0, sprites[n]->str);
}

/* Queue the puff of smoke at row, col (a monster dies or appears) and step it. */
queue_puff(row, col)
int row, col;
{
	int slot, flip;
	char buf[12];
	int k, key;

	if (puff_step[row][col] == -1)
		return;
	if (puff_tick == 1 && puff_step[row][col] == 1)
		puff_sound = 1;
	slot = 0;
	k = 1;
	flip = 0;
	switch (row * 10 + puff_step[row][col]) {
	case 0:
		k = 5;
		break;
	case 1:
		k = 3;
		break;
	case 2:
		k = 3;
		flip = 1;
		break;
	case 3:
	case 11:
		k = 2;
		break;
	case 4:
	case 12:
		k = 2;
		flip = 1;
		break;
	case 5:
	case 13:
		k = 1;
		break;
	case 6:
	case 14:
		k = 1;
		flip = 1;
		break;
	case 7:
	case 15:
		puff_step[row][col] = -1;
		return;
	case 10:
		k = 4;
		break;
	}
	buf[0] = k;
	buf[1] = 0;
	key = 30;
	switch (row * 10 + col) {
	case 13:
	case 14:
		key = 9;
		break;
	case 11:
	case 12:
		key = 19;
		break;
	case 10:
		key = 14;
		break;
	case 3:
	case 4:
		key = 24;
		break;
	case 1:
	case 2:
		key = 50;
		break;
	case 0:
		key = 29;
		break;
	}
	add_sprite(key, slot, picslots[slot].hdr[6 + k * 2] + puff_x[row][col],
	    picslots[slot].fy[k] + puff_y[row][col] - (row == 1 ? 8 : 0),
	    0x48, 0xf8, flip, buf);
	if (puff_tick == 0)
		puff_step[row][col]++;
}

/* Animate a spell or missile from member i of group g at member ti of group
   tg; with puff = 1 it ends in smoke. row: 1 = the target is far. */
show_bolt(g, i, kind, row, tg, ti, puff)
int g, i, kind, row, tg, ti, puff;
{
	int slot, c, j, flip, first, p, d[3], gl, key, odd, away;
	char buf[12];

	if (g == 0 && groups[g]->m[i].tgroup == 0)
		return;
	anim_cycle();
	slot = kind < 5 ? 7 : kind < 13 ? 8 : 9;
	p = kind < 5 ? kind : kind < 13 ? kind - 5 : kind - 13;
	if (g == 0 || g == 6) {
		away = 0;
		first = 0;
		d[0] = 2;
		d[1] = 1;
		d[2] = 0;
		if (i % 2 == 0) {
			odd = 0;
			flip = 0;
		} else {
			odd = 1;
			flip = 1;
		}
	} else {
		away = 1;
		first = -1;
		d[0] = 0;
		d[1] = 1;
		d[2] = 2;
		if (ti == -1 || ti % 2 == 0) {
			odd = 0;
			flip = kind == 6 || kind == 8 || kind >= 10 && kind <= 13 || kind == 15 ? 0 : 1;
		} else {
			odd = 1;
			flip = kind == 6 || kind == 8 || kind >= 10 && kind <= 13 || kind == 15 ? 1 : 0;
		}
	}
	play_sound(bolt_sound);
	c = picslots[slot].cel[p];
	for (j = 0; j < 3; j++) {
		key = 42;
		gl = picslots[slot].cels[c].glyph + d[j];
		buf[0] = gl;
		buf[1] = 0;
		draw_step = -2;
		anim_step();
		add_sprite(key, slot, bolt_xy[kind][away][odd][j][0], bolt_xy[kind][away][odd][j][1],
		    0x48, 0xf8, flip, buf);
		do
			anim_step();
		while (draw_step != -2);
	}
	if (puff == 1) {
		puff_step[row][0] = first;
		puff_tick = 0;
		pause(2);
	}
}

get_name(str, g, i)
char *str;
int g, i;
{
	if (g == 0)
		strcpy(str, party[i].name);
	else
		strcpy(str, mon_recs[g]->name[groups[g]->vague][0]);
}

/* Print str in the message window, breaking lines at spaces. */
wrap_text(str, color)
char *str;
int color;
{
	int sp, n;
	char buf[80];
	char *p;

	strcpy(buf, str);
	p = buf;
	while (strlen(p) > 0) {
		sp = find_char(p, ' ');
		n = sp < 0 ? strlen(p) : sp;
		if (msg_win->cx + n + 1 > msg_win->w)
			newline(msg_win);
		if (msg_win->cx == 0)
			msg_win->cx++;
		if (sp >= 0) {
			p[sp] = 0;
			win_puts(msg_win, p, color);
			msg_win->cx++;
			p += sp;
			p += 1;
		} else {
			win_puts(msg_win, p, color);
			msg_win->cx++;
			*p = 0;
		}
	}
}

center(str, color, row)
char *str;
int color, row;
{
	int x;

	x = 20 - (strlen(str) + 1) / 2;
	if (x < 0)
		x = 0;
	set_cursor(msg_win, x, row);
	wrap_text(str, color);
}

say_msg(msg, color, row)
int msg, color, row;
{
	char buf[80];

	get_message(msg, buf);
	center(buf, color, row);
}

/* Print up to three texts, centred as one line. */
sentence(s1, s2, s3, c1, c2, c3)
char *s1, *s2, *s3;
int c1, c2, c3;
{
	int x, n;

	n = (*s1 ? 1 : 0) + (*s2 ? 1 : 0) + (*s3 ? 1 : 0);
	x = 20 - (strlen(s1) + strlen(s2) + strlen(s3) + n) / 2;
	if (x < 0)
		x = 0;
	set_cursor(msg_win, x, msg_win->cy);
	if (*s1)
		wrap_text(s1, c1);
	if (*s2)
		wrap_text(s2, c2);
	if (*s3)
		wrap_text(s3, c3);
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

/* Pick a body part by the percentages in t. */
pick_part(t)
unsigned char *t;
{
	int r;
	register int i;

	r = rnd(100);
	for (i = 0; i < 8; i++) {
		if (t[i] > r)
			return i;
		r -= t[i];
	}
	return 4;
}

/* The acting member's hand s is now empty: bare hand values, no more actions. */
reset_slot(s)
int s;
{
	int a, i;

	party[act_member].slots[s].range = 0;
	party[act_member].slots[s].poison = 0;
	for (i = 0; i < 8; i++)
		party[act_member].slots[s].special[i] = 0;
	party[act_member].slots[s].hit = 0;
	party[act_member].slots[s].dmg.n = 2;
	party[act_member].slots[s].dmg.sides = 2;
	party[act_member].slots[s].dmg.base = 0;
	party[act_member].slots[s].ways = 0x20;
	a = party[act_member].skill[9] / 5;
	i = party[act_member].skill[0x1d] / 5;
	if (party[act_member].klass == 13 || party[act_member].klass == 12) {
		party[act_member].slots[s].dmg.sides = a / 3 + 2;
		party[act_member].slots[s].ways |= 0x40;
		party[act_member].slots[s].special[6] = i + 5;
	} else {
		if (a > 0) {
			party[act_member].slots[s].dmg.sides = a / 4 + 1;
			party[act_member].slots[s].ways |= 0x40;
		}
		if (i > 0)
			party[act_member].slots[s].special[6] = i;
	}
	groups[0]->m[act_member].action = 10;
	for (a = 0; a < 4; a++)
		groups[0]->m[act_member].init[a] = 0;
}

/* Use one charge of the acting member's item k; remove it with the last. */
use_charge(k)
int k;
{
	int i, j;
	struct enc e;

	if (party[act_member].items[k].charges > 0 && --party[act_member].items[k].charges == 0) {
		for (j = 0; j < 8; j++)
			if (party[act_member].equip[j] == k) {
				switch (j) {
				case 0:
				case 1:
					reset_slot(j);
					break;
				case 2:
					party[act_member].ac[2] = 0;
					break;
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					party[act_member].ac[j] = party[act_member].ac[0];
					break;
				}
				party[act_member].equip[j] = 0xff;
			}
		party[act_member].items[k].id = 0;
		party[act_member].nitems--;
		for (i = k; i < party[act_member].nitems; i++) {
			party[act_member].items[i] = party[act_member].items[i + 1];
			for (j = 0; j < 8; j++)
				if (party[act_member].equip[j] == i + 1)
					party[act_member].equip[j] = i;
		}
		sum_load(act_member);
		e = burden(act_member);
		party[act_member].tiring = e.sp;
	}
}
