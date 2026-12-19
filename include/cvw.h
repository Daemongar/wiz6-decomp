/* Character view (WPCVW overlay). */

struct rect { unsigned char x1, y1, x2, y2; };

struct enc {				/* effects of the load, see burden */
	int ac;				/* penalties */
	int hit1, hit2;			/* to hit, by hand */
	int swings, attacks;
	int sp, regen;
};
extern struct enc burden();

#ifndef VARS			/* vars.c and tables.c define these */
extern struct window *active_window, *open_window();
extern struct window *cmd_win, *bottom_win, *msg_win;
extern struct window *party_win;	/* panel with the whole party */
extern struct rect click_rects[];
extern int mouse_on, by_mouse, text_delay, next_state;
extern int school_colors[], status_icon[], cond_icon[], face_slot[];
extern int cur_member, cur_item, spell_target;
extern int items_drawn;			/* 1: list_names is valid */
extern char menu_keys[], msg_buf[], num_buf[];
extern char list_names[][16], bag_names[][16];	/* of the two item lists on show */
extern int item_color[];
#endif
