/* onaf_picker.c -- the game picker: the three covers side by side, before
 * any runner is loaded (each game then has the whole memory to itself).
 *
 * Drawn with GLES 2 on the EGL context the game will use too (onaf_run.c's,
 * made here first). The games whose APK is in the folder are in colour; the
 * others dark, and passed over. D-pad / stick left and right choose, A
 * starts; a tap on a cover starts that game. The last game started is the
 * one chosen next time (<root>/picker.txt). It also draws the setup's
 * progress bar once it holds the screen (port_setup_progress_draw). MIT.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <switch.h>

#include "dcr_setup.h"
#include "gl_layer.h"
#include "onaf.h"
#include "rt_applet.h"
#include "util.h"

extern const uint8_t onaf_art1[], onaf_art2[], onaf_art3[];
#define ART_W 320
#define ART_H 480

/* GLES 2, from the GL layer */
#define GL_FNS(X)                                                                                  \
  X(void, glViewport, (int, int, int, int))                                                        \
  X(void, glClearColor, (float, float, float, float))                                              \
  X(void, glClear, (unsigned))                                                                     \
  X(void, glEnable, (unsigned))                                                                    \
  X(void, glDisable, (unsigned))                                                                   \
  X(void, glScissor, (int, int, int, int))                                                         \
  X(unsigned, glCreateShader, (unsigned))                                                          \
  X(void, glShaderSource, (unsigned, int, const char *const *, const int *))                       \
  X(void, glCompileShader, (unsigned))                                                             \
  X(unsigned, glCreateProgram, (void))                                                             \
  X(void, glAttachShader, (unsigned, unsigned))                                                    \
  X(void, glBindAttribLocation, (unsigned, unsigned, const char *))                                \
  X(void, glLinkProgram, (unsigned))                                                               \
  X(void, glUseProgram, (unsigned))                                                                \
  X(int, glGetUniformLocation, (unsigned, const char *))                                           \
  X(void, glUniform4f, (int, float, float, float, float))                                          \
  X(void, glUniform1f, (int, float))                                                               \
  X(void, glUniform1i, (int, int))                                                                 \
  X(void, glGenTextures, (int, unsigned *))                                                        \
  X(void, glDeleteTextures, (int, const unsigned *))                                               \
  X(void, glBindTexture, (unsigned, unsigned))                                                     \
  X(void, glActiveTexture, (unsigned))                                                             \
  X(void, glTexImage2D, (unsigned, int, int, int, int, int, unsigned, unsigned, const void *))     \
  X(void, glTexParameteri, (unsigned, unsigned, int))                                              \
  X(void, glVertexAttribPointer, (unsigned, int, unsigned, unsigned char, int, const void *))      \
  X(void, glEnableVertexAttribArray, (unsigned))                                                   \
  X(void, glDisableVertexAttribArray, (unsigned))                                                  \
  X(void, glDrawArrays, (unsigned, int, int))                                                      \
  X(void, glDeleteProgram, (unsigned))                                                             \
  X(void, glDeleteShader, (unsigned))
#define X(r, n, a) static r(*n) a;
GL_FNS(X)
#undef X

static int gl_load(void) {
  int ok = 1;
#define X(r, n, a)                                                                                 \
  n = (r(*) a)dcr_gl_lookup(#n);                                                                   \
  ok &= n != NULL;
  GL_FNS(X)
#undef X
  return ok;
}

static int g_w, g_h;

/* ------------------------------------------------------- the progress bar */
/* The setup (dcr_setup.c) unpacks the chosen game's libraries after the
 * picker took the screen from the boot console: the bar, in GL. */
void port_setup_progress_draw(const char *what, int permille) {
  (void)what;
  if (!glScissor) {
    log_console_progress(what, permille);
    log_console_update();
    return;
  }
  const int bw = g_w * 6 / 10, bh = g_h / 40, x = (g_w - bw) / 2, y = g_h / 4;
  glDisable(0x0C11 /* GL_SCISSOR_TEST */);
  glClearColor(0.04f, 0.02f, 0.06f, 1.0f);
  glClear(0x4000);
  glEnable(0x0C11);
  glScissor(x, y, bw, bh);
  glClearColor(0.25f, 0.22f, 0.3f, 1.0f);
  glClear(0x4000);
  glScissor(x, y, bw * (permille < 0 ? 0 : permille > 1000 ? 1000 : permille) / 1000, bh);
  glClearColor(0.75f, 0.68f, 0.95f, 1.0f);
  glClear(0x4000);
  glDisable(0x0C11);
  onaf_present();
}

/* ------------------------------------------------------------ the picker */
static const char *const k_vs =
    "attribute vec2 p;\n"
    "varying vec2 t;\n"
    "uniform vec4 r;\n"
    "void main() { t = vec2(p.x, 1.0 - p.y); gl_Position = vec4(r.xy + p * r.zw, 0.0, 1.0); }\n";
static const char *const k_fs =
    "precision mediump float;\n"
    "varying vec2 t;\n"
    "uniform sampler2D s;\n"
    "uniform float k;\n"
    "void main() { gl_FragColor = vec4(texture2D(s, t).rgb * k, 1.0); }\n";

static unsigned shader(unsigned type, const char *src) {
  unsigned s = glCreateShader(type);
  glShaderSource(s, 1, &src, NULL);
  glCompileShader(s);
  return s;
}

typedef struct {
  float x, y, w, h; /* pixels, from the top left */
} Rect;

static Rect cover_rect(int i, int sel, float pulse) {
  const float H = (float)g_h * 0.70f, W = H * ART_W / ART_H, gap = (float)g_w * 0.05f;
  const float x0 = ((float)g_w - (3 * W + 2 * gap)) / 2;
  const float sc = i == sel ? 1.0f + 0.03f * pulse : 0.9f;
  const float cx = x0 + (float)i * (W + gap) + W / 2, cy = (float)g_h * 0.47f;
  return (Rect){cx - W * sc / 2, cy - H * sc / 2, W * sc, H * sc};
}

static void load_last(int *sel) {
  char p[300];
  rt_root_path(p, sizeof p, "picker.txt");
  FILE *f = fopen(p, "r");
  int n = 0;
  if (f) {
    if (fscanf(f, "%d", &n) == 1 && n >= 1 && n <= ONAF_GAMES)
      *sel = n - 1;
    fclose(f);
  }
}

static void save_last(int sel) {
  char p[300];
  rt_root_path(p, sizeof p, "picker.txt");
  FILE *f = fopen(p, "w");
  if (f) {
    fprintf(f, "%d\n", sel + 1);
    fclose(f);
  }
}

int onaf_picker_run(const int have[ONAF_GAMES]) {
  onaf_egl_up();
  onaf_window(&g_w, &g_h);
  if (!gl_load()) {
    debugPrintf("[picker] GL functions missing: the first game found starts\n");
    for (int i = 0; i < ONAF_GAMES; i++)
      if (have[i])
        return i;
  }
  int sel = -1;
  for (int i = 0; i < ONAF_GAMES && sel < 0; i++)
    if (have[i])
      sel = i;
  int last = sel;
  load_last(&last);
  if (have[last])
    sel = last;

  unsigned vs = shader(0x8B31 /* VERTEX */, k_vs), fs = shader(0x8B30 /* FRAGMENT */, k_fs);
  unsigned prog = glCreateProgram();
  glAttachShader(prog, vs);
  glAttachShader(prog, fs);
  glBindAttribLocation(prog, 0, "p");
  glLinkProgram(prog);
  glUseProgram(prog);
  const int u_r = glGetUniformLocation(prog, "r"), u_k = glGetUniformLocation(prog, "k");
  glUniform1i(glGetUniformLocation(prog, "s"), 0);

  const uint8_t *art[ONAF_GAMES] = {onaf_art1, onaf_art2, onaf_art3};
  unsigned tex[ONAF_GAMES];
  glGenTextures(ONAF_GAMES, tex);
  glActiveTexture(0x84C0 /* TEXTURE0 */);
  for (int i = 0; i < ONAF_GAMES; i++) {
    glBindTexture(0x0DE1, tex[i]);
    glTexImage2D(0x0DE1, 0, 0x1908 /* RGBA */, ART_W, ART_H, 0, 0x1908, 0x1401 /* UNSIGNED_BYTE */, art[i]);
    glTexParameteri(0x0DE1, 0x2801 /* MIN_FILTER */, 0x2601 /* LINEAR */);
    glTexParameteri(0x0DE1, 0x2800 /* MAG_FILTER */, 0x2601);
    glTexParameteri(0x0DE1, 0x2802 /* WRAP_S */, 0x812F /* CLAMP_TO_EDGE */);
    glTexParameteri(0x0DE1, 0x2803 /* WRAP_T */, 0x812F);
  }
  static const float quad[] = {0, 0, 1, 0, 0, 1, 1, 1};
  glVertexAttribPointer(0, 2, 0x1406 /* FLOAT */, 0, 0, quad);
  glEnableVertexAttribArray(0);

  PadState pad;
  padConfigureInput(1, HidNpadStyleSet_NpadStandard);
  padInitializeDefault(&pad);
  hidInitializeTouchScreen();
  int touching = 1; /* a finger already down when the picker opens does not count */
  const u64 t0 = armGetSystemTick();
  int chosen = -1;
  debugPrintf("[picker] games: %d %d %d, chosen %d\n", have[0], have[1], have[2], sel + 1);

  while (chosen < 0) {
    if (!appletMainLoop() || rt_exit_requested()) {
      debugPrintf("[picker] closed from the system\n");
      log_flush_ring();
      exit(0);
    }
    rt_applet_poll();
    padUpdate(&pad);
    const u64 down = padGetButtonsDown(&pad);
    int step = 0;
    if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft | HidNpadButton_L | HidNpadButton_ZL))
      step = -1;
    if (down & (HidNpadButton_Right | HidNpadButton_StickLRight | HidNpadButton_R | HidNpadButton_ZR))
      step = 1;
    for (int k = 0, s = sel; step && k < ONAF_GAMES; k++) {
      s = (s + step + ONAF_GAMES) % ONAF_GAMES;
      if (have[s]) {
        sel = s;
        break;
      }
    }
    if (down & HidNpadButton_A)
      chosen = sel;

    const float pulse = sinf((float)armTicksToNs(armGetSystemTick() - t0) / 1e9f * 3.14159f);
    HidTouchScreenState ts = {0};
    if (hidGetTouchScreenStates(&ts, 1) && ts.count > 0) {
      if (!touching) {
        const float x = (float)ts.touches[0].x * (float)g_w / 1280.0f, y = (float)ts.touches[0].y * (float)g_h / 720.0f;
        for (int i = 0; i < ONAF_GAMES; i++) {
          Rect r = cover_rect(i, sel, pulse);
          if (have[i] && x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
            chosen = sel = i;
        }
      }
      touching = 1;
    } else {
      touching = 0;
    }

    glViewport(0, 0, g_w, g_h);
    glClearColor(0.04f, 0.02f, 0.06f, 1.0f);
    glClear(0x4000);
    for (int i = 0; i < ONAF_GAMES; i++) {
      Rect r = cover_rect(i, sel, pulse);
      glBindTexture(0x0DE1, tex[i]);
      glUniform4f(u_r, 2 * r.x / (float)g_w - 1, 1 - 2 * (r.y + r.h) / (float)g_h, 2 * r.w / (float)g_w,
                  2 * r.h / (float)g_h);
      glUniform1f(u_k, !have[i] ? 0.12f : i == sel ? 1.0f : 0.45f);
      glDrawArrays(0x0005 /* TRIANGLE_STRIP */, 0, 4);
    }
    onaf_present();
  }

  /* the game's GL state starts clean */
  glDisableVertexAttribArray(0);
  glBindTexture(0x0DE1, 0);
  glDeleteTextures(ONAF_GAMES, tex);
  glUseProgram(0);
  glDeleteProgram(prog);
  glDeleteShader(vs);
  glDeleteShader(fs);
  save_last(chosen);
  debugPrintf("[picker] starting game %d\n", chosen + 1);
  port_setup_progress_draw(NULL, 0);
  return chosen;
}
