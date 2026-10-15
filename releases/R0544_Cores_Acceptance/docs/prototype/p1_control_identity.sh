#!/usr/bin/env bash
# PROTOTYPE (non-normative): is R0543's S arm (main before the flip, 6c5b1c34) the same machine code as R0540's F arm (90ec97ed)?
# Both built with the SAME image name and disk (State of the Art, then Wb13), cmp of kernel8.img and ELF.
set -u
REPO=/home/francesco/projects/Aminds; OUT=/home/francesco/projects/r0544-g1-scratch/out
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export PATH="$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH"
X="$(mktemp -d /tmp/r0544_ctl.XXXXXX)"; trap 'rm -rf "$X"' EXIT
for pair in "f40|90ec97ed82a558c415b5475ac0f03d8dc5ae9f33" "s43|6c5b1c340c5b3fb5eceea16b057f793d0a5a4aab"; do
  IFS='|' read -r tag c <<< "$pair"
  git clone -q --no-hardlinks --no-checkout "$REPO" "$X/$tag" && git -C "$X/$tag" checkout -q --detach "$c" || exit 2
  for disk in "State of the Art (Spaceballs).adf" "Wb13_1.adf"; do
    d="$OUT/ctl-$tag-$(echo "$disk" | cut -c1-4)"; rm -rf "$d"
    cmake -B "$d" -S "$X/$tag/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$X/$tag/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_KICKSTART_ROM=$ROM" \
      -DAMINDS_IMAGE_NAME=r0544-ctl-f "-DAMINDS_DISK_IMAGE=$disk" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF > "$d.cfg.log" 2>&1 || { echo "cfg fail $d"; exit 2; }
    cmake --build "$d" -j4 > "$d.build.log" 2>&1 || { echo "build fail $d"; exit 2; }
  done
done
for s in Stat Wb13; do
  for f in kernel8.img aminds_rpi4_boot.elf; do
    if cmp -s "$OUT/ctl-f40-$s/$f" "$OUT/ctl-s43-$s/$f"; then echo "$s $f: IDENTICAL ($(stat -c %s "$OUT/ctl-f40-$s/$f") bytes)"; else echo "$s $f: DIFFER: $(cmp -l "$OUT/ctl-f40-$s/$f" "$OUT/ctl-s43-$s/$f" 2>&1 | wc -l) bytes"; fi
  done
done
