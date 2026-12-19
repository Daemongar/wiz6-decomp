/* WROOT: sound effects and centred text, CS:0aaa-0c82 */

#include "wiz.h"

extern unsigned char sound_mode; /* DS:3590 */
extern int mouse_on, mouse_click;

struct rect { unsigned char x1, y1, x2, y2; };
extern struct rect click_rects[];

play_sound(n)
int n;
{
	int id, vol;

	vol = sounds[n].vol;
	switch (sound_mode) {
	case 1:
		if (is_bump(n))
			vol /= 2;
		break;
	case 2:
		if (is_bump(n))
			return;
		break;
	case 3:
		vol /= 2;
		break;
	case 4:
		vol /= 2;
		if (is_bump(n))
			return;
		break;
	case 5:
		return;
	}
	id = n;
	if (sounds[n].len == 0)
		id = sounds[n].data;
	start_sound(id, sounds[n].slow, vol, sounds[n].mode);
}

center_text(win, str, row, color)
char *win, *str;
int row, color;
{
	set_cursor(win, 20 - (strlen(str) + 1) / 2, row);
	if (color >= 16)
		puts_font(win, str, color - 15);
	else
		win_puts(win, str, color);
}

clear_click()
{
	mouse_click = 0;
}

mouse_rect(p)
struct rect *p;
{
	int r;

	r = 0;
	clear_click();
	if (mouse_on == 1) {
		r = mouse_poll(p);
		mouse_click = r < 0;
	}
	return r < 0 ? -r : r;
}

set_rect(i, a, b, c, d)
int i;
char a, b, c, d;
{
	click_rects[i].x1 = a;
	click_rects[i].y1 = b;
	click_rects[i].x2 = c;
	click_rects[i].y2 = d;
}

any_click()
{
	if (mouse_on == 1) {
		set_rect(0, 0, 0, 0x27, 0x18);
		set_rect(1, 0xff, 0, 0, 0);
		mouse_rect(click_rects);
		return mouse_click;
	}
	return 0;
}
