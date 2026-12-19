/* WINIT: credits / title screens, CS:49ca- */

#include "wiz.h"

char *open_window();

show_credits()
{
	char *win;
	int fd;

	if ((fd = open(make_path("CREDITS.PIC", 1), 0)) == -1)
		die(3);
	unpack_pic(fd, 0L, 20906L, 0);
	close(fd);
	win = open_window(0, 0, 0x28, 0x19, 1, -1, 2, 0);
	fill_rect(win, 0);
	draw_glyph(10, 0x54, 0x34);
	draw_glyph(11, 0x54, 0x54);
	show_rect(win);
	close_window(win, 0);
}

extern int check_passed, snd_status, hardware, msg_delay, text_delay;
extern int cracked, hdr_fd;
extern char *active_window, *full_win;
extern char scen_hdr[], pcfile[];
extern unsigned char cfg_speed, cfg_mouse, cfg_adapter;	/* cfg_adapter: adapter */
extern unsigned char snd_type, port_hi, port_lo;
extern int mouse_on, mouse_click;
extern char db_recsize[];
extern int disk_id, msg_nblocks;
extern int msg_cur_page, msg_cache_next, msg_cache_tag[];
extern long map_store[14], event_store[14];
long far_alloc();

/* game_state 0: one-time startup. */
startup()
{
	int mode, u4, i, u8, a, b;
	char unused[3086];

	full_win = 0;
	active_window = 0;
	cracked = 0;
	if ((hdr_fd = open("SCENARIO.HDR", 0)) == -1)
		die(1);
	read(hdr_fd, scen_hdr, 0x19e);
	close(hdr_fd);
	text_delay = 16;
	msg_delay = cfg_speed;
	switch (cfg_adapter) {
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
	wait_sound();
	a = snd_type;
	b = a == 0 ? 0 : (port_hi << 8) + port_lo;
	start_sound(-1, b, 0, (a << 8) + 0xff);
	hardware = video_init(mode);
	snd_status = wait_sound();
	if ((hardware & 0x1000) && cfg_mouse == 1) {
		mouse_show();
		mouse_on = 1;
	} else
		mouse_on = 0;
	mouse_click = 0;
	if (hardware & 1) {
		load_file("WFONT0.EGA", 0);
		load_file("WFONT1.EGA", 1);
		load_file("WFONT2.EGA", 2);
		load_file("WFONT3.EGA", 3);
		load_file("WFONT4.EGA", 4);
		load_mazedata("MAZEDATA.EGA");
	} else if (hardware & 6) {
		load_file("WFONT0.CGA", 0);
		load_file("WFONT1.CGA", 1);
		load_file("WFONT2.CGA", 2);
		load_file("WFONT3.CGA", 3);
		load_file("WFONT4.CGA", 4);
		load_mazedata("MAZEDATA.CGA");
	} else if (hardware & 8) {
		load_file("WFONT0.T16", 0);
		load_file("WFONT1.T16", 1);
		load_file("WFONT2.T16", 2);
		load_file("WFONT3.T16", 3);
		load_file("WFONT4.T16", 4);
		load_mazedata("MAZEDATA.T16");
	} else
		die(5);
	show_credits();
	read_file_into("MASTER.HDR", db_recsize, 0x42);
	read_file_into("DISK.HDR", &disk_id, 700);
	read_file_into("MSG.HDR", &msg_nblocks, 0x13ee);
	read_file_into("PCFILE.DBS", pcfile, 0x18);
	load_misc("MISC.HDR");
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
		map_store[i] = far_alloc(0x542);
		if (map_store[i] == 0)
			die(0x14);
		else {
			event_store[i] = far_alloc(0x6cc);
			if (event_store[i] == 0)
				die(0x14);
		}
	}
	check_passed = 0;
	game_state = 1;
}


/* Full-screen picture `name`; shown now if show. */
show_picture(name, show)
char *name;
int show;
{
	int fd;

	full_win = open_window(0, 0, 0x28, 0x19, 1, -1, 2, 0);
	wait_sound();
	if ((fd = open(make_path(name, 1), 0)) == -1)
		die(0xc);
	fill_rect(full_win, 0);
	load_screen(fd);
	close(fd);
	if (show)
		show_rect(full_win);
}

/* Draw one glyph at pixel x, y. */
draw_glyph(ch, x, y)
char ch;
int x, y;
{
	char s[10];

	s[0] = ch;
	s[1] = 0;
	put_frames(0, x, y, 0, 0x13f, 0, 0, s);
}

/* Like delay(), but returns 1 if Enter cut it short. */
wait_enter(n)
int n;
{
	n *= 10;
	while (n > 0) {
		if (key_ready(1) && read_key(1) == '\r')
			return 1;
		wait_short();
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

	flush_keys();
	load_music(0x27);
	if ((fd = open(make_path("CREDITS.PIC", 1), 0)) == -1)
		die(9);
	unpack_pic(fd, 0L, 20906L, 0);
	close(fd);
	if (hardware & 1)
		show_picture("TITLEPAG.EGA", 0);
	else if (hardware & 2)
		show_picture("TITLEPAG.CGA", 0);
	else if (hardware & 4)
		show_picture("TITLEPAG.CGA", 0);
	else if (hardware & 8)
		show_picture("TITLEPAG.T16", 0);
	else
		die(0xc);
	abort = 0;
	play_sound(4);
	if (abort == 0)
		abort += wait_enter(2);
	play_sound(0xd);
	fill_rect(full_win, 0);
	draw_glyph(0xd, 0x5b, 0x34);
	draw_glyph(9, 0x6b, 0x52);
	show_rect(full_win);
	if (abort == 0)
		abort += wait_enter(0x48);
	key = 0;
	load_screen(-1);
	show_rect(full_win);
	play_sound(0xe);
	if (abort == 0)
		abort += wait_enter(10);
	play_sound(6);
	draw_glyph(7, 0x4c, 0x43);
	draw_glyph(8, 0x4c, 0x63);
	show_rect(full_win);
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
		load_screen(-1);
		for (j = 8; j >= 0; j--) {
			if (start[j] <= t) {
				y = ytop[j] - (t - start[j]);
				if ((j < 3 || j == 8) && ystop[j] > y)
					y = ystop[j];
				if (ystop[j] <= y)
					draw_glyph(glyph[j], x[j], y);
			}
		}
		show_rect(full_win);
		if (any_click())
			waiting = 0;
		if (key_ready(1)) {
			key = (unsigned char)read_key(1);
			waiting = 0;
		}
	}
	load_screen(-1);
	draw_glyph(7, 0x4c, 3);
	draw_glyph(8, 0x4c, 0x23);
	draw_glyph(6, 0xe, 0x50);
	show_rect(full_win);
	close_window(full_win, 0);
	game_state = 2;
	if (waiting) {
		while (key_ready(1) == 0 && any_click() == 0)
			;
	} else
		delay(0x1c);
	flush_keys();
}

extern char *events, *maze;
extern char *title_win, *cmd_win, *bottom_win, *msg_win, *right_win;
extern char *left_win, *view_win;
extern int nparty, roster_id[], fight_mon;
extern char slot4_pic[], slot4_busy[];

/* game_state 8: party wiped out; tear down and show the graveyard. */
graveyard()
{
	if (events)
		free(events);
	if (maze)
		free(maze);
	nparty = 0;
	close_window(cmd_win, 0);
	close_window(title_win, 0);
	close_window(view_win, 0);
	close_window(full_win, 0);
	close_window(msg_win, 0);
	close_window(left_win, 0);
	close_window(right_win, 0);
	close_window(active_window, 0);
	close_window(bottom_win, 0);
	load_music(0x22);
	if (hardware & 1)
		show_picture("GRAVEYRD.EGA", 1);
	else if (hardware & 2)
		show_picture("GRAVEYRD.CGA", 1);
	else if (hardware & 4)
		show_picture("GRAVEYRD.CGA", 1);
	else if (hardware & 8)
		show_picture("GRAVEYRD.T16", 1);
	else
		die(0xc);
	play_sound(0xe);
	wait_sound();
	close_window(full_win, 0);
	game_state = 2;
	flush_keys();
	while (key_ready(1) == 0 && any_click() == 0)
		;
	flush_keys();
}

/* game_state 2: load the common pictures and open the game screen windows. */
setup_screen()
{
	int u2, i, j;

	wait_sound();
	for (j = 0; j < 10; j++) {
		slot_pic[j] = 0xff;
		slot_busy[j] = 0;
	}
	load_monster_pic(3, 0);
	load_monster_pic(1, 1);
	load_monster_pic(2, 2);
	load_monster_pic(7, 3);
	load_monster_pic(4, 7);
	load_monster_pic(5, 8);
	load_monster_pic(6, 9);
	if (hardware & 1)
		show_picture("DRAGONSC.EGA", 0);
	else if (hardware & 2)
		show_picture("DRAGONSC.CGA", 0);
	else if (hardware & 4)
		show_picture("DRAGONSC.CGA", 0);
	else if (hardware & 8)
		show_picture("DRAGONSC.T16", 0);
	else
		die(0xd);
	msg_win = open_window(0, 0x13, 0x28, 5, 4, -1, 0, 0);
	win_fill(msg_win, 0x1a, 3, 0);
	left_win = open_window(1, 5, 7, 0xc, 6, -2, 0, 0);
	win_fill(left_win, 0x20, 3, 0);
	right_win = open_window(0x20, 5, 7, 0xc, 7, -3, 0, 0);
	win_fill(right_win, 0x20, 3, 0);
	active_window = open_window(0, 0x12, 0x28, 1, 0xe, -1, 0, 0);
	win_pattern(active_window, 0);
	bottom_win = open_window(0, 0x18, 0x28, 1, 3, -1, 0, 0);
	win_pattern(bottom_win, 0);
	view_win = open_window(9, 4, 0x16, 0xe, 2, -1, 2, 0);
	title_win = open_window(2, 0, 0x24, 3, 5, -1, 2, 0);
	msg_cur_page = -1;
	nparty = 0;
	for (i = 0; i < 6; i++)
		roster_id[i] = -1;
	for (j = 0; j < 3; j++) {
		slot4_pic[j] = 0xff;
		slot4_busy[j] = 0;
	}
	fight_mon = 0;
	game_state = 4;
	show_rect(full_win);
}
