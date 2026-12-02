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

/* Feature test macros must precede ALL includes: headers test them with #ifdef
 * as they are preprocessed, so defining one later has no effect. Needed for
 * the X/Open wide-character curses API (mvaddwstr, cchar_t, ...). */
#define _XOPEN_SOURCE 700
#define _XOPEN_SOURCE_EXTENDED 1

#include <locale.h> /* Functions to set character encoding. */
#include <menu.h> /* ncurses menu library. */
#include <ncurses.h> /* Use extended curses library. */
#include <signal.h> /* Signal-handling macros/functions. */
#include <stdbool.h>
#include <stdlib.h> /* Standard C library. */
#include <string.h> /* Standard string functions. */
#include <wchar.h> /* Support for wide chars. */

/* Determine number of elements in array. */
#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

/* Key mapping for clarity. */
#define KEY_H 'h'
#define KEY_J 'j'
#define KEY_K 'k'
#define KEY_L 'l'
#define KEY_Q 'q'
#define KEY_Z 'z'
#define KEY_RETURN 10 /* Makes code more readable instead of using 10. */

/* Column inside choice_menu_window where the selection marker is drawn. */
#define MARKER_X 4

/* Number of buttons in the pause popup. */
#define POPUP_CHOICE_COUNT 2

/* Symbols. */
#define S_YES          "\u2726" /* ✦ */
#define S_NO           "\u2a2f" /* ☒ */
/* \u takes exactly 4 hex digits; codepoints above U+FFFF need \U + 8 digits. */
#define S_BED          "\U0001F6CF" /* 🛏 */
#define S_BUILD        "\U0001F6E0" /* 🛠 */
#define S_GO           "\U0001F30C" /* 🌌 */
#define S_SELECT       "\u261c" /* ☜ */
#define S_ROCKET       "\U0001F680" /* 🚀 */
#define S_CONTROLLER   L"\U0001f3ae" /* 🎮 */
#define S_SPARKLER     "\U0001F387" /* 🎇 */
#define S_BLANK        ""
#define S_BLANK_SPACE  " "
#define PROMPT_COLS 2 /* Emoji are double-width. */

/* Handler stored in each menu item's user pointer. */
typedef void (*choice_fn)(const char *);

/* Function declarations. */
static void print_choice(const char *name);
static void controls_layout(int *start_y, int *start_x);
static void input_handle_controls(int c);
static bool input_handle_global(int c);
static void input_choice_menu(int c);
static bool build_choice_windows(void);
static bool attach_choice_menu(void);
static void init_choice_menu(void);
static void rm_choice_menu(void);
static void draw_controls_static(void);
static void draw_controls_animated(void);
static void draw_choice_marker(void);
static void draw_prompt(void);
static void draw_choice_menu(void);
static void resize_current_state(void);
static void draw_popup(WINDOW *popup, int selected, int yes_x, int no_x, int quit_x);
static int draw_pause_menu(void);
static void redraw_current_state(void);

static int dialog_count = 0;
static int anim_char = 0; /* Current char in the line. */
static int anim_line = 0; /* Current line being printed. */
static bool anim_active = false; /* True while anim is ongoing. */
static bool is_controls_drawn = false;
static bool is_game_running = true;
static char *choices[] = { S_YES, S_NO };
static const char *const script_prompts[] = { S_BED, S_SPARKLER, S_ROCKET };
static int script_pos = 0;
static MENU *dialog_menu = NULL; /* Pointer to a MENU structure. */
static ITEM **dialog_items = NULL;
static WINDOW *choice_menu_window = NULL;
static WINDOW *choice_menu_subwindow = NULL;

/* Controls text table. */
static const wchar_t *controls[] = /* Declare controls as wide strings. */
{
   /* Each entry is a pointer to a wide string. */
   S_CONTROLLER,
   L"",
   L"k / <up>: move up ",
   L"j / <down>: move down",
   L"z / <enter>: select",
   L"q: quit "
};

/* Counting how many lines must be printed. */
static const int controls_lines = ARRAY_SIZE(controls);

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
print_choice(const char *name)
{
   move(0, 0); /* Move position to top left. */
   clrtoeol(); /* Clears the line from the current cursor to end of the line. */
   mvprintw(0, 0, "-> %s", name);
   refresh();
}

/* Calc where to start printing controls on screen, so that the list of
 * controls is centerd both verically and horizontally. */
static void
controls_layout(int *start_y, int *start_x)
{
   int max_len = 0;
   for (int i = 0; i < controls_lines; ++i)
   {
      int len = wcslen(controls[i]); /* 'len' holds length of each line in text table. */
      if (len > max_len)
         max_len = len;
   }
   int x_max;
   int y_max;
   getmaxyx(stdscr, y_max, x_max);
   *start_x = (x_max - max_len) / 2;
   *start_y = (y_max - controls_lines) / 2;
}




static void
input_handle_controls(int c)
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

/* Handles keys that mean the same thing in every state.
 * Returns true if the key was consumed and the caller must not
 * process it further. Clears is_game_running on a confirmed quit. */
static bool
input_handle_global(int c)
{
   if (c != KEY_Q)
      return false;
   if (draw_pause_menu())
      is_game_running = false;
   return true;
}




static void
input_choice_menu(int c)
{
   ITEM *cur = NULL;
   /* The menu only exists in STATE_TEST. Without this, every ncurses call
    * below is handed a NULL MENU and segfaults. */
   if (dialog_menu == NULL)
      return;
   /* build_choice_windows() leaves both globals NULL when the terminal is too
    * small. Every case except KEY_RESIZE would then be handed a NULL WINDOW,
    * but KEY_RESIZE must still get through: it is what lets the menu come back
    * once the terminal has been made big enough again. */
   if (choice_menu_window == NULL && c != KEY_RESIZE)
      return;
   switch (c)
   {
      case KEY_J:
      case KEY_DOWN:
         /* REQ_NEXT_ITEM is the cyclic form of REQ_DOWN_ITEM: in a
          * single-column menu the two are identical except at the ends, where
          * this one wraps instead of returning E_REQUEST_DENIED. */
         menu_driver(dialog_menu, REQ_NEXT_ITEM);
         draw_choice_marker();
         wrefresh(choice_menu_window); /* getch() doesn't refresh the dialog box. */
         break;
      /* Arrow keys and j/k support. */
      case KEY_K:
      case KEY_UP:
         menu_driver(dialog_menu, REQ_PREV_ITEM); /* Cyclic form of REQ_UP_ITEM. */
         draw_choice_marker();
         wrefresh(choice_menu_window);
         break;
      /* KEY_RETURN and KEY_Z do the same thing. */
      case KEY_RETURN:
      case KEY_Z:
      {
         cur = current_item(dialog_menu);
         if (cur == NULL)
             break;
         choice_fn p = item_userptr(cur);
         if (p)
             p(item_name(cur));
         break;
      }
      case KEY_RESIZE:
      {
         /* Rebuild the window pair at the new size and reattach the menu to it.
          * attach_choice_menu() unposts before the old pair is deleted, so
          * nothing here touches a window that has already been freed. */
         if (!attach_choice_menu())
            break;
         /* Refresh windows in proper order. */
         touchwin(stdscr); /* Mark stdscr for redraw. */
         /* The prompt lives on stdscr at a row derived from the menu window,
          * which just moved. clrtoeol() in draw_prompt() only clears the new
          * row, so the old one has to go here. */
         clear();
         refresh(); /* Redraw stdscr. */
         /* Repaints every row, so no stale marker can survive the repost. */
         draw_choice_marker();
         draw_prompt();
         wrefresh(choice_menu_window); /* Redraw menu window including subwindow. */
         break;
      }
   }
   /* build_choice_windows() can fail on a tiny terminal; wrefresh(NULL) crashes. */
   if (choice_menu_window != NULL)
      wrefresh(choice_menu_window);
}

/* Create (or recreate) the menu window pair, clamped so newwin() cannot fail
 * on a tiny terminal. Any existing pair is erased and deleted first, so this is
 * safe to call both at init and on KEY_RESIZE. Unposts dialog_menu if it is
 * posted, so the caller MUST reattach and repost afterwards -- use
 * attach_choice_menu() rather than calling this directly. On failure both
 * globals are left NULL, the menu is left unposted, and false is returned. */
static bool
build_choice_windows(void)
{
   /* A posted MENU keeps its own pointers to these two windows. delwin()ing
    * them while the menu is still posted leaves those pointers dangling, and
    * the next unpost_menu() then erases the menu from freed memory -- that is
    * the resize segfault. Unpost FIRST, while the old windows are still valid.
    * This is also what makes the later set_menu_win()/set_menu_sub() work at
    * all: both return E_POSTED and change nothing on a posted menu. */
   if (dialog_menu != NULL)
      unpost_menu(dialog_menu);
   /* Erase and delete old windows to prevent ghosting. */
   if (choice_menu_subwindow != NULL)
   {
      werase(choice_menu_subwindow);
      delwin(choice_menu_subwindow);
      choice_menu_subwindow = NULL;
   }
   if (choice_menu_window != NULL)
   {
      werase(choice_menu_window);
      delwin(choice_menu_window);
      choice_menu_window = NULL;
   }
   refresh(); /* Drop any lingering artifacts from the old windows. */
   int x_max = 0;
   int y_max = 0;
   getmaxyx(stdscr, y_max, x_max);
   /* Clamp: newwin() returns NULL for non-positive dimensions, and every
    * later wrefresh() would then crash. */
   int menu_w = x_max - 12;
   if (menu_w < 16)
      menu_w = 16;
   int menu_y = y_max - 8;
   if (menu_y < 0)
      menu_y = 0;
   choice_menu_window = newwin(6, menu_w, menu_y, 5);
   if (choice_menu_window == NULL)
      return false;
   choice_menu_subwindow = derwin(choice_menu_window, 4, menu_w - 2, 1, 1);
   if (choice_menu_subwindow == NULL)
   {
      delwin(choice_menu_window);
      choice_menu_window = NULL;
      return false;
   }
   wbkgd(choice_menu_window, COLOR_PAIR(1)); /* Set choice_menu_window to golden. */
   box(choice_menu_window, 0, 0); /* Draw border around choice_menu_window */
   return true;
}

/* Rebuild the window pair and point dialog_menu at it, then repost. Every
 * resize path goes through here so the unpost/delete/reattach/post order can
 * only be written once. Returns false when the terminal is too small; the menu
 * is then left unposted with both window globals NULL, which is a recoverable
 * state -- the retry in main() picks it up once the terminal grows. */
static bool
attach_choice_menu(void)
{
   if (dialog_menu == NULL)
      return false;
   if (!build_choice_windows()) /* Unposts before deleting the old pair. */
      return false;
   set_menu_win(dialog_menu, choice_menu_window);
   set_menu_sub(dialog_menu, choice_menu_subwindow);
   post_menu(dialog_menu);
   return true;
}

static void
init_choice_menu(void)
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
      fprintf(stderr, "memory allocation failed for dialog_choices.");
      return;
   }
   for (int i = 0; i < n_choices; ++i)
   {
      /* blank_desc has ONE entry; blank_desc[i] read out of bounds at i == 1. */
      dialog_choices[i] = new_item(choices[i], blank_desc[0]); /* Create new menu item in the array. */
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
   /* Hand ownership to the globals so rm_choice_menu() can free them. */
   dialog_items = dialog_choices;
   dialog_count = n_choices;
   /* Cyclic navigation: REQ_NEXT_ITEM / REQ_PREV_ITEM wrap at the ends unless
    * O_NONCYCLIC is set. It is off by default; clear it explicitly so the
    * wrapping cannot be silently broken by a later option change. */
   menu_opts_off(dialog_menu, O_NONCYCLIC);
   /* set_menu_format() must be set before the first post_menu(): the format is
    * baked into the posted layout. */
   set_menu_format(dialog_menu, 4, 1); /* Set the number of visible rows and columns. */
   /* Build the window pair and post (clamped; leaves both globals NULL and the
    * menu unposted on failure, which main() retries after a resize). */
   if (!attach_choice_menu())
      return;
   /* The controls screen is still painted on stdscr. Wipe it before drawing the
    * prompt, which also lives on stdscr and would be erased with it. */
   clear();
   refresh();
   draw_choice_marker(); /* Derive the marker from the menu's own state. */
   draw_prompt(); /* Show the current script prompt above the menu window. */
   refresh();
   wrefresh(choice_menu_window); /* Refresh the menu window to show the menu. */
}

static void
rm_choice_menu(void)
{
   /* main() calls this unconditionally, so it must tolerate a menu that was
    * never built (e.g. quitting straight out of STATE_CONTROLS). */
   if (dialog_menu != NULL)
   {
      unpost_menu(dialog_menu);
      free_menu(dialog_menu);
      dialog_menu = NULL;
   }
   if (dialog_items != NULL)
   {
      for (int i = 0; i < dialog_count; ++i)
         free_item(dialog_items[i]);
      free(dialog_items);
      dialog_items = NULL;
      dialog_count = 0;
   }
   if (choice_menu_subwindow != NULL)
   {
      delwin(choice_menu_subwindow);
      choice_menu_subwindow = NULL;
   }
   if (choice_menu_window != NULL)
   {
      delwin(choice_menu_window);
      choice_menu_window = NULL;
   }
}

static void
draw_controls_static(void)
{
   int start_x;
   int start_y;
   controls_layout(&start_y, &start_x);
   clear();
   for (int i = 0; i < controls_lines; ++i)
      mvaddwstr(start_y + i, start_x, controls[i]);
   refresh();
}

static void
draw_controls_animated(void)
{
   int start_x;
   int start_y;
   controls_layout(&start_y, &start_x);
   anim_active = true;
   anim_line = 0;
   anim_char = 0;
   nodelay(stdscr, TRUE); /* getch() won't block. */
   clear();
   while (anim_active)
   {
      int c = getch(); /* Check for user input. */
      if (c != ERR)
      {
         /* This function runs its own input loop, so it has to dispatch global
          * keys itself: the main loop in main() never sees these keystrokes.
          * Without this call nothing can ever clear is_game_running here. */
         if (input_handle_global(c))
         {
            if (!is_game_running)
            {
               anim_active = false;
               break;
            }
            /* Declined: the popup painted over the middle of the screen and
             * then deleted its window, so repaint the lines finished so far
             * before resuming, or the anim continues over the hole. */
            controls_layout(&start_y, &start_x);
            clear();
            for (int i = 0; i < anim_line; ++i)
               mvaddwstr(start_y + i, start_x, controls[i]);
            refresh();
         }
         else if (c == KEY_RESIZE)
         {
            /* Recentre and repaint the lines finished so far. */
            controls_layout(&start_y, &start_x);
            clear();
            for (int i = 0; i < anim_line; ++i)
               mvaddwstr(start_y + i, start_x, controls[i]);
            refresh();
         }
      }
      if (anim_line < controls_lines)
      {
         if (controls[anim_line][anim_char])
         {
            wchar_t tmp[2] = { controls[anim_line][anim_char], L'\0' };
            mvaddwstr(start_y + anim_line, start_x + anim_char, tmp);
            anim_char++;
         }
         else
         {
            anim_line++;
            anim_char = 0;
            if (anim_line >= controls_lines)
            {
               /* Anim complete. The state deliberately stays STATE_CONTROLS:
                * leaving this screen is the user's decision, made by z/enter in
                * input_handle_controls(). Flipping it here sent every later
                * KEY_RESIZE to input_choice_menu(), which built the menu on top
                * of the still-visible controls. */
               anim_active = false;
            }
         }
         refresh();
         napms(17);
      }
   }
   nodelay(stdscr, FALSE); /* Restore blocking getch() */
   if (!is_game_running)
      return; /* Quitting from the pause menu: don't repaint. */
   for (int i = 0; i < controls_lines; ++i) /* Iterate over each control line. */
   {
      mvaddwstr(start_y + i, start_x, controls[i]);
   }
   refresh();
}

static void
draw_choice_marker(void)
{
   ITEM *cur;
   int i;
   int row;
   int sel;
   if (dialog_menu == NULL || choice_menu_window == NULL)
      return;
   cur = current_item(dialog_menu);
   if (!cur)
      return;
   sel = item_index(cur);
   for (i = 0; i < dialog_count; i++)
   {
      /* item_index() is the position in the full item array; top_row() is the
       * array index currently shown at the top. Subtracting converts to a
       * visible position, +1 skips the window border. */
      row = i - top_row(dialog_menu) + 1;
      /* Rows 0 and 5 are the border, and set_menu_format() gives 4 visible
       * rows, so only 1..4 are writable. */
      if (row < 1 || row > 4)
         continue;
      /* S_SELECT is a narrow string, so mvwprintw() not mvwaddwstr(). */
      mvwprintw(choice_menu_window, row, MARKER_X, "%s",
                        (i == sel) ? S_SELECT : S_BLANK_SPACE);
   }
}

static void
draw_prompt(void)
{
   if (choice_menu_window == NULL)
      return;
   /* Only the width is needed. getmaxyx() is a macro that ASSIGNS to both
    * arguments, so a y_max that is never read afterwards is "set but not
    * used" and -Werror rejects it. */
   int x_max = getmaxx(stdscr);
   int prompt_y = getbegy(choice_menu_window) - 2;
   if (prompt_y < 0)
      prompt_y = 0;
   move(prompt_y, 0);
   clrtoeol();
   mvprintw(prompt_y, (x_max - PROMPT_COLS) / 2, "%s", script_prompts[script_pos]);
   refresh();
}

static void
draw_popup(WINDOW *popup, int selected, int yes_x, int no_x, int quit_x)
{
   wclear(popup);
   box(popup, 0, 0);
   wbkgd(popup, COLOR_PAIR(1));
   mvwprintw(popup, 2, quit_x, "quit?");
   if (selected == 0)
   {
      wattron(popup, A_REVERSE);
      mvwprintw(popup, 4, yes_x, " yes ");
      wattroff(popup, A_REVERSE);
      mvwprintw(popup, 4, no_x, " no ");
   }
   else
   {
      mvwprintw(popup, 4, yes_x, " yes ");
      wattron(popup, A_REVERSE);
      mvwprintw(popup, 4, no_x, " no ");
      wattroff(popup, A_REVERSE);
   }
   wrefresh(popup);
}

static int
draw_pause_menu(void)
{
   int x_max;
   int y_max;
   int height = 7;
   int width = 28;
   getmaxyx(stdscr, y_max, x_max);
   int start_x = (x_max - width) / 2;
   int start_y = (y_max - height) / 2;
   int selected = 0; /* 0 = Yes, 1 = No */
   if (width > x_max)
      width = x_max;
   if (start_y < 0)
      start_y = 0;
   if (start_x < 0)
      start_x = 0;
   WINDOW *popup = newwin(height, width, start_y, start_x);
   if (popup == NULL)
      return 0; /* Terminal too small for the popup; treat as "no". */
   keypad(popup, TRUE);
   int yes_len = strlen(" yes ");
   int no_len = strlen(" no ");
   int spacing = 3;
   int popup_width = getmaxx(popup);
   int menu_width = yes_len + spacing + no_len;
   int menu_x = (popup_width - menu_width) / 2;
   int yes_x = menu_x;
   int no_x = menu_x + yes_len + spacing;
   int quit_x = (popup_width - (int)strlen("quit?")) / 2;
   mvwprintw(popup, 2, quit_x, "quit?");
   draw_popup(popup, selected, yes_x, no_x, quit_x);
   while (1)
   {
      /* Get input. */
      int c = wgetch(popup);
      /* Update selection. */
      /* yes/no are laid out horizontally, so h/l and left/right are accepted
       * as aliases for k/j and up/down. */
      if (c == KEY_J || c == KEY_DOWN || c == KEY_L || c == KEY_RIGHT)
         selected = (selected + 1) % POPUP_CHOICE_COUNT;
      if (c == KEY_K || c == KEY_UP || c == KEY_H || c == KEY_LEFT)
         /* + COUNT - 1 keeps the left operand non-negative: C's % on a
          * negative value yields a negative result, so (selected - 1) % 2
          * would give -1 at index 0. */
         selected = (selected + POPUP_CHOICE_COUNT - 1) % POPUP_CHOICE_COUNT;
      /* Select option on confirm. */
      if (c == KEY_Z || c == '\n')
      {
         delwin(popup);
         touchwin(stdscr);
         refresh();
         if (selected == 0)
            return 1;
         else
            return 0;
      }
      if (c == KEY_RESIZE)
      {
         getmaxyx(stdscr, y_max, x_max);
         clearok(stdscr, TRUE); /* Force full screen repaint. */
         /* Clear screen so old popup border disappears, then rebuild and
          * repaint what is underneath at the new size. The popup is modal, so
          * nothing else in the program ever sees this KEY_RESIZE. */
         clear();
         refresh();
         resize_current_state();
         popup_width = width;
         if (popup_width > x_max - 2) /* Leave at least a 1-column margin. */
            popup_width = x_max - 2;
         if (popup_width < 1) /* wresize() fails on a non-positive width. */
            popup_width = 1;
         /* Recompute size. */
         start_x = (x_max - popup_width) / 2;
         start_y = (y_max - height) / 2;
         if (start_x < 0)
            start_x = 0; /* Make sure it's never negative. */
         if (start_y < 0)
            start_y = 0;
         wresize(popup, height, popup_width);
         /* Move and redraw window. */
         mvwin(popup, start_y, start_x);
         popup_width = getmaxx(popup);
         menu_width = yes_len + spacing + no_len;
         menu_x = (popup_width - menu_width) / 2;
         yes_x = menu_x;
         no_x = menu_x + yes_len + spacing;
         /* strlen() is size_t (unsigned): without the cast a popup narrower
          * than "quit?" underflows to a huge value instead of going negative. */
         quit_x = (popup_width - (int)strlen("quit?")) / 2;
         if (quit_x < 0)
            quit_x = 0;
         draw_popup(popup, selected, yes_x, no_x, quit_x);
         continue; /* Go back to wgetch loop. */
      }
      draw_popup(popup, selected, yes_x, no_x, quit_x); /* Show the new selection. */
   }
   return 0;
}

/* Repaint the whole choice-menu screen: stdscr, the golden box, the marker and
 * the prompt. Needed after anything has painted over them, e.g. the pause
 * popup, which deletes its window without restoring what was underneath. */
static void
draw_choice_menu(void)
{
   if (choice_menu_window == NULL)
      return;
   touchwin(stdscr); /* Without this ncurses thinks the cells are still valid. */
   refresh();
   box(choice_menu_window, 0, 0);
   draw_choice_marker();
   draw_prompt();
   wrefresh(choice_menu_window);
}

/* Repaint whatever the current state owns, at the current size. */
static void
redraw_current_state(void)
{
   switch (current_game_state)
   {
      case STATE_CONTROLS:
         draw_controls_static(); /* Clears and recentres on its own. */
         break;
      case STATE_TEST:
         clear();
         refresh();
         draw_choice_menu();
         break;
      case STATE_TITLE:
      case STATE_GAME:
      case STATE_END:
         break;
   }
}

/* Rebuild the current state's windows at the new terminal size, then repaint.
 * Only STATE_TEST owns windows that need resizing. */
static void
resize_current_state(void)
{
   if (current_game_state == STATE_TEST && dialog_menu != NULL)
   {
      /* Fails on a tiny terminal, leaving the menu unposted with NULL windows.
       * Nothing to repaint in that case; main() retries once it grows. */
      if (!attach_choice_menu())
         return;
   }
   redraw_current_state();
}

int
main(int argc, char *argv[])
{
   /* Initialize ncurses. */
   setlocale(LC_ALL, ""); /* Support unicode utf-8 and wide chars, must be before initscr() */
   initscr(); /* Initialize ncurses data structures. */
   noecho(); /* Don't echo user input to the screen. */
   cbreak(); /* Disable line buffering. */
   curs_set(FALSE); /* Hide cursor. */
   keypad(stdscr, TRUE); /* Enable function keys and special keys. */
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
      bkgd(COLOR_PAIR(1)); /* Set the background text to be golden. */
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
      int c = getch();
      if (input_handle_global(c))
      {
         if (!is_game_running)
            break;
         /* Declined: the popup painted over the middle of the screen and then
          * deleted its window, so nothing underneath has been restored. */
         redraw_current_state();
         continue; /* declined - swallow the key */
      }
      switch (current_game_state)
      {
         case STATE_TEST:
            input_choice_menu(c);
            break;
         case STATE_TITLE:
            break;
         case STATE_CONTROLS:
            input_handle_controls(c);
            break;
         case STATE_GAME:
            mvprintw(0, 0, "game running...");
            break;
         case STATE_END:
            break;
      }
      /* input_handle_controls() can flip the state to STATE_TEST inside the
       * switch above, so build the menu lazily here, after dispatch. Doing it
       * before the switch left the screen blank until the next keypress. */
      if (current_game_state == STATE_TEST && dialog_menu == NULL)
         init_choice_menu();
      /* The terminal was too small for the window pair at some point, so the
       * menu is sitting there unposted with NULL windows. Retry now that it may
       * have grown; without this the choice box never comes back. */
      else if (current_game_state == STATE_TEST && choice_menu_window == NULL)
      {
         if (attach_choice_menu())
         {
            clear();
            refresh();
            draw_choice_marker();
            draw_prompt();
         }
      }
      /* Only STATE_TEST owns choice_menu_window; wrefresh(NULL) segfaults. */
      if (choice_menu_window != NULL)
         wrefresh(choice_menu_window);
   }
   rm_choice_menu();
   endwin(); /* End curses. */
   (void)argc;
   (void)argv;
   return 0;
}
