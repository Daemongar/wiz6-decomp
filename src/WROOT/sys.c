/* WROOT: shutdown and memory helpers */

long lmalloc();

extern long map_store[14];	/* far buffers released at shutdown */
extern long event_store[14];
extern int db_fd, msg_fd;	/* open file handles */
extern int mouse_on;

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
			if (map_store[i])
				lfree(map_store[i]);
			if (event_store[i])
				lfree(event_store[i]);
		}
	case 9:
	case 10:
		close(db_fd);
	case 8:
		close(msg_fd);
	case 3:
	case 4:
	case 5:
	case 6:
	case 7:
		flag = 1;
		if (mouse_on == 1)
			mouse_hide();
	case 1:
	case 2:
		;
	}
	stop_sound();
	if (flag == 1)
		video_done();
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
