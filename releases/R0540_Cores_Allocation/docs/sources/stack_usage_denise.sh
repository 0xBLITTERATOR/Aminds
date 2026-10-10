#!/usr/bin/env bash
# R0540 Gate 0 - R-SMP-STACKSIZE: the static stack use of Denise's replay path, derived, not chosen.
# Compiles src/machine/am_denise.c with the board build's own flags (-O3 -mcpu=cortex-a72 -mgeneral-regs-only
# -ffreestanding -fno-builtin, src/hal/rpi4/CMakeLists.txt:49-77) plus -fstack-usage, into a scratch directory
# given as $1 (default: a mktemp directory), and prints the per-function frame sizes (GCC's .su file), the
# call targets that remain (objdump -dr) and the sizes of the record, the row and Denise's state from a host
# compile of the same headers. It writes nothing under the repository. NOT LTO: with -flto the replay's callees
# may be inlined into the caller, which only merges frames; the figure is a per-function bound, not a link-time one.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
TC="${AMINDS_TOOLCHAIN_BIN:-$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
CC="$TC/aarch64-none-elf-gcc"; OD="$TC/aarch64-none-elf-objdump"
OUT="${1:-$(mktemp -d)}"; mkdir -p "$OUT"
( cd "$OUT" && "$CC" -std=c17 -O3 -mcpu=cortex-a72 -mgeneral-regs-only -ffreestanding -fno-builtin -fstack-usage \
    -I"$ROOT/include" -c "$ROOT/src/machine/am_denise.c" -o den.o )
echo "== frame sizes (bytes), largest first =="
sort -t$'\t' -k2 -n -r "$OUT/den.su" | awk -F'\t' '{n=split($1,a,":"); printf "%s %s %s\n", a[n], $2, $3}' | head -8
echo "== call targets left in the object (bl/b to a symbol) =="
"$OD" -dr "$OUT/den.o" | awk '/R_AARCH64_(CALL26|JUMP26)/ {print $NF}' | sort | uniq -c
( cd "$OUT" && "$CC" -std=c17 -O3 -mcpu=cortex-a72 -mgeneral-regs-only -ffreestanding -fno-builtin -fstack-usage \
    -I"$ROOT/include" -c "$ROOT/src/hal/rpi4/freestanding.c" -o fs.o )
echo "== the two libc leaves the replay calls (src/hal/rpi4/freestanding.c) =="
grep -E ':(memset|memcpy)	' "$OUT/fs.su" | awk -F'\t' '{n=split($1,a,":"); printf "%s %s %s\n", a[n], $2, $3}'
cat > "$OUT/sz.c" <<'EOC'
#include <stdio.h>
#include "aminds/am_denise.h"
int main(void){ printf("sizeof am_den_record_t %zu\nsizeof am_den_row_t %zu\nsizeof am_denise_t %zu\n",
  sizeof(am_den_record_t), sizeof(am_den_row_t), sizeof(am_denise_t)); return 0; }
EOC
gcc -std=c11 -I"$ROOT/include" "$OUT/sz.c" -o "$OUT/sz" && "$OUT/sz"
