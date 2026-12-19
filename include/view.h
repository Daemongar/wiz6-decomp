/* Maze view, see mazeview.c. */

struct dq {			/* maze draw queue entry, 11 bytes */
	int x, y, a, b;
	unsigned char slot, glyph, c;
};
