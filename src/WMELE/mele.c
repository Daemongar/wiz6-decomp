/* WMELE overlay: combat */

#include "wiz.h"

extern int dat_500e, dat_5010, dat_5012;

ovmain()
{
	dat_500e = 0;
	dat_5010 = 0;
	dat_5012 = 0;
	if (game_state == 10)
		sub_72d1();
	if (game_state == 14)
		sub_724f();
	if (game_state == 11)
		sub_70ce();
	return 0;
}

/* Wait n*10 ticks; Enter or a click cuts it short. */
sub_45a6(n)
int n;
{
	sub_280c();
	n *= 10;
	while (n > 0) {
		if (sub_0c42())
			return;
		if (sub_2643(1) && sub_2724(1) == '\r')
			return;
		sub_6d4d();
		n--;
	}
}

load_music(n)
int n;
{
	char name[20];
	struct sound tmp;
	int fd;

	cur_music = n;
	sub_3640();
	db_io(9, &music, n, 0);
	if (music.len == 0) {
		n = music.data;
		db_io(9, &tmp, n, 0);
		music.len = tmp.len;
	}
	strcpy(name, "SOUND00.SND");
	name[5] = n / 10 + '0';
	name[6] = n % 10 + '0';
	if ((fd = open(make_path(name, 1), 0)) == -1)
		die(15);
	if (sub_33e9(fd, 0L, music.len, 14))
		die(16);
	close(fd);
}

load_pic(mon, slot)
int mon, slot;
{
	int i;
	char name[20];

	sub_3640();
	if (dat_432c[slot] != mon) {
		db_io(8, &dat_36de[slot], mon, 0);
		strcpy(name, "MON00.PIC");
		name[3] = mon / 10 + '0';
		name[4] = mon % 10 + '0';
		if ((pic_fd = open(make_path(name, 1), 0)) == -1)
			die(0x15);
		sub_3664(pic_fd, 0L, dat_36de[slot].buf, slot);
		close(pic_fd);
		for (i = 0; i <= dat_36de[slot].n; i++) {
			dat_432c[slot + i] = mon;
			dat_4322[slot + i] = 1;
		}
	}
}

extern char *dat_43a8[];
extern char dat_4362[], dat_4376[];
extern int dat_4360, dat_4356, dat_4358;

sub_47b1()
{
	char buf[0x1a0];
	register int i;

	get_message(0xf3c, dat_4376);
	setmem(dat_4362, 0x14, 0);
	for (i = 0; i < 7; i++)
		setmem(dat_43a8[i], 0x1a0, 0);
	for (i = 0; i < 7; i++)
		dat_43a8[i][0x19d] = 0;
	dat_4360 = 0;
	dat_4356 = 0;
	dat_4358 = -2;
}

struct dice { int base; unsigned char n, sides; };

/* base + n rolls of 1..sides */
roll(d)
struct dice d;
{
	int r;

	r = d.base;
	while (d.n > 0) {
		r = rnd(d.sides) + r + 1;
		d.n--;
	}
	return r;
}

/* Find (or load into) a picture slot for monster `mon`. */
pic_slot(mon)
int mon;
{
	int i, j, found, w, ok, free;

	w = 0;
	switch (mon) {
	case 9: case 13: case 27: case 28: case 32:
	case 34: case 45: case 47: case 50: case 54:
		w = 1;
		break;
	}
	found = -1;
	for (i = 4; i < 7 - w; i++) {
		ok = 1;
		for (j = 0; j <= w; j++)
			if (dat_432c[i + j] != mon || dat_4322[i + j] != 1)
				ok = 0;
		if (ok == 1)
			return i;
		free = 1;
		for (j = 0; j <= w; j++)
			if (dat_4322[i + j] != 0)
				free = 0;
		if (free == 1)
			found = i;
	}
	if (found != -1) {
		dat_432c[found] = 0xff;
		load_pic(mon, found);
	}
	return found;
}
