#!/usr/bin/env bash
# R0543 Gate 0 - every passage docs/gate0_research.md (and the Release Document) quotes from an Arm document, the Manifest, the Roadmap, an ADR, a
# state file or a frozen release's evidence must be CONTAINED in a committed excerpt or in the file it names (R0460's rule, restated in R0535's
# verify_quotes.sh header: "A quotation that does not grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of blanks
# -> one space; GATE0_RESEARCH_PROTOCOL A-iv-ter), with the excerpts' '#' header lines stripped first, so an excerpt check can only pass on the
# source's words. This directory's two DDI 0487 M.d excerpts are short cuts of pdfminer extractions of the PDF held at
# /home/francesco/aminds-sources/ddi0487/ (outside the repository); the A72 TRM excerpts are R0533's and R0536's, read in place.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
FAIL=0; N=0
flat() { LC_ALL=C /bin/grep -a -v '^#' "$1" | tr '\n\t' '  ' | tr -s ' '; }
flat_all() { tr '\n\t' '  ' < "$1" | tr -s ' '; }
check() {  # check <excerpt file in this directory> <string>
    N=$((N+1))
    if flat "$HERE/$1" | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""
    else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi
}
checkr() {  # checkr <repo-relative file> <string>
    N=$((N+1))
    if [ ! -f "$ROOT/$1" ]; then echo "  [FAIL] $1 is missing"; FAIL=1; return; fi
    if flat_all "$ROOT/$1" | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""
    else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi
}
# [Amended by ADR-0082 (R0543, Gate 3), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."): a quotation of SOURCE that the flip itself changes (the option's default line;
# the boot-image check's old .bss rule) can no longer be read from the working tree, which now holds the flip; it is read from the BASE commit's blob (checkb,
# below), the tree the Gate 0 and Gate 1 documents quoted. The quotation strings are unchanged.
checkb() {  # checkb <repo-relative file> <string>: the file as it was BEFORE the flip (the blob of tests/host/base_commit.txt)
    N=$((N+1))
    local bc; bc="$(cat "$ROOT/releases/R0543_Cores_Default_Flip/tests/host/base_commit.txt")"
    if ! git -C "$ROOT" cat-file -e "${bc}:$1" 2>/dev/null; then echo "  [FAIL] $1 is not in the base commit ${bc:0:8}"; FAIL=1; return; fi
    if git -C "$ROOT" show "${bc}:$1" | tr '\n\t' '  ' | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1 (base ${bc:0:8}): \"$2\""
    else echo "  [FAIL] $1 (base ${bc:0:8}) does NOT contain: \"$2\""; FAIL=1; fi
}
checkx() {  # checkx <repo-relative excerpt file with '#' header lines> <string>
    N=$((N+1))
    if [ ! -f "$ROOT/$1" ]; then echo "  [FAIL] $1 is missing"; FAIL=1; return; fi
    if flat "$ROOT/$1" | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""
    else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi
}

echo "=== S5 DDI 0487 M.d (this release's excerpts: D24.2.83, B2.12.2) ==="
F=ddi0487_md_d24_2_83_isar0_atomic.txt
check $F "Atomic, bits [23:20] Indicates support for Atomic instructions in AArch64 state."
check $F "No Atomic instructions implemented."
check $F "LDADD, LDCLR, LDEOR, LDSET, LDSMAX, LDSMIN, LDUMAX, LDUMIN, CAS, CASP, and SWP instructions implemented."
check $F "From Armv8.1, the value 0b0000 is not permitted."
F=ddi0487_md_b2_12_2_global_monitor.txt
check $F "Any successful write to the marked block by any other observer in the shareability domain of the memory location is guaranteed to clear the marking."
check $F "Non-cacheable memory, or memory treated as Non-cacheable, in an implementation that does support hardware cache coherency."
check $F "Some system implementations might not implement this functionality for all locations of memory."

echo "=== S1 Cortex-A72 TRM r0p3 (R0536's and R0533's excerpts, read in place) ==="
checkx releases/R0536_Barrier_Instrument/docs/sources/a72_trm_r0p3_id_aa64isar0.txt "Table 4-34 ID_AA64ISAR0_EL1 bit assignments Bits Name Function [63:20] - Reserved, RES0."
checkx releases/R0533_SMP_Substrate_Gate0/docs/sources/a72_trm_r0p3_l1_coherence_sync.txt "function is handled in the L1 cache using the cache coherence information."

echo "=== Manifest v2.1 (read in place) ==="
M=Aminds_Development_Manifest_v2.1.md
checkr $M "every scanline's **published state** (§17.3) is identical between runs — whatever cores executed the line's processes, in whatever order."
checkr $M "AI agents must not independently modify: - core architecture; - repository structure; - development philosophy; - hardware abstraction boundaries."
checkr $M "Architectural modifications require explicit human approval."
checkr $M "When information is uncertain, it must trigger investigation against Authorized Technical Ground Truth, not speculation."
checkr $M "Changes should be limited to the smallest scope required to achieve the intended result."
checkr $M "One constraint stands above this order and is never traded against it: scanline determinism (§4.4)."
checkr $M "3. **Performance**"
checkr $M "No release ships against the acceptance set without it."
checkr $M "**Under v2.1 the machine's stated error bound is zero**"

echo "=== Roadmap v2.1 (read in place) ==="
R=Aminds_Strategic_Roadmap_v2.1.md
checkr $R "**every step passes the Reference build's host verification and a board benchmark before it ships**"
checkr $R "Acceptance: the Oracle passes on host and board; the speedup is measured **in board units** against the Frozen Reference baseline"

echo "=== The gate protocol (read in place) ==="
P=docs/guides/CONCURRENT_RELEASE_PROTOCOL.md
checkr $P "A release escalates away from the Sonnet default ONLY when Gate 0's own dependency analysis concludes the release introduces genuinely new architecture or new CPU state"
checkr $P "Gates 0, 1, and 5 stay on Sonnet even in an escalated release"
checkr $P "A model switch away from the Sonnet default is never inferred from a Gate's own content mid-Gate."

echo "=== The state file: the rows the flip meets (read in place) ==="
S=COMPONENTS_ON_CORES_MILESTONE_STATE.md
checkr $S "the cores schedule is behind a build option whose default is OFF until both R0541 sittings (D11 (b), (c)) pass; flipping it is a separate act with Francesco's decision (no unvalidated default on \`main\`)"
checkr $S "Francesco, 2026-10-13, verbatim: \"R0542: unisci a main al congelamento e accendi i core di default\""
checkr $S "\"R0543: sì, accensione come release separata.\""
checkr $S "the flip's own decision must promote the cores-view list to the OFF view"
checkr $S "**Trigger: the default flip (R-CORES-DEFAULT: the day the shipped image runs the cores schedule), a title or a harness with a step of 256 lines or more, or any change of the shipped depth.**"
checkr $S "Closure route: run on the board an input with a step of at least 255 lines (R0522's run B ROM, 585 lines, already used on the host)"
checkr $S "the shipped cores image (C) has never been booted on the board; *Workbench 1.3* has not run with cores on the board"
checkr $S "**R-GNG-TRIPWIRE MET, CLOSED; R-Q3-RETURN did not fire.**"
checkr $S "**Moved to R0542** (ADR-0080 D1.3)"
checkr $S "the declared-hunk pins (ADR-0078 D7.2): any edit of the four \`src/hal/rpi4\` files or \`check_smp_release.sh\` outside the hunks re-cuts and re-pins them"
checkr $S "**trigger: the first release that would have to modify the declared hunks**"
checkr $S "the lock's read-modify-write needs \`-mno-outline-atomics\` image-wide under \`-flto -nostdlib\`"
checkr $S "**a \`FATAL\` on a legal program** in R0541's host proof or in any sitting (a stop, not a repeat)"
checkr $S "Real-time on the board is Historical Fidelity: each release measures its cost"
checkr $S "Every step passes the Reference build's host verification and a board benchmark before it ships"

echo "=== The ADRs (read in place) ==="
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md "Flipping the default is a separate act, with Francesco's decision and the Roadmap's \"board benchmark before it ships\""
checkr docs/adr/0078-substrate-in-shipped-images.md "A build directory configured before R0539 keeps \`AMINDS_SMP:BOOL=OFF\` in its \`CMakeCache.txt\`"
checkr docs/adr/0078-substrate-in-shipped-images.md "**there is no in-image control for \"cores released\" against \"not released\"**"
checkr docs/adr/0078-substrate-in-shipped-images.md "**Four cold boots, one per (arm, title), in the order S F F S:**"
checkr docs/adr/0078-substrate-in-shipped-images.md "The session stops; builds the control **F'**"
checkr docs/adr/0078-substrate-in-shipped-images.md "**Tier 2, to Francesco, never accepted by the session:**"
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md "**A-Q2 = (a): ADR-0072 D9's closed inventory is amended, for the cores images, by declaration instead of by text**"
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md "Francesco accepted this knowingly as a change of the kind he refused at R0532 Q2b"

echo "=== R0542's Gate 4 evidence (read in place) ==="
G4=releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md
checkr $G4 "**SITTING (c)** (\`cores_sitting_rule.py c\`; second reader \`cores_sitting_rule_c2.sh\`) | **PASS**, both readers; eight *Capricorn One* windows VALID, \`T_P\` 77,609 to 80,625 cycles, all at or below 96,450"
checkr $G4 "moving Denise's replay to core 1 saves core 0 about 37 % of its line** (80.6 k against 127.3 k)"
checkr $G4 "**The first full-queue waits ever run on the board:** about 69,000 per boot, **138,175 in the two W boots**"
checkr $G4 "A1 Context 4 stands as written: the pair proves the wait's mechanism, its stop and its position on the board **at depth 32**, not at the shipped depth 256, which these titles never reach (R-FQ-BOARD, section 5)."
checkr $G4 "the worst replay on the board is **at least 1,300 times below Delta / 100**"
checkr $G4 "The K cell's \`k1=ok\` on every window of every boot."
checkr $G4 "the shipped cores image (C) has never been booted on the board (the sittings booted H, W and K)"
checkr $G4 "an intact capture to 220 s of a K image is one more data point, not a closure."

echo "=== R0540's Gate 4 evidence (read in place) ==="
G40=releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md
checkr $G40 "**Today's shipped machine runs at about 0.80 of the Reference's speed, on the board, where both are exact.**"
checkr $G40 "**mean \`ratio\` over t=185-200** (the tripwire's phase; 4 windows) | **95.75** | **76.50**"
checkr $G40 "| \`ratio\` median (min-max), 35 windows | **100** (100-100) | **93** (89-94) |"
checkr $G40 "that Workbench's desktop appeared on the screen is Francesco's report, \"test eseguito come previsto\", not a thing a capture shows."

echo "=== R0531's board repeat (the write test; read in place) ==="
G31=releases/R0531_Lost_Sector/docs/gate4_board_sitting.md
checkr $G31 "\`dirs=33 errors=0 unref=0 bmx=0\`; T1 ... T10 present at blocks 1584-1593"
checkr $G31 "\`t=255s gen=26 wt_commits=26 wt_sectors=26 wt_failures=0 wt_long_stops=0 pres_inline=0\`"
checkr $G31 "the Workbench reached its desktop (Francesco: \"il workbench è ripartito correttamente\"); \`gen=0\` and \`wt_commits=0\` on all 26 status lines (t = 5 ... 130 s)"

echo "=== R0539's sitting rule and its reading (read in place) ==="
checkr releases/R0539_SMP_Flip/tests/host/flip_sitting_rule.py "adverse = dR < -1.0 or dC > 2.0; tier1 = |dR| <= 1.0 and |dC| <= 2.0"
checkr releases/R0539_SMP_Flip/docs/gate4_board_sitting.md "TIER 1"

echo "=== The code the flip touches (read in place) ==="
checkb src/hal/rpi4/CMakeLists.txt "option(AMINDS_SMP_CORES \"R0542 (ADR-0081 D6): Denise's replay on core 1 - the machine built with AM_CORES, core 1 running the worker (needs AMINDS_SMP and AMINDS_KICKSTART_ROM; OFF = byte-identical images)\" OFF)"
checkr src/hal/rpi4/CMakeLists.txt "R0542: AMINDS_SMP_CORES=ON needs AMINDS_KICKSTART_ROM - the machine is driven on the cores schedule only in the Kickstart stage"
checkr src/hal/rpi4/CMakeLists.txt "add_compile_options(-mno-outline-atomics)"
checkr src/hal/rpi4/CMakeLists.txt "if(NOT _ks_sha STREQUAL AMINDS_KS_SHA256)"
checkr src/hal/rpi4/CMakeLists.txt "A different ROM is a different release's decision."
checkr src/hal/rpi4/guest.c "H, W and K, never image C"
checkb tools/check_rpi4_boot_image.sh "if [ \"\${BSS_SIZE}\" -ge 1400000 ] && [ \"\${BSS_SIZE}\" -lt 8388608 ]; then"
checkr tests/check_component_observation.sh "OFF (none defined; \$CORES_ON 0) is every default"
checkr tests/check_component_observation.sh "cores view is the UNION of every AM_CORES* macro"
checkr releases/R0528_Presentation/tests/host/synth_rom.h "run B's recipe: a delay, a multi-line blit, a delay, the 1024 x 64-word blit that holds one step across two field wraps (585 lines)"

echo "=== Further passages the research cites (read in place) ==="
checkr releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "46,724 to 47,194 busy cycles (1,682 to 1,699 ticks, about 31 us)"
checkr releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "A replay of 1 ms would be 54,000 ticks"
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "Delta = 100 ms, Delta_lock = 1 ms on the board"
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "**with the rule: long captures only when needed.**"
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "trigger: **a full-queue wait on any title**, or a Manifest revision"
checkr NEXT_BENCH_SITTING.md "Denise occupa il 43,6 % della riga in *State of the Art*, il 35,7 % in *Capricorn One* e il 40,4 % in *Workbench 1.3*"
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md "Image C is built and scanned, not sat (D6.4); a sitting of it is the milestone's closing speedup sitting, named not decided."
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md "Real in the H and W images only (K and C call it, before the start)"
checkr docs/adr/0078-substrate-in-shipped-images.md "R0460: about 6.3 % between images of one source"
checkr docs/adr/0078-substrate-in-shipped-images.md "outside tier 1, and either favourable, or adverse **and covered**"
checkr releases/R0541_Denise_Core1/docs/gate0_research.md "Adversarial delays** (4.8): the pthread worker delayed arbitrarily, deadline disabled, steps of 585 and 1,155+ lines, output equal to the serial run's."
checkr src/hal/rpi4/smp_den_worker.S "SMP_L_WAKES counts the wake (one load, add, store)."
checkr src/hal/rpi4/guest.c "#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)"
checkr src/hal/rpi4/guest.c "H, W and K, never image C"
checkr include/aminds/am_cores.h "#define AM_DEN_POOL 256u"
checkr include/aminds/am_cores.h "#define AM_DEN_DEPTH AM_DEN_POOL"
checkr src/machine/am_bus.c "bus->den_n != AM_DEN_DEPTH"
checkr src/machine/am_bus.c "unsigned next = (bus->den_open + 1u) % bus->den_n;"
checkr src/hal/rpi4/board_cores.c "FATAL cores-stall wait="
checkr tests/check_smp_flip.sh "no floating-point/SIMD instruction or register operand in disassembly (instruction columns)"
checkr tests/check_component_observation.sh "the full-queue wait count - the cores: block (H W K) and the field-end read (K)"
checkr releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md "126,908 (t=185-195), 123,654 (t=200), 107,167 (t=205)"
checkr releases/R0531_Lost_Sector/tests/host/adf_tools.py "walk"
checkr releases/R0522_Board_Hash/tests/host/test_board_method.c "run B"

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; exit 0; else echo "A QUOTATION IS MISSING ($N checks)"; exit 1; fi
