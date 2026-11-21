# R0563 - Gate 1 revision 3, part 1: where CC-41's cost lives (a Gate 0-style analysis)

**Revision 4** (2026-11-21): Gate 2 attempt 1's C-8 item 3 applied in section 2; the rest of this file is unchanged (`gate2_response_a3_1.md`).

**Model in force: Opus 5.5** (`claude-opus-5-5`), as a subagent on the coordinator's brief. R0563's Gates run on Opus by his R7 (a) (the release's recorded rule-14 deviation). `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel: "high"`; the repository's `.claude/settings.json` has no model key; no fallback was observed.

**Why this exists.** On 2026-11-21 the board read rule L as failing on *Spooky Town* with the stack image `kernel8-stack-c2-f-spooky.img` (t = 10: -46,940 us, 79 late fields; t = 120: -8,872 us, 77 late fields). The host investigation (`/home/francesco/aminds-build/t10-stack-invest/evidence/`) put the cost on CC-41's poll and its per-CCK stamp. Francesco's decision, as received: **"b: subito al Gate 1"**, meaning a new design with no per-step and no per-colour-clock cost when no window is open.

**Bounds.** Design and specification only. No `src/` or `reference/` change is committed. One scratch prototype, never committed, is described in section 6. **Nothing was done on the board.**

**Tree cited.** Branch `r0563-gate1-rev3` from `origin/r0563-gate3` `d55e59aa`. Line numbers are that tree's. "Ref" means `reference/`, which is the Frozen Reference after base plus 7 patches. "New" means `src/` and `include/`.

---

## 1. What CC-41 added, and where it runs

The state ADR-0023 A2 added, in both trees:

| field | declared (new / Ref) | written | read |
|---|---|---|---|
| `am_chipset_t.ipl_clock` (u64) | `include/aminds/am_chipset.h:2952` / `reference/include/aminds/am_chipset.h:3002` | **every CCK**, at the head of `am_chipset_tick` (`src/machine/am_chipset.c:8091`; Ref `reference/src/machine/am_chipset.c:10416`) | only by `ipl_note_write`, at a register write (`am_chipset.c:291`; Ref `:263`) |
| `ipl_hold_until` (u64) | `am_chipset.h:2953` | at a note (`am_chipset.c:291`) and at a retire (`:1105`) | the poll (`:1081`), a note (`:278`), the retire (`:1103`) |
| `ipl_poll_cck` (u64) | `am_chipset.h:2954` / Ref `:3004` | **every poll**, `am_chipset_ipl_polled` (`am_chipset.c:1102`; Ref `:1139`) | only by `ipl_note_write`'s merge test (`am_chipset.c:278`; Ref `:250`) |
| `ipl_wr_req_mask/old`, `ipl_wr_ena_mask/old` (4 x u16) | `am_chipset.h:2955-2958` | at a note (`am_chipset.c:285-290`); zeroed at a retire (`:1106-1109`) | the poll (`:1080-1085`), a note |
| `am_bus_t.cpu_req_cck` (u64) | `include/aminds/am_bus.h:546` | **every CPU bus cycle**, `am_bus_cpu_cycle` after `settle_debt` (`src/machine/am_bus.c:601`; Ref `reference/src/machine/am_bus.c:550`) | the poll's sample (`src/machine/am_machine.c:475`) |
| `am_bus_t.cpu_req_end` (u64) | `am_bus.h:547` | **every executed step**, after `am_bus_instruction_boundary` (`am_machine.c:579`, `:804`; Ref `reference/src/machine/am_machine.c:402`, `:626`) | the poll's sample (`am_machine.c:475`) |

**The poll** (`src/machine/am_machine.c:475-484`) runs once per `am_machine_step`. It computes `sample` first, calls `am_chipset_ipl_at` (`am_chipset.c:1069-1091`), and then calls `am_chipset_ipl_polled` (`:1094-1112`), which stores `ipl_poll_cck` and retires the window **unconditionally whenever `ipl_hold_until <= poll_cck`**. That test is also true when no window is open (`ipl_hold_until == 0`), so with no window open every poll stores `ipl_poll_cck` and zeroes the five window fields that are already zero.

**On the board compiler's image** (the investigation's `-g` rebuilds, byte-identical to the judged images, `evidence/identity.txt`):
- **The shipped poll is 3 instructions.** `ldr w0,[x19,#168]` (`chipset.initialized`), `cbz`, `ldrb w0,[x19,#172]` (`chipset.ipl`) (`evidence/shipped_poll_disasm.txt`, `8d9b0`-`8d9bc`).
- **The stack's poll fast path is 18 instructions** (`evidence/stack_poll_disasm.txt`, `8f548`-`8f598`, the masks-zero path). They are:
  - the sample: 4 or 5 instructions (`cpu_req_end` load, compare, branch, `cpu_req_cck` load);
  - the `initialized` test: 2;
  - the two mask loads, the `ipl_hold_until` load, the OR and the branch: 5;
  - the `ipl` load: 1;
  - `str x26,[#744]` (`ipl_poll_cck`), compare, branch: 3;
  - `str xzr,[#736]` (`ipl_hold_until`) and `str xzr,[#752]` (the four masks/olds at once): 2.

  That is **+15 instructions, 3 of them stores, on every step**. `am_chipset_tick`, inlined into `enter_one_cck`, adds **one 64-bit store on every CCK**.
- **`am_bus_cpu_cycle` is 208 instructions in all four images** (shipped, R0563, R0564, stack; `evidence/attrib_hot_symbols.txt`). The request stamp costs no measurable static size.

**The board's dynamic reading** (`evidence/board_inst_delta_vs_steps.txt`, the stack log minus the F1 boot): +10.04 instructions per `am_machine_step` (least squares, r = 0.966, 74 windows). The value is 11.55 at t = 10 and 11.56 at t = 120.

---

## 2. What the STOPPED 68000 does on every CCK

While `cpu.stopped`, every `am_machine_step` is one colour clock.

1. **The step wrapper**, `am_machine_step` (`am_machine.c:324-394`):
   - the presentation and cores checks;
   - `machine_paula_idle`;
   - the cores step end;
   - `am_bus_present`.
2. **`machine_step`** (`:396`):
   - `machine->initialized` (`:409`);
   - `cpu_word_cycles = 0` (`:428`);
   - **the poll** (`:475-484`);
   - `level | external_ipl` and the level-7 edge rule;
   - `am_cpu_request_autovector_interrupt` (the level is below the mask: not taken);
   - the stopped branch, `am_bus_elapse(&machine->bus, 1u, ...)` (`:584-606`).
3. **`am_bus_elapse`** (`am_bus.c:824-846`) calls **`enter_one_cck`** (`:96`) once. That is the timing tick (`:109`) and then `am_chipset_tick` (`:130`). The tick's **first** statement after its argument checks is `ipl_clock = timing->cck` (`am_chipset.c:8091`).

The stopped CPU does **no bus cycle and no executed step**: `cpu_req_cck` and `cpu_req_end` are never written there. **All of CC-41's cost in these fields is the poll's +15 and the tick's +1, per CCK.**

**These fields are where the shipped machine has no margin.** On the host (`evidence/host_field_time_ab.txt`; host gcc, not a Cortex-A72, ratios indicative):
- A2 costs **+4.53 %** on the 39 fields where the 68000 is stopped all field (steps >= 69,000);
- **+3.28 %** on the period-1 fields 314-392;
- **+0.21 %** over 6,100 fields.

Rule L's room at t = 10 is the shipped reading's 3.19 ms (-1,810 us against -5,000 us) over a 79-field window of about 5.6 M colour clocks.
- At the board's 1.5 GHz (`src/hal/rpi4/config.txt:37-43`: `force_turbo=1` holds the ARM at `arm_freq`, "1.5 GHz on the Pi 4") that is about 4.8 M cycles, **about 0.85 cycles per CCK**.
- At the Cortex-A72's typical rate of about one instruction per cycle, that is **under one instruction per CCK**.

So an addition of one instruction per CCK can use it up [G2 C-8 item 3: revision 3 wrote "0.8 cycles" without its clock assumption]. **The no-window path must therefore be the shipped path, instruction for instruction.**

---

## 3. Which state exists only to decide the no-window case

The window's **meaning** (D-A2.1, D-A2.4) needs only:
- `ipl_hold_until`;
- the four mask/old fields;
- the write's CCK, at the write;
- the sample point, at a poll that finds a window open.

Each candidate field, taken in turn:

1. **`ipl_poll_cck` is redundant.** Its only reader is `ipl_note_write`'s merge test, `ipl_hold_until <= ipl_poll_cck` (`am_chipset.c:278`). A2 calls that retire "redundant with am_chipset_ipl_polled's and harmless" (`am_chipset.c:267`; ADR-0023 A2 D-A2.4: "and, redundantly, by a write that finds `ipl_hold_until <= ipl_poll_cck`").

   **Invariant I1:** `ipl_hold_until == 0 || ipl_hold_until > ipl_poll_cck`.
   - After a poll at `p`, either `ipl_hold_until <= p` and it is zeroed (`:1103-1105`), or `ipl_hold_until > p`.
   - After a note, `ipl_hold_until = ipl_clock + 3` with `ipl_clock >= ipl_poll_cck`. That holds by N-3, `ipl_clock == timing.cck` whenever a write can occur (A2 D-A2.7; `am_chipset.h:2933-2939`), and because the clock does not run backwards between a poll and a later write.
   - `am_machine_reset` rewinds the clock (`am_timing_reset`, `am_machine.c:214`) but zeroes both fields in the same reset (`:219`, `am_chipset.c:444-446`).

   Under I1, `ipl_hold_until <= ipl_poll_cck` holds exactly when `ipl_hold_until == 0`.

   **Measured** on the scratch prototype (section 6): the Reference build checks I1 after every step of T1, T2, T3, T6, T8, T13 and RND1-3 (93,191 + 3 x 150,000 steps). **0 violations.**
2. **The masks-zero test is redundant.** A note sets a non-zero mask and `ipl_hold_until >= 3` together (`:289-291`, after the `dreq == 0 && dena == 0` early return at `:275-277`), and a retire and a reset zero them together. So `(masks != 0)` holds exactly when `ipl_hold_until != 0`. **Measured:** 0 violations in the same traces.

   **So `ipl_hold_until` alone is a complete sentinel.** "No window open" is exactly `ipl_hold_until == 0`. In that state A2's `am_chipset_ipl_at` returns `chipset->ipl` (`:1089`), and A2's `am_chipset_ipl_polled` only rewrites zeros and `ipl_poll_cck`.
3. **`ipl_clock` exists only so that the note knows `t_w`.** `am_chipset_custom_write` has no timing argument (A2.3 Terms; `am_chipset.h:2933-2936`), so A2 copies `timing->cck` on every tick to make it available at the rare write. Its value is `timing.cck` at every point a write can occur (N-3), and the barrier hashes `timing.cck` in group 0 (`am_machine.c:1287`). It is a per-CCK copy of state that already exists.
4. **`cpu_req_cck` and `cpu_req_end` carry real information.** The request CCK of the last bus cycle cannot be derived after the fact:
   - the slot waits are a local count (`am_bus.c:710`);
   - `cpu_word_cycles` is zeroed at the boundary (`:1223`) and again at the step's start (`am_machine.c:428`).

   The step-end stamp is what tells "the clock moved since the last executed step" (a stopped step, a caller's elapse, a reset) from "it did not". The boundary's own remainder is charged through the same `am_bus_elapse` (`am_bus.c:1188`), so no elapse-side flag can tell the two apart. **Mutant M9 ("the stamp not consulted") is killed by T3 and T12** (Gate 3 record section 10).

   Neither field is written in the stopped-CPU fields. They are kept. Their cost is per executed step (one store) and per CPU bus cycle (one store), and it is disclosed in `spec_delta.md` section 5.

---

## 4. Which of it is hashed, compared or exported

1. **The barrier hash** (`am_machine.c:1260`, `line_barrier`):
   - group 1 hashes `b->cpu_req_cck` and `b->cpu_req_end` (`:1296`);
   - group 3 hashes all seven chipset fields (`:1307-1308`);
   - group 0 hashes `m->timing.cck` (`:1287`).

   The HASH-EXCLUSIONS table (`:1146-1230`) lists the wiring pointers (`am_bus_t.timing`, `:1152`) and `den_rec` (`:1198`), and the per-tick copy `den_hpos` ("a copy of timing.hpos written at every chipset tick", `:1201`). `tests/check_hash_coverage.sh` requires every member to be hashed or excluded, and never both (its header, (1)).
2. **The barrier pins** (re-pinned by Gate 3, commit `ea5c08f0`):
   - `releases/R0559_Lazy_Audio/tests/host/r0559_copper_barriers.golden`: D and A lines; column 1 is the barrier hash, then groups 0-7;
   - `releases/R0562_Core0_HAL/tests/host/r0562_barrier_chain.golden`: seven lines;
   - `releases/R0522_Board_Hash/tests/host/test_board_hash.c:268`: AMBAR2 sha256 `04f939eb...`;
   - `releases/R0526_Denise_Record/tests/host/ref/reentry_r0563.txt`: the `bars=` tokens.
3. **The board hash** (the H images, `board-hash=on`) is the same `line_barrier` computed on the board. It is compared with the host's by the run sheet's H rows, not against a committed constant.
4. **The exporter.** `tools/refexport/refexport.c`:
   - The F lines and END hash **only the guest's output**: rows per line (`:168-173`), audio samples (`:204`), and the lines themselves into END (`:548`).
   - The barrier stream AMBAR2 is written from `line_barrier`'s hash and its eight group hashes (`:182-190`, under `RX_NEW_MACHINE`).
   - So **the F lines, END and the Oracle are blind to the representation**. Only AMBAR2, the barrier goldens and the board-hash rows see it.
5. **State equality.** `am_chipset_state_equal` (`am_machine.c:1625-1645`) is a `memcmp` over three ranges that skip `aud_percnt_stored` and `den_rec` and end at `aud_lazy_debt`. The seven window fields are compared by placement. The bus fields enter each test-side `machine_state_equal` field by field (Gate 3, G2 C-3).
6. **The Reference** has no barrier hash. It is compared with the new machine only by output (the Oracle, `tests/host/oracle_r0563.sh`) and by the per-step trace of `test_ipl_write_latency` built twice (`tests/host/run_ipl_diff.sh`). That trace prints `until=`, `poll=`, the four masks and the bus's two fields (`test_ipl_write_latency.c:355-366`).

**What follows for any design that changes the representation:**
- Group 3 changes on every barrier, and so does every pin of item 2.
- The F lines, END, the goldens and the Oracle's verdict cannot change unless the guest's behaviour changes.
- The trace comparison must print what both trees carry.

---

## 5. Answers in one place

| question | answer |
|---|---|
| state that exists only so the no-window case can be decided | **`ipl_poll_cck`** (redundant by I1), **the masks-zero test** (redundant with `ipl_hold_until != 0`), and **`ipl_clock`**, a per-CCK copy of `timing.cck` made only for the rare note |
| state that carries information and stays | `ipl_hold_until`, the four mask/old fields, `cpu_req_cck`, `cpu_req_end` |
| hashed today | all nine (group 1: `am_machine.c:1296`; group 3: `:1307-1308`) |
| written on every CCK | `ipl_clock` (`am_chipset.c:8091`) |
| written on every poll, so on every stopped CCK | `ipl_poll_cck` (`:1102`), and rewrites of zeros into `ipl_hold_until` and the four masks (`:1105-1109`; on the board two stores, `stack_poll_disasm.txt` `8f594`, `8f598`) |
| the stopped CPU's step, per CCK | wrapper, poll, autovector request, `am_bus_elapse(1)`, `enter_one_cck`, tick; A2 adds the poll's +15 and the tick's +1 |

---

## 6. The scratch prototype (evidence for parts 2 and 3; never committed)

`/home/francesco/aminds-build/r0563-rev3-proto/`, a `git archive` of `d55e59aa` with option A of `amendment_draft.md` applied to the **new machine only**. The Reference is untouched.
- **Host build:** Release, host gcc 14.2.
- **Test adaptation:** `test_ipl_write_latency.c` was adapted in scratch only:
  - the new tree reads `t_w` from `timing.cck`;
  - T7's field list names the five fields and the clock source;
  - the trace prints `poll=0` in both trees;
  - the Reference build appends `I1BAD`, `N3BAD` or `MASKBAD` to a step whose state violates I1, N-3 or "masks non-zero exactly when the window is open".
- Results are in sections 3 and 6 of `spec_delta.md`, and in `/home/francesco/aminds-build/r0563-rev3-proto/ev/`.
