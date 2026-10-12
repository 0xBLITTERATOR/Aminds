#!/usr/bin/env bash
# R0542 Gate 1 (revision 2 adds the sections 'revision 2' below) - every passage docs/adr_0081.md and specs/denise_core1_board.md quote from a ratified text or from the code, every number
# they state about the prototypes' output, and a few facts about the two documents themselves, are present where they are said to be
# (R0460's rule: "A quotation that does not grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one
# space; emphasis markers - asterisks and backticks - removed from BOTH sides for the ratified texts, which the ADR quotes without them).
# Repository texts are read from the BASE COMMIT (9e91961e, the head Gate 1 began on), not the working tree, so a later Gate's edits cannot
# change what was read; a missing commit fails closed. Gate 0's own checks are verify_quotes.sh (139).
#   checkr  a passage of the repository at the base commit (emphasis removed from both sides)
#   checkc  a line of code at the base commit (exact, flattened)
#   checkw  a passage present in a file of THIS release's working tree (the ADR, the spec, the prototype outputs)
#   checkn  a phrase ABSENT from a file of this release's working tree (an old claim withdrawn)
#   checkk  a count of a pattern in a file of this release's working tree
#   checkg  a git fact
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="$HERE/../.."
BASE_COMMIT=9e91961e
FAIL=0; N=0
plain() { tr '\n\t' '  ' | tr -d '*`' | tr -s ' '; }
git -C "$ROOT" cat-file -e "$BASE_COMMIT^{commit}" 2>/dev/null || { echo "[FAIL] base commit $BASE_COMMIT not in this clone"; exit 2; }
checkr() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`' | tr -s ' ')"
  if git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | plain | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checkc() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -s ' ')"; if git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | tr '\n\t' '  ' | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checkw() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`' | tr -s ' ')"
  if plain < "$REL/$1" | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checkn() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`' | tr -s ' ')"
  if plain < "$REL/$1" | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [FAIL] $1 CONTAINS (claimed absent): \"$2\""; FAIL=1; else echo "  [PASS] $1 does not contain \"$2\" (absent, as claimed)"; fi; }
checkk() { N=$((N+1)); local got; got="$(LC_ALL=C /bin/grep -a -c -E -- "$2" "$REL/$1")"; if [ "$got" = "$3" ]; then echo "  [PASS] $1: $got x /$2/"; else echo "  [FAIL] $1: $got x /$2/, expected $3"; FAIL=1; fi; }
checkg() { N=$((N+1)); local d="$1"; shift; if git -C "$ROOT" "$@" >/dev/null 2>&1; then echo "  [PASS] git $*: $d"; else echo "  [FAIL] git $*: $d"; FAIL=1; fi; }

echo "=== git facts ==="
checkg "the R0541 freeze 341e985e is an ancestor of the base" merge-base --is-ancestor 341e985e "$BASE_COMMIT"
checkg "src include tools tests reference docs/adr CMakeLists.txt are unchanged between R0541's freeze and this Gate's base" diff --quiet 341e985e "$BASE_COMMIT" -- src include tools tests reference docs/adr CMakeLists.txt
checkg "no tracked file of src, include, tools, tests, reference, docs/adr or the root CMakeLists.txt differs from HEAD (this Gate edited none)" diff --quiet HEAD -- src include tools tests reference docs/adr CMakeLists.txt

echo "=== Francesco's answers (the Release Document) ==="
checkw R0542_Denise_Core1_Board.md 'R0542: Q1 a, Q2 S-1, Q3 a, Q4 iv, Q5 a, Q6 Opus.'

echo "=== ADR-0080 (ratified), read at the base ==="
A80=docs/adr/0080-denise-replay-on-core-1-cores-schedule.md
A79=docs/adr/0079-cores-allocation-and-schedule-contract.md
A70=docs/adr/0070-board-hash-against-host-run.md
A57=docs/adr/0057-image-layout-policy.md
checkr $A80 '**Consume** (`am_cores_worker_run`, in `am_cores.c`; the worker'"'"'s one C function)'
checkr $A80 '**It never waits**; the idle wait is the HAL'"'"'s (D12).'
checkr $A80 'the worker waits with `ldaxr x1, [pub]; cmp x1, <replayed>; b.ne run; wfe; b loop`'
checkr $A80 '`pub` is not stored in an S field'
checkr $A80 'brackets each replay with the PMU pair'
checkr $A80 '`[BF] <n> <frame_hash 16 hex> <lines>`'
checkr $A80 "an amendment of ADR-0070's grammar"
checkr $A80 'Board options** (R0542, named here so nothing is invented later): `AMINDS_SMP_CORES` (default OFF; defines `AM_CORES`; requires `AMINDS_SMP`) and `AMINDS_CORES_K` (defines `AM_CORES_SWITCH`; requires `AMINDS_SMP_CORES`)'
checkr $A80 '`CORES_K` without `CORES`; `CORES_K` without `AMINDS_KICKSTART_ROM`.'
checkr $A80 'W9 gains a sixth rule (no `__aarch64_*` symbol in the image'
checkr $A80 'a seventh (an exclusive-pair instruction in the worker'"'"'s range only inside the functions that hold the lock'
checkr $A80 'adds one cell and one reader set at that release'
checkr $A80 'the grammar and its checker are R0542'"'"'s'
checkr $A80 'a worst replay above Delta / 100 (1 ms) is a finding'
checkr $A80 'The board'"'"'s hook reads `CNTPCT_EL0`'
checkr $A80 '**Delta = 100 ms = 5,400,000 ticks = 150,714,000 cycles; Delta_lock = 1 ms = 54,000 ticks**'
checkr $A80 '`FATAL cores-stall wait=<fq|merge|wrap|drain-reset|drain-sink|drain-switch|quiesce|lock>'
checkr $A80 '(2) `guest.c:1152` (`m->denise.colour[0]`, a board diagnostic) is **R0542'"'"'s**: it is read behind a drain at the status print'
checkr $A80 'R0542 calls `am_machine_present_window` BEFORE `am_machine_cores_start`'
checkr $A80 'R0542 reruns R0541'"'"'s host tests with the real assembly worker'
checkr $A80 'a fixed-LFSR delay before each replay, uniform in [0, 2^17) cycles'
checkr $A80 'a pair that never waited is INVALID, not a pass'
checkr $A80 '`board_compare.sh` prints `PASS over n fields` with n >= 3,000 on each, the two boots'"'"' `[BH]` lines are identical over the common prefix, no `FATAL` or `WARNING`, and every `[BF]` equals the host'"'"'s frame hash'
checkr $A80 'all eight windows `t` = 185-200 valid (`late == fields`, `throttled` = 0 on every status line, **at least 80 counted fields of each class**, **the PMCCNTR/CNTPCT ratio of the P class within 1e-3 of the S class'"'"'s**)'
checkr $A80 'any window above or invalid returns the milestone to him with the capture'
checkr $A80 'A per-replay hook inside `am_cores_worker_run`'
checkr $A80 '**Core 0 never executes `WFE`** in any cores image'
checkr $A80 'Mutant 7 is therefore killed structurally'
checkr $A80 'R0542'"'"'s check pins the same in the assembly'
checkr $A80 'ADR-0079 D2.6 (e) and (f) (7)'

echo "=== ADR-0079 (ratified), read at the base ==="
checkr $A79 '**W2 The entry is assembly.** A second assembly file'
checkr $A79 'holds the monitor wait and **exactly one `bl`**, to one C function'
checkr $A79 '**W6 The PMU.** **The shipped image'"'"'s worker calls no `am_pmu_rpi4_*`**'
checkr $A79 'In tripwire (K) images only, the worker programs and reads **its own core'"'"'s** PMU'
checkr $A79 'no `blr` and no `br` at all in the C range'
checkr $A79 'the release prints the stack'"'"'s high-water mark (`SMP_STK_PATTERN`)'
checkr $A79 'the policy is to re-derive for any later worker'
checkr $A79 '**Not taken: `-fno-lto` on the worker'"'"'s unit**'
checkr $A79 'the busy `x_d` (p50, p99, max) against R0536'"'"'s sleeping 12-15 / 50-60 / 101-156 ticks'
checkr $A79 "core 0's row-consumption cycles a line"
checkr $A79 'the project'"'"'s `l1d` (event 0x03 `L1D_CACHE_REFILL`'
checkr $A79 'In tripwire images core 0 executes no `WFE` and no `WFI` anywhere inside a counted field'
checkr $A79 'The class table is exact: `SSPSSPSSPSSPPPPP`, indexed by the machine'"'"'s field number modulo 16'
checkr $A79 'is charged to the P class'"'"'s counted fields, or reported separately; never to S'
checkr $A79 'Which boundary the switch is made at is ADR-0080'"'"'s; whichever it is, a field'"'"'s counted lines belong to one class'
checkr $A79 'a print voids the field and the 31 after'
checkr $A79 'the refusal is restored if it does not'
checkr $A79 'its design is ADR-0080'"'"'s'
checkr $A79 'no stop time above 205 s (R-UART-RX-DAMAGE)'
checkr $A79 '`T_S` must reproduce R0537'"'"'s `S` = 125.7-125.9 k within 6.3 % of S, which is 7,934 cycles'

echo "=== ADR-0070 and ADR-0057 (ratified), read at the base ==="
checkr $A70 '`<check>` is FNV-1a over this line'"'"'s own preceding text, so a garbled `[BH]` line is detected too'
checkr $A70 'A damaged capture is reported as damaged, never as a divergence.'
checkr $A70 'R0542 amends ADR-0070'"'"'s'
checkr $A57 'D6.0-class output decided for measurement reasons'
checkr $A57 'no shipped image prints it'

echo "=== the code at the base commit ==="
checkr src/machine/am_cores.c 'unsigned am_cores_worker_run(am_cores_t *c)'
checkr src/machine/am_cores.c 'den->lock_me = 2u;'
checkr src/machine/am_cores.c 'uint64_t r = atomic_load_explicit(&den->replayed_serial, memory_order_acquire);'
checkr src/machine/am_cores.c 'if (r >= p) {'
checkr include/aminds/am_cores.h 'unsigned am_cores_worker_run(am_cores_t *c);'
checkr include/aminds/am_cores.h '_Alignas(128) struct { _Atomic uint64_t pub; uint8_t pad[120]; } P;'
checkr include/aminds/am_cores.h 'uint64_t (*now)(void *ctx);'
checkr include/aminds/am_bus.h 'uint64_t fqw, ww, mw;'
checkr include/aminds/am_bus.h 'uint64_t fqw_t, ww_t, mw_t;'
checkr include/aminds/am_bus.h 'am_status_t am_bus_cores_quiesce(am_bus_t *bus);'
checkr include/aminds/am_machine.h 'am_status_t am_machine_cores_set_class(am_machine_t *machine, int p);'
checkr include/aminds/am_machine.h 'P -> S runs the `drain-switch`; S -> P publishes nothing.'
checkr include/aminds/am_machine.h 'am_machine_shutdown on a started machine is refused (AM_ERROR_INVALID_ARGUMENT).'
checkr tests/check_cores_structure.sh 'if extra: bad.append("am_cores_worker_run calls %s" % extra)'
checkr tests/check_cores_structure.sh 'w = funcs(SRC["am_cores.c"]).get("am_cores_worker_run", "")'
checkr releases/R0541_Denise_Core1/tests/host/mutate_cores.sh '("12", "the worker keeps a private cursor instead of reading replayed_serial", "T-SWITCH",'
checkr releases/R0541_Denise_Core1/tests/host/mutate_cores.sh '"    struct am_denise *den = c->den;\n    unsigned n = 0u;\n"'
checkr tests/check_denise_process_structure.sh 'both lock_me - the holder the worker names before it replays (am_cores_worker_run)'
checkr tools/refexport/rx_cores.c '(void)am_cores_worker_run(c);'
checkr src/hal/rpi4/smp_entry.S 'and     x21, x21, #0xff                  /* n = Aff0 */'
checkr src/hal/rpi4/smp_entry.S 'b       smp_bar_worker                   /* ADR-0075 D8'
checkr src/hal/rpi4/smp_layout.h '#define SMP_L_WAKES         0x40'
checkr src/hal/rpi4/smp_layout.h '#define SMP_STACK_SIZE      16384'
checkr src/hal/rpi4/smp_layout.h '#define SMP_STK_PATTERN'
checkr src/hal/rpi4/main.c 'smp_rpi4_release_all();     /* R0535 (ADR-0074 D2)'
checkr src/hal/rpi4/main.c 'status_init = am_machine_init(&g_machine);'
checkr src/hal/rpi4/main.c '_Static_assert(sizeof(am_machine_t) == 1486032u'
checkr src/hal/rpi4/main.c 'smp_bar_status_field();     /* R0536 (ADR-0075 D10)'
checkr src/hal/rpi4/main.c 'uart0_puts(" late=");'
checkr src/hal/rpi4/mmu.h 'am_machine_t is 1,486,032 bytes since R0532'
checkr src/hal/rpi4/link.ld '16 KiB stack, core 0 only - no other core reaches C code'
checkr src/hal/rpi4/CMakeLists.txt 'AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused'
checkr src/hal/rpi4/CMakeLists.txt 'set_source_files_properties(smp_rpi4.c PROPERTIES COMPILE_OPTIONS "-fno-lto")'
checkr src/hal/rpi4/CMakeLists.txt 'add_link_options(-O3 -mcpu=cortex-a72 -flto)'
checkr src/hal/rpi4/guest.c 'am_status_t st = am_machine_step(m);'
checkr src/hal/rpi4/guest.c 'am_machine_present_window(m, g_ks_win_line0, g_ks_win_lines, g_ks_win_per0, g_ks_win_pers) != AM_OK'
checkr src/hal/rpi4/guest.c 'ks_put_hex(m->denise.colour[0], 4);'
checkr src/hal/rpi4/guest.c '(void)am_machine_attach_display_sink(m, disp);'
checkr src/hal/rpi4/guest.c 'am_line_watch_init(&watch, m);'
checkr src/hal/rpi4/guest.c 'if (b & AM_LINE_WATCH_FIELD) {'
checkr src/hal/rpi4/guest.c 'am_pmu_rpi4_poll();'
checkn_guest() { :; }
checkr src/hal/rpi4/board_hash.h 'a direct print (the status line, the LED, the rewind'
checkr src/hal/rpi4/board_hash.h 'bh_append NEVER BLOCKS'
checkr src/hal/rpi4/smp_bar.c '#define BAR_TAINT       32u'
checkr src/hal/rpi4/smp_bar.c 'bar_put_cls(BAR_CLS_A, " bar: A=");'
checkr src/hal/rpi4/am_pmu_rpi4.h '#define AM_PMU_EV_L1D_CACHE_REFILL  0x03u   /* counter 5 */'
checkr src/hal/rpi4/am_pmu_rpi4.h '#define AM_PMU_EV_INST_RETIRED      0x08u   /* counter 0: the denominator */'
checkr src/hal/rpi4/am_pmu_rpi4.h 'int am_pmu_rpi4_snapshot(uint64_t *cycles, uint64_t event[AM_PMU_RPI4_COUNTERS]);'
checkr src/hal/rpi4/am_pmu_rpi4.h 'A 0 VOIDS the reading'
checkr src/hal/rpi4/am_pmu_rpi4.c 'msr pmevtyper5_el0'
checkr src/hal/rpi4/am_pmu_rpi4.c 'mrs %0, pmceid0_el0'
checkr src/hal/rpi4/smp_bar_worker.S 'ldaxr   x1, [x9]'
checkr tools/board_compare.sh 'pre = line; sub(/ [^ ]*$/, "", pre)'
checkr tools/board_compare.sh 'is DAMAGE (never a divergence)'
checkr tools/board_compare.sh '"${OR}" fnv'
checkr tools/refexport/refexport.c 'if (l->flags & 1u) vpos = 0u;'
checkr tools/refexport/refexport.c '"F %u %016llx %016llx %u %u %d\n"'
checkr tests/check_component_observation.sh 'R16 (a): the sink invocations (->on_line(, ->on_frame(, ->on_sample() are at'
checkr tests/check_component_observation.sh 'R18 (a): the instruments'"'"' list (every m-> path, its sites and class) differs at'
checkr tests/check_pmu_confinement.sh 'ALLOWED="src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S'
checkr releases/R0522_Board_Hash/docs/gate4_board_sitting.md '17,702'
checkr releases/R0541_Denise_Core1/tests/host/baseline_hashes.txt 'hash kernel8.img 029c735580944458bd1bb44292cfce016dcdd7c50e9eb61e7676018d9ac50852'

echo "=== this release's recorded derivations (Gate 0 and Gate 1) ==="
checkw docs/sources/arithmetic.out '1 tick = 27.910 cycles'
checkw docs/sources/arithmetic.out 'in 54 MHz ticks 4696.24'
checkw docs/sources/arithmetic.out 'counted fields per window: 218, per class 109; one extra print: 93 per class; two: 77'
checkw docs/sources/arithmetic.out 'Delta/100 = 54000 ticks = 1.00 ms'
checkw docs/sources/p_pne.out 'b.ne: in 200 ms with pub < replayed: worker left wfe 0 times'
checkw docs/sources/p_stack.out 'am_cores_worker_run 80 static'
checkw docs/sources/p_size.out '6257344'
checkw docs/sources/golden_framelines.out 'state_of_the_art: F lines 12800, frame_lines not 312/313: 3916'
checkw docs/prototype/p_g1_link.out 'am_cores.c symbols present: am_cores_worker_run am_cores_worker_step am_lock_take'
checkw docs/prototype/p_g1_link.out '__aarch64_* symbols: 0'
checkw docs/prototype/p_g1_link.out '6257344'
checkw docs/prototype/p_g1_w9.out 'violations: none'
checkw docs/prototype/p_g1_w9.out 'reachable functions (10)'
checkw docs/prototype/p_g1_w9.out "exclusive-pair instructions by function (rule 7): {'am_lock_take': 2}"
checkw docs/prototype/p_g1_w9.out 'b.hi'
checkw docs/prototype/p_g1_w9.out '1 <dw_loop>: ldaxr'
checkw docs/prototype/p_g1_w9.out 'mutant blr in the range             killed by'
checkw docs/prototype/p_g1_w9.out 'mutant ldaxr outside the lock       killed by'
checkw docs/prototype/p_g1_host_ctest.out 'tests passed'
checkw docs/prototype/lfsr.out 'period 4294967295'
checkw docs/prototype/lfsr.out '2093 4494 2247 4569 1033 3962 3082 2640'

echo "=== the two documents state what the research and the prototype found ==="
checkw docs/adr_0081.md 'decides nothing that ADR-0079 or ADR-0080 decided'
checkw docs/adr_0081.md '`unsigned am_cores_worker_step(am_cores_t *c)`'
checkw docs/adr_0081.md '43.7-45.5 million times'
checkw docs/adr_0081.md 'Gates 1, 4 and 5 on Sonnet, Gates 2 and 3 on Opus'
checkw docs/adr_0081.md '`lfsr % 4,697` ticks'
checkw docs/adr_0081.md 'Its period is 4,294,967,295 = 2^32 - 1'
checkw docs/adr_0081.md 'R-Q3-RETURN is untouched'
checkw specs/denise_core1_board.md 'where it and ADR-0081 disagree ADR-0081 wins'
checkw specs/denise_core1_board.md 'cores_sitting_rule.py b'
checkw specs/denise_core1_board.md 'cores_sitting_rule.py c'
checkw specs/denise_core1_board.md 'pair that never waited is INVALID'
checkw specs/denise_core1_board.md 'and every `[BF]` equals the host'"'"'s frame hash; plus a forced-wait pair of boots'
checkw specs/denise_core1_board.md 'SITTING (c): MILESTONE RETURNS TO FRANCESCO'
checkk docs/adr_0081.md '^- \*\*\([ivxlc]+\)\*\*' 86
checkk docs/adr_0081.md '^\| [0-9]+ \| (\*\*|\*\[rev 2)' 32
checkn docs/adr_0081.md 'b.ne run; wfe; b dw_loop'

echo "=== revision 2 (Gate 2 attempt 1's B1, C1-C8): the frozen checks and the code, read at the base ==="
CO=tests/check_component_observation.sh
checkr $CO 'R16 (g) (ii): main.c must call guest_run_kickstart exactly once, passing &g_fb_sink'
checkr $CO "R18 (b): m is passed bare to"
checkr $CO "R18 (c): ks_on_status names a machine object"
checkr $CO "R16 (g) (ii): main.c assigns g_fb_sink other than by 'g_fb_sink = am_fb_rpi4_sink(&g_fb);'"
checkr $CO 'rows (1)-(17) read it, unchanged'
checkr $CO 'sub cores_view {'
checkr $CO "R18 (b): &m-> occurs"
checkr $CO "qw(am_machine_init am_machine_reset am_machine_step am_machine_shutdown am_machine_attach_display_sink am_machine_attach_audio_sink am_machine_present_start am_machine_present_window am_line_attach am_line_watch_init am_line_watch_step am_line_watch_rebase am_machine_line_barriers)"
checkr docs/adr/0072-presentation-detached.md 'an amendment of four ratified structural pins'
checkr docs/adr/0072-presentation-detached.md '**ANSWERED no: the bench is not adopted.**'
checkc src/machine/am_bus.c 'if (name == AM_CORES_W_WRAP) bus->ww++;'
checkc src/machine/am_bus.c 'bus->wait_spun[name]++;'
checkc src/machine/am_bus.c 'if (name == AM_CORES_W_FQ) bus->fqw++; else if (name == AM_CORES_W_MERGE) bus->mw++;'
checkc src/hal/rpi4/mmu.h '#define MMU_DEVICE_BASE 0xFE000000u'
checkc src/hal/rpi4/smp_bar.c 'if (g_bar.have_field && g_bar.taint == 0u && serial > g_bar.serial_prev_field && s > g_bar.s_prev) {'
checkc src/hal/rpi4/smp_bar.c 'if (g_bar.taint != 0u) { g_bar.taint--; }'
checkc src/hal/rpi4/smp_bar.c 'g_bar.taint = BAR_TAINT;'
checkr src/hal/rpi4/smp_bar.c "the print's own and the 31 after it"
checkc src/hal/rpi4/guest.c 'am_pmu_rpi4_poll();'
checkc src/hal/rpi4/guest.c 'uart0_puts("[R0449 KS] MACHINE TIME REWOUND (reset): t= and the"'
checkc src/hal/rpi4/guest.c 'uart0_puts("[R0449 KS] LED: CIA-A PA1 pin ");'
checkc src/hal/rpi4/guest.c 'on_status(ctx, next_status / (uint64_t)AM_TIMING_CCK_HZ_PAL);'
checkc src/hal/rpi4/guest.c 'if (g_ks_plog != NULL && g_ks_win_pers != 0u &&'
checkc src/hal/rpi4/am_fb_rpi4.c 's.on_frame = fb_on_frame;'
checkc src/hal/rpi4/am_fb_rpi4.c 'if (fb == NULL || !fb->ready || line == NULL) {'
checkc src/machine/am_bus.c 'if (log->win_pers != 0u) { /* a range is declared (A1.D1) */'
checkr docs/adr/0070-board-hash-against-host-run.md '**Bandwidth, stated**: the `[BH]` and status lines are about 4.5 KB/s'
checkr docs/adr/0070-board-hash-against-host-run.md 'about 16 KB, well under 64 KiB'
checkr $A80 'must be the same four-instruction loop (a structural check)'
checkr $A80 'R0542 amends'
checkr $A80 'named here so nothing is invented later'
checkr $A79 'p95 is taken **pooled over the P fields of the windows 185-200 of one boot**'
checkr $A79 'no print inside it'

echo "=== revision 2: this release's recorded runs ==="
checkw docs/prototype/p_g2_pins.out 'FAIL lines: 0; exit status: 0'
checkw docs/prototype/p_g2_pins.out 'R16/R18 in the ON view: 3 finding(s)'
checkw docs/prototype/p_g2_pins.out 'm is passed bare to am_machine_cores_start, am_machine_cores_set_class'
checkw docs/prototype/p_g2_pins.out "bus.wait_spun[AM_CORES_W_WRAP] in 'o.wws = m->bus.wait_spun[AM_CORES_W_WRAP]'"
checkw docs/prototype/p_g2_pins.out '&m-> occurs 4 time(s), 3 as the argument of am_cia_port_a_pin('
checkw docs/prototype/p_g2_pins.out 'committed script (OFF view) FAIL lines: 0'
checkw docs/prototype/p_g2_pins.out 'ON[1] R16 (g) (ii): main.c must call guest_run_kickstart exactly once, passing &g_fb_sink'
checkn docs/prototype/p_g2_pins.out 'R16 (a)'
checkw docs/prototype/p_g2_kcell.out 'exclusive-pair or LSE instructions in the whole object (ldxr ldaxr stxr stlxr cas swp ld<op>): 0'
checkw docs/prototype/p_g2_kcell.out 'dmb ish'
checkw docs/prototype/p_g2_kcell.out 'stlr'
checkw docs/prototype/p_g2_kcell.out 'k_snapshot barriers: ldar x6, [x5]; dmb ishld;'
checkw docs/prototype/p_g2_kcell.out 'aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1'
checkw docs/prototype/p_g2_lfsr_corr.out 'mean 2348.0 lag1 0.126'
checkw docs/prototype/p_g2_lfsr_corr.out 'at 1.500 GHz: 130444 cycles'
checkw docs/prototype/p_g2_wiring.patch 'if (am_machine_cores_start(m, &clk) != AM_OK) {'
checkw docs/prototype/p_g2_wiring.patch '#ifdef AM_CORES_FRAME_HASH'
checkw docs/gate2_review_attempt1.md 'Verdict: FAIL (recommendation for Francesco'"'"'s approval, not a gate-pass)'
checkw docs/gate2_review_attempt1.md 'B1 - The observation wiring of the H, W and K images breaks ratified structural pins'
checkw docs/gate0_research.md '## 10. Annotations after Gate 2 attempt 1'
checkw docs/gate0_research.md 'Family A (completeness), A-ii: an on-topic node consulted without disposition.'
checkw docs/gate0_research.md 'B-iv: a recorded resolution not weighed.'
checkw R0542_Denise_Core1_Board.md 'GATE 2 ATTEMPT 1 FAIL'

echo "=== revision 2: the two documents say what the revision decided ==="
checkw docs/adr_0081.md 'D17 - Where the instruments read the machine'
checkw docs/adr_0081.md '**A-Q2 - How does the board read the machine in the cores images?'
checkw docs/adr_0081.md '**A-Q3 - What does'
checkw docs/adr_0081.md 'Alternatives 1-16 above'
checkw docs/adr_0081.md '`s = load(seq, relaxed); store(seq, s + 1, relaxed)` (odd)'
checkw docs/adr_0081.md 'counted = (taint == 0)'
checkw docs/adr_0081.md 'pub > replayed_serial ? pub - replayed_serial : 0'
checkw docs/adr_0081.md '`[CH] 200 P n=<counted P intervals pooled> bins=<k>'
checkw docs/adr_0081.md '`static inline __attribute__((always_inline))`'
checkw docs/adr_0081.md '`MMU_DEVICE_BASE` = `0xFE000000`'
checkw docs/adr_0081.md 'is a FAIL by the ratified rule (n >= 3,000)'
checkw docs/adr_0081.md 'tests/host/test_bf_e2e.c'
checkw docs/adr_0081.md 'site=<step|status>'
checkw docs/adr_0081.md '| 6 | **ADR-0080 D2.4**'
checkw docs/adr_0081.md '| **amends** |'
checkw specs/denise_core1_board.md '[rev 2: marks `[rev 2: ...]` show every change'
checkw specs/denise_core1_board.md '**The thirteen refusals**'
checkw specs/denise_core1_board.md 'It includes `aminds/am_cores.h` (the stall record'"'"'s type) and no other machine header.'
checkw specs/denise_core1_board.md '`counted = (taint == 0)` is taken first, then `if (taint) taint--`'
checkn docs/adr_0081.md 'so R18'"'"'s table (20 paths, 40 sites) stays as it is'
checkn docs/adr_0081.md 'The hash image'"'"'s sink is standalone'
checkn specs/denise_core1_board.md 'predicted to pass unchanged'
checkn specs/denise_core1_board.md 'counted only if it was 0 at its start'
checkn docs/a_q1_domande.md 'riportate parola per parola'
checkk docs/adr_0081.md '^\*\*A-Q[123] - ' 3

echo "=== revision 2.1 (Gate 2 attempt 2: CA-CE and the notes): this release's recorded runs ==="
checkw docs/prototype/p_g2r21_onview.out 'ONVIEW r16 0'
checkw docs/prototype/p_g2r21_onview.out 'ONVIEW r19 0'
checkw docs/prototype/p_g2r21_onview.out 'ONVIEW r18 3'
checkw docs/prototype/p_g2r21_onview.out 'ONVIEW r17e 2'
checkw docs/prototype/p_g2r21_onview.out 'ONVIEW r17 1'
checkw docs/prototype/p_g2r21_onview.out 'R17 (e) (2): src/hal/rpi4/main.c calls guest_set_present_window( at [none], want exactly one call'
checkw docs/prototype/p_g2r21_onview.out 'R18 (b): m is passed bare to am_machine_cores_start, am_machine_cores_set_class'
checkw docs/prototype/p_g2r21_onview.out 'R18 (b): &m-> occurs 4 time(s), 3 as the argument of am_cia_port_a_pin('
checkw docs/prototype/p_g2r21_onview.out "&m-> occurs 8 time(s), 3 as the argument"
checkw docs/prototype/p_g2r21_onview.out '[FAIL] lines: 0; exit status 0'
checkw docs/prototype/p_g2r21_onview.out 'K guest.c.o has 4 '"'"'ldar'"'"''
for img in C H W K; do for f in guest.c am_fb_rpi4.c main.c; do checkw docs/prototype/p_g2r21_onview.out "$img $f rc=0"; done; done
checkw docs/prototype/p_g2r21_onview.out 'plain main.c identical'
checkw docs/prototype/p_g2r21_onview.out 'hash guest.c identical'
checkw docs/prototype/p_g2r21_wiring.patch 'BOARD_CORES_SITE_SWITCH'
checkw docs/prototype/p_g2r21_wiring.patch '#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)'
checkw docs/prototype/p_g2r21_wiring.patch '[rev 2.1: CE (i)] the hash images'"'"' halt paths drain the RAM buffer first'
echo "=== revision 2.1: the documents say what the revision decided ==="
checkw docs/adr_0081.md '| 2.1 | 2026-10-12 | R0542 Gate 1, revision after Gate 2 attempt 2'
checkw docs/adr_0081.md 'The ON view is a union that no real image matches'
checkw docs/adr_0081.md 'So the exact list, as run, is **R18 (a) x1 (11 paths), R18 (b) x2, R17 (e) (2) x2**'
checkw docs/adr_0081.md 'site=<step|status|switch>'
checkw docs/adr_0081.md 'wait=drain-switch ... site=switch` (R-Q3-RETURN'
checkw docs/adr_0081.md '`AM_CORES_FORCE_WAIT=1` is a new compile definition'
checkw docs/adr_0081.md '**'"'"'indeterminate at bin resolution'"'"'**'
checkw docs/adr_0081.md '_Static_assert(sizeof(k_ee_t) % 128 == 0)'
checkw docs/adr_0081.md '**A-Q3 depends on A-Q2**'
checkw docs/adr_0081.md 'you are being asked to accept a change of the kind you refused at Q2b'
checkw docs/adr_0081.md 'The honest exceptions'
checkw docs/adr_0081.md 'no cores board image can exist at all, not even image C'
checkw docs/adr_0081.md '| 32 | *[rev 2.1, CB]* **ADR-0080 D4.2**'
checkw docs/adr_0081.md '| **amends, by A-Q2** |'
checkw docs/adr_0081.md 'written **as plain lvalue reads**'
checkw docs/adr_0081.md '`bh_flush()` first in the hash images'
checkw docs/adr_0081.md 'or Francesco flips `AMINDS_SMP_CORES` to ON by default'
checkn docs/adr_0081.md 'No pin is edited; no machine file changes'
checkn docs/adr_0081.md 'the form you already ratified for the cores configuration'
checkn docs/a_q1_domande.md 'Nessun testo di controllo modificato'
checkn docs/a_q1_domande.md 'che hai già ratificato per le immagini'
checkn docs/a_q1_domande.md 'non danno nessun problema'
checkw docs/a_q1_domande.md 'passato con condizioni'
checkw docs/a_q1_domande.md 'La pagina è pronta per Francesco'
checkw docs/a_q1_domande.md 'R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.'
checkw docs/a_q1_domande.md 'Che cosa rifiutò davvero il R0532 Q2b'
checkw docs/a_q1_domande.md '**non può esistere nessuna immagine con i core, nemmeno la C**'
checkw docs/a_q1_domande.md '**Dipende da A-Q2.**'
checkw specs/denise_core1_board.md 'worst replay **above** 54,000 ticks is a defect'
checkn specs/denise_core1_board.md 'worst replay >= 54,000 ticks is a defect'
checkn specs/denise_core1_board.md 'INVALID under (b)-(c) only: the script'
checkw specs/denise_core1_board.md '**INVALID under (c) only; valid under (a) and (b)**'
checkw specs/denise_core1_board.md '_Static_assert(sizeof(k_priv_t) % 128 == 0)'
checkw specs/denise_core1_board.md 'bh_flush(); [#endif] uart0_tx_flush(); return 2; }'
checkw specs/denise_core1_board.md 'site=(?:step|status|switch)'
checkw specs/denise_core1_board.md '**indeterminate at bin resolution**'
checkw specs/denise_core1_board.md '**`kind` is known in `board_cores.c` by macros**'
checkw R0542_Denise_Core1_Board.md 'GATE 2 ATTEMPT 2 PASS WITH CONDITIONS'
checkw R0542_Denise_Core1_Board.md 'CA-CE applied in revision 2.1'

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; else echo "SOME QUOTATIONS MISSING ($N checks)"; exit 1; fi
