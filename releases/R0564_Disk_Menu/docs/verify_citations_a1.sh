#!/usr/bin/env bash
# verify_citations_a1.sh - R0564: re-greps every file:line that ADR-0086 Amendment A1's draft (docs/adr_0086_amendment_a1.txt) and the
# spec's revision 3 delta (specs/disk_menu_rev3_delta.txt) cite. Extends specs/verify_citations_gate1.sh's form with `r`, a citation of
# a file AT A COMMIT (the code is cited at the base tree a2b1e900, whose src/ and include/ are main's; the branch has edited some files).
# Run from any worktree of the repository:  bash releases/R0564_Disk_Menu/docs/verify_citations_a1.sh
# Rows:  c <path> <from> <to> <fixed string>          (the working tree)
#        r <commit> <path> <from> <to> <fixed string> (git show <commit>:<path>)
set -u
ROOT="$(git rev-parse --show-toplevel)"; cd "${ROOT}"
pass=0; fail=0
chk() {   # label text-on-stdin from to string
  local l="$1" a="$2" b="$3" s="$4"
  if awk -v a="$a" -v b="$b" -v s="$s" 'NR>=a && NR<=b && index($0,s) {f=1} END{exit f?0:1}'; then
    echo "[PASS] ${l}:${a}-${b}  ${s}"; pass=$((pass+1))
  else echo "[FAIL] ${l}:${a}-${b}  ${s}"; fail=$((fail+1)); fi
}
c() { if [ ! -f "$1" ]; then echo "[FAIL] $1: no such file"; fail=$((fail+1)); return; fi; chk "$1" "$2" "$3" "$4" < "$1"; }
r() { if ! git cat-file -e "$1:$2" 2>/dev/null; then echo "[FAIL] $1:$2: not in that commit"; fail=$((fail+1)); return; fi
      chk "$1:$2" "$3" "$4" "$5" < <(git show "$1:$2"); }   # process substitution: chk runs in this shell, so its counts stand
B=a2b1e900
A=docs/adr/0086-disk-menu.md
G=releases/R0564_Disk_Menu/docs/gate3
P=releases/R0564_Disk_Menu/docs/gate0/panel_cost_out.txt

# --- the ADR's own clauses that A1 replaces or annotates
c $A 140 140 "Composition point: inside \`fb_on_line\`"
c $A 140 140 "so that \`fb_on_line\` itself gains one compare, one branch and one call, and T-ID compares its existing loops unchanged"
c $A 141 141 "Why not at the publication"
c $A 141 141 "the copy replaces the stores it skips"
c $A 142 142 "Visibility is latched once per presentation unit"
c $A 144 144 "That its per-column cost equals Denise's is an assumption"
c $A 145 145 "Cost, computed, not measured"
c $A 263 263 "| 18 | ADR-0058 A2's placement sentence"
c $A 264 264 "| 19 | ADR-0058 A3.D4 cost table"
c $A 267 267 "| 22 | ADR-0081 D8.4"
c $A 269 269 "| 23a"
c $A 341 341 "8. **T-PANEL:**"
c $A 342 342 "9. **T-HASH:**"
c $A 343 343 "returns the release to Gate 1"
c $A 371 371 "**R-DM-COST** (new)"
# --- the annotations applied at ratification, which A1 re-annotates
c docs/adr/0058-display-fidelity-mapping.md 693 697 "ONE test per line, at the top of \`fb_on_line\`"
c docs/adr/0058-display-fidelity-mapping.md 712 712 "Amended by ADR-0086 (R0564)"
c docs/adr/0058-display-fidelity-mapping.md 1205 1205 "Annotated by ADR-0086 (R0564)"
c docs/adr/0081-denise-replay-on-core-1-board-instruments.md 146 146 "Annotated by ADR-0086 (R0564)"
c docs/adr/0084-flip-core.md 309 309 "With the cut on, a full log runs \`ks_cut\` in the clock"
c docs/adr/0084-flip-core.md 311 311 "Annotated by ADR-0086 (R0564)"
c docs/adr/0084-flip-core.md 101 101 "Core 0 keeps the drain, the draw, the clean and the governor"
c docs/adr/0072-presentation-detached.md 38 38 "both sinks' attach and detach return \`AM_ERROR_INVALID_ARGUMENT\`"
# --- the machine's call sites and the sink's storage (base tree)
r $B src/machine/am_bus.c 1624 1624 "bus->display->on_line(bus->display->ctx, &line)"
r $B src/machine/am_bus.c 1730 1730 "bus->display->on_line(bus->display->ctx, &line)"
r $B src/machine/am_bus.c 1758 1758 "bus->display->on_line(bus->display->ctx, &line)"
r $B src/machine/am_bus.c 873 873 "nothing is copied"
r $B src/machine/am_bus.c 902 902 "bus->display = sink;"
r $B src/machine/am_bus.c 886 886 "belong to the CURRENT sink"
r $B include/aminds/am_bus.h 551 551 "const struct am_display_sink *display;"
r $B include/aminds/am_display_sink.h 106 106 "am_display_line_fn  on_line;"
r $B src/hal/rpi4/guest.c 915 915 "am_machine_attach_display_sink(m, disp)"
r $B src/machine/am_cores.c 61 61 "unsigned am_cores_worker_run(am_cores_t *c)"
r $B src/machine/am_cores.c 54 54 "am_denise_replay(den, rec)"
r $B src/hal/rpi4/smp_den_worker_main.c 13 13 "am_cores_worker_run(c)"
# --- the board's sink, the latch points, the line function (base tree)
r $B src/hal/rpi4/main.c 830 830 "static am_display_sink_t g_fb_sink;"
r $B src/hal/rpi4/main.c 4028 4028 "g_fb_sink = am_fb_rpi4_sink(&g_fb);"
r $B src/hal/rpi4/main.c 4050 4050 "guest_run_kickstart(&g_machine, &g_fb_sink"
r $B src/hal/rpi4/main.c 4020 4020 "The R-PO measurement stages below are"
r $B src/hal/rpi4/main.c 2081 2087 "no write to any machine object"
r $B src/hal/rpi4/main.c 2097 2097 "if (!lace || lof) {"
r $B src/hal/rpi4/main.c 2098 2098 "(void)fc0_cut(&fb->fc"
r $B src/hal/rpi4/main.c 1436 1436 "if (!lace || lof) {"
r $B src/hal/rpi4/main.c 1446 1446 "am_fb_rpi4_flip(&g_fb, p);"
r $B src/hal/rpi4/main.c 1453 1453 "fc_cut_publish();"
r $B src/hal/rpi4/am_fb_rpi4.c 890 890 "static void fb_on_line(void *ctx, const am_display_line_t *line)"
r $B src/hal/rpi4/am_fb_rpi4.c 908 908 "bh_frame_row(line->vpos"
r $B src/hal/rpi4/am_fb_rpi4.c 1015 1015 "for (; x < cols && x < fb->width; x++)"
r $B src/hal/rpi4/am_fb_rpi4.c 1036 1036 "for (; x < cols && x < fb->width; x++)"
r $B src/hal/rpi4/am_fb_rpi4.c 429 429 "static uint32_t g_xrgb_lut[4096];"
r $B src/hal/rpi4/am_fb_rpi4.c 1044 1044 "static void fb_on_line_c0p"
r $B src/hal/rpi4/am_fb_rpi4.c 1049 1049 "c0p_end_inner(C0P_DRAW, t0)"
r $B src/hal/rpi4/am_fb_rpi4.c 1090 1090 "fb->fc_cut_hook(fb->fc_cut_ctx)"
r $B src/hal/rpi4/am_fb_rpi4.c 1096 1096 "am_display_sink_t am_fb_rpi4_sink(am_fb_rpi4_t *fb)"
r $B src/hal/rpi4/am_fb_rpi4.c 1100 1102 "s.on_line = fb_on_line"
r $B tests/check_board_hash.sh 333 333 "(12) R0542 (ADR-0081 D8.4)"
r $B tests/check_board_hash.sh 360 360 "fb_on_line's first statement is the AM_CORES_FRAME_HASH tap"
# --- Gate 0's cost numbers
c $P 4 4 "menu CLOSED: one compare and branch per drawn line"
c $P 9 9 "copy  3980- 4389"
c $P 20 20 "2,454 us to the -5,000 us floor"
c $P 21 21 "3216 cycles a line of headroom"
# --- the Gate 3 evidence
c $G/tid/tid_verdict_c04efd0b.txt 1 10 "T-ID: FAIL"
c $G/tid/tid_verdict_c04efd0b.txt 1 10 "ldrh w5, [x7], #2 | and x5, x5, #0xfff | ldr w5, [x9, x5, lsl #2] | str w5, [x6], #4 | str w5, [x8], #4 | cmp x10, x6"
c $G/tid/tid_verdict_c04efd0b.txt 1 10 "89 instructions only in ON outside it"
c $G/tid/tid_verdict_experiment_b.txt 1 10 "T-ID: FAIL"
c $G/tid/option_s_word_diff.txt 1 200 "== option S (128 instructions; base 128)"
c $G/tid/option_s_word_diff.txt 1 200 "differing words: 88"
c $G/tid/option_s_word_diff.txt 1 200 "== option S3 (128 instructions; base 128)"
c $G/tid/option_s_word_diff.txt 1 200 "adrp x8, 5e7000 <g_store+0x3b80>  |  option: adrp x8, 615000 <g_store+0x4740>"
c $G/tid/option_s_alignment_and_drain.txt 1 10 "doubled head 0x80ac0 mod16=0"
c $G/tid/option_s_alignment_and_drain.txt 1 10 "doubled head 0x81318 mod16=8"
c $G/tid/option_s_alignment_and_drain.txt 1 10 "expS3"
c $G/tid/option_s_alignment_and_drain.txt 8 20 "ldr	x0, [x19, #40]"
c $G/tid/option_s_alignment_and_drain.txt 8 20 "blr	x3"
c $G/tid/fb_on_line_panel_option_S3.txt 1 120 "blr"
c $G/tid/fb_on_line_option_S3.txt 1 1 "00000000000809d0 <fb_on_line.lto_priv.0>:"
c $G/gate3_record.txt 1 40 "byte-identical to \`kernel8-r0559-shipped.img\`"
# --- revision 2 (the blind Gate 2 of A1): the new citations of adr_0086_amendment_a1_rev2.txt and disk_menu_rev3_delta_rev2.txt
c releases/R0564_Disk_Menu/docs/gate2_a1_review.md 244 245 "C-1  T-ID's symbol and reach predicates must be decidable"
c releases/R0564_Disk_Menu/docs/gate2_a1_review.md 321 321 "C-10 Restate R-DM-SINGLEBUF"
r $B src/hal/rpi4/am_fb_rpi4.c 1096 1106 "s.ctx = fb;"
r $B src/machine/am_bus.c 1730 1736 "bus->display->on_frame(bus->display->ctx)"
r $B src/hal/rpi4/guest.c 440 440 "am_machine_detach_display_sink(m)"
r $B src/hal/rpi4/guest.c 563 563 "am_machine_detach_display_sink(m)"
r $B tests/check_component_observation.sh 2687 2693 "R16 (g) (ii): main.c assigns g_fb_sink.on_frame"
r $B CMakeLists.txt 4067 4067 "check_audio_loop_split.sh"
c docs/adr/0072-presentation-detached.md 42 42 "**D8 — The board's field work"
c docs/adr/0044-hal-display-sink.md 113 113 "The bus owns the call site"
c SIMD_PATHS_MILESTONE_STATE.md 141 141 "only \`fb_on_line\`, \`fb_on_frame\` (a no-op"
c docs/adr/0086-disk-menu.md 288 288 "Composing the panel at the publication"
c docs/adr/0086-disk-menu.md 290 290 "4.1-9.4 k cycles a line"
c docs/adr/0086-disk-menu.md 358 358 "the closed path costs more than one test a line"
c docs/adr/0086-disk-menu.md 372 372 "**R-DM-SINGLEBUF** (new, rev 2)"
c DISK_MENU_MILESTONE_STATE.md 72 72 "**R-DM-SINGLEBUF** (new, rev 2)"
c $G/tid/identity_selftest.txt 1 1 "[PASS] selftest: the base passes against itself"
c $G/tid/identity_selftest.txt 2 12 "M5 a clone symbol fb_on_line.isra.0 -> FAIL"
c $G/tid/identity_selftest.txt 2 12 "M6 the LUT pair re-pointed to"
c $G/tid/identity_selftest.txt 2 12 "M4 a b to the entry from"
c $G/tid/identity_verdict_S3.txt 1 20 "T-ID (identity): PASS"
c $G/tid/identity_verdict_S3.txt 1 20 "add -> g_xrgb_lut+0x0"
c $G/tid/identity_verdict_S3.txt 1 20 "base fb_on_line at 0x809d0, on fb_on_line.lto_priv.0 at 0x809d0"
c $G/tid/identity_verdict_S.txt 1 20 "T-ID (identity): PASS"
c $G/tid/identity_verdict_S2.txt 1 20 "88 instruction(s) differ beyond the data-address rule"
c $G/tid/identity_verdict_ratified_c04efd0b.txt 1 20 "instruction count differs: base 128, on 136"
c $G/tid/identity_verdict_experiment_b.txt 1 20 "T-ID (identity): FAIL"
c $G/tid/image_compare.txt 1 5 "base vs S3: 1344 functions in common, 1309 identical normalised, 35 differ"
c $G/tid/image_compare.txt 1 80 "handle_dbls                                184 ->    64"
c $G/tid/image_compare.txt 1 200 "base vs ratified_c04efd0b: 1344 functions in common, 1310 identical normalised, 34 differ"
c $G/tid/image_compare.txt 1 200 "am_bus_present         0x9e800 0 0              | 0xa1670 0 48"
c $G/tid/image_compare.txt 1 200 "am_bus_deliver_rows    0x9ed50 0 16             | 0xa1bc0 0 0"
c $G/tid/image_compare.txt 1 200 "am_sd_rpi4_init                           1040 ->    60"
# --- the claim that the base tree's src/ and include/ are main's
if [ -z "$(git diff --stat a2b1e900 debbe2be -- src include)" ]; then echo "[PASS] git diff a2b1e900 debbe2be -- src include is empty"; pass=$((pass+1)); else echo "[FAIL] a2b1e900 and debbe2be differ in src/ or include/"; fail=$((fail+1)); fi
echo "verify_citations_a1: ${pass} PASS, ${fail} FAIL"
[ "${fail}" -eq 0 ]
