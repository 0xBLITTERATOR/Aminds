#!/usr/bin/env bash
# R0546 Gate 1 (revision 5, after Gate 2 attempt 4's FAIL; revision 4 was after attempt 3's) - every passage docs/adr_0084.md, specs/flip_core.md, docs/a_q1_domande.md and the Release Document's Gate 1 sections quote from the Manifest, an ADR,
# a frozen release's tool, the source tree or this Gate's prototype must be CONTAINED in the file it names (R0460's rule, restated in R0535's, R0543's, R0544's and this
# release's Gate 0 verify_quotes.sh: "A quotation that does not grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one
# space; markdown emphasis marks and backticks removed on both sides; GATE0_RESEARCH_PROTOCOL A-iv-ter).
#
# GIT FACTS ARE PINNED. Repository files are read with `git show <commit>:<path>`, never from the working tree, so later commits (the state file's R0546 row, this release's
# own files) cannot change what this script checks:
#   PIN  = 62c53946  main at Gate 1's start (R0546: Francesco's answers recorded)
#   PIN0 = d5be7717  main at Gate 0 (the commit Gate 0's verify_quotes.sh pins; it is an ancestor of PIN)
#   PIN2 = 17e97ae9  main at Gate 2 attempt 1 (the review's commit; a descendant of PIN)
#   PIN3 = 923f8588  main at Gate 2 attempt 2 (the review's commit; a descendant of PIN2)
#   PIN4 = a25eed96  main at Gate 1 revision 4's start (Gate 2 attempt 3's review f0457fef and Francesco's F-1 to F-3 are in it; a descendant of PIN3; the working tree is read for this release's own files)
#   PIN5 = 514ba957  main at Gate 1 revision 5's start (Gate 2 attempt 4's review is in it; a descendant of PIN4)
#   PIN6 = b85363f9  main at the application of Gate 2 attempt 5's conditions A (the review, PASS WITH CONDITIONS, is in it; a descendant of PIN5)
# This release's own files (docs/prototype/*, docs/sources/*) are read from the working tree. Gate 0's script is run first.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="$(cd "$HERE/../.." && pwd)"
PIN=62c53946
PIN0=d5be7717
PIN2=17e97ae9
PIN3=923f8588
PIN4=a25eed96
PIN5=514ba957
PIN6=b85363f9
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
# 2026-10-15 (ADR-0084 ratification): these facts are about the pre-ratification commit PRE (81ab743c), not a moving HEAD;
# the ratification edits docs/adr by design (notes in ten ADRs and the new ADR-0084), as Gate 3 edits src and tests by design.
PRE=81ab743c
gitfact "no tracked change under src, include, reference, tests, tools, CMakeLists.txt, the Manifest and the Roadmap since HEAD" \
    git -C "$ROOT" diff --quiet HEAD -- src include reference tests tools CMakeLists.txt Aminds_Development_Manifest_v2.1.md Aminds_Strategic_Roadmap_v2.1.md
gitfact "docs/adr at the pre-ratification commit $PRE equals the base's $PIN (the draft applied nothing to any other document)" \
    git -C "$ROOT" diff --quiet "$PIN" "$PRE" -- docs/adr
gitfact "no untracked file under src, include, reference, tests, tools, docs/adr" \
    test -z "$(git -C "$ROOT" ls-files --others --exclude-standard -- src include reference tests tools docs/adr)"
gitfact "no tracked change outside releases/R0546_Flip_Core between the base $PIN and the pre-ratification commit $PRE" \
    test -z "$(git -C "$ROOT" diff --name-only "$PIN" "$PRE" | grep -v '^releases/R0546_Flip_Core/')"
gitfact "HEAD is PIN or a descendant of it" git -C "$ROOT" merge-base --is-ancestor "$PIN" HEAD
gitfact "PIN2 $PIN2 is a commit and a descendant of PIN" git -C "$ROOT" merge-base --is-ancestor "$PIN" "$PIN2"
gitfact "HEAD is PIN2 or a descendant of it" git -C "$ROOT" merge-base --is-ancestor "$PIN2" HEAD
gitfact "PIN3 $PIN3 is a commit and a descendant of PIN2" git -C "$ROOT" merge-base --is-ancestor "$PIN2" "$PIN3"
gitfact "HEAD is PIN3 or a descendant of it" git -C "$ROOT" merge-base --is-ancestor "$PIN3" HEAD
gitfact "the Gate 2 review of attempt 1 is unchanged since PIN2 (it is not edited by a Gate 1 revision)" git -C "$ROOT" diff --quiet "$PIN2" -- releases/R0546_Flip_Core/docs/gate2_review_attempt1.md
gitfact "the Gate 2 review of attempt 2 is unchanged since PIN3 (it is not edited by a Gate 1 revision)" git -C "$ROOT" diff --quiet "$PIN3" -- releases/R0546_Flip_Core/docs/gate2_review_attempt2.md
gitfact "PIN4 $PIN4 is a commit and a descendant of PIN3" git -C "$ROOT" merge-base --is-ancestor "$PIN3" "$PIN4"
gitfact "HEAD is PIN4 or a descendant of it" git -C "$ROOT" merge-base --is-ancestor "$PIN4" HEAD
gitfact "the Gate 2 review of attempt 3 is unchanged since PIN4 (it is not edited by a Gate 1 revision)" git -C "$ROOT" diff --quiet "$PIN4" -- releases/R0546_Flip_Core/docs/gate2_review_attempt3.md
gitfact "PIN5 $PIN5 is a commit and a descendant of PIN4" git -C "$ROOT" merge-base --is-ancestor "$PIN4" "$PIN5"
gitfact "HEAD is PIN5 or a descendant of it" git -C "$ROOT" merge-base --is-ancestor "$PIN5" HEAD
gitfact "the Gate 2 review of attempt 4 is unchanged since PIN5 (it is not edited by a Gate 1 revision)" git -C "$ROOT" diff --quiet "$PIN5" -- releases/R0546_Flip_Core/docs/gate2_review_attempt4.md
gitfact "revision 3's ADR (eb7d6052) holds D12, the section revision 5 restores" bash -c "git -C '$ROOT' show eb7d6052:releases/R0546_Flip_Core/docs/adr_0084.md | grep -q '^### D12 - The product image and sitting (b)'"
gitfact "revision 4's ADR (PIN5) has no D12 heading (the defect attempt 4 found)" bash -c "! git -C '$ROOT' show $PIN5:releases/R0546_Flip_Core/docs/adr_0084.md | grep -q '^### D12 '"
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

echo "=== the sources the later decisions cite (pinned) ==="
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

echo "=== the sources revision 4 adds (pinned) ==="
checkp src/hal/rpi4/config.txt "CEA mode # 19 is 1280x720 at 50 Hz"
checkp releases/R0447_Audio_Rate_Match/tests/target/04-R0447_target.log "flip readback: resp=0x80000000 yoff=313"

echo "=== the Gate 2 reviews (this release's committed files, working tree) ==="
checkw docs/gate2_review_attempt1.md "Verdict: FAIL (recommendation for Francesco's approval, not a gate-pass)"
checkw docs/gate2_review_attempt1.md "B1 - As specified, the hold makes four buffers behave like three."
checkw docs/gate2_review_attempt2.md "Verdict: **FAIL** (recommendation for Francesco's approval, not a gate-pass)"
checkw docs/gate2_review_attempt2.md "B1 - Sitting (a) cannot decide its best outcome."
checkw docs/gate2_review_attempt2.md "B2 - \"H1 is safe under any application model, for any round trip\" is not true."
checkw docs/gate2_review_attempt3.md "Verdict: **FAIL** (recommendation for Francesco's approval, not a gate-pass)"
checkw docs/gate2_review_attempt3.md "B1 - The latency check of F2 cannot be met, so sitting (b) cannot PASS."
checkw docs/gate2_review_attempt3.md "B2 - The O2 latch locator ignores the landing jitter."
checkw docs/gate2_review_attempt3.md "C1 - The \"fallback to the immediate flip\" cannot exist in a flip image."
checkw docs/gate2_review_attempt3.md "the mechanism has converged; the decision machinery around it has not"
checkw docs/gate2_review_attempt3.md "Nothing returns to Gate 0."
checkw docs/gate2_review_attempt3.md 'the maximum `fage` reaches 20,032-20,043 us.'
checkw R0546_Flip_Core.md 'Verbatim: **"R0546 F-1 a; F-2 b; F-3 a"**.'

echo "=== this Gate's prototype (working tree; P1, P1b, P1c, P2, P3b unchanged since revision 3, P3 re-run and P4 replaced in revision 4) ==="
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
checkw docs/prototype/p1_timed.out "O1   w=   0 HP2 N=5 : fl=11921 cdrop=692 fdrop=185 frep=856 unsafe=0"
checkw docs/prototype/p1_timed.out "O1   w=2000 HP2 N=5 : fl=11818 cdrop=743 fdrop=237 frep=959 unsafe=0"
checkw docs/prototype/p1_timed.out "O1   w=   0 HP2 N=6 : fl=12568 cdrop=0 fdrop=230 frep=209 unsafe=0"
checkw docs/prototype/p1_timed.out "O1   w=2000 HP2 N=6 : fl=12486 cdrop=0 fdrop=311 frep=291 unsafe=0"
checkw docs/prototype/p1_timed.out "O1   HP2 N=5  rt200:500(501)  rt1000:500(501)  rt2000:500(501)  rt4000:500(501)   unsafe=0"
checkw docs/prototype/p3_flip_scan.out "[PASS] F8 the assembly's form: the descriptor is reloaded and tested before use"
checkw docs/prototype/p3_flip_scan.out "[PASS] F10 data addresses: only the allow-listed symbols (fw_mbox, fw_hist); fw_mbox in whole 64-byte lines"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'the descriptor is loaded once, before the wait' fails F8 alone"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'fw_mbox 144 bytes, not whole 64-byte lines' fails F10 alone"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'fw_mbox starting 16 bytes into a line' fails F10 alone"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'a second bl in the assembly' fails F8 alone"
checkw docs/prototype/p3c_flip_scan_cal_like.out "[PASS] F7 no exclusive pair, no LSE"
checkw docs/prototype/p3c_flip_scan_cal_like.out "[PASS] F10 data addresses: only the allow-listed symbols (fw_mbox, fw_hist); fw_mbox in whole 64-byte lines"
checkw docs/prototype/p3c_flip_scan_cal_like.out "selftest: mutant 'an extern store to data outside the allow-list (adrp + add + str; g_den_ctx, or g_flip_ctx in an image without a Denise worker)' fails F10 alone"
checkw docs/prototype/p3_den_scan_with_flip.out "[PASS] W9-9 the wrappers' sources: W4's includes, no HAL device names, helpers always_inline"
checkw docs/prototype/p3_den_scan_with_flip.out "[PASS] W9-8 the assembly's form: ldar; ldaxr; cmp; b.hi; wfe; ...; b dw_loop, the address from CTX_PUB, one bl"
checkw docs/prototype/p3_den_scan_selftest.out "selftest: mutant 'a second bl in the assembly' fails W9-8 alone"
checkw docs/prototype/p3_frozen_view_name.out "#ifdef AM_FLIP_CORE : off_view equals the base's off_view: False"
checkw docs/prototype/p3_frozen_view_name.out "#ifdef AM_CORES_FLIP: off_view equals the base's off_view: True"
checkw docs/prototype/p3_worker_listing_excerpt.txt "sub sp, sp, #0x290"
checkw docs/prototype/p3_worker_listing_excerpt.txt "1469 instructions"
checkw docs/prototype/p3_worker_listing_excerpt.txt "0000000000714c80 0000000000000c80 b fw_hist"
checkw docs/prototype/p3_worker_listing_excerpt.txt "0000000000714bc0 00000000000000c0 b fw_mbox"
checkw docs/prototype/p3_worker_listing_excerpt.txt "movk w5, #0xc000, lsl #16"
checkw docs/prototype/p2_mbox_owner.out "main.c gov_present_gated (from line 1280) am_fb_rpi4_flip"
checkw docs/prototype/p2_mbox_owner.out "main.c ks_on_status (from line 2016) am_fb_rpi4_query_health"
checkw docs/prototype/p2_mbox_owner.out "main.c ks_storage_load (from line 1729)"
checkw docs/prototype/p2_mbox_owner.out "main.c vs_poll (from line 1182) am_fb_rpi4_set_vsync_once"
checkw docs/prototype/fc_cells.h "FC_MAXBUF  6u"
checkw docs/prototype/fc_cells.h "n = (uint32_t)c->head - tail;"
checkw docs/prototype/smp_flip_cells.h "uint32_t shown;"
checkw docs/prototype/smp_flip_cells.h "FS_HFAIL, FS_FANCBAD, FS_NV"
checkw docs/prototype/smp_flip_worker.S "cbz     x19, .Lfw_pause"
checkw docs/prototype/smp_flip_worker_main.c "static struct { uint32_t sk[SK_BINS]; uint32_t rt[RT_BINS]; uint32_t ph[PH_BINS]; } fw_hist;"
checkw docs/prototype/smp_flip_worker_main.c "static volatile uint32_t fw_mbox[48] __attribute__((aligned(64)));"
checkw docs/prototype/smp_flip_worker_main.c "_Static_assert(sizeof(fw_mbox) % 64u == 0u"
checkw docs/prototype/smp_flip_worker_main.c "fc2_hold(s2, *cur, tr + 2u * period + margin_ticks)"
checkw docs/prototype/smp_flip_worker_main.c "uint32_t cur = S->ctl.shown"
checkw docs/prototype/smp_flip_worker_main.c "state = 2; period = 20000u * mf;"
checkw docs/prototype/p4_reading_null.out "the fewest edges a fitted line predicts visible on 20 readable steps over the whole sigma range: V_min = 16"
checkw docs/prototype/p4_reading_null.out "latched, q=0.3    s= 1800 us : 1000 read   O1   0.0 %   O2 100.0 %   unclassified   0.0 %"
checkw docs/prototype/p4_reading_null.out "latched, q=0.7    s= 1800 us : 1000 read   O1   0.0 %   O2 100.0 %   unclassified   0.0 %"
checkw docs/prototype/p4_reading_null.out "applied at once   s=  100 us :  300 read   O1  99.3 %"
checkw docs/prototype/p4_reading_null.out "applied at once   s=  300 us :  300 read   O1  97.7 %"
checkw docs/prototype/p4_reading_null.out "applied at once   s=  600 us :  300 read   O1  97.3 %"
checkw docs/prototype/p4_reading_null.out "applied at once   s= 1000 us :  300 read   O1  64.3 %"
checkw docs/prototype/p4_reading_null.out "applied at once   s= 1800 us :  300 read   O1   4.3 %"

echo "=== this Gate's own texts agree with the prototype ==="
checkw docs/adr_0084.md "7,303,876 states, 6,297,521 of them with buffer reuse"
checkw docs/adr_0084.md "N = 6: 13,447,564 / 11,542,299; N = 4: 372,054 / 232,719"
checkw docs/adr_0084.md "23,461, 478,869 and 862,479 violating runs at N = 4, 5, 6"
checkw docs/adr_0084.md "22,352 and 163,502 (N = 4, 5)"
checkw docs/adr_0084.md "27,672 to 1,602,908 violating runs at N = 5"
checkw specs/flip_core.md "under the one-period hold with the two-stage latch (26,906)"
checkw docs/adr_0084.md '**six buffers 439-602 events (3.4-4.7 %), no `cdrop`; five buffers 1,733-1,939 events (13.5-15.1 %)**, of which `cdrop` 692-743'
checkw docs/adr_0084.md "**500 drops and 501 repeats in 2,000 periods**"
checkw docs/adr_0084.md '`cdrop` alone is 36-38 % (4,559-4,870 of 12,800)'
checkw docs/adr_0084.md "**The static stack chain is 656 bytes**"
checkw docs/adr_0084.md "the 17 listing mutants each fail their own rule alone"
checkw docs/adr_0084.md "**The calibration image has no machine and no Denise worker: its census is empty**"
checkw docs/adr_0084.md "fw_hist"
checkw docs/adr_0084.md "*V* is at least 16 for every *sigma* in the range [computed, PROTO P4]"
checkw docs/adr_0084.md "99.3 % (spread 0.1 ms), 97.7 % (0.3), 97.3 % (0.6), 64.3 % (1.0) and 4.3 % (1.8 ms)"
checkw docs/adr_0084.md "ADR-0072 Context 12 also says that no step crosses two wraps on the three titles"
checkw docs/adr_0084.md 'the model'"'"'s `cdrop` alone is 0 with five and 585-1,362 of 12,800 (4.6-10.6 %) with four'
checkw docs/adr_0084.md "**1,733-1,939 drop/repeat events of 12,800 (13.5-15.1 %) against 439-602 (3.4-4.7 %) with six**"
checkw specs/flip_core.md "FW_CTL_OFF = 256"
checkw specs/flip_core.md "7,303,876 states, 6,297,521 with reuse"
checkw specs/flip_core.md "N = 6: 13,447,564 and 11,542,299; N = 4: 372,054 and 232,719"
checkw specs/flip_core.md 'table C (`cdrop` + `fdrop` + `frep` over the beat: N = 6 439-602, N = 5 1,733-1,939)'
checkw docs/prototype/README.md "**7,303,876 (6,297,521 with reuse)**"
checkw docs/prototype/README.md "**23,461 (N = 4), 478,869 (N = 5), 862,479 (N = 6)**"
checkw docs/prototype/README.md '**frame `sub sp, sp, #0x290` = 656 bytes**'
checkw docs/prototype/README.md "**N = 5 1,733-1,939 events (692 + 185 + 856 at jitter 0; 743 + 237 + 959 at 2 ms), 13.5-15.1 %**"
checkw docs/a_q1_domande.md "da 13,5 a 15,1 casi su 100 con cinque quadri, contro 3,4-4,7 con sei"
checkw R0546_Flip_Core.md "13.5-15.1 % against 3.4-4.7 % at six"

echo "=== the SPEC agrees with the ADR on the revision-4 decisions (the old text is gone) ==="
for t in "AMINDS_FLIP_CAL_CENTER_US" "Phase B" "cluster" "refinement" "O3" "J_photo" "S5"; do
    N=$((N+1))
    if /bin/grep -q -F -- "$t" "$REL/specs/flip_core.md"; then echo "  [FAIL] specs/flip_core.md still contains: $t"; FAIL=1; else echo "  [PASS] specs/flip_core.md does not contain: $t"; fi
done
for t in "(their call sites only" "three call sites" "G2a" "G2b"; do
    N=$((N+1))
    if /bin/grep -q -F -- "$t" "$REL/specs/flip_core.md" "$REL/docs/adr_0084.md" 2>/dev/null; then echo "  [FAIL] the SPEC or the ADR still contains: $t"; FAIL=1; else echo "  [PASS] neither the SPEC nor the ADR contains: $t"; fi
done

echo "=== revision 5: source facts at PIN, and the restored D12 ==="
checkp $A82 "tier 3 stops; nothing is merged"
checkp $HAL/main.c "ks = guest_run_kickstart(&g_machine, &g_fb_sink,"
checkp $HAL/main.c "g_fb_sink = am_fb_rpi4_sink(&g_fb);"
checkp $HAL/am_fb_rpi4.c "fb->last_flip_parity = parity & 1u;"
checkp $HAL/am_fb_rpi4.c "Fall back to the requested 2x only if the firmware left the readback 0."
checkp $HAL/am_fb_rpi4.c "#define MBOX_BUF_WORDS 36u"
gitfact "core 0's mbox_call has no time-out: am_fb_rpi4.c at PIN has no 'timeout' at all" test "$(git -C "$ROOT" show "$PIN:$HAL/am_fb_rpi4.c" | /bin/grep -ci timeout)" = 0
for t in "### D12 - The product image and sitting (b)" "F1 alive" "F2 timely" "F3 anchored" "F4 cadence" "F5 the machine unchanged" "F6 both tear classes" "F7 his statement" "R0543's tier 3" "firmware_same: no" "PASS, Q5 reopened" "An optional diagnostic boot G" "If A-Q4 is answered (a)" "Precedence: the first row that applies decides"; do
    checkw docs/adr_0084.md "$t"
done
for n in 2 3 4 5 6 7; do   # every D12.n cited anywhere has its item in D12
    N=$((N+1))
    cited=$(/bin/grep -c -F -- "D12.$n" "$REL/docs/adr_0084.md" "$REL/specs/flip_core.md" "$REL/R0546_Flip_Core.md" "$REL/docs/a_q1_domande.md" | awk -F: '{s+=$2} END{print s}')
    if /bin/grep -q -E "^$n\. \*\*" <(sed -n '/^### D12 /,/^### D13 /p' "$REL/docs/adr_0084.md"); then echo "  [PASS] D12.$n exists (cited $cited times)"; else echo "  [FAIL] D12.$n is cited but D12 has no item $n"; FAIL=1; fi
done
N=$((N+1))
if [ "$(sed -n '/^### D12 /,/^### D13 /p' "$REL/docs/adr_0084.md" | /bin/grep -c -E '^   (10|[1-9])\. ')" = 10 ]; then echo "  [PASS] D12.4 has ten rows"; else echo "  [FAIL] D12.4 does not have ten rows"; FAIL=1; fi
for t in "fancbad=" "ks_cut" "M8"; do checkw specs/flip_core.md "$t"; done
checkw specs/flip_core.md "R0543's tier 3 is in row 1"
checkw docs/adr_0084.md "installs the cut hook"
checkw docs/adr_0084.md "a strictly milder failure of the same fault, not a new one"
checkw docs/a_q1_domande.md "K - Aggiunte della revisione 5"
arith "fw_mbox: core 0's 36-word g_mbox in bytes" "36 * 4" 144
arith "fw_mbox: 144 bytes rounded up to whole 64-byte lines" "(144 + 63) / 64 * 64" 192
arith "the health query's 12 words in bytes (one line would suffice)" "12 * 4" 48

echo "=== Gate 2 attempt 5: conditions A applied (the review is pinned; the changed texts are grepped) ==="
gitfact "PIN6 $PIN6 is a commit and a descendant of PIN5" git -C "$ROOT" merge-base --is-ancestor "$PIN5" "$PIN6"
checkw docs/gate2_review_attempt5.md "Verdict: PASS WITH CONDITIONS"
git -C "$ROOT" cat-file -e "$PIN6:releases/R0546_Flip_Core/docs/gate2_review_attempt5.md" 2>/dev/null && { N=$((N+1)); echo "  [PASS] attempt 5's review exists at PIN6"; } || { N=$((N+1)); echo "  [FAIL] attempt 5's review is missing at PIN6"; FAIL=1; }
for t in "F5 failing (R0543's validity rules V1-V4 and V6-V8, or its tier 3" "are row 8, not this row" "(ADR-0082 D6's n(H) < 5, or an undetermined throttle reading)" "F4 joins Instrument: rows 6 and 8" "if the outcome is not row 10, or row 10 with Q5 reopened is not followed by his approval of the freeze" "printed as \"not the shipped image\"" "and he says whether boot 1 goes ahead (F-3 a: his veto is kept" "n_1 = min(100, max(1, floor(b / (24 d))))" "In O1 a round trip above the sweep's frt max is not judged either" "costs latency only, in O2 (D13)" "(in a cut-on image; D6.1" "main.c:3620 against :3632" "unique while L_max is at most 10" "(xxxviii) shown is derived from the checked echo" "(xxxix) in the not-started path a readback of 0 behaves as today" "(xl) Amends 12" "(xxx) D12 is written again"; do
    checkw docs/adr_0084.md "$t"
done
for t in "Gate 3 carried conditions" "C-B1" "C-B2" "C-B3" "C-B4" "C-B5" "C-B6" "C-B7" "main.c:3620 against :3632" "unique while L_max <= 10" "beside row 10 it reads \"PASS, Q5 reopened\"" "n_1 = min(100, max(1, floor(b / (24 d))))"; do
    checkw specs/flip_core.md "$t"
done
for t in "Gate 2 attempt 5 conditions A applied" "Gate 3 carried conditions" "C-B1" "C-B7" "Gate 2 DONE: attempt 5 PASS WITH CONDITIONS, conditions A applied; ADR-0084 RATIFIED by Francesco 2026-10-15" "costs latency only, in O2"; do
    checkw R0546_Flip_Core.md "$t"
done
for t in "Stato: PRONTA DA MOSTRARE" "undici voci che mancavano" "(xxxviii)" "(xxxix)" "(xl)" "PASS, Q5 riaperta" "circa 120 KB" "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b" "nel caso O2" "si spende la seduta in più, a cui puoi rinunciare"; do
    checkw docs/a_q1_domande.md "$t"
done
# every item number the Italian A-Q1 lists exists in the ADR's A-Q1 (and the reverse), (i)-(xl)
N=$((N+1)); python3 - "$REL" <<'PY' && echo "  [PASS] the ADR's A-Q1 and the Italian A-Q1 list the same items (i)-(xl)" || { echo "  [FAIL] the two A-Q1 lists differ"; FAIL=1; }
import re,sys
rel=sys.argv[1]
def items(text):
    return set(re.findall(r'\(([ivxl]+)\) ', text))
adr=open(rel+'/docs/adr_0084.md',encoding='utf-8').read()
a=adr[adr.index('**A-Q1 - Ratification'):adr.index('**A-Q2 - (withdrawn)')]
it=open(rel+'/docs/a_q1_domande.md',encoding='utf-8').read()
b=it[it.index('### A-Q1 - '):it.index('### A-Q2 -')]
def rom(n):
    v={'i':1,'v':5,'x':10,'l':50}; t=0
    for i,c in enumerate(n):
        t+= -v[c] if i+1<len(n) and v[c]<v[n[i+1]] else v[c]
    return t
ia={rom(x) for x in items(a)}; ib={rom(x) for x in items(b)}
want=set(range(1,41))
print(sorted(want-ia), sorted(want-ib), sorted(ia^ib))
sys.exit(0 if ia==want and ib==want else 1)
PY
# 2026-10-15: the ratification banner added about 0.5 KB to the draft; "circa 120 KB" still holds (bound 121000)
N=$((N+1)); sz=$(wc -c < "$REL/docs/adr_0084.md"); if [ "$sz" -ge 119500 ] && [ "$sz" -le 121000 ]; then echo "  [PASS] the ADR is $sz bytes: 'circa 120 KB' on the Italian page and in the Release Document holds"; else echo "  [FAIL] the ADR is $sz bytes: the stated 120 KB is stale"; FAIL=1; fi
arith "n_1 under O1: the first re-anchor at field n_1 = 12.5 b (b = 224 us) is about field 2,800 = t 56 s at 50 fields/s: the cap of 100 is far inside t = 60 s (3,000 fields)" "60 * 50" 3000
arith "L_max <= 10 needs s_max + J <= 10,000 us: J below 7.9 ms with s_max 2.1 ms (in hundreds of us)" "(10000 - 2100) / 100" 79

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
arith "n_1 = 100 under O2: drift at 0.4 us a field, in nanoseconds" "100 * 400" 40000
arith "the longest re-anchor interval under O2, 12 x 100 fields, drift in nanoseconds (480 us)" "12 * 100 * 400" 480000
arith "the stack bound, an eighth of 16,384" "16384 / 8" 2048
arith "the stack bound against the measured 656-byte frame, in tenths" "2048 * 10 / 656" 31
arith "the measured frame 0x290 in bytes" "0x290" 656
arith "fw_mbox: 48 words of 4 bytes" "48 * 4" 192
arith "fw_mbox is a whole number of 64-byte lines" "192 % 64" 0
arith "fw_mbox's linked size 0xc0" "0xc0" 192
arith "fw_hist: (300 + 300 + 200) words of 4 bytes" "(300 + 300 + 200) * 4" 3200
arith "fw_hist's size 0xc80" "0xc80" 3200
arith "the shared block's four cells: 128 + 128 + 128 + 384" "128 + 128 + 128 + 384" 768
arith "the flip core's .bss addition: 768 + 192 + 3200 + 128 (g_flip_ctx aligned to 128)" "768 + 192 + 3200 + 128" 4288
arith "the .bss room: 8,388,608 + 5,060,736 - 1,486,032 - 9,075,160" "8388608 + 5060736 - 1486032 - 9075160" 2888152
arith "N = 5 events at jitter 0: cdrop + fdrop + frep" "692 + 185 + 856" 1733
arith "N = 5 events at jitter 2 ms" "743 + 237 + 959" 1939
arith "N = 5 events at jitter 0, in tenths of a percent of 12,800" "1733 * 1000 / 12800" 135
arith "N = 5 events at jitter 2 ms, in tenths of a percent" "1939 * 1000 / 12800" 151
arith "N = 6 events at jitter 0: 0 + 230 + 209" "0 + 230 + 209" 439
arith "N = 6 events at jitter 2 ms: 0 + 311 + 291" "0 + 311 + 291" 602
arith "N = 6 events at jitter 0, in tenths of a percent" "439 * 1000 / 12800" 34
arith "N = 6 events at jitter 2 ms, in tenths of a percent" "602 * 1000 / 12800" 47
arith "N = 5 cdrop 421 of 12,800 fields, in tenths of a percent" "421 * 1000 / 12800" 32
arith "N = 5 cdrop 945 of 12,800 fields, in tenths of a percent" "945 * 1000 / 12800" 73
arith "N = 4 cdrop 4559 of 12,800 fields, in percent" "4559 * 100 / 12800" 35
arith "N = 4 cdrop 4870 of 12,800 fields, in percent" "4870 * 100 / 12800" 38
arith "N = 4 cdrop 585 of 12,800 fields (the one-period hold), in tenths of a percent" "585 * 1000 / 12800" 45
arith "N = 4 cdrop 1362 of 12,800 fields (the one-period hold), in tenths of a percent" "1362 * 1000 / 12800" 106
arith "the beat: the field period against the display's, microseconds per field" "20000 - 19967" 33
arith "the beat brings the phase round every 606 fields" "20000 / 33" 606
arith "606 fields at 20 ms, in tenths of a second" "606 * 20 / 100" 121
arith "the explorer's largest run: 13,447,564 states squared over 2^40 (divide by 2^25 more for the collision chance over 2^65: about 4.9e-6)" "13447564 * 13447564 / (1 << 40)" 164
arith "the sigma lower bound: 512 rows in 20 ms, in hundredths of a row per ms" "512 * 100 / 20" 2560
arith "sigma = 512 rows / 19.2 ms, in hundredths" "512 * 100 * 10 / 192" 2666
arith "U at sigma 26.7 rows/ms, in microseconds: 20,000 - 512,000 / 26.7" "20000 - 512000 * 10 / 267" 824
arith "O1 needs at least ceil(0.9 x V_min) edges: V_min 16" "(16 * 9 + 9) / 10" 15
arith "L_max for a spacing of 2,100 us and J = 1,200 us" "(2100 + 1200 + 999) / 1000" 4
arith "the sigma values from 25.6 to 60 in steps of 0.05, plus one" "(600 - 256) / 5 + 1" 69
arith "the demo's end page: frame 12,770 at 50 fields/s, in whole seconds" "12770 / 50" 255
arith "the finale's first frame 11,000 at 50 fields/s, in seconds" "11000 / 50" 220
arith "wrap-spanning steps, 1,074 of 12,800 fields, in tenths of a percent" "1074 * 1000 / 12800" 83
arith "fstall: ten times the longest legitimate gap of 4 fields is below 50" "10 * 4" 40
arith "the teardown wait: four times 20 ms of a tag call" "4 * 20" 80
arith "the photographs: 20 Phase A steps x 3" "20 * 3" 60
arith "the calibration boot: step 0 (6 offsets x 2 s x 2) plus 20 steps of 6 s, in seconds (about three minutes with the re-anchors)" "6 * 2 * 2 + 20 * 6" 144

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; exit 0; else echo "A QUOTATION IS MISSING ($N checks)"; exit 1; fi
