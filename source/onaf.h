/* onaf.h -- ONAF Trilogy's own declarations: the three games, the GameMaker
 * runner's natives, and the parts of the port that share them. MIT.
 */
#ifndef ONAF_H
#define ONAF_H

#include <stdint.h>

#include "jni.h"
#include "rt_settings.h"

/* ------------------------------------------------------------- the games */
enum { ONAF_GAMES = 3 };

typedef struct OnafGame {
  int number;            /* 1, 2, 3 */
  const char *title;     /* "One Night at Flumpty's 2" */
  const char *package;   /* the manifest's: com.clickteam.onaf2 */
  const char *dir;       /* its save folder in the game folder: "onaf2" */
} OnafGame;

extern const OnafGame g_onaf_games[ONAF_GAMES];

/* The game chosen for this run (onaf_games.c), and its APK. NULL until
 * port_after_apk_find() has chosen. */
const OnafGame *onaf_game(void);
const char *onaf_game_apk(void);
/* Its save folder, as the runner is given it: "/switch/onaftrilogy_nx/onaf1/"
 * (a path under the game folder, which the path rules keep as it is). */
const char *onaf_save_dir(void);

/* ---------------------------------------------------------- the runner */
/* com.yoyogames.runner.RunnerJNILib's natives, as libyoyo.so exports them
 * (onaf_loader.c binds them). Every one takes the JNIEnv and the class
 * first. The three runner builds (7.0.0.1 each) export the same set;
 * ONAF 3's Startup has one more argument (UseDynamicAssetDelivery), which
 * the others ignore when it is passed. */
typedef struct OnafNatives {
  void (*Startup)(void *env, void *cls, void *apk, void *save_dir, void *package, jint sleep_margin,
                  jboolean dynamic_assets);
  jint (*Process)(void *env, void *cls, jint w, jint h, jfloat ax, jfloat ay, jfloat az, jint keypad,
                  jint orientation, jfloat refresh_rate);
  jint (*initGLFuncs)(void *env, void *cls, jint gl2);
  jboolean (*canFlip)(void *env, void *cls);
  void (*TouchEvent)(void *env, void *cls, jint type, jint id, jfloat x, jfloat y);
  void (*KeyEvent)(void *env, void *cls, jint type, jint keycode, jint unicode, jint source);
  void (*Pause)(void *env, void *cls, jint arg);
  void (*Resume)(void *env, void *cls, jint arg);
  jint (*CreateVersionDSMap)(void *env, void *cls, jint sdk, void *release, void *model, void *device,
                             void *manufacturer, void *abi, void *abi2, void *bootloader, void *board,
                             void *os_version, void *region, void *version_name, jboolean keyboard);
} OnafNatives;

extern OnafNatives g_rn;

int onaf_load_runner(void);       /* onaf_loader.c */
void onaf_run_constructors(void);

/* ---------------------------------------------------------- the Java side */
#define ONAF_RJNI "com/yoyogames/runner/RunnerJNILib"
void onaf_java_init(void);        /* onaf_java.c */
void *onaf_rjni_class(void);      /* RunnerJNILib's class object: the natives' jclass */
int onaf_exit_asked(void);        /* RunnerJNILib.ExitApplication was called */

/* ---------------------------------------------------------- assets */
/* The APK's assets/ (onaf_assets.c): AAssetManager over the chosen game's
 * APK, for ONAF 3's runner (Play Asset Delivery: game.droid through the
 * AssetManager). */
void onaf_assets_init(const char *apk);
JObj *onaf_asset_manager(void);   /* the android.content.res.AssetManager object */
int onaf_asset_exists(const char *name);
/* The whole asset in a direct java.nio.ByteBuffer (what LoadDynamicAsset
 * returns), or NULL. */
JObj *onaf_asset_buffer(const char *name);

/* ---------------------------------------------------------- the game loop */
void onaf_game_run(void);         /* onaf_run.c */
/* The window's EGL context (made once: the picker's, then the game's), its
 * size, and a present. */
void onaf_egl_up(void);
void onaf_window(int *w, int *h);
void onaf_present(void);

/* ---------------------------------------------------------- the picker */
/* The covers (onaf_picker.c): the index of the game chosen, of those whose
 * have[] is set. */
int onaf_picker_run(const int have[ONAF_GAMES]);

#endif /* ONAF_H */
