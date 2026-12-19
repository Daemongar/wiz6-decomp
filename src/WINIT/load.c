/* WINIT: file loading */

sub_45a3(name, buf)
char *name;
char *buf;
{
	int fd;

	if ((fd = open(sub_0cd6(name, 0), 0)) == -1)
		sub_00d5(3);
	sub_21bb(fd, buf);
	close(fd);
}

extern char dat_3592;
extern char dat_3540[][20];

sub_45e5(name)
char *name;
{
	int fd;
	char buf[20];
	int flag;

	flag = 0;
	if (dat_3592 == 3) {
		sub_0c82(buf, dat_3540[0], 0x3a);
		sub_0d26(buf, 1, 0, 0);
		flag = 1;
	} else if (dat_3592 == 5) {
		sub_0c82(buf, dat_3540[1], 0x3a);
		sub_0d26(buf, 1, 0, 0);
	}
	if ((fd = open(sub_0cd6(name, 1), 0)) == -1)
		sub_00d5(4);
	sub_3688(fd);
	close(fd);
	if (flag == 1)
		sub_0d26(buf, 0, 0, 0);
}

sub_469f(name, buf, len)
char *name;
char *buf;
unsigned len;
{
	int fd;

	if ((fd = open(sub_0cd6(name, 0), 0)) == -1)
		sub_00d5(6);
	read(fd, buf, len);
	close(fd);
}

sub_46e4(name)
char *name;
{
	int fd;

	if ((fd = open(sub_0cd6(name, 0), 0)) == -1)
		sub_00d5(6);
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
extern int dat_4fe8;
extern char dat_432c[], dat_4322[];

sub_4721(mon, slot)
int mon, slot;
{
	int i;
	char name[20];

	sub_3640();
	sub_0882(8, &dat_36de[slot], mon, 0);
	strcpy(name, "MON00.PIC");
	name[3] = mon / 10 + '0';
	name[4] = mon % 10 + '0';
	if ((dat_4fe8 = open(sub_0cd6(name, 1), 0)) == -1)
		sub_00d5(9);
	sub_3664(dat_4fe8, 0L, dat_36de[slot].buf, slot);
	close(dat_4fe8);
	for (i = 0; i <= dat_36de[slot].n; i++) {
		dat_432c[slot + i] = mon;
		dat_4322[slot + i] = 1;
	}
}
