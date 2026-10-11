#!/usr/bin/env bash
# R0541 Gate 1 prototype P-FD (non-normative): how to keep C11 read-modify-write atomics linkable under the image's -nostdlib -flto
set -u
TC="$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin"
CC="$TC/aarch64-none-elf-gcc"; OD="$TC/aarch64-none-elf-objdump"
D="$(mktemp -d)"; trap 'rm -rf "$D"' EXIT; cd "$D"   # a scratch directory outside the repository
cat > lock.h <<'EOC'
#include <stdint.h>
#include <stdatomic.h>
typedef struct { _Alignas(128) _Atomic uint32_t w; } am_lock_t;
void am_lock_acquire(am_lock_t *l);
void am_lock_release(am_lock_t *l);
EOC
cat > use.c <<'EOC'
#include "lock.h"
am_lock_t g_lock; uint64_t g_acc;
void fold(uint64_t v){ am_lock_acquire(&g_lock); g_acc |= v; am_lock_release(&g_lock); }
void _start(void){ fold(1); for(;;); }
EOC
# V1: whole lock unit with -mno-outline-atomics (flag on the unit)
cat > lock_plain.c <<'EOC'
#include "lock.h"
void am_lock_acquire(am_lock_t *l){ while (atomic_exchange_explicit(&l->w, 1u, memory_order_acquire) != 0u) { } }
void am_lock_release(am_lock_t *l){ atomic_store_explicit(&l->w, 0u, memory_order_release); }
EOC
# V2: function attribute on the two functions, no flag
cat > lock_attr.c <<'EOC'
#include "lock.h"
__attribute__((target("no-outline-atomics"))) void am_lock_acquire(am_lock_t *l){ while (atomic_exchange_explicit(&l->w, 1u, memory_order_acquire) != 0u) { } }
void am_lock_release(am_lock_t *l){ atomic_store_explicit(&l->w, 0u, memory_order_release); }
EOC
# V3: Peterson's lock for exactly two parties: seq_cst loads/stores only (ldar/stlr), no read-modify-write
cat > lock_pet.c <<'EOC'
#include <stdint.h>
#include <stdatomic.h>
typedef struct { _Alignas(128) _Atomic uint32_t flag[2]; _Atomic uint32_t turn; } pet_t;
pet_t g_pet; uint64_t g_acc;
void pet_acquire(pet_t *l, unsigned me){ unsigned o = 1u - me;
  atomic_store_explicit(&l->flag[me], 1u, memory_order_seq_cst); atomic_store_explicit(&l->turn, o, memory_order_seq_cst);
  while (atomic_load_explicit(&l->flag[o], memory_order_seq_cst) != 0u && atomic_load_explicit(&l->turn, memory_order_seq_cst) == o) { } }
void pet_release(pet_t *l, unsigned me){ atomic_store_explicit(&l->flag[me], 0u, memory_order_release); }
void fold(uint64_t v){ pet_acquire(&g_pet, 1u); g_acc |= v; pet_release(&g_pet, 1u); }
void _start(void){ fold(1); for(;;); }
EOC
F="-std=c17 -O3 -mcpu=cortex-a72 -mgeneral-regs-only -ffreestanding -fno-builtin -flto"
L="-nostdlib -static -mcpu=cortex-a72 -O3 -flto -mgeneral-regs-only"
try() { local LINKX="${LINKX:-}"; # name, lockfile, lock flags
  local n="$1" lf="$2" fl="$3"
  echo "== $n =="
  "$CC" $F -c use.c -o use_$n.o && "$CC" $F $fl -c "$lf" -o lock_$n.o || { echo "compile FAILED"; return; }
  if "$CC" $L ${LINKX:-} use_$n.o lock_$n.o -o $n.elf >$n.log 2>&1; then echo "link: ok"; else echo "link: FAILED"; grep -o "undefined reference to .*" $n.log | sort -u; return; fi
  "$OD" -d $n.elf | awk '/^[0-9a-f]+ <[A-Za-z_]+>:/ {fn=$2} /bl\t|ldaxr|stlxr|stxr|ldxr|swp|cas|ldar|stlr/ {print fn, $3, $4, $5}' | sort -u
}
try plain lock_plain.c ""
LINKX="-mno-outline-atomics" try linkflag lock_plain.c ""
LINKX="-mno-outline-atomics" try attr_linkflag lock_attr.c ""
try unitflag lock_plain.c "-mno-outline-atomics"
try attr lock_attr.c ""
echo "== all TUs compiled with -mno-outline-atomics (and linked with it) =="
"$CC" $F -mno-outline-atomics -c use.c -o use_all.o && "$CC" $F -mno-outline-atomics -c lock_plain.c -o lock_all.o && \
 { "$CC" $L -mno-outline-atomics use_all.o lock_all.o -o all.elf >all.log 2>&1 && echo "link: ok" || { echo "link: FAILED"; grep -o "undefined reference to .*" all.log | sort -u; }; }
"$OD" -d all.elf 2>/dev/null | awk '/^[0-9a-f]+ <[A-Za-z_]+>:/ {fn=$2} /bl\t|ldaxr|stlxr|stxr|ldxr|swp|cas|ldar|stlr/ {print fn, $3, $4, $5}' | sort -u
echo "== LTO: only the CALLER's unit compiled with the flag =="
"$CC" $F -mno-outline-atomics -c use.c -o use_c.o && "$CC" $F -c lock_plain.c -o lock_c.o && { "$CC" $L use_c.o lock_c.o -o c.elf >c.log 2>&1 && echo "link: ok" || { echo "link: FAILED"; grep -o "undefined reference to .*" c.log | sort -u; }; }
echo "== LTO: only the LOCK's unit compiled with the flag, and the link line carries it =="
"$CC" $F -c use.c -o use_d.o && "$CC" $F -mno-outline-atomics -c lock_plain.c -o lock_d.o && { "$CC" $L -mno-outline-atomics use_d.o lock_d.o -o d.elf >d.log 2>&1 && echo "link: ok" || { echo "link: FAILED"; grep -o "undefined reference to .*" d.log | sort -u; }; }
echo "== all TUs, no LTO, with the flag =="
F2="-std=c17 -O3 -mcpu=cortex-a72 -mgeneral-regs-only -ffreestanding -fno-builtin -mno-outline-atomics"
"$CC" $F2 -c use.c -o use_n.o && "$CC" $F2 -c lock_plain.c -o lock_n.o && "$CC" -nostdlib -static -mcpu=cortex-a72 use_n.o lock_n.o -o n.elf >n.log 2>&1 && echo "link: ok" || { echo "link: FAILED"; head -3 n.log; }
echo "== pet (no RMW; single unit) =="
"$CC" $F -c lock_pet.c -o pet.o && "$CC" $L pet.o -o pet.elf >pet.log 2>&1 && echo "link: ok" || { echo "link: FAILED"; cat pet.log | head; }
"$OD" -d pet.elf | awk '/^[0-9a-f]+ <[A-Za-z_]+>:/ {fn=$2} /bl\t|ldaxr|stlxr|stxr|ldxr|swp|cas|ldar|stlr|dmb/ {print fn, $3, $4, $5}' | sort -u
