/* WINIT: credits / title screens, CS:49ca- */

#include "wiz.h"

char *open_window();

show_credits()
{
	char *win;
	int fd;

	if ((fd = open(make_path("CREDITS.PIC", 1), 0)) == -1)
		die(3);
	sub_3664(fd, 0L, 20906L, 0);
	close(fd);
	win = open_window(0, 0, 0x28, 0x19, 1, -1, 2, 0);
	sub_3694(win, 0);
	sub_4ee0(10, 0x54, 0x34);
	sub_4ee0(11, 0x54, 0x54);
	sub_36a0(win);
	close_window(win, 0);
}

extern int dat_4fbe, dat_4fc0, dat_4fc2, dat_4fc6, dat_4fc8, dat_4fca;
extern int dat_4fcc, dat_4fea;
extern char *active_window;
extern char dat_33f8[], dat_4fd0[];
extern unsigned char dat_3591, dat_3594, dat_3595;	/* dat_3595: adapter */
extern unsigned char dat_3568, dat_3569, dat_356a;
extern int dat_0846, dat_3596;
extern char db_recsize[];
extern int disk_id, msg_nblocks;
extern int msg_cur_page, msg_cache_next, msg_cache_tag[];
extern long dat_07d2[14], dat_080a[14];
long far_alloc();

/* game_state 0: one-time startup. */
startup()
{
	int mode, u4, i, u8, a, b;
	char unused[3086];

	dat_4fbe = 0;
	active_window = 0;
	dat_4fcc = 0;
	if ((dat_4fea = open("SCENARIO.HDR", 0)) == -1)
		die(1);
	read(dat_4fea, dat_33f8, 0x19e);
	close(dat_4fea);
	dat_4fca = 16;
	dat_4fc8 = dat_3591;
	switch (dat_3595) {
	case 0xff:
		die(2);
		break;
	case 0:
		mode = 1;
		break;
	case 1:
		mode = 1;
		break;
	case 2:
		mode = 2;
		break;
	case 3:
		mode = 8;
		break;
	case 4:
		mode = 4;
		break;
	case 5:
		mode = 1;
		break;
	case 6:
		mode = 2;
		break;
	case 7:
		mode = 1;
		break;
	case 8:
		mode = 1;
		break;
	}
	sub_3640();
	a = dat_3568;
	b = a == 0 ? 0 : (dat_3569 << 8) + dat_356a;
	sub_35fd(-1, b, 0, (a << 8) + 0xff);
	dat_4fc6 = sub_1c14(mode);
	dat_4fc2 = sub_3640();
	if ((dat_4fc6 & 0x1000) && dat_3594 == 1) {
		sub_36b8();
		dat_0846 = 1;
	} else
		dat_0846 = 0;
	dat_3596 = 0;
	if (dat_4fc6 & 1) {
		load_file("WFONT0.EGA", 0);
		load_file("WFONT1.EGA", 1);
		load_file("WFONT2.EGA", 2);
		load_file("WFONT3.EGA", 3);
		load_file("WFONT4.EGA", 4);
		sub_45e5("MAZEDATA.EGA");
	} else if (dat_4fc6 & 6) {
		load_file("WFONT0.CGA", 0);
		load_file("WFONT1.CGA", 1);
		load_file("WFONT2.CGA", 2);
		load_file("WFONT3.CGA", 3);
		load_file("WFONT4.CGA", 4);
		sub_45e5("MAZEDATA.CGA");
	} else if (dat_4fc6 & 8) {
		load_file("WFONT0.T16", 0);
		load_file("WFONT1.T16", 1);
		load_file("WFONT2.T16", 2);
		load_file("WFONT3.T16", 3);
		load_file("WFONT4.T16", 4);
		sub_45e5("MAZEDATA.T16");
	} else
		die(5);
	show_credits();
	read_file_into("MASTER.HDR", db_recsize, 0x42);
	read_file_into("DISK.HDR", &disk_id, 700);
	read_file_into("MSG.HDR", &msg_nblocks, 0x13ee);
	read_file_into("PCFILE.DBS", dat_4fd0, 0x18);
	sub_46e4("MISC.HDR");
	if ((msg_fd = open(make_path("MSG.DBS", 0), 0)) == -1)
		die(7);
	msg_cur_page = -1;
	for (msg_cache_next = 0; msg_cache_next < 4; msg_cache_next++)
		msg_cache_tag[msg_cache_next] = -1;
	msg_cache_next = 0;
	if ((db_fd = open(make_path("SCENARIO.DBS", 0), 0)) == -1)
		die(8);
	load_sounds(14);
	for (i = 0; i < 14; i++) {
		dat_07d2[i] = far_alloc(0x542);
		if (dat_07d2[i] == 0)
			die(0x14);
		else {
			dat_080a[i] = far_alloc(0x6cc);
			if (dat_080a[i] == 0)
				die(0x14);
		}
	}
	dat_4fc0 = 0;
	game_state = 1;
}
