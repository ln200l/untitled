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

/* Check this symbol to see whether your program expects to use that standard, */
/* must be placed before the include statements. */
#define _XOPEN_SOURCE_EXTENDED  

#include <locale.h>
#include <menu.h>
#include <ncurses.h> 	/* Use extended curses library. */
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Determine number of element in array. */
#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

#define CTRLD 	4

/* Key mapping for clarity. */
#define KEY_J 'j' 
#define KEY_K 'k' 
#define KEY_Q 'q' 
#define KEY_Z 'z' 
#define KEY_RETURN 10

/* Symbols. */
#define s_yes "\u2726"
#define s_no "\u2a2f"
#define s_bed "\u1f6cf"
#define s_build "\u1f6e0"
#define s_go "\u1f30c"

bool EXIT = false; /* Const state. */

wchar_t c_select[] = { L'☜', L'\0' }; /* Wide character array for the symbol. */
wchar_t c_blank[] = { L' ', L'\0' }; /* Wide character array for the symbol. */

/* const char *choices[] = {s_yes, s_no}; */


/* Game state. */
typedef enum
{
	STATE_TEST,
	STATE_MENU_TITLE,
	STATE_CONTROLS,
	STATE_GAME,
	STATE_END
} game_state;

void 
func(char *name);

/* void  */
/* display_menu(const char *choices[], int n_choices)  */
/* { */
/* 	int y_max; */
/* 	int x_max; */
/*     	int highlight = 0; */
/*     	int ch; */
/*  */
/* 	// Retrieve dimensions of given window. */
/* 	getmaxyx(stdscr, y_max, x_max); */
/*  */
/* 	WINDOW* menu_win = newwin(6, x_max - 12, y_max - 8, 5); */
/*  */
/* 	wbkgd(menu_win, COLOR_PAIR(1)); // Set menu_win to golden. */
/* 	box(menu_win, 0, 0); 		// Draw border around menu_win. */
/*  */
/* 	wrefresh(menu_win); */
/* 	printf("test"); */
/* 	wrefresh(menu_win); */
/*  */
/*     	while (true)  */
/* 	{ */
/*         	clear(); // Clear the screen. */
/*         	for (int i = 0; i < n_choices; ++i)  */
/* 		{ */
/*             		mvwprintw(menu_win, i + 1, 1, "%s ", choices[i]); // Print the choice text */
/*             		if (i == highlight)  */
/*                 		mvwprintw(menu_win, i + 1, strlen(choices[i]) + 2, ">"); // Print pointer to the right */
/*             	} */
/*         } */
/*  */
/* 	ch = wgetch(menu_win); // Ask the user for a choice. */
/*  */
/* 	wrefresh(menu_win); */
/*  */
/*         switch (ch)  */
/* 	{ */
/* 		case KEY_K: */
/* 			highlight = (highlight == 0) ? n_choices - 1 : highlight - 1; // Move up */
/* 			wrefresh(menu_win); */
/* 			break; */
/* 		case KEY_J: */
/* 			highlight = (highlight == n_choices - 1) ? 0 : highlight + 1; // Move down */
/* 			wrefresh(menu_win); */
/* 			break; */
/* 		case KEY_RETURN:  */
/* 			printw(" choice: %s ", choices[highlight]); */
/* 			wrefresh(menu_win); */
/* 			return;  */
/* 		case KEY_Q: */
/* 			current_game_state = STATE_END; */
/* 			wrefresh(menu_win); */
/* 			break; */
/* 		default: */
/* 			break; */
/*         } */
/* } */

char *choices[] = {
                        s_yes,
                        s_no,
                  };

game_state current_game_state = STATE_TEST; /* Initialize current game state. */

void 
func(char *name)
{	move(20, 0);
	clrtoeol();
	mvprintw(20, 0, "Item selected is : %s", name);
}

int
main(int argc, char **argv)
{
	/* Initalize ncurses */
	setlocale(LC_ALL, "");       /* Locale to support unicode utf-8 and wide characters, must be before initscr(). */
	initscr(); 	       	     /* Initialize curses data structures. */
	noecho(); 	       	     /* Don't echo user input on to the screen. */
	cbreak(); 	       	     /* Disable line buffering. */
	curs_set(FALSE);       	     /* Hide cursor. */
	keypad(stdscr, TRUE);        /* Enable function keys and special keys. */
	/* intrflush(stdscr, FALSE); */ /* Control how interrupt signals are handled. */

	ITEM **my_items;
	int c;				
	MENU *my_menu;
        int n_choices, i;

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
		init_color(COLOR_YELLOW, 1000, 792, 0);  /* Redefine yellow to be a golden color. */
		init_pair(1, COLOR_YELLOW, COLOR_BLACK); /* Initialize color pair. */
		bkgd(COLOR_PAIR(1)); 			 /* Set the background text to be golden. */
		clear();
	}

	/* Initialize items. */
        n_choices = ARRAY_SIZE(choices);
        my_items = (ITEM **)calloc(n_choices + 1, sizeof(ITEM *));
        for(i = 0; i < n_choices; ++i)
	{       my_items[i] = new_item(choices[i], choices[i]);
		/* Set the user pointer */
		set_item_userptr(my_items[i], func);
	}
	my_items[n_choices] = (ITEM *)NULL;

	/* Create menu. */
	my_menu = new_menu((ITEM **)my_items);

	/* Post the menu. */
	mvprintw(LINES - 3, 0, "Press <ENTER> to see the option selected");
	mvprintw(LINES - 2, 0, "Up and Down arrow keys to naviage (F1 to Exit)");
	post_menu(my_menu);
	refresh();


	/* Main loop. */
	while((c = getch()) != KEY_F(1))
	{       switch(c)
	        {	case KEY_DOWN:
				menu_driver(my_menu, REQ_DOWN_ITEM);
				break;
			case KEY_UP:
				menu_driver(my_menu, REQ_UP_ITEM);
				break;
			case 10: /* Enter */
			{	ITEM *cur;
				void (*p)(char *);

				cur = current_item(my_menu);
				p = item_userptr(cur);
				p((char *)item_name(cur));
				pos_menu_cursor(my_menu);
				break;
			}
			break;
		}
	}	

	unpost_menu(my_menu);
	for(i = 0; i < n_choices; ++i)
		free_item(my_items[i]);
	free_menu(my_menu);


	/* while (current_game_state != STATE_END) */
	/* { */
	/* 	display_menu(choices, n_choices); #<{(| Display the menu. |)}># */
	/* 	 */
        /*  */
	/* 	switch (n_choices)  */
	/* 	{ */
	/* 		case 0: */
	/* 			break; */
	/* 		case 1: */
	/* 			break; */
	/* 	} */
	/* } */

	endwin(); 	/* End curses. */
	return 0;
}
