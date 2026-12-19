/* Save files: NEWGAME.DBS, SAVEGAME.DBS and PCFILE.DBS (see FORMATS.md). They start
 * with struct scenhdr from hdr.h. */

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

struct pchdr {			/* PCFILE.DBS header, 0x18 bytes, DS:4fd0 */
	int recsize;
	int count;		/* character slots */
	long base;		/* offset of the first */
	unsigned char status[16];	/* of each slot: 0 free, 1 roster, 2 party */
};
