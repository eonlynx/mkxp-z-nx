<div align="center">
  <img src="switch/icon.jpg" alt="mkxp-z for Nintendo Switch" width="160">

  <h1>mkxp-z for Nintendo Switch</h1>

  <p>
    <strong>RPG Maker on Switch.</strong><br>
    A libnx homebrew port of <a href="https://github.com/mkxp-z/mkxp-z">mkxp-z</a>
    that runs RPG Maker XP, VX and VX Ace games from the SD card.
  </p>

  <p>
    Switch port by
    <a href="https://github.com/GQster/mkxp-zSwitchPort">GQster</a>
  </p>

  <p>
    <a href="#install">Install</a> ・
    <a href="#features">Features</a> ・
    <a href="#controls">Controls</a> ・
    <a href="#status">Status</a> ・
    <a href="#building">Building</a> ・
    <a href="#documentation">Documentation</a>
  </p>
</div>

> [!IMPORTANT]
> **No games, ROMs or saves are included.** You need your own legally obtained
> RPG Maker game files. The release package contains only the homebrew
> executable, documentation and an empty `Games` folder. This is unofficial
> homebrew, not affiliated with Nintendo, Enterbrain or the RPG Maker rights
> holders.

> [!WARNING]
> **Hardware validation is still pending.** The NRO and release package are
> built and checked on the host, but the final package has not run on a physical
> Switch yet. Back up your SD card before testing and expect first-boot issues.

> [!NOTE]
> **This repository remains a mkxp-z fork.** The original desktop
> documentation for Windows, Linux and macOS is kept in
> [README-desktop.md](README-desktop.md). The Switch build is additive; the
> desktop mkxp-z build paths are unchanged.

---

## What it is

mkxp-z for Nintendo Switch is a homebrew `.nro` running the real mkxp-z engine
natively on Horizon. It does not emulate a PC: the same RGSS interpreter,
rendering, audio and filesystem layers are built with devkitA64 and libnx.

A game picker lists the games found on the SD card, so one NRO can launch any
number of RPG Maker projects. The Ruby 3.1 runtime and its standard library are
inside the NRO's RomFS; games only need their own folder.

## Features

| | What to expect |
| :--- | :--- |
| Native Switch homebrew | A libnx `.nro` built with devkitA64, SDL2, OpenAL Soft and the mkxp-z engine. No emulator. |
| Game picker | Lists every folder under `sdmc:/switch/mkxp-z/Games/` with a `Game.ini`, plus `.zip` games. Choosing a ZIP unpacks it to `Games/<name>/` with a progress bar, removes the ZIP, then launches the folder. |
| Ruby runtime | Ruby 3.1 linked statically, including the C extensions and the Ruby standard library packed into the NRO RomFS. |
| Full-screen rendering | Desktop OpenGL 4.3 compatibility context by default; OpenGL ES 2.0 is available as an opt-in build. |
| Controller and touch | Switch pad input, touch scrolling, and editable controller profiles from the picker. |
| Fast-forward | Games using Marin's fast-forward script get even 60/40 fps pacing instead of the original stutter. |
| Faster map transfers | Incremental garbage collection for `RPG::Cache.clear`, spreading the collection over several frames. |
| CPU boost | Runs at 1785 MHz while a game is active. Create `sdmc:/switch/mkxp-z/noboost.txt` to keep the stock clock. |
| Logs | A normal log on every launch, a boot breadcrumb log, and detailed tracing with `debug.txt`. |

## Install

The release ZIP (`mkxp-z-Switch.zip`) is an SD-root package:

```text
switch/
  mkxp-z.nro
  mkxp-z/
    README.txt
    LICENSE.txt
    Games/
      PUT GAMES HERE.txt
```

1. Extract the `switch` folder to the **root** of the SD card.
2. Put each game in its own folder, or drop a `.zip` directly under `Games/`:

   ```text
   sdmc:/switch/mkxp-z/Games/My Game/Game.ini
   sdmc:/switch/mkxp-z/Games/My Game/Data/...
   sdmc:/switch/mkxp-z/Games/My Game.zip
   ```

3. On the Switch, hold **R** while opening any installed game to start the
   Homebrew Menu, then choose `mkxp-z.nro`. Do not start it from the Album: the
   Album runs homebrew in applet mode with too little memory for large games.

A `mkxp.json` next to the game's `Game.ini` is read as usual. The game keeps its
own save files; mkxp-z does not ship or manage saves.

### ZIP games

Selecting a `.zip` in the picker shows a progress bar, unpacks it to
`sdmc:/switch/mkxp-z/Games/<name>/`, deletes the ZIP and then starts the game.
The extracted folder stays there and works like any normal game folder on the
next launch. Keep enough free space for the ZIP plus the extracted game during
the first unpack. A folder with the same name must not already exist.

### Updating

Replace `sdmc:/switch/mkxp-z.nro` with the new NRO. Games, saves and
`sdmc:/switch/mkxp-z/controls.json` stay where they are. If a release changes
the game-facing runtime, the release notes will say so.

## Controls

### Game picker

| Input | Action |
| :--- | :--- |
| D-pad / left stick | Move the selection. |
| A | Start the selected game, or open Settings. |
| B or + | Exit to the Homebrew Menu. |
| Touch | Tap a game to select it, tap it again to start; drag the list to scroll. |

The Settings tile edits controller profiles. Profiles are saved to
`sdmc:/switch/mkxp-z/controls.json`.

### In game

| Input | Action |
| :--- | :--- |
| ZL | Soft-reset prompt (Yes/No), from any game screen. |
| HOME | Open the system menu. |
| Close the game | Return to the game picker. Exiting the picker returns to the Homebrew Menu. |

The exact bindings inside a game follow mkxp-z's normal keyboard and controller
mappings; the picker profiles can remap the Switch buttons.

## Logs

Every launch normally writes:

```text
sdmc:/mkxpz_log.txt
sdmc:/mkxpz_boot.log
```

For detailed tracing, create an empty file:

```text
sdmc:/switch/mkxp-z/debug.txt
```

and reproduce the problem. The log then includes slow-frame, memory and audio
diagnostics in `sdmc:/mkxpz_mem.log`. Delete `debug.txt` afterwards.

See [switch/DEBUGGING.md](switch/DEBUGGING.md) for the complete log reference,
crash reports and the flag files.

## Status

| Area | Status |
| :--- | :--- |
| Switch NRO build | Complete |
| Switch release package | Complete; checked on the host |
| Ruby 3.1 static extensions and stdlib | Linked/packed and verified in the NRO RomFS |
| Game picker, touch and controller profiles | Implemented |
| ZIP games (unpack, delete and launch) | Implemented; hardware test pending |
| Fast-forward, cache GC and preload scripts | Implemented |
| Hardware boot and game test | Pending |
| Desktop mkxp-z builds | Unchanged |

## Building

The detailed build and packaging guide is in
[switch/README.md](switch/README.md). The short version, from a devkitPro
MSYS2 shell:

```bash
export DEVKITPRO=/opt/devkitpro
export PATH=/opt/devkitpro/msys2/mingw64/bin:/opt/devkitpro/msys2/usr/bin:/opt/devkitpro/tools/bin:/opt/devkitpro/devkitA64/bin:/opt/devkitpro/portlibs/switch/bin:$PATH
export YACC=C:/devkitPro/msys2/usr/bin/bison.exe

meson setup --cross-file switch/switch.ini --buildtype release build \
  -Dsdl_image_system=enabled -Dsdl_ttf_system=enabled \
  -Dfreetype_system=enabled -Dzlib_system=enabled
ninja -C build -j8
```

The output is `build/switch/nro/mkxp-z.nro`. The current build record, including
hashes, is in
[switch/FINAL_AUDIT_2026-11-27.md](switch/FINAL_AUDIT_2026-11-27.md).

## Documentation

| Document | Contents |
| :--- | :--- |
| [switch/README.md](switch/README.md) | Build environment, exact commands, tests, packaging and release layout. |
| [switch/DEBUGGING.md](switch/DEBUGGING.md) | Logs, tracing, controller profiles, crashes and `addr2line`. |
| [docs/SWITCH.md](docs/SWITCH.md) | Runtime architecture: NRO, RomFS, Ruby, game picker and platform layer. |
| [switch/FINAL_AUDIT_2026-11-27.md](switch/FINAL_AUDIT_2026-11-27.md) | Build audit, hashes and verification record. |
| [RELEASE_NOTES_SWITCH_v1.1.0.md](RELEASE_NOTES_SWITCH_v1.1.0.md) | GitHub release notes for v1.1.0. |
| [CHANGELOG.md](CHANGELOG.md) | Changes since the previous Switch build. |
| [AI_DISCLOSURE.md](AI_DISCLOSURE.md) | AI-assisted development disclosure. |
| [README-desktop.md](README-desktop.md) | Upstream desktop documentation for Windows, Linux and macOS. |

## Licence and credits

mkxp-z is based on mkxp by Ancurio and is distributed under the GNU GPL v2+
(or v3 where the enabled features require it). See [COPYING](COPYING) for the
full text and the upstream mkxp-z repository for the complete notices.

The Nintendo Switch port is by
[GQster](https://github.com/GQster/mkxp-zSwitchPort), built with devkitPro
(devkitA64, libnx), SDL2, SDL2_image, SDL2_ttf, FreeType, zlib, OpenAL Soft and
Ruby. The NX port code lives in `switch/`; the Ruby preload scripts live in
`switch/romfs-root/preload/`.
