/* People met in the maze (WMNPC overlay). */

struct npc {			/* database record (db_io 5), 0x8e bytes */
	char name[16];
	struct {		/* +10: what the npc reacts to, see npc_event */
		int a;
		unsigned char b, c, kind, script;
	} ev[8];
	int script[20];		/* +40: script steps (db_io 6) by script number */
	int topics;		/* +68: first message about its own topics */
	int greeting;		/* +6a: messages; 0 = none */
	int hi, bye, rumors;
	int sell_pct, buy_pct;	/* +72: of the list price */
	int wants[2];		/* +76: items it takes even if they can't be given up */
	long gold;		/* +7a */
	unsigned char start[8];	/* +7e: scripts run before each menu */
	unsigned char mon;	/* +86: monster it fights as */
	unsigned char pic;
	unsigned char f88;
	unsigned char level;	/* +89 */
	unsigned char f8a;
	unsigned char wares;	/* +8b: treasure record of what it sells */
	char music;		/* +8c: from 14 on music, below that a sound */
	unsigned char flags;	/* +8d: 2 no trade, 4 can't be charmed, 8 or mind-read */
};

struct step {			/* of a script (db_io 6: 8 to a record) */
	int a;
	unsigned char b, op;	/* see run_script */
};

struct talk {			/* the sentence being parsed, 0x42 bytes */
	int topic, plural;	/* -1 = none */
	int verb;		/* index in verbs, -1 = none */
	int phrase;		/* in phrases */
	int last_topic, last_plural, last_verb, last_question;
	int who, what, when, where, which, why, how;
	int does;		/* starts with DO */
	int question;
	int aux;		/* an auxiliary follows the subject */
	int not;
	int yes, no, maybe, hi;
	int bye;		/* ends the conversation */
	int f30;
	int thank, swear;
	int subject, object, person;	/* in pronouns */
	int topic2, plural2, verb2;
};

struct topic {
	int link;		/* < 0: that many topics before this one is the same */
	unsigned char word[18];		/* singular, then how to make the plural */
};

struct rect { unsigned char x1, y1, x2, y2; };

#ifndef VARS			/* vars.c and tables.c define these */
extern struct npc npc;
extern struct talk talk;
extern struct topic topics[];
extern int ntopics;
extern struct { char from[10], to[10]; } pronouns[];
extern char verbs[][10], fillers[][10], phrases[][10], auxiliaries[][10];
extern char questions[][10], references[][10];
extern char syn_table[][50], word_not[], word_to[];
extern int asked, last_kind, msg_hi, msg_bye, speaker, nown, own_msgs, common_msgs;
extern char msg_buf[], num_buf[], rumor[], menu_keys[];
extern char npc_flags[];
extern int npc_num, npc_leaves, npc_sound;
extern long gold_given;
extern int charm, show_gold, steal_heat;
extern int pose[][5], hide_part;
extern struct window *text_win;
extern int text_margin, text_bottom, text_row, text_col;
extern int msg_missing, event_color, text_delay;
extern struct window *active_window, *open_window();
extern struct window *cmd_win, *bottom_win, *right_win, *left_win;
extern int mouse_on, by_mouse, next_state;
extern struct rect click_rects[];
#endif
