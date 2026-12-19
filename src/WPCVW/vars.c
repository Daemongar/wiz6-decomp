/* WPCVW: the variables shared by its files. In memory they are in the order in which
 * the code first uses them. */

#define VARS
#include "wiz.h"

int label_next;			/* which of the two blinking labels is next, -1 = none */
char menu_keys[80];
char msg_buf[80];
char list_names[10][16];	/* first list of the member on show */
int item_color[10];
char bag_names[12][16];		/* second list */
struct window *party_win;
struct window *label_win;
int label_x;
int label_y;
char label_text[2][24];
int label_color[2];
int spell_target;
char num_buf[80];
int class_ok[14];
int items_drawn;		/* 1: item_names is valid */
int skill_ok[30];
