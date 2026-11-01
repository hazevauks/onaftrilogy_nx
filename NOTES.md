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

ONAF 3 uses Play Asset Delivery: from Google Play it is a base APK plus an
asset-pack split that holds `game.droid` and the music. The port has to find
both, or a single APK that holds everything.

## Design

- **One program, one icon.** The 32-bit program (`onaftrilogy_nx.nsp`, in
  the launcher NRO) starts with a picker: the three covers (`art/`), the
  games whose APK it found in colour, the others greyed with what is
  missing. A starts the game; the choice is remembered. GameMaker's runner
  is loaded only after the choice, so each game gets the whole memory.
- **The APKs, by what is in them.** Up to four APK roles (the runtime's
  limit is 4): ONAF 1, ONAF 2, ONAF 3, and ONAF 3's asset pack. Every role is
  optional; the picker says what is missing. Since all three games hold the
  same file names (`libyoyo.so`), a role is told apart by the package in its
  manifest (a `check` callback, so that the launcher, which has no manifest
  reader, tells them apart too).
- **One save folder per game.** `sd:/switch/onaftrilogy_nx/onaf1/`,
  `onaf2/`, `onaf3/`: the runner's save directory is ours to give
  (`RunnerJNILib.Startup`).
- **Never loaded:** anything in an APK that is not the game's own runner
  (`libyoyo.so`, `libc++_shared.so`, `liboboe.so`). Repacked APKs from
  download sites carry extra libraries (one seen here: `libAPKMODY.so`);
  they are ignored, and official Google Play APKs are what the port is made
  for.

## Roadmap

1. **The raw port**
   1. The repository, the launcher (ONAF Trilogy, hazevauks, its icon) and
      the GitHub Actions build. *(started)*
   2. Loading the libraries: `libc++_shared.so` and `libyoyo.so` (and
      `liboboe.so` for ONAF 3), their imports, their constructors.
   3. The Java side: `RunnerJNILib`'s natives that the activity calls
      (`Startup`, `Process`, touch and key events) and the Java methods the
      runner calls back.
   4. Graphics (GLES 2 on Mesa), touch, audio (OpenSL ES / Oboe), files and
      saves.
   5. The picker.
2. **Controls:** to be defined.
3. **Features:** to be defined.

## Testing

Every build is tested on hardware: send `debug.log` and `crash.log` from
`sd:/switch/onaftrilogy_nx/`.
