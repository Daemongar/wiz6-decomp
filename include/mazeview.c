/* Maze view: shared by WMELE (CS:74ef-92e8) and WMAZE (CS:7ade-98d7).
   The game links the same object into both overlays; each module's
   view.c includes this file. Its BSS lies 0xd8 lower in WMAZE. */

extern int dat_433c, anim_frame;
extern char *dat_4fbc;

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

extern int vdepth;
extern char view_a[][3], view_c[][3], view_d[][3];	/* [depth][side + 1] */
extern int view_b[][3], view_e[][3];
extern char vis[][8];

/* Look at the square off to the side (-1, 0, 1) at depth vdepth and
   note what to draw there. */
look_side(mx, my, x, y, z, off)
int mx, my, x, y, z, off;
{
	int u, r, f, d;
	register int bit, v;

	if (off != 0 && step_pos(&mx, &my, &x, &y, &z, off, 0) != 0) {
		if (vdepth == 0 && off == 0)
			dat_433c = 0;
		if (game_state_arg == 10 || game_state_arg == 12) {
			view_a[vdepth][off + 1] = 1;
			view_b[vdepth][off + 1] = 1;
			return 0;
		}
		return 2;
	}
	bit = z * 64 + y * 8 + x;
	if (sub_28af(dat_4faa->f43a, bit) == 1) {
		switch (game_state_arg) {
		case 0: case 4: case 5: case 12:
			if (game_state_arg == 12 && z < 9)
				view_b[vdepth][off + 1] = 1;
			else {
				view_c[vdepth][off + 1] = 1;
				switch (off) {
				case -1:
					vis[0][vdepth] = 0;
					vis[1][vdepth] = 0;
					vis[2][vdepth] = 0;
					break;
				case 0:
					vis[3][vdepth] = 0;
					break;
				case 1:
					vis[4][vdepth] = 0;
					vis[5][vdepth] = 0;
					vis[6][vdepth] = 0;
					break;
				}
				return 0;
			}
			break;
		case 1:
			view_d[vdepth][off + 1] = 1;
			view_a[vdepth][off + 1] = 1;
			break;
		case 2: case 3: case 6: case 11: case 13:
			view_d[vdepth][off + 1] = 1;
			break;
		case 8: case 10:
			view_b[vdepth][off + 1] = 1;
			break;
		}
	}
	if (sub_28af(dat_4faa->f49a, bit) == 1) {
		switch (game_state_arg) {
		case 0: case 1: case 3: case 4: case 6: case 8:
		case 10: case 11: case 12: case 13:
			view_a[vdepth][off + 1] = 1;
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
			view_e[vdepth][off + 1] = 1;
			break;
		case 7: r = 4; break;
		case 8: r = 7; break;
		case 9: r = 10; break;
		case 10: r = 11; break;
		case 11: r = 12; break;
		case 12: r = 13; break;
		case 13:
			view_b[vdepth][off + 1] = 1;
			break;
		case 14:
			view_d[vdepth][off + 1] = 1;
			break;
		case 15:
			view_a[vdepth][off + 1] = 1;
			break;
		}
	}
	if (r != 0 && vdepth == 0 && off == 0)
		dat_433c = 0;
	return r;
}

/* What is drawn facing the square off to the side at this depth. */
face_a(mx, my, x, y, z, off)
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
face_b(mx, my, x, y, z, off)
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

extern int vparity, vparity2, dat_363e;
extern int dat_0052[][3];

/* Draw the walls, doors and specials of the square at depth d, side off. */
draw_square(d, kind, off, x, y, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10,
    w11, w12, w13, w14, w15, w16, w17, w18, w19, w20, w21, w22, w23, w24,
    w25, w26, w27, w28, w29)
int d, kind, off, x, y, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10;
int w11, w12, w13, w14, w15, w16, w17, w18, w19, w20, w21, w22, w23, w24;
int w25, w26, w27, w28, w29;
{
	if (view_a[d][off] == 0)
		sub_36ac(vparity ? w1 + d : w0 + d, 1, vparity ? w0 + d : -1);
	if (d < 3) {
		if (kind == 2 || kind >= 7)
			sub_36ac(vparity2 ? w3 + d : w2 + d, 1, vparity2 ? w2 + d : -1);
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
			sub_36ac(vparity2 ? w14 + d : w13 + d, 1, vparity2 ? w13 + d : -1);
			break;
		case 6:
			sub_36ac(vparity2 ? w16 + d : w15 + d, 1, vparity2 ? w15 + d : -1);
			break;
		case 7:
			sub_36ac(vparity2 ? w18 + d : w17 + d, 0, -1);
			break;
		case 8:
			if (d > 0 || off == 1)
				queue_glyph(1, dat_0052[d][off], 0,
				    (vparity2 && d < 2 ? 18 : 0) + d * 2 + anim_frame + 1, x, y, d);
			break;
		case 9:
			if (d > 0 || off == 1)
				queue_glyph(2, dat_0052[d][off], 0, d + 1, x, y, d);
			break;
		case 10: case 11: case 12: case 13:
			sub_36ac(vparity2 ? w20 + d : w19 + d, 0, vparity2 ? w19 + d : -1);
			if (kind == 11)
				sub_36ac(vparity2 ? w22 + d : w21 + d, 0, vparity2 ? w21 + d : -1);
			else if (kind == 12)
				sub_36ac(vparity2 ? w24 + d : w23 + d, 0, vparity2 ? w23 + d : -1);
			else if (kind == 13)
				sub_36ac(w25 + d, 0, -1);
			break;
		case 14:
			if (d == 0 && off == 1)
				sub_36ac(0x158, 0, vparity2 ? 0x158 : -1);
			break;
		}
	}
	if (view_d[d][off] == 0) {
		if (view_b[d][off] == 0) {
			sub_36ac(vparity ? w27 + d : w26 + d, 1, vparity ? w26 + d : -1);
			if (d == 1 && off == 1 && view_e[d][off] == 1)
				sub_36ac(0x159, 0, vparity ? 0x159 : -1);
		} else
			sub_36ac((vparity + anim_frame) % 2 ? w29 + d : w28 + d, 1,
			    (vparity + anim_frame) % 2 ? w28 + d : -1);
	}
}

/* Draw the square straight ahead at depth d. */
draw_ahead(d, kind, a, b, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11)
int d, kind, a, b, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11;
{
	if (d == 3 && kind != 0 || kind == 2 || kind >= 7)
		sub_36ac(vparity ? w1 + d : w0 + d, 1, vparity ? w0 + d : -1);
	if (d < 3)
		switch (kind) {
		case 1: case 3: case 4:
			sub_36ac(vparity ? w3 + d : w2 + d, 1, vparity ? w2 + d : -1);
			if (kind == 3)
				sub_36ac(w4 + d, d < 3 ? 0 : 1, -1);
			else if (kind == 4)
				sub_36ac(w5 + d, d < 3 ? 0 : 1, -1);
			break;
		case 5: case 6:
			sub_36ac(vparity ? w7 + d : w6 + d, 1, vparity ? w6 + d : -1);
			break;
		case 7:
			sub_36ac(vparity ? w9 + d : w8 + d, 0, vparity ? w8 + d : -1);
			break;
		case 8:
			queue_glyph(1, 0, 0, d * 2 + a + anim_frame, 0x48, 0xf8, d);
			break;
		case 9:
			queue_glyph(2, 0, 0, d + b, 0x48, 0xf8, d);
			break;
		case 10: case 11: case 12: case 13:
			sub_36ac(vparity ? w11 + d : w10 + d, 0, vparity ? w10 + d : -1);
			break;
		}
}

/* Draw the side wall and door of the square at depth d. */
draw_sidewall(d, off, w0, w1, w2, w3, w4, w5)
int d, off, w0, w1, w2, w3, w4, w5;
{
	if (view_a[d][off] == 0)
		sub_36ac(vparity ? w1 + d : w0 + d, 1, vparity ? w0 + d : -1);
	if (view_d[d][off] == 0) {
		if (view_b[d][off] == 0)
			sub_36ac(vparity ? w3 + d : w2 + d, 1, vparity ? w2 + d : -1);
		else
			sub_36ac((vparity + anim_frame) % 2 ? w5 + d : w4 + d, 1,
			    (vparity + anim_frame) % 2 ? w4 + d : -1);
	}
}

extern int vmaxdepth;

/* A wall ahead at depth d hides what is behind it. */
occl_ahead(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || view_c[d][1] == 1) {
		vis[3][d + 1] = 0;
		vis[3][d + 2] = 0;
		vis[3][d + 3] = 0;
		vis[1][d + 1] = 0;
		vis[4][d + 1] = 0;
		vis[0][d + 2] = 0;
		vis[1][d + 2] = 0;
		vis[4][d + 2] = 0;
		vis[5][d + 2] = 0;
		if (d + 3 < vmaxdepth)
			vmaxdepth = d + 3;
	}
}

/* Left side wall at depth d. */
occl_left(d, kind)
int d, kind;
{
	if (kind != 0 || view_c[d][1] == 1) {
		vis[1][d] = 0;
		vis[0][d + 1] = 0;
		vis[2][d + 2] = 0;
	}
}

/* Right side wall at depth d. */
occl_right(d, kind)
int d, kind;
{
	if (kind != 0 || view_c[d][1] == 1) {
		vis[4][d] = 0;
		vis[5][d + 1] = 0;
		vis[6][d + 2] = 0;
	}
}

/* Wall ahead-left at depth d. */
occl_al(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || view_c[d][0] == 1)
		vis[2][d + 1] = 0;
}

/* Wall ahead-left, one further. */
occl_al2(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || view_c[d][0] == 1) {
		vis[0][d + 1] = 0;
		vis[2][d + 2] = 0;
	}
}

/* Wall ahead-right, one further. */
occl_ar2(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || view_c[d][2] == 1) {
		vis[5][d + 1] = 0;
		vis[6][d + 2] = 0;
	}
}

/* Wall ahead-right at depth d. */
occl_ar(d, kind)
int d, kind;
{
	if (kind == 2 || kind >= 5 || view_c[d][2] == 1)
		vis[6][d + 1] = 0;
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
extern int vk_ahead, vk_left, vk_right, vk_sidel, vk_sider;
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
		vis[3][i] = 1;
		vis[0][i] = 1;
		vis[1][i] = 1;
		vis[4][i] = 1;
		vis[5][i] = 1;
		vis[2][i] = 1;
		vis[6][i] = 1;
	}
	setmem(view_c, 12, 0);
	setmem(view_a, 12, 0);
	setmem(view_d, 12, 0);
	setmem(view_b, 0x18, 0);
	setmem(view_e, 0x18, 0);
	setmem(dq, 0x14a, 0);
	ndq = 0;
	vis[0][0] = 0;
	vis[5][0] = 0;
	vis[2][0] = 0;
	vis[2][1] = 0;
	vis[6][0] = 0;
	vis[6][1] = 0;
	z2 = z;
	step_pos(&mx, &my, &x, &y, &z2, 0, -1);
	vmaxdepth = 4;
	vparity = (dat_4fa4 + dat_4fa2 + dat_4f9a) % 2;
	vdepth = 0;
	while (vdepth < vmaxdepth) {
		vparity2 = (dat_4fa4 + dat_4fa2 + dat_4f9a + vdepth) % 2;
		if (step_pos(&mx, &my, &x, &y, &z, 0, 1) != 0) {
			if (game_state_arg == 10 || game_state_arg == 12) {
				view_a[vdepth][1] = 1;
				view_b[vdepth][1] = 1;
				vk_ahead = 0;
				vk_left = 0;
				vk_right = 0;
			} else {
				vk_ahead = 2;
				vk_left = 2;
				vk_right = 2;
			}
		} else {
			vk_ahead = look_side(mx, my, x, y, z, 0);
			vk_left = face_a(mx, my, x, y, z, 0);
			vk_right = face_b(mx, my, x, y, z, 0);
		}
		vk_sidel = look_side(mx, my, x, y, z, -1);
		vk_sider = look_side(mx, my, x, y, z, 1);
		if (vis[3][vdepth] == 1)
			draw_square(vdepth, vk_ahead, 1, 0x48, 0xf8, 0x7a, 0x7a, 0, 0, 0x5b,
			    0x17, 0x17, 0x1a, 0x1a, 0x1d, 0x20, 0x20, 0x1d, 0xb2, 0xb2,
			    0xc7, 0xc7, 0xf2, 0x101, 0x116, 0x116, 0x12b, 0x12b, 0x13a,
			    0x13a, 0x149, 0x96, 0x96, 0xd6, 0xd6);
		occl_ahead(vdepth, vk_ahead);
		if (vis[3][vdepth] == 1)
			draw_ahead(vdepth, vk_left, 7, 4, 0xf, 0x13, 0x53, 0x57, 0x6a,
			    0x72, 0xc1, 0xc4, 0x110, 0x113, 0x125, 0x128);
		occl_left(vdepth, vk_left);
		if (vis[3][vdepth] == 1)
			draw_ahead(vdepth, vk_right, 0xd, 7, 0x13, 0xf, 0x57, 0x53, 0x6e,
			    0x76, 0xc4, 0xc1, 0x113, 0x110, 0x128, 0x125);
		occl_right(vdepth, vk_right);
		if (vis[2][vdepth] == 1)
			draw_sidewall(vdepth, 0, 0x7e, 0x92, 0x9a, 0xae, 0xda, 0xee);
		if (vis[0][vdepth] == 1)
			draw_square(vdepth, vk_sidel, 0, 0x48, dat_0042[vdepth], 0x82,
			    0x8e, 3, 0xc, 0x5e, 0x23, 0x3e, 0x29, 0x44, 0x2f, 0x50, 0x35,
			    0x4a, 0xb5, 0xbe, 0xca, 0xd3, 0xf5, 0x104, 0x119, 0x122,
			    0x12e, 0x137, 0x13d, 0x146, 0x14c, 0x9e, 0xaa, 0xde, 0xea);
		occl_al(vdepth, vk_sidel);
		if (vis[1][vdepth] == 1)
			draw_square(vdepth, vk_sidel, 0, dat_0042[vdepth], 0xf8, 0x86,
			    0x8a, 6, 9, 0x61, 0x26, 0x3b, 0x2c, 0x41, 0x32, 0x4d, 0x38,
			    0x47, 0xb8, 0xbb, 0xcd, 0xd0, 0xf8, 0x107, 0x11c, 0x11f,
			    0x131, 0x134, 0x140, 0x143, 0x14f, 0xa2, 0xa6, 0xe2, 0xe6);
		occl_al2(vdepth, vk_sidel);
		if (vis[4][vdepth] == 1)
			draw_square(vdepth, vk_sider, 2, 0x48, dat_004a[vdepth], 0x8a,
			    0x86, 9, 6, 0x64, 0x3b, 0x26, 0x41, 0x2c, 0x47, 0x38, 0x4d,
			    0x32, 0xbb, 0xb8, 0xd0, 0xcd, 0xfb, 0x10a, 0x11f, 0x11c,
			    0x134, 0x131, 0x143, 0x140, 0x152, 0xa6, 0xa2, 0xe6, 0xe2);
		occl_ar2(vdepth, vk_sider);
		if (vis[5][vdepth] == 1)
			draw_square(vdepth, vk_sider, 2, dat_004a[vdepth], 0xf8, 0x8e,
			    0x82, 0xc, 3, 0x67, 0x3e, 0x23, 0x44, 0x29, 0x4a, 0x35, 0x50,
			    0x2f, 0xbe, 0xb5, 0xd3, 0xca, 0xfe, 0x10d, 0x122, 0x119,
			    0x137, 0x12e, 0x146, 0x13d, 0x155, 0xaa, 0x9e, 0xea, 0xde);
		occl_ar(vdepth, vk_sider);
		if (vis[6][vdepth] == 1)
			draw_sidewall(vdepth, 2, 0x92, 0x7e, 0xae, 0x9a, 0xee, 0xda);
		vdepth++;
	}
	for (vdepth = vmaxdepth; vdepth >= 0; vdepth--) {
		for (i = ndq - 1; i >= 0; i--) {
			p = &dq[i];
			vparity2 = (p->c + dat_4fa4 + dat_4fa2 + dat_4f9a) % 2;
			if (p->c == vdepth && p->slot == 0xff) {
				if (p->x != -1) {
					if (p->a != -1)
						sub_36ac(vparity2 ? p->a : p->x, p->glyph,
						    vparity2 ? p->x : -1);
					else
						sub_36ac(p->x, p->glyph, -1);
				}
				if (p->y != -1) {
					if (p->b != -1)
						sub_36ac(vparity2 ? p->b : p->y, p->glyph,
						    vparity2 ? p->y : -1);
					else
						sub_36ac(p->y, p->glyph, -1);
				}
			}
		}
		for (i = ndq - 1; i >= 0; i--) {
			p = &dq[i];
			if (p->c == vdepth && p->slot != 0xff) {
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
