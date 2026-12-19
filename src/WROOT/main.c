/* WROOT: main loop. Each overlay sets game_state before returning, and main
 * loads the overlay that handles the new state. */

extern int game_state;		/* DS:363A */
extern int game_state_arg;	/* DS:363C */

main()
{
	int r;

	game_state = 0;
	for (;;) {
		switch (game_state) {
		case 8:
			need_disk(3, 0);
		case 0:
		case 1:
		case 2:
			r = ovloader("WINIT");
			break;
		case 7:
		case 24:
			need_disk(1, 0);
		case 4:
			r = ovloader("WBASE");
			break;
		case 25:
			need_disk(2, game_state_arg);
			game_state = 5;
		case 5:
		case 6:
		case 23:
			r = ovloader("WMAZE");
			break;
		case 10:
		case 11:
		case 14:
			r = ovloader("WMELE");
			break;
		case 12:
			r = ovloader("WPOPS");
			break;
		case 13:
			r = ovloader("WMEXE");
			break;
		case 15:
		case 21:
			r = ovloader("WTREA");
			break;
		case 16:
			r = ovloader("WPCMK");
			break;
		case 17:
		case 22:
			r = ovloader("WPCVW");
			break;
		case 18:
			r = ovloader("WMNPC");
			break;
		case 19:
		case 20:
			r = ovloader("WDOPT");
			break;
		case 3:
			shutdown(0);
			exit(0);
			break;
		}
		wait_sound();
	}
}
