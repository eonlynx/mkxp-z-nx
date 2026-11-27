# mkxp-z Switch - build audit (2026-11-27)

## Scope

This records the first complete Nintendo Switch build and release package of
the mkxp-z port in this tree. The Switch port is by
[GQster](https://github.com/GQster/mkxp-zSwitchPort).

- devkitA64/libnx NRO;
- static Ruby 3.1 with the standard library in the NRO RomFS;
- game picker, touch input and controller profiles;
- SD-root ZIP with no game content.

The build and host-side checks completed. A physical-Switch run is still
pending.

## Build environment

- devkitPro/MSYS2 on Windows with devkitA64, libnx, switch-tools and the
  Switch portlibs (SDL2, SDL2_image, SDL2_ttf, FreeType, zlib, OpenAL Soft).
- Meson/Ninja with the cross file `switch/switch.ini`.
- Host Ruby + Bison for the Ruby subproject.
- System SDL2_image/SDL2_ttf/FreeType/zlib instead of the vendored heavy
  image stack.

Commands:

```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=/opt/devkitpro/devkitARM
export DEVKITA64=/opt/devkitpro/devkitA64
export YACC=C:/devkitPro/msys2/usr/bin/bison.exe
export PATH=/opt/devkitpro/msys2/mingw64/bin:/opt/devkitpro/msys2/usr/bin:/opt/devkitpro/tools/bin:/opt/devkitpro/devkitA64/bin:/opt/devkitpro/devkitARM/bin:/opt/devkitpro/portlibs/switch/bin:$PATH

meson setup --cross-file switch/switch.ini --buildtype release build \
  -Dsdl_image_system=enabled -Dsdl_ttf_system=enabled \
  -Dfreetype_system=enabled -Dzlib_system=enabled
ninja -C build -j8
```

Ninja finished with `rc=0`.

## Artifacts

| Artifact | Size | SHA-256 |
| :--- | ---: | :--- |
| `mkxp-z.nro` | 30,742,496 bytes | `2EB11CB5CF9EA82AE5BF5503278FAD0F7DCFDE05BC6A3761DEDB6FC54D68F531` |
| `mkxp-z-Switch.zip` | 12,644,227 bytes | `E7F2E056974DA9BF211643B1644600F2FB2F928D52404BC5C6449FB5611F7113` |

The ZIP contains only:

```text
switch/mkxp-z.nro
switch/mkxp-z/README.txt
switch/mkxp-z/LICENSE.txt
switch/mkxp-z/Games/PUT GAMES HERE.txt
```

No ROM, game data, save, extracted asset or test payload is included.

## NRO checks

- NRO header magic `NRO0` at offset `0x10`.
- NRO code size field: 23,822,336 bytes.
- File size: 30,742,496 bytes (code plus NACP/icon/RomFS assets).
- Build ID: `e28a30443b48eba48dc3255e0ec11b4fab26b0e4000000000000000000000000`.
- NACP title: `mkxp-z (Switch port)`; version: `2.4.2`.
- RomFS contains the Switch preload scripts.
- RomFS contains the Ruby 3.1 standard library (`rbconfig.rb` and
  `json/common.rb` were found in the packaged image).
- `src/main.cpp` sets `RUBYLIB` to
  `romfs:/ruby/3.1.0:romfs:/ruby/3.1.0/aarch64-elf`.

## Soft-TLS check

`switch/find_bad_tls.py` against the final ELF:

```text
thread-pointer calls: 4279
functions with bad lsl-after-read_tp: 0
```

## Build fixes verified

- `src/meson.build` selects devkitPro SDL2_ttf's `struct _TTF_Font`.
- `subprojects/ruby-3_1_3/lib/mkmf.rb` handles MSYS command execution and
  ELF link tests without `.exe`.
- `subprojects/ruby-3_1_3/ext/ripper/extconf.rb` finds Bison at the devkitPro
  path.
- Ruby static extensions and `extinit.a` link into the NRO.
- `switch/nro/make_nro.py` copies the Ruby stdlib into the RomFS.
- `src/main.cpp` exposes the stdlib through `RUBYLIB`.

## Not yet verified

- Boot on a retail Switch through hbmenu (title takeover).
- Game picker, touch, controller profiles and game launch on hardware.
- Audio output, OpenGL context creation, dock/undock and HOME/sleep behavior.
- Large Essentials game memory use on hardware.
- A game with an actual save file.

Record the hardware result before publishing a release, and update the hashes
if the NRO is rebuilt.
