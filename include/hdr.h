/* The small header files that stay in memory. */

struct masterhdr {		/* MASTER.HDR, 0x42 bytes, DS:3300: by record type, see db_io */
	int recsize[10];
	int count[10];		/* +14 */
	char f28[16];
	char packed[10];	/* +38: 1 = records are compressed */
};

struct diskhdr {		/* DISK.HDR, 0x2bc bytes, DS:3044 */
	int id;			/* number of the disk that is in */
	int f2;
	long base[10];		/* +04: file offset of each record type */
	unsigned char maps[16];	/* +2c: record numbers on this disk: of maps and events */
	unsigned char npcs[64];	/* +3c */
	unsigned char chests[256];	/* +7c */
	unsigned char mons[256];	/* +17c */
	unsigned char pics[64];	/* +27c */
};

struct scenhdr {		/* SCENARIO.HDR and the start of a saved game, 0x19e bytes, DS:33f8 */
	char bits[16][10];	/* event flags of each map */
	char killed[8];		/* +0a0: bit set of monsters that count, once killed */
	char npc_bits[80][2];	/* +0a8: flags of each npc */
	char dirs[4][20];	/* +148: directories: [0] and [1] the game's disks, [3] saved
				   games; [2] is the sound card: type, port high, port low */
	unsigned char sound_mode, msg_speed;	/* +198 */
	unsigned char layout;	/* +19a: how the game is installed, 0-5 */
	unsigned char difficulty;	/* +19b: 0 normal, 1 easy, 2 expert */
	unsigned char mouse, adapter;	/* +19c */
};

#ifndef VARS
extern struct masterhdr master;
extern struct diskhdr disk_hdr;
extern struct scenhdr scen_hdr;
#endif
