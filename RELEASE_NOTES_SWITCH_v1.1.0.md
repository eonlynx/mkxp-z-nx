# mkxp-z Switch v1.1.0 — ZIP games and font fixes

Second public build of **mkxp-z for Nintendo Switch**, following v1.0.0. This release adds ZIP game support and fixes the clipped text seen in some games with fallback fonts.

The port is a native homebrew `.nro` of **mkxp-z 2.4.2** by [GQster](https://github.com/GQster/mkxp-zSwitchPort), built with devkitA64 and libnx. It runs RPG Maker XP, VX and VX Ace games directly on the console; it is not an emulator.

> **Hardware note:** The port has booted and run games on real hardware. This update fixes two issues found during that testing. Broader game compatibility and the full hardware checklist are still being tested; back up your SD card and saves before updating.

> **No games, ROMs or saves are included.** You need your own legally obtained RPG Maker game files. This is unofficial homebrew, not affiliated with Nintendo, Enterbrain or the RPG Maker rights holders.

---

## What's new in 1.1.0

### ZIP games

- The picker now lists `.zip` files placed directly in `sdmc:/switch/mkxp-z/Games/`.
- Selecting a ZIP shows a graphical **Loading <name>...** screen with a progress bar and percentage.
- The ZIP is unpacked to `sdmc:/switch/mkxp-z/Games/<name>/`; the original ZIP is deleted after the folder and its `Game.ini` are complete.
- ZIPs with the game at the root or inside one wrapper folder are accepted.
- If extraction fails, the ZIP is kept and an error is shown.
- An existing folder with the same name is not overwritten.
- The extracted folder behaves like a normal game folder from then on, with normal saves and no duplicate ZIP/cache.

### Text clipping fix

- Switch builds now default `fontHeightReporting` to `1` (rendered glyph height) instead of `0` (nominal line height).
- This fixes the bottom of text being cut off with fallback fonts, including Pokémon Fire Ash on Switch.
- The setting does not change the horizontal font scale or substitute a different typeface. It only reports the correct vertical height.
- If a game's own `mkxp.json` explicitly sets `"fontHeightReporting": 0`, change it to `1` to get the fix. Games without that key inherit the new default.

### Faster ZIP preparation

- The total uncompressed size is read directly from the ZIP central directory instead of walking every entry through PhysicsFS before starting.
- Extraction progress updates while copying large files, not only when each file finishes.
- The first 5% of the bar is reserved for scanning/preparing, so it does not sit at 0% while the archive is inspected.

---

## Base features

- Native AArch64 `.nro` using devkitA64, libnx, SDL2 and OpenAL Soft.
- Game picker with folders and ZIPs, touch scrolling and controller profiles.
- Ruby 3.1 linked statically, with the C extensions and standard library packed into the NRO RomFS.
- Full-screen OpenGL 4.3 compatibility context by default; OpenGL ES 2.0 is an opt-in build.
- Fast-forward pacing for games using Marin's fast-forward script.
- Incremental garbage collection for `RPG::Cache.clear`.
- CPU boost to 1785 MHz, with `noboost.txt` as an opt-out.
- Boot, runtime and optional memory/audio logs.

---

## How to install or update

1. Extract `mkxp-z-Switch.zip` to the **root** of the SD card. The layout must be:

   ```text
   sdmc:/switch/mkxp-z.nro
   sdmc:/switch/mkxp-z/
       README.txt
       LICENSE.txt
       Games/
   ```

2. Games can be normal folders:

   ```text
   sdmc:/switch/mkxp-z/Games/My Game/Game.ini
   sdmc:/switch/mkxp-z/Games/My Game/Data/...
   ```

   or ZIPs:

   ```text
   sdmc:/switch/mkxp-z/Games/My Game.zip
   ```

3. Launch through **Title Takeover**: hold **R** while opening an installed game on the HOME Menu to start hbmenu, then choose `mkxp-z.nro`. **Do not launch from the Album/Applet mode**, as it gives homebrew too little memory for large games.

To update from v1.0.0, replace only `sdmc:/switch/mkxp-z.nro`. Games, saves and `controls.json` stay in place.

---

## Controls

### Game picker

- **D-pad / left stick:** move the selection.
- **A:** start the selected game, or open Settings.
- **B or +:** exit to the Homebrew Menu.
- **Touch:** tap once to select, tap again to start; drag to scroll.
- **Settings:** edit controller profiles.

### In game

- **ZL:** soft-reset prompt (Yes/No), from any game screen.
- **HOME:** open the system menu.
- **Close the game:** return to the game picker; exiting the picker returns to the Homebrew Menu.

The exact bindings inside a game follow mkxp-z's normal keyboard and controller mappings; the picker profiles can remap the Switch buttons.

---

## Known limitations

- **Game compatibility:** the port is not yet validated with every RPG Maker project. Fire Ash has been used on hardware; other large Essentials games still need testing.
- **ZIP extraction:** the first unpack needs free space for the ZIP plus the extracted folder. A folder with the same name must not already exist. Only `.zip` is supported (not `.7z`/`.rar`).
- **Font fix:** a game that explicitly sets `"fontHeightReporting": 0` in its own `mkxp.json` keeps that setting; change it to `1` if its text is clipped.
- **Ruby stdlib:** the standard library is read-only inside the NRO RomFS. Games that require extra Ruby load paths must provide them in their own folder or `mkxp.json`.
- **No game content:** the release does not include a ROM, game data, save file or extracted assets.

---

## Feedback and bug reports

If you hit a black screen, crash, a broken ZIP or clipped text, please open an issue with your console model, firmware/Atmosphère version and the logs from the SD card. Attach:

- `sdmc:/mkxpz_log.txt` — engine and game output.
- `sdmc:/mkxpz_boot.log` — early startup breadcrumbs.
- `sdmc:/mkxpz_mem.log` — only when `debug.txt` was enabled.
- The newest crash report from `sdmc:/atmosphere/crash_reports/`, if the app crashed.

For clipped text, also mention the game, whether its folder has a `Fonts/` subfolder, and whether its `mkxp.json` sets `fontHeightReporting`.

The release repository is: <https://github.com/GQster/mkxp-zSwitchPort>

---

## Release artifacts

| Artifact | Size | SHA-256 |
| :--- | ---: | :--- |
| `mkxp-z-Switch.zip` | 12,660,815 bytes | `67AB2B7B59CA0536E074A419ACB92C2C319595D4C5141B7355354A9BA0C8667C` |
| `mkxp-z.nro` | 30,763,600 bytes | `132011DD9C39658D3D61097452C5C6BEE20718BAABBADB30997BB92A1F6A3006` |

The ZIP contains only the executable, documentation, licence and the empty `Games/` placeholder.

---

## Credits

- **GQster** — Nintendo Switch port: <https://github.com/GQster/mkxp-zSwitchPort>
- **mkxp-z** and **mkxp** contributors, including **Ancurio** — engine: <https://github.com/mkxp-z/mkxp-z>
- **devkitPro**, **devkitA64**, **libnx** and **switch-tools**: <https://devkitpro.org>
- **SDL2**, **SDL2_image**, **SDL2_ttf**, **FreeType**, **zlib**, **OpenAL Soft** and **Ruby**.
- **PhysFS**, **pixman**, **libiconv**, **ogg/Vorbis**, **Theora**, **FluidSynth** and **uchardet** — vendored engine dependencies.

mkxp-z is distributed under the GNU GPL v2+ (or v3 where the enabled features require it). See `LICENSE.txt` in the package and the upstream mkxp-z repository for the complete notices.
