#!/usr/bin/env bash
# R0566 Gate 0: RP2040 firmware reproducibility baseline at the base commit, two clean clones in different paths.
set -u
export TMPDIR=/home/francesco/aminds-build/tmp
B=/home/francesco/aminds-build/r0566-g0
C=832efd1f
for n in a b; do
  rm -rf "$B/clone_$n" "$B/fw_$n"
  git clone -q --no-hardlinks --no-checkout /home/francesco/aminds-build/r0566-gate0-wt "$B/clone_$n" && git -C "$B/clone_$n" checkout -q --detach $C
  path="$B/clone_$n"; [ $n = b ] && { mv "$B/clone_b" "$B/clone_b_other_path_x"; path="$B/clone_b_other_path_x"; }
  nice -n 19 cmake -B "$B/fw_$n" -S "$path/firmware/rp2040" -DPICO_SDK_PATH=/home/francesco/pico/pico-sdk > "$B/fw_$n.cfg.log" 2>&1 || { echo "cfg $n FAIL"; continue; }
  nice -n 19 cmake --build "$B/fw_$n" -j2 > "$B/fw_$n.build.log" 2>&1 || { echo "build $n FAIL"; continue; }
done
sha256sum $B/fw_a/aminds_kbd.uf2 $B/fw_b/aminds_kbd.uf2 $B/fw_a/aminds_kbd.bin $B/fw_b/aminds_kbd.bin /home/francesco/aminds-target-images/rp2040-firmware/aminds_kbd-r0564.uf2
cmp $B/fw_a/aminds_kbd.uf2 $B/fw_b/aminds_kbd.uf2 && echo "A=B uf2 identical"
cmp $B/fw_a/aminds_kbd.uf2 /home/francesco/aminds-target-images/rp2040-firmware/aminds_kbd-r0564.uf2 && echo "A = delivered r0564 uf2"
git -C /home/francesco/pico/pico-sdk describe --always --tags 2>/dev/null
