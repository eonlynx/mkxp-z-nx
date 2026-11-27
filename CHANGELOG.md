# Changelog

## v1.1.0 - 2026-11-27

Second public Switch build. The port is by
[GQster](https://github.com/GQster/mkxp-zSwitchPort).

### Added

- ZIP games: selecting a `.zip` in the picker shows a graphical
  `Loading <name>...` screen, extracts it to `Games/<name>/`, deletes the ZIP
  and launches the extracted folder.
- ZIP support for archives with the game at the root or inside one wrapper
  folder; an existing folder with the same name is not overwritten.
- Graphical extraction screen with a 5% preparation baseline, progress bar and
  percentage instead of the libnx text console.
- Fast ZIP size scan through the central directory, plus progress updates while
  copying large files.

### Fixed

- Text clipping with fallback fonts: Switch builds now default
  `fontHeightReporting` to the rendered glyph height. Games can override it in
  their own `mkxp.json`.
- ZIP preparation no longer appears frozen while the archive is inspected.

### Pending

- Broader game compatibility testing, especially large Pokémon Essentials
  projects.
- Audio, dock/undock and HOME/sleep verification across more hardware setups.
- ZIP extraction and deletion on physical hardware.

## v1.0.0 - 2026-11-27

First public Nintendo Switch build and release package in this tree. The port
is by [GQster](https://github.com/GQster/mkxp-zSwitchPort).

### Added

- libnx `.nro` build using devkitA64 and the existing mkxp-z engine.
- SD-card game picker (`sdmc:/switch/mkxp-z/Games/`), controller profiles and
  touch scrolling.
- Switch-specific Ruby preload scripts: loading screen, win32 API stubs,
  controller bindings, fast-forward pacing, incremental cache GC and slow-frame
  tracing.
- Ruby 3.1 static extensions and standard library packed into the NRO RomFS,
  with `RUBYLIB` set at startup.
- CPU boost to 1785 MHz, with `noboost.txt` as an opt-out.
- Boot breadcrumb log, main log, optional memory/audio log, and the debug flag
  file.
- Release layout: `switch/mkxp-z.nro` plus `switch/mkxp-z/` documentation and
  empty `Games/` folder.
- Build audit in
  [`switch/FINAL_AUDIT_2026-11-27.md`](switch/FINAL_AUDIT_2026-11-27.md).
- Switch-focused README, runtime architecture, build/package guide and
  release-package template.

### Fixed

- devkitPro SDL2_ttf type detection (`struct _TTF_Font`).
- Ruby 3.1 cross-compilation on MSYS2: mkmf command execution, link-test
  detection and Bison discovery.
- Static extension linking required by `miniruby-deps`.
