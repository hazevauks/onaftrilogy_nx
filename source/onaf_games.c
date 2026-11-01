/* onaf_games.c -- the three games, and which one this run plays.
 *
 * The runtime's main() finds the APKs in the game folder by the role table
 * (PORT_APK_ROLES in port_config.h: one role per game, told apart by the
 * package in the manifest, each optional). Role 0 would become the APK it
 * goes on with; here the choice is made first (port_after_apk_find) and the
 * chosen game's APK is put in its place, so the manifest check, the setup
 * (its libraries) and the APK cache all follow the chosen game.
 *
 * The choice: the picker (onaf_picker.c), or config.ini's [games] start
 * when it names a game whose APK is here. MIT.
 */
#include <stdio.h>
#include <string.h>

#include "dcr_config.h"
#include "dcr_path.h"
#include "error.h"
#include "onaf.h"
#include "rt_boot.h"
#include "util.h"

const OnafGame g_onaf_games[ONAF_GAMES] = {
    {1, "One Night at Flumpty's", "com.clickteam.onaf1", "onaf1"},
    {2, "One Night at Flumpty's 2", "com.clickteam.onaf2", "onaf2"},
    {3, "One Night at Flumpty's 3", "com.Clickteam.ONAF3", "onaf3"},
};

static const OnafGame *g_game;
static char g_apk[RT_APK_PATH_MAX];
static char g_save[300];

const OnafGame *onaf_game(void) { return g_game; }
const char *onaf_game_apk(void) { return g_apk; }
const char *onaf_save_dir(void) { return g_save; }

const char *port_apk_help(void) {
  return "Copy the APK of your own copy of One Night at Flumpty's 1, 2 or 3\n"
         "(armeabi-v7a) into /switch/" PORT_NAME ". Any file names ending in .apk\n"
         "work: each game is told apart by what is in its APK.";
}

/* After the search: the game this run plays, its APK in role 0's place. */
int port_after_apk_find(void) {
  int found = 0;
  for (int i = 0; i < ONAF_GAMES; i++) {
    const char *p = dcr_apk_role_path(i);
    debugPrintf("[games] %s: %s\n", g_onaf_games[i].title, p[0] ? p : "no APK");
    found += p[0] != 0;
  }
  if (!found)
    fatal_error("No APK of One Night at Flumpty's 1, 2 or 3 in %s\n(found: %s).\n\n%s", dcr_game_root(),
                dcr_apk_summary(), port_apk_help());

  int pick = -1, have[ONAF_GAMES];
  for (int i = 0; i < ONAF_GAMES; i++)
    have[i] = dcr_apk_role_path(i)[0] != 0;
  const int want = dcr_config()->game;
  if (want >= 1 && want <= ONAF_GAMES) {
    if (have[want - 1])
      pick = want - 1;
    else
      debugPrintf("[games] config.ini asks for game %d, whose APK is not here: the picker instead\n", want);
  }
  if (pick < 0)
    pick = onaf_picker_run(have);

  g_game = &g_onaf_games[pick];
  snprintf(g_apk, sizeof g_apk, "%s", dcr_apk_role_path(pick));
  dcr_set_apk_path(g_apk);
  /* the runner's save folder: under the game folder, by the path rules' "<root>/..." */
  const char *root = dcr_game_root();
  if (!strncmp(root, "sdmc:", 5))
    root += 5;
  snprintf(g_save, sizeof g_save, "%s/%s/", root, g_game->dir);
  debugPrintf("[games] playing %s (%s), saves in %s\n", g_game->title, g_apk, g_save);
  return 0;
}
