/* Shared declarations for the resident (WROOT) code and data. */

struct sound {			/* 12 bytes; SOUNDnn.SND table at DS:3344 */
	int data;		/* 0 */
	int f2;			/* 2 */
	long len;		/* 4: file length; 0 = alias of sound `data` */
	int slow;		/* 8: the higher, the slower it plays */
	unsigned char vol;	/* 10 */
	unsigned char mode;	/* 11: 1 wait for its end, 2 not while another plays */
};
extern struct sound sounds[];
extern struct sound music;	/* DS:33ec */
extern int cur_music;		/* DS:4336 */

extern int game_state, game_state_arg;
extern int msg_fd, db_fd;
extern unsigned char cfg_layout;	/* install layout: 0-5 */
extern char data_dirs[][20];

char *make_path();
char read_key();

struct window {
	unsigned char w, h;	/* +00 size in character cells */
	unsigned char x, y;	/* +02 position */
	unsigned char layer;	/* +04 higher ones cover lower ones */
	unsigned char flags;	/* +05 2: no save-under buffer */
	unsigned char cx, cy;	/* +06 cursor */
	char frame[8];		/* +08 frame characters; all 0 = no frame */
	char cells[4];		/* +10 the characters start here */
	/* +14: save-under buffer, w*2*h bytes */
};

struct item {			/* 8 bytes */
	int id, weight;
	unsigned char kind;		/* +4 */
	unsigned char glyph;
	unsigned char charges;		/* +6: or how many */
	unsigned char flags;		/* +7: 1 equipped, 2 cursed, 4 fits the second hand,
				   8 two hands, 0x40 can't be dropped */
};

struct dice { int base; unsigned char n, sides; };	/* base + n d sides */

struct slot {			/* 16 bytes, two per party member at +f0 */
	struct dice dmg;
	unsigned char special[8];	/* +4: percent chance of each special effect */
	unsigned char poison;	/* +c: strength of the poison special[2] gives */
	unsigned char range;	/* 0 close, 1 extended, 2 thrown, 3 long */
	char hit;		/* to-hit bonus */
	unsigned char ways;	/* bit set of ways to attack: 0 swing, 1 thrust, 2 bash,
				   3 melee, 4 throw, 5 punch, 6 kick, 7 lash, 8 shoot */
};

struct pc {			/* party member, 0x1b0 bytes */
	char name[8];
	long age;			/* +08 in days */
	long exp;			/* +0c */
	long kills;			/* +10 */
	long gold;
	int hp, maxhp, sp, maxsp;	/* +18: sp is stamina; spell points are mana */
	int load, maxload;		/* +20: weight carried, in tenths */
	int level;
	int lives;			/* +26: starts at 1, one more each time raised from the dead */
	struct { int cur, max; } mana[6];	/* +28: by school */
	struct item items[22];		/* +40 */
	struct slot slots[2];		/* +f0 */
	unsigned char equip[8];		/* +110: item index or 0xff; 0-1 are the hands */
	unsigned char picks[4];		/* +118: spells still to pick, by caster kind */
	unsigned char mana_regen[6];	/* +11c: gained by resting, and with each level */
	unsigned char cond[10];		/* +122 */
	unsigned char stats[8];		/* +12c: str int pie vit dex spd per kar */
	unsigned char skill[0x1e];	/* +134: in percent */
	unsigned char resist[0xe];	/* +152: in percent */
	char ac[8];			/* +160: 0 natural, 2 shield?, 3-7 by body part */
	char react[0x20];		/* +168: from karma */
	char spells[0x10];		/* +188: bit set of known spells */
	char endings[4];		/* +198: bit set of endings reached */
	unsigned char portrait;		/* +19c */
	unsigned char race;		/* +19d */
	unsigned char sex;		/* +19e: 1 female */
	unsigned char klass;		/* +19f */
	unsigned char title;		/* +1a0: with klass picks the title */
	unsigned char status;		/* +1a1: 0 able to act, 2 petrified, 3 dead */
	unsigned char heal, drain;	/* +1a2: hp per turn, from items */
	unsigned char poison;		/* +1a4: strength */
	unsigned char tiring;		/* +1a5: stamina each step costs, by load */
	unsigned char rest_hp, rest_sp;	/* +1a6: hp and stamina (percent) gained by resting */
	unsigned char points;		/* +1a8: unspent bonus points */
	unsigned char swings;		/* +1a9: swings per attack */
	unsigned char attacks;		/* +1aa: attacks per round */
	unsigned char init;		/* +1ab: initiative bonus */
	unsigned char nitems;		/* +1ac: items in the first list */
	unsigned char nbag;		/* +1ad: items in the second list (from items[10]) */
	char hit_pen;			/* +1ae: to-hit penalty, better with each level */
	unsigned char old_level;	/* +1af: level in the class left, 0 = passed it */
};
extern struct pc party[];		/* DS:43e8 */
extern int nparty;			/* DS:43ce */

struct picslot {
	unsigned char hdr[4];	/* +000 */
	long buf;		/* +004: size of the .PIC file */
	unsigned char fx[0x31];	/* +008: x of each frame, normal and mirrored; the
				   last one is the spare fy[0] */
	unsigned char fy[0x1b];	/* +039: y offset per glyph */
	unsigned char anim[10];	/* +054: first animation of each part of the picture */
	unsigned char nanims[10];	/* +05e: how many it can pick from */
	unsigned char cel[10];	/* +068: first cel of each animation */
	unsigned char ncels[9];	/* +072: how many it has */
	struct cel {		/* +07b */
		unsigned char key, glyph, base, range;
	} cels[40];
	unsigned char f11b;
	char off[2][5][2];	/* +11c: x,y offset per position */
	unsigned char f130, f131;
	unsigned char back_frame;	/* +132: shown in the back row, 0 = none */
	unsigned char f133;
	unsigned char n;	/* +134 */
	unsigned char fixed;	/* +135: doesn't move; animation * 25 + cel, or 0xff */
	unsigned char jitter_x, jitter_y;	/* +136: random offset */
	unsigned char nparts;	/* +138 */
	unsigned char f139;	/* always 5 */
};				/* 0x13a bytes */
extern struct picslot picslots[];
extern unsigned char slot_pic[];	/* picture loaded in each slot, 0xff = none */
extern char slot_busy[];
extern int pic_fd;

struct spell {
	unsigned char school, lvl, cost;
	unsigned char flags;	/* 1 can fizzle, 2 can backfire */
	unsigned char target;
	unsigned char casters;	/* bit set of caster kinds that can learn it */
};
extern struct spell spells[];		/* by spell number */

struct itemrec {			/* item database record, 0x4a bytes */
	char name[16];
	long price;			/* +10: each, or for a full set */
	struct dice charges;		/* +14 */
	struct dice dmg;		/* +18; use 4: maze level and two of its flags */
	int spell;			/* +1c: power * 256 + spell */
	int weight;			/* +1e */
	unsigned char resist[14];	/* +20: added to struct pc resist */
	unsigned char special[8];	/* +2e: like those in struct slot */
	char classes[2], races[2];	/* +36: bit sets of who can use it */
	char sexes;			/* +3a */
	unsigned char flags;		/* +3b: 2 can't be given up, 4 two hands, 8 fits the second hand */
	unsigned char kind, glyph;	/* +3c */
	unsigned char hide;		/* +3e: how hard it is to identify */
	unsigned char curse;		/* +3f: shown as a code by the identify spell */
	unsigned char range, poison;	/* +40: like those in struct slot */
	unsigned char heal, drain;	/* +42: hp per turn, like those in struct pc */
	unsigned char gift;		/* +44: effect when first put on, see equip_menu */
	unsigned char use;		/* +45: special effect when used */
	char ac, hit;			/* +46: bonuses */
	unsigned char ways;		/* +48: bit set of ways to attack */
	unsigned char f49;
};
extern unsigned char has_charges[];	/* by item kind: 1 = has charges */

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

struct timed { int time, power; };	/* minutes left */
extern struct timed effects[];		/* DS:4ec8: spells on the party, by: */
#define DIRECTION 0			/* time: shows the compass; power: 1 = flying */
#define BLADE 1				/* better to-hit */
#define DETECT 2			/* percent chance of noticing secrets */
#define ARMORPLATE 3
#define SCREEN 4			/* magic screen */
#define LEVITATE 5			/* no damage from traps underfoot */
