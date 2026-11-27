mkxp-z for Nintendo Switch
===========================

This package contains the homebrew executable only. Games are not included:
put your own RPG Maker XP/VX/VX Ace game folders on the SD card.

Install
-------

Copy the "switch" folder to the root of the SD card, so you have:

  sdmc:/switch/mkxp-z.nro
  sdmc:/switch/mkxp-z/Games/<your game>/Game.ini

Start the Homebrew Menu by holding R while opening any installed game, then
choose mkxp-z.nro. Do not start it from the Album: the Album gives homebrew
too little memory for large games.

Games
-----

Each game must have a Game.ini in its own folder under:
  sdmc:/switch/mkxp-z/Games/

You can also drop a game ZIP directly in Games/:
  sdmc:/switch/mkxp-z/Games/My Game.zip

Selecting the ZIP in the picker shows a progress bar, unpacks it to
  sdmc:/switch/mkxp-z/Games/My Game/
deletes the ZIP and then starts the game. Keep free space for the ZIP plus
the extracted folder during the first unpack.

A mkxp.json next to that Game.ini is read as usual. Do not put game files
inside the NRO; keep each game in its own folder under Games/.

The picker
----------

- D-pad / left stick: choose a game.
- A: start the selected game.
- B or +: leave the picker.
- Touch: tap once to select, tap again to start; drag to scroll.
- Settings: controller profiles. They are saved to
  sdmc:/switch/mkxp-z/controls.json.

In game
-------

- ZL: soft reset prompt (Yes/No), from any game screen.
- HOME: system menu.
- Closing a game returns to the picker; B in the picker exits.

Logs
----

Every launch writes:
  sdmc:/mkxpz_log.txt
  sdmc:/mkxpz_boot.log

For detailed tracing, create an empty file:
  sdmc:/switch/mkxp-z/debug.txt
and reproduce the problem. The log then includes more detail and
sdmc:/mkxpz_mem.log. Delete debug.txt when finished.

Credits
-------

The Nintendo Switch port is by GQster:
  https://github.com/GQster/mkxp-zSwitchPort

mkxp-z is based on mkxp by Ancurio and is distributed under the GNU GPL v2+
(or v3 where the enabled features require it). See LICENSE.txt and the
mkxp-z repository for the complete notices. This Switch port is built with
devkitPro (devkitA64, libnx) and SDL2/OpenAL.
