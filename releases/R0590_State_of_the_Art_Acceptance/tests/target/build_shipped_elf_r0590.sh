#!/usr/bin/env bash
# build_shipped_elf_r0590.sh - R0590 Gate 3 (G6): the SHIPPED recipe at a commit, built only to keep its ELF (the U builder deletes its scratch) and to show it reproduces the shipped image's sha256.
#   bash build_shipped_elf_r0590.sh <commit> <out-dir> <build name, e.g. r0591-f> <shipped sha256>        nothing is written to /home/francesco/aminds-target-images; read-only on everything else
set -u
C="$(git rev-parse --verify "${1:?usage}^{commit}")" || exit 2; mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"; N="${3:?usage}"; SHA="${4:?usage}"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] not the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200 PATH="${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:${PATH}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0590_ship.XXXXXX")"; trap 'python3 -I -B -c "import os,shutil,sys
p=os.path.realpath(sys.argv[1])
(os.path.basename(p).startswith(\"r0590_ship.\") and os.path.isdir(p)) and shutil.rmtree(p)" "${X}"' EXIT
git -C "$(git rev-parse --show-toplevel)" archive "${C}" | tar -x -C "${X}" || exit 2
cmake -B "${X}/b" -S "${X}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${X}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${N}" -DAMINDS_DISK_IMAGE=Wb13_1.adf "-DAMINDS_KICKSTART_ROM=${ROM}" > "${OUT}/ship.cfg.log" 2>&1 || { echo "[FAIL] configure"; exit 1; }
nice -n 19 cmake --build "${X}/b" -j3 > "${OUT}/ship.build.log" 2>&1 || { echo "[FAIL] build"; exit 1; }
cp "${X}/b/aminds_rpi4_boot.elf" "${OUT}/aminds_rpi4_boot.elf"; cp "${X}/b/kernel8.img" "${OUT}/kernel8-shipped-rebuilt.img"
got="$(sha256sum "${OUT}/kernel8-shipped-rebuilt.img" | cut -d' ' -f1)"
[ "${got}" = "${SHA}" ] && echo "[PASS] the shipped recipe at ${C:0:12} as ${N} (Wb13_1.adf) reproduces ${SHA:0:16}...; its ELF is kept at ${OUT}/aminds_rpi4_boot.elf" || { echo "[FAIL] ${got} is not ${SHA}"; exit 1; }
