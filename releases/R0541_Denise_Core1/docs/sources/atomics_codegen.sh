#!/usr/bin/env bash
# R0541 Gate 0 - what the board's toolchain emits for C11 atomics (ADR-0079 D2.11: "Queue ordering is expressed with C11 atomics in
# src/machine") with the board build's own flags (-O3 -mcpu=cortex-a72 -mgeneral-regs-only -ffreestanding -fno-builtin; src/hal/rpi4/CMakeLists.txt:49-77),
# twice: default, and with -mno-outline-atomics; then the link of a read-modify-write atomic with the image's own -nostdlib
# (src/hal/rpi4/CMakeLists.txt:811). Scratch directory outside the repository; writes nothing under it.
set -eu
TC="${AMINDS_TOOLCHAIN_BIN:-$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
CC="$TC/aarch64-none-elf-gcc"; OD="$TC/aarch64-none-elf-objdump"; NM="$TC/aarch64-none-elf-nm"
OUT="$(mktemp -d)"; trap 'rm -rf "$OUT"' EXIT
cat > "$OUT/a.c" <<'EOC'
#include <stdint.h>
#include <stdatomic.h>
typedef struct { _Alignas(128) _Atomic uint64_t v; } cell_t;
cell_t g_pub, g_ack;
uint64_t load_acq(void){ return atomic_load_explicit(&g_pub.v, memory_order_acquire); }
void store_rel(uint64_t v){ atomic_store_explicit(&g_pub.v, v, memory_order_release); }
uint64_t fetch_add(void){ return atomic_fetch_add_explicit(&g_ack.v, 1, memory_order_acq_rel); }
int cas(_Atomic uint32_t *p, uint32_t e){ return atomic_compare_exchange_strong_explicit(p, &e, 1, memory_order_acquire, memory_order_relaxed); }
uint32_t xchg(_Atomic uint32_t *p){ return atomic_exchange_explicit(p, 1, memory_order_acquire); }
void unlock(_Atomic uint32_t *p){ atomic_store_explicit(p, 0, memory_order_release); }
EOC
F="-std=c17 -O3 -mcpu=cortex-a72 -mgeneral-regs-only -ffreestanding -fno-builtin"
for mode in "default" "-mno-outline-atomics"; do
  echo "== flags: $F $([ "$mode" = default ] || echo "$mode") =="
  if [ "$mode" = default ]; then "$CC" $F -c "$OUT/a.c" -o "$OUT/a.o"; else "$CC" $F $mode -c "$OUT/a.c" -o "$OUT/a.o"; fi
  "$OD" -d "$OUT/a.o" | awk '/^[0-9a-f]+ <[a-z_]+>:/ {fn=$2} /ldar|stlr|ldaxr|stlxr|stxr|ldxr|bl\t|casa|swpa|ldadd/ {print fn, $3, $4, $5}'
done
echo "== link of one exchange with the image's -nostdlib (no libgcc) =="
cat > "$OUT/l.c" <<'EOC'
#include <stdint.h>
#include <stdatomic.h>
_Atomic uint32_t x;
void _start(void){ (void)atomic_exchange_explicit(&x, 1, memory_order_acquire); for(;;); }
EOC
if "$CC" -std=c17 -O2 -mcpu=cortex-a72 -ffreestanding -nostdlib -mgeneral-regs-only -static "$OUT/l.c" -o "$OUT/l.elf" >"$OUT/l.log" 2>&1; then echo "link: ok"; else echo "link: FAILED"; grep -o "undefined reference to .*" "$OUT/l.log" | sort -u; fi
echo "== libgcc.a: who defines the LSE flag the helpers read =="
LG="$("$CC" -mcpu=cortex-a72 -print-libgcc-file-name)"
"$NM" -A "$LG" | grep "__aarch64_have_lse_atomics" | grep -v " U " | sed 's|.*/||'
