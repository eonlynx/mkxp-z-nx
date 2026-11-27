# Changelog

## Switch port - 2026-11-27

First complete Nintendo Switch build and release package in this tree. The
port is by [GQster](https://github.com/GQster/mkxp-zSwitchPort).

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

### Pending

- First boot and gameplay test on a physical Switch.
- Audio, dock/undock and HOME/sleep verification on hardware.
- Hardware memory check with a large Pokémon Essentials game.
