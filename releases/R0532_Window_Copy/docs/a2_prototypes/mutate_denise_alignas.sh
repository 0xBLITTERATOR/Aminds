#!/usr/bin/env bash
#
# R0532 ADR-0072 Amendment A2 (revision 2), Gate 2 finding B3 - THE DENISE STRUCTURE CHECK'S MEMBER PARSER, PROVED BY MUTATION.
# PROTOTYPE: moves to releases/R0532_Window_Copy/tests/host/ at Gate 3 (it is not in the main tree's tests/ before A2 is ratified).
#
#   0  the tree as given (D1 applied, parser amended) must PASS check (5)(9) over 53 fields.
#   M1 under D1, the reset line of den_line removed from am_denise_reset: the amended check must FAIL (5)(9).
#      (It is the finding's own mutant. With the pre-amendment parser the same mutated tree still PASSES, over 50 fields: the hole.)
#   M2 a member in a form the parser cannot read (__attribute__((aligned(16))) in front of the name) added to am_denise_t: the amended
#      check must FAIL (5)(9) on "declarations this check's parser could not read" - the next unreadable form is loud.
#   C1 control: the amended check over the tree BEFORE D1 (no _Alignas) must pass over the same 53 fields (the amendment is neutral there).
#
# Usage:  bash mutate_denise_alignas.sh <repo-root-with-D1> [<pre-amendment-script>] [<repo-root-before-D1>]
set -u
ROOT="$(cd "${1:?repo root with D1}" && pwd)"
OLD="${2:-}"
PRE="${3:-}"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0532_alignas.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
BAD=0
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }
fresh() {   # fresh <dest> <root>
    rm -rf "$1"; mkdir -p "$1/src" "$1/include" "$1/tests"
    cp -r "$2/src/machine" "$1/src/machine"; cp -r "$2/include/aminds" "$1/include/aminds"
    cp "$2/tests/check_denise_process_structure.sh" "$2/tests/check_blitter_structure.sh" "$1/tests/"
}
run5() { ( cd "$1" && bash "${2:-tests/check_denise_process_structure.sh}" 2>&1 | grep -E '\(5\)\(9\)' | head -1 ); }
edit() {   # edit <file> <old> <new>: literal, exactly once
    OLDS="$2" NEWS="$3" perl -0777 -i -pe 'BEGIN{$o=$ENV{OLDS};$n=$ENV{NEWS}} $c=()=/\Q$o\E/g; die "anchor found $c times: $o\n" if $c!=1; s/\Q$o\E/$n/' "$1" || die "anchor did not match in $1"
}

T="$WORK/t"
echo "== 0: the tree as given"
fresh "$T" "$ROOT"
r=$(run5 "$T"); echo "$r" | cut -c1-110
case "$r" in *"[PASS]"*"(53 fields)"*) echo "   ok";; *) echo "   *** the unmutated tree must PASS over 53 fields"; BAD=1;; esac

echo "== M1: den_line's reset line removed under D1"
fresh "$T" "$ROOT"
edit "$T/src/machine/am_denise.c" "den->den_line[0][i] = 0u; den->den_line[1][i] = 0u; " ""
r=$(run5 "$T"); echo "$r" | cut -c1-140
case "$r" in *"[FAIL]"*den_line*) echo "   KILLED";; *) echo "   *** M1 SURVIVED"; BAD=1;; esac
if [ -n "$OLD" ]; then
    r=$(run5 "$T" "$OLD" 2>&1); [ -z "$r" ] && { cp "$OLD" "$T/tests/old.sh"; r=$(run5 "$T" tests/old.sh); }
    echo "   the pre-amendment parser on the same mutated tree: $(echo "$r" | cut -c1-110)"
    case "$r" in *"[PASS]"*"(50 fields)"*) echo "   (confirmed: it PASSES over 50 fields - the hole B3 found)";; *) echo "   note: the pre-amendment parser did not behave as the finding recorded"; BAD=1;; esac
fi

echo "== M2: a member the parser cannot read"
fresh "$T" "$ROOT"
edit "$T/include/aminds/am_denise.h" "    uint8_t  den_sr_left;" "    uint8_t __attribute__((aligned(16))) zz_unreadable[4];
    uint8_t  den_sr_left;"
r=$(run5 "$T"); echo "$r" | cut -c1-200
case "$r" in *"[FAIL]"*"could not read"*) echo "   KILLED";; *) echo "   *** M2 SURVIVED"; BAD=1;; esac

if [ -n "$PRE" ]; then
    echo "== C1: the amended check over the tree before D1"
    fresh "$T" "$PRE"; cp "$ROOT/tests/check_denise_process_structure.sh" "$T/tests/"
    r=$(run5 "$T"); echo "$r" | cut -c1-110
    case "$r" in *"[PASS]"*"(53 fields)"*) echo "   ok";; *) echo "   *** the amended check must pass over 53 fields before D1"; BAD=1;; esac
fi
[ "$BAD" -eq 0 ] && echo "ALL AS EXPECTED" || echo "*** SOMETHING IS WRONG"
exit "$BAD"
