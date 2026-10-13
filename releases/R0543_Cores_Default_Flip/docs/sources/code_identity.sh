#!/usr/bin/env bash
# R0543 Gate 0 (G0 section 3.4) - THE CORES CODE OF IMAGE C IS THE CODE THAT WAS SAT IN IMAGES H AND K.
#   usage: bash code_identity.sh <C.elf> <H.elf> <K.elf>      (the three built from ONE tree with the same configure line; see G0 3.4)
# For each function it prints the md5 of the disassembly text with the address column removed and every branch/data target reduced to its
# symbol (a "<sym+0x..>" operand loses its offset: a data symbol at another place in a link is not a change of code), IMMEDIATES KEPT. A function
# that is the same in C, H and K prints the same eight hex digits three times. Exit 0 always (it measures; the reading is in the document).
set -u
export PATH="${RPI4_TOOLCHAIN_BIN:-$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}:$PATH"
C="${1:?C.elf}"; H="${2:?H.elf}"; K="${3:?K.elf}"
T="$(mktemp -d "${TMPDIR:-/tmp}/r0543_ci.XXXXXX")"; trap 'rm -rf "$T"' EXIT
for p in "C:$C" "H:$H" "K:$K"; do aarch64-none-elf-objdump -d --no-show-raw-insn "${p#*:}" > "$T/${p%%:*}.dis"; done
fn() {  # fn <symbol> <image letter>
    awk -v f="<$1>:" '$2==f{p=1;next} p&&/^[0-9a-f]+ </{p=0} p' "$T/$2.dis" \
      | sed -E 's/^ *[0-9a-f]+:[[:space:]]*//; s/\b[0-9a-f]{5,8}\b <([^>+]*)(\+0x[0-9a-f]+)?>/<\1>/'
}
echo "image  exclusive-pair instructions (ldxr ldaxr stxr stlxr)   wfe"
for n in C H K; do printf '%s      %s                                              %s\n' "$n" "$(grep -cE '[[:space:]](ldxr|ldaxr|stxr|stlxr)[[:space:]]' "$T/$n.dis")" "$(grep -cE '[[:space:]]wfe[[:space:]]*$' "$T/$n.dis")"; done
echo "function (md5 of the normalised text / lines)  C  H  K"
for f in am_lock_take am_lock_try am_cores_worker_step am_cores_worker_run cores_spin.lto_priv.0 bus_den_hand_over.lto_priv.0 \
         den_take_merge_body.constprop.0 smp_den_worker smp_den_worker_main; do
    printf '%-40s' "$f"
    for n in C H K; do printf ' %s/%s' "$(fn "$f" "$n" | md5sum | cut -c1-8)" "$(fn "$f" "$n" | wc -l)"; done
    echo
done
