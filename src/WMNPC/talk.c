/* WMNPC, third part: typed conversation. A sentence is put into basic words
   (expand), read word by word (parse_word), completed or questioned (clarify) and
   answered (respond). The vocabulary comes from messages 1b58-1c20. */
#include "wiz.h"
#include "npc.h"

extern char *strcpy(), *strncpy();

/* Cross out a word that has been understood. */
blank_out(s, n)
char *s;
int n;
{
	int i;

	for (i = 0; i < n; i++)
		s[i] = 'x';
}

/* Note that the sentence asks with question word k, -1 = it does not ask. */
set_question(k)
int k;
{
	talk.question = 1;
	switch (k) {
	case -1:
		talk.question = 0;
		break;
	case 0:
		talk.who = 1;
		break;
	case 1:
		talk.what = 1;
		break;
	case 2:
		talk.when = 1;
		break;
	case 3:
		talk.where = 1;
		break;
	case 4:
		talk.which = 1;
		break;
	case 5:
		talk.why = 1;
		break;
	case 6:
		talk.how = 1;
		break;
	}
}

strip_punct(s)
unsigned char *s;
{
	int i, c;

	asked = 0;
	for (i = 0; i < strlen(s); i++) {
		c = s[i];
		if (c == '?') {
			asked = 1;
			s[i] = ' ';
		} else if (c == '!' || c == '.' || c == ',')
			s[i] = ' ';
	}
}

/* Topic words are stored as WORD% (plural WORDS), WORD@ (the same) or WORD^nEND
   (n letters off, END added). */
singular(n, out)
int n;
char *out;
{
	int i;

	if ((i = find_char(topics[n].word, '%')) >= 0) {
		strncpy(out, topics[n].word, i);
		out[i] = 0;
	} else if ((i = find_char(topics[n].word, '@')) >= 0) {
		strncpy(out, topics[n].word, i);
		out[i] = 0;
	} else if ((i = find_char(topics[n].word, '^')) >= 0) {
		strncpy(out, topics[n].word, i);
		out[i] = 0;
	}
}

plural(n, out)
int n;
char *out;
{
	int j, k, i;

	if ((i = find_char(topics[n].word, '%')) >= 0) {
		strncpy(out, topics[n].word, i + 1);
		out[i] = 'S';
		out[i + 1] = 0;
	} else if ((i = find_char(topics[n].word, '@')) >= 0) {
		strncpy(out, topics[n].word, i);
		out[i] = 0;
	} else if ((i = find_char(topics[n].word, '^')) >= 0) {
		k = topics[n].word[i + 1] - '0';
		strncpy(out, topics[n].word, i - k);
		out[i - k] = 0;
		for (j = i + 2; j < strlen(topics[n].word); j++) {
			k = strlen(out);
			out[k] = topics[n].word[j];
			out[k + 1] = 0;
		}
	}
}

word_form(n, plur, out)
int n, plur;
char *out;
{
	if (plur == 0)
		singular(n, out);
	else
		plural(n, out);
}

/* Topic that s starts with, -1 = none; *plur tells the form. */
find_topic(s, plur)
char *s;
int *plur;
{
	int i, unused1;
	char one[40];
	char many[40];
	int unused2, n;

	for (i = 0; i < ntopics; i++) {
		singular(i, one);
		plural(i, many);
		n = strlen(one);
		one[n] = ' ';
		one[n + 1] = 0;
		n = strlen(many);
		many[n] = ' ';
		many[n + 1] = 0;
		if (strncmp(s, one, strlen(one)) == 0) {
			blank_out(s, strlen(one) - 1);
			*plur = 0;
			return i;
		}
		if (strncmp(s, many, strlen(many)) == 0) {
			blank_out(s, strlen(many) - 1);
			*plur = 1;
			return i;
		}
	}
	return -1;
}

/* Which of the first cnt words of a kind s starts with, -1 = none. */
find_word(s, kind, cnt)
char *s;
int kind, cnt;
{
	char buf[80];
	int n;
	register int i;

	for (i = 0; i < cnt; i++) {
		buf[0] = 0;
		switch (kind) {
		case 1:
			strcpy(buf, verbs[i]);
			break;
		case 2:
			strcpy(buf, fillers[i]);
			break;
		case 3:
			strcpy(buf, phrases[i]);
			break;
		case 4:
			strcpy(buf, auxiliaries[i]);
			break;
		case 7:
			strcpy(buf, pronouns[i].from);
			break;
		case 8:
			strcpy(buf, questions[i]);
			break;
		case 9:
			strcpy(buf, references[i]);
			break;
		}
		n = strlen(buf);
		buf[n] = ' ';
		buf[n + 1] = 0;
		if (strncmp(s, buf, strlen(buf)) == 0) {
			blank_out(s, strlen(buf) - 1);
			return i;
		}
	}
	return -1;
}

match_word(s, word)
char *s, *word;
{
	int unused;

	if (strncmp(s, word, strlen(word)) == 0) {
		blank_out(s, strlen(word) - 1);
		return 0;
	}
	return -1;
}

/* Turn YOU into ME and so on. */
swap_person(s)
char *s;
{
	int i;

	for (i = 0; i < 5; i++)
		if (strcmp(s, pronouns[i].from) == 0) {
			strcpy(s, pronouns[i].to);
			return;
		}
}

/* Pick a rumor the npc knows (kind 0) or thinks of (1) and make it the topic. The
   message has both counts, then the rumors, each ended by a slash. */
pick_rumor(out, kind)
char *out;
int kind;
{
	unsigned char buf[80];
	int n, cnt, p;
	int off[20];
	int unused, k, nsaid, nkept;

	get_message(npc.rumors, buf);
	nsaid = buf[0];
	nkept = buf[1];
	cnt = 0;
	p = 2;
	while ((n = find_char(buf + p, '/')) != -1) {
		off[cnt] = p;
		p = p + n + 1;
		cnt++;
	}
	off[cnt] = p;
	if (kind == 0) {
		if (cnt > nsaid)
			cnt = nsaid;
		k = rnd(cnt);
	} else {
		cnt -= nkept;
		k = rnd(cnt) + nkept;
	}
	n = off[k + 1] - off[k];
	strncpy(out, &buf[off[k]], n);
	out[n - 1] = 0;
	strcpy(buf, out);
	buf[n - 1] = ' ';
	buf[n] = 0;
	talk.topic = find_topic(buf, &talk.plural);
}

/* Where the word at s + p ends, -1 = there is none. */
word_end(s, p)
char *s;
int p;
{
	int n;

	n = 0;
	while (s[n + p] != 0 && s[n + p] != ' ')
		n++;
	if (n == 0)
		return -1;
	return p + n;
}

/* Replace s by the basic word it is a synonym of. */
synonym(s)
char *s;
{
	int i, p, n;
	char basic[80];
	char word[80];

	for (i = 0; i < 38; i++) {
		p = 0;
		n = find_char(&syn_table[i][p], '/');
		strncpy(basic, &syn_table[i][p], n);
		basic[n] = ' ';
		basic[n + 1] = 0;
		p = n + 1;
		do {
			n = find_char(&syn_table[i][p], '/');
			strncpy(word, &syn_table[i][p], n);
			word[n] = ' ';
			word[n + 1] = 0;
			p = p + n + 1;
			if (strncmp(s, word, strlen(word)) == 0) {
				strcpy(s, basic);
				return;
			}
		} while (syn_table[i][p] != 0);
	}
}

/* Put all words of s into their basic form. */
expand(s)
char *s;
{
	int i;
	char buf[80];
	char word[80];
	int p, e, o;

	strcpy(buf, s);
	o = 0;
	p = 0;
	do {
		while (buf[p] == ' ')
			p++;
		e = word_end(buf, p);
		if (e != -1) {
			strncpy(word, &buf[p], e - p);
			word[e - p] = ' ';
			word[e - p + 1] = 0;
			synonym(word);
			for (i = 0; i < strlen(word); i++)
				s[o + i] = word[i];
			o += strlen(word);
		}
	} while ((p = e) != -1);
	s[o] = 0;
}

/* Read the word at s into talk; returns its kind: 0 topic or IT, 1 verb, 2 filler,
   3 stock phrase, 4 auxiliary, 5 NOT, 6 TO, 7 pronoun, 8 question word, 10 unknown. */
parse_word(s)
char *s;
{
	int k, plur, t;

	if ((k = find_word(s, 2, 7)) != -1)
		return 2;
	if ((k = find_word(s, 3, 10)) != -1) {
		talk.phrase = k;
		switch (k) {
		case 0:
			talk.hi = 1;
			break;
		case 1:
			talk.bye = 1;
			break;
		case 2:
			talk.yes = 1;
			break;
		case 3:
			talk.no = 1;
			break;
		case 4:
			talk.maybe = 1;
			break;
		case 5:
			talk.thank = 1;
			break;
		case 6:
			talk.swear = 1;
			break;
		}
		return 3;
	}
	if ((k = find_word(s, 8, 7)) != -1) {
		talk.question = 1;
		talk.last_question = k;
		set_question(k);
		talk.verb = -1;
		talk.verb2 = -1;
		return 8;
	}
	if ((k = find_word(s, 4, 7)) != -1) {
		if (last_kind == 7 || last_kind == 0) {
			talk.aux = 1;
			talk.subject = talk.person;
		}
		if (k == 0)
			talk.does = 1;
		return 4;
	}
	if ((k = match_word(s, word_not)) != -1) {
		talk.not = 1;
		return 5;
	}
	if ((k = find_word(s, 1, 10)) != -1) {
		if (last_kind == 6) {
			talk.verb = -1;
			t = talk.subject;
			talk.subject = talk.object;
			talk.object = t;
		}
		if (talk.verb != -1)
			talk.verb2 = k;
		else
			talk.verb = k;
		if (last_kind == 7)
			talk.subject = talk.person;
		return 1;
	}
	if ((k = match_word(s, word_to)) != -1)
		return 6;
	if ((k = find_word(s, 9, 11)) != -1) {
		if (talk.topic == -1 || talk.topic == 0) {
			talk.topic = talk.last_topic;
			talk.plural = talk.last_plural;
		} else if (talk.last_topic != talk.topic && talk.last_topic != 0) {
			talk.topic2 = talk.last_topic;
			talk.plural2 = talk.last_plural;
		}
		return 0;
	}
	if ((k = find_topic(s, &plur)) != -1) {
		if (last_kind == 4) {
			talk.question = 1;
			if (k == 0)
				talk.subject = 0;
		} else if (last_kind == 1) {
			if (k == 0)
				talk.object = 0;
		} else if (last_kind == 6) {
			if (k == 0)
				talk.object = 0;
		}
		if (k == 0)
			talk.person = k;
		if (talk.topic == -1 || talk.topic == 0) {
			talk.topic = k;
			talk.plural = plur;
		} else if (talk.topic != k && k != 0) {
			talk.topic2 = k;
			talk.plural2 = plur;
		}
		return 0;
	}
	if ((k = find_word(s, 7, 5)) != -1) {
		if (last_kind == 4) {
			talk.question = 1;
			talk.subject = k;
		} else if (last_kind == 1)
			talk.object = k;
		else if (last_kind == 6)
			talk.object = k;
		talk.person = k;
		return 7;
	}
	if (last_kind == 6)
		talk.verb = -1;
	return 10;
}

/* Print s in the text window, broken between words. At the start ! is a new line,
   % a pause and @ waits for a key. */
say(s, color)
unsigned char *s;
int color;
{
	int k, n;
	char buf[80];
	char *p;
	int x, y;

	k = 1;
	while (k != 0) {
		switch (*s) {
		case '@':
			x = text_win->cx;
			y = text_win->cy;
			wait_enter();
			set_cursor(text_win, 0x27, 4);
			win_putc(text_win, ' ', 0);
			set_cursor(text_win, x, y);
			next_line(text_win);
			next_line(text_win);
			s++;
			break;
		case '%':
			anim_delay(text_delay);
			s++;
			break;
		case '!':
			next_line(text_win);
			s++;
			break;
		default:
			k = 0;
			break;
		}
	}
	strcpy(buf, s);
	p = buf;
	while (strlen(p) > 0) {
		k = find_char(p, ' ');
		n = k < 0 ? strlen(p) : k;
		if (text_win->cx + n + 1 > text_win->w)
			next_line(text_win);
		if (text_win->cx == 0)
			text_win->cx++;
		if (k >= 0) {
			p[k] = 0;
			win_puts(text_win, p, color);
			text_win->cx++;
			p += k;
			p += 1;
		} else {
			win_puts(text_win, p, color);
			text_win->cx++;
			*p = 0;
		}
	}
}

/* Say message msg with str in place of ^. */
say_about(msg, str)
int msg;
char *str;
{
	int unused;
	char buf[80];

	get_message(msg, buf);
	str_subst(buf, str, '^');
	say(buf, 5);
	next_line(text_win);
}

say_lines(msg)
int msg;
{
	char buf[80];

	do {
		get_message(msg, buf);
		if (msg_missing == 0) {
			say(buf, 5);
			msg++;
		}
	} while (msg_missing == 0);
	next_line(text_win);
}

/* See whether the sentence makes sense, or ask back; 0 = answer it. */
clarify()
{
	int unused;
	char word[80];
	char buf[80];

	if (talk.verb == -1 && talk.does == 1)
		talk.verb = 1;
	if (talk.topic2 != -1) {
		word_form(talk.topic, talk.plural, word);
		swap_person(word);
		get_message(0x640, buf);
		str_subst(buf, word, '^');
		say(buf, 5);
		word_form(talk.topic2, talk.plural2, word);
		swap_person(word);
		say_about(0x641, word);
		return -1;
	}
	if (talk.phrase == -1 && talk.topic == -1) {
		if (talk.verb != -1)
			say_about(0x642, verbs[talk.verb]);
		else if (rnd(2) == 0)
			say_about(0x643, "");
		else
			say_about(0x644, "");
		return -1;
	}
	if (talk.verb2 != -1) {
		if (talk.topic != -1) {
			word_form(talk.topic, 1, word);
			swap_person(word);
			say_about(0x645, word);
			talk.last_verb = 1;
			talk.last_topic = talk.topic;
			talk.last_plural = talk.plural;
			talk.last_question = 1;
		} else
			say_about(0x646, "");
		return -1;
	}
	if (talk.phrase == -1 && talk.verb == -1) {
		if (talk.topic != -1) {
			talk.question = 1;
			talk.what = 1;
			talk.verb = 1;
			return 0;
		}
		say_about(0x647, "");
		return -1;
	}
	return 0;
}

/* Answer a stock phrase. */
reply_phrase()
{
	talk.verb = -1;
	talk.topic = -1;
	talk.plural = 0;
	switch (talk.phrase) {
	case 0:
		say_about(msg_hi, "");
		break;
	case 1:
		if (msg_bye > 0) {
			say_about(msg_bye, "");
			anim_delay(text_delay);
		}
		break;
	case 2:
		say_about(0x648, "");
		talk.verb = talk.last_verb;
		talk.topic = talk.last_topic;
		talk.plural = talk.last_plural;
		talk.question = 1;
		set_question(talk.last_question);
		break;
	case 3:
		say_about(0x649, "");
		talk.last_question = -1;
		break;
	case 4:
		say_about(0x64a, "");
		break;
	case 5:
		say_about(0x64b, "");
		break;
	case 6:
		say_about(0x64c, "");
		party[speaker].react[npc_num] = party[speaker].react[npc_num] - (rnd(5) + 1);
		if (rnd(2) == 1)
			talk.bye = 1;
		break;
	case 7:
		say_about(0x64d, "");
		talk.topic = -1;
		talk.plural = 0;
		talk.verb = -1;
		talk.last_topic = -1;
		talk.last_plural = 0;
		talk.last_verb = -1;
		talk.last_question = -1;
		break;
	case 8:
		say_about(0x64e, "");
		break;
	case 9:
		say_about(0x64f, "");
		if (rnd(2) == 1 && party[speaker].react[npc_num] < 50)
			party[speaker].react[npc_num] += rnd(3) + 1;
		break;
	}
}

/* Say message msg, which may also be a script ($ and its number); if it is empty
   tell that the npc does not know what message alt names. */
say_topic(msg, alt)
int msg, alt;
{
	unsigned char buf[80];
	char what[80];

	get_message(msg, buf);
	get_message(alt, what);
	if (buf[0] == 0)
		say_about(0x650, what);
	else if (buf[0] == '$') {
		if (run_script(speaker, buf[1]) == 1)
			talk.bye = 1;
	} else
		say_about(msg, "");
}

/* First of the five messages of topic n: the word, who, what, how and where. */
topic_msg(n)
int n;
{
	if (n < nown)
		return n * 5 + own_msgs;
	return (n - nown) * 5 + common_msgs;
}

/* Answer about a topic. */
reply_topic()
{
	int k, m;
	char buf[80];

	k = talk.topic;
	if (topics[talk.topic].link < 0)
		k += topics[talk.topic].link;
	m = topic_msg(k);
	switch (talk.verb) {
	case 0:		/* TELL */
		if (talk.question == 1 && k == 0 && (talk.who == 1 || talk.what == 1)) {
			if (npc.rumors > 0) {
				pick_rumor(buf, 0);
				say_about(0x651, buf);
			} else
				say_about(0x666, "");
			return;
		}
		if (talk.question == 0 && talk.aux == 0) {
			talk.question = 1;
			talk.what = 1;
		}
		if (talk.question == 1 && (talk.how == 1 || talk.what == 1)) {
			say_topic(m + 3, 0x659);
			return;
		}
	case 1:		/* IS */
	case 2:
	case 3:
		if (talk.question == 1) {
			if (talk.who == 0 && talk.what == 0 && talk.when == 0 && talk.where == 0
			    && talk.which == 0 && talk.why == 0 && talk.how == 0)
				talk.what = 1;
			if (talk.who == 1) {
				if (topics[k].link != 0) {
					word_form(talk.topic, talk.plural, buf);
					say_about(0x652, buf);
					return;
				}
				say_topic(m + 1, 0x653);
				return;
			}
			if (talk.what == 1) {
				say_topic(m + 2, 0x654);
				return;
			}
			if (talk.when == 1) {
				say_about(0x655, "");
				return;
			}
			if (talk.where == 1) {
				say_topic(m + 4, 0x656);
				return;
			}
			if (talk.which == 1) {
				say_about(0x657, "");
				return;
			}
			if (talk.why == 1) {
				say_topic(m + 2, 0x658);
				return;
			}
			if (talk.how == 1) {
				if (k == 0) {
					say_about(0x65a, "");
					return;
				}
				say_about(0x65b, "");
				return;
			}
		} else {
			if (k == 0) {
				say_about(0x65c, "");
				return;
			}
			say_about(0x663, "");
			return;
		}
		break;
	case 4:		/* HAVE */
		if (talk.question == 1) {
			if (talk.subject == 0) {
				if (talk.what == 1)
					say_about(0x667, "");
				else
					say_about(0x65f, "");
				return;
			}
			say_about(0x65b, "");
			return;
		}
		if (k == 0) {
			say_about(0x660, "");
			return;
		}
		say_about(0x65b, "");
		return;
	case 5:		/* WANT */
		if (talk.question == 1) {
			if (talk.subject == 0) {
				if (talk.what == 1)
					say_about(0x668, "");
				else
					say_about(0x65f, "");
				return;
			}
			say_about(0x65b, "");
			return;
		}
		if (talk.subject > 0) {
			say_topic(m + 3, 0x659);
			return;
		}
		say_about(0x664, "");
		return;
	case 6:		/* GIVE */
	case 7:
		if (talk.question == 1) {
			say_about(0x65f, "");
			return;
		}
		say_about(0x665, "");
		return;
	case 8:		/* USE */
		if (talk.question == 1) {
			if (talk.who == 1) {
				say_about(0x65e, "");
				return;
			}
			if (talk.what == 1) {
				say_topic(m + 2, 0x654);
				return;
			}
			if (talk.where == 1) {
				say_topic(m + 4, 0x656);
				return;
			}
			if (talk.which == 1) {
				say_about(0x657, "");
				return;
			}
			if (talk.when == 1) {
				say_about(0x655, "");
				return;
			}
			say_topic(m + 3, 0x659);
			return;
		}
		say_about(0x661, "");
		return;
	case 9:		/* GET */
		if (talk.question == 1) {
			if (talk.who == 1 || talk.which == 1) {
				say_about(0x65e, "");
				return;
			}
			if (talk.what == 1) {
				say_about(0x662, "");
				return;
			}
			if (talk.where == 1) {
				say_topic(m + 4, 0x656);
				return;
			}
			if (talk.when == 1) {
				say_about(0x655, "");
				return;
			}
			say_topic(m + 3, 0x659);
			return;
		}
		say_about(0x663, "");
		return;
	}
}

respond()
{
	if (talk.phrase != -1 && (talk.verb == -1 || talk.topic == -1))
		reply_phrase();
	if (talk.verb != -1 && talk.topic != -1) {
		reply_topic();
		talk.last_topic = talk.topic;
		talk.last_plural = talk.plural;
		talk.last_verb = talk.verb;
		talk.last_question = -1;
	}
}

/* Load the npc's topics and the ones everybody knows, every fifth message. */
load_topics(own, common)
int own, common;
{
	int i;
	unsigned char buf[80];

	i = 0;
	do {
		get_message(own, buf);
		if (msg_missing == 0) {
			topics[i].link = buf[0] - ' ';
			strcpy(topics[i].word, &buf[1]);
			own += 5;
			i++;
		}
	} while (msg_missing == 0);
	nown = i;
	do {
		get_message(common, buf);
		if (msg_missing == 0) {
			topics[i].link = buf[0] - ' ';
			strcpy(topics[i].word, &buf[1]);
			common += 5;
			i++;
		}
	} while (msg_missing == 0);
	ntopics = i;
}

load_pronouns(msg, cnt)
int msg, cnt;
{
	int i;

	for (i = 0; i < cnt; i++) {
		get_message(i * 2 + msg, pronouns[i].from);
		get_message(i * 2 + msg + 1, pronouns[i].to);
	}
}

load_words(msg, cnt, to)
int msg, cnt;
char (*to)[10];
{
	int i;

	for (i = 0; i < cnt; i++)
		get_message(msg + i, to[i]);
}

load_synonyms(msg, cnt)
int msg, cnt;
{
	int i;

	for (i = 0; i < cnt; i++)
		get_message(msg + i, syn_table[i]);
}

load_vocab()
{
	common_msgs = 0x1f40;
	own_msgs = npc.topics;
	msg_hi = npc.hi;
	msg_bye = npc.bye;
	load_topics(own_msgs, common_msgs);
	load_words(0x1b58, 10, verbs);
	load_words(0x1b76, 7, questions);
	get_message(0x1b80, word_not);
	get_message(0x1b81, word_to);
	load_words(0x1b8a, 7, auxiliaries);
	load_pronouns(0x1b9e, 5);
	load_words(0x1bb2, 11, references);
	load_words(0x1bd0, 10, phrases);
	load_words(0x1be4, 7, fillers);
	load_synonyms(0x1bf8, 38);
}

/* Ask member who the question in the messages from msg + 2. Message msg lists the
   answers, each a script number, a word and a slash; returns the number of the one
   found, or with again set 1 for any other answer. */
ask(who, msg, again)
int who, msg, again;
{
	char buf[50];
	char *p;
	char text[20];
	unsigned char ans[80];
	int i, max, n;

	get_message(msg, ans);
	get_message(0x5e9, text);
	str_subst(text, party[who].name, '^');
	max = 37 - strlen(text);
	for (;;) {
		say_lines(msg + 2);
		win_puts(text_win, text, 1);
		text_win->cx++;
		read_line(text_win, buf, max, 6, 0);
		next_line(text_win);
		i = strlen(buf);
		buf[i] = ' ';
		buf[i + 1] = 0;
		expand(buf);
		i = 0;
		do {
			n = find_char(&ans[i + 1], '/');
			p = buf;
			while (*p != 0) {
				if (strncmp(p, &ans[i + 1], n) == 0)
					return ans[i];
				p++;
			}
			i = i + n + 2;
		} while (ans[i] != 0);
		if (again == 1)
			return 1;
	}
}

/* Let member n talk with the npc. */
converse(n)
int n;
{
	char buf[80];
	int i;
	char text[17];
	int max;

	speaker = n;
	setmem(&talk, sizeof(talk), 0);
	talk.last_topic = -1;
	talk.last_plural = 0;
	talk.last_verb = -1;
	talk.last_question = -1;
	text_margin = 0;
	text_col = 0;
	text_row = 0;
	win_hide(active_window);
	win_hide(bottom_win);
	text_win = open_window(0, 0x13, 0x28, 5, 0x1e, -1, 0, 1);
	get_message(0x5e9, text);
	str_subst(text, party[n].name, '^');
	max = 37 - strlen(text);
	set_cursor(text_win, text_margin, 0);
	do {
		win_puts(text_win, text, 1);
		text_win->cx++;
		read_line(text_win, buf, max, 6, 0);
		next_line(text_win);
		strip_punct(buf);
		i = strlen(buf);
		buf[i] = ' ';
		buf[i + 1] = 0;
		expand(buf);
		i = 0;
		talk.topic = -1;
		talk.plural = 0;
		talk.verb = -1;
		talk.phrase = -1;
		talk.who = 0;
		talk.what = 0;
		talk.when = 0;
		talk.where = 0;
		talk.which = 0;
		talk.why = 0;
		talk.how = 0;
		talk.does = 0;
		talk.question = asked;
		talk.aux = 0;
		talk.not = 0;
		talk.yes = 0;
		talk.no = 0;
		talk.maybe = 0;
		talk.hi = 0;
		talk.bye = 0;
		talk.f30 = 0;
		talk.thank = 0;
		talk.swear = 0;
		talk.subject = 0;
		talk.object = 1;
		talk.person = -1;
		talk.topic2 = -1;
		talk.plural2 = 0;
		talk.verb2 = -1;
		do {
			while (buf[i] == ' ')
				i++;
			last_kind = parse_word(&buf[i]);
		} while ((i = word_end(buf, i)) != -1);
		if (strlen(buf) > 0 && clarify() == 0)
			respond();
	} while (talk.bye != 1);
	close_window(text_win, 0);
	text_win = 0;
	win_show(active_window);
	win_show(bottom_win);
}
