struct range {			/* MSG.HDR: what messages a block has */
	int first;		/* first message number in this block */
	int offset;		/* offset of the first message in its page */
	unsigned char count;
	unsigned char page;	/* 1 KB page of the message file */
};

struct msghdr {			/* MSG.HDR, 0x13ee bytes, DS:0848 */
	int nblocks;		/* how many are in use */
	struct range blocks[850];
};
