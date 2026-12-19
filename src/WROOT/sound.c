/* WROOT: sound effects and centred text, CS:0aaa-0c82 */

struct sound {			/* 12 bytes at DS:3344 */
	int data;		/* 0 */
	int f2;			/* 2 */
	long len;		/* 4 */
	int f8;			/* 8 */
	unsigned char vol;	/* 10 */
	unsigned char fb;	/* 11 */
};
extern struct sound sounds[];	/* DS:3344 */
extern unsigned char sound_mode; /* DS:3590 */
extern int dat_0846, dat_3596;

struct rect { unsigned char a, b, c, d; };
extern struct rect dat_3598[];

play_sound(n)
int n;
{
	int id, vol;

	vol = sounds[n].vol;
	switch (sound_mode) {
	case 1:
		if (sub_0a8f(n))
			vol /= 2;
		break;
	case 2:
		if (sub_0a8f(n))
			return;
		break;
	case 3:
		vol /= 2;
		break;
	case 4:
		vol /= 2;
		if (sub_0a8f(n))
			return;
		break;
	case 5:
		return;
	}
	id = n;
	if (sounds[n].len == 0)
		id = sounds[n].data;
	sub_35fd(id, sounds[n].f8, vol, sounds[n].fb);
}

center_text(win, str, row, color)
char *win, *str;
int row, color;
{
	set_cursor(win, 20 - (strlen(str) + 1) / 2, row);
	if (color >= 16)
		sub_251d(win, str, color - 15);
	else
		win_puts(win, str, color);
}

sub_0bd1()
{
	dat_3596 = 0;
}

sub_0bd8(p)
struct rect *p;
{
	int r;

	r = 0;
	sub_0bd1();
	if (dat_0846 == 1) {
		r = sub_36d0(p);
		dat_3596 = r < 0;
	}
	return r < 0 ? -r : r;
}

sub_0c16(i, a, b, c, d)
int i;
char a, b, c, d;
{
	dat_3598[i].a = a;
	dat_3598[i].b = b;
	dat_3598[i].c = c;
	dat_3598[i].d = d;
}

sub_0c42()
{
	if (dat_0846 == 1) {
		sub_0c16(0, 0, 0, 0x27, 0x18);
		sub_0c16(1, 0xff, 0, 0, 0);
		sub_0bd8(dat_3598);
		return dat_3596;
	}
	return 0;
}
