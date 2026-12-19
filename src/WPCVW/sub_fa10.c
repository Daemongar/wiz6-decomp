/* WPCVW: CS:FA10 */

extern int dat_4fce, dat_363a, dat_43ce;
extern int dat_4fb0, dat_3342, dat_4fb2, dat_4fb6;
extern char dat_553e[];

sub_fa10()
{
	int i;
	int j;

	dat_4fce = 5;
	dat_363a = 5;
	sub_075b(0x12c, dat_553e);
	for (i = 0; i < dat_43ce; i++)
		sub_f8c6(i);
	sub_31d1(dat_4fb0);
	sub_31d1(dat_3342);
	sub_31d1(dat_4fb2);
	sub_09fb(dat_3342, 0);
	sub_32be(dat_4fb6, 0x1a, 3, 0);
	sub_3118(dat_4fb6);
	for (j = 0; j < 5; j++) {
		sub_030b(dat_4fb6, 0x13, j);
		sub_23e3(dat_4fb6, 0x1b, 3);
	}
	sub_31d1(dat_4fb6);
	sub_0a42(dat_4fb2, 0);
}
