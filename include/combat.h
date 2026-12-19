/* Combat data: groups 0 (party), 1-3 (monsters) and 6 (allies). */

struct member {			/* one monster of a group, 0x2c bytes */
	int level;
	int hp, maxhp, sp, maxsp;
	int arg[2];		/* +0a: of the action, and of its second attack */
	unsigned char cond[10];	/* +0e */
	unsigned char init[4];	/* +18: initiative of each attack, 0 = none */
	unsigned char hand[2];	/* +1c: attack number of each attack */
	unsigned char action;	/* +1e: 0 fight, 1 parry, 3 spell, 4 item, 8 breath... */
	unsigned char tgroup, tmember;	/* +1f: target */
	unsigned char nact;	/* +21: the attack it's at */
	unsigned char status;	/* +22: 2 can't act, 3 dead */
	unsigned char poison;	/* +23: strength */
	unsigned char blink;	/* +24: rounds left of blinking in and out */
	unsigned char blink_at;	/* +25: initiative at which it does */
	char ac_mod, hit_mod, dmg_mod, speed_mod;	/* +26 */
	char pos;		/* +2a: row*10 + col, -1 = none */
	char away;		/* +2b: 1 hidden, -1 being found, 2 fled, 3 blinked out */
};

struct group {			/* 0x1a0 bytes, DS:43a8 */
	struct member m[9];
	unsigned char wards[6];	/* +18c: magic shields; they wear off */
	unsigned char clouds[4];	/* +192: lingering clouds: power */
	unsigned char cloud_init[4];	/* +196: initiative at which they strike */
	unsigned char mon;	/* +19a */
	unsigned char slot;	/* +19b picture slot */
	unsigned char vague;	/* +19c: 1 until it's clear what they are */
	unsigned char count;	/* +19d */
	unsigned char nable[2];	/* +19e: [0] members able to act */
};

struct monster {		/* MONSTERS database record (db_io 4) */
	char name[2][2][16];	/* [identified][plural] */
	long exp;		/* +40 */
	struct slot att[3];	/* +44: same layout as a party member's weapon slots */
	struct dice num;	/* +74 group size */
	struct dice hp;		/* +78 */
	struct dice sp;		/* +7c: stamina */
	unsigned char att_kind[3];	/* +80: kind of each attack, 0 = none */
	unsigned char weapon[3];	/* +83: item glyph of each attack, 0 = none */
	unsigned char stats[4];	/* +86: str int dex spd */
	unsigned char spells[10];	/* +8a: spells, likeliest first */
	unsigned char resist[0xe];	/* +94: in percent */
	unsigned char treasure[2];	/* +a2: chest record when met by chance, or not */
	unsigned char ally[2];	/* +a4 */
	unsigned char ally_pct[2];
	unsigned char cast_pct, fa9, breath_pct;	/* +a8: chance of doing it */
	unsigned char power_pct;	/* +ab: makes the group look stronger; always 0 */
	char fac[2];
	unsigned char part[2][8];	/* +ae: chance of hitting each body part, of being hit */
	char ac[8];		/* +be: by body part; 0 natural */
	char way_ac[10];	/* +c6: ac against each way of attacking */
	unsigned char type;	/* +d0: class, or 11 animal?, 14 undead, 15 demon, 16 ghost... */
	unsigned char pic;	/* +d1 */
	unsigned char music;	/* +d2 */
	unsigned char init;	/* +d3: initiative bonus */
	unsigned char swings;	/* +d4: per attack */
	unsigned char attacks;	/* +d5: per round */
	unsigned char sex;	/* +d6 */
	unsigned char regen;	/* +d7: hp per round */
	unsigned char breath;	/* +d8 */
	unsigned char special;	/* +d9: special hit: 3 tires, b drains hp */
	unsigned char kill_bit, fdb;	/* +da: in dat_3498 */
	unsigned char flags;	/* +dc: 1 note the kill, 4 leaves after cond[6] */
	unsigned char fdd;
};				/* 0xde bytes */

extern struct group *dat_43a8[];
extern int grid[][5];			/* DS:4362: group at row, col */
extern char dat_4376[];
extern int dat_4360, dat_4356, dat_4358;

extern struct monster *dat_43b6[];	/* record of each group */

struct frame { unsigned char anim, cel, ticks; };	/* ticks: time left */
extern struct frame dat_3648[][10];

struct sprite {			/* draw list entry, 0x18 bytes */
	int x, y;
	int left, right;	/* +4: cut off here */
	char str[12];
	unsigned char key;	/* +14: draw order */
	unsigned char slot, flip, f17;
};
extern int nsprites;			/* DS:438e */
extern struct sprite *sprites[];	/* DS:4390 */
extern unsigned char dat_4348[][5], dat_433e[][5];
extern int dat_433c;
extern unsigned char dat_00b0[][5];
extern int anim_frame;			/* DS:3646 */
extern struct window *dat_438a, *dat_438c;
