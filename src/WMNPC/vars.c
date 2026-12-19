/* WMNPC: the variables shared by its files. In memory they are in the order in which
 * the code first uses them. */

#define VARS
#include "wiz.h"
#include "npc.h"
#include "viewvars.c"		/* those of the maze view */

int pose[10][5];		/* frame each figure is held in, 0 = any */
int hide_part;			/* 1 changes which parts of pictures 28 and 36 show */
int text_margin;
struct npc npc;
char msg_buf[80];
int npc_sound;			/* 0 = none */
int flip_y;
int flip_x;
struct window *flip_win;
int flip_now;
int flip_color[2];
char flip_text[2][24];
int text_bottom;		/* last line of the text window */
struct window *text_win;	/* 0 = not open */
int text_row;
int text_col;
char menu_keys[10];
int npc_num;
int npc_leaves;			/* 1: the npc walks off afterwards */
char npc_flags[2];		/* its event bits */
int show_gold;			/* 1: panels show gold instead of names */
char num_buf[80];
long gold_given;
int charm;			/* added to the npc's liking for the party */
char rumor[80];
int spell_target;
int nlist;
int list[22];			/* item slots on show */
char list_name[22][16];
int nwares;
int ware[30];
char ware_name[30][16];
unsigned char ware_kind[30];
int ware_count[30];
unsigned char ware_icon[30];
char ware_class[30][2];		/* classes able to use it */
char ware_race[30][2];
char ware_sex[30];
long ware_price[30];
int stock[30];			/* items for sale, 0 = sold */
int steal_heat;			/* makes each further try harder */
struct talk talk;		/* the sentence being parsed */
int asked;			/* 1: it had a question mark */
struct topic topics[100];
int ntopics;
char verbs[10][10];		/* TELL IS ARE AM HAVE WANT GIVE TAKE USE GET */
char fillers[7][10];		/* OF THE ABOUT FOR A AN SOME */
char phrases[10][10];		/* HI BYE YES NO MAYBE THANK SHIT FORGET HELP HA */
char auxiliaries[7][10];	/* DO CAN WILL MAY SHALL WOULD SHOULD */
struct { char from[10], to[10]; } pronouns[5];	/* what the party calls it, what the npc does */
char questions[7][10];		/* WHO WHAT WHEN WHERE WHICH WHY HOW */
char references[11][10];	/* IT THIS THAT ... */
char syn_table[38][50];		/* "WORD/SYNONYM/SYNONYM/" */
int last_kind;			/* of the word before, as parse_word returns it */
char word_not[10];
char word_to[10];
int msg_hi;
int msg_bye;
int speaker;
int nown;			/* topics of the npc's own, before the common ones */
int own_msgs;
int common_msgs;
