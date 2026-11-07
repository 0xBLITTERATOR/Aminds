#!/usr/bin/env bash
# R0552 Gate 0 (research): the K image on Spooky Town - R0542's tripwire instrument (ADR-0081 D6, D10), unchanged, with a different diskette.
# Usage: build_k_spooky.sh <commit>    (builds in /home/francesco/aminds-build/r0552-g0/, from a clean clone; the ROM is read in place)
#   K  spooky-k  -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON  disk spooky_town_fixed.adf (a configure-time name; the card holds a COPY)
# The flip core computes OFF (CORES_K is a deny term, ADR-0084 D8.2 refusal 16), so presentation is inline on core 0, as in R0542's K images.
set -euo pipefail
C="${1:?commit}"
B=/home/francesco/aminds-build/r0552-g0
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
mkdir -p "${B}"
[ -d "${B}/t" ] || git clone -q --no-hardlinks /home/francesco/projects/Aminds "${B}/t"
git -C "${B}/t" fetch -q origin && git -C "${B}/t" checkout -q "${C}"
[ -z "$(git -C "${B}/t" status --porcelain)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${B}/t"
cmake -B "${B}/k" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" \
      "-DAMINDS_KICKSTART_ROM=${ROM}" -DAMINDS_IMAGE_NAME=spooky-k -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf \
      -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON > "${B}/k.cfg.log" 2>&1
grep -q "R0542 cores: ON, K: ON" "${B}/k.cfg.log" || { echo "[FAIL] configure: K not on"; exit 2; }
grep -q "R0546 flip: OFF" "${B}/k.cfg.log" || { echo "[FAIL] configure: the flip core is not off"; exit 2; }
cmake --build "${B}/k" -j4 > "${B}/k.build.log" 2>&1
grep -qa " cores-k=on" "${B}/k/kernel8.img" || { echo "[FAIL] banner: no cores-k=on"; exit 2; }
grep -qa "disk=spooky_town_fixed.adf" "${B}/k/kernel8.img" || { echo "[FAIL] banner: wrong disk"; exit 2; }
sha256sum "${B}/k/kernel8.img"
