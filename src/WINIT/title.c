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
	draw_glyph(10, 0x54, 0x34);
	draw_glyph(11, 0x54, 0x54);
	sub_36a0(win);
	close_window(win, 0);
}

extern int dat_4fc0, dat_4fc2, dat_4fc6, dat_4fc8, dat_4fca;
extern int dat_4fcc, dat_4fea;
extern char *active_window, *dat_4fbe;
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


/* Full-screen picture `name`; shown now if show. */
show_picture(name, show)
char *name;
int show;
{
	int fd;

	dat_4fbe = open_window(0, 0, 0x28, 0x19, 1, -1, 2, 0);
	sub_3640();
	if ((fd = open(make_path(name, 1), 0)) == -1)
		die(0xc);
	sub_3694(dat_4fbe, 0);
	sub_367c(fd);
	close(fd);
	if (show)
		sub_36a0(dat_4fbe);
}

/* Draw one glyph at pixel x, y. */
draw_glyph(ch, x, y)
char ch;
int x, y;
{
	char s[10];

	s[0] = ch;
	s[1] = 0;
	sub_3670(0, x, y, 0, 0x13f, 0, 0, s);
}

/* Like delay(), but returns 1 if Enter cut it short. */
wait_enter(n)
int n;
{
	n *= 10;
	while (n > 0) {
		if (sub_2643(1) && sub_2724(1) == '\r')
			return 1;
		sub_2858();
		n--;
	}
	return 0;
}

/* game_state 1: title page with the scrolling logo; any key skips. */
title()
{
	int t, fd, j, y;
	int glyph[10], x[10], start[10], ytop[10], ystop[10];
	int waiting, key, abort;

	sub_280c();
	load_music(0x27);
	if ((fd = open(make_path("CREDITS.PIC", 1), 0)) == -1)
		die(9);
	sub_3664(fd, 0L, 20906L, 0);
	close(fd);
	if (dat_4fc6 & 1)
		show_picture("TITLEPAG.EGA", 0);
	else if (dat_4fc6 & 2)
		show_picture("TITLEPAG.CGA", 0);
	else if (dat_4fc6 & 4)
		show_picture("TITLEPAG.CGA", 0);
	else if (dat_4fc6 & 8)
		show_picture("TITLEPAG.T16", 0);
	else
		die(0xc);
	abort = 0;
	play_sound(4);
	if (abort == 0)
		abort += wait_enter(2);
	play_sound(0xd);
	sub_3694(dat_4fbe, 0);
	draw_glyph(0xd, 0x5b, 0x34);
	draw_glyph(9, 0x6b, 0x52);
	sub_36a0(dat_4fbe);
	if (abort == 0)
		abort += wait_enter(0x48);
	key = 0;
	sub_367c(-1);
	sub_36a0(dat_4fbe);
	play_sound(0xe);
	if (abort == 0)
		abort += wait_enter(10);
	play_sound(6);
	draw_glyph(7, 0x4c, 0x43);
	draw_glyph(8, 0x4c, 0x63);
	sub_36a0(dat_4fbe);
	play_sound(7);
	if (abort == 0)
		abort += wait_enter(10);
	glyph[0] = 7; x[0] = 0x4c; start[0] = 0; ytop[0] = 0x43; ystop[0] = 3;
	glyph[1] = 8; x[1] = 0x4c; start[1] = 0; ytop[1] = 0x63; ystop[1] = 0x23;
	glyph[2] = 0xc; x[2] = 8; start[2] = 0; ytop[2] = 0xd; ystop[2] = 0xd;
	glyph[3] = 1; x[3] = 0x14; start[3] = 4; ytop[3] = 0x90; ystop[3] = 0xd;
	glyph[4] = 2; x[4] = 0x14; start[4] = 0x24; ytop[4] = 0x90; ystop[4] = 0xd;
	glyph[5] = 3; x[5] = 0x14; start[5] = 0x3c; ytop[5] = 0x90; ystop[5] = 0xd;
	glyph[6] = 4; x[6] = 0x14; start[6] = 0x58; ytop[6] = 0x90; ystop[6] = 0xd;
	glyph[7] = 5; x[7] = 0x14; start[7] = 0x78; ytop[7] = 0x90; ystop[7] = 0xd;
	glyph[8] = 6; x[8] = 0xe; start[8] = 0x98; ytop[8] = 0x90; ystop[8] = 0x50;
	waiting = abort == 0 ? 1 : 0;
	for (t = 0; waiting && t < start[7] + ytop[7] - ystop[7]; t += 2) {
		sub_367c(-1);
		for (j = 8; j >= 0; j--) {
			if (start[j] <= t) {
				y = ytop[j] - (t - start[j]);
				if ((j < 3 || j == 8) && ystop[j] > y)
					y = ystop[j];
				if (ystop[j] <= y)
					draw_glyph(glyph[j], x[j], y);
			}
		}
		sub_36a0(dat_4fbe);
		if (sub_0c42())
			waiting = 0;
		if (sub_2643(1)) {
			key = (unsigned char)sub_2724(1);
			waiting = 0;
		}
	}
	sub_367c(-1);
	draw_glyph(7, 0x4c, 3);
	draw_glyph(8, 0x4c, 0x23);
	draw_glyph(6, 0xe, 0x50);
	sub_36a0(dat_4fbe);
	close_window(dat_4fbe, 0);
	game_state = 2;
	if (waiting) {
		while (sub_2643(1) == 0 && sub_0c42() == 0)
			;
	} else
		delay(0x1c);
	sub_280c();
}

extern char *dat_4fa8, *dat_4faa;
extern char *dat_4fac, *dat_4fb0, *dat_4fb2, *dat_4fb6, *dat_4fb8;
extern char *dat_4fba, *dat_4fbc;
extern int dat_43ce, dat_43dc[], dat_433a;
extern char dat_432c[], dat_4322[], dat_4330[], dat_4326[];

/* game_state 8: party wiped out; tear down and show the graveyard. */
graveyard()
{
	if (dat_4fa8)
		free(dat_4fa8);
	if (dat_4faa)
		free(dat_4faa);
	dat_43ce = 0;
	close_window(dat_4fb0, 0);
	close_window(dat_4fac, 0);
	close_window(dat_4fbc, 0);
	close_window(dat_4fbe, 0);
	close_window(dat_4fb6, 0);
	close_window(dat_4fba, 0);
	close_window(dat_4fb8, 0);
	close_window(active_window, 0);
	close_window(dat_4fb2, 0);
	load_music(0x22);
	if (dat_4fc6 & 1)
		show_picture("GRAVEYRD.EGA", 1);
	else if (dat_4fc6 & 2)
		show_picture("GRAVEYRD.CGA", 1);
	else if (dat_4fc6 & 4)
		show_picture("GRAVEYRD.CGA", 1);
	else if (dat_4fc6 & 8)
		show_picture("GRAVEYRD.T16", 1);
	else
		die(0xc);
	play_sound(0xe);
	sub_3640();
	close_window(dat_4fbe, 0);
	game_state = 2;
	sub_280c();
	while (sub_2643(1) == 0 && sub_0c42() == 0)
		;
	sub_280c();
}

/* game_state 2: load the common pictures and open the game screen windows. */
setup_screen()
{
	int u2, i, j;

	sub_3640();
	for (j = 0; j < 10; j++) {
		dat_432c[j] = 0xff;
		dat_4322[j] = 0;
	}
	load_monster_pic(3, 0);
	load_monster_pic(1, 1);
	load_monster_pic(2, 2);
	load_monster_pic(7, 3);
	load_monster_pic(4, 7);
	load_monster_pic(5, 8);
	load_monster_pic(6, 9);
	if (dat_4fc6 & 1)
		show_picture("DRAGONSC.EGA", 0);
	else if (dat_4fc6 & 2)
		show_picture("DRAGONSC.CGA", 0);
	else if (dat_4fc6 & 4)
		show_picture("DRAGONSC.CGA", 0);
	else if (dat_4fc6 & 8)
		show_picture("DRAGONSC.T16", 0);
	else
		die(0xd);
	dat_4fb6 = open_window(0, 0x13, 0x28, 5, 4, -1, 0, 0);
	sub_32be(dat_4fb6, 0x1a, 3, 0);
	dat_4fba = open_window(1, 5, 7, 0xc, 6, -2, 0, 0);
	sub_32be(dat_4fba, 0x20, 3, 0);
	dat_4fb8 = open_window(0x20, 5, 7, 0xc, 7, -3, 0, 0);
	sub_32be(dat_4fb8, 0x20, 3, 0);
	active_window = open_window(0, 0x12, 0x28, 1, 0xe, -1, 0, 0);
	sub_09fb(active_window, 0);
	dat_4fb2 = open_window(0, 0x18, 0x28, 1, 3, -1, 0, 0);
	sub_09fb(dat_4fb2, 0);
	dat_4fbc = open_window(9, 4, 0x16, 0xe, 2, -1, 2, 0);
	dat_4fac = open_window(2, 0, 0x24, 3, 5, -1, 2, 0);
	msg_cur_page = -1;
	dat_43ce = 0;
	for (i = 0; i < 6; i++)
		dat_43dc[i] = -1;
	for (j = 0; j < 3; j++) {
		dat_4330[j] = 0xff;
		dat_4326[j] = 0;
	}
	dat_433a = 0;
	game_state = 4;
	sub_36a0(dat_4fbe);
}
