#!/usr/bin/env bash
# R0542 Amendment A1 (revision 2) - every passage docs/adr_0081_A1.md, specs/denise_core1_board.md section 10 and docs/a1_domande.md quote from a
# ratified text or from the code, every number they state about the sitting's captures and the prototype's output, and a few facts about the
# documents themselves, are present where they are said to be (R0460's rule: "A quotation that does not grep is not a citation.").
# Repository texts are read from the BASE COMMIT (b8b02b17, the head A1 began on: r0542-gate3 after Gate 3 part B), not the working tree.
# 2026-10-12 (A1 ratification): two checkw phrases that described the draft-time state ("PROPOSED, not ratified" in the spec section 10, "Amendment A1 (in progress)" in the Release Document) were retargeted to the ratified wording; nothing else changed.
# The sitting's captures are outside the repository (logs/ of the main checkout, read only): checkl greps them in place.
#   checkr  a passage of the repository at the base commit (emphasis removed from both sides)
#   checkc  a line of code at the base commit (exact, flattened)
#   checkw  a passage present in a file of THIS release's working tree (the A1 ADR, the spec, the prototype outputs)
#   checkn  a phrase ABSENT from a file of this release's working tree
#   checkk  a count of a pattern in a file of this release's working tree
#   checkg  a git fact
#   checkl  a regular expression present in a sitting capture (counted, as a fact the documents state)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="$HERE/../.."
LOGS=/home/francesco/projects/Aminds/logs
BASE_COMMIT=b8b02b17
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

checkl() { N=$((N+1)); local got; got="$(LC_ALL=C /bin/grep -a -c -E -- "$2" "$LOGS/$1" 2>/dev/null)"; if [ "$got" = "$3" ]; then echo "  [PASS] logs/$1: $got x /$2/"; else echo "  [FAIL] logs/$1: $got x /$2/, expected $3"; FAIL=1; fi; }

echo "=== git facts ==="
checkg "the A1 branch is on the Gate 3 part B head" merge-base --is-ancestor "$BASE_COMMIT" HEAD
# 2026-10-12: pinned to A1 revision 2's own commit (050e3c67), not a moving HEAD: the merge of r0542-gate3 and the ratification
# bring tests/docs/adr changes by design.
checkg "src include tools tests reference docs/adr CMakeLists.txt are unchanged between the base and A1 rev 2 (A1 is design only)" diff --quiet "$BASE_COMMIT" 050e3c67 -- src include tools tests reference docs/adr CMakeLists.txt

echo "=== the ratified texts A1 amends or applies ==="
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'the W image is H plus this wrapper'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'Before each `am_cores_worker_step` call the wrapper draws `d = lfsr % 4,697` and spins on `CNTPCT_EL0`'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'core 1 is the slower side, so `fq` and `ww` must run thousands of times'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'the pair is valid only if the last valid status line of each boot shows `fqw > 0` and `ww > 0`'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'banner token `cores-fw=on`'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'at least 3,100 `[BH]` lines in the capture and never later than 205 s after power-on'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'the W pace is about 25 ms a field'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'a worst replay above `Delta / 100` = **54,000 ticks = 1 ms'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md '`AM_DEN_POOL` = **256** (A-Q1 (xxii) of ADR-0079: ratified)'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'so on the three titles (at most 230 pending against 255) it never runs'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md '**Core-1 waits**: `pub` (idle, `LDAXR` + `WFE`, D12) and `lock` (worker side).'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md '**No other wait on a worker exists**'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'it expires after a time **Delta**'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md '**Delta = 100 ms = 5,400,000 ticks = 150,714,000 cycles; Delta_lock = 1 ms = 54,000 ticks**'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'a fixed-LFSR delay before each replay, uniform in [0, 2^17) cycles, so that core 1 is the slower side and `fq` and `ww` run thousands of times'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'The merge stays at the step'"'"'s end in `am_machine_step`'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'core 0 waits (`WAIT_WRAP`, the deadline name `wrap`) for `replayed_serial >= closed_through`'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'Only `src/machine` code reads or writes it'
checkr docs/adr/0066-denise-process.md 'measured 229 of 4,095'
checkr releases/R0541_Denise_Core1/docs/sources/arithmetic.out 'pending at a step'"'"'s start (<= 1, ADR-0066 D4) + a 229-line step: 230  (slack to 255: 25)'
checkr releases/R0541_Denise_Core1/docs/sources/arithmetic.out 'closed records a 256-slot pool holds with one open: 255'
checkr releases/R0541_Denise_Core1/docs/sources/arithmetic.out 'one replay at its measured p99 bin edge: 101376 cycles = 67.3 us = 3632 ticks'
checkr releases/R0541_Denise_Core1/docs/sources/arithmetic.out 'Delta = 100 ms = 5400000 ticks = 150714000 cycles'
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md '(a) **The measured peak** is **229 lines closed by one step** on *State of the Art*'
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md '66,962 against `B̄` = 75,521'

echo "=== the code at the base commit ==="
checkc include/aminds/am_cores.h '#define AM_DEN_POOL 256u'
checkc src/machine/am_machine.c 'status = am_bus_den_start(&machine->bus, &machine->denise, machine->den_rec, AM_DEN_POOL,'
checkc src/machine/am_bus.c 'bus->denise == NULL || bus->den_n != AM_DEN_POOL || bus->pres == NULL ||'
checkc src/machine/am_bus.c 'if (bus->den_cores && bus->den_serial + 1u > (uint64_t)bus->den_n) {'
checkc src/machine/am_bus.c 'if (cores_spin(bus, AM_CORES_W_FQ, bus->den_serial + 1u - (uint64_t)bus->den_n) != AM_OK) {'
checkc src/machine/am_bus.c 'unsigned next = (bus->den_open + 1u) % bus->den_n;'
checkc src/machine/am_cores.c 'rec = &c->pool[r % c->pool_n];'
checkc src/machine/am_cores.c 'unsigned am_cores_worker_step(am_cores_t *c)'
checkc src/machine/am_machine.c ' *   am_bus_t.den_n - schedule-dependent (the record pool'"'"'s size: 2 on the host, the pool on the deferred schedule)'
checkc src/hal/rpi4/smp_den_worker_main_fw.c '#define FW_DELAY_MOD  4697u'
checkc src/hal/rpi4/smp_den_worker_main_fw.c 'const uint64_t d = (uint64_t)(lfsr_next() % FW_DELAY_MOD);'
checkc src/hal/rpi4/smp_den_worker_main_fw.c '#include "aminds/am_cores.h"'
checkc src/hal/rpi4/CMakeLists.txt 'string(APPEND _img_cfg " cores-fw=on")'
checkc tests/check_cores_log_grammar.sh '("w" if "cores-fw=on" in t'
checkc releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule.py 'MIN_FIELDS = 3000'
checkc releases/R0542_Denise_Core1_Board/tests/host/test_den_worker_asm.c 'result_t r; size_t i; uint64_t steps = 0, repl0 = 0;'

echo "=== the sitting's captures (logs/ of the main checkout, read only) ==="
checkl r0542_3_w.log '^ cores: kind=w fqw=0 ww=3004 wws=3002 mw=588161 fqt=0 wwt=10755631 mwt=1251232613 pend=0 stkhw=240' 1
checkl r0542_4_w.log '^ cores: kind=w fqw=0 ww=3004 wws=3003 mw=588167 fqt=0 wwt=10748954 mwt=1251599475 pend=0 stkhw=240' 1
checkl r0542_3_w.log 't=60s frame=3004 .*max_step_cck=' 1
checkl r0542_3_w.log 'lead_min_us=-14741386' 1
checkl r0542_3_w.log 'max_step_cck=45210' 1
checkl r0542_4_w.log 'max_step_cck=45210' 1
checkl r0542_3_w.log 'cores-fw=on' 1
checkl r0542_3_w.log '\[BH\]' 3188
checkl r0542_4_w.log '\[BH\]' 3220

echo "=== A1 itself ==="
checkw docs/adr_0081_A1.md 'PROPOSED - a release-local draft, revision 2'
checkw docs/adr_0081_A1.md 'R0542 seduta b: D1 a, D2 ripeti, D3 b.'
checkw docs/adr_0081_A1.md '**The ratified rule A-Q3 (c) stays.**'
checkw docs/adr_0081_A1.md 'The longest step of *State of the Art* is **199 lines**'
checkw docs/adr_0081_A1.md 'AM_DEN_DEPTH'
checkw docs/adr_0081_A1.md '10,800 ticks (200 us)'
checkw docs/adr_0081_A1.md '270,000 ticks = 5 ms = Delta / 20'
checkw docs/adr_0081_A1.md 'margin 19 times'
checkw docs/adr_0081_A1.md '` cores-depth=32`'
checkw docs/adr_0081_A1.md 'A1-Q1 - ratification of this amendment as a block'
checkw docs/adr_0081_A1.md 'A1-Q2 - the way the W image fills the queue'
checkw docs/adr_0081_A1.md 'A1-Q3 - withdrawn in revision 2'
checkw docs/adr_0081_A1.md 'A1-Q4 - the hold'"'"'s release rests on a clock'
checkk docs/adr_0081_A1.md '^\| A1-[0-9]+ \|' 25
checkk docs/adr_0081_A1.md '^- \((xiii|xiv|xv|xvi|xvii|xviii|xix|xx|xxi|xxii|xxiii|xxiv|xxv|xxvi|xxvii)\) ' 15
checkk docs/adr_0081_A1.md '^- \((i|ii|iii|iv|v|vi|vii|viii|ix|x|xi|xii)\) ' 12
checkw specs/denise_core1_board.md '## 10. Amendment A1'
checkw specs/denise_core1_board.md '[A1 rev 2: RATIFIED by Francesco 2026-10-12'
checkw docs/a1_domande.md 'R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a.'
checkw docs/a1_domande.md 'passata con condizioni'
checkw docs/a1_domande.md 'Tutte le condizioni sono state applicate'
checkw docs/a1_domande.md 'il 256 è il tuo numero'
checkk docs/a1_domande.md '^\*\*A1-Q[1234] ' 4
checkw R0542_Denise_Core1_Board.md 'Amendment A1 (RATIFIED 2026-10-12)'

echo "=== the prototype's outputs (the numbers the documents state) ==="
checkw docs/prototype/a1_steplen.out 'fields 3100 steps 27104809'
checkw docs/prototype/a1_steplen.out 'step of 199 lines: 1'
checkw docs/prototype/a1_steplen.out 'step of 1 lines: 830892'
checkw docs/prototype/a1_steplen.out 'step of 2 lines: 1296'
checkw docs/prototype/a1_steplen.out 'step of 58 lines: 3'
checkw docs/prototype/a1_steplen.out 'fields whose longest step is >= 64 lines: 1069 of 3100'
checkw docs/prototype/a1_steplen.out 'fields whose longest step is >= 192 lines: 1 of 3100'
checkw docs/prototype/a1_steplen.out 'fields whose longest step is >= 229 lines: 0 of 3100'
checkw docs/prototype/a1_proof.out 'depth=256 fields=3100 cores=0 body=1 ok=1 nfl=3100 digest=f232220dc1d176b8 chain=4e4ed76c63849126'
checkw docs/prototype/a1_proof.out 'depth=256 fields=3100 cores=1 body=1 ok=1 nfl=3100 digest=f232220dc1d176b8 chain=4e4ed76c63849126 fqw=0 ww=3100 wws=3092 mw=796184'
checkw docs/prototype/a1_proof.out 'depth=256 fields=3100 cores=1 body=1 ok=1 nfl=3100 digest=f232220dc1d176b8 chain=4e4ed76c63849126 fqw=0 ww=3100 wws=3028'
checkw docs/prototype/a1_proof.out 'HOLDS depth=256 holds=3074 by_full=0 by_quiet=3074 by_max=0'
checkw docs/prototype/a1_proof.out 'depth=32 fields=3100 cores=1 body=1 ok=1 nfl=3100 digest=f232220dc1d176b8 chain=4e4ed76c63849126 fqw=65282 ww=3100 wws=2978'
checkw docs/prototype/a1_proof.out 'HOLDS depth=32 holds=67541 by_full=64933 by_quiet=2608 by_max=0'
checkw docs/prototype/a1_proof.out 'fqw=4638 ww=3100 wws=2957'
checkw docs/prototype/a1_proof.out 'HOLDS depth=256 holds=3255 by_full=0 by_quiet=3162 by_max=93'
checkw docs/prototype/a1_explore.out 'fqw=40 ww=300 wws=269'
checkw docs/prototype/a1_explore.out 'fqw=497 ww=300 wws=269'
checkw docs/prototype/a1_explore.out 'fqw=529 ww=300 wws=291'
checkw docs/prototype/a1_explore.out 'fqw=3315 ww=300 wws=286'
checkw docs/prototype/a1_explore.out 'fqw=4143 ww=300 wws=300'
checkw docs/prototype/a1_explore.out 'fqw=5692 ww=300 wws=297'
checkw docs/prototype/a1_explore.out 'fqw=6478 ww=300 wws=293'
checkw docs/prototype/a1_explore.out 'fqw=6600 ww=300 wws=300'
checkw docs/prototype/a1_bf_e2e_depth32.out 'PASS over 3099 fields'
checkw docs/prototype/a1_bf_e2e_depth32.out 'BF: 3099 lines equal, 1 not compared'
checkw docs/prototype/a1_checks.out '[PASS] (7c)'
checkw docs/prototype/a1_checks.out '[PASS] CS8: the 10 layout _Static_asserts are present'
checkw docs/prototype/a1_den_worker_asm_base.out 'fqw 312 ww 11 wws 11 mw 2985'
checkw docs/prototype/a1_hold_depth.patch '+#define FW_HOLD_TRIG  8u'
checkw docs/prototype/a1_hold_depth.patch '+#define FW_HOLD_QUIET 10800u'
checkw docs/prototype/a1_hold_depth.patch '+#define FW_HOLD_MAX   270000u'
checkw docs/prototype/a1_hold_depth.patch '+#define AM_DEN_DEPTH AM_DEN_POOL'

echo "=== revision 2: the ratified texts the new rows and Context 0 quote ==="
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md 'It is shown by an argument and by a **predicate, never by a timer**'
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md 'liveness must not depend on a depth'
checkr docs/adr/0079-cores-allocation-and-schedule-contract.md 'to show the stream does not depend on the schedule'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md '**Part 1 - logical liveness, by predicate, never by timer.**'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'Let `N = AM_DEN_POOL`'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'on the acceptance set `fq` does not run'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'It is the single read of `am_cores_t` outside `src/machine` and the worker; it writes nothing.'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md '**Acyclic**: core 0 waits for `replayed_serial` and for the lock; core 1 waits for `pub` and for the lock'
checkr docs/adr/0080-denise-replay-on-core-1-cores-schedule.md 'it never waits for core 0, for ring space or for Paula'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'in forced-wait images a `CNTPCT_EL0` read, and nothing else'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'forced-wait** (W images): neutral plus the delay of D13'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'a capture with fewer than 3,000 fields at 205 s **is a FAIL by the ratified rule (n >= 3,000)**'
checkr docs/adr/0081-denise-replay-on-core-1-board-instruments.md 'the verdict by a committed script with `--selftest` and mutants, re-run by a second reader'
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md 'a full-queue wait on any title'
checkc tools/board_compare.sh '[ "${ID}" = "${XID}" ] || refuse "build id: the capture'"'"'s ${ID}, the exporter'"'"'s ${XID:-none}"'
checkc releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule_b2.sh 'cores-fw=on'

echo "=== revision 2: the sitting captures (boot 3bis and the cut-tail readings) ==="
checkl r0542_3bis_w.log '^ cores: kind=w fqw=0 ww=3004 wws=3002 mw=588011 fqt=0 wwt=10734653 mwt=1251604064 pend=0 stkhw=240' 1
checkl r0542_3bis_w.log '\[BH\]' 3189
checkl r0542_3bis_w.log 'cores-fw=on' 1
checkl r0542_3bis_w.log 'board-hash=on id=63fee210f2e027d0eb9f2bd45e6eee464597102c' 1
checkl r0542_1_h.log 'board-hash=on id=63fee210f2e027d0eb9f2bd45e6eee464597102c' 1
checkl r0542_cmp_3bis_w.out '^PASS over 3188 fields \(script 0 events, host 3190 fields\)' 1
checkl r0542_cmp_3_w.out '^DAMAGED at field 1068' 1
checkl r0542_sitting_b_rule.out '^boot 1 \(H, r0542-bench-h\): DAMAGED; PASS over 3155 fields' 1
checkl r0542_sitting_b_rule.out '^boot 2 \(H, r0542-bench-h\): DAMAGED; PASS over 3168 fields' 1

echo "=== revision 2: A1's text (Context 0, the corrections, the notes) ==="
checkw docs/adr_0081_A1.md 'R0542: seduta c prima della b: sì.'
checkw docs/adr_0081_A1.md 'D1:'
checkw docs/adr_0081_A1.md 'strip picocom'"'"'s own lines'
checkw docs/adr_0081_A1.md 'boot 3bis'
checkn docs/adr_0081_A1.md 'The hold removes the dependence on that unmeasured ratio.'
checkn docs/adr_0081_A1.md 'does not depend on how fast core 0'"'"'s lines are'
checkn docs/adr_0081_A1.md '416,512'
checkw docs/adr_0081_A1.md '416,522'
checkw docs/adr_0081_A1.md '**about 354 us**'
checkw docs/adr_0081_A1.md '1 - (T - 1) / (S - 32 + T)'
checkw docs/adr_0081_A1.md 'at most 57 ms in 3,100 fields'
checkw docs/adr_0081_A1.md '_Static_assert(AM_DEN_DEPTH >= 2u && AM_DEN_DEPTH <= AM_DEN_POOL'
checkw docs/adr_0081_A1.md 'No source exists without a machine change'
checkw docs/adr_0081_A1.md '(a) Accept a timer-bounded hold in the W test image only, as a stated exception to "never by a timer"'
checkn docs/adr_0081_A1.md 'A1-Q3 - the W boots'"'"' stop and field count'
checkw docs/adr_0081_A1.md 'R-CORES-DEFAULT'
checkw docs/adr_0081_A1.md 'R0522'"'"'s run B ROM'
checkw docs/adr_0081_A1.md '`tests/host/cores_sitting_rule_b2.sh`, the second reader'
checkw docs/adr_0081_A1.md 'aminds_machine_cores_d32'
checkw docs/adr_0081_A1.md '**two exporter builds are needed**'
checkk docs/adr_0081_A1.md 'FW_NOHOLD' 1

echo "=== revision 2: the prototype's outputs ==="
checkw docs/prototype/a1r2_hold_depth.patch '+#define FW_HOLD_TRIG  4u'
checkw docs/prototype/a1r2_hold_depth.patch '+#define FW_HOLD_QUIET 10800u'
checkw docs/prototype/a1r2_hold_depth.patch '+#define FW_HOLD_MAX   270000u'
checkw docs/prototype/a1r2_hold_depth.patch '+_Static_assert(AM_DEN_DEPTH >= 2u && AM_DEN_DEPTH <= AM_DEN_POOL'
checkn docs/prototype/a1r2_hold_depth.patch 'FW_NOHOLD'
checkn docs/prototype/a1r2_hold_depth.patch 'FW_STATS'
checkw docs/prototype/a1r2_proof.out 'depth=32 fields=3100 cores=0 body=1 ok=1 nfl=3100 digest=f232220dc1d176b8 chain=4e4ed76c63849126'
checkw docs/prototype/a1r2_proof.out 'depth=32 fields=3100 cores=1 body=1 ok=1 nfl=3100 digest=f232220dc1d176b8 chain=4e4ed76c63849126 fqw=76424 ww=3100 wws=3054'
checkw docs/prototype/a1r2_proof.out 'HOLDS depth=32 holds=78579 by_full=76411 by_quiet=2168 by_max=0'
checkw docs/prototype/a1r2_checks.out '10 rule(s) checked, 0 failed'
checkw docs/prototype/a1r2_checks.out '[PASS] (7c)'
checkw docs/prototype/a1r2_checks.out 'exit 0, 19 PASS'

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; else echo "SOME QUOTATIONS MISSING ($N checks)"; exit 1; fi
