#!/usr/bin/env bash
# R0532 T-MEMCPY runner.  usage: run_memcpy.sh <freestanding.c> <outdir> [variant ...]
# variants: host (host gcc, the board's flags where the compiler takes them), ubsan (host gcc, -fsanitize=alignment, no recover),
#           cross (the board's cross-compiler, -O3 -mcpu=cortex-a72 -flto -ffat-lto-objects -mgeneral-regs-only, LTO sections stripped,
#           linked into the host test), crossstrict (cross + -mstrict-align).  Default: all four.  Exit 0 iff every variant passes.
# A mutant runner passes a modified COPY of freestanding.c.
set -u
SRC="$1"; O="$2"; shift 2
HERE=$(cd "$(dirname "$0")" && pwd)
TC=${RPI4_TOOLCHAIN_BIN:-/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}
RN="-Dmemcpy=fs_memcpy -Dmemset=fs_memset -Dmemcmp=fs_memcmp -Dstrchr=fs_strchr -Dsnprintf=fs_snprintf"
mkdir -p "$O"
variants=("$@"); [ ${#variants[@]} = 0 ] && variants=(host ubsan cross crossstrict)
rc=0
for v in "${variants[@]}"; do
  obj="$O/fs_$v.o"; exe="$O/t_$v"
  case "$v" in
    host)  gcc -std=gnu11 -O3 -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns $RN -c "$SRC" -o "$obj" 2>"$O/$v.err" || { echo "$v: compile failed"; cat "$O/$v.err"; rc=1; continue; }
           gcc -O1 -o "$exe" "$HERE/test_freestanding_memcpy.c" "$obj" ;;
    ubsan) gcc -std=gnu11 -O3 -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns -fsanitize=alignment -fno-sanitize-recover=alignment $RN -c "$SRC" -o "$obj" 2>"$O/$v.err" || { echo "$v: compile failed"; cat "$O/$v.err"; rc=1; continue; }
           gcc -O1 -fsanitize=alignment -fno-sanitize-recover=alignment -o "$exe" "$HERE/test_freestanding_memcpy.c" "$obj" ;;
    cross|crossstrict)
           extra=""; [ "$v" = crossstrict ] && extra="-mstrict-align"
           "$TC/aarch64-none-elf-gcc" -std=c17 -O3 -mcpu=cortex-a72 -ffreestanding -fno-builtin -mgeneral-regs-only -fno-tree-loop-distribute-patterns -flto -ffat-lto-objects $extra $RN -c "$SRC" -o "$obj" 2>"$O/$v.err" || { echo "$v: compile failed"; cat "$O/$v.err"; rc=1; continue; }
           "$TC/aarch64-none-elf-objcopy" --remove-section '.gnu.lto_*' --remove-section '.gnu.debuglto_*' "$obj" "$obj.s" 2>/dev/null && mv "$obj.s" "$obj"
           gcc -O1 -o "$exe" "$HERE/test_freestanding_memcpy.c" "$obj" ;;
  esac
  [ -x "$exe" ] || { echo "$v: link failed"; rc=1; continue; }
  out=$("$exe" 2>&1); r=$?
  echo "$v: $(echo "$out" | tail -3 | tr '\n' ' ')[rc=$r]"
  [ $r = 0 ] || rc=1
done
exit $rc
