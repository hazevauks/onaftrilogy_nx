/* onaf_java.c -- the Java side of the GameMaker runner, as libyoyo.so sees it.
 *
 * The games' Java (RunnerActivity, DemoGLSurfaceView, DemoRenderer) does not
 * run here: onaf_run.c does what the renderer did. What the runner calls
 * back is com.yoyogames.runner.RunnerJNILib's static methods (by
 * GetStaticMethodID); the ones answered below are those whose default (0,
 * null, nothing) would be wrong. Anything else it calls is logged once as
 * unhandled by jni_core.c, and gets the default -- that log is the to-do
 * list. The Java code each handler stands for is ONAF 3's
 * (com.Clickteam.ONAF3, runner 7.0.0.1); ONAF 1 and 2 have the same
 * RunnerJNILib but for the three dynamic-asset methods. MIT.
 */
#include <stdio.h>
#include <string.h>

#include "dcr_manifest.h"
#include "onaf.h"
#include "util.h"

#define S "Ljava/lang/String;"
#define H(fn) static jvalue fn(JObj *self, const jvalue *a, const JMethod *m)

static JObj *g_activity;
static void *g_rjni;
static volatile int g_exit;

void *onaf_rjni_class(void) { return g_rjni; }
int onaf_exit_asked(void) { return g_exit; }

static const char *package(void) {
  return dcr_manifest_loaded() && dcr_manifest_package()[0] ? dcr_manifest_package() : onaf_game()->package;
}

/* ------------------------------------------------------------ RunnerJNILib */
/* DemoGLSurfaceView picks DemoRendererGL2 when the device has GLES 2. */
H(h_UsingGL2) { return jv_i(1); }

/* OsGetInfo: Build.* and System properties into a ds_map, made by the
 * runner's own CreateVersionDSMap (os_get_info()). A Switch, said as an
 * Android 9 device. */
H(h_OsGetInfo) {
  if (!g_rn.CreateVersionDSMap)
    return jv_i(-1);
  JObj *s[11] = {
      jni_str("9"),           jni_str("Switch"),  jni_str("nx"),    jni_str("Nintendo"),
      jni_str("armeabi-v7a"), jni_str("armeabi"), jni_str("nx"),    jni_str("nx"),
      jni_str("4.4.0"),       jni_str(""),        jni_str(dcr_manifest_loaded() ? dcr_manifest_version_name() : ""),
  };
  jint id = g_rn.CreateVersionDSMap(g_jni_env, g_rjni, 28, s[0], s[1], s[2], s[3], s[4], s[5], s[6], s[7],
                                    s[8], s[9], s[10], 0);
  for (int i = 0; i < 11; i++)
    jni_release(s[i]);
  return jv_i(id);
}

/* Settings.Secure ANDROID_ID: a fixed id (the games use it for nothing). */
H(h_GetUDID) { return jv_l(jni_str("0123456789abcdef")); }

H(h_GetApplicationContext) { return jv_l(jni_retain(g_activity)); }

/* ONAF 3 (UseDynamicAssetDelivery): the runner reads game.droid and the
 * music through the AssetManager (onaf_assets.c). */
H(h_GetAssetManager) { return jv_l(jni_retain(onaf_asset_manager())); }
H(h_DynamicAssetExists) { return jv_i(onaf_asset_exists(jni_utf(a[0].l))); }
H(h_LoadDynamicAsset) { return jv_l(onaf_asset_buffer(jni_utf(a[0].l))); }

/* show_message(): a dialog on Android; here the log. */
H(h_ShowMessage) {
  debugPrintf("[game] show_message: %s\n", jni_utf(a[0].l));
  return jv_none();
}

/* game_end(): RunnerActivity.finish() and System.exit. */
H(h_ExitApplication) {
  debugPrintf("[game] RunnerJNILib.ExitApplication\n");
  g_exit = 1;
  return jv_none();
}

H(h_OpenURL) {
  debugPrintf("[game] url_open(%s): not on the Switch\n", jni_utf(a[0].l));
  return jv_none();
}

/* ------------------------------------------------------------ Context */
H(h_getPackageName) { return jv_l(jni_str(package())); }

const JMethodDef jni_method_defs[] = {
    {ONAF_RJNI, "UsingGL2", "()I", h_UsingGL2},
    {ONAF_RJNI, "GetDefaultFrameBuffer", "()I", jni_h_zero},
    {ONAF_RJNI, "HasVsyncHandler", "()I", jni_h_zero},
    {ONAF_RJNI, "OsGetInfo", "()I", h_OsGetInfo},
    {ONAF_RJNI, "GetUDID", "()" S, h_GetUDID},
    {ONAF_RJNI, "GetApplicationContext", "()Landroid/content/Context;", h_GetApplicationContext},
    {ONAF_RJNI, "GetAssetManager", "()Ljava/lang/Object;", h_GetAssetManager},
    {ONAF_RJNI, "DynamicAssetExists", "(" S ")I", h_DynamicAssetExists},
    {ONAF_RJNI, "LoadDynamicAsset", "(" S ")Ljava/lang/Object;", h_LoadDynamicAsset},
    {ONAF_RJNI, "ShowMessage", "(" S ")V", h_ShowMessage},
    {ONAF_RJNI, "ExitApplication", "()V", h_ExitApplication},
    {ONAF_RJNI, "OpenURL", "(" S ")V", h_OpenURL},
    {ONAF_RJNI, "isNetworkConnected", "()Z", jni_h_false},
    {ONAF_RJNI, "CheckPermission", "(" S ")I", jni_h_zero}, /* PERMISSION_GRANTED */
    {ONAF_RJNI, "SetThreadPriority", "(I)V", jni_h_void},
    {ONAF_RJNI, "powersaveEnable", "(Z)V", jni_h_void},
    {ONAF_RJNI, "GamepadsCount", "()I", jni_h_zero},
    {ONAF_RJNI, "GamepadConnected", "(I)Z", jni_h_false},
    {ONAF_RJNI, "VirtualKeyboardGetStatus", "()Z", jni_h_false},
    {ONAF_RJNI, "AchievementLoginStatus", "()I", jni_h_zero},
    {"android/content/Context", "getPackageName", "()" S, h_getPackageName},
    {NULL, NULL, NULL, NULL},
};

/* RunnerJNILib.ms_context: the activity (RunnerJNILib.Init(Context)). */
static jvalue f_ms_context(JObj *self, const JField *f) {
  (void)self, (void)f;
  return jv_l(jni_retain(g_activity));
}

/* android.os.Build: the runner reads MANUFACTURER after "Entering main loop"
 * and strupr()s it (a null crashed it, hardware 2026-11-01) to compare it
 * with "AMAZON". The same device as OsGetInfo's. */
#define BUILD "android/os/Build"
#define BUILD_VERSION "android/os/Build$VERSION"

const JFieldDef jni_field_defs[] = {
    {ONAF_RJNI, "ms_context", f_ms_context, 0, NULL},
    {BUILD, "MANUFACTURER", NULL, 0, "Nintendo"},
    {BUILD, "BRAND", NULL, 0, "Nintendo"},
    {BUILD, "MODEL", NULL, 0, "Switch"},
    {BUILD, "DEVICE", NULL, 0, "nx"},
    {BUILD, "PRODUCT", NULL, 0, "nx"},
    {BUILD, "BOARD", NULL, 0, "nx"},
    {BUILD, "HARDWARE", NULL, 0, "nx"},
    {BUILD, "CPU_ABI", NULL, 0, "armeabi-v7a"},
    {BUILD, "CPU_ABI2", NULL, 0, "armeabi"},
    {BUILD_VERSION, "SDK_INT", NULL, 28, NULL},
    {BUILD_VERSION, "RELEASE", NULL, 0, "9"},
    {NULL, NULL, NULL, 0, NULL},
};

const char *const jni_class_supers[][2] = {
    {"android/app/Activity", "android/view/ContextThemeWrapper"},
    {"android/view/ContextThemeWrapper", "android/content/ContextWrapper"},
    {"android/content/ContextWrapper", "android/content/Context"},
    {"java/nio/DirectByteBuffer", "java/nio/ByteBuffer"},
    {NULL, NULL},
};

/* The games' own dex has no optional classes the runner probes for. */
const char *const jni_missing_classes[] = {
    NULL,
};

void onaf_java_init(void) {
  jni_init();
  g_activity = jni_singleton("android/app/Activity");
  g_rjni = jni_class(ONAF_RJNI)->obj;
  debugPrintf("[java] activity %p, RunnerJNILib %p; package %s\n", (void *)g_activity, g_rjni, package());
}
