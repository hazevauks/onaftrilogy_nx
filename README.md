<div align="center">

<img src="launcher/icon.jpg" alt="ONAF Trilogy" width="160">

# onaftrilogy_nx

**One Night at Flumpty's 1, 2 and 3 on Nintendo Switch**

</div>

An unofficial Nintendo Switch wrapper for the Android versions of the three
**One Night at Flumpty's** games, built on the
[android32](https://github.com/aks796/android32) runtime. One icon on the
HOME menu, and a picker to choose the game.

The port is a wrapper: it loads each game's own code from your APK and gives
it what it expects from Android. **No game files are included.** You need
your own copy of each game you want to play.

> **Status: work in progress.** Nothing runs yet; see [NOTES.md](NOTES.md)
> for the plan and where the port stands.

## The games

| Game | Package | Version | Engine |
| --- | --- | --- | --- |
| One Night at Flumpty's | `com.clickteam.onaf1` | 1.1.6 | GameMaker (runner 7.0.0.1) |
| One Night at Flumpty's 2 | `com.clickteam.onaf2` | 1.0.9 | GameMaker (runner 7.0.0.1) |
| One Night at Flumpty's 3 | `com.Clickteam.ONAF3` | 1.1.3 | GameMaker (runner 7.0.0.1) |

Any of the three can be missing: the picker shows the games it finds.

## What you need

- A Switch with Atmosphère and [sphaira](https://github.com/ITotalJustice/sphaira)
- Your own APK of each game (the `armeabi-v7a` build, one file per game),
  such as the ones on the games' official Game Jolt pages.

## Installing

1. Copy `onaftrilogy_nx.nro` to `sd:/switch/onaftrilogy_nx/`.
2. Copy your APKs into the same folder (any file names ending in `.apk`).
3. In sphaira: **Homebrew › ONAF Trilogy › Install Forwarder**.
4. Start the new icon on the HOME menu.

Until the game picker is in, the game that starts is set in
`sd:/switch/onaftrilogy_nx/config.ini`: `[games] start = 1`, `2` or `3`
(`0`, the default: the first one found). Each game saves in its own folder
(`onaf1/`, `onaf2/`, `onaf3/`).

## Controls

For now, the touch screen, as on a phone (handheld mode).

## Reporting a problem

Send `debug.log` and, after a crash, `crash.log` from
`sd:/switch/onaftrilogy_nx/`.

## Building

GitHub Actions builds every push (`.github/workflows/build.yml`): the NSP,
the launcher NRO and an SD card layout, as artifacts. Locally, with Docker:
`./build.sh`, then `launcher/build.sh` (see `runtime/README.md`).

The import table (`source/imports.c`) comes from `tools/imports_needed.txt`,
the symbol names the three games' libraries import. To refresh it from the
APKs (unzipped): `python3 tools/imports_union.py <onaf1>/lib/armeabi-v7a
<onaf2>/lib/armeabi-v7a <onaf3>/lib/armeabi-v7a`, then
`python3 runtime/tools/gen_imports.py`.

## Credits

- [android32](https://github.com/aks796/android32) by aks796: the runtime.
- The game picker follows the one in NaGaa95's
  [hl2_nx](https://github.com/NaGaa95/hl2_nx).
- libnx (switchbrew), libnx32 and mesa32, Mesa.

One Night at Flumpty's is © Jonochrome; the Android versions are published
by Clickteam. This project is not affiliated with them.
