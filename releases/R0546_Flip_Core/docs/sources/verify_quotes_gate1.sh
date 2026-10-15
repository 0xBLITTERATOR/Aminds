#!/usr/bin/env bash
# R0546 Gate 1 (revision 3, after Gate 2 attempt 2's FAIL) - every passage docs/adr_0084.md, specs/flip_core.md, docs/a_q1_domande.md and the Release Document's Gate 1 sections quote from the Manifest, an ADR,
# a frozen release's tool, the source tree or this Gate's prototype must be CONTAINED in the file it names (R0460's rule, restated in R0535's, R0543's, R0544's and this
# release's Gate 0 verify_quotes.sh: "A quotation that does not grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one
# space; markdown emphasis marks and backticks removed on both sides; GATE0_RESEARCH_PROTOCOL A-iv-ter).
#
# GIT FACTS ARE PINNED. Repository files are read with `git show <commit>:<path>`, never from the working tree, so later commits (the state file's R0546 row, this release's
# own files) cannot change what this script checks:
#   PIN  = 62c53946  main at Gate 1's start (R0546: Francesco's answers recorded)
#   PIN0 = d5be7717  main at Gate 0 (the commit Gate 0's verify_quotes.sh pins; it is an ancestor of PIN)
#   PIN2 = 17e97ae9  main at Gate 2 attempt 1 (the review's commit; a descendant of PIN)
#   PIN3 = 923f8588  main at Gate 2 attempt 2 (the review's commit; a descendant of PIN2; the working tree is read for this release's own files)
# This release's own files (docs/prototype/*, docs/sources/*) are read from the working tree. Gate 0's script is run first.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="$(cd "$HERE/../.." && pwd)"
PIN=62c53946
PIN0=d5be7717
PIN2=17e97ae9
PIN3=923f8588
FAIL=0; N=0
flat_stdin() { tr '\n\t' '  ' | tr -d '*`' | tr -s ' '; }
q() { printf '%s' "$1" | tr -d '*`' | tr -s ' '; }
checkp() {  # checkp <repo-relative file at PIN> <string>
    N=$((N+1))
    if ! git -C "$ROOT" cat-file -e "$PIN:$1" 2>/dev/null; then echo "  [FAIL] $PIN:$1 is missing"; FAIL=1; return; fi
    if git -C "$ROOT" show "$PIN:$1" | flat_stdin | LC_ALL=C /bin/grep -a -q -F -- "$(q "$2")"; then echo "  [PASS] $1: \"$2\""
    else echo "  [FAIL] $PIN:$1 does NOT contain: \"$2\""; FAIL=1; fi
}
checkw() {  # checkw <file relative to this release folder> <string>   (this release's own file, working tree)
    N=$((N+1))
    if [ ! -f "$REL/$1" ]; then echo "  [FAIL] $1 is missing"; FAIL=1; return; fi
    if flat_stdin < "$REL/$1" | LC_ALL=C /bin/grep -a -q -F -- "$(q "$2")"; then echo "  [PASS] $1: \"$2\""
    else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi
}
arith() {  # arith <description> <expression> <expected>
    N=$((N+1)); local got; got=$(( $2 ))
    if [ "$got" = "$3" ]; then echo "  [PASS] $1: $2 = $3"; else echo "  [FAIL] $1: $2 = $got, expected $3"; FAIL=1; fi
}
gitfact() {  # gitfact <description> <command...>
    N=$((N+1)); local d="$1"; shift
    if "$@" >/dev/null 2>&1; then echo "  [PASS] $d"; else echo "  [FAIL] $d"; FAIL=1; fi
}

MAN=Aminds_Development_Manifest_v2.1.md
A72=docs/adr/0072-presentation-detached.md
A73=docs/adr/0073-smp-substrate-sources.md
A79=docs/adr/0079-cores-allocation-and-schedule-contract.md
A81=docs/adr/0081-denise-replay-on-core-1-board-instruments.md
A82=docs/adr/0082-cores-default-flip.md
A83=docs/adr/0083-cores-acceptance-reading.md
HAL=src/hal/rpi4
R44=releases/R0544_Cores_Acceptance/tests

echo "=== git facts ==="
gitfact "PIN $PIN is a commit" git -C "$ROOT" cat-file -e "$PIN^{commit}"
gitfact "PIN0 $PIN0 is a commit and an ancestor of PIN" git -C "$ROOT" merge-base --is-ancestor "$PIN0" "$PIN"
gitfact "no tracked change under src, include, reference, tests, tools, docs/adr, CMakeLists.txt, the Manifest and the Roadmap since HEAD" \
    git -C "$ROOT" diff --quiet HEAD -- src include reference tests tools docs/adr CMakeLists.txt Aminds_Development_Manifest_v2.1.md Aminds_Strategic_Roadmap_v2.1.md
gitfact "no untracked file under src, include, reference, tests, tools, docs/adr" \
    test -z "$(git -C "$ROOT" ls-files --others --exclude-standard -- src include reference tests tools docs/adr)"
gitfact "no tracked change outside releases/R0546_Flip_Core since HEAD" \
    test -z "$(git -C "$ROOT" diff --name-only HEAD | grep -v '^releases/R0546_Flip_Core/')"
gitfact "HEAD is PIN or a descendant of it" git -C "$ROOT" merge-base --is-ancestor "$PIN" HEAD
gitfact "PIN2 $PIN2 is a commit and a descendant of PIN" git -C "$ROOT" merge-base --is-ancestor "$PIN" "$PIN2"
gitfact "HEAD is PIN2 or a descendant of it" git -C "$ROOT" merge-base --is-ancestor "$PIN2" HEAD
gitfact "PIN3 $PIN3 is a commit and a descendant of PIN2" git -C "$ROOT" merge-base --is-ancestor "$PIN2" "$PIN3"
gitfact "HEAD is PIN3 or a descendant of it" git -C "$ROOT" merge-base --is-ancestor "$PIN3" HEAD
gitfact "the Gate 2 review of attempt 1 is unchanged since PIN2 (it is not edited by a Gate 1 revision)" git -C "$ROOT" diff --quiet "$PIN2" -- releases/R0546_Flip_Core/docs/gate2_review_attempt1.md
gitfact "the Gate 2 review of attempt 2 is unchanged since PIN3 (it is not edited by a Gate 1 revision)" git -C "$ROOT" diff --quiet "$PIN3" -- releases/R0546_Flip_Core/docs/gate2_review_attempt2.md
gitfact "Gate 0's script still passes" bash "$HERE/verify_quotes.sh"

echo "=== Manifest v2.1 ==="
checkp $MAN "When information is uncertain, it must trigger investigation against Authorized Technical Ground Truth, not speculation."
checkp $MAN "A scanline whose published state differs between two runs is a defect and must be investigated."
checkp $MAN "run beside them from published state"
checkp $MAN "No cross-core wait inside a line."
checkp $MAN "Changes should be limited to the smallest scope required to achieve the intended result."

echo "=== ADR-0073, ADR-0079 (the rule set, the cells, the placement) ==="
checkp $A73 "the BCM2711 datasheet remains primary on how the SoC wires it"
checkp $A79 "Cores 2 and 3 stay in R0535's idle loop: no worker, no record, no cell."
checkp $A79 "W1 One worker. The amendment names Denise's replay only."
checkp $A79 "any other C on a secondary needs its own amendment"
checkp $A79 "Nothing else: not uart0_*, not mmu_*, not the framebuffer, audio or storage drivers."
checkp $A79 "no literal load of a UART, mailbox, PMU or interrupt-controller MMIO base"
checkp $A79 "W7 The rest of D8.2 stands for the worker: it never prints, never clears .bss, never runs mmu_enable, never sev, never unmasks an interrupt"
checkp $A79 "-mgeneral-regs-only stays (R0533 Q3)"
checkp $A79 "Every cell shared between cores has one writer, one named reader set and a stated ordering"
checkp $A79 "a cell is two 64-byte lines, 128-byte aligned, and both lines belong to one (writer, reader) pair"
checkp $A79 "waits for presentation on a core, which can flip by polling CNTPCT_EL0 without a GIC"
checkp $A79 "Secondaries never print, never call uart0_* or am_pmu_rpi4_*, never clear .bss, never run mmu_enable, never sev"

echo "=== ADR-0072 (the log, the marker, Form C, Q6, Q7) ==="
checkp $A72 "The drain stores a marker's lace/lof into the log (field_lace, field_lof) immediately before it calls on_frame"
checkp $A72 "decided 2026-10-06: HEAD's mix (Form H)"
checkp $A72 "Form C — one field per presented frame: the field work inside the sink's on_frame, in log order."
checkp $A72 "In case (a) — a RESET ending at a field's last clock — no on_frame is raised"
checkp $A72 "on cores it would be a wait, which §17.3 forbids, so Components on Cores must replace it (R-PRES-FULL)"
checkp $A72 "1,074 of State of the Art's 12,800 field wraps (8.4 %) fall in a step that goes on to deliver window rows of the new field"

echo "=== ADR-0081, ADR-0082, ADR-0083 ==="
checkp $A81 "and, in the whole image, nowhere else except the one ldaxr of dw_loop"
checkp $A82 "a directory first configured without the ROM stays OFF when the ROM is added later"
checkp $A82 "It merges to main at the freeze only if the sitting reads tier 1, or tier 2 accepted by Francesco"
checkp $A82 "Rule CD7"
checkp $A82 "leaves the default OFF on main (the previous image stays on the card) and the branch as evidence"
checkp $A83 "A flip-only placement is not off core 0"
checkp $A83 "Presentation is off core 0 when any consumer of the presentation log"
checkp $A83 "R0546 is the release expected to fire it"
checkp $A83 "the closing reading is repeated on the new image by the same rule"
checkp $A83 "an AMBIGUOUS reading is reported to Francesco and Q3 (b) is not run by the session"
checkp $A83 "the formal amendment of ADR-0072 Q4's text is made at R0546's Gate 0"
checkp $A83 "git diff f4a805f8 <commit> -- src include tools third_party reference"
checkp $A83 "The H images are not built at R0544: the recipe takes the commit as its parameter and R0546's final commit supplies it."
checkp $A82 "seven of R0541's eight images equal its baseline"
checkp $A82 "-DAMINDS_SMP_CORES=OFF is today's shipped image, byte for byte"

echo "=== the source tree at the pin ==="
checkp $HAL/smp_entry.S "cmp x21, #1"
checkp $HAL/smp_entry.S "b.eq smp_den_worker"
checkp $HAL/smp_entry.S "cores 2 and 3 keep the wfe loop below"
checkp $HAL/smp_layout.h "#define CTX_PUB 0"
checkp $HAL/am_fb_rpi4.c "#define MBOX_BASE (PERIPHERAL_BASE + 0xB880u)"
checkp $HAL/am_fb_rpi4.c "static int mbox_call(void)"
checkp $HAL/am_fb_rpi4.c "static volatile uint32_t g_mbox[MBOX_BUF_WORDS]"
checkp $HAL/am_fb_rpi4.c "g_wait_hook(g_wait_hook_ctx); /* R0447 boot 10: feed the audio FIFO while spinning */"
checkp $HAL/am_fb_rpi4.c "static void fb_clean_lines(uintptr_t addr, uintptr_t len)"
checkp $HAL/am_fb_rpi4.c "fb->double_buffered = (fb->virt_height >= 2u * fb->height) ? 1 : 0;"
checkp $HAL/am_fb_rpi4.c "static void fb_on_frame(void *ctx)"
checkp $HAL/am_fb_rpi4.c "bh_frame_end(); /* R0542 (ADR-0081 D8.4): the flag the stage tests after each step; [BF] is emitted there */"
checkp $HAL/am_fb_rpi4.c "#define TAG_SET_VSYNC 0x0004800Eu"
checkp $HAL/am_fb_rpi4.c "#define TAG_SET_VIRT_OFFSET 0x00048009u"
checkp $HAL/main.c "ks_storage_load((am_machine_t *)ctx);"
checkp $HAL/main.c "gov_prime();"
checkp $HAL/main.c "the worker's descriptor, filled IMMEDIATELY before the release by address-of expressions only"
checkp $HAL/main.c "smp_rpi4_release_all();     /* R0535 (ADR-0074 D2): cores 1-3, after mmu_enable and never before (I2) */"
checkp $HAL/main.c "uart0_puts(\" board-hash=on id=\" AM_BUILD_ID);"
checkp $HAL/main.c "#define AM_KS_FIELD_US 19967u"
checkp $HAL/main.c "vs_calibrate();"
checkp $HAL/main.c "vs_poll(); /* R0510-B: the deferred flip at the display's vblank, ~28,000 polls/s */"
checkp $HAL/main.c "gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck);"
checkp $HAL/main.c "if (am_fb_rpi4_query_health(&temp_mC, &thr)) {"
checkp $HAL/main.c "uart0_puts(\" throttled=0x\");"
checkp $HAL/main.c "vs_status(); /* R0510-B */"
checkp include/aminds/am_present.h "each row's on_frame immediately after its on_line when the row is the field's marker"
checkp include/aminds/am_present.h "field_lace and field_lof (the parity of the field whose marker the drain is delivering, set immediately before on_frame)"
checkp tests/r0542_frozen_view.py '_CORES = re.compile(r"(?:^|[^A-Za-z0-9_])AM_CORES\w*")'
checkp tests/den_worker_scan.py "in the whole image nowhere else but the one ldaxr of dw_loop"
checkp tests/den_worker_scan.py "no literal in the peripheral window MMU_DEVICE_BASE (0xFE000000) .. 0xFFFFFFFF"
checkp tests/check_component_observation.sh "a function named ks_on_frame exists in main.c (Form C is not adopted)"
checkp tests/check_cores_default.sh '"NOT AMINDS_VSYNC_ALIGN"'
checkp tests/check_cores_default.sh '"AMINDS_VSYNC_LEAD_US": "a numeric parameter read only with the AMINDS_VSYNC_ALIGN term (which forces OFF)"'
checkp $HAL/CMakeLists.txt "if(AMINDS_SMP_CORES AND AMINDS_VSYNC_ALIGN) # (13)"
checkp $R44/target/build_hash_images.sh 'if git -C "${REPO}" diff --quiet "${FLIP}" "${COMMIT}" -- src include tools third_party reference; then'
checkp $R44/host/speedup_reading.py 'FLIP_BASE = "f4a805f8"'
checkp $R44/host/speedup_reading.py '    if o["shipped"]:'
checkp releases/R0510_Present_At_Vblank/docs/board_sitting_2026-10-02/reading.md "the finale (dancers strobing on the white dotted field, frames"
checkp releases/R0510_Present_At_Vblank/docs/board_sitting_2026-10-02/reading.md "end page at t = 255 s, frame 12,770"
WIKI=releases/R0440_Display_DMA_Line_Copy/docs/sources/firmware_mailbox_property_interface.md
gitfact "the admitted firmware wiki copy has no line with the throttle-flags tag 30046" test "$(git -C "$ROOT" show "$PIN:$WIKI" | /bin/grep -c 30046)" = 0
gitfact "the admitted firmware wiki copy has no 'sticky' (G2 C3: no stickiness claim)" test "$(git -C "$ROOT" show "$PIN:$WIKI" | /bin/grep -ci sticky)" = 0

echo "=== revision 3: the sources the new decisions cite (pinned) ==="
checkp $A72 "no step crosses two wraps on any of the three"
checkp $A72 "a step that crosses two wraps (measured 0 on the three titles"
checkp $A83 "C is the shipped machine"
checkp $A83 "the closing reading is repeated on the new image by the same rule"
checkp $HAL/main.c "g_vs.calibrated = 0;    /* R0510-B withdrawn as default: immediate flips (R0510-A behaviour) */"
checkp $HAL/main.c "static __attribute__((unused)) void vs_status(void)"
checkp $HAL/main.c "static void vs_poll(void)"
checkp $HAL/main.c "static void vs_flip_now(void)"
checkp $HAL/main.c "static inline uint64_t vs_now(void)"
checkp $HAL/CMakeLists.txt "set(_aminds_cores_default OFF)"
checkp $HAL/CMakeLists.txt "AND NOT AMINDS_NO_MUSIC AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE)"
checkp $HAL/CMakeLists.txt "-Wall -Wextra -Werror"
checkp $HAL/am_fb_rpi4.c 'static void fb_clean_lines(uintptr_t addr, uintptr_t len)'
checkp $HAL/am_fb_rpi4.c '__asm__ volatile("dsb sy" ::: "memory");'
checkp tools/check_rpi4_boot_image.sh 'BSS_MAX=$(( 8388608 + GM_SIZE - 1486032 ))'
checkp tools/check_rpi4_boot_image.sh "its .bss is 9,075,160 bytes and the fixed upper bound 8,388,608"
checkp releases/R0543_Cores_Default_Flip/tests/host/default_identity.sh "ks-default      the ROM alone (the computed default = image C)"
checkp releases/R0543_Cores_Default_Flip/tests/host/default_identity.sh "base-ks-ON      the base tree with -DAMINDS_SMP_CORES=ON"
checkp releases/R0542_Denise_Core1_Board/tests/target/build_bench_images.sh "C  r0542-bench-c  -DAMINDS_SMP_CORES=ON"
checkp $R44/target/build_hash_images.sh "n=r0544-bench-h"
checkp $R44/target/build_hash_images.sh 'grep -qaF "disk=${DISK}" "${img}"'
checkp $R44/target/build_hash_images.sh 'grep -qaF -- "${n}" "${img}"'
checkp $R44/target/build_hash_images.sh 'grep -qa " board-hash=on id=${COMMIT}-dirty" "${img}"'
gitfact "R0544's unchanged recipe passes its own cores-code check at the base: git diff f4a805f8 62c53946 -- src include tools third_party reference is empty" git -C "$ROOT" diff --quiet f4a805f8 "$PIN" -- src include tools third_party reference
gitfact "the admitted firmware wiki copy carries the 'set virtual offset' response caveat" test "$(git -C "$ROOT" show "$PIN:$WIKI" | tr '\n' ' ' | tr -s ' ' | /bin/grep -c 'The response may not be the same as the request so it must be checked. May be the previous offset or 0 for unsupported.')" = 1
test -d "$ROOT/logs" && { N=$((N+1)); echo "  [PASS] the project's logs/ directory exists (where Francesco drops the photographs)"; } || { N=$((N+1)); echo "  [FAIL] logs/ is missing"; FAIL=1; }

echo "=== the Gate 2 reviews (this release's committed files, working tree) ==="
checkw docs/gate2_review_attempt1.md "Verdict: FAIL (recommendation for Francesco's approval, not a gate-pass)"
checkw docs/gate2_review_attempt1.md "B1 - As specified, the hold makes four buffers behave like three."
checkw docs/gate2_review_attempt1.md "B3 - D11's application-model table and the stop rules misread the physics."
checkw docs/gate2_review_attempt1.md "Nothing returns to Gate 0."
checkw docs/gate2_review_attempt2.md "Verdict: **FAIL** (recommendation for Francesco's approval, not a gate-pass)"
checkw docs/gate2_review_attempt2.md "B1 - Sitting (a) cannot decide its best outcome."
checkw docs/gate2_review_attempt2.md "B2 - \"H1 is safe under any application model, for any round trip\" is not true."
checkw docs/gate2_review_attempt2.md "The misreading."
checkw docs/gate2_review_attempt2.md "**Nothing returns to Gate 0.**"
checkw docs/gate2_review_attempt2.md "H1: 17,938 unsafe releases"

echo "=== this Gate's prototype, revision 3 (working tree) ==="
checkw docs/prototype/p1_out/e_n5_p2_o2s2.out "states=7303876 runs=11051731 violating_runs=0"
checkw docs/prototype/p1_out/e_n5_p2_o2s2.out "reuse_states=6297521"
checkw docs/prototype/p1_out/e_n6_p2_o2s2.out "states=13447564 runs=20001440 violating_runs=0"
checkw docs/prototype/p1_out/e_n6_p2_o2s2.out "reuse_states=11542299"
checkw docs/prototype/p1_out/e_n4_p2_o2s2.out "states=372054 runs=565111 violating_runs=0"
checkw docs/prototype/p1_out/e_n4_p2_o2s2.out "reuse_states=232719"
checkw docs/prototype/p1_out/e_n5_p2_o1.out "violating_runs=0"
checkw docs/prototype/p1_out/e_n5_p2_o2s1.out "violating_runs=0"
checkw docs/prototype/p1_out/e_n5_p2_o2s2_lam0.out "states=7112783"
checkw docs/prototype/p1_out/e_n6_p2_o1.out "violating_runs=0"
checkw docs/prototype/p1_out/e_n6_p2_o2s1.out "violating_runs=0"
checkw docs/prototype/p1_out/e_n5_p1_o2s1.out "states=4840574 runs=7413113 violating_runs=0"
checkw docs/prototype/p1_out/u_n4_p1_o2s2.out "violating_runs=23461"
checkw docs/prototype/p1_out/u_n5_p1_o2s2.out "violating_runs=478869"
checkw docs/prototype/p1_out/u_n6_p1_o2s2.out "violating_runs=862479"
checkw docs/prototype/p1_out/u_n5_p1_o2s2.out "M4: the displayed buffer is not in core 2's busy set (released while shown)"
checkw docs/prototype/p1_out/u_n4_p0_o2s1.out "violating_runs=22352"
checkw docs/prototype/p1_out/u_n5_p0_o2s1.out "violating_runs=163502"
checkw docs/prototype/p1_out/m5_MUT_SPLIT_WORD.out "violating_runs=1602908"
checkw docs/prototype/p1_out/m5_MUT_NO_UNCONSUMED.out "violating_runs=104925"
checkw docs/prototype/p1_out/m5_MUT_REL_ALL.out "violating_runs=258862"
checkw docs/prototype/p1_out/m5_MUT_REL_EARLY.out "violating_runs=215227"
checkw docs/prototype/p1_out/m5_MUT_HOLD_ISSUE.out "violating_runs=355076"
checkw docs/prototype/p1_out/m5_MUT_NO_BUSY.out "violating_runs=27672"
checkw docs/prototype/p1_out/m4_MUT_NO_BUSY.out "violating_runs=8490"
checkw docs/prototype/p1_out/m5_MUT_BUSY_LATE.out "violating_runs=0"
checkw docs/prototype/p1_out/m4_MUT_BUSY_LATE.out "violating_runs=0"
checkw docs/prototype/p1_out/rm5_MUT_BUSY_LATE.out "runs=5000000 violating=0"
checkw docs/prototype/p1_out/r_n5_p2_o2s2.out "runs=5000000 violating=0"
checkw docs/prototype/p1_out/r_n6_p2_o2s2.out "runs=5000000 violating=0"
checkw docs/prototype/p1_out/ru_n5_p1_o2s2.out "violating=1942671"
checkw docs/prototype/p1_out/ru_n5_p0_o2s1.out "violating=4998081"
checkw docs/prototype/p1_out/rm5_MUT_REL_EARLY.out "violating=204346"
checkw docs/prototype/p1_threads_tsan.out "tsan warnings: 0"
checkw docs/prototype/p1_threads.out "NBUF=5 HOLDP=2 STAGES=2 LATCHED=1 fields=20000"
checkw docs/prototype/p1_threads.out "NBUF=5 HOLDP=1 STAGES=2 LATCHED=1 fields=20000 shown=8185 core0_drops=5590 core2_repeats=20 core2_drops=6222 violations=2974"
checkw docs/prototype/p1_timed.out "R1_NEWTS  issue jitter  0 us : worst-u (cdrop+fdrop)/frep 666/667"
checkw docs/prototype/p1_timed.out "R1_SPEC   issue jitter 50 us : worst-u (cdrop+fdrop)/frep 1200/1199"
checkw docs/prototype/p1_timed.out "O2   H0        : 33488 unsafe events"
checkw docs/prototype/p1_timed.out "O2S2 H0        : 47840 unsafe events"
checkw docs/prototype/p1_timed.out "O2S2 H1        : 26906 unsafe events"
checkw docs/prototype/p1_timed.out "O2S2 HP2       : 0 unsafe events"
checkw docs/prototype/p1_timed.out "O2S2 H2        : 47836 unsafe events"
checkw docs/prototype/p1_timed.out "O2   R1_EXP    : 13156 unsafe events"
checkw docs/prototype/p1_timed.out "O2S2 R1_EXP    : 37074 unsafe events"
checkw docs/prototype/p1_timed.out "O1   w=    0 rt<= 200 : N=3 cdrop=8695  N=4 cdrop=4559  N=5 cdrop=421  N=6 cdrop=0"
checkw docs/prototype/p1_timed.out "O1   w=12000 rt<=2000 : N=3 cdrop=8863  N=4 cdrop=4870  N=5 cdrop=945  N=6 cdrop=0"
checkw docs/prototype/p1_timed.out "O1   w=    0 rt<= 200 : N=3 cdrop=6725  N=4 cdrop=585  N=5 cdrop=0"
checkw docs/prototype/p1_timed.out "O2   w=12000 rt<=2000 : N=3 cdrop=7087  N=4 cdrop=1362  N=5 cdrop=0"
checkw docs/adr_0084.md "N = 4: 585-1,362 of 12,800, 4.6-10.6 %, PROTO table F"
arith "N = 4 cdrop 585 of 12,800 fields (H1), in tenths of a percent" "585 * 1000 / 12800" 45
arith "N = 4 cdrop 1362 of 12,800 fields (H1), in tenths of a percent" "1362 * 1000 / 12800" 106
checkw docs/prototype/p1_timed.out "O1   w=2000 HP2 N=6 : fl=12486 cdrop=0 fdrop=311 frep=291 unsafe=0"
checkw docs/prototype/p1_timed.out "O1   w=   0 HP2 N=6 : fl=12568 cdrop=0 fdrop=230 frep=209 unsafe=0"
checkw docs/prototype/p3_flip_scan.out "[PASS] F8 the assembly's form: the descriptor is reloaded and tested before use"
checkw docs/prototype/p3_flip_scan.out "[PASS] F10 data addresses: only the allow-listed symbols (fw_mbox, fw_hist)"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'the descriptor is loaded once, before the wait (rev 1's shape, Gate 2 C2)' fails F8 alone"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'an extern read of machine memory (adrp + ldr of g_machine)' fails F10 alone"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'a second bl in the assembly' fails F8 alone"
checkw docs/prototype/p3_den_scan_with_flip.out "[PASS] W9-9 the wrappers' sources: W4's includes, no HAL device names, helpers always_inline"
checkw docs/prototype/p3_den_scan_with_flip.out "[PASS] W9-8 the assembly's form: ldar; ldaxr; cmp; b.hi; wfe; ...; b dw_loop, the address from CTX_PUB, one bl"
checkw docs/prototype/p3_den_scan_selftest.out "selftest: mutant 'a second bl in the assembly' fails W9-8 alone"
checkw docs/prototype/p3_frozen_view_name.out "#ifdef AM_FLIP_CORE : off_view equals the base's off_view: False"
checkw docs/prototype/p3_frozen_view_name.out "#ifdef AM_CORES_FLIP: off_view equals the base's off_view: True"
checkw docs/prototype/p3_worker_listing_excerpt.txt "sub sp, sp, #0x280"
checkw docs/prototype/p3_worker_listing_excerpt.txt "1620 instructions"
checkw docs/prototype/p3_worker_listing_excerpt.txt "0000000000714c50 0000000000000c80 b fw_hist"
checkw docs/prototype/p3_worker_listing_excerpt.txt "0000000000714bc0 0000000000000090 b fw_mbox"
checkw docs/prototype/p3_worker_listing_excerpt.txt "movk w6, #0xc000, lsl #16"
checkw docs/prototype/p2_mbox_owner.out "main.c gov_present_gated (from line 1280) am_fb_rpi4_flip"
checkw docs/prototype/p2_mbox_owner.out "main.c ks_on_status (from line 2016) am_fb_rpi4_query_health"
checkw docs/prototype/p2_mbox_owner.out "main.c ks_storage_load (from line 1729)"
checkw docs/prototype/p2_mbox_owner.out "main.c vs_poll (from line 1182) am_fb_rpi4_set_vsync_once"
checkw docs/prototype/fc_cells.h "FC_MAXBUF  6u"
checkw docs/prototype/fc_cells.h "n = (uint32_t)c->head - tail;"
checkw docs/prototype/smp_flip_worker.S "cbz     x19, .Lfw_pause"
checkw docs/prototype/smp_flip_worker_main.c "static struct { uint32_t sk[SK_BINS]; uint32_t rt[RT_BINS]; uint32_t ph[PH_BINS]; } fw_hist;"
checkw docs/prototype/smp_flip_worker_main.c "fc2_hold(s2, *cur, tr + 2u * period + margin_ticks)"
checkw docs/prototype/p4_reading_null.out "s=1 : P(a step shows a false cluster) = 0.00087"
checkw docs/prototype/p4_reading_null.out "s=2 : P(a step shows a false cluster) = 0.03130"
checkw docs/prototype/p4_reading_null.out "s=2 C=3 : 0.000000"
checkw docs/prototype/p4_reading_null.out "v=0.7 : P(a step shows its cluster) 0.899 ; P(O3 read, C=3 of 4) 0.948"
checkw docs/prototype/p4_reading_null.out "m=20 edges, k=18 : P(one line) = 3.561e-20 ; over all candidates (union bound) <= 4.907e-14"
checkw docs/prototype/p4_reading_null.out "m=24 edges, k=22 : P(one line) = 7.884e-25 ; over all candidates (union bound) <= 1.086e-18"

echo "=== this Gate's own texts agree with the prototype ==="
checkw docs/adr_0084.md "7,303,876 states, 6,297,521 of them with buffer reuse"
checkw docs/adr_0084.md "N = 6: 13,447,564 / 11,542,299; N = 4: 372,054 / 232,719"
checkw docs/adr_0084.md "23,461, 478,869 and 862,479 violating runs at N = 4, 5, 6"
checkw docs/adr_0084.md "22,352 and 163,502 (N = 4, 5)"
checkw docs/adr_0084.md 'the split `back` word 1,602,908, unconsumed publications not reserved 104,925, every hold released at every look 258,862, a hold released one tick early 215,227, a hold anchored at the issue 355,076'
checkw docs/adr_0084.md "the taken buffer never marked busy 27,672"
checkw docs/adr_0084.md "26,906 unsafe events"
checkw docs/adr_0084.md "five drop 421-945 (3.3-7.4 %)"
checkw docs/adr_0084.md "four 4,559-4,870 (36-38 %)"
checkw docs/adr_0084.md "**The static stack chain is 640 bytes**"
checkw docs/adr_0084.md "fw_hist"
checkw docs/adr_0084.md "**0.09 %**"
checkw docs/adr_0084.md "0 of 200,000 trials (below 1.5 x 10^-5 at 95 %)"
checkw docs/adr_0084.md "**4.9 x 10^-14, 1.1 x 10^-18, 6.9 x 10^-33**"
checkw docs/adr_0084.md "**ADR-0072 Context 12 also says that no step crosses two wraps on the three titles**"
checkw specs/flip_core.md "FW_CTL_OFF = 256"
checkw specs/flip_core.md "7,303,876 states, 6,297,521 with reuse"
checkw specs/flip_core.md "N = 6: 13,447,564 and 11,542,299; N = 4: 372,054 and 232,719"
checkw docs/prototype/README.md "**7,303,876 (6,297,521 with reuse)**"
checkw docs/prototype/README.md "**23,461 (N = 4), 478,869 (N = 5), 862,479 (N = 6)**"
checkw docs/prototype/README.md 'frame `sub sp, sp, #0x280` = 640 bytes'
checkw docs/prototype/README.md "the same in all three models (the hold, not the model, decides)"

echo "=== arithmetic the texts quote ==="
arith "six buffers' virtual height in rows (the largest count in the set)" "6 * 512" 3072
arith "five buffers' virtual height in rows (the smallest count in the set; S1's threshold)" "5 * 512" 2560
arith "six buffers in bytes" "6 * 640 * 512 * 4" 7864320
arith "five buffers in bytes" "5 * 640 * 512 * 4" 6553600
arith "one buffer in bytes" "640 * 512 * 4" 1310720
arith "one buffer in 64-byte lines" "640 * 512 * 4 / 64" 20480
arith "one 20 ms period in 54 MHz ticks" "54000000 / 50" 1080000
arith "ticks per microsecond" "54000000 / 1000000" 54
arith "the hold: two periods plus the 1 ms margin, in microseconds" "2 * 20000 + 1000" 41000
arith "the anchor's worst error per period, in nanoseconds: (2 us + 2 us) / 10" "(2000 + 2000) / 10" 400
arith "the provisional first re-anchor: 100 fields at 0.4 us a field, in nanoseconds of drift" "100 * 400" 40000
arith "the stack bound, an eighth of 16,384" "16384 / 8" 2048
arith "the stack bound against the measured 640-byte frame, in tenths" "2048 * 10 / 640" 32
arith "the measured frame 0x280 in bytes" "0x280" 640
arith "fw_hist: (300 + 300 + 200) words of 4 bytes" "(300 + 300 + 200) * 4" 3200
arith "fw_hist's size 0xc80" "0xc80" 3200
arith "the shared block's four cells: 128 + 128 + 128 + 384" "128 + 128 + 128 + 384" 768
arith "the flip core's .bss addition bound: 768 + 144 + 3200 + 8 aligned to 128" "768 + 144 + 3200 + 128" 4240
arith "the .bss room: 8,388,608 + 5,060,736 - 1,486,032 - 9,075,160" "8388608 + 5060736 - 1486032 - 9075160" 2888152
arith "six-buffer cdrop at the worst point: 0 of 12,800" "0 * 100" 0
arith "N = 5 cdrop 421 of 12,800 fields, in tenths of a percent" "421 * 1000 / 12800" 32
arith "N = 5 cdrop 945 of 12,800 fields, in tenths of a percent" "945 * 1000 / 12800" 73
arith "N = 4 cdrop 4559 of 12,800 fields, in percent" "4559 * 100 / 12800" 35
arith "N = 4 cdrop 4870 of 12,800 fields, in percent" "4870 * 100 / 12800" 38
arith "N = 3 cdrop 8695 of 12,800 fields, in percent" "8695 * 100 / 12800" 67
arith "N = 6 fdrop+frep at jitter 0: 230 + 209 of 12,800, in tenths of a percent" "(230 + 209) * 1000 / 12800" 34
arith "N = 6 fdrop+frep at jitter 2 ms: 311 + 291 of 12,800, in tenths of a percent" "(311 + 291) * 1000 / 12800" 47
arith "the explorer's largest run: 13,447,564 states squared over 2^40 (divide by 2^25 more for the collision chance over 2^65: about 4.9e-6)" "13447564 * 13447564 / (1 << 40)" 164
arith "the sigma lower bound: 512 rows in 20 ms, in hundredths of a row per ms" "512 * 100 / 20" 2560
arith "sigma = 512 rows / 19.2 ms, in hundredths" "512 * 100 * 10 / 192" 2666
arith "the candidate lines: 689 values of sigma times 2000 of phi_w" "689 * 2000" 1378000
arith "sigma values from 25.6 to 60 in steps of 0.05, plus one" "(600 - 256) / 5 + 1" 69
arith "the demo's end page: frame 12,770 at 50 fields/s, in whole seconds" "12770 / 50" 255
arith "the finale's first frame 11,000 at 50 fields/s, in seconds" "11000 / 50" 220
arith "wrap-spanning steps, 1,074 of 12,800 fields, in tenths of a percent" "1074 * 1000 / 12800" 83
arith "the field period the governor uses against the display's: the beat, microseconds per field" "20000 - 19967" 33
arith "fstall: ten times the longest legitimate gap of 4 fields is below 50" "10 * 4" 40
arith "the teardown wait: four times 20 ms of a tag call" "4 * 20" 80
arith "the photographs: 20 Phase A steps x 3 + 4 Phase B steps x 10" "20 * 3 + 4 * 10" 100
arith "the sitting's steps: 20 + 4" "20 + 4" 24

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; exit 0; else echo "A QUOTATION IS MISSING ($N checks)"; exit 1; fi
