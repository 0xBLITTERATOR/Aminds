#!/usr/bin/env bash
# R0544 Gate 1 - every passage docs/adr_0083.md and specs/cores_acceptance.md quote from a ratified text, a source file, a frozen release's evidence, Francesco's
# words or the prototype's output must be CONTAINED in the file it names (R0460's rule: "A quotation that does not grep is not a citation."). Matching is on FLATTENED
# text (newlines, tabs and runs of blanks -> one space). verify_quotes.sh (Gate 0, 98 checks) is unchanged and still passes; this script holds only what Gate 1 adds.
# Git facts are PINNED to commits (never HEAD). Nothing here carries ROM, ADF or firmware bytes.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="releases/R0544_Cores_Acceptance"
FAIL=0; N=0
flat_all() { tr '\n\t' '  ' < "$1" | tr -s ' '; }
checkr() {  # checkr <repo-relative file> <string>
    N=$((N+1))
    if [ ! -f "$ROOT/$1" ]; then echo "  [FAIL] $1 is missing"; FAIL=1; return; fi
    if flat_all "$ROOT/$1" | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""
    else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi
}
checkp() { checkr "$REL/docs/prototype/$1" "$2"; }
gitfact() {  # gitfact <description> <expected-output> <git args...>   (pinned: the caller passes commits)
    N=$((N+1)); local d="$1" want="$2"; shift 2
    local got; got="$(git -C "$ROOT" "$@" 2>&1)"
    if [ "$got" = "$want" ]; then echo "  [PASS] git: $d"; else echo "  [FAIL] git: $d: got '$got', want '$want'"; FAIL=1; fi
}
ROAD=Aminds_Strategic_Roadmap_v2.1.md
A72=docs/adr/0072-presentation-detached.md
A79=docs/adr/0079-cores-allocation-and-schedule-contract.md
A81=docs/adr/0081-denise-replay-on-core-1-board-instruments.md
A82=docs/adr/0082-cores-default-flip.md
ST=COMPONENTS_ON_CORES_MILESTONE_STATE.md
RD=$REL/R0544_Cores_Acceptance.md
R42S=releases/R0542_Denise_Core1_Board/specs/denise_core1_board.md
R42G4=releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md
R43G4=releases/R0543_Cores_Default_Flip/docs/gate4_board_sitting.md

echo "=== Francesco's words (the Release Document records them as received) ==="
checkr $RD "R0544: Q1 b; Q2 sì; Q3 a; Q4 confermo; Q5 b; Q6 a; Q7 a; Q8 a; Q9 sì, ADR-0083, Sonnet"
checkr $RD "R0510-B: riapri come R0546, prima della chiusura."
echo "=== the rule and its neighbours (ADR-0079) ==="
checkr $ROAD "the speedup is measured **in board units** against the Frozen Reference baseline"
checkr $A79 "**both exact:** speedup = \`ratio_F / ratio_R\`"
checkr $A79 "**R exact, F paced:** the speedup is a **floor**"
checkr $A79 "**R paced:** **no speedup is printed**"
checkr $A79 "**The layout lottery is not cancelled here**"
checkr $A79 "a floor where F is paced, no speedup where R is paced"
checkr $A79 "**Named, not decided:** the milestone's closing speedup sitting against D7's denominators."
checkr $A79 "two cold boots to 3,000 fields"
checkr $A79 "is read as \"by the milestone's closure\""
checkr $A79 "can flip by polling \`CNTPCT_EL0\` without a GIC"
checkr $A79 "is not built unless a placement needs an interrupt"
checkr $A79 "It is scheduled only if the tripwire reads \`T\` above about 90 k, or Francesco asks."
checkr $A79 "a point is about 1.0-1.3 % of a line"
checkr $A72 "on cores it would be a wait, which §17.3 forbids, so *Components on Cores* must replace it (R-PRES-FULL)"
checkr $A81 "a capture with fewer than 3,000 fields at 205 s"
checkr $A81 "its own sitting is the milestone's closing speedup sitting, ADR-0079 D11, named not decided"
checkr $A82 "Reference speedup is not claimed"
echo "=== the rulings extended to the new captures ==="
checkr $R42S "R0542 riga tagliata: a."
checkr $R42S "R0542 seduta b: D1 a, D2 ripeti, D3 b."
checkr $R42S "picocom's OWN text is not board output"
checkr tools/board_compare.sh "must not be a dirty build"
checkr tools/board_compare.sh "cut tail (power-off), not compared"
echo "=== frozen evidence ==="
checkr $R42G4 "77,609"
checkr $R42G4 "80,625"
checkr releases/R0540_Cores_Allocation/tests/target/sitting_rule.out "101526"
checkr releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md "95.75"
checkr $ST "Firmware R0540: lo stesso"
checkr $R43G4 "il firmware non è cambiato"
checkr $R43G4 "tearing uguale a prima, nessun peggioramento"
checkr $R43G4 "12,000 exact, 0 failed"
echo "=== the prototype's output ==="
checkp p1_speedup_reading.out "HEADLINE (heavy phase t=185-200, 4 windows, R exact and C paced in each): mean ratio R 95.75, C 100.00; FLOOR = mean_C / mean_R = 1.044"
checkp p1_speedup_reading.out "their median 1.053"
checkp p1_speedup_reading.out "t=90 101/100"
checkp p1_speedup_reading.out "speedup 0.990 F paced: floor"
checkp p1_speedup_reading.out "speedup 0.877 F paced: floor"
checkp p1_speedup_reading.out "HEADLINE: no speedup figure: R paced in every common window"
checkp p1_speedup_reading.out "READING: UNAMBIGUOUS"
checkp p1_speedup_reading.out "heavy phase t=185-200, (t, P, S): [(185, 76, 76), (190, 76, 76), (195, 76, 76), (200, 78, 78)]"
checkp p1_speedup_reading_2.out "capricorn heavy phase: mean R 383/4, mean C 100, floor 1.044 (400/383)"
checkp p1_control_identity.out "Stat kernel8.img: IDENTICAL (913188 bytes)"
checkp p1_control_identity.out "Wb13 aminds_rpi4_boot.elf: IDENTICAL (1054128 bytes)"
checkp p1_build_hash_images.out "HASH IMAGES OK"
checkp p1_build_hash_images.out "refexport_new --version is d5be7717cddf"
checkp p1_build_hash_images.out "check_den_worker.sh --selftest (18 mutants killed"
checkp p1_build_hash_images.out "941928"
checkp p1_build_hash_images.out "941896"
checkp p1_host_facts.out "3200 F lines"
echo "=== [rev 1.1] the prototype p2 (C5) and the Gate 2 review the conditions come from ==="
checkp p2_control_identity.out "capr kernel8.img: IDENTICAL (913180 bytes)"
checkp p2_control_identity.out "capr aminds_rpi4_boot.elf: IDENTICAL (1054168 bytes)"
checkp p2_control_identity.out "F capr kernel8.img: MATCHES the recorded R0540 sha256 (8642d3808d77d8259fbdcd0dc31b9e658f543fc279c4f67da5c06b4890958232)"
checkp p2_control_identity.out "S capr kernel8.img: MATCHES the recorded R0543 sha256 (ba337db368fec8724eab73a15bc7af25b6f403f739227a0bb31e0c382114f01e)"
checkp p2_control_identity.out "S wb13 kernel8.img: MATCHES the recorded R0543 sha256 (58483cb120db974c8c8c2610ea414e0013ac14acadc9509db95bc16fa4f484d5)"
checkr releases/R0540_Cores_Allocation/tests/target/bench_images.txt "8642d3808d77d8259fbdcd0dc31b9e658f543fc279c4f67da5c06b4890958232"
checkr releases/R0543_Cores_Default_Flip/tests/target/bench_images_r0543.txt "ba337db368fec8724eab73a15bc7af25b6f403f739227a0bb31e0c382114f01e"
checkr $REL/docs/gate2_review_attempt1.md "**PASS WITH CONDITIONS.**"
checkr $REL/docs/gate2_review_attempt1.md "The headline margin, 4.4 %, is **smaller than the lottery**"
checkr $REL/docs/gate2_review_attempt1.md "Not offering (c) is the one place where the page is not fully honest about his time."
checkr $REL/docs/gate0_research.md "is **at most 1.04 on one phase of one title"
checkr $REL/docs/gate0_research.md "[rev 1.1 annotation, 2026-10-15 (Gate 2 attempt 1, C2)"
echo "=== git facts, pinned to commits ==="
FLIP=f4a805f848dae732dac568e0045b410fc274576e; MAIN=d5be7717cddf15d8ac45f2d568f56e946342aae8; F40=90ec97ed82a558c415b5475ac0f03d8dc5ae9f33; S43=6c5b1c340c5b3fb5eceea16b057f793d0a5a4aab
gitfact "the flip commit's tree and main's agree on src include tools tests third_party reference (empty diff)" "" diff --stat $FLIP $MAIN -- src include tools tests third_party reference
gitfact "src/hal/rpi4/config.txt is the same at R0540's F commit and at main (empty diff)" "" diff --stat $F40 $MAIN -- src/hal/rpi4/config.txt
gitfact "R0540's F commit exists" "commit" cat-file -t $F40
gitfact "R0543's S commit exists" "commit" cat-file -t $S43
echo
[ "$FAIL" -eq 0 ] && echo "ALL QUOTATIONS PRESENT ($N checks)" || echo "A QUOTATION IS MISSING ($N checks)"
exit "$FAIL"
