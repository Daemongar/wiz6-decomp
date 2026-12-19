/* WROOT: messages. MSG.DBS is read in 1 KB pages through a four-page cache;
 * a block table locates each message's page and offset. */

struct range {
	int first;		/* first message number in this block */
	int offset;		/* offset of the first message in its page */
	unsigned char count;
	unsigned char page;	/* 1 KB page of the message file */
};

extern int msg_nblocks;			/* DS:0848 */
extern struct range msg_blocks[];	/* DS:084A */

/* Binary search for the block containing number n. */
struct range *
find_msg_block(n)
int n;
{
	int lo;
	struct range *e;
	register int mid, hi;

	hi = msg_nblocks - 1;
	lo = 0;
	while (hi >= lo) {
		mid = (hi - lo) / 2 + lo;
		e = &msg_blocks[mid];
		if (e->first > n)
			hi = mid - 1;
		else if (e->first + e->count < n)
			lo = mid + 1;
		else
			return e;
	}
	return 0;
}

extern int msg_fd;			/* DS:0844 */
extern int msg_cache_tag[4];		/* DS:1C36: page held in each cache slot */
extern unsigned char msg_page[1024];	/* DS:1C3E: current page */
extern char msg_cache[4][1024];		/* DS:203E */
extern int msg_cur_page;		/* DS:303E */
extern int msg_cache_next;		/* DS:3040: slot to replace next */
extern int msg_missing;			/* DS:3042: set if the last message wasn't found */

load_msg_page(page)
int page;
{
	register int i;

	for (i = 0; i < 4; i++) {
		if (msg_cache_tag[i] == page) {
			movmem(msg_cache[i], msg_page, 1024);
			msg_cur_page = page;
			return;
		}
	}
	stop_sound();
	lseek(msg_fd, (long)page * 1024, 0);
	read(msg_fd, msg_page, 1024);
	msg_cur_page = page;
	movmem(msg_page, msg_cache[msg_cache_next], 1024);
	msg_cache_tag[msg_cache_next] = page;
	msg_cache_next = (msg_cache_next + 1) % 4;
}

get_message(n, out)
int n;
char *out;
{
	int off, k, len;
	struct range *e;
	char *p;
	char buf[255];

	if ((e = find_msg_block(n)) == 0) {
		msg_missing = 1;
		return;
	}
	if (e->page != msg_cur_page)
		load_msg_page(e->page);
	off = e->offset;
	k = e->first;
	while (n != k) {
		off += msg_page[off] + 1;
		k++;
	}
	len = msg_page[off];
	off++;
	k = len;
	p = buf;
	if (off + k > 1024) {
		movmem(&msg_page[off], p, 1024 - off);
		k -= 1024 - off;
		p += 1024 - off;
		load_msg_page(msg_cur_page + 1);
		off = 0;
	}
	movmem(&msg_page[off], p, k);
	buf[len] = 0;
	huff_decode(buf, out);
	msg_missing = 0;
}

print_message(n, win, color)
int n;
char *win;
int color;
{
	char buf[80];

	get_message(n, buf);
	if (color >= 16)
		puts_font(win, buf, color - 15);
	else
		win_puts(win, buf, color);
}

extern int db_fd;			/* DS:0842 */
extern long db_base[];			/* DS:3048: file offset of each record type */
extern unsigned char map_index[], npc_index[], chest_index[], mon_index[], pic_index[];
extern int db_recsize[];		/* DS:3300 */
extern char db_packed[];		/* DS:3338: records are compressed */

/* Read (mode 0) or write (mode 1) record `index` of type `type`. */
db_io(type, buf, index, mode)
int type;
char *buf;
int index, mode;
{
	char tmp[255];

	switch (type) {
	case 2:
	case 3:
		index = map_index[index];
		break;
	case 5:
		index = npc_index[index];
		break;
	case 7:
		index = chest_index[index];
		break;
	case 4:
		index = mon_index[index];
		break;
	case 8:
		index = pic_index[index];
		break;
	}
	stop_sound();
	lseek(db_fd, (long)index * db_recsize[type] + db_base[type], 0);
	if (db_packed[type] == 0) {
		if (mode == 0)
			read(db_fd, buf, db_recsize[type]);
		else if (mode == 1)
			write(db_fd, buf, db_recsize[type]);
	} else if (mode == 0) {
		read(db_fd, tmp, db_recsize[type]);
		huff_decode(tmp, buf);
	}
}
