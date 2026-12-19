/* WTREA: the variables shared by its files. In memory they are in the order in which
 * the code first uses them. */

#define VARS
#include "wiz.h"
#include "viewvars.c"		/* those of the maze view */

int flip_now;
int chest_open;			/* 1: the lid is open */
int puff_step;			/* of the opening puff, -1 = none */
int trap_step;			/* of the trap picture, -1 = none */
int chest_pic;			/* 0, 1 or -1 = no chest */
int chest_frame;
int trap_pic;
int victim;			/* party member the trap picture strikes */
int idle_count;
struct window *text_win;
int text_row;
int text_col;
int flip_y;
int flip_x;
struct window *flip_win;
int flip_color[2];
char flip_text[2][24];
char text_buf[80];
char menu_keys[10];
int msg_row;			/* row of the message window for the next line */
char trap_name[2][20];
char verb_buf[80];
char what_buf[80];
int trap;
int letter_ok[20];		/* 1: the letter belongs to the trap's name */
unsigned char letters[20];	/* seen while inspecting */
int nletters;
int knock_result;		/* 1 opened, 0 nothing, -1 set off the trap */
int spell_target;
int loot_id[6];
int loot_count[6];		/* charges */
char loot_name[6][18];
int loot_icon[6];
int nloot;
int loot_weight[6];
int loot_quest[6];		/* 1: can't be left behind */
int dat_5280;			/* set to 2, never read */
