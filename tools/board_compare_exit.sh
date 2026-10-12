#!/usr/bin/env bash
#
# tools/board_compare_exit.sh CAPTURE ROM ADF - R0542, Gate 4 sitting (b), attempt 1 (2026-10-12): THE ONE COMMAND THAT PRODUCES WHAT THE SITTING READERS
# CONSUME. It runs tools/board_compare.sh with the same arguments, passes its output (stdout and stderr, in order) through unchanged, and writes one last line
#   EXIT <status>
# where <status> is board_compare.sh's own exit status. cores_sitting_rule.py b and cores_sitting_rule_b2.sh read the comparison output of each boot AND that
# line (a boot whose output has no EXIT line is a FAIL, never a guess), so the run sheet's command is
#   bash tools/board_compare_exit.sh <capture> <ROM> "<ADF>" > logs/<name>.cmp.out
# and nobody appends the line by hand (the first reading of sitting (b) did, and a hand-made line is a line the readers must trust). Environment
# (REFEXPORT_NEW, ORACLE, TMPDIR) is passed through to board_compare.sh. The wrapper's own exit status is board_compare.sh's.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
bash "${HERE}/board_compare.sh" "$@" 2>&1
rc=$?
echo "EXIT ${rc}"
exit "${rc}"
