/* Combat data: groups 0 (party), 1-3 (monsters) and 6 (allies). */

struct member {			/* one monster of a group, 0x2c bytes */
	int f0, hp, maxhp, sp, maxsp;
	int arg[2];		/* +0a: of the action, and of its second attack */
	unsigned char cond[10];	/* +0e */
	unsigned char f18[4];	/* initiative of each attack, 0 = none */
	unsigned char hand[2];	/* +1c: attack number of each attack */
	unsigned char f1e;	/* action: 0 fight, 1 parry, 3 spell, 4 item, 8 breath... */
	unsigned char f1f, f20;	/* target group and member */
	unsigned char f21;
	unsigned char f22;	/* 3 = dead */
	unsigned char f23, f24, f25;
	char f26, f27, f28, f29;
	char pos;		/* +2a: row*10 + col, -1 = none */
	char f2b;		/* 1 hidden, 2 fled, 3 dodging */
};

struct group {			/* 0x1a0 bytes, DS:43a8 */
	struct member m[9];
	unsigned char f18c[6];	/* timed effects */
	unsigned char f192[4];	/* lingering clouds: power */
	unsigned char f196[4];	/* initiative at which f192 strikes */
	unsigned char mon;	/* +19a */
	unsigned char slot;	/* +19b picture slot */
	unsigned char f19c;
	unsigned char count;	/* +19d */
	unsigned char f19e[2];	/* [0]: members able to act */
};

struct monster {		/* MONSTERS database record (db_io 4) */
	char name[2][2][16];	/* [identified][plural] */
	long exp;		/* +40 */
	struct slot att[3];	/* +44: same layout as a party member's weapon slots */
	struct dice num;	/* +74 group size */
	struct dice hp;		/* +78 */
	struct dice f7c;
	unsigned char f80[3];	/* +80: kind of each attack, 0 = none */
	unsigned char weapon[3];	/* +83: item glyph of each attack, 0 = none */
	unsigned char stats[4];	/* +86: str int dex spd */
	unsigned char f8a[10];	/* +8a: spells, likeliest first */
	unsigned char resist[0xe];	/* +94: in percent */
	unsigned char fa2[2];
	unsigned char ally[2];	/* +a4 */
	unsigned char ally_pct[2];
	unsigned char fa8, fa9, faa, fab;
	char fac[2];
	unsigned char part[2][8];	/* +ae: chance of hitting each body part, of being hit */
	char ac[8];		/* +be: by body part; 0 natural */
	char fc6[10];		/* +c6: ac against each way of attacking */
	unsigned char fd0;	/* 11 animal?, 14 undead, 16 ghost... */
	unsigned char pic;	/* +d1 */
	unsigned char music;	/* +d2 */
	unsigned char fd3;	/* initiative bonus */
	unsigned char fd4;	/* swings */
	unsigned char fd5;	/* attacks per round */
	unsigned char sex;	/* +d6 */
	unsigned char fd7;
	unsigned char fd8;	/* breath */
	unsigned char fd9;	/* special hit: 3 tires, b drains hp */
	unsigned char fda, fdb;
	unsigned char fdc;	/* 1 note the kill in dat_3498, 4 leaves after cond[6] */
	unsigned char fdd;
};				/* 0xde bytes */

extern struct group *dat_43a8[];
extern int grid[][5];			/* DS:4362: group at row, col */
extern char dat_4376[];
extern int dat_4360, dat_4356, dat_4358;

extern struct monster *dat_43b6[];	/* record of each group */

struct frame { unsigned char a, b, c; };
extern struct frame dat_3648[][10];

struct sprite {			/* draw list entry, 0x18 bytes */
	int x, y, f4, f6;
	char str[12];
	unsigned char key, f15, f16, f17;
};
extern int nsprites;			/* DS:438e */
extern struct sprite *sprites[];	/* DS:4390 */
extern unsigned char dat_4348[][5], dat_433e[][5];
extern int dat_433c;
extern unsigned char dat_00b0[][5];
extern int anim_frame;			/* DS:3646 */
extern struct window *dat_438a, *dat_438c;
