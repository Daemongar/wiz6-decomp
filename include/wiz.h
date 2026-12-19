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

extern int game_state, game_state_arg;
extern int msg_fd, db_fd;
extern unsigned char dat_3592;	/* install layout: 0-5 */
extern char data_dirs[][20];

char *make_path();
char sub_2724();
