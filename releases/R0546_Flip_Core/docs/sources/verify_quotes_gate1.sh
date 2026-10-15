#!/usr/bin/env bash
# R0546 Gate 1 - every passage docs/adr_0084.md, specs/flip_core.md, docs/a_q1_domande.md and the Release Document's Gate 1 section quote from the Manifest, an ADR,
# a frozen release's tool, the source tree or this Gate's prototype must be CONTAINED in the file it names (R0460's rule, restated in R0535's, R0543's, R0544's and this
# release's Gate 0 verify_quotes.sh: "A quotation that does not grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one
# space; markdown emphasis marks and backticks removed on both sides; GATE0_RESEARCH_PROTOCOL A-iv-ter).
#
# GIT FACTS ARE PINNED. Repository files are read with `git show <commit>:<path>`, never from the working tree, so later commits (the state file's R0546 row, this release's
# own files) cannot change what this script checks:
#   PIN  = 62c53946  main at Gate 1's start (R0546: Francesco's answers recorded)
#   PIN0 = d5be7717  main at Gate 0 (the commit Gate 0's verify_quotes.sh pins; it is an ancestor of PIN)
# This release's own files (docs/prototype/*, docs/sources/*) are read from the working tree. Gate 0's script is run first.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="$(cd "$HERE/../.." && pwd)"
PIN=62c53946
PIN0=d5be7717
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

echo "=== this Gate's prototype (working tree) ==="
checkw docs/prototype/p1_out/e_n4h1la.out "schedules=33695624 violating=0"
checkw docs/prototype/p1_out/e_n4h1im.out "schedules=33695624 violating=0"
checkw docs/prototype/p1_out/e_n3h0im.out "schedules=14514752 violating=0"
checkw docs/prototype/p1_out/e_n3h1la.out "schedules=6896574 violating=0"
checkw docs/prototype/p1_out/r_n4h1la.out "schedules=5000000 violating=0"
checkw docs/prototype/p1_out/r_n4h0la.out "violating=1747463"
checkw docs/prototype/p1_out/r_n3h0la.out "violating=1116476"
checkw docs/prototype/p1_out/m_MUT_SPLIT_WORD.out "violating=3412442"
checkw docs/prototype/p1_out/m_MUT_NO_UNCONSUMED.out "violating=4106973"
checkw docs/prototype/p1_out/m_MUT_REL_ALL.out "violating=1342980"
checkw docs/prototype/p1_out/m_MUT_BUSY_LATE.out "schedules=5000000 violating=0"
checkw docs/prototype/p1_threads_tsan.out "tsan warnings: 0"
checkw docs/prototype/p1_threads.out "NBUF=4 HOLD_VS=0 LATCHED=1 fields=20000"
checkw docs/prototype/p1_steady.out "N=3 hold=0"
checkw docs/prototype/p1_steady.out "1000/1000 1000/1000 1000/1000 1000/1000 1000/1000"
checkw docs/prototype/p3_flip_scan.out "[PASS] F8 the assembly's form"
checkw docs/prototype/p3_flip_scan.out "selftest: mutant 'a second bl in the assembly' fails F8 alone"
checkw docs/prototype/p3_den_scan_with_flip.out "[PASS] W9-9 the wrappers' sources: W4's includes, no HAL device names, helpers always_inline"
checkw docs/prototype/p3_den_scan_with_flip.out "[PASS] W9-8 the assembly's form: ldar; ldaxr; cmp; b.hi; wfe; ...; b dw_loop, the address from CTX_PUB, one bl"
checkw docs/prototype/p3_den_scan_selftest.out "selftest: mutant 'a second bl in the assembly' fails W9-8 alone"
checkw docs/prototype/p3_frozen_view_name.out "#ifdef AM_FLIP_CORE : off_view equals the base's off_view: False"
checkw docs/prototype/p3_frozen_view_name.out "#ifdef AM_CORES_FLIP: off_view equals the base's off_view: True"
checkw docs/prototype/p3_worker_listing_excerpt.txt "stp x29, x30, [sp, #-112]!"
checkw docs/prototype/p3_worker_listing_excerpt.txt "movk x4, #0xfe00, lsl #16"
checkw docs/prototype/p2_mbox_owner.out "main.c gov_present_gated (from line 1280) am_fb_rpi4_flip"
checkw docs/prototype/p2_mbox_owner.out "main.c ks_on_status (from line 2016) am_fb_rpi4_query_health"
checkw docs/prototype/p2_mbox_owner.out "main.c ks_storage_load (from line 1729)"
checkw docs/prototype/p2_mbox_owner.out "main.c vs_poll (from line 1182) am_fb_rpi4_set_vsync_once"

echo "=== this Gate's own texts agree with the prototype ==="
checkw docs/adr_0084.md "33,695,624 schedules for N = 4, hold one period, latched, 0 violations"
checkw docs/adr_0084.md "1,747,463 violations in 5,000,000 random schedules; the same with N = 3: 1,116,476"
checkw specs/flip_core.md "FW_CTL_OFF = 256"

echo "=== arithmetic the texts quote ==="
arith "four buffers' virtual height in rows" "4 * 512" 2048
arith "four buffers in bytes" "4 * 640 * 512 * 4" 5242880
arith "one buffer in 64-byte lines" "640 * 512 * 4 / 64" 20480
arith "one 20 ms period in 54 MHz ticks" "54000000 / 50" 1080000
arith "ticks per microsecond" "54000000 / 1000000" 54
arith "the 800 us blanking in ticks" "54000000 * 800 / 1000000" 43200
arith "30 lines of a 750-line frame at 50 Hz, in microseconds" "30 * 20000 / 750" 800
arith "720 active lines of a 750-line frame at 50 Hz, in microseconds" "720 * 20000 / 750" 19200
arith "the anchor's worst error over 250 periods, in microseconds: (2+2)/10 us times 250, in tenths of a microsecond times ten" "(2000 + 2000) * 250 / 10" 100000
arith "the stack bound, an eighth of 16,384" "16384 / 8" 2048
arith "the hold: one period plus one millisecond, in microseconds" "20000 + 1000" 21000

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; exit 0; else echo "A QUOTATION IS MISSING ($N checks)"; exit 1; fi
