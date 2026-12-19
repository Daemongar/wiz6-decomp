/* WMEXE: the variables shared by its files. In memory they are in the order in which
 * the code first uses them. */

#define VARS
#include "wiz.h"
#include "viewvars.c"		/* those of the maze view */

int say_lines;
char who_buf[80];
char what_buf[80];
char verb_buf[80];
int backfired;
int puff_step[2][5];
int puff_sound;
int bolt_sound;
int has_paused;
int fizzled;
