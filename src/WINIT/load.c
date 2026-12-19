/* WINIT: file loading */

#include "wiz.h"

load_file(name, buf)
char *name;
char *buf;
{
	int fd;

	if ((fd = open(make_path(name, 0), 0)) == -1)
		die(3);
	sub_21bb(fd, buf);
	close(fd);
}

sub_45e5(name)
char *name;
{
	int fd;
	char buf[20];
	int flag;

	flag = 0;
	if (dat_3592 == 3) {
		copy_thru(buf, data_dirs[0], 0x3a);
		insert_disk(buf, 1, 0, 0);
		flag = 1;
	} else if (dat_3592 == 5) {
		copy_thru(buf, data_dirs[1], 0x3a);
		insert_disk(buf, 1, 0, 0);
	}
	if ((fd = open(make_path(name, 1), 0)) == -1)
		die(4);
	sub_3688(fd);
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

sub_46e4(name)
char *name;
{
	int fd;

	if ((fd = open(make_path(name, 0), 0)) == -1)
		die(6);
	sub_2985(fd);
	close(fd);
}

struct picslot {
	char hdr[4];		/* +000 */
	long buf;		/* +004 */
	char pad[300];
	unsigned char n;	/* +134 */
	char pad2[5];
};				/* 0x13a bytes */

extern struct picslot dat_36de[];
extern int pic_fd;
extern char dat_432c[], dat_4322[];

load_monster_pic(mon, slot)
int mon, slot;
{
	int i;
	char name[20];

	sub_3640();
	sub_0882(8, &dat_36de[slot], mon, 0);
	strcpy(name, "MON00.PIC");
	name[3] = mon / 10 + '0';
	name[4] = mon % 10 + '0';
	if ((pic_fd = open(make_path(name, 1), 0)) == -1)
		die(9);
	sub_3664(pic_fd, 0L, dat_36de[slot].buf, slot);
	close(pic_fd);
	for (i = 0; i <= dat_36de[slot].n; i++) {
		dat_432c[slot + i] = mon;
		dat_4322[slot + i] = 1;
	}
}

extern char *dat_4f84;
extern char dat_4fcc[];

/* Read sound records 0..n-1 and load each SOUNDnn.SND that has data. */
load_sounds(n)
int n;
{
	char name[20];
	int fd, i;

	sub_3640();
	for (i = 0; i < n; i++) {
		db_io(9, &sounds[i], i, 0);
		if (sounds[i].len > 0) {
			strcpy(name, "SOUND00.SND");
			name[5] = i / 10 + '0';
			name[6] = i % 10 + '0';
			dat_4f84 = dat_4fcc;
			if ((fd = open(make_path(name, 1), 0)) == -1)
				die(10);
			if (sub_33e9(fd, 0L, sounds[i].len, i))
				die(11);
			close(fd);
		}
	}
}

extern int cur_music;			/* DS:4336 */
extern struct sound music;		/* DS:33ec */

/* Load sound n into slot 14; a record with no length borrows another's. */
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
