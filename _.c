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

#define _XOPEN_SOURCE_EXTENDED 1

#include <curses.h>
#include <locale.h>
#include <menu.h>
#include <ncurses.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))
#define ART_HEIGHT 16
#define ART_WIDTH 50
#define FLOWER_GIF_FRAME_COUNT 3
#define KEY_H 'h'
#define KEY_J 'j'
#define KEY_K 'k'
#define KEY_L 'l'
#define KEY_Q 'q'
#define KEY_RETURN 10
#define KEY_Z 'z'
#define MARKER_X 4
#define POPUP_CHOICE_COUNT 2
#define PROMPT_COLS 2
#define S_BED          "\U0001F6CF" /* 🛏 */
#define S_BLANK        ""
#define S_BLANK_SPACE  " "
#define S_BUILD        "\U0001F6E0" /* 🛠 */
#define S_CONTROLLER   L"\U0001f3ae" /* 🎮 */
#define S_GO           "\U0001F30C" /* 🌌 */
#define S_NO           "\u2a2f" /* ☒ */
#define S_ROCKET       "\U0001F680" /* 🚀 */
#define S_SELECT       "\u261c" /* ☜ */
#define S_SPARKLER     "\U0001F387" /* 🎇 */
#define S_YES          "\u2726" /* ✦ */

static wchar_t art_buffer[ART_HEIGHT][ART_WIDTH + 1];
static bool art_loaded = false;
static WINDOW *art_window = NULL;

/* handler stored in each menu item's user pointer. */
typedef void (*choice_fn)(const char *);

/* --- Script data:: ------------------------------------------------------- */
typedef enum
{
   STEP_CHOICE, /* shows art (optional) + a yes/no prompt, branches. */
   STEP_CUTSCENE, /* shows art, waits for z/enter, advances to 'next_step'. */
   STEP_END  /* shows art/gif + credits, then ends the game. */
} step_type;

typedef struct
{
   step_type type;
   const char *art_path; /* NULL = keep whatever art is already on screen */
   const char *prompt; /* STEP_CHOICE only */
   int yes_step; /* STEP_CHOICE only */
   int no_step; /* STEP_CHOICE only */
   int next_step; /* STEP_CUTSCENE only */
   bool show_gif; /* STEP_END only */
} script_step;

enum
{
   STEP_BED_CHOICE = 0,
   STEP_DAYNIGHT_CUTSCENE,
   STEP_WAKE_CUTSCENE,
   STEP_STAR_CUTSCENE,
   STEP_STAR_CHOICE,
   STEP_MATERIALS_CUTSCENE,
   STEP_ROCKET_BUILD_CUTSCENE,
   STEP_ROCKET_CHOICE,
   STEP_LIFTOFF_CUTSCENE,
   STEP_SAD_WALK1_CUTSCENE,
   STEP_SAD_WALK2_CUTSCENE,
   STEP_END_SAD1,
   STEP_END_SAD2,
   STEP_END_GOOD,
   SCRIPT_STEP_COUNT
};

static const script_step script_steps[SCRIPT_STEP_COUNT] =
{
   [STEP_BED_CHOICE] =
   {
      .type = STEP_CHOICE,
      .art_path = "txt_scn/txt_scn_bed.txt",
      .prompt = S_BED,
      .yes_step = STEP_WAKE_CUTSCENE,
      .no_step = STEP_DAYNIGHT_CUTSCENE,
   },
   [STEP_DAYNIGHT_CUTSCENE] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt_scn/txt_scn_day_night_cycle.txt",
      .next_step = STEP_BED_CHOICE, /* Loop back to the same question. */
   },
   [STEP_WAKE_CUTSCENE] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt_scn/txt_scn_boy_wakes_up.txt",
      .next_step = STEP_STAR_CUTSCENE,
   },
   [STEP_STAR_CUTSCENE] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt_scn/txt_scn_boy_looks_at_star.txt",
      .next_step = STEP_STAR_CHOICE,
   },
   [STEP_STAR_CHOICE] =
   {
      .type = STEP_CHOICE,
      .art_path = NULL, /* Keep the star art already on screen. */
      .prompt = S_SPARKLER,
      .yes_step = STEP_MATERIALS_CUTSCENE,
      .no_step = STEP_SAD_WALK1_CUTSCENE,
   },
   [STEP_MATERIALS_CUTSCENE] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt_scn/txt_scn_gathering_materials.txt",
      .next_step = STEP_ROCKET_BUILD_CUTSCENE,
   },
   [STEP_ROCKET_BUILD_CUTSCENE] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt_scn/txt_scn_building_rocket.txt",
      .next_step = STEP_ROCKET_CHOICE,
   },
   [STEP_ROCKET_CHOICE] =
   {
      .type = STEP_CHOICE,
      .art_path = NULL,
      .prompt = S_ROCKET,
      .yes_step = STEP_LIFTOFF_CUTSCENE,
      .no_step = STEP_SAD_WALK2_CUTSCENE,
   },
   [STEP_LIFTOFF_CUTSCENE] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt_scn/txt_scn_rocket_liftoff.txt",
      .next_step = STEP_END_GOOD,
   },
   [STEP_SAD_WALK1_CUTSCENE] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt_scn/txt_scn_boy_walks_away_sad.txt",
      .next_step = STEP_END_SAD1,
   },
   [STEP_SAD_WALK2_CUTSCENE] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt_scn/txt_scn_rocket_crumbles.txt",
      .next_step = STEP_END_SAD2,
   },
   [STEP_END_SAD1] =
   {
      .type = STEP_END,
      .art_path = NULL,
      .show_gif = false,
   },
   [STEP_END_SAD2] =
   {
      .type = STEP_END,
      .art_path = NULL,
      .show_gif = true,
   },
   [STEP_END_GOOD] =
   {
      .type = STEP_END,
      .art_path = "txt_scn/txt_scn_boy_smiles.txt",
      .show_gif = true,
   },
};

/* --- Function declarations:: --------------------------------------------- */
static bool AttachChoiceMenu(void);
static bool BuildArtWindow(void);
static bool BuildChoiceWindows(void);
static bool CreateChoiceMenu(void);
static void ControlsLayout(int *start_y, int *start_x);
static void DrawArtAnimated(void);
static void DrawArtStatic(void);
static void DrawChoiceMarker(void);
static void DrawControlsAnimated(void);
static void DrawControlsStatic(void);
static void DrawCredits(void);
static int DrawPauseMenu(void);
static void DrawPopup(WINDOW *popup, int selected, int yes_x, int no_x, int quit_x);
static void DrawPrompt(const char *prompt);
static void HideChoiceMenu(void);
static void InputChoiceMenu(int c);
static bool InputHandleGlobal(int c);
static void LayoutLines(const wchar_t *const *lines, int count, int *start_y, int *start_x);
static bool LoadArt(const char *path);
static void OnNo(const char *name);
static void OnYes(const char *name);
static void PlayChoice(const script_step *step);
static void PlayCutscene(const script_step *step);
static void PlayEnding(const script_step *step);
static void PlayFlowerGif(int loops);
static void RedrawCurrentState(void);
static void ResizeCurrentState(void);
static void RmChoiceMenu(void);
static void RunScript(void);
static void WaitForContinue(void);

/* --- Globals:: ------------------------------------------------------------*/
static int dialog_count = 0;
static int anim_char = 0;
static int anim_line = 0;
static bool is_controls_drawn = false;
static bool is_game_running = true;
static char *choices[] = { S_YES, S_NO };
static MENU *dialog_menu = NULL;
static ITEM **dialog_items = NULL;
static WINDOW *choice_menu_window = NULL;
static WINDOW *choice_menu_subwindow = NULL;
static int current_step = STEP_BED_CHOICE;
static int pending_step_target = -1;

static const char *const flower_gif_frames[FLOWER_GIF_FRAME_COUNT] =
{
   "txt_scn/txt_scn_flower_frame_01.txt",
   "txt_scn/txt_scn_flower_frame_02.txt",
   "txt_scn/txt_scn_flower_frame_03.txt",
};

static const wchar_t *controls[] =
{
   S_CONTROLLER,
   L"",
   L"k / <up>: move up ",
   L"j / <down>: move down",
   L"z / <enter>: select",
   L"q: quit "
};
static const int controls_lines = ARRAY_SIZE(controls);

static const wchar_t *credits[] =
{
   L"  spaceflower3001  ",
   L"",
   L"thank you for playing,",
};
static const int credits_lines = ARRAY_SIZE(credits);

typedef enum { STATE_CONTROLS, STATE_SCRIPT } game_state;
static game_state current_game_state = STATE_CONTROLS;

static char *blank_desc[] = { S_BLANK };

/* --- Layout helpers:: ---------------------------------------------------- */
static void
LayoutLines(const wchar_t *const *lines, int count, int *start_y, int *start_x)
{
   int max_len = 0;
   for (int i = 0; i < count; ++i)
   {
      int len = wcslen(lines[i]);
      if (len > max_len)
         max_len = len;
   }
   int x_max;
   int y_max;
   getmaxyx(stdscr, y_max, x_max);
   *start_x = (x_max - max_len) / 2;
   *start_y = (y_max - count) / 2;
}

static void
ControlsLayout(int *start_y, int *start_x)
{
   LayoutLines(controls, controls_lines, start_y, start_x);
}

/* --- Global input / pause:: ---------------------------------------------- */
static bool
InputHandleGlobal(int c)
{
   if (c != KEY_Q)
      return false;
   if (DrawPauseMenu())
      is_game_running = false;
   return true;
}

/* --- Choice menu:: ------------------------------------------------------- */
static bool
BuildChoiceWindows(void)
{
   if (dialog_menu != NULL)
      unpost_menu(dialog_menu);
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
   refresh();
   int x_max = 0;
   int y_max = 0;
   getmaxyx(stdscr, y_max, x_max);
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
   wbkgd(choice_menu_window, COLOR_PAIR(1));
   box(choice_menu_window, 0, 0);
   return true;
}

static bool
AttachChoiceMenu(void)
{
   if (dialog_menu == NULL)
      return false;
   if (!BuildChoiceWindows())
      return false;
   set_menu_win(dialog_menu, choice_menu_window);
   set_menu_sub(dialog_menu, choice_menu_subwindow);
   post_menu(dialog_menu);
   return true;
}

/* Tears down the window pair without freeing the ITEM/MENU objects themselves,
 * used between scenes, where the menu will be shown again later with a
 * different prompt but the same yes/no items. */
static void
HideChoiceMenu(void)
{
   if (dialog_menu != NULL)
      unpost_menu(dialog_menu);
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

/* Builds the ITEM/MENU objects once at startup. The window pair (which changes
 * size/position per scene) is built separately by attach_choice_menu() each
 * time a STEP_CHOICE needs to show them. */
static bool
CreateChoiceMenu(void)
{
   int n_choices = ARRAY_SIZE(choices);
   ITEM **dialog_choices = (ITEM **)calloc(n_choices + 1, sizeof(ITEM *));
   if (dialog_choices == NULL)
      return false;
   for (int i = 0; i < n_choices; ++i)
   {
      dialog_choices[i] = new_item(choices[i], blank_desc[0]);
      if (dialog_choices[i] == NULL)
      {
         for (int j = 0; j < i; ++j)
            free_item(dialog_choices[j]);
         free(dialog_choices);
         return false;
      }
      /* choices[] is { S_YES, S_NO }. */
      if (i == 0)
         set_item_userptr(dialog_choices[i], OnYes);
      else
         set_item_userptr(dialog_choices[i], OnNo);
   }
   dialog_choices[n_choices] = NULL;
   dialog_menu = new_menu(dialog_choices);
   if (dialog_menu == NULL)
   {
      for (int i = 0; i < n_choices; ++i)
         free_item(dialog_choices[i]);
      free(dialog_choices);
      return false;
   }
   dialog_items = dialog_choices;
   dialog_count = n_choices;
   menu_opts_off(dialog_menu, O_NONCYCLIC);
   set_menu_format(dialog_menu, 4, 1);
   return true;
}

static void
RmChoiceMenu(void)
{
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
OnYes(const char *name)
{
   (void)name;
   pending_step_target = script_steps[current_step].yes_step;
}

static void
OnNo(const char *name)
{
   (void)name;
   pending_step_target = script_steps[current_step].no_step;
}

static void
InputChoiceMenu(int c)
{
   if (dialog_menu == NULL)
      return;
   if (choice_menu_window == NULL && c != KEY_RESIZE)
      return;
   switch (c)
   {
   case KEY_J: /* fallthrough. */
   case KEY_DOWN:
      menu_driver(dialog_menu, REQ_NEXT_ITEM);
      DrawChoiceMarker();
      wrefresh(choice_menu_window);
      break;
   case KEY_K: /* fallthrough. */
   case KEY_UP:
      menu_driver(dialog_menu, REQ_PREV_ITEM);
      DrawChoiceMarker();
      wrefresh(choice_menu_window);
      break;
   case KEY_RETURN: /* fallthrough. */
   case KEY_Z:
   {
      ITEM *cur = current_item(dialog_menu);
      if (cur == NULL)
         break;
      choice_fn p = item_userptr(cur);
      if (p)
         p(item_name(cur));
      break;
   }
   case KEY_RESIZE:
   {
      if (!AttachChoiceMenu())
         break;
      touchwin(stdscr);
      clear();
      refresh();
      DrawChoiceMarker();
      DrawPrompt(script_steps[current_step].prompt);
      wrefresh(choice_menu_window);
      break;
   }
   }
   if (choice_menu_window != NULL)
      wrefresh(choice_menu_window);
}

static void
DrawChoiceMarker(void)
{
   ITEM *cur;
   int i;
   int sel;
   if (dialog_menu == NULL || choice_menu_window == NULL)
      return;
   cur = current_item(dialog_menu);
   if (!cur)
      return;
   sel = item_index(cur);
   for (i = 0; i < dialog_count; i++)
   {
      int row = i - top_row(dialog_menu) + 1;
      if (row < 1 || row > 4)
         continue;
      if (i == sel)
          mvwprintw(choice_menu_window, row, MARKER_X, "%s", S_SELECT);
      else
          mvwprintw(choice_menu_window, row, MARKER_X, "%s", S_BLANK_SPACE);
   }
}

static void
DrawPrompt(const char *prompt)
{
   if (choice_menu_window == NULL)
      return;
   int x_max = getmaxx(stdscr);
   int prompt_y = getbegy(choice_menu_window) - 2;
   if (prompt_y < 0)
      prompt_y = 0;
   move(prompt_y, 0);
   clrtoeol();
   mvprintw(prompt_y, (x_max - PROMPT_COLS) / 2, "%s", prompt);
   refresh();
}

/* --- Controls screen:: --------------------------------------------------- */
static void
DrawControlsStatic(void)
{
   int start_x;
   int start_y;
   ControlsLayout(&start_y, &start_x);
   clear();
   for (int i = 0; i < controls_lines; ++i)
      mvaddwstr(start_y + i, start_x, controls[i]);
   refresh();
}

static void
DrawControlsAnimated(void)
{
   int start_x;
   int start_y;
   ControlsLayout(&start_y, &start_x);
   bool active = true;
   anim_line = 0;
   anim_char = 0;
   nodelay(stdscr, TRUE);
   clear();
   while (active)
   {
      int c = getch();
      if (c != ERR)
      {
         if (InputHandleGlobal(c))
         {
            if (!is_game_running)
            {
               active = false;
               break;
            }
            ControlsLayout(&start_y, &start_x);
            clear();
            for (int i = 0; i < anim_line; ++i)
               mvaddwstr(start_y + i, start_x, controls[i]);
            refresh();
         }
         else if (c == KEY_RESIZE)
         {
            ControlsLayout(&start_y, &start_x);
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
               active = false;
         }
         refresh();
         napms(17);
      }
   }
   nodelay(stdscr, FALSE);
   if (!is_game_running)
      return;
   for (int i = 0; i < controls_lines; ++i)
      mvaddwstr(start_y + i, start_x, controls[i]);
   refresh();
}

static void
DrawCredits(void)
{
   int start_y;
   int start_x;
   LayoutLines(credits, credits_lines, &start_y, &start_x);
   clear();
   for (int i = 0; i < credits_lines; ++i)
      mvaddwstr(start_y + i, start_x, credits[i]);
   refresh();
}

/* --- Pause popup:: ------------------------------------------------------- */
static void
DrawPopup(WINDOW *popup, int selected, int yes_x, int no_x, int quit_x)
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
DrawPauseMenu(void)
{
   int x_max;
   int y_max;
   int height = 7;
   int width = 28;
   getmaxyx(stdscr, y_max, x_max);
   int start_x = (x_max - width) / 2;
   int start_y = (y_max - height) / 2;
   int selected = 0;
   if (width > x_max)
      width = x_max;
   if (start_y < 0)
      start_y = 0;
   if (start_x < 0)
      start_x = 0;
   WINDOW *popup = newwin(height, width, start_y, start_x);
   if (popup == NULL)
      return 0;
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
   DrawPopup(popup, selected, yes_x, no_x, quit_x);
   while (true)
   {
      int c = wgetch(popup);
      if (c == KEY_J || c == KEY_DOWN || c == KEY_L || c == KEY_RIGHT)
         selected = (selected + 1) % POPUP_CHOICE_COUNT;
      if (c == KEY_K || c == KEY_UP || c == KEY_H || c == KEY_LEFT)
         selected = (selected + POPUP_CHOICE_COUNT - 1) % POPUP_CHOICE_COUNT;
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
         clearok(stdscr, TRUE);
         clear();
         refresh();
         ResizeCurrentState();
         popup_width = width;
         if (popup_width > x_max - 2)
            popup_width = x_max - 2;
         if (popup_width < 1)
            popup_width = 1;
         start_x = (x_max - popup_width) / 2;
         start_y = (y_max - height) / 2;
         if (start_x < 0)
            start_x = 0;
         if (start_y < 0)
            start_y = 0;
         wresize(popup, height, popup_width);
         mvwin(popup, start_y, start_x);
         popup_width = getmaxx(popup);
         menu_width = yes_len + spacing + no_len;
         menu_x = (popup_width - menu_width) / 2;
         yes_x = menu_x;
         no_x = menu_x + yes_len + spacing;
         quit_x = (popup_width - (int)strlen("quit?")) / 2;
         if (quit_x < 0)
            quit_x = 0;
         DrawPopup(popup, selected, yes_x, no_x, quit_x);
         continue;
      }
      DrawPopup(popup, selected, yes_x, no_x, quit_x);
   }
   return 0;
}

/* --- Redraw / resize dispatch:: ------------------------------------------ */
static void
RedrawCurrentState(void)
{
   switch (current_game_state)
   {
   case STATE_CONTROLS:
      DrawControlsStatic();
      break;
   case STATE_SCRIPT:
      clear();
      refresh();
      if (art_window != NULL)
         DrawArtStatic();
      if (choice_menu_window != NULL)
      {
         box(choice_menu_window, 0, 0);
         DrawChoiceMarker();
         DrawPrompt(script_steps[current_step].prompt);
         wrefresh(choice_menu_window);
      }
      break;
   }
}

static void
ResizeCurrentState(void)
{
   switch (current_game_state)
   {
   case STATE_CONTROLS:
      DrawControlsStatic();
      return;
   case STATE_SCRIPT:
      if (art_window != NULL)
         BuildArtWindow();
      if (choice_menu_window != NULL)
         AttachChoiceMenu();
      RedrawCurrentState();
      return;
   }
}

/* Blocks until z/enter is pressed, handling quit and resize along the way.
 * Used after every cutscene and after the controls screen. */
static void
WaitForContinue(void)
{
   while (is_game_running)
   {
      int c = getch();
      if (InputHandleGlobal(c))
      {
         if (!is_game_running)
            return;
         RedrawCurrentState();
         continue;
      }
      if (c == KEY_RETURN || c == KEY_Z)
         return;
      if (c == KEY_RESIZE)
         ResizeCurrentState();
   }
}

/* --- Art loading / drawing:: ----------------------------------------------*/
static bool
LoadArt(const char *path)
{
   FILE *f = fopen(path, "r");
   if (f == NULL)
      return false;
   char line[ART_WIDTH * 4 + 8];
   int row = 0;
   while (row < ART_HEIGHT && fgets(line, sizeof line, f) != NULL)
   {
      size_t len = strlen(line);
      while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
         line[--len] = '\0';
      mbstate_t state;
      memset(&state, 0, sizeof state);
      const char *src = line;
      size_t n = mbsrtowcs(art_buffer[row], &src, ART_WIDTH, &state);
      if (n == (size_t)-1)
         n = 0;
      art_buffer[row][n] = L'\0';
      row++;
   }
   fclose(f);
   while (row < ART_HEIGHT)
      art_buffer[row++][0] = L'\0';
   art_loaded = true;
   return true;
}

static bool
BuildArtWindow(void)
{
   if (art_window != NULL)
   {
      werase(art_window);
      delwin(art_window);
      art_window = NULL;
   }
   refresh();
   int x_max;
   int y_max;
   getmaxyx(stdscr, y_max, x_max);
   int win_h = ART_HEIGHT + 2;
   int win_w = ART_WIDTH + 2;
   if (win_h > y_max)
      win_h = y_max;
   if (win_w > x_max)
      win_w = x_max;
   if (win_h < 1)
      win_h = 1;
   if (win_w < 1)
      win_w = 1;
   int start_x = (x_max - win_w) / 2;
   int start_y = (y_max - win_h) / 2;
   if (start_x < 0)
      start_x = 0;
   if (start_y < 0)
      start_y = 0;
   art_window = newwin(win_h, win_w, start_y, start_x);
   if (art_window == NULL)
      return false;
   wbkgd(art_window, COLOR_PAIR(1));
   box(art_window, 0, 0);
   return true;
}

static void
DrawArtStatic(void)
{
   if (art_window == NULL || !art_loaded)
      return;
   for (int i = 0; i < ART_HEIGHT; ++i)
      mvwaddwstr(art_window, 1 + i, 1, art_buffer[i]);
   wrefresh(art_window);
}

static void
DrawArtAnimated(void)
{
   if (art_window == NULL || !art_loaded)
      return;
   int anim_row = 0;
   int anim_col = 0;
   bool active = true;
   nodelay(stdscr, TRUE);
   werase(art_window);
   box(art_window, 0, 0);
   wrefresh(art_window);
   while (active)
   {
      int c = getch();
      if (c != ERR)
      {
         if (InputHandleGlobal(c))
         {
            if (!is_game_running)
               break;
            werase(art_window);
            box(art_window, 0, 0);
            for (int i = 0; i < anim_row; ++i)
               mvwaddwstr(art_window, 1 + i, 1, art_buffer[i]);
            wrefresh(art_window);
         }
         else if (c == KEY_RESIZE)
         {
            if (BuildArtWindow())
            {
               anim_row = 0;
               anim_col = 0;
               werase(art_window);
               box(art_window, 0, 0);
               wrefresh(art_window);
            }
         }
      }
      if (anim_row < ART_HEIGHT)
      {
         if (art_buffer[anim_row][anim_col])
         {
            wchar_t tmp[2] = { art_buffer[anim_row][anim_col], L'\0' };
            mvwaddwstr(art_window, 1 + anim_row, 1 + anim_col, tmp);
            anim_col++;
         }
         else
         {
            anim_row++;
            anim_col = 0;
            if (anim_row >= ART_HEIGHT)
               active = false;
         }
         wrefresh(art_window);
         napms(1);
      }
   }
   nodelay(stdscr, FALSE);
   if (!is_game_running)
      return;
   DrawArtStatic();
}

/* Cycles the flower gif frames for `loops` full cycles, or until z/enter
 * skips it. Reuses art_window/art_buffer -- callers must have already hidden
 * the choice menu and cleared the screen. */
static void
PlayFlowerGif(int loops)
{
   BuildArtWindow();
   nodelay(stdscr, TRUE);
   for (int loop = 0; loop < loops && is_game_running; ++loop)
   {
      for (int f = 0; f < FLOWER_GIF_FRAME_COUNT && is_game_running; ++f)
      {
         if (!LoadArt(flower_gif_frames[f]))
            continue; /* Missing frame file: skip it rather than crash. */
         DrawArtStatic();
         for (int waited = 0; waited < 300 && is_game_running; waited += 20)
         {
            int c = getch();
            if (c != ERR)
            {
               if (InputHandleGlobal(c))
               {
                  if (!is_game_running)
                     break;
                  RedrawCurrentState();
               }
               else if (c == KEY_RETURN || c == KEY_Z)
               {
                  nodelay(stdscr, FALSE);
                  return;
               }
               else if (c == KEY_RESIZE)
               {
                  BuildArtWindow();
                  DrawArtStatic();
               }
            }
            napms(20);
         }
      }
   }
   nodelay(stdscr, FALSE);
}

/* --- Scene players:: ----------------------------------------------------- */
static void
PlayCutscene(const script_step *step)
{
   HideChoiceMenu();
   clear();
   refresh();
   if (step->art_path != NULL)
   {
      LoadArt(step->art_path);
      BuildArtWindow();
      DrawArtAnimated();
      if (!is_game_running)
         return;
   }
   WaitForContinue();
   if (!is_game_running)
      return;
   current_step = step->next_step;
}

static void
PlayChoice(const script_step *step)
{
   if (step->art_path != NULL)
   {
      clear();
      refresh();
      LoadArt(step->art_path);
      BuildArtWindow();
      DrawArtAnimated();
      if (!is_game_running)
         return;
   }
   if (!AttachChoiceMenu())
      return; /* terminal too small right now; run_script() retries us */
   DrawPrompt(step->prompt);
   DrawChoiceMarker();
   wrefresh(choice_menu_window);
   pending_step_target = -1;
   while (pending_step_target == -1 && is_game_running)
   {
      int c = getch();
      if (InputHandleGlobal(c))
      {
         if (!is_game_running)
            return;
         RedrawCurrentState();
         continue;
      }
      InputChoiceMenu(c);
   }
   if (is_game_running)
      current_step = pending_step_target;
}

static void
PlayEnding(const script_step *step)
{
   HideChoiceMenu();
   clear();
   refresh();
   if (step->art_path != NULL)
   {
      LoadArt(step->art_path);
      BuildArtWindow();
      DrawArtAnimated();
      if (!is_game_running)
         return;
   }
   if (step->show_gif)
   {
      PlayFlowerGif(3);
      if (!is_game_running)
         return;
   }
   DrawCredits();
   WaitForContinue();
   abort();
}

static void
RunScript(void)
{
   while (is_game_running)
   {
      const script_step *step = &script_steps[current_step];
      switch (step->type)
      {
      case STEP_CUTSCENE:
         PlayCutscene(step);
         break;
      case STEP_CHOICE:
         PlayChoice(step);
         break;
      case STEP_END:
         PlayEnding(step);
         return;
      }
   }
}

/* --- Main:: -------------------------------------------------------------- */
int
main(int argc, char *argv[])
{
   setlocale(LC_ALL, "");
   initscr();
   noecho();
   cbreak();
   curs_set(FALSE);
   keypad(stdscr, TRUE);
   if (!has_colors())
   {
      endwin();
      printf("Your terminal does not support colors. Please enable colors to play this game.\n");
      return -1;
   }
   start_color();
   init_color(COLOR_YELLOW, 1000, 792, 0);
   init_pair(1, COLOR_YELLOW, COLOR_BLACK);
   bkgd(COLOR_PAIR(1));
   clear();
   if (!CreateChoiceMenu())
   {
      endwin();
      fprintf(stderr, "failed to create choice menu\n");
      return -1;
   }
   current_game_state = STATE_CONTROLS;
   if (!is_controls_drawn)
   {
      DrawControlsAnimated();
      is_controls_drawn = true;
   }
   if (is_game_running)
      WaitForContinue();
   if (is_game_running)
   {
      current_game_state = STATE_SCRIPT;
      current_step = STEP_BED_CHOICE;
      RunScript();
   }
   RmChoiceMenu();
   endwin();
   (void)argc;
   (void)argv;
   return 0;
}
