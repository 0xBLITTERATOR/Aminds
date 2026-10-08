#!/usr/bin/env bash
# R0532 specification 1.7 / section 7 item 5: the image sweep on a real board ELF. Lists every call of the memcpy family (the LTO clone
# memcpy.isra.0 included) by calling function, the size of the clone, and asserts that no call in kernel_main precedes kernel_main's own
# `msr sctlr_el1` (the inlined mmu_enable: the write that sets M, C and I). The tiered memcpy needs no MMU state (A1.D4), so this is a record,
# not a precondition; callers outside kernel_main are reached from it (their own call sites are listed so that this can be read).
#   usage: image_sweep.sh <image.elf>      env: RPI4_OBJDUMP, RPI4_NM (default: the 15.2.rel1 toolchain)
set -u
ELF="$1"
TC=/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin
OD="${RPI4_OBJDUMP:-$TC/aarch64-none-elf-objdump}"; NM="${RPI4_NM:-$TC/aarch64-none-elf-nm}"
dis=$(mktemp); trap 'rm -f "$dis"' EXIT
"$OD" -d "$ELF" > "$dis"
echo "family symbols:"; "$NM" -S "$ELF" | grep -E ' [Tt] memcpy(\.[A-Za-z0-9_.]+)?$'
echo "calls of the family, by caller:"
awk '/^[0-9a-f]+ <.*>:$/{fn=$2} /\tbl\t/ && /<memcpy(\.[A-Za-z0-9_.]+)?>/{print "  " fn, $1}' "$dis"
echo "the clone's body contains $(awk '/^[0-9a-f]+ <memcpy(\.[A-Za-z0-9_.]+)?>:$/,/^$/' "$dis" | grep -cP '\tbl\t') call instruction(s)"
msr=$(awk '/^[0-9a-f]+ <kernel_main>:$/{k=1} k && /msr\tsctlr_el1/{sub(":","",$1); print $1; exit}' "$dis")
echo "kernel_main's msr sctlr_el1 (mmu_enable inlined) at 0x$msr"
rc=0
for a in $(awk '/^[0-9a-f]+ <kernel_main>:$/{k=1;next} /^[0-9a-f]+ <.*>:$/{k=0} k && /\tbl\t/ && /<memcpy(\.[A-Za-z0-9_.]+)?>/{sub(":","",$1); print $1}' "$dis"); do
  if [ $((16#$a)) -lt $((16#$msr)) ]; then echo "  FINDING: a memcpy call at 0x$a precedes mmu_enable"; rc=1; else echo "  kernel_main's call at 0x$a follows mmu_enable"; fi
done
exit $rc
