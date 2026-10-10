#!/usr/bin/env bash
# R0540 Gate 1 PROTOTYPE (non-normative): the Reference board-image recipe, one image.
set -u
REPO=/home/francesco/projects/Aminds
W=/home/francesco/projects/Aminds/.claude/worktrees/r0540-g1
NAMED=40be259d
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export PATH="$(echo $HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-*/bin):$PATH"
rm -rf "$W"; mkdir -p "$W/tree"
echo "== 1. extract $NAMED"
git -C "$REPO" rev-parse "$NAMED^{commit}"
git -C "$REPO" archive "$NAMED" -- src include third_party tools firmware tests/execution/frozen | tar -x -C "$W/tree"
echo "== 2. patches (check, then apply; -p1 at the tree root)"
for p in R0530_level_latch R0531_last_sector; do
  sha256sum "$REPO/reference/corrections/$p.patch"
  ( cd "$W/tree" && patch -p1 --fuzz=0 --dry-run < "$REPO/reference/corrections/$p.patch" ) && echo "check $p ok" || { echo "check $p FAILED"; exit 2; }
  ( cd "$W/tree" && patch -p1 --fuzz=0 < "$REPO/reference/corrections/$p.patch" ) && echo "apply $p ok" || exit 2
done
echo "== 3. identity: diff -r against reference/"
diff -r "$W/tree/src/machine" "$REPO/reference/src/machine" | head -5; echo "diff -r src/machine rc=$?"
diff -r "$W/tree/include/aminds" "$REPO/reference/include/aminds"; echo "diff -r include/aminds rc=$?"
echo "file counts: $(find $W/tree/src/machine -type f | wc -l) / $(find $REPO/reference/src/machine -type f | wc -l); $(find $W/tree/include/aminds -type f | wc -l) / $(find $REPO/reference/include/aminds -type f | wc -l)"
echo "== 4. configure + build (sota)"
B="$W/build-r0540-r-sota"
cmake -B "$B" -S "$W/tree/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$W/tree/tools/rpi4-baremetal.toolchain.cmake" \
  -DAMINDS_KICKSTART_ROM="$ROM" -DAMINDS_IMAGE_NAME=r0540-bench-r -DAMINDS_DISK_IMAGE="State of the Art (Spaceballs).adf" \
  -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF > "$W/cfg.log" 2>&1; echo "configure rc=$?"
grep -n "R0449\|R0478\|secondary\|REFUSED" "$W/cfg.log" | head
cmake --build "$B" -j4 > "$W/build.log" 2>&1; echo "build rc=$?"
tail -3 "$W/build.log"
ls -l "$B/kernel8.img"; sha256sum "$B/kernel8.img"
echo "== 4b. a second build in a second fresh directory: same bytes?"
B2="$W/build-r0540-r-sota2"
cmake -B "$B2" -S "$W/tree/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$W/tree/tools/rpi4-baremetal.toolchain.cmake" \
  -DAMINDS_KICKSTART_ROM="$ROM" -DAMINDS_IMAGE_NAME=r0540-bench-r -DAMINDS_DISK_IMAGE="State of the Art (Spaceballs).adf" \
  -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF > "$W/cfg2.log" 2>&1 && cmake --build "$B2" -j4 > "$W/build2.log" 2>&1
sha256sum "$B/kernel8.img" "$B2/kernel8.img"
echo "== 4c. the boot-image check of the Reference-era tree on this image"
TC="$(echo $HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-*/bin)"
RPI4_OBJDUMP=$TC/aarch64-none-elf-objdump RPI4_NM=$TC/aarch64-none-elf-nm RPI4_READELF=$TC/aarch64-none-elf-readelf \
  bash "$W/tree/tools/check_rpi4_boot_image.sh" "$B/aminds_rpi4_boot.elf" "$B/kernel8.img" > "$W/boot_check.out" 2>&1
echo "boot image check: $(grep -c '\[PASS\]' $W/boot_check.out) PASS, $(grep -c '\[FAIL\]' $W/boot_check.out) FAIL"
echo "== 5. what the Reference-era HAL prints (from ITS OWN SOURCE, tree at the named commit + patches)"
echo "banner:";  grep -n 'Aminds IMAGE\|AMINDS_IMAGE_NAME);\|AMINDS_IMAGE_CONFIG);' "$W/tree/src/hal/rpi4/main.c" | head -5
echo "status-line field prints (guest.c, main.c):"
grep -n 'uart0_puts(" ratio=")\|uart0_puts(" max_step_cck=")\|uart0_puts("\[R0449 KS\] t=")\|uart0_puts(" aw: fields=")\|uart0_puts(" late=")\|uart0_puts(" throttled=0x")\|uart0_puts(" temp_mC=")' "$W/tree/src/hal/rpi4/guest.c" "$W/tree/src/hal/rpi4/main.c"
echo "no pmu: field in the Reference-era HAL (count of 'pmu:' in src/hal/rpi4 of the tree): $(grep -rn 'pmu: ' "$W/tree/src/hal/rpi4" | grep -c 'uart0_puts')"
echo "no smp token: $(grep -rn 'smp=' "$W/tree/src/hal/rpi4" | grep -c uart0_puts)"
echo "== 6. the image's own banner/status text (strings of the image, filtered; no ROM bytes)"
strings -a "$B/kernel8.img" | grep -n "^=== Aminds IMAGE\|^r0540-bench-r\|^layout=default\|R0449 KS\] t=\|^ ratio=\|^ max_step_cck=\| throttled=0x\|^ temp_mC=\| aw: fields=\|^ late=" | head -20
