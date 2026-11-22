#!/usr/bin/env bash
# dvar.sh <name> <python-edit-file> : the full R0565 tree (e13c1f39) with bpl_ddf_window's D clause rewritten by the edit; -g F Spooky image; SC1/SC2 vs x1
set -u
V="$1"; P="$2"; H=/home/francesco/aminds-build/r0565-t10-invest
rm -rf "$H/src-$V"; cp -a "$H/slim-r65" "$H/src-$V"
python3 "$P" "$H/src-$V/src/machine/am_chipset.c" || { echo "edit failed"; exit 1; }
"$H/bimg_g.sh" "$H/src-$V" "$H/imgg-$V" r0565-f >/dev/null || { echo build failed; grep -m3 error "$H/imgg-$V.build.log"; exit 1; }
export PATH=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
aarch64-none-elf-objdump -d "$H/imgg-$V/aminds_rpi4_boot.elf" > "$H/g-$V.dis"
aarch64-none-elf-objdump --dwarf=decodedline "$H/imgg-$V/aminds_rpi4_boot.elf" > "$H/g-$V.lines" 2>/dev/null
python3 /home/francesco/aminds-build/r0563-a3-invest/sdiff.py "$H/x1.dis" "$H/g-$V.dis" enter_one_cck.part.0 enter_one_cck.lto_priv.0 enter_one_cck.constprop.0 | sed "s/^/  [$V] /"
(cd "$H" && python3 attr.py "$V" enter_one_cck.part.0 >/dev/null && python3 regattr.py "$V" enter_one_cck.part.0 x1 | head -6 | sed "s/^/  [$V] /")
