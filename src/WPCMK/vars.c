/* WPCMK: the variables shared by its files. In memory they are in the order in which
 * the code first uses them. */

#define VARS
#include "wiz.h"

char menu_keys[80];
struct window *sheet;
struct pc newpc;
char title_buf[80];
int skill_ok[30];
int bonus;
int class_ok[14];
struct window *prompt_win;
struct window *menu_win;
int cheat;
char roster_name[16][8];
int roster_sex[16];
int roster_race[16];
int roster_class[16];
int roster_slot[16];
char unused_57d0[80];
