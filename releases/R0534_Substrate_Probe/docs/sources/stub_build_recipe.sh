#!/usr/bin/env bash
# R0534 — what a build of the pinned stub looks like, so that the board's dump
# of the low 512 bytes (specs/substrate_probe.md §3.4) has something to be
# compared with. NOTHING PRODUCED HERE IS COMMITTED (ADR-0073 S3: quoted,
# never copied); the sizes and hashes below are recorded in the Gate 0 record
# as facts about the build, not as the stub's content.
#
#   usage: stub_build_recipe.sh <armstub8.S> <outdir> [<toolchain-bin>]
# The recipe is the pinned Makefile's own (raspberrypi/tools 439b6198, lines
# `%8-gic.o`, `%8-gic.elf`, `%8-gic.tmp`, `%.bin`): -DGIC=1 -DBCM2711=1, linked
# with --section-start=.text=0, objcopy -O binary, padded to a multiple of 256.
set -eu
SRC=$1; OUT=$2
TB=${3:-$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}
mkdir -p "$OUT"; cp "$SRC" "$OUT/armstub8.S"; cd "$OUT"
build() {  # build <name> <defines...>
    n=$1; shift
    "$TB/aarch64-none-elf-gcc" "$@" -c armstub8.S -o "$n.o"
    "$TB/aarch64-none-elf-ld" --section-start=.text=0 "$n.o" -o "$n.elf"
    "$TB/aarch64-none-elf-objcopy" "$n.elf" -O binary "$n.tmp"
    dd if="$n.tmp" ibs=256 of="$n.bin" conv=sync 2>/dev/null
    printf '%-22s %4d bytes  sha256 %s\n' "$n.bin" "$(stat -c %s "$n.bin")" "$(sha256sum "$n.bin" | cut -d' ' -f1)"
}
build armstub8 
build armstub8-gic -DGIC=1 -DBCM2711=1
build armstub8-gic-highperi -DGIC=1 -DHIGH_PERI=1 -DBCM2711=1
