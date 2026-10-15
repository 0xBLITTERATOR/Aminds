#!/usr/bin/env bash
# PROTOTYPE (non-normative), rev 1.1 [rev 1.1: Gate 2 C5]. Extends p1_control_identity.sh in two ways:
#  (1) Capricorn One is built too (State of the Art, Capricorn One, Workbench 1.3);
#  (2) each arm is ALSO rebuilt under its ORIGINAL image name (F: r0540-bench-f, commit 90ec97ed; S: r0543-bench-s, commit 6c5b1c34) and its kernel8.img and ELF
#      sha256 are compared with the sha256 RECORDED at the time (R0540 bench_images.txt; R0543 bench_images_r0543.txt), so the loop closes on the sat images, not
#      only on rebuilds against each other. Rebuilds under ONE common name (r0544-ctl-f) are compared with cmp as in p1.
set -u
REPO=/home/francesco/projects/Aminds; OUT=/home/francesco/projects/r0544-r11-scratch/out; mkdir -p "$OUT"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export PATH="$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH"
X="$(mktemp -d /home/francesco/projects/r0544-r11-scratch/clone.XXXXXX)"; trap 'rm -rf "$X"' EXIT
declare -A DISK=( [sota]="State of the Art (Spaceballs).adf" [capr]="Capricorn One (Cydonia).adf" [wb13]="Wb13_1.adf" )
build() { # tag commit name key
  local d="$OUT/$1-$4"; rm -rf "$d"
  cmake -B "$d" -S "$X/$2/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$X/$2/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_KICKSTART_ROM=$ROM" \
    -DAMINDS_IMAGE_NAME="$3" "-DAMINDS_DISK_IMAGE=${DISK[$4]}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF > "$d.cfg.log" 2>&1 || { echo "cfg fail $d"; exit 2; }
  cmake --build "$d" -j4 > "$d.build.log" 2>&1 || { echo "build fail $d"; exit 2; }
}
git clone -q --no-hardlinks --no-checkout "$REPO" "$X/f" && git -C "$X/f" checkout -q --detach 90ec97ed82a558c415b5475ac0f03d8dc5ae9f33 || exit 2
git clone -q --no-hardlinks --no-checkout "$REPO" "$X/s" && git -C "$X/s" checkout -q --detach 6c5b1c340c5b3fb5eceea16b057f793d0a5a4aab || exit 2
for k in sota capr wb13; do
  build forig f r0540-bench-f $k; build sorig s r0543-bench-s $k
  build fcom  f r0544-ctl-f   $k; build scom  s r0544-ctl-f   $k
done
rec40() { awk -v b="$1" -F'|' '$4 ~ b {gsub(/[` ]/,"",$6); print $6}' "$REPO/releases/R0540_Cores_Allocation/tests/target/bench_images.txt"; }
echo "--- (a) common name r0544-ctl-f: F rebuild against S rebuild (cmp)"
for k in sota capr wb13; do for f in kernel8.img aminds_rpi4_boot.elf; do
  if cmp -s "$OUT/fcom-$k/$f" "$OUT/scom-$k/$f"; then echo "$k $f: IDENTICAL ($(stat -c %s "$OUT/fcom-$k/$f") bytes)"; else echo "$k $f: DIFFER"; fi; done; done
echo "--- (b) original names: rebuild sha256 against the RECORDED sha256 of the sat image"
declare -A F40=( [sota]="72519426127d9f6c19366bb0cc490c6ac29be3bbd0a6ff3e873f8fcf3da96c36" [capr]="8642d3808d77d8259fbdcd0dc31b9e658f543fc279c4f67da5c06b4890958232" [wb13]="f98c3837c6b72dde59eeba483d3de93e76bffe064a926085379bdd72ad681a10" )
declare -A S43=( [sota]="48e98688918bdd894b8dc7ea9b5558a4c58c00136f5f647987805b7945ce5456" [capr]="ba337db368fec8724eab73a15bc7af25b6f403f739227a0bb31e0c382114f01e" [wb13]="58483cb120db974c8c8c2610ea414e0013ac14acadc9509db95bc16fa4f484d5" )
for k in sota capr wb13; do
  g=$(sha256sum "$OUT/forig-$k/kernel8.img" | cut -d' ' -f1); [ "$g" = "${F40[$k]}" ] && echo "F $k kernel8.img: MATCHES the recorded R0540 sha256 ($g)" || echo "F $k kernel8.img: DIFFERS: rebuilt $g, recorded ${F40[$k]}"
  g=$(sha256sum "$OUT/sorig-$k/kernel8.img" | cut -d' ' -f1); [ "$g" = "${S43[$k]}" ] && echo "S $k kernel8.img: MATCHES the recorded R0543 sha256 ($g)" || echo "S $k kernel8.img: DIFFERS: rebuilt $g, recorded ${S43[$k]}"
done
