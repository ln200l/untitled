/*
                           .:.
                        .::..:
                      .:.   -
                  ..:.::.  -.
              .:.  -    .-:
            .-.   .=.    ::.
            ....... --..-  ::
                    .:  -   :.
                   .-    ::.-.
                   :       ..
                   :
                   :.
                   -.:.
                   .:
                    =:
                  ..  -
                      .:
                       :
                       :.
                       -
                     ::
                   .:.

	~
	~ spaceflower3001
	~ 2024
	~ spaceflower3001@gmail.com
	~ build a rocket ship to sail the stars
*/

// Check this symbol to see whether your program expects to use that standard, 
// must be placed before the include statements.
# define _XOPEN_SOURCE_EXTENDED  

#include <locale.h>
#include <curses.h>
#include <signal.h>
#include <stddef.h>

/* Symbols. */
#define s_yes "\u2726"
#define s_no "\u2a2f"
#define s_bed "\u1f6cf"
#define s_build "\u1f6e0"
#define s_go "\u1f30c"

bool EXIT = false; // Const state.

cchar_t s_select;
wchar_t c_select[] = { L'☜', L'\0' }; // Wide character array for the symbol.

// Game state.
typedef enum
{
	STATE_TEST,
	STATE_MENU_TITLE,
	STATE_CONTROLS,
	STATE_GAME,
	STATE_END
} game_state;

game_state current_game_state = STATE_TEST; // Initialize current game state.


void
handle_resize(int sig) {}

int
main(int argc, char **argv)
{
	setlocale(LC_ALL, "");       // Locale to support unicode utf-8 and wide characters, must be before initscr().
	initscr(); 	       	     // Initialize curses data structures.
	noecho(); 	       	     // Don't echo user input on to the screen.
	cbreak(); 	       	     // Disable line buffering.
	curs_set(FALSE);       	     // Hide cursor.
	// intrflush(stdscr, FALSE); // Control how interrupt signals are handled.
	// leaveok(stdscr, TRUE);    // Control cursor behavior between windows.

	int y_max;
	int x_max;

	// If terminal does not support color.
	if (!has_colors())
	{
		endwin();
		printf("Your terminal does not support colors. Please enable colors to play this game.\n");
		return -1;
	}
	else
	{
		start_color();
		init_color(COLOR_YELLOW, 1000, 792, 0);  // Redefine yellow to be a golden color.
		init_pair(1, COLOR_YELLOW, COLOR_BLACK); // Initialize color pair.
		bkgd(COLOR_PAIR(1)); 			 // Set the background text to be golden.
		clear();
	}

	while (current_game_state != STATE_END)
	{
		signal(SIGWINCH, handle_resize);

		// Retrieve dimensions of given window.
		getmaxyx(stdscr, y_max, x_max);

		WINDOW* menu_win = newwin(6, x_max - 12, y_max - 8, 5);

		wbkgd(menu_win, COLOR_PAIR(1)); // Set menu_win to golden.
		box(menu_win, 0, 0); 		// Draw border around menu_win.

		refresh();
		wrefresh(menu_win);

		// Enable keypad mode, makes it so we can use arrow keys.
		keypad(menu_win, TRUE);

		int ch;
		int highlight;
		char *choices[2] = {s_yes, s_no};

		setcchar(&s_select, c_select, COLOR_PAIR(1), 0, 0);

		// 'i < x' x is the number of choices in the choices array, do not include the beginning 0 element.
		for(int i = 0; i < 2; i++)
		{
			wattron(menu_win, COLOR_PAIR(1)); 	 // Give gold #ffca00 color to menu_win text.

			if(i == highlight)
				wattron(menu_win, A_REVERSE);

			mvwprintw(menu_win, i+1, 1, choices[i]); // Print highlighted option.
			mvwadd_wch(menu_win, i+1, 5, &s_select);    	// Print highlighted option.

			wattroff(menu_win, A_REVERSE); 	         // Turn highlight off.
		}

		ch = wgetch(menu_win); // Ask the user for a choice.

		switch (ch)
		{
			case 'k':
				highlight--;
				if(highlight == -1)
					highlight = 0;
				break;
			case 'j':
				highlight++;
				if(highlight == 2)
					highlight = 1;
				break;
			case 10: 	// '10' is the 'Enter' key.
				printw(" choice: %s ", choices[highlight]);
				break;
			case 'q':
				current_game_state = STATE_END;
				break;
			default:
				break;
		}

	}

	endwin(); 	// End curses.

	return 0;
}
