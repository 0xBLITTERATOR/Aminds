#!/usr/bin/env bash
# R0546 Gate 0 - every passage docs/gate0_research.md (and the Release Document) quotes from the Manifest, an ADR, the state file, a frozen release's
# evidence, a board capture, the source tree or one of this release's excerpts must be CONTAINED in the file it names (R0460's rule, restated in R0535's,
# R0543's and R0544's verify_quotes.sh: "A quotation that does not grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of
# blanks -> one space; markdown emphasis marks and backticks removed on both sides; GATE0_RESEARCH_PROTOCOL A-iv-ter).
#
# GIT FACTS ARE PINNED. Repository files are read with `git show <commit>:<path>`, never from the working tree, so the state file's row for R0546 (added
# after the pin) and any later commit cannot change what this script checks:
#   PIN  = d5be7717  main as the task named it (R0544: Francesco's answers recorded)
#   PIN2 = d45232f4  the first commit that carries R0544's draft ADR-0083 (releases/R0544_Cores_Acceptance/docs/adr_0083.md)
# This release's own excerpts (docs/sources/*.txt, display_sweep.out) are read from the working tree.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
PIN=d5be7717
PIN2=d45232f4
FAIL=0; N=0
flat_stdin() { tr '\n\t' '  ' | tr -d '*`' | tr -s ' '; }
q() { printf '%s' "$1" | tr -d '*`' | tr -s ' '; }
checkp() {  # checkp <repo-relative file at PIN> <string>
    N=$((N+1))
    if ! git -C "$ROOT" cat-file -e "$PIN:$1" 2>/dev/null; then echo "  [FAIL] $PIN:$1 is missing"; FAIL=1; return; fi
    if git -C "$ROOT" show "$PIN:$1" | flat_stdin | LC_ALL=C /bin/grep -a -q -F -- "$(q "$2")"; then echo "  [PASS] $1: \"$2\""
    else echo "  [FAIL] $PIN:$1 does NOT contain: \"$2\""; FAIL=1; fi
}
checkp2() {  # checkp2 <repo-relative file at PIN2> <string>
    N=$((N+1))
    if ! git -C "$ROOT" cat-file -e "$PIN2:$1" 2>/dev/null; then echo "  [FAIL] $PIN2:$1 is missing"; FAIL=1; return; fi
    if git -C "$ROOT" show "$PIN2:$1" | flat_stdin | LC_ALL=C /bin/grep -a -q -F -- "$(q "$2")"; then echo "  [PASS] $1 @$PIN2: \"$2\""
    else echo "  [FAIL] $PIN2:$1 does NOT contain: \"$2\""; FAIL=1; fi
}
checkw() {  # checkw <file relative to docs/sources> <string>   (this release's own excerpt, working tree)
    N=$((N+1))
    if [ ! -f "$HERE/$1" ]; then echo "  [FAIL] $1 is missing"; FAIL=1; return; fi
    if flat_stdin < "$HERE/$1" | LC_ALL=C /bin/grep -a -q -F -- "$(q "$2")"; then echo "  [PASS] docs/sources/$1: \"$2\""
    else echo "  [FAIL] docs/sources/$1 does NOT contain: \"$2\""; FAIL=1; fi
}
arith() {  # arith <description> <expression> <expected>
    N=$((N+1))
    local got; got=$(( $2 ))
    if [ "$got" = "$3" ]; then echo "  [PASS] $1: $2 = $3"; else echo "  [FAIL] $1: $2 = $got, expected $3"; FAIL=1; fi
}
gitfact() {  # gitfact <description> <command...>
    N=$((N+1)); local d="$1"; shift
    if "$@" >/dev/null 2>&1; then echo "  [PASS] $d"; else echo "  [FAIL] $d"; FAIL=1; fi
}

MAN=Aminds_Development_Manifest_v2.1.md
ST=COMPONENTS_ON_CORES_MILESTONE_STATE.md
A72=docs/adr/0072-presentation-detached.md
A73=docs/adr/0073-smp-substrate-sources.md
A79=docs/adr/0079-cores-allocation-and-schedule-contract.md
A80=docs/adr/0080-denise-replay-on-core-1-cores-schedule.md
A82=docs/adr/0082-cores-default-flip.md
R10=releases/R0510_Present_At_Vblank/R0510_Present_At_Vblank.md
R10R=releases/R0510_Present_At_Vblank/docs/board_sitting_2026-10-02/reading.md
NBS=NEXT_BENCH_SITTING.md
HAL=src/hal/rpi4
R43T=releases/R0543_Cores_Default_Flip/tests/target
R44G0=releases/R0544_Cores_Acceptance/docs/gate0_research.md

echo "=== git facts (the pins exist; this Gate changed nothing outside its own folder and the state file) ==="
gitfact "PIN $PIN is a commit" git -C "$ROOT" cat-file -e "$PIN^{commit}"
gitfact "PIN2 $PIN2 is a commit" git -C "$ROOT" cat-file -e "$PIN2^{commit}"
gitfact "PIN is an ancestor of PIN2" git -C "$ROOT" merge-base --is-ancestor "$PIN" "$PIN2"
# 2026-10-15 (ADR-0084 ratification): these facts are about the pre-ratification commit PRE (81ab743c), not a moving HEAD;
# the ratification edits docs/adr by design (notes in ten ADRs and the new ADR-0084), as Gate 3 edits src and tests by design.
PRE=81ab743c
gitfact "no tracked change under src, include, reference, tests, tools, CMakeLists.txt, the Manifest and the Roadmap since HEAD" \
    git -C "$ROOT" diff --quiet HEAD -- src include reference tests tools CMakeLists.txt Aminds_Development_Manifest_v2.1.md Aminds_Strategic_Roadmap_v2.1.md
gitfact "docs/adr at the pre-ratification commit $PRE equals the release base 62c53946's (the draft applied nothing to any other document)" \
    git -C "$ROOT" diff --quiet 62c53946 "$PRE" -- docs/adr
gitfact "no untracked file under src, include, reference, tests, tools, docs/adr" \
    test -z "$(git -C "$ROOT" ls-files --others --exclude-standard -- src include reference tests tools docs/adr)"

echo "=== Manifest v2.1 and CLAUDE.md ==="
checkp $MAN "run beside them from published state"
checkp $MAN "no cross-core wait inside a line"
checkp $MAN "Changes should be limited to the smallest scope required to achieve the intended result."
checkp CLAUDE.md "uncertain hardware behavior is investigated against the Authorized Technical Ground Truth"
checkp CLAUDE.md "actual Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is performed by Francesco alone"

checkp Aminds_Strategic_Roadmap_v2.1.md "hardens all four as worker candidates"

echo "=== ADR-0073 (sources) ==="
checkp $A73 "the Linux kernel's GIC driver and device trees, the firmware's closed binaries, QEMU, and any Arm document other than those named, each needs asking"
checkp $A73 "the BCM2711 datasheet remains primary on how the SoC wires it"

echo "=== ADR-0079 (the allocation and the W-rules) ==="
checkp $A79 "Cores 2 and 3 stay in R0535's idle loop: no worker, no record, no cell."
checkp $A79 "W1 One worker. The amendment names Denise's replay only."
checkp $A79 "Nothing else: not uart0_*, not mmu_*, not the framebuffer, audio or storage drivers."
checkp $A79 "no literal load of a UART, mailbox, PMU or interrupt-controller MMIO base"
checkp $A79 "never unmasks an interrupt (DAIF all 1, D2.2)"
checkp $A79 "-mgeneral-regs-only stays (R0533 Q3)"
checkp $A79 "waits for presentation on a core, which can flip by polling CNTPCT_EL0 without a GIC"
checkp $A79 "is not built unless a placement needs an interrupt"

echo "=== ADR-0072 (presentation; E-PRES-FULL; C-PRES-MIX; Form C) ==="
checkp $A72 "1,074 of State of the Art's 12,800 field wraps (8.4 %) fall in a step that goes on to deliver window rows of the new field"
checkp $A72 "so the presented frame there holds the new field's top rows over the old field's"
checkp $A72 "of the 1,029 presented frames in which Form C (Alternatives 13) differs from HEAD, 1,011 differ only in rows that equal the same buffer's rows two flips earlier"
checkp $A72 "always in the upper half of the picture"
checkp $A72 "Capricorn One and Workbench 1.3 have none"
checkp $A72 "nobody has seen it (no board run)"
checkp $A72 "this release moves where presentation runs, not what the board shows"
checkp $A72 "the coherent frame is the shape a presentation process on another core takes"
checkp $A72 "on cores it would be a wait, which §17.3 forbids, so Components on Cores must replace it (R-PRES-FULL)"
checkp $A72 "would stop the machine on a long blit that HEAD runs"
checkp $A72 "It is a second synchronisation point, not a barrier"
checkp $A72 "stays open as a later, small release (C-PRES-MIX's trigger)"
checkp $A72 "The drain stores a marker's lace/lof into the log (field_lace, field_lof) immediately before it calls on_frame"
checkp $A72 "512 rows"
checkp $A72 "decided 2026-10-06: HEAD's mix (Form H)"

echo "=== ADR-0080 (cells), ADR-0082 (the default) ==="
checkp $A80 "own cell, 128 B, 128-aligned"
checkp $A82 "a directory first configured without the ROM stays OFF when the ROM is added later"
checkp $A82 "Rule CD7"
checkp $A82 "AMINDS_VSYNC_LEAD_US (a parameter read only with the AMINDS_VSYNC_ALIGN term)"
checkp $A82 "It merges to main at the freeze only if the sitting reads tier 1, or tier 2 accepted by Francesco"
checkp $A82 "The merge waits for that statement; silence is not consent."

echo "=== the state file (rows R0510, G-GIC, R-PRES-FULL, R-CORES-STALEDIR, the R0543 words) ==="
checkp $ST "a machine step can last 14 ms, so an in-loop poll misses the vsync by up to a field; the firmware's vsync tag returns ≥ 1.5 ms after the sync"
checkp $ST "Francesco's decision 2026-10-02: wait for presentation on another core (Components on Cores)"
checkp $ST "or the wish to give R0510-B its timer"
checkp $ST "E-PRES-FULL expires at Components on Cores"
checkp $ST "Persiste il tearing"
checkp $ST "R0543: tearing uguale a prima, nessun peggioramento."
checkp $ST "a build directory first configured without the ROM stays OFF when the ROM is added later"

echo "=== R0510: the Release Document, the sitting record, the bench notes ==="
checkp $R10 "A flip timed from inside the machine loop cannot hit a vblank."
checkp $R10 "The firmware's vsync tag returns ≥ 1.5 ms after the sync."
checkp $R10 "a step lasts up to 14 ms (max_step_cck 51,000)"
checkp $R10 "well under the 800 µs blanking interval"
checkp $R10 "The flip has to be issued asynchronously"
checkp $R10 "a binary search over the call instant: ≤ 10 calls, ≤ 200 ms"
checkp $R10 "Another core running presentation"
checkp $R10 "beat about once in 600 fields"
checkp $R10 "R0510-B is PARKED at Gate 0"
checkp $R10R "19445 19992 19995 19994 19996 19995 19993 19996 19994 19996 us"
checkp $R10R "the first call waited a partial period from an arbitrary phase"
checkp $R10R "218 / 218"
checkp $R10R "4678 / 12527"
checkp $R10R "19,996"
checkp $R10R "19999–20000"
checkp $R10R "767,145"
checkp $R10R "| replaced | 243 | fields never shown |"
checkp $R10R "Above it the previous frame, below it the new one"
checkp $R10R "the band above the tear is one field behind, so it shows the opposite phase of the strobe"
checkp $R10R "da t=155 a t=190 c'è ancora video non sincronizzato nelle prime linee in alto dello schermo"
checkp $R10R "tag stays hypothesis-grade in provenance (named in the Raspberry Pi kernel tree, absent from the property-interface wiki)"
checkp $NBS "il tag del firmware ritorna ≥ 1,5 ms dopo il vsync"

echo "=== the source tree at the pin (the flip's path, the mailbox, the options) ==="
checkp $HAL/main.c "the flip's round-trip blocked the core for up to 1,846 us against the FIFO's ~577 us"
checkp $HAL/main.c "hypothesis-grade until that probe, measured since"
checkp $HAL/main.c "gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck);"
checkp $HAL/main.c "if (g_vs.pending) g_vs.replaced++;"
checkp $HAL/main.c "g_fb.back_parity = p ^ 1u; /* draw the next field into the other */"
checkp $HAL/main.c "am_fb_rpi4_flip(&g_fb, p); /* present the just-drawn buffer, or pair (D2, A2.D3 b) */"
checkp $HAL/main.c "if (am_fb_rpi4_query_health(&temp_mC, &thr)) {"
checkp $HAL/main.c "static void ks_field(void *ctx)"
checkp $HAL/main.c "vs_poll(); /* R0510-B: the deferred flip, if its vsync is due */"
checkp $HAL/am_fb_rpi4.c "g_wait_hook(g_wait_hook_ctx); /* R0447 boot 10: feed the audio FIFO while spinning */"
checkp $HAL/am_fb_rpi4.c "fb_post_virt_offset(fb, parity); /* also sets fb->last_flip_parity */"
checkp $HAL/am_fb_rpi4.c "static volatile uint32_t g_mbox[MBOX_BUF_WORDS]"
checkp $HAL/am_fb_rpi4.c "#define TAG_SET_VIRT_OFFSET 0x00048009u"
checkp $HAL/am_fb_rpi4.c "#define TAG_SET_VSYNC 0x0004800Eu"
checkp $HAL/am_fb_rpi4.c "fb->double_buffered = (fb->virt_height >= 2u * fb->height) ? 1 : 0;"
checkp $HAL/am_fb_rpi4.c "static void fb_on_frame(void *ctx)"
checkp $HAL/am_fb_rpi4.h "#define AM_FB_RPI4_REQ_WIDTH AM_CHIPSET_PAL_STD_WINDOW_PERIODS"
checkp $HAL/am_fb_rpi4.h "#define AM_FB_RPI4_REQ_HEIGHT (AM_CHIPSET_PAL_STD_WINDOW_LINES * 2u)"
checkp include/aminds/am_chipset.h "#define AM_CHIPSET_PAL_STD_WINDOW_PERIODS 640u"
checkp include/aminds/am_chipset.h "#define AM_CHIPSET_PAL_STD_WINDOW_LINES 256u"
checkp include/aminds/am_timing.h "#define AM_TIMING_CCK_HZ_PAL 3546895u"
checkp $HAL/mmu.c "| DESC_AP_RW_EL1 | DESC_SH_INNER | DESC_AF | DESC_NS;"
checkp $HAL/mmu.c "| DESC_AP_RW_EL1 | DESC_SH_NONE | DESC_AF | DESC_NS"
checkp $HAL/config.txt "hdmi_group=1"
checkp $HAL/config.txt "hdmi_mode=19"
checkp $HAL/smp_entry.S "cmp x21, #1"
checkp $HAL/smp_entry.S "b.eq smp_den_worker"
checkp $HAL/smp_entry.S "cores 2 and 3 keep the wfe loop below"
checkp $HAL/CMakeLists.txt "AND NOT AMINDS_VSYNC_ALIGN"
checkp $HAL/CMakeLists.txt "AND NOT AMINDS_VSYNC_PROBE)"

echo "=== R0543's captures (the shipped cores image, read in place at the pin) ==="
checkp $R43T/r0543_2_f_sota.log "max_step_cck=45210"
checkp $R43T/r0543_2_f_sota.log "max_drain_gap_us=13587"
checkp $R43T/r0543_2_f_sota.log "vs: off"
checkp $R43T/r0543_2_f_sota.log "pres_inline=0 pres_peak=200/706"
checkp $R43T/r0543_3_f_capricorn.log "max_step_cck=178"
checkp $R43T/r0543_6_f_wb13.log "max_step_cck=182"
checkp $R43T/r0543_2_f_sota.log "ratio=100"

echo "=== R0544 (Gate 0 at the pin; the draft ADR-0083 at PIN2) ==="
checkp $R44G0 "3.9-4.3 k (4,126 / 3,943 / 4,348 on the three titles)"
checkp $R44G0 "R0510-B is the only reason in the register to place presentation"
checkp $R44G0 "A presentation worker on its own core has no step to wait for"
checkp2 releases/R0544_Cores_Acceptance/docs/adr_0083.md "R0546 is the release expected to fire it"
checkp2 releases/R0544_Cores_Acceptance/docs/adr_0083.md "E-PRES-FULL stands while presentation runs on the bus core; a placement of presentation off core 0 replaces it first."
checkp2 releases/R0544_Cores_Acceptance/docs/adr_0083.md "the closing reading is repeated on the new image by the same rule"
checkp2 releases/R0544_Cores_Acceptance/docs/adr_0083.md "The closure audit is a proposal, and it comes after R0546."

echo "=== R0456 and R0463 (earlier sweeps of the datasheet), R0440 (the firmware wiki copy) ==="
checkp releases/R0456_Presentation_Coherency/docs/gate2_review_attempt1.md "\"HVS\" appears once, as an IRQ name."
checkp releases/R0456_Presentation_Coherency/docs/gate2_review_attempt1.md "The one assumption that is not an ARM fact:"
checkp releases/R0456_Presentation_Coherency/docs/gate2_review_attempt1.md "mbox_call opens with a third dsb sy"
checkp releases/R0463_SD_Storage_Path/docs/sources/bcm2711_sd_emmc_absence.txt "Pixel Valve 0 61 RNG"
checkp releases/R0440_Display_DMA_Line_Copy/docs/sources/firmware_mailbox_property_interface.md "#### Set virtual offset"
checkp releases/R0440_Display_DMA_Line_Copy/docs/sources/firmware_mailbox_property_interface.md "The response may not be the same as the request so it must be checked. May be the previous offset or 0 for unsupported."

echo "=== this release's excerpts (DDI 0487 M.d; the BCM2711 datasheet; the sweep's output) ==="
checkw ddi0487_md_d7_5_9_5_dc_by_va_to_poc.txt "sha256 80d589a4645feba6bdb9d77edfaf04d4394d5d5444a4c41f97cf4fdd20eee3d5"
checkw ddi0487_md_d7_5_9_5_dc_by_va_to_poc.txt "cache maintenance instructions that operate by VA to the PoC affect the caches of other PEs in the shareability domain described by the shareability attributes of the VA supplied with the instruction."
checkw ddi0487_md_d7_5_9_5_dc_by_va_to_poc.txt "All PEs in the same Inner Shareable shareability domain as the PE executing the instruction"
checkw ddi0487_md_d7_5_9_5_dc_by_va_to_poc.txt "Table D7-3 PEs affected by cache maintenance instructions to the PoC"
checkw ddi0487_md_d12_physical_counter.txt "This provides a uniform view of system time"
checkw ddi0487_md_d12_physical_counter.txt "A physical counter, which gives access to the count value of the system counter."
checkw ddi0487_md_d12_physical_counter.txt "The CNTPCT_EL0 register holds the current physical counter value."
checkw ddi0487_md_d12_physical_counter.txt "Reads of CNTPCT_EL0 can occur speculatively and out of order relative to other instructions executed on the same PE."
checkw bcm2711_display_names_only.txt "sha256 d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78"
checkw bcm2711_display_names_only.txt "HVS"
checkw bcm2711_display_names_only.txt "Pixel Valve 0"
checkw bcm2711_display_names_only.txt "Pixel Valve 1 & 4"
checkw bcm2711_display_names_only.txt "Pixel Valve 2"
checkw bcm2711_display_names_only.txt "BSC7 masters are dedicated for use by the HDMI interfaces and should not be accessed by user programs."
checkw display_sweep.out "datasheet sha256: d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78"
checkw display_sweep.out "wiki sha256: 1197d7f52ae2ce6b731bb1ea8e1fce93df4395983629994069e71d498160dd8b"
checkw display_sweep.out "datasheet HVS 1 line(s)"
checkw display_sweep.out "datasheet Pixel Valve 4 line(s)"
checkw display_sweep.out "datasheet vsync 2 line(s)"
checkw display_sweep.out "datasheet HDMI 7 line(s)"
checkw display_sweep.out "datasheet display 5 line(s)"
checkw display_sweep.out "datasheet framebuffer 0 line(s)"
checkw display_sweep.out "datasheet scan-out 0 line(s)"
checkw display_sweep.out "datasheet blanking 0 line(s)"
checkw display_sweep.out "datasheet line counter 0 line(s)"
checkw display_sweep.out "datasheet PV_ 0 line(s)"
checkw display_sweep.out "wiki vsync 0 line(s)"
checkw display_sweep.out "wiki 0x0004800e 0 line(s)"
checkw display_sweep.out "7867:HVS"

echo "=== arithmetic the research quotes ==="
arith "a step of 45,210 cck in microseconds (truncated)" "45210 * 1000000 / 3546895" 12746
arith "a step of 51,000 cck in microseconds (truncated)" "51000 * 1000000 / 3546895" 14378
arith "one framebuffer half in bytes (640 x 512 x 4)" "640 * 512 * 4" 1310720
arith "...in 64-byte cache lines" "640 * 512 * 4 / 64" 20480
arith "three halves" "3 * 640 * 512 * 4" 3932160
arith "four halves" "4 * 640 * 512 * 4" 5242880
arith "the 800 us blanking in 54 MHz ticks" "54000000 * 800 / 1000000" 43200
arith "one 20 ms period in 54 MHz ticks" "54000000 * 20 / 1000" 1080000
arith "1,846 us against the 800 us blanking, in tenths" "1846 * 10 / 800" 23

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; exit 0; else echo "A QUOTATION IS MISSING ($N checks)"; exit 1; fi
