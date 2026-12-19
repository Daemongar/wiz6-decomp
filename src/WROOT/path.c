/* WROOT: data file paths, CS:0c82-0d26 */

extern unsigned char cfg_layout;	/* install layout: 0-5 */
extern char data_dirs[][20];	/* DS:3540, "C:..." style prefixes */
extern char path_buf[];		/* DS:35ea */
char *strcat();

/* Copy src to dst up to and including the first ch; NUL-terminate. */
copy_thru(dst, src, ch)
char *dst, *src;
char ch;
{
	int i, done;

	i = 0;
	done = 0;
	while (src[i] != 0 && done == 0) {
		dst[i] = src[i];
		done = src[i] == ch ? 1 : 0;
		i++;
	}
	dst[i] = 0;
}

/* Drive prefix of data_dirs[which] (only used when cfg_layout == 5) + name. */
char *
make_path(name, which)
char *name;
int which;
{
	which = cfg_layout == 5 && which == 1 ? 1 : 0;
	copy_thru(path_buf, data_dirs[which], ':');
	strcat(path_buf, name);
	return path_buf;
}
