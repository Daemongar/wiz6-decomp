/* WROOT: text windows */

struct window {
	unsigned char w, h;	/* +00 size in character cells */
	unsigned char x, y;	/* +02 position */
	unsigned char color;	/* +04 */
	unsigned char flags;	/* +05 2: no save-under buffer */
	unsigned char cx, cy;	/* +06 cursor */
	char frame[8];		/* +08 frame characters; all 0 = no frame */
	char f10[4];
	/* +14: save-under buffer, w*2*h bytes */
};

char *malloc();

struct window *
open_window(x, y, w, h, color, style, flags, refresh)
int x, y, w, h, color, style, flags, refresh;
{
	struct window *win;
	int size;
	register int i;

	size = (flags & 2) ? 20 : w * 2 * h + 20;
	win = (struct window *)malloc(size);
	if (win == 0)
		die(11);
	win->w = w;
	win->h = h;
	win->x = x;
	win->y = y;
	win->color = color;
	win->flags = flags;
	win->cx = 0;
	win->cy = 0;
	if (style == -1) {
		setmem(win->frame, 8, 0);
	} else if (style == -2) {
		win->frame[0] = 0x1b;
		win->frame[1] = 0x1b;
		win->frame[2] = 0x1c;
		win->frame[3] = 0x1b;
		win->frame[4] = 0x1c;
		win->frame[5] = 0x1b;
		win->frame[6] = 0x1b;
		win->frame[7] = 0x1c;
	} else if (style == -3) {
		win->frame[0] = 0x1a;
		win->frame[1] = 0x1b;
		win->frame[2] = 0x1b;
		win->frame[3] = 0x1a;
		win->frame[4] = 0x1b;
		win->frame[5] = 0x1a;
		win->frame[6] = 0x1b;
		win->frame[7] = 0x1b;
	} else if (style == -4) {
		setmem(win->frame, 8, 0);
		win->frame[2] = 0x1c;
		win->frame[4] = 0x1c;
		win->frame[7] = 0x1c;
	} else if (style == -5) {
		setmem(win->frame, 8, 0);
		win->frame[0] = 0x23;
		win->frame[1] = 0x23;
		win->frame[2] = 0x23;
	} else {
		for (i = 0; i < 8; i++)
			win->frame[i] = style + i;
	}
	sub_2f76(win);
	if (!(flags & 2))
		sub_329a(win);
	if (refresh)
		sub_2a63();
	return win;
}

close_window(win, refresh)
struct window *win;
int refresh;
{
	sub_303e(win);
	free(win);
	if (refresh)
		sub_2a63();
}

sub_02f0(win, draw)
struct window *win;
int draw;
{
	sub_329a(win);
	if (draw)
		sub_2b19(win);
}

set_cursor(win, col, row)
struct window *win;
int col, row;
{
	win->cx = col % win->w;
	win->cy = row % win->h;
}

clear_lines(win, col, row, endcol, endrow)
struct window *win;
int col, row, endcol, endrow;
{
	char buf[80];

	setmem(buf, 80, ' ');
	buf[endcol - col + 1] = 0;
	for (; row <= endrow; row++) {
		set_cursor(win, col, row);
		win_puts(win, buf, 0);
	}
}

pad_to(win, col, n)
struct window *win;
int col, n;
{
	if (n >= 16) {
		while (win->cx < col)
			sub_23e3(win, ' ', n - 15);
	} else {
		while (win->cx < col)
			win_putc(win, ' ', 1);
	}
}

newline(win)
struct window *win;
{
	win->cx = 0;
	win->cy = (unsigned char)(win->cy + 1) % win->h;
}

strrev(s)
char *s;
{
	int j;
	register int c, i;

	for (i = 0, j = strlen(s) - 1; i < j; i++, j--) {
		c = s[i];
		s[i] = s[j];
		s[j] = c;
	}
}

ltoa(n, buf)
long n;
char *buf;
{
	long sign;
	register int i;

	if ((sign = n) < 0)
		n = -n;
	i = 0;
	do {
		buf[i++] = n % 10 + '0';
	} while ((n /= 10) > 0);
	if (sign < 0)
		buf[i++] = '-';
	buf[i] = 0;
	strrev(buf);
}

itoa(n, buf)
int n;
char *buf;
{
	ltoa((long)n, buf);
}

/* Print n right-aligned in a field of `width` characters. */
print_long(win, n, width, color)
struct window *win;
long n;
int width, color;
{
	char buf[80];

	ltoa(n, buf);
	while (strlen(buf) - width < 0) {
		if (color >= 16)
			sub_23e3(win, ' ', color - 15);
		else
			win_putc(win, ' ', color);
		width--;
	}
	if (color >= 16)
		sub_251d(win, &buf[strlen(buf) - width], color - 15);
	else
		win_puts(win, &buf[strlen(buf) - width], color);
}

print_int(win, n, width, color)
struct window *win;
int n, width, color;
{
	print_long(win, (long)n, width, color);
}

/* Replace the first `ch` in s with the string rep. */
str_subst(s, rep, ch)
unsigned char *s;
char *rep;
char ch;
{
	int k;
	char buf[80];
	register int i, j;

	i = 0;
	k = 0;
	while (s[i]) {
		if (s[i] == ch) {
			j = 0;
			while (rep[j]) {
				buf[k] = rep[j];
				k++;
				j++;
			}
			ch = 0;
			i++;
		} else {
			buf[k] = s[i];
			k++;
			i++;
		}
	}
	buf[k] = 0;
	strcpy(s, buf);
}
