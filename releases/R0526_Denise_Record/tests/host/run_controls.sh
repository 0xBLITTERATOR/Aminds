#!/bin/bash
# R0526 controls C-IMM and C-LEND, and T-SLOT's pin of existing behaviour (specs/denise_record.md Sec 7, Sec 8 item 4):
# test_denise_record_machine.c compiled with -DR0526_AGAINST_HEAD (only T-IMM, T-SLOT and T-LEND compile) against the
# HEAD archive (git archive b0e17550, built by build_tree.sh with the project's flags).
#   C-IMM   T-IMM must FAIL there: HEAD's replay writes its cursor into the closed record (F3), so a record snapshotted before the
#           consumers passed it differs from itself after, and the test-only continuation writes into the open record
#   C-LEND  T-LEND must FAIL there: HEAD's pop releases the slot before on_line is called (F2), so on_line sees ring_w - ring_r == 0
#   T-SLOT  must PASS there (a pin of behaviour that exists, not a control)
# Usage: run_controls.sh <repo-root> <work-dir>
set -u
ROOT="$(cd "$1" && pwd)"; WORK="$2"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASE_COMMIT="${R0526_BASE_COMMIT:-b0e17550}"
mkdir -p "$WORK/ctl_tree" "$WORK/ctl_build"; WORK="$(cd "$WORK" && pwd)"
[ -f "$WORK/ctl_tree/.extracted" ] || { (cd "$ROOT" && git archive "$BASE_COMMIT" src include tools) | tar -x -C "$WORK/ctl_tree" && touch "$WORK/ctl_tree/.extracted"; }
bash "$HERE/build_tree.sh" "$WORK/ctl_tree" "$WORK/ctl_build" || { echo "FAIL: HEAD did not build"; exit 2; }
cc -std=c17 -O2 -Wall -Wextra -Werror -DR0526_AGAINST_HEAD -I"$WORK/ctl_tree/include" -I"$HERE" "$HERE/test_denise_record_machine.c" "$WORK/ctl_build/libm.a" -o "$WORK/ctl_build/against_head" || { echo "FAIL: the test did not build against HEAD"; exit 2; }
"$WORK/ctl_build/against_head" > "$WORK/ctl_build/against_head.out" 2>&1
rc=$?
cat "$WORK/ctl_build/against_head.out"
section_fails() { awk -v h="$1" '/^T-[A-Z]+:/ { on = ($0 ~ "^" h ":") } on && /\[FAIL\]/ { n++ } END { print n + 0 }' "$WORK/ctl_build/against_head.out"; }
imm=$(section_fails T-IMM); slot=$(section_fails T-SLOT); lend=$(section_fails T-LEND)
echo
echo "against HEAD: T-IMM $imm failure(s), T-SLOT $slot, T-LEND $lend (exit $rc)"
BAD=0
[ "$imm" -ge 1 ] && echo "C-IMM as required: T-IMM FAILS against HEAD (F3 demonstrated: the test has power)" || { echo "C-IMM FAILED: T-IMM passes against HEAD"; BAD=1; }
[ "$lend" -ge 1 ] && echo "C-LEND as required: T-LEND FAILS against HEAD (F2 demonstrated: HEAD releases before the call)" || { echo "C-LEND FAILED: T-LEND passes against HEAD"; BAD=1; }
[ "$slot" -eq 0 ] && echo "T-SLOT as required: passes against HEAD (a pin of existing behaviour)" || { echo "T-SLOT FAILED against HEAD"; BAD=1; }
exit $BAD
