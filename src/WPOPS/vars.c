/* WPOPS: the variables shared by its files. In memory they are in the order in which
 * the code first uses them. */

#define VARS
#include "wiz.h"
#include "viewvars.c"		/* those of the maze view */

int flip_y;
int flip_x;
struct window *flip_win;
int flip_now;
int flip_color[2];
char flip_text[2][24];
unsigned char targeted[5][9];
