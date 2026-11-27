# Switch port architecture

This page describes the Nintendo Switch host layer and the NRO packaging. The
Switch port is by [GQster](https://github.com/GQster/mkxp-zSwitchPort). For
install instructions see [README.md](../README.md); for the build and release
commands see [switch/README.md](../switch/README.md).

## Runtime layout

The release is one Nintendo Switch homebrew executable:

```text
switch/mkxp-z.nro
```

The NRO contains:

- the `mkxp-z` AArch64 executable;
- the NACP title metadata (`mkxp-z (Switch port)`, version 2.4.2);
- the icon;
- a RomFS with the Switch preload scripts and the Ruby standard library.

No game data is embedded in the NRO. Games are read from
`sdmc:/switch/mkxp-z/Games/`.

### RomFS

```text
romfs:/
  preload/
    log_sync.rb
    win32api_stub.rb
    win32_wrap.rb
    loading_screen.rb
    switch_controls.rb
    fast_forward.rb
    cache_gc.rb
    perf_trace.rb
  ruby/
    3.1.0/
      ... Ruby standard library ...
```

`src/main.cpp` prepends the Switch-specific preload scripts before the game's
own preload scripts. It also sets:

```text
RUBYLIB=romfs:/ruby/3.1.0:romfs:/ruby/3.1.0/aarch64-elf
```

so `ruby_init()` finds the standard library from the NRO. This removes the need
to ship a separate `ruby/` tree on the SD card.

## Game picker

The picker is implemented in `switch/switch_gamepicker.cpp` and
`switch/switch_pickerui.cpp`.

- Games live in `sdmc:/switch/mkxp-z/Games/<folder>/Game.ini`.
- A `.zip` directly in `Games/` is listed as a game. Selecting it extracts the
  archive to `Games/<zip name>/` with a progress screen, deletes the ZIP and
  launches the extracted folder. The ZIP is kept if extraction fails, and an
  existing folder with the same name blocks the operation.
- The `Game.ini` name is matched case-insensitively.
- A `Game.ini` directly in `Games/` is accepted as the single legacy game when
  no game subfolders exist.
- The list is sorted by the last-played record, then alphabetically.
- The picker uses libnx input/touch, with a controller profile editor stored in
  `sdmc:/switch/mkxp-z/controls.json`.
- Closing a game cannot restart Ruby in the same process, so the picker
  relaunches the NRO through the homebrew loader.

The picker warns when the applet has less than 1 GB of memory. Large Essentials
games should be launched through the Homebrew Menu (hold **R** while opening a
game), not from the Album.

## Ruby

Ruby 3.1 is built as a static library for `aarch64-none-elf`:

- `--with-static-linked-ext` links the C extensions into the executable.
- `--disable-shared` avoids `.so` files.
- `--disable-rubygems` keeps the runtime small.
- `ext/extinit.a` registers the extensions at startup.
- The standard library is installed into the subproject's `dist/lib/ruby` and
  copied into the NRO RomFS by `switch/nro/make_nro.py`.

The extensions linked on Switch are defined in
`subprojects/ruby-3_1_3/meson.build`: date, digest, etc, fcntl, io/nonblock,
io/wait, json, monitor, nkf, objspace, pathname, psych, racc, rbconfig,
ripper, socket, stringio, strscan and zlib. The `fiddle`, `pty`, `syslog`,
`bigdecimal` and `io/console` extensions are intentionally omitted.

## Platform layer

| Area | Implementation |
| :--- | :--- |
| Video | SDL2 window with a desktop OpenGL 4.3 compatibility context by default; GLES 2.0 is an explicit build option. |
| Audio | SDL2 audio with OpenAL Soft and the existing mkxp-z mixer. |
| Input | libnx pad and touch through the Switch backend; the picker also supports controller profiles. |
| Lifecycle | `appletMainLoop()` services HOME/exit every frame; focus loss pauses work and returning resets frame clocks. |
| Filesystem | libnx `sdmc:`/`romfs:` paths with the game picker selecting the game folder. |
| Logging | Boot breadcrumbs survive early crashes; the main log is written to `sdmc:/mkxpz_log.txt` with a fallback to `sdmc:/switch/`. |
| CPU | Requests 1785 MHz while a game is active; `noboost.txt` disables it. |

## Build and packaging

The cross file, system libraries, build patches, package layout and source map
are kept in [switch/README.md](../switch/README.md). In short, the port uses
devkitPro's SDL2/OpenAL portlibs, system SDL2_image/SDL2_ttf/FreeType/zlib, and
the existing mkxp-z subprojects; `switch/nro/` creates the NACP, stages the
RomFS and invokes `elf2nro`.

## Limits

- The final package has not run on physical hardware yet.
- The Ruby standard library is read from the NRO RomFS; games that rely on
  writable Ruby load paths must put those files in their own folder.
- The port is additive: the desktop Windows/Linux/macOS builds and the existing
  mkxp-z documentation are unchanged.
