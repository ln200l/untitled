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
	~ user@spaceflower3001.xyz
	~ build a rocket ship to sail the stars
*/

/* Check this see whether your program expects to use that standard, must be
 * placed before the include statements. This is a feature test macro, tells C
 * library to access extended X/Open and POSIX functions (like wide char and
 * certain ncurses unicode functions. */
#define _XOPEN_SOURCE_EXTENDED

#include <locale.h>
#include <menu.h>
#include <ncurses.h> /* Use extended curses library. */
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* Determine number of elements in array. */
#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

/* Key mapping for clarity. */
#define KEY_J 'j'
#define KEY_K 'k'
#define KEY_Q 'q'
#define KEY_Z 'z'
#define KEY_RETURN 10

/* Symbols. */
#define S_YES          "\u2726"  /* ✦  */
#define S_NO           "\u2a2f"  /* ☒  */
#define S_BED          "\u1f6cf" /* 🛏 */
#define S_BUILD        "\u1f6e0" /* 🛠 */
#define S_GO           "\u1f30c" /* 🎇 */
#define S_SELECT       "\u261c"  /* ☜  */
#define S_ROCKET       "\u1f680" /* 🚀 */
#define S_CONTROLLER   L"\U0001f3ae" /* 🎮 */
#define S_BLANK        ""
#define S_BLANK_SPACE  " "

/* Function declarations. */
static void print_choice(char *name);
static void controls_layout(int *start_y, int *start_x);
static void draw_controls_static();
static void draw_controls_animated();
static void handle_controls_input(int c);
static void init_choice_menu();
static int confirm_quit(void);
static void choice_menu_destroy();

static int dialog_count = 0;
static bool is_controls_drawn = false;
static bool is_game_running = true;
static MENU *dialog_menu = NULL; /* Pointer to a MENU structure. */
static ITEM **dialog_items = NULL;
static WINDOW *choice_menu_window = NULL;
static WINDOW *choice_menu_subwindow = NULL;
static char *choices[] = { S_YES, S_NO };

/* Controls text table. */
static const wchar_t *controls[] = /* Declare controls as wide strings. */
{ /* Each entry is a pointer to a wide string. */
	S_CONTROLLER,
	L"",
	L"k / <up>: move up ",
	L"j / <down>: move down",
	L"z / <enter>: select",
	L"q: quit "
};

static const int control_lines = ARRAY_SIZE(controls); /* Counting how many lines must be printed. */

/* Game state. */
typedef enum
{
	STATE_TEST,
	STATE_TITLE,
	STATE_CONTROLS,
	STATE_GAME,
	STATE_END
} game_state;

/* This array is used so that new_item has an empty description. */
static char *blank_desc[] = { S_BLANK };

/* Initialize current game state. */
static game_state current_game_state = STATE_CONTROLS;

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
controls_layout(int *start_y, int *start_x)
{
	int max_len = 0;
	for (int i = 0; i < control_lines; ++i)
	{
		int len = wcslen(controls[i]);
		if (len > max_len)
			max_len = len;
	}
	int y_max;
	int x_max;
	getmaxyx(stdscr, y_max, x_max);
	*start_y = (y_max - control_lines) / 2;
	*start_x = (x_max - max_len) / 2;
}

static void
draw_controls_static()
{
	int start_x;
	int start_y;
	controls_layout(&start_y, &start_x);
	clear();
	for (int i = 0; i < control_lines; ++i)
		mvaddwstr(start_y + i, start_x, controls[i]);
	refresh();
}

static void
draw_controls_animated()
{
	int start_x;
	int start_y;
	controls_layout(&start_y, &start_x);
	clear();
	for (int i = 0; i < control_lines; ++i) /* Iterate over each control line. */
	{
		for (int j = 0; controls[i][j]; ++j)
		{
			mvaddnwstr(start_y + i, start_x + j, &controls[i][j], 1); /* Print single wide char. */ /* Print single wide char. */
			refresh();
			napms(17); /* Pause execution for 20ms. Times the smooth scroll effect.*/
		}
	}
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
	else if (c == KEY_RESIZE)
	{
		clear();
		refresh();
		draw_controls_static();
	}
}

static int
confirm_quit(void)
{
	int x_max;
	int y_max;
	int height = 7;
	int width = 28;
	getmaxyx(stdscr, y_max, x_max);
	int start_y = (y_max - height) / 2;
	int start_x = (x_max - width) / 2;
	WINDOW *popup = newwin(height, width, start_y, start_x);
	box(popup, 0, 0);
	wbkgd(popup, COLOR_PAIR(1)); /* All text in gold. */
	mvwprintw(popup, 2, 6, "quit?");
	mvwprintw(popup, 4, 5, "[y] yes [n] no");
	wrefresh(popup);
	keypad(popup, TRUE);
	while (1)
	{
		int c = wgetch(popup);
		if (c == KEY_RESIZE)
		{
			int popup_width = width;
			if (popup_width > x_max - 2) /* Leave at least a 1-column margin. */
				popup_width = x_max - 2;
			/* Recompute size. */
			getmaxyx(stdscr, y_max, x_max);
			int start_x = (x_max - popup_width) / 2;
			if (start_x < 0)
				start_x = 0; /* Make sure it's never negative. */
			int start_y = (y_max - height) / 2;
			if (start_y < 0)
				start_y = 0;
			wresize(popup, height, popup_width);
			mvwin(popup, start_y, start_x);
			/* Clear underlying screen to remove old popup ghost. */
			wclear(stdscr);
			wrefresh(stdscr);
			/* Move and redraw window. */
			mvwin(popup, start_y, start_x); /* Move window to new center. */
			wclear(popup); /* Clear old contents. */
			box(popup, 0, 0);
			wbkgd(popup, COLOR_PAIR(1)); /* All text in gold. */
			mvwprintw(popup, 2, 6, "quit?");
			mvwprintw(popup, 4, 5, "[y] yes [n] no");
			wrefresh(popup);
			continue; /* Go back to wgetch loop. */
		}
		if (c == 'y' || c == 'Y')
		{
			delwin(popup);
			touchwin(stdscr);
			refresh();
			return 1;
		}
		if (c == 'n' || c == 'N' || c == 27)
		{
			delwin(popup);
			touchwin(stdscr);
			refresh();
			return 0;
		}
	}
	return 0;
}

static void
init_choice_menu()
{
	ITEM **dialog_choices = NULL; /* Array of pointers to ITEM objects, each ITEM is a choice in the menu, double pointer for dynamic allocation. */
	int n_choices = 0; /* Store number of choices in the menu. */
	/* Initialize items. */
	n_choices = ARRAY_SIZE(choices); /* Calculate number of choices in choices array, using ARRAY_SIZE macro. */
 	/* (ITEM **) is a type cast calloc initializes allocated memory to zero. */
	dialog_choices = (ITEM **)calloc(n_choices + 1, sizeof(ITEM *));
	if (dialog_choices == NULL)
	{
		endwin();
		fprintf(stderr, "memory allocation failed for dialog_choices ");
		return;
	}
	for (int i = 0; i < n_choices; ++i)
	{
		dialog_choices[i] = new_item(choices[i], blank_desc[i]); /* Create new menu item in the array. */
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
		set_item_userptr(dialog_choices[i], print_choice); /* Set user pointer. */
	}
	dialog_choices[n_choices] = (ITEM *)NULL; /* Set last entry in menu to NULL, to indicate end of the list. */
	/* Create dialog menu. */
	dialog_menu = new_menu((ITEM **)dialog_choices);
	if (dialog_menu == NULL)
	{
		endwin();
		fprintf(stderr, "memory allocation failed for dialog_menu "); /* Free allocated items and choices before exiting. */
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
	wbkgd(choice_menu_window, COLOR_PAIR(1)); /* Set choice_menu_window to golden. */
	box(choice_menu_window, 0, 0); /* Draw border around choice_menu_window */
	set_menu_win(dialog_menu, choice_menu_window); /* Set the menu to be displayed in the new window. */
	set_menu_sub(dialog_menu, choice_menu_subwindow);
	set_menu_format(dialog_menu, 4, 1); /* Set the number of visible rows and columns. */
	post_menu(dialog_menu); /* Post the menu. */
	mvwprintw(choice_menu_window, 2, 4, S_BLANK_SPACE); /* Print blank space. */
	mvwprintw(choice_menu_window, 1, 4, S_SELECT); /* Print hand symbol. */
	refresh();
	wrefresh(choice_menu_window); /* Refresh the menu window to show the menu. */
}

static void
input_choice_menu(int c)
{
	ITEM *cur = NULL;
	switch (c)
	{
		case KEY_J:
		case KEY_DOWN:
			menu_driver(dialog_menu, REQ_DOWN_ITEM); /* ncurses function to update state of menu, REQ_DOWN_ITEM selects the bottom item. */
			mvwprintw(choice_menu_window, 1, 4, S_BLANK_SPACE);
			mvwprintw(choice_menu_window, 2, 4, S_SELECT);
			wrefresh(choice_menu_window); /* Refresh the menu window to show the menu, used since getch doesn't refresh the dialog box. */
			break;
		/* Arrow keys and j/k support. */
		case KEY_K:
		case KEY_UP:
			menu_driver(dialog_menu, REQ_UP_ITEM);
			mvwprintw(choice_menu_window, 2, 4, S_BLANK_SPACE);
			mvwprintw(choice_menu_window, 1, 4, S_SELECT);
			wrefresh(choice_menu_window); /* Refresh the menu window to show the menu, used since getch doesn't refresh the dialog box */
			break;
		/* KEY_RETURN and KEY_Z do the same thing. */
		case KEY_RETURN:
		case KEY_Z:
			cur = current_item(dialog_menu);
			void (*p)(char *) = item_userptr(cur);
			p((char *)item_name(cur)); /* This can change state. */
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
			touchwin(stdscr); /* Mark stdscr for redraw. */
			refresh(); /* Redraw stdscr. */
			cur = current_item(dialog_menu); /* Get the currently selected item. */
			int idx = item_index(cur); /* Get its index in the menu. */
			if (idx == 0)
				mvwprintw(choice_menu_window, 1, 4, S_SELECT); /* First item. */
			else if (idx == 1)
				mvwprintw(choice_menu_window, 2, 4, S_SELECT); /* Second item */
			wrefresh(choice_menu_window); /* Redraw menu window including subwindow. */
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
	/* Initialize ncurses. */
	setlocale(LC_ALL, ""); /* Support unicode utf-8 and wide chars, must be before initscr() */
	initscr();             /* Initialize ncurses data structures. */
	noecho();              /* Don't echo user input to the screen. */
	cbreak();              /* Disable line buffering. */
	curs_set(FALSE);       /* Hide cursor. */
	keypad(stdscr, TRUE);  /* Enable function keys and special keys. */
	int c = 0;             /* User input capture, used for getch() */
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
		init_color(COLOR_YELLOW, 1000, 792, 0);  /* Redefine yellow to be gold. */
		init_pair(1, COLOR_YELLOW, COLOR_BLACK); /* Initialize color pair. */
		bkgd(COLOR_PAIR(1));                     /* Set the background text to be golden. */
		clear();
	}
	/* Initialization. */
	switch (current_game_state)
	{
		case STATE_TEST:
			init_choice_menu();
			break;
		case STATE_TITLE:
			break;
		case STATE_CONTROLS:
			if (!is_controls_drawn)
			{
				draw_controls_animated();
				is_controls_drawn = true;
			}
			else
			{
				draw_controls_static();
			}
			break;
		case STATE_GAME:
			break;
		case STATE_END:
			break;
	}
	/* Main loop. */
	while (is_game_running)
	{
		c = getch();
		if (c == KEY_Q)
		{
			if (confirm_quit())
				is_game_running = false;
			break;
		}
		switch (current_game_state)
		{
			case STATE_TEST:
				input_choice_menu(c);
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
		wrefresh(choice_menu_window); /* Refresh the menu window to show changes. */
	}
	choice_menu_destroy();
	endwin(); /* End curses. */
	return 0;
}
