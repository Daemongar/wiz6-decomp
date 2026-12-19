/* WROOT: timing, random numbers, window decoration */

char read_key();
extern char *active_window;	/* DS:3342 */

/* Wait n*10 ticks; Enter cuts it short. */
delay(n)
int n;
{
	n *= 10;
	while (n > 0) {
		if (key_ready(1) && read_key(1) == '\r')
			return;
		wait_short();
		n--;
	}
}

/* 0..n-1, or 0 if n <= 0 */
rnd(n)
int n;
{
	return n > 0 ? rand16() % n : 0;
}

win_pattern(win, nolock)
char *win;
int nolock;
{
	if (nolock == 0)
		win_hide(win);
	win_fill(win, win == active_window ? (unsigned char)0x1c : (unsigned char)0x1e, 3, 0);
	win_draw(win);
	if (nolock == 0)
		win_show(win);
}

win_ornament(win, nolock)
char *win;
int nolock;
{
	if (nolock == 0)
		win_hide(win);
	set_cursor(win, 0x13, 0);
	putc_font(win, win == active_window ? (unsigned char)0x1d : (unsigned char)0x1f, 3);
	if (nolock == 0)
		win_show(win);
}

is_bump(n)
int n;
{
	return n >= 10 && n <= 12 ? 1 : 0;
}
