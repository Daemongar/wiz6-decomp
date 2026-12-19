/* WMNPC: a meeting with a person in the maze. First pictures, windows, menus and the party's
   items, then the meeting itself: scripts, spells, trade and theft. */
/* udata: 0x50da */
#include "wiz.h"
#include "combat.h"
#include "maze.h"
#include "npc.h"

extern char *view_win;
extern int mouse_click;
extern int status_icon[], cond_icon[], face_slot[];
extern unsigned char slide_dx[][4];

extern int flip_y, flip_x;		/* label that blinks in the spell menu */
extern struct window *flip_win;
extern int flip_now;			/* which of the two is next, -1 = none */
extern int flip_color[];
extern char flip_text[][24];

/* Start picture slot s, shown in column col, on random frames. */
pick_frames(s, col)
int s, col;
{
	int b;
	register int j, a;

	for (j = 0; j < picslots[s].nparts; j++) {
		if (picslots[s].fixed > 0 && picslots[s].fixed != 0xff) {
			a = picslots[s].fixed / 25;
			b = picslots[s].fixed % 25;
			if (slot_pic[s] == 0x36 && j == 0) {
				a = 0;
				b = 0;
			}
		} else {
			a = rnd(picslots[s].nanims[j]) + picslots[s].anim[j];
			b = rnd(picslots[s].ncels[a]) + picslots[s].cel[a];
		}
		anim_state[col][j].anim = a;
		anim_state[col][j].cel = b;
		anim_state[col][j].ticks = rnd(picslots[s].cels[b].range) + picslots[s].cels[b].base;
	}
}

/* Advance the animation in column col; buf gets the glyphs to draw. */
step_anim(s, col, buf)
int s, col;
char *buf;
{
	int b, c, n;
	register int j, a;

	n = 0;
	for (j = 0; j < picslots[s].nparts; j++) {
		b = anim_state[col][j].cel;
		c = anim_state[col][j].ticks;
		if (--c <= 0) {
			a = anim_state[col][j].anim;
			b++;
			if (picslots[s].cel[a] + picslots[s].ncels[a] - 1 < b) {
				if (pose[s][col] > 0)
					a = pose[s][col];
				else
					a = rnd(picslots[s].nanims[j]) + picslots[s].anim[j];
				anim_state[col][j].anim = a;
				b = picslots[s].cel[a];
			}
			anim_state[col][j].cel = b;
			c = rnd(picslots[s].cels[b].range) + picslots[s].cels[b].base;
		}
		anim_state[col][j].ticks = c;
		buf[n] = picslots[s].cels[b].glyph;
		switch (slot_pic[s]) {
		case 0x28:
			if (j == 4) {
				if (hide_part == 1)
					buf[n] = buf[n - 1] + 5;
				else
					buf[n] = 0;
			}
			break;
		case 0x36:
			if (j == 0 && hide_part == 1)
				buf[n] = 0;
			break;
		}
		if (buf[n] != 0)
			n++;
	}
	buf[n] = 0;
}

/* Insert a sprite into the draw list, kept sorted by key. */
add_sprite(key, slot, x, y, c, d, e, str)
int key, slot, x, y, c, d, e;
char *str;
{
	int i, k;

	i = 0;
	while (i < nsprites && sprites[i]->key <= key)
		i++;
	for (k = nsprites; k > i; k--)
		*sprites[k] = *sprites[k - 1];
	sprites[i]->key = key;
	sprites[i]->slot = slot;
	sprites[i]->x = x;
	sprites[i]->y = y;
	sprites[i]->left = c;
	sprites[i]->right = d;
	sprites[i]->flip = e;
	strcpy(sprites[i]->str, str);
	nsprites++;
}

/* Put the picture at row, col (grid holds its slot), dx to the side, on the draw list. */
queue_monster(row, col, dx)
int row, col, dx;
{
	int s, h, x0, lim;
	unsigned char buf[12];
	int k, key, f, xx;

	buf[0] = 0;
	if ((s = grid[row][col]) == 0)
		return;
	x0 = 0x48;
	lim = 0xf8;
	if (row == 0)
		step_anim(s, col, buf);
	else {
		buf[0] = picslots[s].back_frame;
		buf[1] = 0;
	}
	if (buf[0] == 0)
		return;
	h = col % 2;
	if (rnd(10) == 9) {
		mon_dx[row][col] = rnd(picslots[s].jitter_x);
		mon_dy[row][col] = rnd(picslots[s].jitter_y);
	}
	k = buf[0];
	f = picslots[s].hdr[6 + h % 2 + k * 2];
	if (picslots[s].fixed != 0)
		dx = 0;
	key = picslots[s].cels[k].key;
	if (key == 0)
		key = draw_key[row][col];
	xx = picslots[s].off[row][col][0] + mon_dx[row][col] + dx + f;
	if (xx < 0)
		xx = 0;
	else if (xx >= lim)
		return;
	add_sprite(key, s, xx, picslots[s].off[row][col][1] + mon_dy[row][col]
	    + picslots[s].fy[k], x0, lim, h, buf);
}

/* Draw sprite n. Some monsters are drawn glyph by glyph. */
draw_sprite(n)
int n;
{
	int x, y, u;
	unsigned char str[2];
	unsigned char first;
	register int i, s;

	if (sprites[n]->key == 0xff) {
		wait_short();
		wait_short();
	} else if (slot_pic[sprites[n]->slot] == 0x14 || slot_pic[sprites[n]->slot] == 0x23
	    || slot_pic[sprites[n]->slot] == 0x36 || slot_pic[sprites[n]->slot] == 0x39) {
		s = sprites[n]->slot;
		str[1] = 0;
		first = sprites[n]->str[0];
		for (i = 0; sprites[n]->str[i] != 0; i++) {
			str[0] = sprites[n]->str[i];
			if (slot_pic[sprites[n]->slot] == 0x36 && str[0] == 8) {
				sprites[n]->str[i] = 9;
				i--;
			}
			x = sprites[n]->x - picslots[s].hdr[6 + sprites[n]->flip % 2 + first * 2]
			    + picslots[s].hdr[6 + sprites[n]->flip % 2 + str[0] * 2];
			y = sprites[n]->y - picslots[s].fy[first] + picslots[s].fy[str[0]];
			put_frames(s, x, y, sprites[n]->left, sprites[n]->right, sprites[n]->flip, 0, str);
		}
	} else
		put_frames(sprites[n]->slot, sprites[n]->x, sprites[n]->y, sprites[n]->left,
		    sprites[n]->right, sprites[n]->flip, 0, sprites[n]->str);
}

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

/* Move the text of win up a line. */
scroll(win)
struct window *win;
{
	int i;

	win_hide(win);
	for (i = 0; i < win->h - 1; i++)
		movmem(win->cells + (i + 1) * (win->w * 2), win->cells + win->w * 2 * i, win->w * 2);
	clear_lines(win, 0, win->h - 1, win->w - 1, win->h - 1);
	win_show(win);
	win_draw(win);
	set_cursor(win, text_margin, win->h - 1);
}

next_line(win)
struct window *win;
{
	if (win->cy >= win->h - 1)
		scroll(win);
	else
		set_cursor(win, text_margin, win->cy + 1);
}

/* Vertical 3-glyph gauge for cur/max, glyphs from base. */
gauge(win, x, y, cur, max, base)
struct window *win;
int x, y, cur, max, base;
{
	unsigned char g[3];
	register int n;

	n = (int)((long)cur * 100 / max / 10) + 1;
	if (n > 10)
		n = 10;
	if (cur == 0)
		n = 0;
	g[0] = base + 9;
	g[1] = base + 4;
	g[2] = base;
	if (n <= 3)
		g[2] = base + n;
	else {
		g[2] = base + 3;
		n -= 3;
		if (n <= 4)
			g[1] = base + n + 4;
		else {
			g[1] = base + 8;
			n -= 4;
			g[0] = base + n + 9;
		}
	}
	for (n = 0; n < 3; n++) {
		set_cursor(win, x, y + n);
		putc_font(win, g[n], 1);
	}
}

/* Draw party member n's panel. */
draw_member(n, gold)
int n, gold;
{
	int status, x, y;
	char unused[80];
	struct window *win;
	int pic;
	register int k, m;

	win = n % 2 == 0 ? left_win : right_win;
	x = 0;
	y = n / 2 * 4;
	set_cursor(win, x, y);
	if (gold == 0) {
		puts_font(win, party[n].name, 3);
		for (k = strlen(party[n].name); k < 7; k++)
			putc_font(win, ' ', 3);
	} else
		print_long(win, party[n].gold, 7, 5);
	pic = face_slot[n] * 9 + 0x48;
	for (k = 0; k < 3; k++) {
		set_cursor(win, x, y + k + 1);
		for (m = 0; m < 3; m++)
			putc_font(win, (unsigned char)(k * 3 + pic + m), 2);
	}
	status = status_icon[party[n].status];
	status = status == 0 && party[n].cond[2] > 0 ? 1 : status;
	status = status < 2 && party[n].cond[3] > 0 ? 2 : status;
	set_cursor(win, x + 3, y + 3);
	putc_font(win, (unsigned char)(status + 0x25), 1);
	status = -1;
	for (k = 0; k < 10; k++)
		if (party[n].cond[k] > 0 && cond_icon[k] > status)
			status = cond_icon[k];
	if (status != -1)
		putc_font(win, (unsigned char)(status + 0x25), 1);
	else
		putc_font(win, ' ', 3);
	set_cursor(win, x + 3, y + 2);
	for (k = 0; k < 2; k++)
		putc_font(win, (unsigned char)(party[n].klass * 2 + k + 0x3a), 1);
	set_cursor(win, x + 3, y + 1);
	for (k = 0; k < 2; k++) {
		if (party[n].equip[k] != 0xff &&
		    party[n].items[party[n].equip[k]].id > 0)
			putc_font(win, (unsigned char)(party[n].items[party[n].equip[k]].glyph + 1), 4);
		else
			putc_font(win, (unsigned char)(k + 0x25), 4);
	}
	gauge(win, x + 5, y + 1, party[n].hp, party[n].maxhp, 0x56);
	gauge(win, x + 6, y + 1, party[n].sp, party[n].maxsp, 0x63);
}

/* Give all of the party's gold to member n. */
pool_gold(n)
int n;
{
	long sum;
	int i;

	sum = 0;
	for (i = 0; i < nparty; i++) {
		sum += party[i].gold;
		party[i].gold = 0;
	}
	party[n].gold = sum;
}

draw_title()
{
	win_hide(active_window);
	set_cursor(active_window, 0x16, 0);
	print_message(0xdaf, active_window, 0x12);
	win_show(active_window);
}

/* Centre str, leaving room for extra more characters. */
prompt(str, extra)
char *str;
int extra;
{
	win_pattern(active_window, 0);
	win_ornament(active_window, 0);
	draw_title();
	win_hide(active_window);
	set_cursor(active_window, 10 - (strlen(str) + extra + 1) / 2, 0);
	puts_font(active_window, str, 3);
	win_show(active_window);
}

/* Show the npc's name in win. */
npc_title(win)
struct window *win;
{
	int unused1, unused2;

	draw_title();
	win_hide(win);
	win_wipe(win, 1);
	set_cursor(win, 0, 0);
	win_putc(win, 0x31, 6);
	win->cx++;
	win_puts(win, npc.name, 14);
	set_cursor(win, 0x13, 0);
	win_putc(win, 0x31, 9);
	win_show(win);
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
		die(21);
	unpack_pic(pic_fd, 0L, picslots[slot].buf, slot);
	close(pic_fd);
	for (i = 0; i <= picslots[slot].n; i++) {
		slot_pic[slot + i] = mon;
		slot_busy[slot + i] = 1;
	}
}

/* One animation tick: -3 flip, -2 clear the sprite list, -1 queue the
   monsters, 0..11 draw a sprite. */
anim_step()
{
	int r, c;

	switch (draw_step) {
	case -3:
		show_rect(view_win);
		anim_frame = (anim_frame + 1) % 2;
		break;
	case -2:
		draw_maze();
		for (r = 0; r < 12; r++)
			sprites[r]->key = 0xff;
		nsprites = 0;
		break;
	case -1:
		for (r = 0; r < 2; r++)
			for (c = 0; c < 5; c++)
				queue_monster(r, c, 0);
		break;
	default:
		draw_sprite(draw_step);
		break;
	}
	if (++draw_step == 12)
		draw_step = -3;
}

/* Run the animation through a whole frame. */
anim_cycle()
{
	draw_step = -2;
	do
		anim_step();
	while (draw_step != -2);
}

/* Let the npc step in from the side (dir 0) or away (1). */
slide_npc(dir)
int dir;
{
	int i, n, dx, left;

	if (dir == 0) {
		get_message(0x7e9, msg_buf);
		win_pattern(active_window, 1);
		center_text(active_window, msg_buf, 0, 0x12);
	}
	left = rnd(2);
	n = rnd(4);
	for (i = 0; i < 4; i++) {
		if ((rnd(8) == 0 || i == n) && npc_sound > 0)
			play_sound(npc_sound);
		draw_step = -2;
		anim_step();
		dx = left == 0 ? 0 - slide_dx[dir][i] : slide_dx[dir][i];
		queue_monster(0, 0, dx);
		draw_step = 0;
		do
			anim_step();
		while (draw_step != -2);
	}
}

/* Wait for a key, keeping the picture moving. */
get_key(n)
int n;
{
	while (key_ready(n) == 0)
		anim_step();
	return (unsigned char)read_key(n);
}

/* Read a line of at most max characters into buf; numeric == 1 takes
   digits only. */
read_line(win, buf, max, color, numeric)
struct window *win;
char *buf;
int max, color, numeric;
{
	int c, n, x, y;

	x = win->cx;
	y = win->cy;
	n = 0;
	buf[0] = 0;
	win_putc(win, 'a', 1);
	flush_keys();
	while ((c = get_key(1)) != 13) {
		set_cursor(win, x, y);
		win_putc(win, ' ', 1);
		set_cursor(win, x, y);
		if (c == 8) {
			if (n > 0) {
				n--;
				buf[n] = 0;
				x--;
				set_cursor(win, x, y);
				win_putc(win, ' ', 1);
				set_cursor(win, x, y);
			} else
				play_sound(0);
		} else if (n >= max)
			play_sound(0);
		else if (numeric == 0 && c >= 0x20 && c <= 0x7f
		    || numeric == 1 && c >= '0' && c <= '9') {
			buf[n] = c;
			n++;
			buf[n] = 0;
			win_putc(win, (unsigned char)c, color);
			x++;
		}
		win_putc(win, 'a', 1);
	}
	set_cursor(win, x, y);
	win_putc(win, ' ', 1);
}

flip_draw()
{
	set_cursor(flip_win, flip_x, flip_y);
	if (flip_color[flip_now] >= 16)
		puts_font(flip_win, flip_text[flip_now], flip_color[flip_now] - 15);
	else
		win_puts(flip_win, flip_text[flip_now], flip_color[flip_now]);
	flip_now = (flip_now + 1) % 2;
}

/* Wait for one of keys or a click in one of rects; returns its number. */
get_choice(keys, rects)
char *keys;
struct rect *rects;
{
	int r, old;

	old = anim_frame;
	if (flip_now != -1)
		flip_draw();
	flush_keys();
	by_mouse = 0;
	for (;;) {
		while ((r = key_ready(1)) == 0) {
			r = mouse_rect(rects);
			if (mouse_click == 1) {
				by_mouse = 1;
				return r - 1;
			}
			anim_step();
			if (draw_step == -2 && flip_now != -1 && anim_frame == old)
				flip_draw();
		}
		if ((r = find_char(keys, (unsigned char)read_key(1))) >= 0)
			return r;
	}
}

/* Wait n*10 ticks; Enter or a click cuts it short. */
anim_delay(n)
int n;
{
	flush_keys();
	n *= 10;
	while (n > 0) {
		if (any_click())
			return;
		if (key_ready(1) && read_key(1) == '\r')
			return;
		anim_step();
		n--;
	}
}

/* Wait for Enter or a click, blinking a marker. */
wait_enter()
{
	int blink;

	blink = 3;
	flush_keys();
	do {
		while (key_ready(1) == 0) {
			if (any_click())
				return;
			anim_step();
			if (draw_step == -2) {
				set_cursor(text_win, 0x27, text_bottom);
				if (blink < 2)
					win_putc(text_win, ' ', 1);
				else
					putc_font(text_win, 0x7e, 1);
				blink = (blink + 1) % 4;
			}
		}
	} while (read_key(1) != 13);
}

end_page(f)
int f;
{
	if (f == 1)
		anim_delay(text_delay);
	else {
		wait_enter();
		win_wipe(text_win, 1);
		text_row = 0;
	}
}

/* One line of event text; control codes:
   ! newline  % anim_delay  # skip 2  & skip  ] clear  @ wait  ~n sound n.
   A line starting with $ is flush left, ^ lines up with the last one. */
print_text(s, f)
unsigned char *s;
int f;
{
	int x, k;

	while ((k = find_char("!%#&]@", *s)) >= 0) {
		switch (k) {
		case 0:
			s++;
			text_row++;
			break;
		case 1:
			s++;
			anim_delay(text_delay);
			break;
		case 2:
			s++;
			load_monster_pic(*s, 4);
			grid[0][0] = 4;
			pick_frames(4, 0);
			anim_cycle();
			s++;
			break;
		case 3:
			s++;
			grid[0][0] = 0;
			anim_cycle();
			break;
		case 4:
			s++;
			win_wipe(text_win, 1);
			text_row = 0;
			break;
		case 5:
			s++;
			end_page(0);
			break;
		}
	}
	if (text_row > text_bottom)
		end_page(0);
	x = 20 - (strlen(s) + 1) / 2;
	switch (*s) {
	case '$':
		s++;
		x = 0;
		break;
	case '^':
		s++;
		x = text_col;
		break;
	}
	set_cursor(text_win, x, text_row);
	text_col = x;
	text_row++;
	win_puts(text_win, s, event_color);
}

/* Show messages msg, msg+1, ... until one is missing. */
show_text(msg, f)
int msg, f;
{
	char buf[80];

	text_col = 0;
	text_row = 0;
	win_hide(active_window);
	win_hide(bottom_win);
	text_win = open_window(0, 0x13, 0x28, 5, 0x1e, -1, 0, 1);
	text_bottom = 4;
	do {
		get_message(msg, buf);
		if (msg_missing == 0) {
			print_text(buf, f);
			msg++;
		}
	} while (msg_missing == 0);
	end_page(f);
	close_window(text_win, 0);
	text_win = 0;
	win_show(active_window);
	win_show(bottom_win);
}

/* Show a line of text for a while. */
notice(str, beep)
char *str;
int beep;
{
	win_hide(active_window);
	win_hide(bottom_win);
	text_win = open_window(0, 0x13, 0x28, 5, 0x1e, -1, 0, 1);
	center_text(text_win, str, 1, 5);
	if (beep != 0)
		play_sound(0);
	anim_delay(text_delay);
	close_window(text_win, 0);
	text_win = 0;
	win_show(active_window);
	win_show(bottom_win);
}

/* The same for message msg, with the npc's name in it. */
npc_notice(msg, beep)
int msg, beep;
{
	char buf[80];

	get_message(msg, buf);
	str_subst(buf, npc.name, '^');
	notice(buf, beep);
}

/* Redraw menu item i (normal colour) in a rows-high column layout. */
draw_menu_item(win, i, colw, rows, x0, y0, str)
struct window *win;
int i, colw, rows, x0, y0;
char *str;
{
	set_cursor(win, i / rows * colw + x0, i % rows + y0);
	puts_font(win, str, 3);
}

/*
 * Menu of messages first+i for each avail[i] == 1 (list ends at -1),
 * laid out in columns of `rows`.  Returns the chosen i; with
 * cancel == 1 the choice may also be "cancel" (-1).
 */
menu(win, first, avail, x0, y0, colw, rows, hilite, cancel, sel)
struct window *win;
int first, *avail, x0, y0, colw, rows, hilite, cancel, sel;
{
	int i, n;
	int map[15];
	char text[15][15];
	char lbl1[10];
	char lbl2[10];
	int px, py, cx, cy;

	if (cancel == 1) {
		px = active_window->cx;
		py = active_window->cy;
		get_message(0x7eb, lbl1);
		get_message(0x7ec, lbl2);
		if (mouse_on == 1)
			puts_font(active_window, lbl1, 3);
		else
			win_puts(active_window, lbl2, 0 - hilite);
	}
	n = 0;
	i = 0;
	while (avail[i] != -1) {
		if (avail[i] == 1) {
			cx = n / rows * colw + x0;
			cy = n % rows + y0;
			set_cursor(win, cx, cy);
			get_message(first + i, text[n]);
			if (mouse_on == 0 && cancel == 0 && n == sel)
				win_puts(win, text[n], 0 - hilite);
			else
				puts_font(win, text[n], 3);
			map[n] = i;
			set_rect(n, win->x + cx, win->y + cy,
			    strlen(text[n]) + win->x + cx - 1, win->y + cy);
			n++;
		}
		i++;
	}
	set_rect(n, 0xff, 0, 0, 0);
	if (cancel == 1) {
		set_rect(n, active_window->x + px, active_window->y + py,
		    strlen(lbl2) + active_window->x + px - 1, active_window->y + py);
		set_rect(n + 1, 0xff, 0, 0, 0);
	}
	sel = cancel == 1 ? -1 : sel;
	do {
		if (mouse_on == 0) {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				win_puts(active_window, lbl2, 0 - hilite);
			} else {
				set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
				win_puts(win, text[sel], 0 - hilite);
			}
		}
		i = get_choice(menu_keys, click_rects);
		if (by_mouse == 1) {
			sel = i < n ? i : -1;
			i = 5;
		} else
			switch (i) {
			case 1:
				if (sel != -1 && sel - rows >= 0) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel -= rows;
				}
				break;
			case 2:
				if (sel != -1) {
					if (sel % rows > 0) {
						draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
						sel--;
					} else if (cancel == 1) {
						draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
						sel = -1;
					}
				}
				break;
			case 3:
				if (sel != -1 && sel + rows < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel += rows;
				}
				break;
			case 4:
				if (sel == -1) {
					set_cursor(active_window, px, py);
					puts_font(active_window, lbl1, 3);
					sel = 0;
				} else if (sel % rows < rows - 1 && sel + 1 < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel++;
				}
				break;
			}
	} while (i != 5);
	if (sel == -1)
		return -1;
	return map[sel];
}

/* Member n's name in the chooser grid, normal colour. */
member_name(win, n)
struct window *win;
int n;
{
	set_cursor(win, n % 2 * 9 + 2, n / 2 + 1);
	puts_font(win, party[n].name, 3);
}

/* Prompt with message msg and pick a member; with cancel == 1 the
   choice may also be "cancel" (-1). */
choose_member(msg, cancel)
int msg, cancel;
{
	int c;
	struct window *win;
	int sel;
	char lbl1[10];
	char lbl2[10];
	int px, py, x, y;
	register int i;

	if (nparty < 2)
		return 0;
	win = open_window(0, 0x13, 0x13, 5, 0x19, -4, 0, 0);
	win_fill(win, 0x20, 3, 0);
	win_pattern(active_window, 0);
	win_ornament(active_window, 0);
	get_message(msg, msg_buf);
	prompt(msg_buf, cancel == 1 ? 5 : 0);
	redraw_all();
	if (cancel == 1) {
		active_window->cx++;
		px = active_window->cx;
		py = active_window->cy;
		get_message(0x7eb, lbl1);
		get_message(0x7ec, lbl2);
		if (mouse_on == 1)
			puts_font(active_window, lbl1, 3);
		else
			win_puts(active_window, lbl2, -5);
	}
	for (i = 0; i < nparty; i++) {
		x = i % 2 * 9 + 2;
		y = i / 2 + 1;
		set_cursor(win, x, y);
		puts_font(win, party[i].name, 3);
		set_rect(i, win->x + x, win->y + y,
		    strlen(party[i].name) + win->x + x - 1, win->y + y);
	}
	set_rect(nparty, 0xff, 0, 0, 0);
	if (cancel == 1) {
		set_rect(nparty, active_window->x + px, active_window->y + py,
		    strlen(lbl2) + active_window->x + px - 1, active_window->y + py);
		set_rect(nparty + 1, 0xff, 0, 0, 0);
	}
	sel = cancel == 1 ? -1 : 0;
	do {
		if (mouse_on == 0) {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				win_puts(active_window, lbl2, -5);
			} else {
				set_cursor(win, sel % 2 * 9 + 2, sel / 2 + 1);
				win_puts(win, party[sel].name, -5);
			}
		}
		c = get_choice(menu_keys, click_rects);
		if (by_mouse == 1) {
			sel = c < nparty ? c : -1;
			c = 5;
		} else
			switch (c) {
			case 1:
				if (sel != -1 && sel % 2 > 0) {
					member_name(win, sel);
					sel--;
				}
				break;
			case 2:
				if (sel != -1) {
					if (sel - 2 >= 0) {
						member_name(win, sel);
						sel -= 2;
					} else if (cancel == 1) {
						member_name(win, sel);
						sel = -1;
					}
				}
				break;
			case 3:
				if (sel != -1 && sel % 2 < 1 && sel + 1 < nparty) {
					member_name(win, sel);
					sel++;
				}
				break;
			case 4:
				if (sel == -1) {
					set_cursor(active_window, px, py);
					puts_font(active_window, lbl1, 3);
					sel = 0;
				} else if (sel + 2 < nparty) {
					member_name(win, sel);
					sel += 2;
				}
				break;
			}
	} while (c != 5);
	win_pattern(active_window, 0);
	close_window(win, 0);
	return sel;
}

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

init_slot(n, s)
{
	int a, i;

	party[n].slots[s].range = 0;
	party[n].slots[s].poison = 0;
	for (i = 0; i < 8; i++)
		party[n].slots[s].special[i] = 0;
	party[n].slots[s].hit = 0;
	party[n].slots[s].dmg.n = 2;
	party[n].slots[s].dmg.sides = 2;
	party[n].slots[s].dmg.base = 0;
	party[n].slots[s].ways = 0x20;
	a = party[n].skill[9] / 5;
	i = party[n].skill[0x1d] / 5;
	if (party[n].klass == 13 || party[n].klass == 12) {
		party[n].slots[s].dmg.sides = a / 3 + 2;
		party[n].slots[s].ways |= 0x40;
		party[n].slots[s].special[6] = i + 5;
	} else {
		if (a > 0) {
			party[n].slots[s].dmg.sides = a / 4 + 1;
			party[n].slots[s].ways |= 0x40;
		}
		if (i > 0)
			party[n].slots[s].special[6] = i;
	}
}

/* Remove item k from member n, closing the gap. */
remove_item(n, k)
{
	int i, j;

	if (k < 10) {
		for (j = 0; j < 8; j++) {
			if (party[n].equip[j] == k) {
				switch (j) {
				case 0:
				case 1:
					init_slot(n, j);
					break;
				case 2:
					party[n].ac[2] = 0;
					break;
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					party[n].ac[j] = party[n].ac[0];
					break;
				}
				party[n].equip[j] = 0xff;
			}
		}
		party[n].items[k].id = 0;
		party[n].nitems--;
		for (i = k; i < party[n].nitems; i++) {
			party[n].items[i] = party[n].items[i + 1];
			for (j = 0; j < 8; j++)
				if (party[n].equip[j] == i + 1)
					party[n].equip[j] = i;
		}
	} else {
		party[n].nbag--;
		for (i = k; i < party[n].nbag + 10; i++)
			party[n].items[i] = party[n].items[i + 1];
	}
}

/* Use one charge of item k; it is removed when the last is gone. */
use_charge(n, k)
{
	if (party[n].items[k].charges > 0 && --party[n].items[k].charges == 0)
		remove_item(n, k);
}

/* Weight of item k of member n, counting its charges if it is a stack. */
item_weight(k, n)
int k, n;
{
	int q;

	q = 1;
	if (has_charges[party[n].items[k].kind] == 1) {
		q = party[n].items[k].charges;
		if (q < 1)
			q = 1;
	}
	return party[n].items[k].weight * q;
}

/* The meeting itself */

extern char *ltoa();
extern struct dice mkdice();

extern int fight_mon, in_lair, no_escape;	/* who the next fight is against */
extern int cur_facing;			/* position: facing, region, x?, y?, level... */
extern int cur_region, cur_ly, cur_lx, cur_y, cur_x;
extern int cur_event;
extern int school_colors[];

extern int spell_target;

extern int nlist, list[];
extern char list_name[][16];
extern int nwares, ware[], ware_count[], stock[];
extern char ware_name[][16], ware_class[][2], ware_race[][2], ware_sex[];
extern unsigned char ware_kind[], ware_icon[];
extern long ware_price[];

ovmain()
{
	flip_now = -1;
	npc_num = fight_mon;
	npc_main();
	return 0;
}

/* Give cnt pieces of item id to member n, or as many as the record says if cnt is -1;
   -1 = no room. */
give_item(n, id, cnt)
int n, id, cnt;
{
	int i;
	struct itemrec rec;
	struct item *p;
	int slot, j, fresh;

	db_io(1, &rec, id, 0);
	if (cnt == -1)
		cnt = roll(rec.charges);
	fresh = 1;
	slot = party[n].nitems;
	for (i = party[n].nitems - 1; i >= 0; i--)
		if (party[n].items[i].id == id && has_charges[party[n].items[i].kind] == 1
		    && party[n].items[i].charges + cnt <= 250) {
			slot = i;
			fresh = 0;
		}
	if (slot >= 10) {
		fresh = 2;
		slot = party[n].nbag + 10;
		for (i = party[n].nbag - 1; i >= 0; i--) {
			j = i + 10;
			if (party[n].items[j].id == id && has_charges[party[n].items[j].kind] == 1
			    && party[n].items[j].charges + cnt <= 250) {
				slot = j;
				fresh = 0;
			}
		}
		if (slot >= 22)
			return -1;
	}
	p = &party[n].items[slot];
	if (fresh > 0) {
		p->charges = 0;
		if (fresh == 1)
			party[n].nitems++;
		else
			party[n].nbag++;
	}
	p->id = id;
	p->kind = rec.kind;
	p->glyph = rec.glyph;
	p->weight = rec.weight;
	p->charges += cnt;
	p->flags = 0;
	if (rec.flags & 8)
		p->flags |= 4;
	if (rec.flags & 4)
		p->flags |= 8;
	if (rec.flags & 0x10)
		p->flags |= 0x10;
	if (rec.flags & 0x20)
		p->flags |= 0x20;
	if (rec.flags & 2)
		p->flags |= 0x40;
	party[n].load = 0;
	for (i = 0; i < party[n].nitems; i++)
		party[n].load += item_weight(i, n);
	for (i = 0; i < party[n].nbag; i++)
		party[n].load += item_weight(i + 10, n);
	return 0;
}

/* Slot of item id in member n's bags, -1 = none. */
has_item(n, id)
int n, id;
{
	int i;

	for (i = 0; i < party[n].nitems; i++)
		if (party[n].items[i].id == id)
			return i;
	for (i = 0; i < party[n].nbag; i++)
		if (party[n].items[i + 10].id == id)
			return i + 10;
	return -1;
}

open_text()
{
	text_margin = 0;
	text_col = 0;
	text_row = 0;
	win_hide(active_window);
	win_hide(bottom_win);
	text_win = open_window(0, 0x13, 0x28, 5, 0x1e, -1, 0, 1);
}

close_text()
{
	close_window(text_win, 0);
	text_win = 0;
	win_show(active_window);
	win_show(bottom_win);
}

/* Print a line of a story centred; ! skips a line, ^ starts below the line before. */
story_line(s)
char *s;
{
	int x;

	while (*s == '!') {
		s++;
		text_row++;
	}
	x = 19 - (strlen(s) + 1) / 2;
	if (*s == '^') {
		s++;
		x = text_col;
	}
	set_cursor(text_win, x, text_row);
	text_col = x;
	text_row++;
	win_puts(text_win, s, event_color);
}

/* Show the messages from msg on a full screen and wait for a key. Endings 0-2 of
   the game are noted for every member and move the party on. */
story(msg, ending)
int msg, ending;
{
	char buf[80];
	int reopen, blink, i, go;

	text_col = 0;
	text_row = 0;
	reopen = 0;
	if (text_win != 0) {
		close_text();
		reopen = 1;
	}
	text_win = open_window(1, 1, 0x26, 0x17, 0x1e, 1, 0, 1);
	text_bottom = 0x15;
	do {
		get_message(msg, buf);
		if (msg_missing == 0) {
			story_line(buf);
			msg++;
		}
	} while (msg_missing == 0);
	blink = 3;
	i = 0;
	flush_keys();
	go = 1;
	do {
		if (i == 10) {
			i = 0;
			set_cursor(text_win, 0x25, text_bottom);
			if (blink < 2)
				win_putc(text_win, ' ', 1);
			else
				putc_font(text_win, 0x7e, 1);
			blink = (blink + 1) % 4;
		} else {
			i++;
			wait_short();
			wait_short();
		}
		if (any_click())
			go = 0;
		if (key_ready(1) == 1 && read_key(1) == '\r')
			go = 0;
	} while (go != 0);
	close_text();
	if (reopen == 1)
		open_text();
	text_bottom = 4;
	switch (ending) {
	case 0:
	case 1:
	case 2:
		cur_x = 0x89;
		cur_y = 0x97;
		cur_lx = 1;
		cur_ly = 4;
		cur_region = 2;
		game_state_arg = 12;
		cur_facing = 2;
		for (i = 0; i < nparty; i++)
			set_bit(party[i].endings, ending, 1);
		game_state = 6;
		next_state = 0x12;
		return 1;
	case 3:
		return 1;
	}
	return 0;
}

/* Run script n of the npc for member who: 0 = it stopped, 1 = the meeting is over. */
run_script(who, n)
int who, n;
{
	int i, id;
	struct step s[8];
	int j, k, r;
	long amt;
	int m, x;
	int pair[2];

	id = npc.script[n];
	db_io(6, s, id, 0);
	i = 0;
	while (i < 8) {
		switch (s[i].op) {
		case 0:
			return 0;
		case 1:		/* say something */
			if (s[i].b == 0) {
				if (text_win == 0) {
					open_text();
					say_lines(s[i].a);
					close_text();
				} else
					say_lines(s[i].a);
			} else
				show_text(s[i].a, s[i].b - 1);
			break;
		case 2:		/* attack */
			npc_notice(0x605, 1);
			fight_mon = npc.mon;
			in_lair = 1;
			no_escape = 0;
			npc_leaves = 0;
			game_state = 10;
			next_state = 0x12;
			return 1;
		case 3:		/* leave */
			if (s[i].b == 0)
				npc_notice(0x606, 0);
			npc_leaves = 1;
			game_state = 5;
			next_state = 0x12;
			return 1;
		case 4:		/* show picture b in slot a / 256, column a % 256 */
			j = s[i].a / 256;
			k = s[i].a % 256;
			if (s[i].b > 0) {
				load_monster_pic(s[i].b, j);
				grid[0][k] = j;
				pick_frames(j, k);
				anim_cycle();
			} else {
				grid[0][k] = 0;
				anim_cycle();
			}
			break;
		case 5:
			anim_delay(s[i].b);
			break;
		case 6:		/* ask and run the script of the answer */
			if (text_win == 0) {
				open_text();
				r = ask(who, s[i].a, s[i].b);
				close_text();
			} else
				r = ask(who, s[i].a, s[i].b);
			if (r > 1) {
				if (run_script(who, r) == 1)
					return 1;
			} else if (text_win != 0) {
				get_message(s[i].a + 1, msg_buf);
				if (strlen(msg_buf) > 0) {
					say(msg_buf, 5);
					next_line(text_win);
				}
			}
			break;
		case 7:
			wait_enter();
			break;
		case 8:		/* step back and turn around */
			switch (cur_facing) {
			case 0:
				cur_y--;
				break;
			case 1:
				cur_x--;
				break;
			case 2:
				cur_y++;
				break;
			case 3:
				cur_x++;
				break;
			}
			cur_facing = (cur_facing + 2) % 4;
			locate(&cur_lx, &cur_ly, &cur_region, cur_x, cur_y);
			cur_event = events->first[cur_region];
			game_state = 5;
			next_state = 0x12;
			return 1;
		case 9:		/* give item a */
			x = give_item(who, s[i].a, -1);
			k = who;
			for (j = 0; j < nparty && x == -1; j++) {
				x = give_item(j, s[i].a, -1);
				k = j;
			}
			if (x == -1)
				return 0;
			if (s[i].b == 1) {
				get_message(0x60b, msg_buf);
				str_subst(msg_buf, party[k].name, '^');
				notice(msg_buf, 1);
			}
			break;
		case 10:	/* take item a */
			if ((r = has_item(who, s[i].a)) != -1) {
				if (has_charges[party[who].items[r].kind] == 1)
					use_charge(who, r);
				else
					remove_item(who, r);
			}
			break;
		case 11:	/* pay the party */
			amt = (long)s[i].a * s[i].b;
			party[who].gold += amt;
			npc.gold -= amt;
			if (npc.gold < 0)
				npc.gold = 0;
			break;
		case 12:	/* take gold, 0 = all; without enough run script b */
			amt = (long)s[i].a * 10;
			if (amt == 0)
				for (j = 0; j < nparty; j++)
					party[j].gold = 0;
			if (party[who].gold < amt) {
				pool_gold(who);
				if (party[who].gold < amt) {
					if (run_script(who, s[i].b) == 1)
						return 1;
					return 0;
				}
			}
			party[who].gold -= amt;
			npc.gold += amt;
			break;
		case 13:
			break;
		case 14:	/* set event bit a of the map for now */
			if ((r = s[i].a) > 0 && r < 0x4f)
				set_bit(event_bits[game_state_arg], r, s[i].b);
			break;
		case 15:	/* and for good */
			if ((r = s[i].a) > 0 && r < 0x4f) {
				set_bit(event_bits[game_state_arg], r, s[i].b);
				set_bit(scen_hdr.bits[game_state_arg], r, s[i].b);
			}
			break;
		case 16:	/* the same for the npc's own bits */
			if ((r = s[i].a) > 0 && r < 15)
				set_bit(npc_flags, r, s[i].b);
			break;
		case 17:
			if ((r = s[i].a) > 0 && r < 15) {
				set_bit(npc_flags, r, s[i].b);
				set_bit(scen_hdr.npc_bits[npc_num], r, s[i].b);
			}
			break;
		case 18:	/* go on only if the bit is clear */
			if (get_bit(event_bits[game_state_arg], s[i].a) == 1)
				return 0;
			break;
		case 19:	/* set */
			if (get_bit(event_bits[game_state_arg], s[i].a) == 0)
				return 0;
			break;
		case 20:
			if (get_bit(npc_flags, s[i].a) == 1)
				return 0;
			break;
		case 21:
			if (get_bit(npc_flags, s[i].a) == 0)
				return 0;
			break;
		case 22:	/* go on only with item a */
			if (s[i].b == 0)
				x = has_item(who, s[i].a);
			else {
				x = -1;
				for (j = 0; j < nparty && x == -1; j++)
					x = has_item(j, s[i].a);
			}
			if (x == -1)
				return 0;
			break;
		case 23:	/* without */
			if (s[i].b == 0)
				x = has_item(who, s[i].a);
			else {
				x = -1;
				for (j = 0; j < nparty && x == -1; j++)
					x = has_item(j, s[i].a);
			}
			if (x != -1)
				return 0;
			break;
		case 24:	/* go on with chance a */
			if (rnd(100) > s[i].a)
				return 0;
			break;
		case 25:	/* run script b if the bit is clear */
			if (get_bit(event_bits[game_state_arg], s[i].a) == 0)
				if (run_script(who, s[i].b) == 1)
					return 1;
			break;
		case 26:	/* set */
			if (get_bit(event_bits[game_state_arg], s[i].a) == 1)
				if (run_script(who, s[i].b) == 1)
					return 1;
			break;
		case 27:
			if (get_bit(npc_flags, s[i].a) == 0)
				if (run_script(who, s[i].b) == 1)
					return 1;
			break;
		case 28:
			if (get_bit(npc_flags, s[i].a) == 1)
				if (run_script(who, s[i].b) == 1)
					return 1;
			break;
		case 29:	/* run script b with chance a */
			if (rnd(100) < s[i].a)
				if (run_script(who, s[i].b) == 1)
					return 1;
			break;
		case 30:	/* hypnotize the party */
			for (j = 0; j < nparty; j++)
				if (party[j].status == 0) {
					get_message(0x60c, msg_buf);
					str_subst(msg_buf, party[j].name, '^');
					notice(msg_buf, 1);
					party[j].cond[7]++;
					draw_member(j, show_gold);
				}
			break;
		case 31:	/* bite until someone has item f5, then run script b, else a */
			x = s[i].a;
			for (j = 0; j < nparty; j++)
				if (party[j].status < 3) {
					if (has_item(j, 0xf5) != -1) {
						x = s[i].b;
						j = nparty;
					} else {
						get_message(0x60d, msg_buf);
						str_subst(msg_buf, party[j].name, '^');
						notice(msg_buf, 1);
						party[j].hp = rnd(party[j].hp) + 1;
						party[j].maxhp -= rnd(4) + 1;
						if (party[j].maxhp < 1)
							party[j].maxhp = 1;
						if (party[j].hp > party[j].maxhp)
							party[j].hp = party[j].maxhp;
						draw_member(j, show_gold);
					}
				}
			if (run_script(0, x) == 1)
				return 1;
			break;
		case 32:	/* raise attributes a and b, above 8 = any */
			for (j = 0; j < nparty; j++) {
				pair[0] = s[i].a - 1;
				pair[1] = s[i].b - 1;
				for (m = 0; m < 2; m++) {
					x = pair[m];
					if (x >= 0) {
						if (x > 7)
							x = rnd(8);
						if (party[j].stats[x] < 18) {
							party[j].stats[x]++;
							get_message(0x1397, msg_buf);
							get_message(x + 0x13ba, num_buf);
							str_subst(msg_buf, party[j].name, '^');
							str_subst(msg_buf, num_buf, '$');
							notice(msg_buf, 1);
						}
					}
				}
			}
			break;
		case 33:	/* a d 8 stamina less (b > 0) or more */
			r = 0;
			for (j = 0; j < s[i].a; j++)
				r += rnd(8);
			if (s[i].b > 0) {
				party[who].sp -= r;
				if (party[who].sp < 0) {
					party[who].sp = 0;
					party[who].cond[2] = r;
				}
			} else {
				party[who].sp += r;
				if (party[who].sp > party[who].maxsp)
					party[who].sp = party[who].maxsp;
			}
			draw_member(who, show_gold);
			break;
		case 34:	/* run script b */
			if (run_script(who, s[i].b) == 1)
				return 1;
			break;
		case 35:	/* one of b texts */
			show_text(rnd(s[i].b) * 2 + s[i].a, 1);
			break;
		case 36:	/* turn the party */
			cur_facing = s[i].a;
			anim_cycle();
			anim_delay(4);
			break;
		case 37:	/* move it a steps */
			for (j = 0; j < s[i].a; j++) {
				switch (s[i].b) {
				case 0:
					cur_y++;
					break;
				case 1:
					cur_x++;
					break;
				case 2:
					cur_y--;
					break;
				case 3:
					cur_x--;
					break;
				}
				locate(&cur_lx, &cur_ly, &cur_region, cur_x, cur_y);
				cur_event = events->first[cur_region];
				anim_cycle();
				anim_delay(4);
			}
			break;
		case 38:	/* run script b if the member can't act */
			if (can_act(who) == 0)
				if (run_script(who, s[i].b) == 1)
					return 1;
			break;
		case 39:
			return 1;
		case 40:	/* to another map */
			cur_x = 0x81;
			cur_y = 0x84;
			cur_lx = 1;
			cur_ly = 4;
			cur_region = 0;
			cur_facing = 0;
			game_state_arg = 13;
			game_state = 6;
			next_state = 0x12;
			return 1;
		case 41:
			return story(s[i].a, s[i].b);
		case 42:	/* swap item b for a */
			x = -1;
			for (j = 0; j < nparty && x == -1; j++)
				if ((x = has_item(j, s[i].b)) != -1) {
					remove_item(j, x);
					give_item(j, s[i].a, -1);
				}
			break;
		case 43:	/* hold a picture in frame b */
			j = s[i].a / 256;
			k = s[i].a % 256;
			pose[j][k] = s[i].b;
			break;
		case 44:
			hide_part = s[i].b;
			break;
		}
		i++;
	}
}

/* Something happened to the npc: run the script for it, if there is one; 1 = the
   meeting is over. kind: 1 given item a, 2 given gold (a * 256 + b), 3 sold item a,
   4 bought item a, 6 fight, 7 parting, 10 caught stealing. */
npc_event(who, kind, a, b, c)
int who, a;
unsigned char kind, b, c;
{
	int i;
	long amt;

	if (kind == 2) {
		amt = ((long)a << 8) + (long)b;
		gold_given += amt;
	}
	for (i = 0; i < 8; i++) {
		if (npc.ev[i].kind == kind) {
			if (kind == 2) {
				amt = ((long)npc.ev[i].a << 8) + (long)npc.ev[i].b;
				if (amt <= gold_given) {
					gold_given = 0;
					a = run_script(who, npc.ev[i].script);
					return a;
				}
			} else {
				if (kind == 1 && npc.ev[i].a == 0)
					a = 0;
				if ((npc.ev[i].a == a || a == 0)
				    && (npc.ev[i].b == b || b == 0)
				    && (npc.ev[i].c == c || c == 0)) {
					a = run_script(who, npc.ev[i].script);
					return a;
				}
			}
		}
	}
	return 0;
}

str_lower(src, dst)
unsigned char *src, *dst;
{
	while (*dst = *src) {
		if (*dst >= 'A' && *dst <= 'Z')
			*dst += 0x20;
		src++;
		dst++;
	}
}

struct dice
mkdice(n, sides, base)
int n, sides, base;
{
	struct dice d;

	d.n = n;
	d.sides = sides;
	d.base = base;
	return d;
}

/* Move v toward amt: mode 1 lowers a positive v, mode 0 raises a negative one. */
adjust(amt, v, mode)
{
	if (mode == 1) {
		if (v > 0)
			v -= amt;
		else if (0 - amt < v)
			v = 0 - amt;
	} else if (mode == 0) {
		if (v < 0)
			v += amt;
		else if (v < amt)
			v = amt;
	}
	return v;
}

/* Effects of the non-combat spells. */
cast_effect(caster, spell, power, target)
int caster, spell, power, target;
{
	int a, b;

	switch (spell) {
	case 0x35:
		effects[DETECT].time += power * 50;
		effects[DETECT].power = adjust(power * 5 + 0x46, effects[DETECT].power, 0);
		break;
	case 0x44:
		effects[ARMORPLATE].time += power * 35;
		effects[ARMORPLATE].power = adjust((power - 1) / 2 + 1, effects[ARMORPLATE].power, 0);
		break;
	case 0x29:
		effects[BLADE].time += power * 50;
		effects[BLADE].power = adjust((power - 1) / 2 + 1, effects[BLADE].power, 0);
		break;
	case 0x1e:
		effects[LEVITATE].time += power * 5;
		break;
	case 0x26:
		effects[DIRECTION].time += 100 * power;
		break;
	case 0x46:
		effects[SCREEN].time += power * 50;
		effects[SCREEN].power = adjust(power * 5, effects[SCREEN].power, 0);
		break;
	case 0xa:
		a = roll(mkdice(power * 2, 8, power));
		party[target].sp += a;
		if (party[target].sp > party[target].maxsp)
			party[target].sp = party[target].maxsp;
		draw_member(target, show_gold);
		break;
	case 0xf:
		a = party[target].cond[3] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[3] = a;
		draw_member(target, show_gold);
		break;
	case 0x1a:
		a = party[target].poison - power;
		if (a <= 0) {
			a = 0;
			party[target].cond[5] = 0;
		}
		party[target].poison = a;
		a = party[target].cond[5] - power * 5;
		if (a <= 0) {
			a = 0;
			party[target].poison = 0;
		}
		party[target].cond[5] = a;
		draw_member(target, show_gold);
		break;
	case 0x2e:
		if (party[target].status == 2 && power * 3 > 0x15 - party[target].stats[3]) {
			party[target].stats[3]--;
			if (rnd(0x15) > party[target].stats[3]) {
				party[target].status = 3;
				party[target].hp = 0;
				party[target].sp = 0;
			} else
				party[target].status = 0;
		}
		draw_member(target, show_gold);
		break;
	case 0x39:
		a = party[target].cond[7] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[7] = a;
		draw_member(target, show_gold);
		break;
	case 0x33:
		for (b = 1; b <= 9; b++)
			if (b == 1 || b == 2 || b == 4 || b == 8 || b == 9) {
				a = party[target].cond[b] - power * 2;
				if (a < 0)
					a = 0;
				party[target].cond[b] = a;
			}
		draw_member(target, show_gold);
		break;
	case 0x40:
		a = roll(mkdice(power, 7, power));
		party[target].hp += a;
		if (party[target].hp > party[target].maxhp)
			party[target].hp = party[target].maxhp;
		draw_member(target, show_gold);
		break;
	case 0x4d:
		if (party[target].status == 3 && power * 3 > 0x12 - party[target].stats[3]) {
			party[target].stats[3]--;
			party[target].status = 0;
			party[target].hp = 1;
			party[target].sp = party[target].maxsp / 10;
			party[target].lives++;
		}
		draw_member(target, show_gold);
		break;
	case 0x50:
		a = roll(mkdice(power, 8, power));
		party[caster].sp += a;
		if (party[caster].sp > party[caster].maxsp)
			party[caster].sp = party[caster].maxsp;
		a = roll(mkdice(power, 2, 0));
		party[caster].hp += a;
		if (party[caster].hp > party[caster].maxhp)
			party[caster].hp = party[caster].maxhp;
		draw_member(caster, show_gold);
		break;
	case 0x51:
		for (a = 0; a < 6; a++) {
			b = roll(mkdice(power, 10, 0));
			party[caster].mana[a].cur += b;
			if (party[caster].mana[a].cur > party[caster].mana[a].max)
				party[caster].mana[a].cur = party[caster].mana[a].max;
		}
		draw_member(caster, show_gold);
		break;
	case 0x32:	/* charm */
		a = power * 10 + (party[caster].level - npc.level) * 5 + 25;
		if (npc.flags & 4 || rnd(100) > a)
			npc_notice(0x608, 0);
		else {
			npc_notice(0x607, 0);
			charm += roll(mkdice(power * 2, 6, power * 2));
		}
		break;
	case 0x38:	/* mind read */
		if (npc.flags & 8 || rnd(party[caster].level / 2 + power * 3) < npc.level)
			get_message(0x609, num_buf);
		else {
			pick_rumor(rumor, 1);
			get_message(0x60a, num_buf);
			str_subst(num_buf, rumor, '^');
		}
		notice(num_buf, 0);
		anim_delay(text_delay);
		break;
	}
}

put_char(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	win_putc(win, c, 5);
}

put_glyph(win, x, y, c)
struct window *win;
int x, y;
unsigned char c;
{
	set_cursor(win, x, y);
	putc_font(win, c, 2);
}

/* Draw slot k of the 3x3 grid (-1 is the centre). */
draw_slot(win, k)
struct window *win;
int k;
{
	if (k == -1)
		put_glyph(win, 0xd, 3, 0x22);
	else
		put_glyph(win, k / 3 * 6 + 1, k % 3 * 2 + 1, k + 0x23);
}

draw_frame(win, flush)
struct window *win;
int flush;
{
	register int i;

	win_fill(win, 0x20, 3, 0);
	win_hide(win);
	put_glyph(win, 1, 0, 0x45);
	for (i = 1; i < 4; i++)
		put_glyph(win, 1, i, 0x47);
	put_glyph(win, 1, 4, 0x46);
	win_show(win);
	if (flush)
		win_draw(win);
}

struct grid {
	unsigned char w;
	char f1[15];
	char cell[1][2];
};

put_cell(g, x, y, c)
struct grid *g;
int x, y;
char c;
{
	g->cell[g->w * y + x][0] = c;
}

struct seg { unsigned char x, y, c, n; };	/* n: length, +128 vertical */
extern struct seg frame_segs[];

/* Draw the 49 line segments of the compass frame. */
draw_shape(win)
struct window *win;
{
	int len, dir;
	register int i, k;

	for (k = 0; k < 49; k++) {
		len = frame_segs[k].n % 128;
		dir = frame_segs[k].n / 128;
		if (len == 0)
			put_cell(win, frame_segs[k].x, frame_segs[k].y, frame_segs[k].c);
		else if (dir == 0)
			for (i = frame_segs[k].x; i < len; i++)
				put_cell(win, i, frame_segs[k].y, frame_segs[k].c);
		else
			for (i = frame_segs[k].y; i < len; i++)
				put_cell(win, frame_segs[k].x, i, frame_segs[k].c);
	}
}

/* The member's attribute panel. */
draw_stats(win, n)
struct window *win;
int n;
{
	register int i;

	win_hide(win);
	win_fill(win, 0, 1, 0);
	draw_shape(win);
	put_glyph(win, 1, 1, 0x23);
	put_glyph(win, 1, 3, 0x24);
	put_glyph(win, 1, 5, 0x25);
	put_glyph(win, 7, 1, 0x26);
	put_glyph(win, 7, 3, 0x27);
	put_glyph(win, 7, 5, 0x28);
	put_glyph(win, 0xd, 3, 0x22);
	for (i = 0; i < 6; i++) {
		set_cursor(win, i < 3 ? 3 : 9, i % 3 * 2 + 1);
		print_int(win, party[n].mana[i].cur, 3, school_colors[i]);
	}
	for (i = 0; i < 6; i++)
		put_char(win, i + 0xf, 3, i + 0x18);
	set_cursor(win, 0xd, 5);
	print_message(0xf75, win, 0x12);
	set_cursor(win, 0xd, 6);
	for (i = 0; i < 4; i++)
		putc_font(win, 0x20, 3);
	win_show(win);
	win_draw(win);
}

/* List the spells of a school that member n knows; returns the count. */
known_spells(n, school, out)
int n, school, *out;
{
	int cnt;
	register int i;

	cnt = 0;
	for (i = 0; i < 0x52; i++)
		if (spells[i].school == school && get_bit(party[n].spells, i) == 1) {
			out[cnt] = i;
			cnt++;
		}
	return cnt;
}

/* Five lines of a spell list around entry pos; the middle one is highlighted. */
draw_spell_list(win, unused, c, pos, active, cnt, list)
struct window *win;
int unused, c, pos, active, cnt, *list;
{
	register int i;

	draw_frame(win, 0);
	win_hide(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < cnt) {
			set_cursor(win, 2, i + 2);
			print_message(list[pos + i] + 0xfa0, win,
			    active == 1 && i == 0 ? school_colors[c] : 0x12);
			if (active == 1 && i == 0)
				while (win->cx < 0x11)
					win_putc(win, 0x20, school_colors[c]);
		}
	}
	win_show(win);
	win_draw(win);
}

/* Pick a school, a spell and a power level for member n.
 * Returns power * 256 + spell, or -1. */
choose_spell(unused0, n)
struct window *unused0;
int n;
{
	struct window *win1, *win2;
	int c, u1, cnt;
	int list[20];
	int spell, power, maxpow, pos, back, u2, school, cost, u3, u4, redraw;
	int x, y;

	win1 = open_window(0, 0x12, 0x17, 7, 0x19, -1, 0, 0);
	win2 = open_window(0x16, 0x13, 0x12, 6, 0x1a, -5, 0, 0);
	draw_stats(win1, n);
	draw_frame(win2, 1);
	school = 0;
	for (c = 0; c < 6; c++) {
		x = c / 3 * 6 + 1;
		y = c % 3 * 2 + 1;
		set_rect(c, win1->x + x, win1->y + y, win1->x + x, win1->y + y);
	}
	set_rect(6, win1->x + 0xd, win1->y + 3, win1->x + 0xd, win1->y + 3);
	do {
		set_rect(7, 0xff, 0, 0, 0);
		redraw = 1;
		flip_win = win1;
		do {
			if (redraw == 1) {
				flip_now = 1;
				if (school == -1) {
					flip_x = 0xd;
					flip_y = 3;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(0xf74, win1, 9);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = -1;
					draw_frame(win2, 1);
				} else {
					flip_x = school / 3 * 6 + 1;
					flip_y = school % 3 * 2 + 1;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(school + 0xf6e, win1, school_colors[school]);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = known_spells(n, school, list);
					draw_spell_list(win2, n, school, 0, 0, cnt, list);
				}
				flip_text[1][0] = 'c';
				flip_text[1][1] = 0;
				flip_color[1] = 5;
				flip_text[0][0] = school + 0x23;
				flip_text[0][1] = 0;
				flip_color[0] = 0x11;
				redraw = 0;
			}
			c = get_choice(menu_keys, click_rects);
			if (by_mouse == 1) {
				if (c == school)
					c = 5;
				else {
					draw_slot(win1, school);
					if (c < 6) {
						school = c;
						c = 0;
					} else {
						school = -1;
						c = 5;
						cnt = -1;
					}
				}
				redraw = 1;
			} else
				switch (c) {
				case 1:
					if (school == -1) {
						draw_slot(win1, school);
						school = 4;
						redraw = 1;
					} else if (school - 3 >= 0) {
						draw_slot(win1, school);
						school -= 3;
						redraw = 1;
					}
					break;
				case 2:
					if (school != -1 && school % 3 > 0) {
						draw_slot(win1, school);
						school--;
						redraw = 1;
					}
					break;
				case 3:
					if (school != -1) {
						draw_slot(win1, school);
						redraw = 1;
						if (school + 3 < 6)
							school = school + 3;
						else
							school = -1;
					}
					break;
				case 4:
					if (school != -1 && school % 3 + 1 < 3) {
						draw_slot(win1, school);
						school++;
						redraw = 1;
					}
					break;
				}
		} while (c != 5 || cnt == 0);
		if (school == -1) {
			flip_now = -1;
			close_window(win1, 0);
			close_window(win2, 0);
			return -1;
		}
		draw_slot(win1, school);
		pos = 0;
		back = 0;
		flip_win = win2;
		flip_x = 2;
		flip_y = 2;
		strcpy(flip_text[0], "               ");
		flip_color[0] = 0;
		set_rect(7, win2->x + 1, win2->y, win2->x + 1, win2->y);
		set_rect(8, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
		set_rect(9, win2->x + 2, win2->y + 2, win2->x + 0x13, win2->y + 2);
		set_rect(10, 0xff, 0, 0, 0);
		do {
			flip_now = 1;
			get_message(list[pos] + 0xfa0, flip_text[1]);
			flip_color[1] = school_colors[school];
			draw_spell_list(win2, n, school, pos, 1, cnt, list);
			cost = spells[list[pos]].cost;
			set_cursor(win1, 0x12, 5);
			if (party[n].mana[school].cur < cost)
				win_puts(win1, "***", school_colors[school]);
			else
				print_int(win1, cost, 3, school_colors[school]);
			c = get_choice(menu_keys, click_rects);
			if (by_mouse == 1)
				switch (c) {
				case 0:
				case 1:
				case 2:
				case 3:
				case 4:
				case 5:
					school = c;
					c = 1;
					break;
				case 6:
					flip_now = -1;
					close_window(win1, 0);
					close_window(win2, 0);
					return -1;
				case 7:
					c = 2;
					break;
				case 8:
					c = 4;
					break;
				case 9:
					c = 5;
					break;
				}
			switch (c) {
			case 1:
				back = 1;
				break;
			case 2:
				if (pos > 0)
					pos--;
				break;
			case 4:
				if (pos + 1 < cnt)
					pos++;
				break;
			}
		} while (c != 5 && back != 1);
	} while (back == 1);
	spell = list[pos];
	draw_frame(win2, 0);
	win_hide(win2);
	set_cursor(win2, 2, 2);
	print_message(spell + 0xfa0, win2, 0x12);
	win_show(win2);
	win_draw(win2);
	flip_win = win1;
	power = 1;
	maxpow = party[n].level - spells[spell].lvl + 1;
	maxpow = maxpow < 1 ? 1 : maxpow > 6 ? 6 : maxpow;
	for (c = 0; c < maxpow; c++)
		set_rect(c, win1->x + c + 0xf, win1->y + 3, win1->x + c + 0xf, win1->y + 3);
	set_rect(maxpow, win1->x + 0xd, win1->y + 3, win1->x + 0xd, win1->y + 3);
	set_rect(maxpow + 1, 0xff, 0, 0, 0);
	redraw = 1;
	do {
		cost = spells[spell].cost * power;
		if (redraw == 1) {
			redraw = 0;
			flip_now = 1;
			if (power == 0) {
				flip_x = 0xd;
				flip_y = 3;
				flip_text[1][0] = 'c';
				flip_text[1][1] = 0;
				flip_color[1] = 5;
				flip_text[0][0] = 0x22;
				flip_text[0][1] = 0;
				flip_color[0] = 0x11;
				clear_lines(win1, 0xd, 1, 0x14, 1);
				set_cursor(win1, 0xd, 1);
				print_message(0xf74, win1, 9);
				clear_lines(win1, 0x12, 5, 0x14, 5);
			} else {
				flip_x = power + 0xe;
				flip_y = 3;
				flip_text[1][0] = power + 0x17;
				flip_text[1][1] = 0;
				flip_color[1] = 7;
				flip_text[0][0] = 0x20;
				flip_text[0][1] = 0;
				flip_color[0] = 0;
				set_cursor(win1, 0x12, 5);
				if (party[n].mana[school].cur < cost)
					win_puts(win1, "***", school_colors[school]);
				else
					print_int(win1, cost, 3, school_colors[school]);
			}
		}
		c = get_choice(menu_keys, click_rects);
		if (by_mouse == 1) {
			if (c + 1 == power)
				c = 5;
			else {
				set_cursor(win1, power + 0xe, 3);
				win_putc(win1, (unsigned char)(power + 0x17), 5);
				power = c < maxpow ? c + 1 : 0;
				c = power == 0 ? 5 : 0;
			}
			redraw = 1;
		} else
			switch (c) {
			case 1:
				if (power > 0) {
					set_cursor(win1, power + 0xe, 3);
					win_putc(win1, (unsigned char)(power + 0x17), 5);
					power--;
					redraw = 1;
				}
				break;
			case 3:
				if (power == 0) {
					draw_slot(win1, -1);
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(school + 0xf6e, win1, school_colors[school]);
					power = 1;
					redraw = 1;
				} else if (power < maxpow) {
					set_cursor(win1, power + 0xe, 3);
					win_putc(win1, (unsigned char)(power + 0x17), 5);
					power++;
					redraw = 1;
				}
				break;
			}
	} while (c != 5 || party[n].mana[school].cur < cost);
	flip_now = -1;
	close_window(win1, 0);
	close_window(win2, 0);
	if (power == 0)
		return -1;
	if (spells[spell].target == 1) {
		redraw_all();
		if ((spell_target = choose_member(0x7ee, 1)) == -1)
			return -1;
	}
	return (power << 8) + spell;
}

/* Bring the npc in: picture, music and sound. */
npc_enter()
{
	load_monster_pic(npc.pic, 4);
	grid[0][0] = 4;
	pick_frames(4, 0);
	if (npc.music >= 14) {
		if (npc.music != cur_music)
			load_music(npc.music);
		npc_sound = 14;
	} else if (npc.music > 0)
		npc_sound = npc.music;
	else
		npc_sound = 0;
	slide_npc(0);
}

/* Draw five of member n's items in win around number pos of list; active: light that up. */
draw_items(win, n, pos, active)
struct window *win;
int n, pos, active;
{
	int k;
	register int i;

	draw_frame(win, 0);
	win_hide(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < nlist) {
			set_cursor(win, 2, i + 2);
			k = list[pos + i];
			if (active == 1 && i == 0) {
				win_puts(win, list_name[k], 3);
				if (has_charges[party[n].items[k].kind] == 1) {
					pad_to(win, 0xf, 3);
					print_int(win, party[n].items[k].charges, 3, 1);
				} else
					pad_to(win, 0x12, 3);
			} else {
				puts_font(win, list_name[k], 3);
				if (has_charges[party[n].items[k].kind] == 1) {
					set_cursor(win, 0xf, i + 2);
					print_int(win, party[n].items[k].charges, 3, 0x12);
				}
			}
			set_cursor(win, 0x12, i + 2);
			putc_font(win, (unsigned char)(party[n].items[k].glyph + 1), 4);
		}
	}
	win_show(win);
	win_draw(win);
}

/* Add item slot k of member n to the list. */
list_item(n, k)
int n, k;
{
	struct itemrec rec;

	db_io(1, &rec, party[n].items[k].id, 0);
	strcpy(list_name[k], rec.name);
	list[nlist] = k;
	nlist++;
}

/* Let member n pick an item under the heading msg, starting at slot pos;
   returns the slot, -1 = exit. */
pick_item(win, n, msg, pos)
struct window *win;
int n, msg, pos;
{
	int c;
	char name[8];
	struct window *win2;
	char lbl[10];
	int done, unused, sel;

	win_fill(win, 0x20, 3, 0);
	win2 = open_window(0x14, 0x13, 0x14, 5, 0x14, -5, 0, 0);
	win_fill(win2, 0x20, 3, 0);
	str_lower(party[n].name, name);
	get_message(0x5e4, msg_buf);
	str_subst(msg_buf, name, '$');
	prompt(msg_buf, 0);
	win_ornament(bottom_win, 0);
	win_hide(win);
	set_cursor(win, 2, 1);
	print_message(msg, win, 0x12);
	get_message(0x7f3, lbl);
	set_cursor(win, 7, 3);
	puts_font(win, lbl, 3);
	win_show(win);
	draw_frame(win2, 0);
	sel = 0;
	nlist = 0;
	for (c = 0; c < party[n].nitems; c++) {
		list_item(n, c);
		if (pos == c)
			sel = nlist - 1;
	}
	for (c = 0; c < party[n].nbag; c++) {
		list_item(n, c + 10);
		if (c + 10 == pos)
			sel = nlist - 1;
	}
	pos = sel;
	if (pos >= nlist)
		pos = nlist - 1;
	redraw_all();
	done = 0;
	set_rect(0, win2->x + 2, win2->y + 2, win2->x + 0x10, win2->y + 2);
	set_rect(1, win2->x + 1, win2->y, win2->x + 1, win2->y);
	set_rect(2, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
	set_rect(3, win->x + 7, win->y + 3, strlen(lbl) + win->x + 7 - 1, win->y + 3);
	set_rect(4, 0xff, 0, 0, 0);
	do {
		if (done == 1) {
			set_cursor(win, 7, 3);
			win_puts(win, lbl, -3);
			draw_items(win2, n, pos, 0);
		} else {
			set_cursor(win, 7, 3);
			puts_font(win, lbl, 3);
			draw_items(win2, n, pos, 1);
		}
		c = get_choice(menu_keys, click_rects);
		if (by_mouse == 1)
			switch (c) {
			case 0:
				c = 5;
				break;
			case 1:
				c = 2;
				break;
			case 2:
				c = 4;
				break;
			case 3:
				done = 1;
				c = 5;
				break;
			}
		switch (c) {
		case 1:
			if (done != 1)
				done = 1;
			break;
		case 2:
			if (done == 1)
				done = 0;
			else if (pos > 0)
				pos--;
			break;
		case 3:
			if (done == 1)
				done = 0;
			break;
		case 4:
			if (done == 1)
				done = 0;
			else if (pos + 1 < nlist)
				pos++;
			break;
		}
	} while (c != 5);
	close_window(win2, 0);
	if (done == 1)
		return -1;
	return list[pos];
}

/* Let member n use an item on the party or the npc. */
use_item(win, n)
struct window *win;
int n;
{
	int k, spell, power;
	struct itemrec rec;

	if ((k = pick_item(win, n, 0x5ec, 0)) != -1) {
		db_io(1, &rec, party[n].items[k].id, 0);
		if (rec.spell != 0) {
			power = rec.spell / 256;
			spell = rec.spell % 256;
			if (spells[spell].target == 1) {
				redraw_all();
				if ((spell_target = choose_member(0x7f0, 1)) == -1)
					spell = -1;
			}
			if (spell != -1) {
				use_charge(n, k);
				cast_effect(n, spell, power, spell_target);
			}
		}
	}
}

cast_menu(win, n)
struct window *win;
int n;
{
	int spell, power;

	win_fill(win, 0x20, 3, 0);
	spell = choose_spell(win, n);
	flip_now = -1;
	if (spell != -1) {
		power = spell / 256;
		spell = spell % 256;
		party[n].mana[spells[spell].school].cur -= spells[spell].cost * power;
		cast_effect(n, spell, power, spell_target);
		party[n].sp -= rnd(power) + spells[spell].lvl + power;
		if (party[n].sp < 0) {
			party[n].sp = 0;
			party[n].cond[2] = rnd(6) + 6;
		}
		draw_member(n, show_gold);
	}
}

/* Draw five of the npc's wares around number pos, with price and whether member n can
   use them. */
draw_wares(win, n, pos, active)
struct window *win;
int n, pos, active;
{
	int i, k;

	draw_frame(win, 0);
	win_hide(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < nwares) {
			set_cursor(win, 2, i + 2);
			k = ware[pos + i];
			if (active == 1 && i == 0) {
				win_puts(win, ware_name[k], 3);
				if (has_charges[ware_kind[k]] == 1) {
					pad_to(win, 0xf, 3);
					print_int(win, ware_count[k], 3, 1);
				} else
					pad_to(win, 0x12, 3);
			} else {
				puts_font(win, ware_name[k], 3);
				if (has_charges[ware_kind[k]] == 1) {
					set_cursor(win, 0xf, i + 2);
					print_int(win, ware_count[k], 3, 0x12);
				}
			}
			set_cursor(win, 0x13, i + 2);
			putc_font(win, (unsigned char)(ware_icon[k] + 1), 4);
			win->cx++;
			if (get_bit(ware_class[k], party[n].klass) == 0
			    || get_bit(ware_race[k], party[n].race) == 0
			    || get_bit(&ware_sex[k], party[n].sex) == 0)
				print_message(0x61f, win, 0x12);
			else
				print_message(ware_kind[k] + 0x60e, win, 0x12);
			win->cx = 0x20;
			print_long(win, ware_price[k], 7, 0x12);
		}
	}
	win_show(win);
	win_draw(win);
}

/* Collect the stock still for sale. */
list_wares()
{
	int i;

	nwares = 0;
	for (i = 0; i < 30; i++)
		if (stock[i] > 0) {
			ware[nwares] = i;
			nwares++;
		}
}

price_wares()
{
	int j;
	struct itemrec rec;
	int i, k;

	for (i = 0; i < nwares; i++) {
		k = ware[i];
		db_io(1, &rec, stock[k], 0);
		strcpy(ware_name[k], rec.name);
		ware_kind[k] = rec.kind;
		ware_count[k] = rec.charges.n * rec.charges.sides + rec.charges.base;
		if (has_charges[rec.kind] == 1)
			rec.price = ware_count[k] * rec.price;
		ware_price[k] = npc.sell_pct * rec.price / 100;
		ware_icon[k] = rec.glyph;
		for (j = 0; j < 2; j++) {
			ware_class[k][j] = rec.classes[j];
			ware_race[k][j] = rec.races[j];
		}
		ware_sex[k] = rec.sexes;
	}
}

/* Let member n pick one of the wares; returns its number, -1 = exit. */
pick_ware(win, n, pos)
struct window *win;
int n, pos;
{
	int c, done;
	char lbl1[10];
	char lbl2[10];
	int px, py;

	px = 12;
	py = 0;
	win_hide(active_window);
	win_pattern(active_window, 0);
	get_message(0x5e5, msg_buf);
	set_cursor(active_window, 2, 0);
	puts_font(active_window, msg_buf, 3);
	win_show(active_window);
	win_draw(active_window);
	win_draw(bottom_win);
	get_message(0x5e2, lbl1);
	get_message(0x5e3, lbl2);
	list_wares();
	if (nwares <= 0)
		return -1;
	if (pos >= nwares)
		pos = nwares - 1;
	done = 0;
	set_rect(0, win->x + 2, win->y + 2, win->x + 0x10, win->y + 2);
	set_rect(1, win->x + 1, win->y, win->x + 1, win->y);
	set_rect(2, win->x + 1, win->y + 4, win->x + 1, win->y + 4);
	set_rect(3, active_window->x + px, active_window->y + py,
	    strlen(lbl1) + active_window->x + px - 1, active_window->y + py);
	set_rect(4, 0xff, 0, 0, 0);
	do {
		if (done == 1) {
			set_cursor(active_window, px, py);
			win_puts(active_window, lbl2, -3);
			draw_wares(win, n, pos, 0);
		} else {
			set_cursor(active_window, px, py);
			puts_font(active_window, lbl1, 3);
			draw_wares(win, n, pos, 1);
		}
		c = get_choice(menu_keys, click_rects);
		if (by_mouse == 1)
			switch (c) {
			case 0:
				c = 5;
				break;
			case 1:
				c = 2;
				break;
			case 2:
				c = 4;
				break;
			case 3:
				done = 1;
				c = 5;
				break;
			}
		switch (c) {
		case 1:
			if (done != 1)
				done = 1;
			break;
		case 2:
			if (done == 1)
				done = 0;
			else if (pos > 0)
				pos--;
			break;
		case 3:
			if (done == 1)
				done = 0;
			break;
		case 4:
			if (done == 1)
				done = 0;
			else if (pos + 1 < nwares)
				pos++;
			break;
		}
	} while (c != 5);
	if (done == 1)
		return -1;
	return pos;
}

/* Beep and show message msg in the top line for a while. */
refuse(msg)
int msg;
{
	win_pattern(active_window, 1);
	get_message(msg, msg_buf);
	center_text(active_window, msg_buf, 0, 0x12);
	play_sound(0);
	anim_delay(text_delay);
	win_pattern(active_window, 1);
}

buy(n, pos)
int n, pos;
{
	int k, id;

	k = ware[pos];
	id = stock[k];
	if (party[n].gold < ware_price[k]) {
		refuse(0x5df);
		return;
	}
	if (give_item(n, id, ware_count[k]) == -1)
		refuse(0x5e1);
	else {
		party[n].gold -= ware_price[k];
		stock[k] = 0;
		draw_member(n, show_gold);
		npc_event(n, 4, id, 0, 0);
	}
}

buy_menu(n)
int n;
{
	struct window *win;
	int pos;

	win = open_window(0, 0x13, 0x28, 5, 0x19, -1, 0, 0);
	win_fill(win, 0x20, 3, 0);
	win_pattern(bottom_win, 0);
	pos = 0;
	while ((pos = pick_ware(win, n, pos)) != -1)
		buy(n, pos);
	win_ornament(bottom_win, 0);
	close_window(win, 0);
}

/* Offer item slot k of member n to the npc; 1 = the meeting is over. */
sell(win, n, k)
struct window *win;
int n, k;
{
	int r, c;
	struct itemrec rec;
	int full, cnt, id;
	int avail[5];

	r = 0;
	id = party[n].items[k].id;
	db_io(1, &rec, id, 0);
	full = rec.charges.n * rec.charges.sides + rec.charges.base;
	if (full < 1)
		full = 1;
	cnt = party[n].items[k].charges;
	if (cnt < 1)
		cnt = 1;
	if (has_charges[rec.kind] == 1)
		rec.price = cnt * rec.price;
	else
		rec.price = rec.price * 100 / full * cnt / 100;
	rec.price = npc.buy_pct * rec.price / 100;
	if (rec.flags & 2 && id != npc.wants[0] && id != npc.wants[1]) {
		refuse(0x5f9);
		return r;
	}
	if (rec.price <= 0 && id != npc.wants[0]) {
		refuse(0x5ee);
		return r;
	}
	if (party[n].items[k].flags & 1) {
		refuse(0x5f8);
		return r;
	}
	get_message(0x5f5, msg_buf);
	ltoa(rec.price, num_buf);
	str_subst(msg_buf, num_buf, '$');
	win_fill(win, 0x20, 3, 0);
	win_draw(win);
	set_cursor(win, 10 - (strlen(msg_buf) + 1) / 2, 1);
	puts_font(win, msg_buf, 3);
	for (c = 0; c <= 1; c++)
		avail[c] = 1;
	avail[2] = -1;
	c = menu(win, 0x5f6, avail, 6, 3, 5, 1, 5, 0, 1);
	if (c == 0) {
		id = party[n].items[k].id;
		remove_item(n, k);
		party[n].gold += rec.price;
		draw_member(n, show_gold);
		r = npc_event(n, 3, id, 0, 0);
	}
	return r;
}

sell_menu(win, n)
struct window *win;
int n;
{
	int k;

	k = 0;
	while ((k = pick_item(win, n, 0x5ed, k)) != -1)
		if (sell(win, n, k) == 1)
			return 1;
	return 0;
}

/* Let member n give gold, then an item; both make the npc like the member more.
   1 = the meeting is over. */
give(win, n)
struct window *win;
int n;
{
	int x, r, k, id;
	char buf[15];
	int px, py;
	long amt;
	struct itemrec rec;

	r = 0;
	do {
		win_fill(win, 0x20, 3, 0);
		win_hide(win);
		set_cursor(win, 5, 1);
		print_message(0x62d, win, 0x12);
		set_cursor(win, 2, 3);
		print_message(0x62e, win, 0x12);
		px = win->cx;
		py = win->cy;
		setmem(buf, 9, ' ');
		buf[9] = 0;
		win_puts(win, buf, 1);
		win_show(win);
		redraw_all();
		set_cursor(win, px, py);
		read_line(win, buf, 8, 5, 1);
		amt = 0;
		if (buf[0] != 0) {
			amt = atol(buf);	/* bug: not declared long, so at most 32767 */
			if (amt >= 0 && party[n].gold >= amt) {
				party[n].gold -= amt;
				npc.gold += amt;
				x = party[n].react[npc_num] + amt / 10 / npc.level;
				if (x > 100)
					x = 100;
				party[n].react[npc_num] = x;
			} else {
				amt = -1;
				play_sound(0);
			}
		}
	} while (amt == -1);
	draw_member(n, show_gold);
	npc_event(n, 2, (int)(amt / 256), (unsigned char)(amt % 256), 0);
	if ((k = pick_item(win, n, 0x62c, 0)) != -1) {
		if (party[n].items[k].flags & 1) {
			refuse(0x5f8);
			return;
		}
		id = party[n].items[k].id;
		db_io(1, &rec, id, 0);
		if (rec.flags & 2 && id != npc.wants[0] && id != npc.wants[1]) {
			refuse(0x5f9);
			return;
		}
		x = party[n].react[npc_num] + rec.price / 20 / npc.level;
		if (x > 100)
			x = 100;
		party[n].react[npc_num] = x;
		remove_item(n, k);
		draw_member(n, show_gold);
		refuse(0x5e0);
		r = npc_event(n, 1, id, 0, 0);
	}
	return r;
}

/* Menu position of item idx in avail[] (counting only available items). */
menu_pos(avail, idx)
int *avail, idx;
{
	int i, n;

	i = 0;
	n = 0;
	while (i != idx) {
		if (avail[i] == -1)
			return 0;
		if (avail[i] == 1)
			n++;
		i++;
	}
	return n;
}

trade(n)
int n;
{
	int unused, c;
	int avail[10];
	struct window *win;
	char name[8];
	char text[20];

	for (c = 0; c <= 3; c++)
		avail[c] = 1;
	if (npc.flags & 2) {
		avail[0] = 0;
		avail[1] = 0;
	}
	avail[4] = -1;
	c = 0;
	win = open_window(0, 0x13, 0x13, 5, 0x14, -4, 0, 0);
	get_message(0x5e4, text);
	str_lower(party[n].name, name);
	str_subst(text, name, '$');
	show_gold = 1;
	do {
		list_wares();
		if (nwares <= 0)
			avail[0] = 0;
		draw_member(n, show_gold);
		win_fill(win, 0x20, 3, 0);
		prompt(text, 0);
		redraw_all();
		c = menu(win, 0x5f0, avail, 4, 1, 7, 2, 5, 0, menu_pos(avail, c));
		switch (c) {
		case 0:
			buy_menu(n);
			break;
		case 1:
			if (sell_menu(win, n) == 1)
				c = 3;
			break;
		case 2:
			if (give(win, n) == 1)
				c = 3;
			break;
		}
	} while (c != 3);
	close_window(win, 0);
	show_gold = 0;
	draw_member(n, show_gold);
}

/* Member n tries to steal from the npc; each try makes the next harder. */
steal(n)
int n;
{
	int x, r;
	int amt, k, slot, id;

	x = (party[n].level - npc.level) * 5 + party[n].skill[0xe] / 2;
	if (party[n].klass == 3)
		x += party[n].stats[4] * 2;
	else if (party[n].klass == 4 || party[n].klass == 6 || party[n].klass == 13)
		x += party[n].stats[4];
	x = party[n].stats[6] + (party[n].react[npc_num] + charm) / 4 + x - 10;
	if (x < 0)
		x = 0;
	if (x > 95)
		x = 95;
	r = rnd(100) + steal_heat;
	steal_heat = rnd(10) + steal_heat + 5;
	get_message(party[n].sex + 0x622, msg_buf);
	str_subst(msg_buf, party[n].name, '^');
	notice(msg_buf, 0);
	if (r < x) {
		list_wares();
		if (nwares <= 0 || rnd(100) < 20) {
			amt = rnd(100) * npc.level;
			if (amt > npc.gold)
				amt = npc.gold;
			npc.gold -= amt;
			party[n].gold += amt;
			get_message(0x626, msg_buf);
		} else {
			k = rnd(nwares);
			slot = ware[k];
			id = stock[slot];
			if (give_item(n, id, ware_count[slot]) == -1)
				get_message(0x627, msg_buf);
			else {
				get_message(0x625, msg_buf);
				stock[slot] = 0;
			}
		}
	} else if (x * 2 < r || r >= 95) {
		get_message(0x628, msg_buf);
		str_subst(msg_buf, party[n].name, '^');
		notice(msg_buf, 1);
		amt = party[n].react[npc_num] - (rnd(25) + 25);
		if (amt < -100)
			amt = -100;
		party[n].react[npc_num] = amt;
		npc_event(n, 10, 0, 0, 0);
		return;
	} else
		get_message(0x624, msg_buf);
	str_subst(msg_buf, party[n].name, '^');
	notice(msg_buf, 1);
}

/* 1 if member n can act; else beeps. */
can_act(n)
int n;
{
	int ok;

	ok = 1;
	if (party[n].status != 0)
		ok = 0;
	if (party[n].cond[2] > 0 || party[n].cond[3] > 0)
		ok = 0;
	if (ok == 0)
		play_sound(0);
	return ok;
}

/* Run the meeting until someone leaves or a fight starts. */
npc_menu()
{
	int i, x, c;
	int avail[10];
	struct window *win;
	char text[20];
	int who, unused1, unused2;

	npc_leaves = 0;
	steal_heat = 0;
	for (c = 0; c <= 7; c++)
		avail[c] = 1;
	avail[8] = -1;
	c = 0;
	get_message(0x5e6, text);
	win = open_window(0, 0x13, 0x13, 5, 0x12, -4, 0, 0);
	if (npc.greeting > 0)
		show_text(npc.greeting, 0);
	who = 0;
	do {
		show_gold = 0;
		if (npc_sound > 0)
			play_sound(npc_sound);
		for (i = 0; i < 8; i++)
			if (npc.start[i] > 0)
				if (run_script(who, npc.start[i]) == 1) {
					if (npc_leaves == 1)
						slide_npc(1);
					close_window(win, 0);
					return;
				}
		win_fill(win, 0x20, 3, 0);
		prompt(text, 0);
		who = -1;
		redraw_all();
		c = menu(win, 0x5fa, avail, 1, 1, 6, 3, 5, 0, 0);
		switch (c) {
		case 0:
			if ((who = choose_member(0x5e8, 1)) >= 0 && can_act(who)) {
				if (party[who].react[npc_num] + party[who].stats[6] + charm > 0)
					converse(who);
				else
					refuse(0x604);
			}
			break;
		case 1:
			if ((who = choose_member(0x5dd, 1)) >= 0 && can_act(who)) {
				if (party[who].react[npc_num] + party[who].stats[6] + charm > 0)
					trade(who);
				else
					refuse(0x604);
			}
			break;
		case 2:
			if ((who = choose_member(0x5ea, 1)) >= 0 && can_act(who))
				cast_menu(win, who);
			break;
		case 3:
			if ((who = choose_member(0x5eb, 1)) >= 0 && can_act(who))
				use_item(win, who);
			break;
		case 4:
			if ((who = choose_member(0x5ef, 1)) >= 0 && can_act(who))
				pool_gold(who);
			break;
		case 5:
			if ((who = choose_member(0x5e7, 1)) >= 0 && can_act(who))
				steal(who);
			break;
		case 6:
			for (i = 0; i < nparty; i++) {
				if (party[i].react[npc_num] > 10)
					party[i].react[npc_num] = party[i].react[npc_num] / 5;
				x = party[i].react[npc_num] - (rnd(5) + 5);
				if (x < -100)
					x = -100;
				party[i].react[npc_num] = x;
			}
			fight_mon = npc.mon;
			in_lair = 1;
			no_escape = 0;
			npc_leaves = 0;
			game_state = 10;
			next_state = 0x12;
			c = 7;
			break;
		case 7:
			npc_leaves = 1;
			break;
		}
		if (who < 0 || nparty - 1 < who || rnd(4) == 0)
			who = rnd(nparty);
		if (party[who].react[npc_num] + party[who].stats[6] + charm < 0) {
			if (npc.flags & 0x10)
				;
			if (rnd(100) + party[who].stats[6] + charm
			    < (party[who].react[npc_num] < 0 ? -party[who].react[npc_num]
			    : party[who].react[npc_num])) {
				if (rnd(2) == 1) {
					npc_notice(0x605, 1);
					fight_mon = npc.mon;
					in_lair = 1;
					no_escape = 0;
					game_state = 10;
					next_state = 0x12;
					c = 7;
				} else {
					npc_notice(0x606, 0);
					npc_leaves = 1;
					c = 7;
				}
			}
		}
	} while (c != 7);
	if (game_state == 10)
		npc_event(0, 6, 0, 0, 0);
	else
		npc_event(0, 7, 0, 0, 0);
	if (npc_leaves == 1)
		slide_npc(1);
	close_window(win, 0);
}

/* Roll what the npc has for sale. */
load_wares()
{
	int i, n;
	struct chest rec;

	n = 0;
	if (npc.wares > 0) {
		db_io(7, &rec, npc.wares, 0);
		for (i = 0; i < 6; i++)
			if (rec.loot[i].kind == 2 && rec.loot[i].a > 0)
				while (n < 29 && rec.loot[i].b > 0) {
					if (rnd(100) < rec.loot[i].pct) {
						stock[n] = rec.loot[i].a;
						n++;
					}
					rec.loot[i].a++;
					rec.loot[i].b--;
				}
	}
	stock[n] = 0;
	list_wares();
	price_wares();
}

npc_init()
{
	int i, j, k;
	struct sprite unused;

	get_message(0x5dc, menu_keys);
	game_state = 5;
	for (i = 0; i < 12; i++) {
		sprites[i] = (struct sprite *)malloc(0x18);
		sprites[i]->key = 0xff;
	}
	nsprites = 0;
	draw_step = -2;
	for (j = 0; j < 2; j++)
		for (k = 0; k < 5; k++)
			grid[j][k] = 0;
	for (i = 0; i < 3; i++)
		slot_pic[i + 4] = 0xff;
	for (j = 0; j < 10; j++)
		for (k = 0; k < 5; k++)
			pose[j][k] = 0;
	hide_part = 0;
	db_io(5, &npc, npc_num, 0);
	movmem(scen_hdr.npc_bits[npc_num], npc_flags, 2);
	gold_given = 0;
}

npc_exit()
{
	int i, j, k;

	for (i = 0; i < 12; i++)
		free(sprites[i]);
	for (i = 0; i < 3; i++)
		slot_busy[i + 4] = 0;
	for (j = 0; j < 2; j++)
		for (k = 0; k < 5; k++)
			grid[j][k] = 0;
}

npc_main()
{
	text_win = 0;
	text_bottom = 4;
	npc_init();
	npc_enter();
	load_wares();
	load_vocab();
	win_pattern(active_window, 0);
	win_hide(cmd_win);
	foes_win = open_window(0x14, 0x13, 0x14, 5, 10, -1, 0, 0);
	npc_title(foes_win);
	npc_menu();
	close_window(foes_win, 0);
	win_pattern(active_window, 0);
	win_show(cmd_win);
	npc_exit();
}
