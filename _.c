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

	~ spaceflower3001
	~ 2025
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

/* Function declarations. */
static void print_choice(char *name);
static void show_controls();
static void handle_controls_input(int c);
static void choice_menu_init();
static void choice_menu_destroy();

static int dialog_count = 0;
static MENU *dialog_menu = NULL; 	     /* Pointer to a MENU structure, dialog_menu will create and manage the items. */
static ITEM **dialog_items = NULL;
static WINDOW *choice_menu_window = NULL;
static WINDOW *choice_menu_subwindow = NULL;

/* Game state. */
typedef enum
{
	STATE_TEST,
	STATE_TITLE,
	STATE_CONTROLS,
	STATE_GAME,
	STATE_END
} game_state;

/* Function declarations. */
char *choices[] = { s_yes, s_no };

/* This array is used so that new_item has an empty description. */
char *blank_desc[] = { s_blank };

/* Initialize current game state. */
game_state current_game_state = STATE_CONTROLS;

/* Test function to see what choice is selected. */
static void
print_choice(char *name)
{
	move(0, 0); /* Move position to top left. */
	clrtoeol(); /* Clears the line from the current cursor to end of the line. */
	mvprintw(0, 0, "item selected is : %s", name);
	refresh();
}

static void
show_controls()
{
	mvprintw(0, 0, "Controls:");
	mvprintw(1, 0, "J/Down = Move down");
	mvprintw(2, 0, "K/Up = Move up");
	mvprintw(3, 0, "Z/Enter = Select");
	mvprintw(4, 0, "Q = Quit");
	refresh();
}

static void
handle_controls_input(int c)
{
	/* Leave controls. */
	if (c == KEY_RETURN || c == KEY_Z)
	{
		current_game_state = STATE_TEST;
		clear();
		refresh();
	}
}

static void
choice_menu_init()
{
	ITEM **dialog_choices = NULL; /* Array of pointers to ITEM objects, each ITEM is a choice in the menu, double pointer for dynamic allocation. */
        int n_choices = 0;  	      /* Store number of choices in the menu. */
	/* Initialize items. */
        n_choices = ARRAY_SIZE(choices); 	/* Calculate number of choices in choices array, using ARRAY_SIZE macro. */
 	/* (ITEM **) is a type cast calloc initializes allocated memory to zero. */
        dialog_choices = (ITEM **)calloc(n_choices + 1, sizeof(ITEM *));
	if (dialog_choices == NULL)
	{
		endwin();
        	fprintf(stderr, "memory allocation failed for dialog_choices ");
		return;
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
		    	return;
		}
		set_item_userptr(dialog_choices[i], print_choice);            /* Set user pointer. */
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
		return;
	}
	/* Retrieve dimensions of the given window. */
	int y_max = 0;
	int x_max = 0;
	getmaxyx(stdscr, y_max, x_max);
    	/* Create a new window for the menu. */
	choice_menu_window = newwin(6, x_max - 12, y_max - 8, 5);
	choice_menu_subwindow = derwin(choice_menu_window, 4, x_max - 14, 1, 1);
    	wbkgd(choice_menu_window, COLOR_PAIR(1)); 	/* Set choice_menu_window to golden. */
    	box(choice_menu_window, 0, 0); 			/* Draw border around choice_menu_window */
	set_menu_win(dialog_menu, choice_menu_window);  			          	/* Set the menu to be displayed in the new window. */
	set_menu_sub(dialog_menu, choice_menu_subwindow);
	set_menu_format(dialog_menu, 4, 1); 			      		/* Set the number of visible rows and columns. */
	post_menu(dialog_menu); 			/* Post the menu. */
	mvwprintw(choice_menu_window, 2, 4, s_blank_space); 	/* Print blank space. */
	mvwprintw(choice_menu_window, 1, 4, s_hand); 		/* Print hand symbol. */
	refresh(); 	    				/* Refresh standard screen. */
	wrefresh(choice_menu_window); 				/* Refresh the menu window to show the menu. */
}

static void
choice_menu_input(int c)
{
	ITEM *cur = NULL;
	switch (c)
	{
		case KEY_J:
		case KEY_DOWN:
			menu_driver(dialog_menu, REQ_DOWN_ITEM); /* ncurses function to update state of menu, REQ_DOWN_ITEM selects the bottom item. */
			mvwprintw(choice_menu_window, 1, 4, s_blank_space);
			mvwprintw(choice_menu_window, 2, 4, s_hand);
			wrefresh(choice_menu_window); 			 /* Refresh the menu window to show the menu, used since getch doesn't refresh the dialog box */
			break;
		/* Arrow keys and j/k support. */
		case KEY_K:
		case KEY_UP:
			menu_driver(dialog_menu, REQ_UP_ITEM);
			mvwprintw(choice_menu_window, 2, 4, s_blank_space);
			mvwprintw(choice_menu_window, 1, 4, s_hand);
			wrefresh(choice_menu_window); /* Refresh the menu window to show the menu, used since getch doesn't refresh the dialog box */
			break;
		/* KEY_RETURN and KEY_Z do the same thing. */
		case KEY_RETURN:
		case KEY_Z:
			cur = current_item(dialog_menu);
			void (*p)(char *) = item_userptr(cur);
			p((char *)item_name(cur)); /* This can change state. */
			break;
		case KEY_Q:
			current_game_state = STATE_END;
			break;
		case KEY_RESIZE:
			int y_max, x_max;
			getmaxyx(stdscr, y_max, x_max); /* Get new terminal size. */
			/* Erase and delete old windows to prevent ghosting. */
			if (choice_menu_subwindow)
			{
				werase(choice_menu_subwindow);
				delwin(choice_menu_subwindow);
				choice_menu_subwindow = NULL;
			}
			if (choice_menu_window)
			{
				werase(choice_menu_window);
				delwin(choice_menu_window);
				choice_menu_window = NULL;
			}
			/* Refresh to remove any lingering artifacts. */
			refresh();
			/* Recreate menu window. */
			choice_menu_window = newwin(6, x_max - 12, y_max - 8, 5);
			wbkgd(choice_menu_window, COLOR_PAIR(1));
			box(choice_menu_window, 0, 0);
			/* Recreate subwindow for menu items. */
			choice_menu_subwindow = derwin(choice_menu_window, 4, x_max - 14, 1, 1);
			/* Reattach windows to menu. */
			set_menu_win(dialog_menu, choice_menu_window);
			set_menu_sub(dialog_menu, choice_menu_subwindow);
			/* Repost the menu to redraw items in new window. */
			unpost_menu(dialog_menu);
			post_menu(dialog_menu);
			/* Refresh windows in proper order. */
			touchwin(stdscr);       /* Mark stdscr for redraw. */
			refresh();              /* Redraw stdscr. */
			cur = current_item(dialog_menu);   /* Get the currently selected item. */
			int idx = item_index(cur);               /* Get its index in the menu. */
			if (idx == 0)
				mvwprintw(choice_menu_window, 1, 4, s_hand);   /* First item. */
			else if (idx == 1)
				mvwprintw(choice_menu_window, 2, 4, s_hand);   /* Second item */
			wrefresh(choice_menu_window);     		     /* Redraw menu window including subwindow. */
			break;
	}
	wrefresh(choice_menu_window);
}

static void
choice_menu_destroy()
{
	unpost_menu(dialog_menu);
	free_menu(dialog_menu);
	for (int i = 0; i < dialog_count; ++i)
		free_item(dialog_items[i]);
	free(dialog_items);
	delwin(choice_menu_subwindow);
	delwin(choice_menu_window);
}

int
main()
{
	/* Initalize ncurses. */
	setlocale(LC_ALL, "");        /* Support unicode utf-8 and wide chars, must be before initscr() */
	initscr(); 	       	      /* Initialize ncurses data structures. */
	noecho(); 	       	      /* Don't echo user input to the screen. */
	cbreak(); 	       	      /* Disable line buffering. */
	curs_set(FALSE);       	      /* Hide cursor. */
	keypad(stdscr, TRUE);         /* Enable function keys and special keys. */
	int c = 0; 		      /* User input capture, used for getch() */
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
	/* Initialization. */
	switch (current_game_state)
	{
		case STATE_TEST:
			choice_menu_init();
			break;
		case STATE_TITLE:
			break;
		case STATE_CONTROLS:
			show_controls();
			break;
		case STATE_GAME:
			break;
		case STATE_END:
			break;
	}
	/* Main loop. */
	while ((c = getch()) != KEY_Q)
	{
		switch (current_game_state)
		{
			case STATE_TEST:
				choice_menu_input(c);
				break;
			case STATE_TITLE:
				break;
			case STATE_CONTROLS:
				handle_controls_input(c);
				break;
			case STATE_GAME:
				mvprintw(0, 0, "game running...");
				break;
			case STATE_END:
				break;
		}
		/* refresh(); */
		wrefresh(choice_menu_window); 	/* Refresh the menu window to show changes. */
	}
	choice_menu_destroy();
	endwin(); 		                /* End curses. */
	return 0;
}
