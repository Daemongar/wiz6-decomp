/* WDOPT */
/* udata: 0x5026 */
#include "wiz.h"
#include "maze.h"

extern int cur_member, anim_frame, by_mouse, mouse_click, idle_count;
struct rect { unsigned char x1, y1, x2, y2; };
extern struct window *active_window;

extern int result_msg, result_beep, flip_now, flip_y, flip_x;
extern struct window *flip_win;
extern int flip_color[];
extern char flip_text[][24];

ovmain()
{
	result_msg = 0;
	result_beep = 0;
	flip_now = -1;
	if (game_state == 0x13)
		cast_menu(cur_member);
	if (game_state == 0x14)
		use_item(cur_member);
	game_state = 5;
	return 0;
}

load_music(n)
int n;
{
	char name[20];
	struct sound tmp;
	int fd;

	cur_music = n;
	wait_sound();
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
	if (read_sound(fd, 0L, music.len, 14))
		die(16);
	close(fd);
}

idle_noise()
{
	if (rnd(40) > 0) {
		wait_short();
		wait_short();
	} else
		play_sound(rnd(3) + 10);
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

/* Wait for a key from keys or a click in rects, animating the portrait. */
get_choice(keys, rects)
char *keys;
struct rect *rects;
{
	int r, old;

	old = anim_frame;
	if (flip_now != -1)
		flip_draw();
	by_mouse = 0;
	for (;;) {
		while (key_ready(1) == 0) {
			r = mouse_rect(rects);
			if (mouse_click == 1) {
				by_mouse = 1;
				return r - 1;
			}
			if (idle_count == 0) {
				anim_frame = (anim_frame + 1) % 2;
				show_maze();
				if (flip_now != -1 && anim_frame == old)
					flip_draw();
			} else
				idle_noise();
			idle_count = (idle_count + 1) % 10;
		}
		if ((r = find_char(keys, (unsigned char)read_key(1))) >= 0)
			return r;
	}
}

/* Wait n/2 seconds or until Enter or a click. */
pause(n)
{
	flush_keys();
	n *= 5;
	while (n > 0) {
		if (any_click())
			return;
		if (key_ready(1) && read_key(1) == 13)
			return;
		if (idle_count == 0) {
			anim_frame = (anim_frame + 1) % 2;
			show_maze();
		} else
			idle_noise();
		idle_count = (idle_count + 1) % 10;
		n--;
	}
}

prompt(str, x)
char *str;
int x;
{
	win_pattern(active_window, 0);
	win_ornament(active_window, 0);
	win_hide(active_window);
	set_cursor(active_window, x, 0);
	puts_font(active_window, str, 3);
	active_window->cx++;
	win_show(active_window);
}

member_name(win, n)
struct window *win;
int n;
{
	set_cursor(win, n % 2 * 9 + 2, n / 2 + 1);
	puts_font(win, party[n].name, 3);
}

extern char prompt_buf[], menu_keys[];
extern int mouse_on;
extern struct rect click_rects[];
struct window *open_window();

choose_member(msg)
int msg;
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
	get_message(0x7eb, lbl1);
	get_message(0x7ec, lbl2);
	get_message(msg, prompt_buf);
	prompt(prompt_buf, 10 - (strlen(prompt_buf) + 6) / 2);
	px = active_window->cx;
	py = active_window->cy;
	win_draw(active_window);
	win_draw(win);
	set_cursor(active_window, px, py);
	if (mouse_on == 1)
		puts_font(active_window, lbl1, 3);
	else
		win_puts(active_window, lbl2, -5);
	for (i = 0; i < nparty; i++) {
		x = i % 2 * 9 + 2;
		y = i / 2 + 1;
		set_cursor(win, x, y);
		puts_font(win, party[i].name, 3);
		set_rect(i, win->x + x, win->y + y,
		    strlen(party[i].name) + win->x + x - 1, win->y + y);
	}
	set_rect(nparty, active_window->x + px, active_window->y + py,
	    strlen(lbl2) + active_window->x + px - 1, active_window->y + py);
	set_rect(nparty + 1, 0xff, 0, 0, 0);
	sel = -1;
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
					member_name(win, sel);
					if (sel - 2 >= 0)
						sel = sel - 2;
					else
						sel = -1;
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

clear_bits(p, start)
char *p;
int start;
{
	register int i;

	for (i = start; i < start + 2; i++)
		p[i / 8] &= ~(1 << i % 8);
}

extern int side_rule[], cur_facing;

close_wall(ev)
{
	side_rule[cur_facing] = 0;
	clear_bits(&events->bits[ev], cur_facing * 2);
	play_sound(4);
}

extern int text_delay;

show_msg(msg)
{
	win_pattern(active_window, 0);
	redraw_all();
	get_message(msg, prompt_buf);
	center_text(active_window, prompt_buf, 0, 0x12);
	if (result_beep)
		play_sound(0);
	pause(text_delay / 2);
	win_pattern(active_window, 0);
}

extern int cur_region, cur_ly, cur_lx;

/* The locked or jammed door event facing the party, or -1. */
find_lock()
{
	int ev;

	ev = events->first[cur_region];
	while ((ev = find_event(cur_lx, cur_ly, cur_region, ev)) != -1) {
		if (events->kind[ev] == 7
		    && (bits_of(events->bits[ev], cur_facing * 2, 2) == 1
		    || bits_of(events->bits[ev], cur_facing * 2, 2) == 2))
			return ev;
		ev++;
	}
	return -1;
}

/* Unlock spell of the given power on the door ahead. */
spell_unlock(power)
{
	int bits, lvl, delay, r, locked, result, ev;

	if ((ev = find_lock()) == -1)
		return -1;
	delay = events->delay[ev];
	bits = events->arg[ev];
	lvl = bits_of(bits, 0, 5);
	locked = 0;
	bits = events->bits[ev];
	if (bits_of(bits, cur_facing * 2, 2) == 2 && lvl == 0)
		locked = 1;
	result = 0;
	r = (rnd(power * 2) + rnd(power * 2) + rnd(power * 2) + 3) / 2;
	if (r < lvl)
		result = 1;
	if (locked)
		result = 2;
	if (result == 0)
		close_wall(ev);
	result_msg = result + 0x841;
	result_beep = result;
	return 0;
}

load_pic(mon, slot)
int mon, slot;
{
	int i;
	char name[20];

	wait_sound();
	if (slot_pic[slot] != mon) {
		db_io(8, &picslots[slot], mon, 0);
		strcpy(name, "MON00.PIC");
		name[3] = mon / 10 + '0';
		name[4] = mon % 10 + '0';
		if ((pic_fd = open(make_path(name, 1), 0)) == -1)
			die(0x15);
		unpack_pic(pic_fd, 0L, picslots[slot].buf, slot);
		close(pic_fd);
		for (i = 0; i <= picslots[slot].n; i++) {
			slot_pic[slot + i] = mon;
			slot_busy[slot + i] = 1;
		}
	}
}

extern int map_floor[5][5];

/* Store val in the 5x5 grid one step from x, y in direction dir. */
grid_set(dir, val, x, y)
{
	switch (dir) {
	case 0:
		y--;
		break;
	case 1:
		x++;
		break;
	case 2:
		y++;
		break;
	case 3:
		x--;
		break;
	}
	if (x >= 0 && x < 5 && y >= 0 && y < 5)
		map_floor[x][y] = val;
}

/* The wall on side kind (0 north - 3 west) of square x, y in region z. */
map_bit(kind, z, x, y, a, b)
{
	switch (kind) {
	case 0:
		return get_field(maze->north, z * 64 + y * 8 + x, 2);
	case 1:
		return get_field(maze->east, z * 64 + y * 8 + x, 2);
	case 2:
		return south_wall(a, b, x, y, z);
	case 3:
		return west_wall(a, b, x, y, z);
	}
}

extern int g_water, g_sky, g_nwall, map_north[5][5], g_wwall, map_west[5][5];
extern int g_up, g_down, g_hole, g_pit, g_narch, g_ndoor;
extern int g_ngate, g_warch, g_wdoor, g_wgate;

/* Fill grid cell gx, gy with the icons for map square px, py. */
map_cell(px, py, gx, gy)
{
	int a, b, unused, x, y, z, icon, icon2, k, dir;
	register int cell;

	icon = -1;
	x = cur_lx;
	y = cur_ly;
	z = cur_region;
	if (locate(&x, &y, &z, px, py)) {
		if (game_state_arg == 10 || game_state_arg == 12) {
			map_floor[gx][gy] = g_water;
			return;
		}
		map_floor[gx][gy] = g_sky;
		map_north[gx][gy] = g_nwall;
		map_west[gx][gy] = g_wwall;
		return;
	}
	cell = z * 64 + y * 8 + x;
	if (get_field(maze->feature, cell, 4) == 1) {
		dir = get_field(maze->facing, cell, 2);
		grid_set(dir, g_up, gx, gy);
	}
	if (get_field(maze->feature, cell, 4) == 2) {
		dir = get_field(maze->facing, cell, 2);
		grid_set(dir, g_down, gx, gy);
	}
	if (get_field(maze->feature, cell, 4) == 13)
		icon = g_water;
	if (get_field(maze->feature, cell, 4) == 14)
		icon = g_hole;
	if ((a = get_bit(maze->pit, cell)) == 1)
		icon = g_pit;
	if ((b = get_bit(maze->noceil, cell)) == 1)
		icon = g_sky;
	if (a == 1)
		switch (game_state_arg) {
		case 0:
		case 4:
		case 5:
		case 12:
			if (game_state_arg == 12 && z < 9)
				icon = g_water;
			else
				icon = g_pit;
			break;
		case 1:
			icon = g_hole;
			break;
		case 2:
		case 3:
		case 6:
		case 11:
			icon = g_hole;
			break;
		case 8:
		case 10:
			icon = g_water;
			break;
		}
	if (b == 1)
		switch (game_state_arg) {
		case 0:
		case 1:
		case 3:
		case 4:
		case 6:
		case 8:
		case 10:
		case 11:
		case 12:
			break;
		}
	if (icon != -1)
		map_floor[gx][gy] = icon;
	icon2 = -1;
	switch (k = map_bit(0, z, x, y, px, py)) {
	case 1:
		icon2 = g_narch;
		break;
	case 2:
		icon2 = g_nwall;
		break;
	case 3:
		icon2 = g_ndoor;
		break;
	}
	if (get_field(maze->feature, cell, 4) == 7
	    && get_field(maze->facing, cell, 2) == 0)
		icon2 = g_ngate;
	if (icon2 != -1)
		map_north[gx][gy] = icon2;
	icon2 = -1;
	switch (k = map_bit(3, z, x, y, px, py)) {
	case 1:
		icon2 = g_warch;
		break;
	case 2:
		icon2 = g_wwall;
		break;
	case 3:
		icon2 = g_wdoor;
		break;
	}
	if (get_field(maze->feature, cell, 4) == 7
	    && get_field(maze->facing, cell, 2) == 3)
		icon2 = g_wgate;
	if (icon2 != -1)
		map_west[gx][gy] = icon2;
}

extern int g_joint, map_joint[5][5];

/* Pick the wall joint icon for grid cell gx, gy. */
grid_joint(gx, gy)
{
	int icon, a, b, lx, ly;

	icon = -1;
	a = 1;
	b = 2;
	if (map_north[gx][gy] != -1)
		icon = g_joint;
	if (map_west[gx][gy] != -1) {
		icon = g_joint;
		b = 0;
	}
	if ((lx = gx - 1) >= 0 && map_north[lx][gy] != -1) {
		icon = g_joint;
		a = 0;
	}
	if ((ly = gy - 1) >= 0 && map_west[gx][ly] != -1)
		icon = g_joint;
	if (icon != -1)
		map_joint[gx][gy] = icon + a + b;
}

extern int map_left, map_top;

/* Draw the party's markers in map cell x, y. */
draw_party(x, y, c)
int x, y;
unsigned char c;
{
	int i;
	char buf[10];
	int px, py;

	for (i = 0; i < nparty; i++) {
		px = map_left * 8 + x * 16;
		py = map_left * 8 + x * 16 + 16 - (i + 1) % 2 * 6;
		buf[0] = i / 2 + c;
		buf[1] = 0;
		put_frames(4, map_left * 8 + x * 16, map_top * 8 + y * 16, px, py, 0, 0, buf);
	}
}

draw_glyph(x, y, c)
int x, y;
char c;
{
	char buf[10];
	int a, b;

	a = map_left * 8 + 1;
	b = 0xef;
	buf[0] = c;
	buf[1] = 0;
	put_frames(4, map_left * 8 + x * 16, map_top * 8 + y * 16, a, b, 0, 0, buf);
}

/* Draw a cell's north wall, west wall and the joint between them. */
draw_cell(x, y, north, west, joint)
int x, y, north, west, joint;
{
	char buf[10];
	int a, b;

	a = map_left * 8 + 1;
	b = 0xef;
	if (north != -1) {
		buf[0] = north;
		buf[1] = 0;
		put_frames(4, map_left * 8 + x * 16 + 3, map_top * 8 + y * 16, a, b, 0, 0, buf);
	}
	if (west != -1) {
		buf[0] = west;
		buf[1] = 0;
		put_frames(4, map_left * 8 + x * 16, map_top * 8 + y * 16 + 2, a, b, 0, 0, buf);
	}
	if (joint != -1) {
		buf[0] = joint;
		buf[1] = 0;
		put_frames(4, map_left * 8 + x * 16, map_top * 8 + y * 16, a, b, 0, 0, buf);
	}
}

extern int g_border;

/* Top and bottom borders of a w x h map. */
draw_hborder(w, h)
{
	int i;
	char buf[10];

	buf[0] = g_border;
	buf[1] = 0;
	for (i = 0; i < w * 2; i++) {
		put_frames(4, (map_left + i) * 8, map_top * 8 - 1, 0x48, 0xf8, 0, 0, buf);
		put_frames(4, (map_left + i) * 8, (h * 2 + map_top) * 8, 0x48, 0xf8, 0, 0, buf);
	}
}

extern int g_floor, g_party, view_win, cur_y, cur_x;
extern unsigned char slot4_pic;
extern char slot4_busy;

/* Show the map of the party's surroundings (mode 1-6). */
show_map(mode)
{
	int i, j;
	struct window *win;
	int w, h, c, go;

	w = mode > 3 ? 5 : 3;
	h = mode > 3 ? 5 : 3;
	c = mode > 3 ? 2 : 1;
	map_left = 30 - w * 2;
	map_top = 5;
	g_joint = mode != 1 && mode != 4 ? 1 : -1;
	g_nwall = mode != 1 && mode != 4 ? 5 : -1;
	g_narch = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 5 : 6;
	g_ndoor = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 5 : 7;
	g_ngate = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 5 : 8;
	g_wwall = mode != 1 && mode != 4 ? 9 : -1;
	g_warch = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 9 : 10;
	g_wdoor = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 9 : 11;
	g_wgate = mode == 1 || mode == 4 ? -1 : mode == 2 || mode == 5 ? 9 : 12;
	g_floor = 13;
	g_sky = 14;
	g_water = 15;
	g_hole = 16;
	g_up = mode == 3 || mode == 6 ? 0x11 : 0xd;
	g_down = mode == 3 || mode == 6 ? 0x12 : 0xd;
	g_border = 0x13;
	g_pit = g_hole;
	g_party = 0x14;
	for (i = 0; i < 5; i++)
		for (j = 0; j < 5; j++) {
			map_floor[i][j] = g_floor;
			map_north[i][j] = -1;
			map_west[i][j] = -1;
			map_joint[i][j] = -1;
		}
	load_pic(0, 4);
	win = open_window(map_left, map_top, w * 2, h * 2, 0x14, -1, 2, 0);
	clear_click();
	flush_keys();
	go = 1;
	do {
		anim_frame = (anim_frame + 1) % 2;
		draw_maze();
		fill_rect(win, 0);
		draw_hborder(w, h);
		for (j = 0; j < h; j++)
			for (i = 0; i < w; i++)
				map_cell(cur_x + i - c, cur_y - j + c, i, j);
		for (j = 0; j < h; j++)
			for (i = 0; i < w; i++)
				grid_joint(i, j);
		for (j = 0; j < h; j++)
			for (i = 0; i < w; i++)
				draw_glyph(i, j, map_floor[i][j]);
		for (j = 0; j < h; j++)
			for (i = 0; i < w; i++)
				draw_cell(i, j, map_north[i][j], map_west[i][j], map_joint[i][j]);
		draw_party(c, c, g_party);
		show_rect(view_win);
		if (any_click())
			go = 0;
		if (key_ready(1) && read_key(1) == '\r')
			go = 0;
	} while (go);
	close_window(win, 0);
	show_maze();
	idle_count = 0;
	slot4_pic = 0xff;
	slot4_busy = 0;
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




/* Effect of a non-combat spell. */
cast_effect(caster, spell, power, target)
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
		break;
	case 0xf:
		a = party[target].cond[3] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[3] = a;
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
		break;
	case 0x39:
		a = party[target].cond[7] - power * 25;
		if (a < 0)
			a = 0;
		party[target].cond[7] = a;
		break;
	case 0x33:
		for (b = 1; b <= 9; b++)
			if (b == 1 || b == 2 || b == 4 || b == 8 || b == 9) {
				a = party[target].cond[b] - power * 2;
				if (a < 0)
					a = 0;
				party[target].cond[b] = a;
			}
		break;
	case 0x40:
		a = roll(mkdice(power, 7, power));
		party[target].hp += a;
		if (party[target].hp > party[target].maxhp)
			party[target].hp = party[target].maxhp;
		break;
	case 0x4d:
		if (party[target].status == 3 && power * 3 > 0x12 - party[target].stats[3]) {
			party[target].stats[3]--;
			party[target].status = 0;
			party[target].hp = 1;
			party[target].sp = party[target].maxsp / 10;
			party[target].lives++;
		}
		break;
	case 0x27:
		if (spell_unlock(power) == -1)
			;
		break;
	case 0x3c:
		show_map(power);
		break;
	case 0x3e:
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
		break;
	case 0x51:
		for (a = 0; a < 6; a++) {
			b = roll(mkdice(power, 10, 0));
			party[caster].mana[a].cur += b;
			if (party[caster].mana[a].cur > party[caster].mana[a].max)
				party[caster].mana[a].cur = party[caster].mana[a].max;
		}
		break;
	}
}

extern int cur_event;

/* Use item k of member n on the square: keyed events and locked doors. */
item_here(n, k)
{
	int u1, u2, key, ev, fl;

	ev = events->first[cur_region];
	while ((ev = find_event(cur_lx, cur_ly, cur_region, ev)) != -1) {
		if (events->kind[ev] == 0x13
		    && party[n].items[k].id == events->msg[ev]) {
			fl = bits_of(events->bits[ev], 0, 8);
			set_bit(event_bits[game_state_arg], fl, 0);
			if ((fl = bits_of(events->bits[ev], 8, 8)) != 0)
				set_bit(event_bits[game_state_arg], fl, 1);
			if (events->arg[ev] > 0) {
				if (events->arg[ev] >= 14) {
					if (events->arg[ev] != cur_music)
						load_music(events->arg[ev]);
					play_sound(14);
				} else
					play_sound(events->arg[ev]);
			}
			cur_event = ev + 1;
			return 1;
		}
		if (events->kind[ev] == 7
		    && (bits_of(events->bits[ev], cur_facing * 2, 2) == 1
		    || bits_of(events->bits[ev], cur_facing * 2, 2) == 2)) {
			key = events->delay[ev];
			if (party[n].items[k].id == key) {
				close_wall(ev);
				result_msg = 0x841;
				result_beep = 0;
				return 1;
			}
		}
		ev++;
	}
	return 0;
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

extern int school_colors[];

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

extern int spell_target;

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
		if ((spell_target = choose_member(0x7ee)) == -1)
			return -1;
	}
	return (power << 8) + spell;
}

extern int nusable, usable[], item_counts[];
extern char item_names[][16];

/* Five lines of the usable-item list around pos. */
draw_item_list(win, n, pos, active)
struct window *win;
int n, pos, active;
{
	int k;
	register int i;

	draw_frame(win, 0);
	win_hide(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < nusable) {
			set_cursor(win, 2, i + 2);
			k = usable[pos + i];
			if (active == 1 && i == 0) {
				win_puts(win, item_names[k], 3);
				if (item_counts[k] > 0) {
					while (win->cx < 0xf)
						win_putc(win, 0x20, 3);
					print_int(win, item_counts[k], 3, 1);
				} else
					while (win->cx < 0x12)
						win_putc(win, 0x20, 3);
			} else {
				puts_font(win, item_names[k], 3);
				if (item_counts[k] > 0) {
					set_cursor(win, 0xf, i + 2);
					print_int(win, item_counts[k], 3, 0x12);
				}
			}
			set_cursor(win, 0x12, i + 2);
			putc_font(win, (unsigned char)(party[n].items[k].glyph + 1), 4);
		}
	}
	win_show(win);
	win_draw(win);
}

extern struct window *cmd_win, *bottom_win;
extern char scen_hdr[][10];


/* The Use menu for member n. */
use_item(n)
{
	char lname[8];
	struct window *win1, *win2;
	int c, k, mode;
	struct itemrec rec;
	char text[10];
	int spell, power, idx;

	get_message(0x7d1, menu_keys);
	idle_count = 0;
	win_hide(cmd_win);
	win1 = open_window(0, 0x13, 0x13, 5, 0xa, -4, 0, 0);
	win_fill(win1, 0x20, 3, 0);
	win2 = open_window(0x14, 0x13, 0x14, 5, 0x14, -5, 0, 0);
	win_fill(win2, 0x20, 3, 0);
	str_lower(party[n].name, lname);
	get_message(0x7f1, prompt_buf);
	str_subst(prompt_buf, lname, '$');
	prompt(prompt_buf, 10 - (strlen(prompt_buf) + 1) / 2);
	win_ornament(bottom_win, 0);
	win_hide(win1);
	set_cursor(win1, 2, 1);
	print_message(0x7f2, win1, 0x12);
	win_show(win1);
	draw_frame(win2, 0);
	redraw_all();
	nusable = 0;
	for (k = 0; k < party[n].nitems; k++) {
		db_io(1, &rec, party[n].items[k].id, 0);
		strcpy(item_names[k], rec.name);
		if (has_charges[party[n].items[k].kind] == 1)
			item_counts[k] = party[n].items[k].charges;
		else
			item_counts[k] = 0;
		usable[nusable] = k;
		nusable++;
	}
	for (k = 0; k < party[n].nbag; k++) {
		idx = k + 10;
		db_io(1, &rec, party[n].items[idx].id, 0);
		strcpy(item_names[idx], rec.name);
		if (has_charges[party[n].items[idx].kind] == 1)
			item_counts[idx] = party[n].items[idx].charges;
		else
			item_counts[idx] = 0;
		usable[nusable] = idx;
		nusable++;
	}
	get_message(0x7f3, text);
	k = 0;
	mode = 0;
	set_rect(0, win2->x + 2, win2->y + 2, win2->x + 0x13, win2->y + 2);
	set_rect(1, win2->x + 1, win2->y, win2->x + 1, win2->y);
	set_rect(2, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
	set_rect(3, win1->x + 7, win1->y + 3, strlen(text) + win1->x + 6, win1->y + 3);
	set_rect(4, 0xff, 0, 0, 0);
	do {
		if (mode == 1) {
			set_cursor(win1, 7, 3);
			win_puts(win1, text, -3);
			draw_item_list(win2, n, k, 0);
		} else {
			set_cursor(win1, 7, 3);
			puts_font(win1, text, 3);
			draw_item_list(win2, n, k, 1);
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
				mode = 1;
				c = 5;
				break;
			}
		switch (c) {
		case 1:
			if (mode != 1)
				mode = 1;
			break;
		case 2:
			if (mode == 1)
				mode = 0;
			else if (k > 0)
				k--;
			break;
		case 3:
			if (mode == 1)
				mode = 0;
			break;
		case 4:
			if (mode == 1)
				mode = 0;
			else if (k + 1 < nusable)
				k++;
			break;
		}
	} while (c != 5);
	k = usable[k];
	if (mode == 0) {
		if (item_here(n, k) == 0) {
			db_io(1, &rec, party[n].items[k].id, 0);
			if (rec.spell != 0) {
				power = rec.spell / 256;
				spell = rec.spell % 256;
				if (spells[spell].target == 1) {
					redraw_all();
					if ((spell_target = choose_member(0x7f0)) == -1)
						spell = -1;
				}
				if (spell != -1) {
					use_charge(n, k);
					cast_effect(n, spell, power, spell_target);
				}
			} else if (rec.use == 4 && game_state_arg == rec.dmg.base) {
				set_bit(event_bits[rec.dmg.base], rec.dmg.n, 0);
				set_bit(scen_hdr[rec.dmg.base], rec.dmg.n, 0);
				set_bit(event_bits[rec.dmg.base], rec.dmg.sides, 1);
				set_bit(scen_hdr[rec.dmg.base], rec.dmg.sides, 1);
				use_charge(n, k);
			} else if (rec.use == 5) {
				if (game_state_arg == 8)
					effects[DIRECTION].power = 1;
				else {
					result_msg = 0x807;
					result_beep = 1;
				}
			} else {
				result_msg = 0x7fe;
				result_beep = 1;
			}
		} else
			use_charge(n, k);
	}
	close_window(win1, 0);
	close_window(win2, 0);
	win_show(cmd_win);
	win_pattern(active_window, 0);
	win_ornament(bottom_win, 0);
	if (result_msg > 0)
		show_msg(result_msg);
}

/* The Cast menu for member n. */
cast_menu(n)
{
	struct window *win;
	int spell, power;

	get_message(0x7d1, menu_keys);
	idle_count = 0;
	win_hide(cmd_win);
	win = open_window(0, 0x13, 0x13, 5, 0xa, -4, 0, 0);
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
	}
	close_window(win, 0);
	win_show(cmd_win);
	win_pattern(active_window, 0);
	win_ornament(bottom_win, 0);
	if (result_msg > 0)
		show_msg(result_msg);
}
