/* Maze data: DS:4faa -> map (0x542 bytes), DS:4fa8 -> events (0x6cc). */

struct maze {			/* DS:4faa -> */
	unsigned char mons[0x60];	/* monsters met: [group][4][3], the last index by rarity */
	unsigned char north[0xc0];	/* +060 2 bits a square: 0 open, 1 doorway, 2 wall, 3 door */
	unsigned char east[0xc0];	/* +120 the same for the east side */
	unsigned char ox[12];	/* +1e0 the map is 12 regions of 8 x 8; where they lie */
	unsigned char oy[12];	/* +1ec */
	unsigned char feature[0x180];	/* +1f8 4 bits a square: FEATURES in tools/data.py */
	unsigned char facing[0xc0];	/* +378 2 bits: side the feature is on, 0 north */
	char f438[2];
	unsigned char pit[0x60];	/* +43a 1 bit: falling in kills, on some maps water or a slide */
	unsigned char noceil[0x60];	/* +49a 1 bit: drawn without a ceiling */
	unsigned char lair_x[0x18];	/* +4fa 3-bit x [region][5]: monsters wait on this square and all open ones around it */
	unsigned char lair_y[0x18];	/* +512 3-bit y */
	unsigned char groups[12];	/* +52a 4 bits: two encounter groups a region... */
	unsigned char group_pct[12];	/* +536 ...and the percent chance of the first */
};

struct mevents {		/* DS:4fa8 -> */
	int msg[0x90];		/* +000 message shown first */
	int delay[0x90];	/* +120 */
	int bits[0x90];		/* +240 packed parameters */
	unsigned char kind[0x90];	/* +360: see run_events */
	unsigned char x[0x90];	/* +3f0 */
	unsigned char y[0x90];	/* +480 */
	unsigned char z[0x90];	/* +510 */
	unsigned char flag[0x90];	/* +5a0 */
	unsigned char arg[0x90];	/* +630 */
	unsigned char first[12];	/* +6c0 first event of each region */
};

#ifndef VARS			/* vars.c and tables.c define these */
extern struct maze *maze;
extern struct mevents *events;
extern int last_region;
extern char event_bits[][10];
#endif
