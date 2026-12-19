/* WMAZE: the variables shared by its files. In memory they are in the order in which
 * the code first uses them. */

#define VARS
#include "wiz.h"
#include "viewvars.c"		/* those of the maze view */

char maze_keys[10];
char list_keys[10];
int need_view;			/* show_maze is due */
int has_moved;
int idle_count;
int skipped;			/* a key or click cut the pause short */
int bump_msg;
int need_redraw;
int need_clear;			/* of the prompt */
struct window *text_win;
int text_row;
int text_col;
int text_shown;
int ev_next;			/* 1 = go on with the next event */
int tumblers[6];
