/* Maze data: DS:4faa -> map (0x542 bytes), DS:4fa8 -> events (0x6cc). */

struct maze {			/* DS:4faa -> */
	unsigned char f0[0x60];	/* [region][4][3] encounter table */
	unsigned char seen[0xc0];	/* +060 automap bits */
	unsigned char f120[0xc0];	/* +120 bits */
	unsigned char ox[12];	/* +1e0 region origins */
	unsigned char oy[12];	/* +1ec */
	unsigned char f1f8[0x180];	/* +1f8 4-bit fields */
	unsigned char f378[0xc0];	/* +378 2-bit fields */
	char f438[2];
	unsigned char f43a[0x60];	/* +43a bits */
	unsigned char f49a[0x60];	/* +49a bits */
	unsigned char f4fa[0x18];	/* +4fa 3-bit x [region][5] */
	unsigned char f512[0x18];	/* +512 3-bit y */
	unsigned char f52a[12];	/* +52a */
	unsigned char f536[12];	/* +536 */
};
extern struct maze *dat_4faa;

struct mevents {		/* DS:4fa8 -> */
	int msg[0x90];		/* +000 message shown first */
	int delay[0x90];	/* +120 */
	int bits[0x90];		/* +240 packed parameters */
	unsigned char n[0x90];	/* +360 */
	unsigned char x[0x90];	/* +3f0 */
	unsigned char y[0x90];	/* +480 */
	unsigned char z[0x90];	/* +510 */
	unsigned char flag[0x90];	/* +5a0 */
	unsigned char f630[0x90];
	unsigned char first[12];	/* +6c0 first event of each region */
};
extern struct mevents *dat_4fa8;
extern int dat_4fa6;
extern char dat_4eec[][10];
