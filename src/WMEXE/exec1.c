/* WMEXE: carries out a combat round. This file: the physical attack and the
   display routines it needs. */
/* udata: 0x4ff8 */
#include "wiz.h"
#include "combat.h"

extern int dat_500a;			/* message window line for effects */
extern char dat_500c[], dat_505c[], dat_50ac[];
extern int dat_50fc;			/* 1: the spell comes from a weapon */
extern int dat_50fe[][5];		/* puff of smoke: frame by position, -1 = none */
extern int dat_5112;			/* 1: puff done, redraw */
extern int dat_5114;			/* spell sound */
extern int dat_3644;			/* frame counter, mod 3 */
extern int dat_435a;			/* initiative count */
extern int dat_435c, dat_435e;		/* acting member and group */
extern struct window *dat_4fb6;		/* message window */
extern int dat_4fc8;			/* message delay */
extern int dat_4fcc;
extern int dat_4352;
extern int dat_4ecc, dat_4ece, dat_4ed4, dat_4ed6;
extern int dat_006a[][5], dat_007e[][5];
extern unsigned char dat_038e[][2][2][3][2];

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

	dat_500a = 4;
	lvl = (m->level - dat_43a8[g]->m[i].level) * 3;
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
				if (dat_435e != 0) {
					n = 0;
					switch (dat_43b6[dat_435e]->special) {
					case 3:
						n = roll(mkdice(p * 2, 5, p * 3));
						spend_sp(&dat_43a8[g]->m[i], n);
						msg = 0xea7;
						break;
					case 11:
						if (rnd(100) > dat_43b6[g]->resist[13]) {
							n = roll(mkdice(1, 4, 0));
							dat_43a8[g]->m[i].maxhp -= n;
							dat_43a8[g]->m[i].hp -= n;
							if (dat_43a8[g]->m[i].maxhp < 1)
								dat_43a8[g]->m[i].maxhp = 1;
							if (g == 0) {
								party[i].hp = dat_43a8[g]->m[i].hp;
								party[i].maxhp = dat_43a8[g]->m[i].maxhp;
							}
							msg = 0xea8;
						}
						break;
					}
					if (n > 0) {
						get_name(dat_500c, g, i);
						get_message(msg, dat_505c);
						if (n > 0) {
							itoa(n, dat_50ac);
							str_subst(dat_505c, dat_50ac, '$');
						}
						get_message(0xea6, dat_50ac);
						clear_msg(4);
						sentence(dat_500c, dat_50ac, dat_505c, g == 0 ? 1 : 5, 5, 5);
						if (g == 0) {
							play_sound(party[i].sex + 8);
							draw_member(i, 1);
						}
						pause(dat_4fc8 / 2);
						if (dat_43a8[g]->m[i].hp <= 0)
							inflict(g, i, 0xd9e, 0, 3, lvl, 6, 6, 0xd50, 0);
					}
				}
				break;
			case 6:
				msg = g == 0 ? 11 : 13;
				if (rnd(100) > dat_43b6[g]->resist[msg] - lvl) {
					clear_msg(4);
					say_msg(0xda7, 5, 4);
					pause(dat_4fc8 / 4);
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
	dat_500a = 4;
	get_name(dat_500c, dat_435e, dat_435c);
	dat_50ac[0] = 0;
	dat_505c[0] = 0;
	if (dat_435e == 0) {
		get_message(mode + 0xd16, dat_50ac);
		k = party[dat_435c].equip[hand];
		if (mode == 8)
			k = party[dat_435c].equip[1];
		if (m->away != 0 && mode != 4 && mode != 8)
			get_message(rnd(2) + 0xd39, dat_50ac);
		if (k != 0xff) {
			db_io(1, &rec, party[dat_435c].items[k].id, 0);
			strcpy(dat_505c, rec.name);
			if (mode == 4 || mode == 8) {
				if (mode == 4 && rec.spell != 0) {
					spell = rec.spell;
					get_message(0xd38, dat_50ac);
				}
				switch (party[dat_435c].items[k].glyph) {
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
	} else if (dat_43b6[dat_435e]->att_kind[hand] <= 3) {
		get_message(mode + 0xd16, dat_50ac);
		if (m->away != 0 && mode != 4 && mode != 8)
			get_message(rnd(2) + 0xd39, dat_50ac);
		if (mode == 4 || mode == 8) {
			d = dat_43b6[dat_435e]->att[hand].dmg;
			switch (dat_43b6[dat_435e]->weapon[hand]) {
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
				get_message(0xd38, dat_50ac);
		}
		if (dat_43b6[dat_435e]->weapon[hand] > 0)
			get_message(dat_43b6[dat_435e]->weapon[hand] + 0xed7, dat_505c);
	} else
		get_message(dat_43b6[dat_435e]->att_kind[hand] + 0xd2b, dat_50ac);
	sentence(dat_500c, dat_50ac, dat_505c, dat_435e == 0 ? 1 : 6, 14, 11);
	if (spell == -1) {
		get_name(dat_500c, g, i);
		center(dat_500c, g == 0 ? 1 : 6, 2);
	}
	if (fx != -1) {
		start_fx(g, i, fx, spell == -1 ? 0 : 1);
		snd = 1;
	}
	diff = (dat_43b6[g]->stats[3] + dat_43b6[g]->stats[2] + dat_43b6[g]->stats[1]
	    - (dat_43b6[dat_435e]->stats[3] + dat_43b6[dat_435e]->stats[2]
	    + dat_43b6[dat_435e]->stats[1])) / 2;
	bonus = m->dmg_mod;
	if (dat_435e == 0) {
		if (mode == 4)
			skill = 5;
		else if (party[dat_435c].equip[hand] != 0xff)
			switch (party[dat_435c].items[party[dat_435c].equip[hand]].glyph) {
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
		if (skill != 9 || party[dat_435c].skill[9] > 0 || party[dat_435c].klass == 12
		    || party[dat_435c].klass == 13)
			skill_up(dat_435c, skill, 2);
		e = burden(dat_435c);
		hb = hand == 0 ? e.hit1 : e.hit2;
		hit = fatigue(0, m->sp, m->maxsp) + party[dat_435c].hit_pen
		    + party[dat_435c].slots[hand].hit + m->hit_mod * 5 + diff + hb
		    - party[dat_435c].skill[skill] / 3;
		d = party[dat_435c].slots[hand].dmg;
		w = &party[dat_435c].slots[hand];
		k1 = party[dat_435c].equip[hand];
		if (mode == 8) {
			k2 = party[dat_435c].equip[1];
			if (party[dat_435c].equip[1] != 0xff
			    && party[dat_435c].items[party[dat_435c].equip[1]].kind == 4) {
				d = party[dat_435c].slots[1].dmg;
				w = &party[dat_435c].slots[1];
				hit += party[dat_435c].slots[1].hit;
				bonus = 0;
				use_charge(k2);
			}
		} else if (mode == 4) {
			if (party[dat_435c].items[k1].kind == 14
			    || party[dat_435c].items[k1].kind < 12
			    && party[dat_435c].items[k1].kind != 2)
				party[dat_435c].items[k1].charges = 1;
			bonus = 0;
			use_charge(k1);
		}
		acb = fatigue(1, dat_43a8[g]->m[i].sp, dat_43a8[g]->m[i].maxsp)
		    + dat_43a8[g]->m[i].ac_mod;
		if (dat_4ed4 > 0)
			acb += dat_4ed6;
		nac = dat_43b6[g]->ac[0] + acb;
		ac = dat_43b6[g]->way_ac[mode] + acb;
	} else {
		hit = fatigue(0, m->sp, m->maxsp) + m->hit_mod * 5
		    + dat_43b6[dat_435e]->att[hand].hit + diff;
		d = dat_43b6[dat_435e]->att[hand].dmg;
		w = &dat_43b6[dat_435e]->att[hand];
		if (mode == 4 || mode == 8)
			bonus = 0;
		if (g == 0) {
			e = burden(i);
			acp = e.ac;
		} else
			acp = 0;
		acb = fatigue(1, dat_43a8[g]->m[i].sp, dat_43a8[g]->m[i].maxsp)
		    + dat_43a8[g]->m[i].ac_mod;
		if (g == 0 && dat_4ecc > 0)
			acb -= dat_4ece;
		nac = dat_43b6[g]->ac[0] + acb + acp;
		ac = acb + acp;
		if (g != 0)
			ac += dat_43b6[g]->way_ac[mode];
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
	if (dat_43a8[g]->m[i].cond[4] > 0 || dat_43a8[g]->m[i].cond[2] > 0
	    || dat_43a8[g]->m[i].cond[3] > 0 || dat_43a8[g]->m[i].status == 2) {
		nac = 15;
		mult = 2;
	}
	if (dat_43a8[g]->m[i].cond[8] > 0 || dat_43a8[g]->m[i].cond[1] > 0)
		nac += 4;
	strong = 0;
	if (dat_43b6[dat_435e]->stats[0] > 15)
		strong++;
	if (dat_43b6[dat_435e]->stats[0] > 17)
		strong++;
	bonus += strong;
	swings = rnd(dat_43b6[dat_435e]->swings - dat_43a8[g]->m[i].speed_mod / 10) + 1;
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
	if (dat_43a8[g]->m[i].action == 7) {
		nac = nac > 10 ? nac : 10;
		mult = 2;
	}
	if (dat_43a8[g]->m[i].cond[4] == 0 && dat_43a8[g]->m[i].cond[2] == 0
	    && dat_43a8[g]->m[i].cond[3] == 0 && dat_43a8[g]->m[i].status == 0) {
		if (dat_43a8[g]->m[i].action == 1) {
			switch (dat_43a8[g]->m[i].arg[0]) {
			case 0:
				if (g == 0) {
					nac -= party[i].skill[8] / 10 + 1;
					skill_up(i, 8, 2);
				} else
					nac -= dat_43a8[g]->m[i].level / 4 + 1;
				mult = 1;
				break;
			case 1:
				nac -= 2;
				mult = 1;
				break;
			case 2:
				if (mode != 4 && mode != 8) {
					dat_43a8[g]->m[i].action = 0;
					dat_43a8[g]->m[i].nact = 0;
					dat_43a8[g]->m[i].init[0] = dat_435a - 1;
					dat_43a8[g]->m[i].tgroup = dat_435e;
					dat_43a8[g]->m[i].tmember = dat_435c;
					dat_43a8[g]->m[i].arg[1] = -1;
					dat_43a8[g]->m[i].arg[0] = 0xff;
					if (g == 0) {
						for (b = 7; b >= 0; b--)
							if (sub_28af(&party[i].slots[0].ways, b) == 1)
								dat_43a8[g]->m[i].arg[0] = b;
					} else
						for (b = 7; b >= 0; b--)
							if (sub_28af(&dat_43b6[g]->att[0].ways, b) == 1)
								dat_43a8[g]->m[i].arg[0] = b;
					if (dat_43a8[g]->m[i].arg[0] == 0xff)
						dat_43a8[g]->m[i].arg[0] = 8;
					dat_43a8[g]->m[i].hand[0] = 0;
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
	if (dat_435e != 0 && snd == 0 && dat_43b6[1]->music > 0 && dat_43b6[1]->music != 6
	    && dat_43b6[dat_435e]->music == dat_43b6[1]->music)
		play_sound(14);
	pause(dat_4fc8 / 4);
	for (n = 0; n < swings && dat_43a8[g]->m[i].status < 3; n++) {
		r = dat_4fcc == 0 ? rnd(100) : 0;
		if (g == 0) {
			part = pick_part(dat_43b6[dat_435e]->part[1]);
			pac = dat_43b6[g]->ac[part] + ac;
		} else {
			part = pick_part(dat_43b6[g]->part[0]);
			pac = dat_43b6[g]->ac[part] + ac;
		}
		if (dat_43a8[g]->m[i].status == 2)
			pac = pac > 0 ? 0 : pac;
		clear_lines(dat_4fb6, 0, 3, 0x27, 4);
		if (snd == 0)
			play_sound(6);
		if (dat_43b6[g]->type == 0x16 && spell == -1) {
			if (dat_435e == 0) {
				if (party[dat_435c].equip[hand] != 0xff) {
					if (party[dat_435c].items[party[dat_435c].equip[hand]].id != 0x1ca
					    || dat_4352 == 0)
						r = 0;
					else
						mult = 1;
				} else
					r = 0;
			} else
				r = 0;
		}
		if ((mode == 4 || mode == 8) && rnd(100) < dat_43a8[g]->wards[2]) {
			say_msg(0xc8e, 14, 3);
			play_sound(7);
		} else if (r >= 5 && (r >= 95 || hit - nac * 5 < r || spell != -1)) {
			if (spell != -1) {
				pow = spell / 256;
				sp = spell % 256;
				dat_50fc = 1;
				cast_spell(m, sp, pow);
			} else {
				say_msg(0xce6, 4, 3);
				play_sound(7);
				if (dat_43b6[g]->type == 0x11)
					get_message(part + 0xd02, dat_500c);
				else
					get_message(part + 0xcf8, dat_500c);
				unused++;
				if (m->away == 1)
					m->away = -1;
				dmg = (roll(d) + bonus) * mult;
				if (dmg > 0 && (r >= 95 || hit - pac * 5 < r)) {
					itoa(dmg, dat_50ac);
					get_message(0xcea, dat_505c);
					set_cursor(dat_4fb6, 0, 4);
					sentence(dat_500c, dat_50ac, dat_505c, 4, 5, 5);
					dat_43a8[g]->m[i].hp -= dmg;
					dat_43a8[g]->m[i].cond[2] = 0;
					t = dat_43a8[g]->m[i].cond[3] - (rnd(3) + 2);
					if (t < 0)
						t = 0;
					if (t > 255)
						t = 255;
					dat_43a8[g]->m[i].cond[3] = t;
					if (dat_43a8[g]->m[i].hp <= 0) {
						pause(dat_4fc8 / 4);
						inflict(g, i, 0xd9e, 0, 3, 0, 6, 6, 0xd50, 0);
						if (m->away == -1)
							m->away = 1;
					} else {
						if (g == 0) {
							play_sound(2);
							draw_member(i, 1);
						}
						pause(dat_4fc8 / 4);
						if (dat_43b6[g]->type != 0x16)
							side_effects(m, w, g, i);
					}
				} else {
					get_message(0xce7, dat_50ac);
					set_cursor(dat_4fb6, 0, 4);
					dat_505c[0] = 0;
					sentence(dat_500c, dat_50ac, dat_505c, 4, 14, 0);
				}
			}
		} else
			say_msg(0xce5, 14, 3);
		pause(dat_4fc8 / 4);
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
	party[n].hp = dat_43a8[0]->m[n].hp;
	party[n].sp = dat_43a8[0]->m[n].sp;
	party[n].status = dat_43a8[0]->m[n].status;
	movmem(dat_43a8[0]->m[n].cond, party[n].cond, 10);
	party[n].poison = dat_43a8[0]->m[n].poison;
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
	int k, key, f;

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
	add_sprite(key, s, dat_36de[s].off[row][col][0] + dat_4348[row][col] + f,
	    dat_36de[s].off[row][col][1] + dat_433e[row][col] + dat_36de[s].fy[k],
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

/* Queue the puff of smoke at row, col (a monster dies or appears) and step it. */
queue_puff(row, col)
int row, col;
{
	int slot, flip;
	char buf[12];
	int k, key;

	if (dat_50fe[row][col] == -1)
		return;
	if (dat_3644 == 1 && dat_50fe[row][col] == 1)
		dat_5112 = 1;
	slot = 0;
	k = 1;
	flip = 0;
	switch (row * 10 + dat_50fe[row][col]) {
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
		dat_50fe[row][col] = -1;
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
	add_sprite(key, slot, dat_36de[slot].hdr[6 + k * 2] + dat_006a[row][col],
	    dat_36de[slot].fy[k] + dat_007e[row][col] - (row == 1 ? 8 : 0),
	    0x48, 0xf8, flip, buf);
	if (dat_3644 == 0)
		dat_50fe[row][col]++;
}

/* Animate a spell or missile from member i of group g at member ti of group
   tg; with puff = 1 it ends in smoke. row: 1 = the target is far. */
show_bolt(g, i, kind, row, tg, ti, puff)
int g, i, kind, row, tg, ti, puff;
{
	int slot, c, j, flip, first, p, d[3], gl, key, odd, away;
	char buf[12];

	if (g == 0 && dat_43a8[g]->m[i].tgroup == 0)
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
	play_sound(dat_5114);
	c = dat_36de[slot].cel[p];
	for (j = 0; j < 3; j++) {
		key = 42;
		gl = dat_36de[slot].cels[c].glyph + d[j];
		buf[0] = gl;
		buf[1] = 0;
		dat_4358 = -2;
		anim_step();
		add_sprite(key, slot, dat_038e[kind][away][odd][j][0], dat_038e[kind][away][odd][j][1],
		    0x48, 0xf8, flip, buf);
		do
			anim_step();
		while (dat_4358 != -2);
	}
	if (puff == 1) {
		dat_50fe[row][0] = first;
		dat_3644 = 0;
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
		strcpy(str, dat_43b6[g]->name[dat_43a8[g]->vague][0]);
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
		sp = sub_3350(p, ' ');
		n = sp < 0 ? strlen(p) : sp;
		if (dat_4fb6->cx + n + 1 > dat_4fb6->w)
			newline(dat_4fb6);
		if (dat_4fb6->cx == 0)
			dat_4fb6->cx++;
		if (sp >= 0) {
			p[sp] = 0;
			win_puts(dat_4fb6, p, color);
			dat_4fb6->cx++;
			p += sp;
			p += 1;
		} else {
			win_puts(dat_4fb6, p, color);
			dat_4fb6->cx++;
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
	set_cursor(dat_4fb6, x, row);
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
	set_cursor(dat_4fb6, x, dat_4fb6->cy);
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
	if (dat_00cc[party[n].items[k].kind] == 1) {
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

	party[dat_435c].slots[s].range = 0;
	party[dat_435c].slots[s].poison = 0;
	for (i = 0; i < 8; i++)
		party[dat_435c].slots[s].special[i] = 0;
	party[dat_435c].slots[s].hit = 0;
	party[dat_435c].slots[s].dmg.n = 2;
	party[dat_435c].slots[s].dmg.sides = 2;
	party[dat_435c].slots[s].dmg.base = 0;
	party[dat_435c].slots[s].ways = 0x20;
	a = party[dat_435c].skill[9] / 5;
	i = party[dat_435c].skill[0x1d] / 5;
	if (party[dat_435c].klass == 13 || party[dat_435c].klass == 12) {
		party[dat_435c].slots[s].dmg.sides = a / 3 + 2;
		party[dat_435c].slots[s].ways |= 0x40;
		party[dat_435c].slots[s].special[6] = i + 5;
	} else {
		if (a > 0) {
			party[dat_435c].slots[s].dmg.sides = a / 4 + 1;
			party[dat_435c].slots[s].ways |= 0x40;
		}
		if (i > 0)
			party[dat_435c].slots[s].special[6] = i;
	}
	dat_43a8[0]->m[dat_435c].action = 10;
	for (a = 0; a < 4; a++)
		dat_43a8[0]->m[dat_435c].init[a] = 0;
}

/* Use one charge of the acting member's item k; remove it with the last. */
use_charge(k)
int k;
{
	int i, j;
	struct enc e;

	if (party[dat_435c].items[k].charges > 0 && --party[dat_435c].items[k].charges == 0) {
		for (j = 0; j < 8; j++)
			if (party[dat_435c].equip[j] == k) {
				switch (j) {
				case 0:
				case 1:
					reset_slot(j);
					break;
				case 2:
					party[dat_435c].ac[2] = 0;
					break;
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					party[dat_435c].ac[j] = party[dat_435c].ac[0];
					break;
				}
				party[dat_435c].equip[j] = 0xff;
			}
		party[dat_435c].items[k].id = 0;
		party[dat_435c].nitems--;
		for (i = k; i < party[dat_435c].nitems; i++) {
			party[dat_435c].items[i] = party[dat_435c].items[i + 1];
			for (j = 0; j < 8; j++)
				if (party[dat_435c].equip[j] == i + 1)
					party[dat_435c].equip[j] = i;
		}
		sum_load(dat_435c);
		e = burden(dat_435c);
		party[dat_435c].tiring = e.sp;
	}
}
