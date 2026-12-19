/* WROOT: timing, random numbers, window decoration */

char sub_2724();
extern char *active_window;	/* DS:3342 */

/* Wait n*10 ticks; Enter cuts it short. */
delay(n)
int n;
{
	n *= 10;
	while (n > 0) {
		if (sub_2643(1) && sub_2724(1) == '\r')
			return;
		sub_2858();
		n--;
	}
}

/* 0..n-1, or 0 if n <= 0 */
rnd(n)
int n;
{
	return n > 0 ? sub_2556() % n : 0;
}

sub_09fb(win, nolock)
char *win;
int nolock;
{
	if (nolock == 0)
		sub_3118(win);
	sub_32be(win, win == active_window ? (unsigned char)0x1c : (unsigned char)0x1e, 3, 0);
	sub_2b19(win);
	if (nolock == 0)
		sub_31d1(win);
}

sub_0a42(win, nolock)
char *win;
int nolock;
{
	if (nolock == 0)
		sub_3118(win);
	set_cursor(win, 0x13, 0);
	sub_23e3(win, win == active_window ? (unsigned char)0x1d : (unsigned char)0x1f, 3);
	if (nolock == 0)
		sub_31d1(win);
}

sub_0a8f(n)
int n;
{
	return n >= 10 && n <= 12 ? 1 : 0;
}
