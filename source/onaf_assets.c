/* onaf_assets.c -- the APK's assets/ as Android's AssetManager shows them:
 * the NDK's AAssetManager / AAsset (b_* shims, bound by the import table) and
 * the Java side's AssetManager.open, for RunnerJNILib's dynamic-asset methods.
 *
 * ONAF 3 is built with GameMaker's dynamic asset delivery (its manifest's
 * YYDynamicAssetDelivery = Yes): its runner does not read game.droid out of
 * the APK with its own zip code, as ONAF 1 and 2's do, but through
 * AAssetManager_fromJava(RunnerJNILib.GetAssetManager()). The games' APKs
 * hold the files stored (game.droid is 142 MB): an open asset reads them
 * straight from the APK at their offset. A compressed one is inflated into
 * memory when opened.
 *
 * Where the files are: an asset "x" is assets/x in the APK. The ONAF 3 APKs
 * made from Google Play's split install have the asset pack's files one
 * level down, under assets/assets/ (the pack's own assets/ folder), so that
 * is looked in too. The entries are listed once, at start-up; then any
 * thread may open its own assets. MIT.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#endif
#include <miniz/miniz.h>

#include "onaf.h"
#include "rt_apkfind.h"
#include "util.h"

typedef struct {
  RtZipEntry *v;
  int n, cap;
} Entries;

static Entries g_entries;
static char g_apk[RT_APK_PATH_MAX];
static int g_mgr; /* what AAssetManager_fromJava hands out: one manager, one APK */

static int collect(const RtZipEntry *e, void *ctx) {
  Entries *es = ctx;
  if (strncmp(e->name, "assets/", 7) || e->name_len >= sizeof e->name)
    return 0;
  if (es->n == es->cap) {
    int cap = es->cap ? es->cap * 2 : 32;
    RtZipEntry *v = realloc(es->v, (size_t)cap * sizeof *v);
    if (!v)
      return 1;
    es->v = v;
    es->cap = cap;
  }
  es->v[es->n++] = *e;
  return 0;
}

void onaf_assets_init(const char *apk) {
  snprintf(g_apk, sizeof g_apk, "%s", apk);
  free(g_entries.v);
  memset(&g_entries, 0, sizeof g_entries);
  if (rt_zip_walk_path(apk, collect, &g_entries) != 0)
    debugPrintf("[assets] %s: not a zip?\n", apk);
  int pack = 0;
  for (int i = 0; i < g_entries.n; i++)
    pack += !strncmp(g_entries.v[i].name, "assets/assets/", 14);
  debugPrintf("[assets] %d files under assets/%s\n", g_entries.n,
              pack ? " (an asset pack's, under assets/assets/)" : "");
}

static const RtZipEntry *find(const char *name) {
  if (!name)
    return NULL;
  while (*name == '/')
    name++;
  if (!strncmp(name, "./", 2))
    name += 2;
  static const char *const prefixes[] = {"assets/", "assets/assets/"};
  char want[600];
  for (int p = 0; p < 2; p++) {
    snprintf(want, sizeof want, "%s%s", prefixes[p], name);
    for (int i = 0; i < g_entries.n; i++)
      if (!strcmp(g_entries.v[i].name, want))
        return &g_entries.v[i];
  }
  return NULL;
}

/* ------------------------------------------------------------- assets */
typedef struct {
  FILE *f;        /* stored: the APK, read at data + pos */
  uint64_t data;
  uint8_t *mem;   /* compressed: the inflated file */
  uint32_t size, pos;
} OnafAsset;

static OnafAsset *asset_open(const char *name) {
  const RtZipEntry *e = find(name);
  if (!e || (e->method != 0 && e->method != 8))
    return NULL;
  FILE *f = fopen(g_apk, "rb");
  if (!f)
    return NULL;
  uint64_t data = rt_zip_data_offset(f, 0, e);
  if (!data) {
    fclose(f);
    return NULL;
  }
  OnafAsset *a = calloc(1, sizeof *a);
  if (!a) {
    fclose(f);
    return NULL;
  }
  a->size = e->size;
  if (e->method == 0) {
    a->f = f;
    a->data = data;
    return a;
  }
  /* deflated: inflated whole, now */
  uint8_t *src = malloc(e->comp_size ? e->comp_size : 1);
  size_t out_len = 0;
  void *out = NULL;
  if (src && fseek(f, (long)data, SEEK_SET) == 0 && fread(src, 1, e->comp_size, f) == e->comp_size)
    out = tinfl_decompress_mem_to_heap(src, e->comp_size, &out_len, 0);
  free(src);
  fclose(f);
  if (!out || out_len != e->size) {
    debugPrintf("[assets] %s: could not inflate it\n", e->name);
    mz_free(out);
    free(a);
    return NULL;
  }
  a->mem = out;
  return a;
}

static void asset_close(OnafAsset *a) {
  if (!a)
    return;
  if (a->f)
    fclose(a->f);
  mz_free(a->mem);
  free(a);
}

static int asset_read(OnafAsset *a, void *buf, size_t count) {
  if (!a)
    return -1;
  if (a->pos >= a->size || !count)
    return 0;
  if (count > a->size - a->pos)
    count = a->size - a->pos;
  if (a->mem) {
    memcpy(buf, a->mem + a->pos, count);
  } else {
    if (fseek(a->f, (long)(a->data + a->pos), SEEK_SET) != 0)
      return -1;
    count = fread(buf, 1, count, a->f);
  }
  a->pos += (uint32_t)count;
  return (int)count;
}

/* ------------------------------------------------- the NDK (b_* shims) */
void *b_AAssetManager_fromJava(void *env, void *obj) {
  (void)env, (void)obj;
  return &g_mgr;
}

void *b_AAssetManager_open(void *mgr, const char *name, int mode) {
  (void)mgr, (void)mode;
  OnafAsset *a = asset_open(name);
  debugPrintf("[assets] AAssetManager_open(%s) -> %s%s\n", name ? name : "(null)", a ? "found" : "not found",
              a ? (a->mem ? ", inflated" : ", stored") : "");
  return a;
}

void b_AAsset_close(void *a) { asset_close(a); }

int32_t b_AAsset_getLength(void *a) { return a ? (int32_t)((OnafAsset *)a)->size : -1; }

int b_AAsset_read(void *a, void *buf, size_t count) { return asset_read(a, buf, count); }

int32_t b_AAsset_seek(void *p, int32_t off, int whence) {
  OnafAsset *a = p;
  if (!a)
    return -1;
  int64_t to = whence == SEEK_SET ? off : whence == SEEK_CUR ? (int64_t)a->pos + off
             : whence == SEEK_END ? (int64_t)a->size + off : -1;
  if (to < 0 || to > a->size)
    return -1;
  a->pos = (uint32_t)to;
  return (int32_t)to;
}

/* ------------------------------------------------- the Java side */
JObj *onaf_asset_manager(void) { return jni_singleton("android/content/res/AssetManager"); }

int onaf_asset_exists(const char *name) { return find(name) != NULL; }

static void free_payload(JObj *o) {
  free(o->p);
  o->p = NULL;
}

JObj *onaf_asset_buffer(const char *name) {
  OnafAsset *a = asset_open(name);
  if (!a)
    return NULL;
  uint8_t *buf = malloc(a->size ? a->size : 1);
  int n = buf ? asset_read(a, buf, a->size) : -1;
  const uint32_t size = a->size;
  asset_close(a);
  if (n != (int)size) {
    free(buf);
    return NULL;
  }
  JObj *o = jni_new("java/nio/DirectByteBuffer");
  o->p = buf;
  o->v[0] = (intptr_t)size;
  o->finalize = free_payload;
  return o;
}
