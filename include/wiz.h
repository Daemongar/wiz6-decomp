/* Shared declarations for the resident (WROOT) code and data. */

struct sound {			/* 12 bytes; SOUNDnn.SND table at DS:3344 */
	int data;		/* 0 */
	int f2;			/* 2 */
	long len;		/* 4: file length; 0 = alias of sound `data` */
	int f8;			/* 8 */
	unsigned char vol;	/* 10 */
	unsigned char fb;	/* 11 */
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

struct picslot {
	char hdr[4];		/* +000 */
	long buf;		/* +004 */
	char pad[300];
	unsigned char n;	/* +134 */
	char pad2[5];
};				/* 0x13a bytes */
extern struct picslot dat_36de[];
extern unsigned char dat_432c[];	/* picture loaded in each slot, 0xff = none */
extern char dat_4322[];
extern int pic_fd;
