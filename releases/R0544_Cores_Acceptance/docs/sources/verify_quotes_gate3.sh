#!/usr/bin/env bash
# R0544 Gate 3 - what the ratification and the tools add: Francesco's words as received, the annotation of each row of ADR-0083's Amends / Annotates table in the file it names,
# and the preview's printed figures. Every passage must be CONTAINED in the file it names (R0460's rule). Matching is on FLATTENED text. verify_quotes.sh (98) and
# verify_quotes_gate1.sh (65) are unchanged and still pass. Git facts are PINNED to commits (never HEAD). Nothing here carries ROM, ADF or firmware bytes.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="releases/R0544_Cores_Acceptance"
FAIL=0; N=0
flat_all() { tr '\n\t' '  ' < "$1" | tr -s ' '; }
checkr() {
    N=$((N+1))
    if [ ! -f "$ROOT/$1" ]; then echo "  [FAIL] $1 is missing"; FAIL=1; return; fi
    if flat_all "$ROOT/$1" | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""
    else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi
}
gitfact() {
    N=$((N+1)); local d="$1" want="$2"; shift 2
    local got; got="$(git -C "$ROOT" "$@" 2>&1)"
    if [ "$got" = "$want" ]; then echo "  [PASS] git: $d"; else echo "  [FAIL] git: $d: got '$got', want '$want'"; FAIL=1; fi
}
W='R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco.'
TAG='by ADR-0083 (R0544), RATIFIED by Francesco 2026-10-15 ("R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco.")'
A83=docs/adr/0083-cores-acceptance-reading.md
echo "=== Francesco's words, as received ==="
checkr $A83 "Ratified by Francesco on **2026-10-15**"
checkr $A83 "$W"
checkr $REL/docs/adr_history.md "$W"
checkr $REL/docs/adr_0083.md "SUPERSEDED"
echo "=== the answers resolved inline in ADR-0083 ==="
checkr $A83 "**A1 = (a): thresholds 1 / 2 / 5, with the stated limits.**"
checkr $A83 "**A2 = (a): one H boot each for *Capricorn One* and *Workbench 1.3*, with the D2 pass rule as written**"
checkr $A83 "**A3 = (a): E-PRES-FULL is weakened by annotation now"
checkr $A83 "**A4 = (b): R0544's acceptance sittings are deferred to R0546's final image.**"
checkr $A83 "**A5 = yes, as a block:**"
checkr $A83 "## Considered, not chosen"
echo "=== the Amends / Annotates rows, in the files they name ==="
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md "[Annotated $TAG.]** **Decided** (ADR-0083 D1, Amends row 1)"
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md "[Annotated $TAG.]** **Applied to image C** (ADR-0083 D1.2-D1.3, Amends row 2)"
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md "[Annotated $TAG.]** **Extended to the three titles** (ADR-0083 D2, Amends row 3)"
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md "[Annotated $TAG.]** **Reopened as R0546** (ADR-0083 D4.1, Amends row 7)"
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md "[Annotated $TAG.]** **Re-offered once, at the closure, which is now after R0546** (ADR-0083 D4.3, Amends row 8)"
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md "[Amended $TAG.]** **The reading \"by the milestone's closure\" is replaced** (ADR-0083 D3, Amends row 6)"
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md "[Annotated $TAG.]** **Decided** (ADR-0083 D1, A-Q2 (b), Amends row 4)"
checkr docs/adr/0082-cores-default-flip.md "[Annotated $TAG.]** **The Reference speedup is claimed by R0544's reading, nothing more** (ADR-0083 D1, Amends row 4)"
checkr docs/adr/0072-presentation-detached.md "[Annotated $TAG.]** **E-PRES-FULL's expiry is weakened** (ADR-0083 D3, Amends row 5; A3 (a): an annotation now, not an amendment of this text)"
checkr docs/adr/0072-presentation-detached.md "[Annotated $TAG.]** Expires **when presentation moves off core 0** (ADR-0083 D3, A3 (a))"
echo "=== the preview (a preview on the pre-R0546 image, not the acceptance reading) ==="
checkr $REL/tests/target/preview_reading_image_c.out "*** preview on the pre-R0546 image, not the acceptance reading (A4 b) ***"
checkr $REL/tests/target/preview_reading_image_c.out "FLOOR (at least) = mean_C / mean_R = 1.044"
checkr $REL/tests/target/preview_reading_image_c.out "HEADLINE (floors, at least): t=90 0.990, t=100 1.010, t=105 1.000"
checkr $REL/tests/target/preview_reading_image_c.out "no speedup figure: R paced in every common window"
checkr $REL/tests/target/preview_reading_image_c.out "READING: UNAMBIGUOUS - certifies ONLY \"no day-to-day drift detected\""
checkr $REL/tests/target/preview_reading_image_c_second.out "HEAVY capricorn mR=95.75 mC=100.00 floor=1.044 median=1.053"
echo "=== git facts, pinned ==="
gitfact "R0544's base (revision 1.1) is 0b77e35a" "0b77e35a62d6cdabe59035a3e1d0ae4dc7f74677" rev-parse 0b77e35a
gitfact "src include tools third_party reference are equal at f4a805f8 and 0b77e35a (C is the shipped machine)" "" diff f4a805f8 0b77e35a --stat -- src include tools third_party reference
gitfact "ADR-0082's ratification commit exists" "6c5b1c340c5b3fb5eceea16b057f793d0a5a4aab" rev-parse 6c5b1c34
echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; else echo "SOME QUOTATIONS MISSING ($N checks)"; exit 1; fi
