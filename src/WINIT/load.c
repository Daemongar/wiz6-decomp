/* WINIT: file loading */

#include "wiz.h"

load_file(name, buf)
char *name;
char *buf;
{
	int fd;

	if ((fd = open(make_path(name, 0), 0)) == -1)
		die(3);
	load_font(fd, buf);
	close(fd);
}

load_mazedata(name)
char *name;
{
	int fd;
	char buf[20];
	int flag;

	flag = 0;
	if (scen_hdr.layout == 3) {
		copy_thru(buf, scen_hdr.dirs[0], 0x3a);
		insert_disk(buf, 1, 0, 0);
		flag = 1;
	} else if (scen_hdr.layout == 5) {
		copy_thru(buf, scen_hdr.dirs[1], 0x3a);
		insert_disk(buf, 1, 0, 0);
	}
	if ((fd = open(make_path(name, 1), 0)) == -1)
		die(4);
	load_pieces(fd);
	close(fd);
	if (flag == 1)
		insert_disk(buf, 0, 0, 0);
}

read_file_into(name, buf, len)
char *name;
char *buf;
unsigned len;
{
	int fd;

	if ((fd = open(make_path(name, 0), 0)) == -1)
		die(6);
	read(fd, buf, len);
	close(fd);
}

load_misc(name)
char *name;
{
	int fd;

	if ((fd = open(make_path(name, 0), 0)) == -1)
		die(6);
	read_tree(fd);
	close(fd);
}



load_monster_pic(mon, slot)
int mon, slot;
{
	int i;
	char name[20];

	wait_sound();
	db_io(8, &picslots[slot], mon, 0);
	strcpy(name, "MON00.PIC");
	name[3] = mon / 10 + '0';
	name[4] = mon % 10 + '0';
	if ((pic_fd = open(make_path(name, 1), 0)) == -1)
		die(9);
	unpack_pic(pic_fd, 0L, picslots[slot].buf, slot);
	close(pic_fd);
	for (i = 0; i <= picslots[slot].n; i++) {
		slot_pic[slot + i] = mon;
		slot_busy[slot + i] = 1;
	}
}

extern char *fight_ptr;
extern char cracked[];

/* Read sound records 0..n-1 and load each SOUNDnn.SND that has data. */
load_sounds(n)
int n;
{
	char name[20];
	int fd, i;

	wait_sound();
	for (i = 0; i < n; i++) {
		db_io(9, &sounds[i], i, 0);
		if (sounds[i].len > 0) {
			strcpy(name, "SOUND00.SND");
			name[5] = i / 10 + '0';
			name[6] = i % 10 + '0';
			fight_ptr = cracked;
			if ((fd = open(make_path(name, 1), 0)) == -1)
				die(10);
			if (read_sound(fd, 0L, sounds[i].len, i))
				die(11);
			close(fd);
		}
	}
}


/* Load sound n into slot 14; a record with no length borrows another's. */
load_music(n)
int n;
{
	char name[20];
	struct sound tmp;
	int fd;

	cur_music = n;
	wait_sound();
	db_io(9, &sounds[14], n, 0);
	if (sounds[14].len == 0) {
		n = sounds[14].data;
		db_io(9, &tmp, n, 0);
		sounds[14].len = tmp.len;
	}
	strcpy(name, "SOUND00.SND");
	name[5] = n / 10 + '0';
	name[6] = n % 10 + '0';
	if ((fd = open(make_path(name, 1), 0)) == -1)
		die(15);
	if (read_sound(fd, 0L, sounds[14].len, 14))
		die(16);
	close(fd);
}
