/* WMELE: the variables shared by its files. In memory they are in the order in which
 * the code first uses them. */

#define VARS
#include "wiz.h"
#include "viewvars.c"		/* those of the maze view */

int say_approach;
int npc_fight;
int no_advance;
char name_buf[80];
char text_buf[80];
int sliding[10][5];
