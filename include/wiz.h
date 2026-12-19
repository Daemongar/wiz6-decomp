/* Shared declarations for the resident (WROOT) code and data. */

struct sound {			/* 12 bytes; SOUNDnn.SND table at DS:3344 */
	int data;		/* 0 */
	int f2;			/* 2 */
	long len;		/* 4: file length; 0 = alias of sound `data` */
	int f8;			/* 8: the higher, the slower it plays */
	unsigned char vol;	/* 10 */
	unsigned char fb;	/* 11: 1 wait for its end, 2 not while another plays */
};
extern struct sound sounds[];
extern struct sound music;	/* DS:33ec */
extern int cur_music;		/* DS:4336 */

extern int game_state, game_state_arg;
extern int msg_fd, db_fd;
extern unsigned char dat_3592;	/* install layout: 0-5 */
extern char data_dirs[][20];

char *make_path();
char sub_2724();

struct window {
	unsigned char w, h;	/* +00 size in character cells */
	unsigned char x, y;	/* +02 position */
	unsigned char color;	/* +04 */
	unsigned char flags;	/* +05 2: no save-under buffer */
	unsigned char cx, cy;	/* +06 cursor */
	char frame[8];		/* +08 frame characters; all 0 = no frame */
	char f10[4];
	/* +14: save-under buffer, w*2*h bytes */
};

struct item {			/* 8 bytes */
	int id, weight;
	unsigned char kind;		/* +4 */
	unsigned char glyph;
	unsigned char f6[2];		/* +6: charges; flags: 1 equipped, 2 cursed,
				   4 fits the second hand, 8 two hands, 0x40 can't be dropped */
};

struct dice { int base; unsigned char n, sides; };	/* base + n d sides */

struct slot {			/* 16 bytes, two per party member at +f0 */
	struct dice dmg;
	unsigned char f4[8];	/* +4: percent chance of each special effect */
	unsigned char fc, fd;
	char fe;		/* to-hit bonus */
	unsigned char ff;	/* bit set of ways to attack */
};

struct pc {			/* party member, 0x1b0 bytes */
	char name[8];
	long age;			/* +08 in days */
	long exp;			/* +0c */
	long kills;			/* +10 */
	long gold;
	int hp, maxhp, sp, maxsp;	/* +18 */
	int f20, f22, f24;
	int f26;
	struct { int cur, max; } f28[6];	/* +28 */
	struct item items[22];		/* +40 */
	struct slot slots[2];		/* +f0 */
	unsigned char equip[8];		/* +110: item index or 0xff; 0-1 are the hands */
	unsigned char f118[4];		/* +118: spells still to pick, by caster kind */
	unsigned char f11c[6];		/* +11c */
	unsigned char cond[10];		/* +122 */
	unsigned char stats[8];		/* +12c: str int pie vit dex spd per kar */
	unsigned char skill[0x1e];	/* +134: in percent */
	unsigned char resist[0xe];	/* +152: in percent */
	char ac[8];			/* +160: 0 natural, 2 shield?, 3-7 by body part */
	char react[0x20];		/* +168: from karma */
	char spells[0x10];		/* +188: bit set of known spells */
	char f198[4];			/* +198: bit set of endings reached */
	unsigned char portrait;		/* +19c */
	unsigned char race;		/* +19d */
	unsigned char sex;		/* +19e: 1 female */
	unsigned char klass;		/* +19f */
	unsigned char f1a0;		/* +1a0: with klass picks the title */
	unsigned char f1a1;
	unsigned char f1a2, f1a3;
	unsigned char f1a4;
	unsigned char f1a5;
	unsigned char f1a6, f1a7;
	unsigned char points;		/* +1a8: unspent bonus points */
	unsigned char f1a9;		/* swings per attack */
	unsigned char f1aa;		/* +1aa: attacks per round */
	unsigned char f1ab;		/* +1ab: initiative bonus */
	unsigned char f1ac;		/* +1ac: items in the first list */
	unsigned char f1ad;		/* +1ad: items in the second list (from items[10]) */
	char f1ae;			/* +1ae: to-hit penalty, better with each level */
	unsigned char f1af;		/* +1af: level in the class left, 0 = passed it */
};
extern struct pc party[];		/* DS:43e8 */
extern int nparty;			/* DS:43ce */

struct picslot {
	unsigned char hdr[4];	/* +000 */
	long buf;		/* +004: size of the .PIC file */
	unsigned char f8[0x31];	/* +008: x of each frame, normal and mirrored; the
				   last one is the spare f39[0] */
	unsigned char f39[0x1b];	/* +039: y offset per glyph */
	unsigned char f54[10], f5e[10], f68[10];
	unsigned char f72[9];
	struct cel {		/* +07b */
		unsigned char key, glyph, base, range;
	} cels[40];
	unsigned char f11b;
	char off[2][5][2];	/* +11c: x,y offset per position */
	unsigned char f130, f131, f132, f133;
	unsigned char n;	/* +134 */
	unsigned char f135, f136, f137, f138, f139;
};				/* 0x13a bytes */
extern struct picslot dat_36de[];
extern unsigned char dat_432c[];	/* picture loaded in each slot, 0xff = none */
extern char dat_4322[];
extern int pic_fd;

struct spell {
	unsigned char school, lvl, cost, f3, target, f5;
};
extern struct spell dat_00de[];		/* by spell number */

struct itemrec {			/* item database record, 0x4a bytes */
	char name[16];
	long price;			/* +10: each, or for a full set */
	struct dice charges;		/* +14 */
	struct dice dmg;		/* +18; use 4: maze level and two of its flags */
	int spell;			/* +1c: power * 256 + spell */
	int weight;			/* +1e */
	unsigned char resist[14];	/* +20: added to struct pc resist */
	unsigned char special[8];	/* +2e: like f4 in struct slot */
	char classes[2], races[2];	/* +36: bit sets of who can use it */
	char sexes;			/* +3a */
	unsigned char flags;		/* +3b: 2 can't be given up, 4 two hands, 8 fits the second hand */
	unsigned char kind, glyph;	/* +3c */
	unsigned char hide;		/* +3e: how hard it is to identify */
	unsigned char curse;		/* +3f: shown as a code by the identify spell */
	unsigned char fd, fc;		/* +40: like those in struct slot */
	unsigned char heal, drain;	/* +42: hp per turn, to f1a2 and f1a3 */
	unsigned char gift;		/* +44: effect when first put on, see equip_menu */
	unsigned char use;		/* +45: special effect when used */
	char ac, hit;			/* +46: bonuses */
	unsigned char ways;		/* +48: bit set of ways to attack */
	unsigned char f49;
};
extern unsigned char dat_00cc[];	/* by item kind: 1 = has charges */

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
