#!/usr/bin/env bash
# R0544 Gate 0 - every passage docs/gate0_research.md (and the Release Document) quotes from the Manifest, the Roadmap, an ADR, the state file,
# a frozen release's evidence, a board capture or the source tree must be CONTAINED in the file it names (R0460's rule, restated in R0535's and
# R0543's verify_quotes.sh headers: "A quotation that does not grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs
# of blanks -> one space; GATE0_RESEARCH_PROTOCOL A-iv-ter). This release quotes no Arm document: it states no new hardware mechanism.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
FAIL=0; N=0
flat_all() { tr '\n\t' '  ' < "$1" | tr -s ' '; }
checkr() {  # checkr <repo-relative file> <string>
    N=$((N+1))
    if [ ! -f "$ROOT/$1" ]; then echo "  [FAIL] $1 is missing"; FAIL=1; return; fi
    if flat_all "$ROOT/$1" | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""
    else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi
}
ROAD=Aminds_Strategic_Roadmap_v2.1.md
MAN=Aminds_Development_Manifest_v2.1.md
A79=docs/adr/0079-cores-allocation-and-schedule-contract.md
A72=docs/adr/0072-presentation-detached.md
A80=docs/adr/0080-denise-replay-on-core-1-cores-schedule.md
A81=docs/adr/0081-denise-replay-on-core-1-board-instruments.md
A82=docs/adr/0082-cores-default-flip.md
ST=COMPONENTS_ON_CORES_MILESTONE_STATE.md
R40G0=releases/R0540_Cores_Allocation/docs/gate0_research.md
R40G4=releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md
R42G4=releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md
R43=releases/R0543_Cores_Default_Flip/R0543_Cores_Default_Flip.md

echo "=== Roadmap v2.1 (Components on Cores, Independent Components, State of the Art) ==="
checkr $ROAD "Allocation is an implementation decision per release (Manifest §13.5), decided from the Reference's profiles and the barrier cost."
checkr $ROAD "Acceptance: the Oracle passes on host and board; the speedup is measured"
checkr $ROAD "against the Frozen Reference baseline — never as a host share converted."
checkr $ROAD "this milestone detaches what remains and hardens all four as worker candidates"
checkr $ROAD "capacity above real time, unpaced"
checkr $ROAD "paced, \`ratio\` never below 100"

echo "=== Manifest v2.1 ==="
checkr $MAN "no cross-core wait exists inside a line"
checkr $MAN "v2.1 says so plainly: the multicore headroom is bounded by the bus process's share of the line."
checkr $MAN "the allocation of processes to cores is decided per release from the per-line critical path"
checkr $MAN "(Spaceballs, 1992), *Capricorn One*, *Workbench 1.3*"
checkr $MAN "through a per-field hash stream over the UART, at a stated cost"
checkr $MAN "No release ships against the acceptance set without it."
checkr $MAN "1. Historical Fidelity — from v2.0, perceptual fidelity to the Frozen Reference at the scanline (§17.8)"
checkr $MAN "3. **Performance**"
checkr $MAN "One constraint stands above this order and is never traded against it: scanline determinism (§4.4)."

echo "=== ADR-0079 (allocation, E-PRES-FULL's expiry, the baseline rule) ==="
checkr $A79 "the next placement. It is chosen by R0541's write-side reading (presentation beside Denise if the 3,680-byte rows are costly to bring back"
checkr $A79 "everything else together is under 5 k cycles of 125 k; the barrier is not the limit (80-120 cycles a worker)"
checkr $A79 "waits for presentation on a core, which can flip by polling \`CNTPCT_EL0\` without a GIC"
checkr $A79 "is not built unless a placement needs an interrupt; none of the first does."
checkr $A79 "It is scheduled only if the tripwire reads \`T\` above about 90 k, or Francesco asks."
checkr $A79 "is read as \"by the milestone's closure\", not at its Gate 0"
checkr $A79 "(\"R paced: no speedup\")"
checkr $A79 "(\"F paced: floor\")"
checkr $A79 "the only option that gives a speedup on every title"
checkr $A79 "**Named, not decided:** the milestone's closing speedup sitting against D7's denominators."
checkr $A79 "two cold boots to 3,000 fields"

echo "=== ADR-0072 (presentation; E-PRES-FULL) and ADR-0080/0081/0082 ==="
checkr $A72 "on cores it would be a wait, which §17.3 forbids, so *Components on Cores* must replace it (R-PRES-FULL)"
checkr $A80 "lent only to \`bus_pres_push_row\`'s copy, on core 0"
checkr $A81 "a sitting of it is the milestone's closing speedup sitting, named not decided."
checkr $A82 "F reads \`ratio\` 100 (paced, \`late\` near 0) in every window of H on the three titles"
checkr $A82 "23.2 %, 19.2 % and 10.1 %"
checkr $A82 "Nothing merges to \`main\` before the sitting reads tier 1 (or tier 2 accepted by him)"
checkr $A82 "an adverse statement is a STOP with a finding, never a tier"
checkr $A82 "**No board-vs-host hash for C**"
checkr $A82 "**R-FQ-BOARD is not closed: it is re-homed as trigger-only**"
checkr $A82 "ADR-0081's board precedent is 45,210 = 199.2 lines"

echo "=== the state file ==="
checkr $ST "Francesco's decision 2026-10-02: wait for presentation on another core (*Components on Cores*)"
checkr $ST "E-PRES-FULL expires at *Components on Cores*"
checkr $ST "Offered, not scheduled (ADR-0079 D9, D10)."
checkr $ST "Stays OPEN, trigger-only (ADR-0079 D8: no GIC, no HAL-half placement unless a trigger fires)."
checkr $ST "the measurement R0533 Q7 asked for (\"misurare prima\") becomes an **optional release of *Components on Cores***"
checkr $ST "the Oracle passes on host and board; the speedup is measured"
checkr $ST "**MET, CLOSED.** Sitting (c) (2026-10-12) PASS, both readers"

echo "=== R0540 (the Reference baseline, the profiles) ==="
checkr $R40G0 "a machine faster than real time is held at 100 by the governor"
checkr $R40G0 "479 / 4,348 / 4,449 (*Workbench 1.3*)"
checkr $R40G0 "423 / 4,126 / 495 (*State of the Art* boot 1); 479 / 3,943 / 650 (*Capricorn One*)"
checkr $R40G0 "not worth a core for 0.4 % of a line"
checkr $R40G0 "0.5-0.65 k (4.4 k on *Workbench 1.3*: a drain cadence, not a model cost)"
checkr $R40G0 "59-75 k | none (Manifest v2.1: serial by nature)"
checkr $R40G0 "g3 (+ presentation) 76,775 (1.640); g4 (+ HAL halves) 76,432 (1.648)"
checkr $R40G0 "\`B̄\` 75,521.4"
checkr $R40G4 "Today's shipped machine runs at about 0.80 of the Reference's speed, on the board, where both are exact."
checkr $R40G4 "R 95.75 against F 76.50"
checkr $R40G4 "by 100 / 95.75 = 1.044 (computed)"
checkr $R40G4 "*Workbench 1.3* gives none (R paced in all 35 windows)"
checkr $R40G4 "The Reference itself reads \`ratio\` 95.75 there (\`T\` about 101,526 in t=185-195)"

echo "=== R0542 Gate 4 (sitting (b), sitting (c)) ==="
checkr $R42G4 "The H and W boots ran *State of the Art* (Spaceballs)"
checkr $R42G4 "moving Denise's replay to core 1 saves core 0 about 37 % of its line"
checkr $R42G4 "at least 15,800 cycles of margin (the highest window is 80,624.6)"
checkr $R42G4 "\`l1d\` per line 153.8 to 158.3 on P against 199.7 to 206.4 on S"
checkr $R42G4 "the merge wait \`mw\` 0 per window (182 / 174 in the \`t=200\` windows, 19,047 / 19,295 ticks)"
checkr $R42G4 "the wrap wait \`ww\` 108-111 counted per window with 2,224 to 4,035 ticks"
checkr $R42G4 "46,724 to 47,194 busy cycles"
checkr $R42G4 "**proved at depth 32** (138,175 full-queue waits, epsilon = 0)"
checkr $R42G4 "\`PASS over n fields\` and every \`[BF]\` equal (epsilon = 0 against the host)"
checkr $R42G4 "| 1 | 185 | **80,591.6** |"
checkr $R42G4 "| 2 | 200 | **77,619.1** |"

echo "=== R0543 (the release this one depends on) ==="
checkr $R43 "The milestone's closing speedup sitting against the Reference (ADR-0081 (xlix): \"named, not decided\")"
checkr $R43 "a later closing sitting could reuse with R0540's R captures"
checkr $R43 "I will not claim a Reference-based speedup from this sitting."
checkr $R43 "a tier 3 or a stop leaves the default OFF on \`main\`"

echo "=== source tree and captures (read in place) ==="
checkr src/hal/rpi4/main.c "pres_inline above 0 is R-PRES-FULL's trigger"
checkr releases/R0540_Cores_Allocation/tests/target/sitting_rule.out "ratio_R median 100 min 99 max 101; ratio_F median 82 min 80 max 103 (over the 31 common windows)"
checkr releases/R0540_Cores_Allocation/tests/target/sitting_rule.out "mean ratio over t=185-200 (the tripwire's phase; the speedup denominator of D7; D5's stop is absolute, class P's T <= 96,450, and uses no Reference denominator): R 95.75 F 76.50"
checkr releases/R0540_Cores_Allocation/tests/target/sitting_rule.out "no speedup figure: R paced in every common window"
checkr releases/R0540_Cores_Allocation/tests/target/sitting_rule.out "t=90 101/80 251/251"
checkr releases/R0540_Cores_Allocation/tests/target/sitting_rule.out "median speedup (new over Reference, ratio_F / ratio_R) over the 5 window(s) where both arms are exact: 0.800"
checkr releases/R0542_Denise_Core1_Board/tests/target/sitting_c/rule_c.out "window t=85 (recorded, not judged): valid; T_P = 71115.50"
checkr releases/R0540_Cores_Allocation/tests/target/02-f-sota.log "pres_inline=0 pres_peak=199/706"
checkr releases/R0542_Denise_Core1_Board/tests/target/sitting_c/c3-k-sota.log "pres_inline=0 pres_peak=200/706"
checkr releases/R0542_Denise_Core1_Board/tests/target/sitting_c/c1-k-capricorn.log "pres_inline=0 pres_peak=2/3"
checkr releases/R0540_Cores_Allocation/tests/target/06-f-wb13.log "pres_inline=0 pres_peak=1/3"
checkr releases/R0522_Board_Hash/docs/gate4_board_sitting.md "Bobble as \`joy.adf\`"
checkr releases/R0522_Board_Hash/docs/gate4_board_sitting.md "**17,702** (fields 0–17,701"
checkr src/hal/rpi4/CMakeLists.txt "set(AMINDS_DISK_IMAGE \"Wb13_1.adf\")"

echo "=== additions after drafting ==="
checkr $MAN "its internal work may be reordered by a release the Oracle passes"
checkr $ST "the Oracle at epsilon = 0 on the three titles"
checkr $A82 "is re-run on the host at Gate 4"
checkr $R40G0 "about 199 lines in one step on the first title, about one on the others"
checkr $A72 "it overflowed R0522's frozen 585-line test"
checkr $A72 "512 rows, 4,096 samples"
checkr $A79 "two builds in two fresh directories are byte-identical"
checkr $R43 "instruction-identical to H's"
checkr $R43 "stop, \`gate-deep-investigation\` for that finding, the default stays OFF"
checkr $R40G0 "g1 (Denise alone) 76,059 / \`uT\` 81,308"
checkr $R40G0 "**\`T\` 76,431.5, \`G\` 1.6477**"
checkr $ST "the board does not hold 100 % in play"
checkr $ST "R0518 measured +17.0 % host time against the Reference"

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; exit 0; else echo "A QUOTATION IS MISSING ($N checks)"; exit 1; fi
