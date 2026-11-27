# Build and package mkxp-z for Nintendo Switch

This is the developer-facing guide for the Switch `.nro`, whose port is by
[GQster](https://github.com/GQster/mkxp-zSwitchPort). For the player-facing
install and controls, see [README.md](../README.md). For the runtime
architecture, see [docs/SWITCH.md](../docs/SWITCH.md).

## Current output

| Artifact | Path |
| :--- | :--- |
| Executable | `build/switch/nro/mkxp-z.nro` |
| NACP | `build/switch/nro/mkxp-z.nacp` |
| ELF | `build/mkxp-z.cortex-a57` |
| Package | `switch/mkxp-z.nro` beside `switch/mkxp-z/` in the release ZIP |

The current build is recorded in
[FINAL_AUDIT_2026-11-27.md](FINAL_AUDIT_2026-11-27.md). The NRO is built and
packaged; a physical-Switch run is still pending.

## Requirements

Use devkitPro on MSYS2 (Windows) or the `devkitpro/devkita64` Docker image on
Linux/macOS. The build needs:

- devkitA64, libnx and switch-tools (`elf2nro`, `nacptool`);
- Switch portlibs: SDL2, SDL2_image, SDL2_ttf, FreeType, zlib and OpenAL Soft;
- Meson and Ninja;
- Python 3, CMake, Ruby, Bison and a host C/C++ compiler for the optional unit
  tests.

On MSYS2/devkitPro, the portlibs are the `switch-*` packages. The build uses
system SDL2_image/SDL2_ttf/FreeType/zlib to avoid building the vendored
libjxl/libavif stack:

```bash
pacman -S --needed \
  switch-sdl2 switch-sdl2_image switch-sdl2_ttf switch-freetype switch-zlib \
  switch-openal-soft meson ninja cmake ruby bison python
```

Package names vary slightly between devkitPro images; install the equivalents
if a name is not found.

## Build on Windows (devkitPro MSYS2)

Open the devkitPro MSYS2 shell, then:

```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=/opt/devkitpro/devkitARM
export DEVKITA64=/opt/devkitpro/devkitA64
export YACC=C:/devkitPro/msys2/usr/bin/bison.exe
export PATH=/opt/devkitpro/msys2/mingw64/bin:/opt/devkitpro/msys2/usr/bin:/opt/devkitpro/tools/bin:/opt/devkitpro/devkitA64/bin:/opt/devkitpro/devkitARM/bin:/opt/devkitpro/portlibs/switch/bin:$PATH

cd /c/path/to/mkxp-zSwitchPort
meson setup --cross-file switch/switch.ini --buildtype release build \
  -Dsdl_image_system=enabled -Dsdl_ttf_system=enabled \
  -Dfreetype_system=enabled -Dzlib_system=enabled
ninja -C build -j8
```

The first configure builds the Ruby 3.1 subproject, so it can take several
minutes. The executable appears at:

```text
build/switch/nro/mkxp-z.nro
```

If you change `meson.build`, Ninja may reconfigure and rebuild Ruby. Keep
`YACC` exported for that pass; the port's Ruby patches include a fallback to
the devkitPro Bison path.

## Build with Docker

From a Linux/macOS host:

```bash
docker run --rm -it -v "$PWD":/src -w /src devkitpro/devkita64:20251117 bash
```

Inside the container:

```bash
apt update
apt install -y bison git ruby python3-pip g++ libsdl2-dev pkg-config
pip3 install --break-system-packages meson
apt install -y --no-install-recommends ninja-build cmake

meson setup --cross-file switch/switch.ini --buildtype release build \
  -Dsdl_image_system=enabled -Dsdl_ttf_system=enabled \
  -Dfreetype_system=enabled -Dzlib_system=enabled
ninja -C build -j8
```

The `libsdl2-dev`/`pkg-config` packages are only for the host-side unit tests;
the Switch binaries themselves come from devkitPro's portlibs.

## Tests and checks

The optional native tests are in `switch/tests/`:

```bash
meson test -C build --print-errorlogs
```

They are built only when a native C++ compiler and native SDL2 development
files are available.

The port also includes a disassembly check for devkitA64's soft-TLS
miscompile:

```bash
aarch64-none-elf-objdump -d build/mkxp-z.cortex-a57 > dis.txt
python switch/find_bad_tls.py dis.txt
```

The current audit reports 4,279 thread-pointer calls and zero bad
`lsl`-after-`read_tp` sequences. See
[FINAL_AUDIT_2026-11-27.md](FINAL_AUDIT_2026-11-27.md).

## Packaging

The release is an SD-root ZIP:

```text
switch/
  mkxp-z.nro
  mkxp-z/
    README.txt
    LICENSE.txt
    Games/
      PUT GAMES HERE.txt
```

Create the staging tree from the build output and the tracked package files:

```bash
rm -rf package
mkdir -p package/switch/mkxp-z/Games
cp build/switch/nro/mkxp-z.nro package/switch/mkxp-z.nro
cp switch/package/README.txt package/switch/mkxp-z/README.txt
cp COPYING package/switch/mkxp-z/LICENSE.txt
cp switch/package/Games/PUT\ GAMES\ HERE.txt package/switch/mkxp-z/Games/

cd package
zip -r ../mkxp-z-Switch.zip switch
```

Do not put games, ROMs, saves or extracted game assets in the ZIP. The
`Games/` directory is a placeholder only.

On Windows PowerShell, `Compress-Archive -Path package\switch -DestinationPath
mkxp-z-Switch.zip` produces the same archive shape.

## Build patches in this tree

The Switch build is not a plain upstream configuration. The small patches that
make it reproduce here are:

| File | Purpose |
| :--- | :--- |
| `switch/switch.ini` | devkitA64/libnx cross file. |
| `src/meson.build` | Detects devkitPro SDL2_ttf's `struct _TTF_Font` before `struct TTF_Font`. |
| `subprojects/ruby-3_1_3/lib/mkmf.rb` | Cross-compile fixes: no MSYS `LD_LIBRARY_PATH=.;../..` prefix, shell execution for command lines, ELF link-test detection without `.exe`. |
| `subprojects/ruby-3_1_3/ext/ripper/extconf.rb` | Falls back to devkitPro's absolute Bison path. |
| `src/main.cpp` | Sets `RUBYLIB` to the Ruby stdlib in the NRO RomFS. |
| `switch/nro/meson.build`, `switch/nro/make_nro.py` | Builds the NACP and stages the Ruby stdlib plus preload scripts into the NRO RomFS. |

The vendored Ruby patches under `subprojects/packagefiles/` still apply as
before; the files above are the additional fixes needed by the devkitPro MSYS2
cross build.

## Repository layout

| Path | Purpose |
| :--- | :--- |
| `switch/switch.ini` | Cross-compilation settings. |
| `switch/switch_main.cpp` | Startup, logging, CPU boost, OpenAL debug. |
| `switch/switch_gamepicker.cpp` | Game discovery, launch and picker relaunch. |
| `switch/switch_pickerui.cpp` | Picker UI, touch, profiles. |
| `switch/switch_controls.cpp` | Switch input mapping. |
| `switch/tests/` | Native unit tests for controls and touch. |
| `switch/nro/` | NRO/NACP and RomFS packaging. |
| `switch/package/` | Plain-text release README and `Games/` placeholder copied into the ZIP. |
| `switch/romfs-root/preload/` | Switch Ruby preload scripts. |
| `switch/find_bad_tls.py` | Soft-TLS disassembly audit. |
| `docs/SWITCH.md` | Runtime architecture. |
| `switch/DEBUGGING.md` | Logs and troubleshooting. |

## Status and limits

See the hardware checklist in
[FINAL_AUDIT_2026-11-27.md](FINAL_AUDIT_2026-11-27.md) and the runtime limits in
[docs/SWITCH.md](../docs/SWITCH.md#limits). The port is additive: the desktop
mkxp-z build paths remain unchanged.
