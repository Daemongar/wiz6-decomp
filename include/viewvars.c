/* Variables of the maze view (mazeview.c), for the vars.c of each overlay that has it. */

#include "view.h"

int vdepth;
char view_a[4][3];
int view_b[4][3];
char view_c[4][3];
char vis[7][8];
char view_d[4][3];
int view_e[4][3];
int ndq;
struct dq dq[30];
int vparity;
int vparity2;
int vmaxdepth;
int vk_ahead;
int vk_left;
int vk_right;
int vk_sidel;
int vk_sider;
