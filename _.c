/*
 * _.c, main file 
 *
 * build a rocket ship to sail the stars
 *
 * LICENSE: TFL
 * ~ 2026, spaceflower3001, <spaceflower3001 at gmail dot com>
 */

/* Please keep this at the top of the file. */
#define _XOPEN_SOURCE_EXTENDED 1

#include <curses.h>
#include <locale.h>
#include <menu.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))
#define ART_MAX_HEIGHT 200
#define ART_MAX_WIDTH 80
#define ART_MIN_HEIGHT 16
#define ART_MIN_WIDTH 50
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

/* Symbols, used macro so we don't have to type the Unicode hex # over and over. */
#define SYM_BED "\U0001F6CF" /* 🛏 */
#define SYM_BLANK ""
#define SYM_BLANK_SPACE " "
#define SYM_BUILD "\U0001F6E0" /* 🛠 */
#define SYM_CONTROLLER  L"\U0001F3AE" /* 🎮 */
#define SYM_GO "\U0001F30C" /* 🌌 */
#define SYM_NO "\U00002A2F" /* ☒ */
#define SYM_ROCKET "\U0001F680" /* 🚀 */
#define SYM_SELECT "\U0000261C" /* ☜ */
#define SYM_SPARKLER "\U0001F387" /* 🎇 */
#define SYM_YES "\U00002726" /* ✦ */

/* --- Types:: ------------------------------------------------------------- */
/* Handler stored in each menu item's user pointer. */
typedef void (*choice_handler_fn)(const char *);

typedef enum
{
   STEP_CHOICE, // shows art + a yes/no prompt, branches.
   STEP_CUTSCENE, // shows art, waits for z/enter, advances to 'next_step'.
   STEP_END  // shows art/gif + credits, then ends the game.
} SceneState;

/* Game scene list. */
typedef enum
{
   SCN_BED_CHOICE = 0,
   SCN_DAY_AND_NIGHT,
   SCN_WAKE,
   SCN_STAR,
   SCN_STAR_CHOICE,
   SCN_MATERIALS,
   SCN_ROCKET_BUILD,
   SCN_ROCKET_BUILD_CHOICE,
   SCN_LIFTOFF,
   SCN_BOY_WALKS_AWAY_SAD,
   SCN_ROCKET_CRUMBLES,
   SCN_END_SAD_01,
   SCN_END_SAD_02,
   SCN_END_JOY,
   SCN_STEP_COUNT
} GameScene;

typedef enum
{
   STATE_CONTROLS,
   STATE_SCENE
} GameState;

/* Data for each scene. */
typedef struct
{
   SceneState type;
   const char *art_path; // NULL, keep whatever art is already on screen.
   const char *prompt; // STEP_CHOICE only.
   int yes_step; // STEP_CHOICE only.
   int no_step; // STEP_CHOICE only.
   int next_step; // STEP_CUTSCENE only.
   bool show_gif; // STEP_END only.
   bool is_borderless; // no box, no ART_MIN_WIDTH/ART_MIN_HEIGHT cap, art drawn at its own size.
   int char_delay_ms; // ms between each drawn character; 0 means the default of 1.
   const char *crash_msg; // STEP_END only message printed by the fake crash.
} SceneData;

/* --- Function declarations:: --------------------------------------------- */
static bool AttachChoiceMenu(void);
static bool BuildArtWindow(void);
static bool BuildChoiceWindows(void);
static bool CreateChoiceMenu(void);
static void ControlsLayout(int *start_y, int *start_x);
static void DrawArtAnimated(void);
static void DrawArtStill(void);
static void DrawChoiceMarker(void);
static void DrawControlsAnimated(void);
static void DrawControlsStill(void);
static void DrawCredits(void);
static int DrawPauseMenu(void);
static void DrawPopup(WINDOW *popup, int selected, int yes_x, int no_x, int quit_x);
static void DrawPrompt(const char *prompt);
static void HideChoiceMenu(void);
static void InputChoiceMenu(int key);
static bool InputHandleGlobal(int key);
static void LayoutLines(const wchar_t *const *lines, int count, int *start_y, int *start_x);
static bool LoadArt(const char *path);
static void OnNo(const char *name);
static void OnYes(const char *name);
static void PlayChoice(const SceneData *step);
static void PlayCutscene(const SceneData *step);
static void FakeCrash(const char *msg);
static void PlayEnding(const SceneData *step);
static void PlayFlowerGif(int loops);
static void RedrawCurrentState(void);
static void RepaintArtProgress(int row, int col);
static void Shutdown(void);
static void DestroyArtWindow(void);
static bool ShouldQuit(void);
static void ResizeCurrentState(void);
static void DestroyChoiceMenu(void);
static void RunScene(void);
static void WaitForContinue(void);

/* --- Globals:: ------------------------------------------------------------*/
static int ani_char = 0;
static int ani_line = 0;
static int ani_row = 0;
static int ani_col = 0;
static bool is_art_animating = false;
static int art_cols = 0; // real widest line of the last LoadArt() file
static int art_rows = 0; // real row count of the last LoadArt() file
static bool art_borderless = false;
static int art_char_delay = 1;
static wchar_t art_buffer[ART_MAX_HEIGHT][ART_MAX_WIDTH + 1]; // store unicode art.
static bool has_art_loaded = false;
static WINDOW *art_window = NULL;
static char *blank_desc[] = { SYM_BLANK };
static char *choices[] = { SYM_YES, SYM_NO };
static WINDOW *choice_menu_window = NULL;
static WINDOW *choice_menu_subwindow = NULL;
static volatile sig_atomic_t quit_requested = 0;

/* Controls text. */
static const wchar_t *controls_text[] =
{
   SYM_CONTROLLER,
   L"",
   L"k / <up>: move up ",
   L"j / <down>: move down",
   L"z / <enter>: select",
   L"q: quit "
};

/* Computes the number of elements in the controls array. */
static const int controls_lines = ARRAY_SIZE(controls_text);

/* Credits text. */
static const wchar_t *credits_text[] =
{
   L"  𝓼𝓹𝓪𝓬𝓮𝓯𝓵𝓸𝔀𝓮𝓻³⁰⁰¹  ",
   L"",
   L"thank you for playing,"
};

/* Computes the number of elements in the credits array. */
static const int credits_lines = ARRAY_SIZE(credits_text);
static int current_scene = SCN_BED_CHOICE; // first scene is `txt_bed`.
static GameState current_game_state = STATE_CONTROLS; // show the user controls first out of anything.
static int dialog_count = 0;
static MENU *dialog_menu = NULL;
static ITEM **dialog_items = NULL;

/* Segmented animation for spaceflower3001 logo (Read only) */
static const char *const flower_gif_frames[FLOWER_GIF_FRAME_COUNT] =
{
   "txt/txt_flower_frame_01.txt",
   "txt/txt_flower_frame_02.txt",
   "txt/txt_flower_frame_03.txt"
};

static bool is_controls_drawn = false;
static bool is_game_running = true;
static int pending_step_target = -1;

static const SceneData scene_steps[SCN_STEP_COUNT] =
{
   [SCN_BED_CHOICE] =
   {
      .type = STEP_CHOICE,
      .art_path = "txt/txt_bed.txt",
      .prompt = SYM_BED,
      .yes_step = SCN_WAKE,
      .no_step = SCN_DAY_AND_NIGHT
   },
   [SCN_DAY_AND_NIGHT] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt/txt_day_night_cycle.txt",
      .next_step = SCN_BED_CHOICE // loop back to the same question.
   },
   [SCN_WAKE] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt/txt_boy_wakes_up.txt",
      .next_step = SCN_STAR
   },
   [SCN_STAR] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt/txt_boy_looks_at_star.txt",
      .next_step = SCN_STAR_CHOICE
   },
   [SCN_STAR_CHOICE] =
   {
      .type = STEP_CHOICE,
      .art_path = NULL, /* Keep the star art already on screen. */
      .prompt = SYM_SPARKLER,
      .yes_step = SCN_MATERIALS,
      .no_step = SCN_BOY_WALKS_AWAY_SAD
   },
   [SCN_MATERIALS] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt/txt_gathering_materials.txt",
      .next_step = SCN_ROCKET_BUILD
   },
   [SCN_ROCKET_BUILD] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt/txt_building_rocket.txt",
      .next_step = SCN_ROCKET_BUILD_CHOICE
   },
   [SCN_ROCKET_BUILD_CHOICE] =
   {
      .type = STEP_CHOICE,
      .art_path = NULL,
      .prompt = SYM_ROCKET,
      .yes_step = SCN_LIFTOFF,
      .no_step = SCN_ROCKET_CRUMBLES
   },
   [SCN_LIFTOFF] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt/txt_rocket_liftoff.txt",
      .next_step = SCN_END_JOY
   },
   [SCN_BOY_WALKS_AWAY_SAD] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt/txt_boy_walks_away_sad.txt",
      .next_step = SCN_END_SAD_01,
      .is_borderless = true,
      .char_delay_ms = 4
   },
   [SCN_ROCKET_CRUMBLES] =
   {
      .type = STEP_CUTSCENE,
      .art_path = "txt/txt_rocket_crumbles.txt",
      .next_step = SCN_END_SAD_02
   },
   [SCN_END_SAD_01] =
   {
      .type = STEP_END,
      .art_path = NULL,
      .show_gif = false,
      .crash_msg = "What am I doing here...?"
   },
   [SCN_END_SAD_02] =
   {
      .type = STEP_END,
      .art_path = NULL,
      .show_gif = true,
      .crash_msg = "I don't know why..."
   },
   [SCN_END_JOY] =
   {
      .type = STEP_END,
      .art_path = "txt/txt_boy_smiles.txt",
      .show_gif = true,
      .crash_msg = "Hello universe...! I am,   "
   },
};

static void
OnQuitSignal(int sig)
{
   (void)sig;
   quit_requested = 1;
}

static bool
ShouldQuit(void)
{
   if (quit_requested)
      is_game_running = false;
   return !is_game_running;
}

/* --- Helpers:: ----------------------------------------------------------- */

static int 
ArtMinH(void)
{
   return art_borderless ? art_rows : ART_MIN_HEIGHT; 
}

static int 
ArtMinW(void)
{
   return art_borderless ? art_cols : ART_MIN_WIDTH; 
}

static int 
ArtMaxH(void)
{
   return art_borderless ? ART_MAX_HEIGHT : ART_MIN_HEIGHT; 
}

static int 
ArtPad(void)
{
   return art_borderless ? 0 : 1;
}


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
   int x_max = 0;
   int y_max = 0;
   getmaxyx(stdscr, y_max, x_max);
   *start_x = (x_max - max_len) / 2;
   *start_y = (y_max - count) / 2;
}

static void
ControlsLayout(int *start_y, int *start_x)
{
   LayoutLines(controls_text, controls_lines, start_y, start_x);
}

/* --- Global input / pause:: ---------------------------------------------- */
static bool
InputHandleGlobal(int key)
{
   if (key != KEY_Q)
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
DestroyChoiceMenu(void)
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
DestroyArtWindow(void)
{
   if (art_window != NULL)
   {
      delwin(art_window);
      art_window = NULL;
   }
}

static void
OnYes(const char *name)
{
   (void)name;
   pending_step_target = scene_steps[current_scene].yes_step;
}

static void
OnNo(const char *name)
{
   (void)name;
   pending_step_target = scene_steps[current_scene].no_step;
}

static void
DrawChoiceMarker(void)
{
   if (dialog_menu == NULL || choice_menu_window == NULL)
      return;
   ITEM *cur = current_item(dialog_menu);
   if (!cur)
      return;
   int sel = item_index(cur);
   for (int i = 0; i < dialog_count; i++)
   {
      int row = i - top_row(dialog_menu) + 1;
      if (row < 1 || row > 4)
         continue;
      if (i == sel)
          mvwprintw(choice_menu_window, row, MARKER_X, "%s", SYM_SELECT);
      else
          mvwprintw(choice_menu_window, row, MARKER_X, "%s", SYM_BLANK_SPACE);
   }
}

static void
InputChoiceMenu(int key)
{
   if (dialog_menu == NULL)
      return;
   if (choice_menu_window == NULL && key != KEY_RESIZE)
      return;
   switch (key)
   {
   case KEY_J: // fallthrough
   case KEY_DOWN:
      menu_driver(dialog_menu, REQ_NEXT_ITEM);
      DrawChoiceMarker();
      wrefresh(choice_menu_window);
      break;
   case KEY_K: // fallthrough
   case KEY_UP:
      menu_driver(dialog_menu, REQ_PREV_ITEM);
      DrawChoiceMarker();
      wrefresh(choice_menu_window);
      break;
   case KEY_RETURN: // fallthrough
   case KEY_Z:
   {
      ITEM *cur = current_item(dialog_menu);
      if (cur == NULL)
         break;
      choice_handler_fn on_select = item_userptr(cur);
      if (on_select) 
         on_select(item_name(cur));
      break;
   }
   case KEY_RESIZE:
   {
      ResizeCurrentState();
      break;
   }
   }
   if (choice_menu_window != NULL)
      wrefresh(choice_menu_window);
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
DrawControlsStill(void)
{
   int start_x = 0;
   int start_y = 0;
   ControlsLayout(&start_y, &start_x);
   clear();
   for (int i = 0; i < controls_lines; ++i)
      mvaddwstr(start_y + i, start_x, controls_text[i]);
   refresh();
}

static void
DrawControlsAnimated(void)
{
   int start_x = 0;
   int start_y = 0;
   ControlsLayout(&start_y, &start_x);
   bool is_active = true;
   ani_line = 0;
   ani_char = 0;
   nodelay(stdscr, TRUE);
   clear();
   while (is_active)
   {
      int key = getch(); 
      if (ShouldQuit())
         return;
      if (key != ERR)
      {
         if (InputHandleGlobal(key))
         {
            if (!is_game_running)
            {
               break;
            }
            ControlsLayout(&start_y, &start_x);
            clear();
            for (int i = 0; i < ani_line; ++i)
               mvaddwstr(start_y + i, start_x, controls_text[i]);
            refresh();
         }
         else if (key == KEY_RESIZE)
         {
            ControlsLayout(&start_y, &start_x);
            clear();
            for (int i = 0; i < ani_line; ++i)
               mvaddwstr(start_y + i, start_x, controls_text[i]);
            refresh();
         }
      }
      if (ani_line < controls_lines)
      {
         if (controls_text[ani_line][ani_char])
         {
            wchar_t wc[2];
            wc[0] = controls_text[ani_line][ani_char];
            wc[1] = L'\0';
            mvaddwstr(start_y + ani_line, start_x + ani_char, wc);
            ani_char++;
         }
         else
         {
            ani_line++;
            ani_char = 0;
            if (ani_line >= controls_lines)
               is_active = false;
         }
         refresh();
         napms(17);
      }
   }
   nodelay(stdscr, FALSE);
   if (!is_game_running)
      return;
   for (int i = 0; i < controls_lines; ++i)
      mvaddwstr(start_y + i, start_x, controls_text[i]);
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
   int x_max = 0;
   int y_max = 0;
   const int preferred_width = 28;
   int height = 7;
   int width = preferred_width;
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
      int key = wgetch(popup);
      if (ShouldQuit())
         return 1;
      if (key == KEY_J || key == KEY_DOWN || key == KEY_L || key == KEY_RIGHT)
         selected = (selected + 1) % POPUP_CHOICE_COUNT;
      if (key == KEY_K || key == KEY_UP || key == KEY_H || key == KEY_LEFT)
         selected = (selected + POPUP_CHOICE_COUNT - 1) % POPUP_CHOICE_COUNT;
      if (key == KEY_Z || key == '\n')
      {
         delwin(popup);
         touchwin(stdscr);
         refresh();
         if (selected == 0)
            return 1;
         else
            return 0;
      }
      if (key == KEY_RESIZE)
      {
         getmaxyx(stdscr, y_max, x_max);
         clearok(stdscr, TRUE);
         clear();
         refresh();
         ResizeCurrentState();
         popup_width = preferred_width;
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
      DrawControlsStill();
      break;
   case STATE_SCENE:
      clear();
      refresh();
      if (art_window != NULL)
      {
         touchwin(art_window);
         werase(art_window);
         if (!art_borderless)
            box(art_window, 0, 0);
         if (is_art_animating)
         {
            RepaintArtProgress(ani_row, ani_col);
            wrefresh(art_window);
         }
         else
            DrawArtStill();
      }
      if (choice_menu_window != NULL)
      {
         box(choice_menu_window, 0, 0);
         DrawChoiceMarker();
         DrawPrompt(scene_steps[current_scene].prompt);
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
      DrawControlsStill();
      return;
   case STATE_SCENE:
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
      int key = getch();
      if (ShouldQuit())
         return;
      if (InputHandleGlobal(key))
      {
         if (!is_game_running)
            return;
         RedrawCurrentState();
         continue;
      }
      if (key == KEY_RETURN || key == KEY_Z)
         return;
      if (key == KEY_RESIZE)
         ResizeCurrentState();
   }
}

/* --- Art loading / drawing:: ----------------------------------------------*/
static bool
LoadArt(const char *path) 
{
   art_cols = 0;
   FILE *text_file = fopen(path, "r");
   if (text_file == NULL)
      return false;
   char line[ART_MAX_WIDTH * 4 + 8]; // buffer size, 4 bytes per utf-8 char.
   int row = 0;
   while (row < ArtMaxH() && fgets(line, sizeof line, text_file) != NULL)
   {
      size_t len = strlen(line);
      while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
         line[--len] = '\0';
      const char *src = line;
      mbstate_t state;
      memset(&state, 0, sizeof state);
      size_t n = mbsrtowcs(art_buffer[row], &src, ART_MAX_WIDTH, &state);
      if (n == (size_t)-1)
         n = 0;
      if ((int)n > art_cols)
         art_cols = (int)n;
      art_buffer[row][n] = L'\0';
      row++;
   }
   fclose(text_file);
   art_rows = row;
   while (row < ART_MAX_HEIGHT)
      art_buffer[row++][0] = L'\0';
   has_art_loaded = true;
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
   int x_max = 0;
   int y_max = 0;
   getmaxyx(stdscr, y_max, x_max);
   int win_h = ArtMinH() + 2 * ArtPad();
   int win_w = ArtMinW() + 2 * ArtPad();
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
   if (!art_borderless)
      box(art_window, 0, 0);
   return true;
}

static void RepaintArtProgress(int row, int col)
{
   for (int i = 0; i < row; ++i)
      mvwaddwstr(art_window, ArtPad() + i, ArtPad(), art_buffer[i]);
   if (row < ArtMinH())
   {
      for (int c = 0; c < col; ++c)
      {
         if (art_buffer[row][c] == L'\0')
            break;
         wchar_t wc[2];
         wc[0] = art_buffer[row][c];
         wc[1] = L'\0';
         mvwaddwstr(art_window, ArtPad() + row, ArtPad() + c, wc);
      }
   }
}

static void
DrawArtStill(void)
{
   if (art_window == NULL || !has_art_loaded)
      return;
   for (int i = 0; i < ArtMinH(); ++i)
      mvwaddwstr(art_window, ArtPad() + i, ArtPad(), art_buffer[i]);
   wrefresh(art_window);
}

static void
DrawArtAnimated(void)
{
   if (art_window == NULL || !has_art_loaded)
      return;
   is_art_animating = true;
   ani_col = 0;
   ani_row = 0;
   bool is_active = true;
   nodelay(stdscr, TRUE);
   werase(art_window);
   if (!art_borderless)
      box(art_window, 0, 0);
   wrefresh(art_window);
   if (ArtMinH() == 0)
   {
      is_art_animating = false;
      return;
   }
   while (is_active)
   {
      int key = getch();
      if (ShouldQuit())
         return;
      if (key != ERR)
      {
         if (InputHandleGlobal(key))
         {
            if (!is_game_running)
               break;
            werase(art_window);
            if (!art_borderless)
               box(art_window, 0, 0);
            RepaintArtProgress(ani_row, ani_col);
            wrefresh(art_window);
         }
         else if (key == KEY_RESIZE)
         {
            if (BuildArtWindow())
            {
               werase(art_window);
               if (!art_borderless)
                  box(art_window, 0, 0);
               RepaintArtProgress(ani_row, ani_col);
               wrefresh(art_window);
            }
         }
      }
      if (ani_row < ArtMinH())
      {
         if (art_buffer[ani_row][ani_col])
         {
            wchar_t wc[2];
            wc[0] = art_buffer[ani_row][ani_col];
            wc[1] = L'\0';
            mvwaddwstr(art_window, ArtPad() + ani_row, ArtPad() + ani_col, wc);
            ani_col++;
         }
         else
         {
            ani_row++;
            ani_col = 0;
            if (ani_row >= ArtMinH())
               is_active = false;
         }
         wrefresh(art_window);
         napms(art_char_delay);
      }
   }
   is_art_animating = false;
   nodelay(stdscr, FALSE);
   if (!is_game_running)
      return;
   DrawArtStill();
}

/* Cycles the flower gif frames for loops full cycles, or until z/enter
 * skips it. Reuses art_window/art_buffer, callers must have already hidden
 * the choice menu and cleared the screen. */
static void
PlayFlowerGif(int loops)
{
   art_borderless = true;
   clear();
   refresh();
   nodelay(stdscr, TRUE);
   for (int loop = 0; loop < loops && is_game_running; ++loop)
   {
      for (int f = 0; f < FLOWER_GIF_FRAME_COUNT && is_game_running; ++f)
      {
         if (!LoadArt(flower_gif_frames[f]))
            continue; // missing frame file, skip it rather than crash.
         DrawArtStill();
         for (int waited = 0; waited < 300 && is_game_running; waited += 20)
         {
            int key = getch();
            if (ShouldQuit())
               return;
            if (key != ERR)
            {
               if (InputHandleGlobal(key))
               {
                  if (!is_game_running)
                     break;
                  RedrawCurrentState();
               }
               else if (key == KEY_RETURN || key == KEY_Z)
               {
                  nodelay(stdscr, FALSE);
                  return;
               }
               else if (key == KEY_RESIZE)
               {
                  BuildArtWindow();
                  DrawArtStill();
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
PlayCutscene(const SceneData *step)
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
   current_scene = step->next_step;
}

static void
PlayChoice(const SceneData *step)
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
      return;
   DrawPrompt(step->prompt);
   DrawChoiceMarker();
   wrefresh(choice_menu_window);
   pending_step_target = -1;
   while (pending_step_target == -1 && is_game_running)
   {
      int key = getch();
      if (ShouldQuit())
         return;
      if (InputHandleGlobal(key))
      {
         if (!is_game_running)
            return;
         RedrawCurrentState();
         continue;
      }
      InputChoiceMenu(key);
   }
   if (is_game_running)
      current_scene = pending_step_target;
}

static void
PlayEnding(const SceneData *step)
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
   if (!is_game_running)
      return;
   FakeCrash(step->crash_msg);
}

static void
DrawCredits(void)
{
   int start_x = 0;
   int start_y = 0;
   LayoutLines(credits_text, credits_lines, &start_y, &start_x);
   clear();
   for (int i = 0; i < credits_lines; ++i)
      mvaddwstr(start_y + i, start_x, credits_text[i]);
   refresh();
}

static void
FakeCrash(const char *msg)
{
   unsigned addr;
   unsigned off;
   srand((unsigned)time(NULL));
   addr = 0x00007f00u + (unsigned)(rand() % 0x1000);
   off = 0x10u + (unsigned)(rand() % 0x40);
   Shutdown();
   fflush(stdout);
   fprintf(stderr,
    "\nSegmentation fault (core dumped)\n"
    "  at 0x%08x in RunScene+0x%x\n"
    "  Message: %s\n",
    addr, off, msg);
   exit(139);
}

static void
Shutdown(void)
{
   DestroyArtWindow();
   DestroyChoiceMenu();
   endwin();
}

static void
RunScene(void)
{
   while (is_game_running)
   {
      const SceneData *step = &scene_steps[current_scene];
      art_borderless = step->is_borderless;
      art_char_delay = step->char_delay_ms > 0 ? step->char_delay_ms : 1;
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
   struct sigaction sa = {0};
   sa.sa_handler = OnQuitSignal;
   sigemptyset(&sa.sa_mask);
   sa.sa_flags = 0;
   sigaction(SIGINT, &sa, NULL);
   sigaction(SIGTERM, &sa, NULL);
   sigaction(SIGHUP, &sa, NULL);
   sigaction(SIGTSTP, &sa, NULL);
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
      current_game_state = STATE_SCENE;
      current_scene = SCN_BED_CHOICE;
      RunScene();
   }
   Shutdown();
   (void)argc; // shut up compiler!
   (void)argv; // shut up compiler!
   return 0;
}
