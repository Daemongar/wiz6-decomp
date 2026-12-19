/* WROOT: "insert disk" prompt, CS:0d26-1124 */

extern int msg_fd, db_fd;
extern char *active_window;
extern unsigned char dat_3592;	/* install layout: 0-5 */
extern char data_dirs[][20];
extern int disk_id;		/* DS:3044, first word of DISK.HDR (700 bytes) */
char *open_window(), *make_path();
char sub_2724();

/*
 * Ask for disk `disk` (<0: the savegame disk) in drive `drive` until the
 * right one is in.  If closefiles, MSG.DBS/SCENARIO.DBS are closed first;
 * if reopen, they are opened again afterwards.
 */
insert_disk(drive, disk, closefiles, reopen)
char *drive;
int disk, closefiles, reopen;
{
	char *win;
	int waiting;
	char msg[80];
	char drv[40];
	char tmp[40];
	int fd, nread, col, found, next, want, first;

	sub_3640();
	first = disk;
	strcpy(drv, drive);
	if (closefiles) {
		close(msg_fd);
		close(db_fd);
	}
	if (active_window)
		sub_09fb(active_window, 0);
	win = open_window(0, 0x13, 0x28, 6, 0x1f, -1, 0, 0);
	next = -2;
	if (dat_3592 == 5) {
		if (disk == 0)
			next = 1;
		else if (disk > 2) {
			if ((fd = open("WMAZE.OVR", 0)) == -1) {
				next = disk;
				disk = 2;
			} else {
				close(fd);
				strcpy(drv, data_dirs[1]);
			}
		}
	}
	do {
		found = 0;
		do {
			sub_3118(win);
			sub_32be(win, 0x20, 3, 0);
			if (disk < 0)
				strcpy(msg, "INSERT SAVEGAME DISK");
			else {
				tmp[0] = disk + 'A';
				tmp[1] = 0;
				strcpy(msg, "INSERT DISK (^)");
				str_subst(msg, tmp, '^');
			}
			col = 20 - (strlen(msg) + 1) / 2;
			set_cursor(win, col, 1);
			sub_251d(win, msg, 3);
			strcpy(msg, "INTO DRIVE ^");
			str_subst(msg, drv, '^');
			set_cursor(win, col, 2);
			sub_251d(win, msg, 3);
			strcpy(msg, "PRESS X");
			msg[6] = 0x15;
			set_cursor(win, 20 - (strlen(msg) + 1) / 2, 4);
			sub_251d(win, msg, 3);
			sub_31d1(win);
			sub_2a63();
			sub_280c();
			waiting = 1;
			do {
				if (sub_0c42())
					waiting = 0;
				if (sub_2643(1) == 1 && sub_2724(1) == '\r')
					waiting = 0;
			} while (waiting);
			sub_32be(win, 0x20, 3, 0);
			sub_2b19(win);
			strcpy(tmp, drv);
			if (dat_3592 == 5 && (disk == 1 || disk == 2)) {
				switch (disk) {
				case 1:
					strcat(tmp, "CREDITS.PIC");
					break;
				case 2:
					strcat(tmp, "WMAZE.OVR");
					break;
				}
				if ((fd = open(tmp, 0)) != -1) {
					found = 1;
					close(fd);
				}
			} else {
				strcat(tmp, "DISK.HDR");
				fd = open(tmp, 0);
				if (disk < 0) {
					if (fd == -1)
						found = 1;
					else
						close(fd);
				} else if (fd != -1) {
					nread = read(fd, &disk_id, 700);
					want = dat_3592 == 5 && disk > 0 ? disk - 2 : disk;
					if (nread > 0 && want == disk_id)
						found = 1;
					close(fd);
				}
			}
		} while (found == 0);
		disk = next;
		next = -2;
		strcpy(drv, data_dirs[1]);
	} while (disk != -2);
	sub_280c();
	close_window(win, 0);
	if (reopen) {
		if ((msg_fd = open(make_path("MSG.DBS", 0), 0)) == -1)
			die(0x11);
		if ((db_fd = open(make_path("SCENARIO.DBS", first == 0 ? 0 : 1), 0)) == -1)
			die(0x12);
	}
}

/*
 * Make sure the disk holding `what` (kind 0/2; kinds 1/3 are always on
 * disk 0) is in the drive, given the install layout in dat_3592.
 */
need_disk(kind, what)
int kind, what;
{
	char path[20];
	int disk, want;

	disk = 0;
	switch (dat_3592) {
	case 0:
	case 1:
		disk = 0;
		break;
	case 2:
		switch (kind) {
		case 0:
		case 2:
			disk = what >= 0 ? (what < 8 ? 1 : 2) : 0;
			break;
		case 1:
		case 3:
			disk = 0;
			break;
		}
		break;
	case 3:
		switch (kind) {
		case 0:
		case 2:
			disk = what < 0 ? 0 : what < 8 ? 1 : what < 10 ? 2 :
			    what == 10 || what == 12 ? 3 : 4;
			break;
		case 1:
		case 3:
			disk = 0;
			break;
		}
		break;
	case 4:
		switch (kind) {
		case 0:
		case 2:
			disk = what < 0 ? 0 :
			    what < 4 || what == 6 ? 1 :
			    what < 6 || what == 7 ? 2 :
			    what == 8 ? 3 : what == 9 ? 4 : what == 10 ? 5 :
			    what == 12 ? 6 : what == 11 ? 7 : 8;
			break;
		case 1:
		case 3:
			disk = 0;
			break;
		}
		break;
	case 5:
		switch (kind) {
		case 0:
		case 2:
			disk = what < 0 ? 0 :
			    what < 4 || what == 6 ? 3 :
			    what < 6 || what == 7 ? 4 :
			    what == 8 ? 5 : what == 9 ? 6 : what == 10 ? 7 :
			    what == 12 ? 8 : what == 11 ? 9 : 10;
			break;
		case 1:
		case 3:
			disk = 0;
			break;
		}
		break;
	}
	want = dat_3592 == 5 && disk > 0 ? disk - 2 : disk;
	if (want != disk_id) {
		copy_thru(path, data_dirs[0], ':');
		insert_disk(path, disk, 1, 1);
		sub_2a63();
	}
}
