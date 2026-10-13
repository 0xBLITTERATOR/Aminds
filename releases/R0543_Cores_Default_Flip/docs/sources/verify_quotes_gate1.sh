#!/usr/bin/env bash
# R0543 Gate 1 - every passage docs/adr_0082.md and specs/cores_default_flip.md quote from a ratified text, a source file, a frozen release's
# evidence or the prototype's output must be CONTAINED in the file it names (R0460's rule: "A quotation that does not grep is not a citation.").
# Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one space; GATE0_RESEARCH_PROTOCOL A-iv-ter). verify_quotes.sh (Gate 0) is
# unchanged and still passes; this script holds only the quotations Gate 1 adds. Nothing here carries ROM, ADF or firmware bytes.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="releases/R0543_Cores_Default_Flip"
FAIL=0; N=0
flat_all() { tr '\n\t' '  ' < "$1" | tr -s ' '; }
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
checkp() {  # checkp <file in docs/prototype> <string>
    checkr "$REL/docs/prototype/$1" "$2"
}
A79=docs/adr/0079-cores-allocation-and-schedule-contract.md
A80=docs/adr/0080-denise-replay-on-core-1-cores-schedule.md
A81=docs/adr/0081-denise-replay-on-core-1-board-instruments.md
A78=docs/adr/0078-substrate-in-shipped-images.md
A72=docs/adr/0072-presentation-detached.md

echo "=== the ratified sentences the ADR annotates or amends (Amends / Annotates rows 1-12) ==="
checkr $A79 "The cores schedule is behind a build option whose default is OFF until both R0541 sittings (D11 (b), (c)) have passed"
checkr $A79 "Flipping the default is a separate act, with Francesco's decision and the Roadmap's"
checkr $A79 "no unvalidated default on \`main\`"
checkr $A81 "its own sitting is the milestone's closing speedup sitting, ADR-0079 D11, named not decided"
checkr $A81 "the eight default images"
checkr $A81 "byte-identical)"
checkr $A81 "(xlix)** Image C is built and scanned, not sat"
checkr $A80 "R0541 may be merged to \`main\` at its freeze"
checkr $A80 "with \`AM_CORES\` undefined, no image changes"
checkr $A80 "**Default: undefined (OFF).**"
checkr $A80 "**The default is flipped only by Francesco**, after both R0542 sittings pass"
checkr $A81 "**The default flip is never the session's**"
checkr $A81 "flipping it is a separate act of Francesco's after both sittings pass, with its own decision"
checkr $A81 "The OFF view - the default images, including the shipped one - is unchanged and still pinned by CS7"
checkr $A81 "the shipped 256 will never run that wait on these titles"
checkr $A81 "with the closure route (N11) and the default flip in its trigger"
checkr $A81 "\`AMINDS_SMP_CORES\` (default OFF; defines \`AM_CORES\`; requires \`AMINDS_SMP\`;"
checkr $A78 "**\`-DAMINDS_SMP=OFF\` is the pre-flip image, byte for byte** (D7.1)"
checkr $A78 "Every sitting recipe uses a fresh, named directory"
checkr $A78 "\`AMINDS_NO_MUSIC=ON\`, \`AMINDS_BRINGUP_STAGES=ON\` and the default \`AMINDS_VSYNC_*\` recipe build with the substrate"
checkr $A78 "**Both keep their refusal of the substrate**"
checkr $A78 "**Tier 1, PASS:** \`|dR| <= 1.0\` point **and** \`|dC| <= 2.0\` %"
checkr $A78 "outside tier 1, and either favourable, or adverse **and covered**"
checkr $A72 "R18 pins** that every \`m->\` path in \`guest_run_kickstart\` is on the list at its count and in its class"

echo "=== sources the ADR and the spec rely on ==="
checkr Aminds_Strategic_Roadmap_v2.1.md "every step passes the Reference build's host verification and a board benchmark before it ships"
checkr Aminds_Development_Manifest_v2.1.md "every scanline's **published state** (§17.3) is identical between runs"
checkr Aminds_Development_Manifest_v2.1.md "whatever cores executed the line's processes, in whatever order"
checkr Aminds_Development_Manifest_v2.1.md "an architectural decision modifies existing boundaries"
checkr CLAUDE.md "actual Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is"
checkr src/hal/rpi4/CMakeLists.txt "A different ROM is a different release's decision."
checkr src/hal/rpi4/CMakeLists.txt "string(APPEND _img_cfg \" smp-cores=on\")"
checkr src/hal/rpi4/CMakeLists.txt "message(STATUS \"R0542 cores: \${AMINDS_SMP_CORES}, K: \${AMINDS_CORES_K}, FORCE_WAIT: \${AMINDS_CORES_FORCE_WAIT}\")"
checkr src/hal/rpi4/CMakeLists.txt "a combination nobody sits is not offered"
checkb src/hal/rpi4/CMakeLists.txt "option(AMINDS_SMP_CORES \"R0542 (ADR-0081 D6): Denise's replay on core 1"
checkr src/hal/rpi4/main.c "_Static_assert(sizeof(am_machine_t) == 5060736u"
checkr src/hal/rpi4/main.c "_Static_assert(sizeof(am_machine_t) == 1486032u"
checkr tools/check_rpi4_boot_image.sh "am_machine_t is 1,311,416 bytes and ADR-0018's dispatch index is a"
checkb tools/check_rpi4_boot_image.sh "if [ \"\${BSS_SIZE}\" -ge 1400000 ] && [ \"\${BSS_SIZE}\" -lt 8388608 ]"
checkb tests/check_smp_barrier.sh "R0541_CCO_PIN = \"0a7f852124c469a80ea223f3cf59444669a2c7080b74e98b1c4000e3beb2b0eb\""
checkr tests/check_component_observation.sh "is every default"
checkr tests/check_component_observation.sh "image's configuration, whose preprocessed text"
checkr tests/check_component_observation.sh "cores view is the UNION of every AM_CORES* macro (H and W's AM_CORES_FRAME_HASH with K's AM_CORES_SWITCH), which no image has"
checkr tests/r0542_frozen_view.py "def pre_r0542(root, rel, data):"
checkr tests/check_cores_log_grammar.sh "Image C (smp-cores=on and none of the three)"
checkr tests/check_cores_log_grammar.sh "print no \` cores:\` field."
checkr releases/R0531_Lost_Sector/docs/gate4_board_sitting.md "\`dirs=33 errors=0 unref=0 bmx=0\`"
checkr releases/R0531_Lost_Sector/docs/gate4_board_sitting.md "(the strongest check)"
checkr releases/R0531_Lost_Sector/docs/gate4_board_sitting.md "\`t=255s gen=26 wt_commits=26 wt_sectors=26 wt_failures=0 wt_long_stops=0 pres_inline=0\`"
checkr releases/R0531_Lost_Sector/docs/gate4_board_sitting.md "e59b19eb1723f7853421ffb463f003e62ad7b5a536cb7d4183c72ef76d9b74b4"
checkr releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "\`T_P\` 77,609 to 80,625 cycles"
checkr releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "saves core 0 about 37 % of its line"
checkr releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "80.6 k against 127.3 k"
checkr releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "\`T_S\` = 123,636 to 127,517"
checkr releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "138,175"
checkr releases/R0542_Denise_Core1_Board/tests/host/mutate_observation_7c.sh "the mutant is KILLED when (7c) FAILs and rows (1)-(17) still PASS"
checkr releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule_b2.sh "R0542 seduta b: D1 a"
checkr releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule.py "R0542 riga tagliata: a."
checkr NEXT_BENCH_SITTING.md "Denise occupa il 43,6 % della riga in *State of the Art*, il 35,7 % in *Capricorn One* e il 40,4 % in *Workbench 1.3*"
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "or Francesco flips \`AMINDS_SMP_CORES\` to ON by default"
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "the first release that would have to modify the declared hunks"
checkr releases/R0536_Barrier_Instrument/tests/host/mutate_smp_bar.sh "shutil.copytree(os.path.join(ROOT, DECLDIR), os.path.join(T, DECLDIR))"

echo "=== Francesco's words, as the Release Document records them ==="
checkr $REL/R0543_Cores_Default_Flip.md "R0543: Q1 sì, solo l'immagine vera, le tre varianti spente; Q2 a; Q3 sì; Q4 accetto; Q5 otto avvii e i due facoltativi; Q6 sì, con 99 e 1.000; Q7 no, basta il confronto delle righe di stato; Q8 C; Q9 c; Q10 ADR-0082; Q11 fuori; Q12 sì, Sonnet."
checkr $REL/R0543_Cores_Default_Flip.md "R0542: unisci a main al congelamento e accendi i core di default"
checkr $REL/R0543_Cores_Default_Flip.md "R0543: sì, accensione come release separata."

echo "=== the prototype's outputs the ADR and the spec cite (docs/prototype/) ==="
checkp p1_matrix_flip.out "ks | rc=0 | R0542 cores: ON |"
checkp p1_matrix_flip.out "stale-dir (first without ROM, then with ROM, same directory) | rc=0 | R0542 cores: OFF"
checkp p1_matrix_flip.out "nomusic | rc=0 | R0542 cores: OFF |"
checkp p1_matrix_flip.out "bringup | rc=0 | R0542 cores: OFF |"
checkp p1_matrix_flip.out "vsyncprobe-on | rc=0 | R0542 cores: OFF |"
checkp p1_matrix_flip.out "bench-recipe-F | rc=0 | R0542 cores: ON |"
checkp p1_matrix_head.out "ks | rc=0 | R0542 cores: OFF |"
checkp p1_default_ks.out "cmp A B kernel8.img identical"
checkp p1_default_ks.out "cmp A B aminds_rpi4_boot.elf identical"
checkp p1_default_ks.out "cmp C0 D kernel8.img identical"
checkp p1_default_ks.out "A differs from C0 (as expected)"
checkp p1_identity_amended.out "IDENTITY OK"
checkp p1_bootimg_mutants.out "[PASS] .bss is 9075160 bytes (g_machine 5060736; bound [5060736, 11963312) )"
checkp p1_bootimg_mutants.out "[PASS] .bss is 5498824 bytes (g_machine 1486032; bound [1486032, 8388608) )"
checkp p1_bootimg_mutants.out "[FAIL] .bss is 9075160 bytes - expected roughly 1.4 MiB; is g_machine actually linked?"
checkp p1_bootimg_mutants.out "B g_machine.lto_priv.0"
checkp p1_co_c_view.out "R18 (a) x1 (2 paths at 3 sites"
checkp p1_co_c_view.out "R17: draining is named outside the listed functions: src/machine/am_machine.c:am_machine_cores_start, src/machine/am_machine.c:am_machine_cores_stop"
checkp p1_mut7c_on_flip.out "mutate_observation_7c: 8/8 killed"
checkp p1_mut7d.out "m1_widen_cores_block: 7c=PASS 7d=FAIL"
checkp p1_mut7d.out "m0_unmutated: 7c=PASS 7d=PASS"
checkp p1_frozen_checks_flip.out "== tests/check_smp_barrier.sh rc=0 PASS=19 FAIL=0 SKIP=1"
checkp p1_frozen_checks_flip.out "== tests/check_smp_flip.sh rc=0 PASS=10 FAIL=0 SKIP=0"
checkp p1_frozen_checks_head.out "== tests/check_component_observation.sh rc=0 PASS=19 FAIL=0 SKIP=0"
checkp p1_frozen_checks_flip.out "== tests/check_component_observation.sh rc=0 PASS=20 FAIL=0 SKIP=0"
checkp p1_grammar.out "[PASS] cores grammar: r0540-bench-f: cores image C, 37 status line(s)"
checkp p1_grammar.out "[FAIL] line 94: a cores: field in image C"
checkp p1_stale_runners.out "ModuleNotFoundError: No module named 'r0542_frozen_view'"
checkp p1_stale_runners.out "ERROR: the unmutated tree must pass first"
checkp p1_ratio_windows.out "saving needed for ratio>=99 at the worst window: 19.2 %"
checkp p1_ratio_windows.out "saving needed for ratio>=99 at the worst window: 23.2 %"
checkp p1_ratio_windows.out "saving needed for ratio>=99 at the worst window: 10.1 %"
checkp p1_ratio_windows.out "34.8 % (least favourable pairing)"

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; exit 0; else echo "A QUOTATION IS MISSING ($N checks)"; exit 1; fi
