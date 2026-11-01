/* port_config.h -- ONAF Trilogy's settings for the android32 runtime.
 *
 * Macros only: the runtime's C files, its assembly and the launcher all read
 * this (runtime/source/rt_settings.h). What each setting does is next to its
 * default in the runtime; runtime/docs/ lists them all. Three games share one
 * program: what is per game (package, APK, save folder) is chosen at run
 * time (onaf_games.c), not here. MIT.
 */
#ifndef PORT_CONFIG_H
#define PORT_CONFIG_H

/* ------------------------------------------------------------------ the games */
#define PORT_TITLE    "ONAF Trilogy"
#define PORT_NAME     "onaftrilogy_nx"
/* the first game's: the runtime wants one package; each game's own is in
 * onaf_games.c's table */
#define PORT_PACKAGE  "com.clickteam.onaf1"
#define PORT_BANNER   "onaftrilogy_nx: One Night at Flumpty's 1-3 (GameMaker runner 7.0.0.1, armeabi-v7a)"

#define PORT_APK_DESC "One Night at Flumpty's 1, 2 or 3 (com.clickteam.onaf1, com.clickteam.onaf2, com.Clickteam.ONAF3; armeabi-v7a)"
/* The APKs, by what is in them (any file names): one role per game, in the
 * order of onaf_games.c's table, each optional (the games found are the
 * games offered). All three hold the same runner, so the manifest's package
 * tells them apart (the launcher, which reads no manifest, sees every one
 * as the first). */
#define ONAF_RUNNER_LIB (const char *const[]){"lib/armeabi-v7a/libyoyo.so", NULL}
#define PORT_APK_ROLES                                                                              \
  {.what = "One Night at Flumpty's", .need = ONAF_RUNNER_LIB, .package = "com.clickteam.onaf1",     \
   .flags = RT_APK_OPTIONAL},                                                                       \
  {.what = "One Night at Flumpty's 2", .need = ONAF_RUNNER_LIB, .package = "com.clickteam.onaf2",   \
   .flags = RT_APK_OPTIONAL},                                                                       \
  {.what = "One Night at Flumpty's 3", .need = ONAF_RUNNER_LIB, .package = "com.Clickteam.ONAF3",   \
   .flags = RT_APK_OPTIONAL}

#define PORT_LAUNCHER_BYLINE "by hazevauks (the Switch port); the games by Jonochrome"
#define PORT_LAUNCHER_START_NOTE "(the first start unpacks the games' libraries from the APKs)"

/* ------------------------------------------------------------------ sound */
/* The runner's sound is OpenAL over OpenSL ES (ONAF 3's through Oboe, which
 * takes OpenSL ES when there is no AAudio): opensles.c on audout. */
#define RT_OPENSLES 1

#endif
