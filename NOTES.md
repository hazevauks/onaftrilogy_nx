# Notes

Where the port stands, what the games are made of, and the plan.

## The games, from their APKs

All three are GameMaker games: `lib/armeabi-v7a/libyoyo.so` is the YoYo
runner, version 7.0.0.1 in each (each game carries its own build of it), next
to `libc++_shared.so`. The game itself is `game.droid` (GameMaker's data
file) in the APK's assets. The Java side (`classes.dex`) is the stock YoYo
Android runner (`com.yoyogames.runner.RunnerJNILib` and the
`<package>.RunnerActivity` family), so one wrapper serves the three games.

| | ONAF 1 | ONAF 2 | ONAF 3 |
| --- | --- | --- | --- |
| Package | `com.clickteam.onaf1` | `com.clickteam.onaf2` | `com.Clickteam.ONAF3` |
| Version | 1.1.6 | 1.0.9 | 1.1.3 |
| Native ABIs | armeabi-v7a, arm64-v8a, x86, x86_64 | the same | armeabi-v7a only |
| Libraries (v7a) | libyoyo.so 6.6 MB, libc++_shared.so | the same | libyoyo.so 7.2 MB, libc++_shared.so, liboboe.so (audio) |
| `game.droid` | 33 MB, `assets/` | 38 MB, `assets/` | 142 MB, in a Play asset pack |
| NDK | r21 | r21 | r20 |
| Orientation | landscape | landscape | landscape |

ONAF 1 and 2 also have 64-bit libraries, but ONAF 3 does not, so the
trilogy takes the 32-bit route for all three: one runtime, one picker.

ONAF 3 is built with GameMaker's dynamic asset delivery (its manifest's
meta-data `YYDynamicAssetDelivery = Yes`): its runner reads `game.droid` and
the music through the AssetManager (`AAssetManager_fromJava` on
`RunnerJNILib.GetAssetManager()`), not with its own zip code from the APK
as ONAF 1 and 2 do. The single APK (Game Jolt) holds the asset pack's files
stored, under `assets/assets/`; `game.droid` is read straight from the APK
at its offset (`source/onaf_assets.c`). ONAF 1 and 2 hold theirs deflated
under `assets/`, which their runner inflates itself.

## The runner's Java side

From the games' `classes.dex` (`DemoRenderer.onDrawFrame` and friends):

- `DemoGLSurfaceView`: GLES 2 context, `RunnerJNILib.initGLFuncs(1)`.
- `onDrawFrame`: `Startup(sourceDir, getFilesDir() + "/", package,
  SleepMargin, UseDynamicAssetDelivery)` once (ONAF 1/2's Startup has no
  last argument), then `Process(w, h, ax, ay, az, keypad, orientation,
  refreshRate)` every frame: 0 = the game ended (`ExitApplication`), 2 =
  `game_restart()` (Startup again). `canFlip()` false: Process again before
  presenting.
- Touch: `TouchEvent(action & 0xff, pointerId, x, y)`, 0 down, 1 up, 2 move.
- `onPause` / `onResume`: `Pause(0)` / `Resume(0)`.
- The runner calls back `RunnerJNILib`'s static methods; `source/onaf_java.c`
  answers those whose default would be wrong (`UsingGL2`, `OsGetInfo`, the
  asset manager...). The rest are logged once in `debug.log` as unhandled.

## Sound

The runner's sound is OpenAL (built into libyoyo.so) with an OpenSL ES
output, `ALCdevice_android`: it dlopens `libOpenSLES.so`, dlsyms the
interface IDs, and asks `CreateAudioPlayer` for `SL_IID_VOLUME` as a
required interface. The runtime's `opensles.c` has no volume interface, so
the port carries its own copy of that file (`source/opensles.c`, from
android32 6d28ef6) with `SLVolumeItf` added; the level and the mute apply
to what the player plays. Without it the player was refused and the runner
crashed on the null one in `ALCdevice_android::startPlayback` (first
hardware run, ONAF 1). A change worth sending to android32.

## Design

- **One program, one icon.** The 32-bit program (`onaftrilogy_nx.nsp`, in
  the launcher NRO) starts with a picker: the three covers (`art/`), the
  games whose APK it found in colour, the others greyed with what is
  missing. A starts the game; the choice is remembered. GameMaker's runner
  is loaded only after the choice, so each game gets the whole memory.
- **The APKs, by what is in them.** One APK role per game (`PORT_APK_ROLES`),
  each optional; the games found are the games offered. All three hold the
  same runner (`libyoyo.so`), so the manifest's package tells them apart.
  The chosen game's APK takes role 0's place (`port_after_apk_find`), so the
  runtime's setup and checks follow it. Its libraries are unpacked to the
  game folder; choosing another game unpacks that one's (the `.setup` stamps
  hold each file's CRC).
- **One save folder per game.** `sd:/switch/onaftrilogy_nx/onaf1/`,
  `onaf2/`, `onaf3/`: the runner's save directory is ours to give
  (`RunnerJNILib.Startup`).
- **Never loaded:** anything in an APK that is not the game's own runner
  (`libyoyo.so`, `libc++_shared.so`, `liboboe.so`). Other libraries an APK
  may carry (one seen here: `libAPKMODY.so`) are never unpacked or loaded.

## Roadmap

1. **The raw port**
   1. The repository, the launcher (ONAF Trilogy, hazevauks, its icon) and
      the GitHub Actions build. *(done)*
   2. Loading the libraries: `libc++_shared.so` and `libyoyo.so` (and
      `liboboe.so` for ONAF 3), their imports, their constructors. *(written,
      untested on hardware)*
   3. The Java side: `RunnerJNILib`'s natives that the activity calls
      (`Startup`, `Process`, touch and key events) and the Java methods the
      runner calls back. *(first version written: the frame loop, touch)*
   4. Graphics (GLES 2 on Mesa), audio (OpenSL ES / Oboe), files and saves:
      from the hardware logs.
   5. The picker (until then: `config.ini` `[games] start`).
2. **Controls:** to be defined.
3. **Features:** to be defined.

## Testing

Every build is tested on hardware: send `debug.log` and `crash.log` from
`sd:/switch/onaftrilogy_nx/`.
