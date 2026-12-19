/* WINIT overlay entry, CS:4572 */

#include "wiz.h"

ovmain()
{
	switch (game_state) {
	case 0:
		sub_4a89();
		break;
	case 1:
		sub_4f57();
		break;
	case 8:
		sub_535a();
		break;
	case 2:
		sub_54a7();
		break;
	}
	return 0;
}
