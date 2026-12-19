/* WROOT: shutdown and memory helpers */

long lmalloc();

extern long dat_07d2[14];	/* far buffers released at shutdown */
extern long dat_080a[14];
extern int dat_0842, dat_0844;	/* open file handles */
extern int dat_0846;

/* Release resources; how much depends on how far startup got (the exit code). */
shutdown(code)
int code;
{
	int flag;
	int i;

	flag = 0;
	switch (code) {
	case 0:
	case 11:
	case 12:
	case 13:
	case 14:
	case 15:
	case 16:
	case 17:
	case 18:
	case 19:
	case 20:
	case 21:
		for (i = 0; i < 14; i++) {
			if (dat_07d2[i])
				lfree(dat_07d2[i]);
			if (dat_080a[i])
				lfree(dat_080a[i]);
		}
	case 9:
	case 10:
		close(dat_0842);
	case 8:
		close(dat_0844);
	case 3:
	case 4:
	case 5:
	case 6:
	case 7:
		flag = 1;
		if (dat_0846 == 1)
			sub_36c4();
	case 1:
	case 2:
		;
	}
	sub_3640();
	if (flag == 1)
		sub_1c3b();
}

die(code)
int code;
{
	shutdown(code);
	exit(code);
}

long
far_alloc(n)
unsigned n;
{
	return lmalloc((long)n);
}

far_move(src, dst, n)
long src, dst;
unsigned n;
{
	movblock(src, dst, n);
}
