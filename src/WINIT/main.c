/* WINIT overlay entry, CS:4572 */

#include "wiz.h"

ovmain()
{
	switch (game_state) {
	case 0:
		startup();
		break;
	case 1:
		title();
		break;
	case 8:
		graveyard();
		break;
	case 2:
		setup_screen();
		break;
	}
	return 0;
}
