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
	~ contact@spaceflower3001.xyz
	~ build a rocket ship to sail the stars
*/

/* Check this symbol to see whether your program expects to use that standard, */
/* must be placed before the include statements. */
#define _XOPEN_SOURCE_EXTENDED

#include <locale.h>
#include <menu.h>
#include <ncurses.h> 	/* Use extended curses library. */
#include <signal.h>
#include <stdlib.h>



/* Determine number of element in array. */
#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

/* Key mapping for clarity. */
#define KEY_J 'j'
#define KEY_K 'k'
#define KEY_Q 'q'
#define KEY_Z 'z'
#define KEY_RETURN 10

/* Symbols. */
#define s_yes          "\u2726" 	/* ✦  */
#define s_no           "\u2a2f" 	/* ☒  */
#define s_bed          "\u1f6cf"    	/* 🛏 */
#define s_build        "\u1f6e0"  	/* 🛠 */
#define s_go           "\u1f30c"     	/* 🎇 */
#define s_select       "\u1f680" 	/* ☜  */
#define s_rocket       "\u261a"  	/* 🚀 */
#define s_hand         "\u261c" 	/* ☜  */
#define s_blank        ""
#define s_blank_space  " "

const bool EXIT = false; 	/* Const state. */

/* Game state. */
typedef enum
{
	STATE_TEST,
	STATE_MENU_TITLE,
	STATE_CONTROLS,
	STATE_GAME,
	STATE_END
} game_state;



/* Function declarations. */
/* Test function to see what choice is selected. */
void
func(char *name);



char *choices[] = {
                        s_yes,
                        s_no,
                  };

/* This array is used so that new_item has an empty description. */
char *blank_desc[] = {
                        s_blank,
                     };

game_state current_game_state = STATE_TEST; 	/* Initialize current game state. */

/* Test function to see what choice is selected. */
void
func(char *name)
{	move(0, 0);
	clrtoeol(); 	/* Clears the line from the current cursor to end of the line. */
	mvprintw(0, 0, "item selected is : %s", name);
	refresh();
}

int
main(int argc, char **argv)
{
	/* Initalize ncurses. */
	setlocale(LC_ALL, "");       /* Support unicode utf-8 and wide chars, must be before initscr() */
	initscr(); 	       	     /* Initialize ncurses data structures. */
	noecho(); 	       	     /* Don't echo user input to the screen. */
	cbreak(); 	       	     /* Disable line buffering. */
	curs_set(FALSE);       	     /* Hide cursor. */
	keypad(stdscr, TRUE);        /* Enable function keys and special keys. */

	int c; 			     /* User input capture, used for getch() */
        int n_choices; 		     /* Store number of choices in the menu. */
	ITEM **dialog_choices; 	     /* Array of pointers to ITEM objects, each ITEM is a choice in the menu, double pointer for dynamic allocation. */
	MENU *dialog_menu; 	     /* Pointer to a MENU structure, dialog_menu will create and manage the items. */


	// Set up the signal handler for SIGWINCH
    	/* signal(SIGWINCH, handle_sigwinch); */


	/* If terminal does not support color. */
	if (!has_colors())
	{
		endwin();
		printf("Your terminal does not support colors. Please enable colors to play this game.\n");
		return -1;
	}
	else
	{
		start_color();
		init_color(COLOR_YELLOW, 1000, 792, 0); 	/* Redefine yellow to be a golden color. */
		init_pair(1, COLOR_YELLOW, COLOR_BLACK); 	/* Initialize color pair. */
		bkgd(COLOR_PAIR(1)); 			 	/* Set the background text to be golden. */
		clear();
	}

	/* Initialize items. */
        n_choices = ARRAY_SIZE(choices); 	/* Calculate number of choices in choices array, using ARRAY_SIZE macro. */

 	/* (ITEM **) is a type cast calloc initializes allocated memory to zero. */
        dialog_choices = (ITEM **)calloc(n_choices + 1, sizeof(ITEM *));
	if (dialog_choices == NULL)
	{
		endwin();
        	fprintf(stderr, "memory allocation failed for dialog_choices ");
		return -1;
	}

        for(int i = 0; i < n_choices; ++i)
	{       dialog_choices[i] = new_item(choices[i], blank_desc[i]);    /* Create new menu item in the array. */
		if (dialog_choices[i] == NULL)
		{
            		endwin();

            		fprintf(stderr, "memory allocation failed for item %d ", i);
            		/* Free previously allocated items before exiting. */
		   	for (int j = 0; j < i; j++)
				free_item(dialog_choices[j]);
		    	free(dialog_choices);
		    	return -1;
		}
		set_item_userptr(dialog_choices[i], func);                  /* Set user pointer. */
	}
	dialog_choices[n_choices] = (ITEM *)NULL; 			    /* Set last entry in the menu to NULL, to indicate the end of the list. */

	/* Create dialog menu. */
	dialog_menu = new_menu((ITEM **)dialog_choices);
	if (dialog_menu == NULL)
	{
		endwin();
		fprintf(stderr, "memory allocation failed for dialog_menu "); 	/* Free allocated items and choices before exiting. */
		for (int i = 0; i < n_choices; ++i)
			free_item(dialog_choices[i]);
		free(dialog_choices);
		return -1;
    	}

	/* Retrieve dimensions of the given window. */
	int y_max, x_max;
	getmaxyx(stdscr, y_max, x_max);

    	/* Create a new window for the menu. */
  	WINDOW* menu_win = newwin(6, x_max - 12, y_max - 8, 5);
    	wbkgd(menu_win, COLOR_PAIR(1)); 	/* Set menu_win to golden. */
    	box(menu_win, 0, 0); 			/* Draw border around menu_win */

	set_menu_win(dialog_menu, menu_win);  			          	/* Set the menu to be displayed in the new window. */
	set_menu_sub(dialog_menu, derwin(menu_win, 4, x_max - 14, 1, 1)); 	/* Create a sub-window for the menu items. */
	set_menu_format(dialog_menu, 4, 1); 			      		/* Set the number of visible rows and columns. */

	post_menu(dialog_menu); 			/* Post the menu. */
	mvwprintw(menu_win, 2, 4, s_blank_space); 	/* Print blank space. */
	mvwprintw(menu_win, 1, 4, s_hand); 		/* Print hand symbol. */
	refresh(); 	    				/* Refresh standard screen. */
	wrefresh(menu_win); 				/* Refresh the menu window to show the menu. */

	/* Main loop. */
	while((c = getch()) != KEY_Q)
	{
		switch(c)
	        {	
			case KEY_RESIZE:

				endwin();
				refresh();
				clear();

				/* Initialize items. */
				n_choices = ARRAY_SIZE(choices); 	/* Calculate number of choices in choices array, using ARRAY_SIZE macro. */

				/* (ITEM **) is a type cast calloc initializes allocated memory to zero. */
				dialog_choices = (ITEM **)calloc(n_choices + 1, sizeof(ITEM *));
				if (dialog_choices == NULL)
				{
					endwin();
					fprintf(stderr, "memory allocation failed for dialog_choices ");
					return -1;
				}

				for (int i = 0; i < n_choices; ++i)
				{       dialog_choices[i] = new_item(choices[i], blank_desc[i]);    /* Create new menu item in the array. */
					if (dialog_choices[i] == NULL)
					{
						endwin();

						fprintf(stderr, "memory allocation failed for item %d ", i);
						/* Free previously allocated items before exiting. */
						for (int j = 0; j < i; j++)
							free_item(dialog_choices[j]);
						free(dialog_choices);
						return -1;
					}
					set_item_userptr(dialog_choices[i], func);                  /* Set user pointer. */
				}
				dialog_choices[n_choices] = (ITEM *)NULL; 			    /* Set last entry in the menu to NULL, to indicate the end of the list. */

				/* Create dialog menu. */
				dialog_menu = new_menu((ITEM **)dialog_choices);
				if (dialog_menu == NULL)
				{
					endwin();
					fprintf(stderr, "memory allocation failed for dialog_menu "); 	/* Free allocated items and choices before exiting. */
					for (int i = 0; i < n_choices; ++i)
						free_item(dialog_choices[i]);
					free(dialog_choices);
					return -1;
				}

				/* Retrieve dimensions of the given window. */
				getmaxyx(stdscr, y_max, x_max);

				/* Create a new window for the menu. */
				menu_win = newwin(6, x_max - 12, y_max - 8, 5);
				wbkgd(menu_win, COLOR_PAIR(1)); 	/* Set menu_win to golden. */
				box(menu_win, 0, 0); 			/* Draw border around menu_win */

				set_menu_win(dialog_menu, menu_win);  			          	/* Set the menu to be displayed in the new window. */
				set_menu_sub(dialog_menu, derwin(menu_win, 4, x_max - 14, 1, 1)); 	/* Create a sub-window for the menu items. */
				set_menu_format(dialog_menu, 4, 1); 			      		/* Set the number of visible rows and columns. */

				post_menu(dialog_menu); 	/* Post the menu. */
				refresh(); 	    		/* Refresh standard screen */
				wrefresh(menu_win); 		/* Refresh the menu window to show the menu. */

				mvwprintw(menu_win, 2, 4, s_blank_space);
				mvwprintw(menu_win, 1, 4, s_hand);

				break;
			/* Arrow keys and j/k support. */
			case KEY_J:
			case KEY_DOWN:
				menu_driver(dialog_menu, REQ_DOWN_ITEM); /* ncurses function to update state of menu, REQ_DOWN_ITEM selects the bottom item. */
				mvwprintw(menu_win, 1, 4, s_blank_space);
				mvwprintw(menu_win, 2, 4, s_hand);
				wrefresh(menu_win); 			 /* Refresh the menu window to show the menu, used since getch doesn't refresh the dialog box */
				break;
			case KEY_K:
			case KEY_UP:
				menu_driver(dialog_menu, REQ_UP_ITEM);
				mvwprintw(menu_win, 2, 4, s_blank_space);
				mvwprintw(menu_win, 1, 4, s_hand);
				wrefresh(menu_win); 			/* Refresh the menu window to show the menu, used since getch doesn't refresh the dialog box */
				break;
			/* KEY_RETURN and KEY_Z do the same thing. */
			case KEY_RETURN:
			case KEY_Z:
			{	ITEM *cur;                   		/* Single entry in a menu. */
				void (*p)(char *); 	     		/* Function pointer, points to away function that matches the signature. */
				cur = current_item(dialog_menu); 	/* Retrieve currently selected item, sign it to cur */
				p = item_userptr(cur);       		/* Retrieve pointer item, assign to p. */
				p((char *)item_name(cur));   		/* This function is called with the item's name as an argument. */
				break;
			}
		}
		/* refresh(); */
		wrefresh(menu_win); 	/* Refresh the menu window to show changes. */
	}

	/* Clean up. */
	for(int i = 0; i < n_choices; ++i) 	/* Free memory for each menu item */
		free_item(dialog_choices[i]);
    	free(dialog_choices); 			/* Free the array of item pointers */
	free_menu(dialog_menu); 	        /* Free memory of the memory itself. */
	unpost_menu(dialog_menu);   		/* Remove menu from screen. */
	delwin(menu_win);
	endwin(); 		                /* End curses. */

	return 0;
}
