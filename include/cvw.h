/* Character view (WPCVW overlay). */

extern struct window *active_window, *open_window();
extern struct window *dat_4fb0, *dat_4fb2, *dat_4fb6;
extern struct window *party_win;	/* panel with the whole party */
struct rect { unsigned char x1, y1, x2, y2; };
extern struct rect dat_3598[];
extern int dat_0846, dat_4fc4, dat_4fca, dat_4fce;
extern int dat_0004[], dat_0526[], dat_0532[], dat_43d0[];
extern int cur_member, cur_item, spell_target;
extern int items_drawn;			/* 1: list_names is valid */
extern char menu_keys[], msg_buf[], num_buf[];
extern char list_names[][16], bag_names[][16];	/* of the two item lists on show */
extern int item_color[];

struct enc {				/* effects of the load, see burden */
	int ac;				/* penalties */
	int hit1, hit2;			/* to hit, by hand */
	int swings, attacks;
	int sp, regen;
};
extern struct enc burden();
