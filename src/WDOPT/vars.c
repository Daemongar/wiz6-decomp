/* WDOPT: the variables shared by its files. In memory they are in the order in which
 * the code first uses them. */

#define VARS
#include "wiz.h"
#include "viewvars.c"		/* those of the maze view */

int result_msg;
int result_beep;
int flip_now;			/* which of the two blinking texts, -1 = none */
int flip_y;
int flip_x;
struct window *flip_win;
int flip_color[2];
char flip_text[2][24];
int idle_count;
char prompt_buf[80];
char menu_keys[10];
int map_floor[5][5];		/* glyphs of the map cells */
int g_water;			/* the glyphs */
int g_sky;
int g_nwall;
int map_north[5][5];
int g_wwall;
int map_west[5][5];
int g_up;
int g_down;
int g_hole;
int g_pit;
int g_narch;
int g_ndoor;
int g_ngate;
int g_warch;
int g_wdoor;
int g_wgate;
int g_joint;
int map_joint[5][5];
int map_left;			/* place on the screen, in characters */
int map_top;
int g_border;
int g_floor;
int g_party;
int spell_target;
int nusable;
int usable[22];			/* items that can be used */
char item_names[22][16];
int item_counts[102];
