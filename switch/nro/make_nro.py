# make_nro.py ELF2NRO ELF NACP ICON OUTPUT STAGING ROMFS_DIR STDLIB PRELOAD...
#
# elf2nro takes a single RomFS directory, so copy ROMFS_DIR into STAGING,
# add the preload scripts and the Ruby standard library, then run elf2nro.
import os
import shutil
import subprocess
import sys

elf2nro, elf, nacp, icon, output, staging, romfs_dir, stdlib_dir = sys.argv[1:9]
romfs = os.path.join(staging, 'romfs')

shutil.rmtree(romfs, ignore_errors=True)
shutil.copytree(romfs_dir, romfs)
for script in sys.argv[9:]:
    shutil.copy(script, os.path.join(romfs, 'preload'))
if stdlib_dir and os.path.isdir(stdlib_dir):
    shutil.copytree(stdlib_dir, os.path.join(romfs, 'ruby', os.path.basename(stdlib_dir)))

subprocess.run([elf2nro, elf, output, '--icon=' + icon, '--nacp=' + nacp, '--romfsdir=' + romfs], check=True)
