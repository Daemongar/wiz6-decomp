/* WROOT: the variables shared by its files. The linker puts them in memory in the order
 * in which the program first mentions them: first those the code of the main program uses,
 * then the rest. The compiler lists unused ones backwards, so the last one here comes first. */

#define VARS
#include "wiz.h"
#include "combat.h"
#include "maze.h"
#include "save.h"
#include "range.h"

/* Used by the main program itself */
long map_store[14];		/* far copies of the maps */
long event_store[14];
int db_fd;
int msg_fd;
int mouse_on;
int msg_nblocks;
struct range msg_blocks[850];
int msg_cache_tag[4];
unsigned char msg_page[1024];
char msg_cache[4][1024];
int msg_cur_page;
int msg_cache_next;
int msg_missing;
struct diskhdr disk_hdr;
struct masterhdr master;
struct window *active_window;
struct sound sounds[15];	/* 12-byte records */
struct scenhdr scen_hdr;
int mouse_click;		/* 1 if the last mouse_rect was a click */
char click_rects[82];		/* struct rect [20], and two bytes more */
char path_buf[80];
int game_state;			/* selects the overlay main() runs next */
int game_state_arg;

/* Only used by the overlays */
int hdr_fd;
int pic_fd;
unsigned char pc_status[16];	/* per PCFILE record: 1 roster, 2 party */
struct pchdr pcfile;		/* PCFILE.DBS header */
int next_state;
int cracked;			/* set if the manual check was cut out: then every attack misses */
int text_delay;
int msg_delay;
int hardware;			/* 1 EGA, 2 or 4 CGA, 8 Tandy, 0x1000 mouse */
int by_mouse;			/* 1 if the last choice was made with it */
int snd_status;
int check_passed;		/* the question from the manual */
struct window *full_win;
struct window *view_win;	/* maze view */
struct window *left_win;
struct window *right_win;	/* party panels */
struct window *msg_win;
int unused_4fb4;
struct window *bottom_win;	/* last line */
struct window *cmd_win;		/* bottom right */
struct window *ally_win;
struct window *title_win;
struct maze *maze;
struct mevents *events;
int last_region;
int cur_x;
int cur_y;
int cur_lx;
int cur_ly;			/* inside the region */
int cur_region;
int cur_facing;			/* 0 north, 1 east, 2 south, 3 west */
int last_map;
int old_x;
int old_y;
int old_lx;
int old_ly;
int old_region;
int old_facing;			/* before the last step */
int event_side;
int sidestep;			/* 1 = the arrows move sideways instead of turning */
int secret_found;
int *fight_ptr;			/* = &fight_mon once the manual check was shown */
long game_time;			/* in minutes */
long last_rest;
long rested;			/* time since the last rest */
char event_bits[14][10];	/* of each map, [map][10] */
char reload[2];			/* events, map were changed */
int cur_event;
int side_rule[4];		/* change to each side of this square made by an event */
struct timed effects[6];	/* spells on the party, see struct timed */
unsigned char has_event[96];	/* bit set of squares */
unsigned char lairs[96];	/* bit set of squares where monsters wait */
struct pc party[6];
int roster_id[6];		/* PCFILE.DBS number of each member */
int face_slot[6];		/* portrait slot of each member */
int nparty;
int cur_member;
int cur_item;
long fight_exp;			/* experience won */
int loot_rec;			/* chest record to open next */
struct monster *mon_recs[7];	/* monster record of each group */
struct group *groups[7];
struct sprite *sprites[12];	/* *[], combat draw list */
int nsprites;
struct window *foes_win;	/* combat: the monster groups */
struct window *order_win;	/* combat: the party's actions */
char fight_keys[20];
int grid[2][5];			/* int[2][5] combat positions: group number */
int ngroups;
int act_group;
int act_member;			/* whose turn it is */
int init_count;			/* initiative counting down */
int draw_step;			/* -3 show, -2 clear, -1 queue, 0-11 draw sprite */
int fight_over;
int no_escape;
int hit_ghosts;			/* 1 once the item that makes them solid was used */
unsigned char mon_dx[2][5];
unsigned char mon_dy[2][5];	/* random offset by [row][col] */
int back_row;			/* 1 = there is room for a second row */
int fight_mon;			/* monster of the next fight */
int in_lair;			/* 1 = not a chance meeting */
int cur_music;
unsigned char slot_pic[10];	/* picture loaded in each slot, 0xff = none */
char slot_busy[10];
struct picslot picslots[10];
struct frame anim_state[5][10];	/* animation each monster is in */
int anim_frame;
int puff_tick;
int unused_3640[2];
int door_frame;			/* of an opening door, 0 = closed */
