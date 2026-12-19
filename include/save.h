/* Save files: SCENARIO.HDR, NEWGAME.DBS, SAVEGAME.DBS and PCFILE.DBS (see FORMATS.md). */

struct scenhdr {		/* SCENARIO.HDR / savegame header, DS:33f8 */
	char event_bits[0x148];	/* ten bytes of event flags per map */
	char dirs[4][20];	/* +148 = data_dirs */
	unsigned char sound_mode, msg_speed, layout;
	unsigned char difficulty;	/* 0 normal, 1 easy, 2 expert */
	unsigned char mouse, adapter;
};

struct timed { int time, power; };

struct savestate {		/* 0x42 bytes after the scenario records */
	int map;
	int x, y, lx, ly, region, facing;	/* lx, ly: inside the region */
	int last_map;
	int old_x, old_y, old_lx, old_ly, old_region, old_facing;	/* before the last step */
	long clock, last_rest;	/* +1c */
	long rested;		/* +24: time since the last rest */
	struct timed effects[6];	/* +28: spells on the party: time left, power */
	int nparty;
};

struct pchdr {			/* PCFILE.DBS header, DS:4fd0 (0x18 bytes) */
	int recsize;
	int count;		/* character slots */
	long base;		/* offset of the first */
	/* +8: pc_status[16]: 0 free, 1 roster, 2 party */
};
