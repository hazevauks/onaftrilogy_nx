/* onaf_main.c -- ONAF Trilogy's part of the boot: the runtime's main()
 * (runtime/source/main.c) does the rest -- the log, config.ini, the NRO
 * self-update, the APKs found by what they hold -- and calls these, after
 * onaf_games.c has chosen the game.
 *
 * The first launch of a game (runtime/source/dcr_setup.c, from the plan
 * below): libc++_shared.so and libyoyo.so out of lib/armeabi-v7a/, and
 * liboboe.so where the game has it (ONAF 3), then classes.txt (the Java
 * classes the APK defines, which jni_core.c answers FindClass with). The
 * three games' libraries have the same names: they are unpacked again when
 * another game is chosen (the .setup stamps hold each file's CRC). game.droid
 * stays in the APK: the runner reads it from there. The bar, in permille:
 *     0- 200  (the APK found and checked: the runtime's main())
 *   200- 800  the libraries unpacked (by bytes written)
 *   800- 850  liboboe.so (ONAF 3)
 *   850- 950  the Java class list
 *        1000 the game starts
 * MIT.
 */
#include <stdio.h>
#include <string.h>

#include "dcr_path.h"
#include "dcr_setup.h"
#include "error.h"
#include "onaf.h"
#include "rt_boot.h"
#include "util.h"

static const char *const k_libs[] = {"libc++_shared.so", "libyoyo.so"};

/* liboboe.so is ONAF 3's only: unpacked when the APK has it, deleted when it
 * does not (a game chosen before may have left one, which the loader would
 * otherwise load). */
static void step_oboe(RtSetupCtx *ctx) {
  char dst[512];
  rt_root_path(dst, sizeof dst, "liboboe.so");
  const int idx = mz_zip_reader_locate_file(ctx->apk, PORT_ABI_DIR "liboboe.so", NULL, 0);
  if (idx < 0) {
    if (rt_file_size(dst) >= 0) {
      remove(dst);
      debugPrintf("[setup] liboboe.so removed (this game has none)\n");
    }
    return;
  }
  mz_zip_archive_file_stat st;
  if (!mz_zip_reader_file_stat(ctx->apk, (mz_uint)idx, &st))
    return;
  unsigned long crc, size;
  if (rt_setup_stamp_get("liboboe.so", &crc, &size) && crc == st.m_crc32 && size == st.m_uncomp_size &&
      rt_file_size(dst) == (long)st.m_uncomp_size)
    return;
  if (rt_setup_extract_entry(ctx->apk, idx, dst, "Unpacking the game's sound library", ctx->p0, ctx->p1) != 0)
    fatal_error("Could not unpack liboboe.so from %s (see debug.log).", ctx->apk_path);
  rt_setup_stamp_set("liboboe.so", st.m_crc32, (unsigned long)st.m_uncomp_size);
}

static const RtSetupStep k_steps[] = {
    {"liboboe.so", RT_STEP_WITH_ZIP, 800, 850, step_oboe},
};

const RtSetupPlan port_setup_plan = {
    .libs = k_libs,
    .nlibs = 2,
    .libs_what = "Unpacking the game's engine",
    .apk_requirement = "This port needs One Night at Flumpty's 1, 2 or 3 for 32-bit ARM\n"
                       "(armeabi-v7a): use the APK of your own copy.",
    .libs_p0 = 200,
    .libs_p1 = 800,
    .classes_p0 = 850,
    .classes_p1 = 950,
    .steps = k_steps,
    .nsteps = 1,
};

/* From the APK to the runner's first code: the libraries (again when the
 * APK changed), then loaded, relocated, resolved against the shims and each
 * other, and mapped as code. */
int port_load(const char *apk) {
  dcr_setup_from_apk(apk);
  onaf_assets_init(apk);
  if (onaf_load_runner() != 0)
    fatal_error("Could not load %s's engine from %s.\n\n"
                "It is unpacked from the APK (lib/armeabi-v7a/) on launch: delete\n"
                "libyoyo.so and .setup there to unpack it again. See debug.log.",
                onaf_game()->title, dcr_game_root());
  return 0;
}

/* System.loadLibrary("yoyo") (RunnerJNILib's static initialiser): the
 * libraries' constructors; then the activity and its renderer. */
void port_run(void) {
  onaf_run_constructors();
  onaf_game_run();
}
