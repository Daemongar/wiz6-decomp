/* Prototypes for Aztec C86 4.10d library routines found in Wizardry 6 (small model:
 * int and pointers are 16 bits; "far" pointers are passed as unsigned long seg:off).
 * One prototype per line; the function is matched by name (Aztec appends '_'). */
char *strcpy(char *dst, char *src);
char *strcat(char *dst, char *src);
char *strncat(char *dst, char *src, int n);
char *strncpy(char *dst, char *src, int n);
int strcmp(char *a, char *b);
int strncmp(char *a, char *b, int n);
int strlen(char *s);
int sprintf(char *buf, char *fmt, ...);
int format(int (*putfn)(int), char *fmt, int *args);
long atol(char *s);
int open(char *name, int mode);
int creat(char *name, int mode);
int read(int fd, char *buf, unsigned len);
int write(int fd, char *buf, unsigned len);
int _read(int fd, char *buf, unsigned len);
int _write(int fd, char *buf, unsigned len);
int close(int fd);
long lseek(int fd, long pos, int how);
int unlink(char *name);
int rename(char *oldname, char *newname);
int isatty(int fd);
char *malloc(unsigned size);
char *realloc(char *p, unsigned size);
int free(char *p);
char *sbrk(int incr);
int brk(char *addr);
void movmem(char *src, char *dst, unsigned len);
void setmem(char *dst, unsigned len, int val);
void swapmem(char *a, char *b, unsigned len);
void movblock(unsigned long src, unsigned long dst, unsigned len);
int bdos(int func, int dx, int cx);
int _csread(int fd, char *codeaddr, unsigned len);
int ovloader(char *name, ...);
void exit(int status);
void _exit(int status);
