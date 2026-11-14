#!/usr/bin/env bash
# R0555 research (Roadmap section 6; never shipped): the two board images of the no-field-end-wait prototype (F8), Spooky Town.
#   K  r0555-knowrap  R0542's K instrument as R0553 built it (-DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON, VSYNC OFF)
#   F  r0555-fnowrap  the shipped configuration (flip core and cut ON by default)
# Both with -DCMAKE_C_FLAGS="-DR0555_LAZY=1 -DR0555_NOWRAP=1" from a tree carrying evidence/nowrap_prototype.patch.
# Usage: bash build_nowrap_images.sh <prototype tree> <out-dir>
set -u
T="$(cd "${1:?tree}" && pwd)"; OUT="${2:?out}"; mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
DISK=spooky_town_fixed.adf   # the NAME the board looks up in /aminds/disks/ (a full path is refused at load: the first build, 2026-11-08)
TCBIN="${RPI4_TOOLCHAIN_BIN:-$(ls -d /home/francesco/.local/opt/arm-gnu-toolchain-*/bin | head -1)}"
FAIL=0
build() {   # <dir> <name> [cmake args...]
    local dd="$OUT/$1" n="$2"; shift 2
    rm -f "$dd/CMakeCache.txt"
    cmake -B "$dd" -S "$T/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$T/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=$n" \
          "-DCMAKE_C_FLAGS=-DR0555_LAZY=1 -DR0555_NOWRAP=1${KALLP:+ -DR0555_KALLP=1}" "-DAMINDS_KICKSTART_ROM=$ROM" "-DAMINDS_DISK_IMAGE=$DISK" "$@" > "$dd.cfg.log" 2>&1 \
      && cmake --build "$dd" -j4 > "$dd.build.log" 2>&1 || { echo "  [FAIL] $n: $(grep -m1 -E 'error' "$dd.build.log" "$dd.cfg.log")"; FAIL=1; return 1; }
    "$TCBIN/aarch64-none-elf-nm" "$dd/aminds_rpi4_boot.elf" | grep -q " R5\.lto_priv" || { echo "  [FAIL] $n: the prototype's state (R5) not in the ELF"; FAIL=1; return 1; }
    grep -qaF -- "$n" "$dd/kernel8.img" || { echo "  [FAIL] $n: name not in the image"; FAIL=1; return 1; }
    if RPI4_READELF="$TCBIN/aarch64-none-elf-readelf" RPI4_NM="$TCBIN/aarch64-none-elf-nm" RPI4_OBJDUMP="$TCBIN/aarch64-none-elf-objdump" bash "$T/tools/check_rpi4_boot_image.sh" "$dd/aminds_rpi4_boot.elf" "$dd/kernel8.img" > "$dd.check.log" 2>&1 && ! grep -q '\[FAIL\]' "$dd.check.log"; then :; else echo "  [FAIL] $n: check_rpi4_boot_image.sh"; FAIL=1; return 1; fi
    echo "  [PASS] $n: the prototype state R5 in the ELF; $(grep -c '\[PASS\]' "$dd.check.log") boot-image checks PASS; kernel8.img $(stat -c %s "$dd/kernel8.img") bytes sha256 $(sha256sum "$dd/kernel8.img" | cut -c1-64)"
}
build k r0555-knowrap2 -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
build f r0555-fnowrap3
# C: the shipped configuration on Capricorn One (interlaced at t = 45-72): the presentation's parity and publication under path (a) (F12)
DISK_SPOOKY="$DISK"; DISK="Capricorn One (Cydonia).adf"
build c r0555-fnowrap3c
strings "$OUT/c/kernel8.img" | grep -qF "disk=${DISK}" || { echo "  [FAIL] c: the banner does not carry disk=$DISK"; FAIL=1; }
DISK="$DISK_SPOOKY"
# A: the K instrument with every interval P (R0555_KALLP): K's P -> S switch drains Denise inside the P interval and re-imposes the
# field-end wait path (a) removes (F10); this variant measures core 0's real pace under path (a). Built into its own directory.
KALLP=1
build a r0555-kallp -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
for a in k a; do grep -qa " cores-k=on" "$OUT/$a/kernel8.img" || { echo "  [FAIL] $a: no cores-k=on"; FAIL=1; }; done
for a in k f a; do strings "$OUT/$a/kernel8.img" | grep -qF "disk=${DISK}" || { echo "  [FAIL] $a: the banner does not carry disk=$DISK"; FAIL=1; }; done
exit $FAIL
