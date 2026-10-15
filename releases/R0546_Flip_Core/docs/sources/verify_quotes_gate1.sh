#!/usr/bin/env bash
# R0546 Gate 1 (revision 2, after Gate 2 attempt 1's FAIL) - every passage docs/adr_0084.md, specs/flip_core.md, docs/a_q1_domande.md and the Release Document's Gate 1 sections quote from the Manifest, an ADR,
# a frozen release's tool, the source tree or this Gate's prototype must be CONTAINED in the file it names (R0460's rule, restated in R0535's, R0543's, R0544's and this
# release's Gate 0 verify_quotes.sh: "A quotation that does not grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one
# space; markdown emphasis marks and backticks removed on both sides; GATE0_RESEARCH_PROTOCOL A-iv-ter).
#
# GIT FACTS ARE PINNED. Repository files are read with `git show <commit>:<path>`, never from the working tree, so later commits (the state file's R0546 row, this release's
# own files) cannot change what this script checks:
#   PIN  = 62c53946  main at Gate 1's start (R0546: Francesco's answers recorded)
#   PIN0 = d5be7717  main at Gate 0 (the commit Gate 0's verify_quotes.sh pins; it is an ancestor of PIN)
#   PIN2 = 17e97ae9  main at Gate 2 attempt 1 (the review's commit; a descendant of PIN; the working tree is read for this release's own files)
# This release's own files (docs/prototype/*, docs/sources/*) are read from the working tree. Gate 0's script is run first.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="$(cd "$HERE/../.." && pwd)"
PIN=62c53946
PIN0=d5be7717
PIN2=17e97ae9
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
gitfact "the Gate 2 review file is unchanged since PIN2 (it is not edited by a Gate 1 revision)" git -C "$ROOT" diff --quiet "$PIN2" -- releases/R0546_Flip_Core/docs/gate2_review_attempt1.md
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

echo "=== the Gate 2 review (this release's committed file, working tree) ==="
checkw docs/gate2_review_attempt1.md "Verdict: FAIL (recommendation for Francesco's approval, not a gate-pass)"
checkw docs/gate2_review_attempt1.md "B1 - As specified, the hold makes four buffers behave like three."
checkw docs/gate2_review_attempt1.md "B3 - D11's application-model table and the stop rules misread the physics."
checkw docs/gate2_review_attempt1.md "A sync-latched offset leaves no seam."
checkw docs/gate2_review_attempt1.md "Nothing returns to Gate 0."

echo "=== this Gate's prototype, revision 2 (working tree) ==="
checkw docs/prototype/p1_out/e_n5_h1_o2.out "states=4840574 runs=7413113 violating_runs=0"
checkw docs/prototype/p1_out/e_n5_h1_o2.out "reuse_states=4266296"
checkw docs/prototype/p1_out/e_n4_h1_o2.out "states=339677 runs=518853 violating_runs=0"
checkw docs/prototype/p1_out/e_n4_h1_o2.out "reuse_states=242123"
checkw docs/prototype/p1_out/e_n5_h1_o1.out "violating_runs=0"
checkw docs/prototype/p1_out/e_n5_h0_o1.out "violating_runs=0"
checkw docs/prototype/p1_out/e_n3_h1_o2.out "states=62304"
checkw docs/prototype/p1_out/u_n4_h0_o2.out "violating_runs=22352"
checkw docs/prototype/p1_out/u_n5_h0_o2.out "violating_runs=163502"
checkw docs/prototype/p1_out/u_n5_h0_o2.out "M4: the displayed buffer is not in core 2's busy set (released while shown)"
checkw docs/prototype/p1_out/m5_MUT_SPLIT_WORD.out "violating_runs=915280"
checkw docs/prototype/p1_out/m5_MUT_NO_UNCONSUMED.out "violating_runs=68433"
checkw docs/prototype/p1_out/m5_MUT_REL_ALL.out "violating_runs=182693"
checkw docs/prototype/p1_out/m5_MUT_REL_EARLY.out "violating_runs=160300"
checkw docs/prototype/p1_out/m5_MUT_HOLD_ISSUE.out "violating_runs=212841"
checkw docs/prototype/p1_out/m5_MUT_BUSY_LATE.out "violating_runs=0"
checkw docs/prototype/p1_out/rm5_MUT_BUSY_LATE.out "runs=5000000 violating=0"
checkw docs/prototype/p1_out/r_n5_h1_o2.out "runs=5000000 violating=0"
checkw docs/prototype/p1_out/ru_n5_h0_o2.out "violating=4998081"
checkw docs/prototype/p1_out/rm5_MUT_REL_EARLY.out "violating=321494"
checkw docs/prototype/p1_threads_tsan.out "tsan warnings: 0"
checkw docs/prototype/p1_threads.out "NBUF=5 HOLD_VS=1 LATCHED=1 fields=20000"
checkw docs/prototype/p1_timed.out "R1_NEWTS  issue jitter  0 us : worst-u (cdrop+fdrop)/frep 666/667"
checkw docs/prototype/p1_timed.out "R1_SPEC   issue jitter 50 us : worst-u (cdrop+fdrop)/frep 1200/1199"
checkw docs/prototype/p1_timed.out "O2 H0        : 33488 unsafe events"
checkw docs/prototype/p1_timed.out "O2 R1_EXP    : 13156 unsafe events"
checkw docs/prototype/p1_timed.out "O2 H1        : 0 unsafe events"
checkw docs/prototype/p1_timed.out "H1  N=4  rt200:666(667)"
checkw docs/prototype/p1_timed.out "O1 H0  rt<= 200 : N=3 cdrop=1767  N=4 cdrop=171  N=5 cdrop=15  N=6 cdrop=2"
checkw docs/prototype/p1_timed.out "O2 H1  rt<=1000 : N=3 cdrop=7101  N=4 cdrop=934  N=5 cdrop=15  N=6 cdrop=2"
checkw docs/prototype/p1_timed.out "O2 H2  rt<=2000 : N=3 cdrop=7179  N=4 cdrop=1134  N=5 cdrop=15  N=6 cdrop=2"
checkw docs/prototype/p1_timed.out "w=2000 H1  N=5 : fl=12486 cdrop=0 fdrop=311 frep=291"
checkw docs/prototype/p1_timed.out "w=   0 H0  N=3 : fl=11566 cdrop=1232"
checkw docs/prototype/p3_flip_scan.out "[PASS] F8 the assembly's form: the descriptor is reloaded and tested before use"
checkw docs/prototype/p3_flip_scan.out "[PASS] F10 data addresses: only the allow-listed symbol (fw_mbox)"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'the descriptor is loaded once, before the wait (rev 1's shape, Gate 2 C2)' fails F8 alone"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'an extern read of machine memory (adrp + ldr of g_machine)' fails F10 alone"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'a second bl in the assembly' fails F8 alone"
checkw docs/prototype/p3_den_scan_with_flip.out "[PASS] W9-9 the wrappers' sources: W4's includes, no HAL device names, helpers always_inline"
checkw docs/prototype/p3_den_scan_with_flip.out "[PASS] W9-8 the assembly's form: ldar; ldaxr; cmp; b.hi; wfe; ...; b dw_loop, the address from CTX_PUB, one bl"
checkw docs/prototype/p3_den_scan_selftest.out "selftest: mutant 'a second bl in the assembly' fails W9-8 alone"
checkw docs/prototype/p3_frozen_view_name.out "#ifdef AM_FLIP_CORE : off_view equals the base's off_view: False"
checkw docs/prototype/p3_frozen_view_name.out "#ifdef AM_CORES_FLIP: off_view equals the base's off_view: True"
checkw docs/prototype/p3_worker_listing_excerpt.txt "stp x29, x30, [sp, #-192]!"
checkw docs/prototype/p3_worker_listing_excerpt.txt "movk x4, #0xfe00, lsl #16"
checkw docs/prototype/p2_mbox_owner.out "main.c gov_present_gated (from line 1280) am_fb_rpi4_flip"
checkw docs/prototype/p2_mbox_owner.out "main.c ks_on_status (from line 2016) am_fb_rpi4_query_health"
checkw docs/prototype/p2_mbox_owner.out "main.c ks_storage_load (from line 1729)"
checkw docs/prototype/p2_mbox_owner.out "main.c vs_poll (from line 1182) am_fb_rpi4_set_vsync_once"
checkw docs/prototype/fc_cells.h "FC_MAXBUF  5u"
checkw docs/prototype/fc_cells.h "n = (uint32_t)c->head - tail;"
checkw docs/prototype/smp_flip_worker.S "cbz     x19, .Lfw_pause"

echo "=== this Gate's own texts agree with the prototype ==="
checkw docs/adr_0084.md "0 violations over 339,677 and 4,840,574 visited states"
checkw docs/adr_0084.md "242,123 and 4,266,296 are states in which core 0 has re-drawn into a buffer that had been published before"
checkw docs/adr_0084.md "(22,352 and 163,502 violating runs)"
checkw docs/adr_0084.md "the split back word (915,280), unconsumed publications not reserved (68,433), every hold released at every look (182,693), a hold released one tick early (160,300), and a hold anchored at the issue instead of the reply (212,841)"
checkw docs/adr_0084.md "the timed model counts 33,488 unsafe events"
checkw docs/adr_0084.md "four drop 1.3 % of the fields when the offset is applied at once and 6-12 % when it is latched"
checkw docs/adr_0084.md "five drop 0.1 %"
checkw specs/flip_core.md "FW_CTL_OFF = 256"
checkw specs/flip_core.md "4,840,574 states for N = 5, H1, latched, tick 1; 339,677 for N = 4"
checkw docs/prototype/README.md "4,840,574 states, 4,266,296 with reuse"
checkw docs/prototype/README.md "22,352 violating runs at N = 4, 163,502 at N = 5"

echo "=== arithmetic the texts quote ==="
arith "five buffers' virtual height in rows (the largest count in the bounds)" "5 * 512" 2560
arith "four buffers' virtual height in rows (the smallest)" "4 * 512" 2048
arith "five buffers in bytes" "5 * 640 * 512 * 4" 6553600
arith "one buffer in bytes" "640 * 512 * 4" 1310720
arith "one buffer in 64-byte lines" "640 * 512 * 4 / 64" 20480
arith "one 20 ms period in 54 MHz ticks" "54000000 / 50" 1080000
arith "ticks per microsecond" "54000000 / 1000000" 54
arith "the anchor's worst error per period, in nanoseconds: (2 us + 2 us) / 10" "(2000 + 2000) / 10" 400
arith "n_1 for a timing budget b of 400 us: b / 1.6 us, in nanoseconds" "400 * 1000 / 1600" 250
arith "the stop floor on b: 100 fields times 1.6 us per field, in microseconds" "100 * 1600 / 1000" 160
arith "the stack bound, an eighth of 16,384" "16384 / 8" 2048
arith "the stack bound against revision 1's 112-byte chain, whole times" "2048 / 112" 18
arith "the stack bound against revision 2's 192-byte frame, whole times" "2048 / 192" 10
arith "the hold: one period plus the 1 ms margin, in microseconds" "20000 + 1000" 21000
arith "N = 5 cdrop 15 of 12,800 fields, in hundredths of a percent" "15 * 10000 / 12800" 11
arith "N = 4 cdrop 171 of 12,800 fields (O1/H0 with bursts), in tenths of a percent" "171 * 1000 / 12800" 13
arith "N = 4 cdrop 764 of 12,800 fields (O2/H1, rt up to 200 us), in percent" "764 * 100 / 12800" 5
arith "N = 4 cdrop 1567 of 12,800 fields (O2/H1, rt up to 4 ms), in percent" "1567 * 100 / 12800" 12
arith "wrap-spanning steps, 1,074 of 12,800 fields, in tenths of a percent" "1074 * 1000 / 12800" 83
arith "the field period the governor uses against the display's: the beat, microseconds per field" "20000 - 19967" 33
arith "the demo's end page: frame 12,770 at 50 fields/s, in whole seconds" "12770 / 50" 255
arith "the finale's first frame 11,000 at 50 fields/s, in seconds" "11000 / 50" 220

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; exit 0; else echo "A QUOTATION IS MISSING ($N checks)"; exit 1; fi
