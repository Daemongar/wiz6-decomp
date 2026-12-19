/* WROOT: data file paths, CS:0c82-0d26 */

#include "hdr.h"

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

/* Drive prefix of scen_hdr.dirs[which] (only used when its layout is 5) + name. */
char *
make_path(name, which)
char *name;
int which;
{
	which = scen_hdr.layout == 5 && which == 1 ? 1 : 0;
	copy_thru(path_buf, scen_hdr.dirs[which], ':');
	strcat(path_buf, name);
	return path_buf;
}
