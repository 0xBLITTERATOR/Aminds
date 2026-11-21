# R0563 — Gate 1 specification: the register-write latency (ADR-0023 Amendment A2, convention CC-41)

**Status: DRAFT, Gate 1 revision 1, 2026-11-17, Sonnet 5.5. PROPOSED; the rule it implements is `amendments_draft.txt` (cited A2.n) and is not ratified.** This file is the correction's specification for Gate 3: the state, the functions changed in the Reference (as one patch) and in the new machine, the tests, the goldens, the tag, the host check on *Eon*, and the board sitting's outline. Line numbers are of `main` at `49f5175b` (this worktree), checked by `docs/gate1/verify_citations.sh`. "Ref" is `reference/` (the Frozen Reference as corrected through R0557); "new" is `src/` and `include/`.

**What Gate 1 did beyond writing** (so the numbers below are measured, not predicted; all scratch, outside the repository's trees, under `/home/francesco/aminds-build/tmp/r0563-proto*`; evidence under `docs/gate1/evidence/`):
- built the DESIGNED rule (not the research candidate) on a copy of the Reference and ran the three titles through the Reference exporter with `docs/gate0/tools/run3.sh`: **68 + 1 + 1 differing F lines, the same 70 lines as the research candidate, byte for byte, and the three END totals of Gate 0** (`prototype_goldens_run.txt`, `prototype_changed_f_lines.txt`, `prototype_end_totals.txt`); *Eon*'s script on time (`prototype_eon_script_timeline_*.txt`);
- ported the same design to a copy of `src/machine` + `include/` and ran 34 existing host tests against it (`prototype_machine_tests.txt`), plus scenario programs whose numbers are used in section 5 (`scenario_*`);
- **not measured at Gate 1:** the real new-machine tree with the change applied (only a scratch port); the Oracle at epsilon = 0; the cores schedule (`AM_CORES`) variants; the 44 tests that did not build in the ad-hoc build; R0559's differential test; the board; the wolf head's pictures; host speed.

---

## 1. Names, constants and the rule in one place

The rule is A2.3 D-A2.1..D-A2.8. Names (the same in both trees):

| name | where | meaning |
|---|---|---|
| `AM_CHIPSET_IPL_WRITE_LATENCY_CCK` = `3u` | `am_chipset.h` | L, CC-41. A comment cites A2.4 and says "convention, unsourced; discharge trigger R-IPL-LAT". |
| `ipl_clock` (`uint64_t`) | `am_chipset_t` | a copy of `timing->cck`, stored at the head of `am_chipset_tick`: the CCK of any register write that follows, from the Copper (inside the tick) or from the CPU (at its grant, where `bus->timing->cck` equals it). |
| `ipl_hold_until` (`uint64_t`) | `am_chipset_t` | the CCK from which the open window's writes are visible to a sample: the last noted write's `ipl_clock` + L. |
| `ipl_wr_req_mask`, `ipl_wr_req_old` (`uint16_t`) | `am_chipset_t` | INTREQ bits changed by the window's writes, and the value they had before the window's first change. |
| `ipl_wr_ena_mask`, `ipl_wr_ena_old` (`uint16_t`) | `am_chipset_t` | the same for INTENA, bit 14 (INTEN) included. |
| `cpu_req_cck` (`uint64_t`), `cpu_req_valid` (`uint8_t`), `cpu_req_end` (`uint64_t`) | `am_bus_t` | the request CCK of the CPU's last bus cycle; whether one was made since the last poll; the CCK at which the last executed step ended. |
| `am_chipset_ipl_at(const am_chipset_t *, uint64_t sample_cck, uint8_t *out_level)` | `am_chipset.h` / `.c` | the level Paula presents to a sample at `sample_cck`: D-A2.1. A pure read; stores nothing. |
| `ipl_level_of(intreq, intena)` | `am_chipset.c`, `static` | `derive_ipl`'s body as a function of two values (the one derivation, ADR-0023 D3, used by `derive_ipl` and by `am_chipset_ipl_at`). |
| `ipl_note_write(chipset, intreq_before, intena_before)` | `am_chipset.c`, `static` | opens or merges the window (D-A2.1, D-A2.4). |

> **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *Revision 1, superseded by `spec_rev2`. In the new machine `derive_ipl` does not call `ipl_level_of` (D-A3.8); the Reference keeps the split.*

`am_chipset_ipl` and `chipset->ipl` keep their contracts: the EAGER derived level (what "Paula presents" meant to every test), never a cache and never lazy (`reference/include/aminds/am_chipset.h:1487-1506`). `am_chipset_ipl_at` derives from stored state at the read and stores nothing, so it is not the lazy cache the header forbids (a `memcmp` of two chipsets still means what it means).

---

## 2. The change, function by function

### 2.1 State (`am_chipset_t`, `am_bus_t`)

- **Reference** `reference/include/aminds/am_chipset.h`: the six chipset fields are appended AFTER `den_dl` (the struct's last member, `:2954`, closing at `:2955`), as R0551 did for `den_dl` ("DECLARED LAST ... every earlier offset is asserted somewhere"). `reference/include/aminds/am_bus.h`: the three bus fields after `external_ipl` (`:521`).
- **New machine** `include/aminds/am_chipset.h`: **NOT last.** `aud_lazy_debt` and `aud_lazy_left` must remain the struct's last bytes (`_Static_assert` at `src/machine/am_chipset.c:5812`, ADR-0041 A1 D5 O5; `include/aminds/am_chipset.h:2917`); the six fields go immediately BEFORE R0559's block (`:2909-2923`), where `am_chipset_state_equal`'s third range (`src/machine/am_machine.c:1597`) covers them. `include/aminds/am_bus.h`: after `external_ipl` (`:524`), or at the struct's end if a layout assertion requires it (Gate 3 checks).
- **Reset** (D-A2.7): `am_chipset_reset` (Ref `:350`, `:368`; new `:372`, `:390`) zeroes the six fields beside `ipl = 0u`; `am_bus_reset` (Ref `:457`, `:481-496`; new `:508`, `:532-547`) zeroes the three bus fields beside `prev_ipl`/`external_ipl`. `am_chipset_init` and `am_bus_init` memset the whole struct, so need no line (their comments say so). The reset comment explains why `ipl_clock` is zeroed: the next tick re-stamps it.
- **Prototype figures** (the compiler's, on the aarch64 host the board image's pin was measured on): `sizeof(am_chipset_t)` 568 -> 592, `sizeof(am_bus_t)` 200 -> 224, `sizeof(am_machine_t)` 1,486,048 -> 1,486,096 (`prototype_sizes.txt`; the prototype appended the bus fields mid-struct, so the final figure is re-measured at Gate 3).

### 2.2 `am_chipset.c` (both trees; line numbers Ref / new)

1. **`derive_ipl`** (Ref `:194`, new `:222`): split into `ipl_level_of(intreq, intena)` (the existing body, returning the level instead of storing) and `derive_ipl(chipset)` = `chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena)`. Same results; the header comment (`:174-193`) gains one sentence naming A2.
   > **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *Revision 1, superseded by `spec_rev2`. In the new machine `derive_ipl` keeps main's text (D-A3.8); the Reference keeps the split.*
2. **`ipl_note_write`** (new, `static`, beside `derive_ipl`):
   ```
   dreq = (req0 ^ intreq) & AM_CHIPSET_INTREQ_MASK;
   dena = (ena0 ^ intena) & (AM_CHIPSET_INTREQ_MASK | AM_CHIPSET_INT_INTEN);
   if (dreq == 0 && dena == 0) return;                      /* the write changed no level bit */
   if (ipl_clock >= ipl_hold_until) { all four mask/old fields = 0; }   /* the last window is over */
   req_old = (req_old & req_mask) | (req0 & ~req_mask);     /* a bit already in the window keeps its older value */
   ena_old = (ena_old & ena_mask) | (ena0 & ~ena_mask);
   req_mask |= dreq;  ena_mask |= dena;
   ipl_hold_until = ipl_clock + AM_CHIPSET_IPL_WRITE_LATENCY_CCK;
   ```
   (The scratch prototype, `evidence/prototype_reference.diff.txt`, has exactly this.)
3. **The three note sites** (D-A2.3's list, "what counts as a register write"):
   - **the SET/CLR store** (Ref `:2486-2490`; new `:2440-2444`): capture `wr_before = *target` immediately before the store (a local declared at the top of `am_chipset_custom_write`, Ref `:1397`, new `:1360`); at the tail, AFTER the R0530 PORTS/EXTER re-assert (Ref `:2587-2590`, new `:2549-2552`) and before `derive_ipl` (Ref `:2591`, new `:2553`): `if (reg == INTREQ) ipl_note_write(chipset, wr_before, chipset->intena); else if (reg == INTENA) ipl_note_write(chipset, chipset->intreq, wr_before);`. DMACON and ADKCON reach the tail and note nothing.
   - **the AUDxDAT entry** (Ref `:1999-2002`; new `:1953-1956`): inside `if (entered)`, before `derive_ipl`: `ipl_note_write(chipset, chipset->intreq & ~(AM_CHIPSET_INT_AUD0 << channel), chipset->intena)` (the arc sets exactly that bit; the bit was clear, `aud_dat_write_event` requires `!aud_ip`, Ref `:5426-5435`).
   - **no others.** `derive_ipl` at the tick's tail (Ref `:10876`; new `:8420`) and at DSKSYNC (Ref `:3353`; new `:3314`) stay as they are: chipset events.
4. **`am_chipset_tick`** (Ref `:10267`; new `:7940`): after the `initialized` check and before any engine runs, `chipset->ipl_clock = timing->cck;` (one 64-bit store per CCK; the comment says why it is a copy and not a read: `am_chipset_custom_write` has no timing, Ref `:10399`).
5. **`am_chipset_ipl_at`** (new function, beside `am_chipset_ipl`, Ref `:1033`, new `:996`): argument checks as `am_chipset_ipl`; then
   ```
   if ((req_mask | ena_mask) != 0 && sample_cck < ipl_hold_until) {
       rq = (intreq & ~req_mask) | (req_old & req_mask);
       en = (intena & ~ena_mask) | (ena_old & ena_mask);
       *out_level = ipl_level_of(rq, en);  return AM_OK;
   }
   *out_level = chipset->ipl;  return AM_OK;
   ```
6. **`am_chipset_reset`**: the zeroing of 2.1.

### 2.3 `am_bus.c` (both trees)

- **`am_bus_cpu_cycle`** (Ref `:500`, `:536`; new `:551`, `:587`): immediately after `status = settle_debt(bus, storage)` and its check, before step (3)'s eligibility loop and before the ESYNC branch (so all three access classes are covered and before any slot wait): `bus->cpu_req_cck = bus->timing->cck; bus->cpu_req_valid = 1u;` with a comment: the request CCK of the last bus cycle, CC-41 / R-IPL-REQPOINT; "BEFORE any wait" is the decision.
- **`am_bus_reset`**: the zeroing of 2.1.
- The bus writes only its own fields and calls no new chipset function (`tests/check_bus_discipline.sh` unchanged: the poll, in `am_machine.c`, is the one that calls `am_chipset_ipl_at`).

### 2.4 `am_machine.c` (both trees)

- **The poll** (Ref `:283`; new `:460`): replace `status = am_chipset_ipl(&machine->chipset, &level);` by
  ```
  sample = (bus.cpu_req_valid && bus.cpu_req_end == timing.cck) ? bus.cpu_req_cck : timing.cck;
  bus.cpu_req_valid = 0;
  status = am_chipset_ipl_at(&machine->chipset, sample, &level);
  ```
  Everything after it is unchanged: the `external_ipl` OR (Ref `:312`, new `:489`), the level-7 edge rule and `prev_ipl` (Ref `:335-336`, new `:512-513`) run on the held level.
- **The step-end stamp**: at the two executed-step returns (Ref `:378` clause (ii) and `:600` clause (iii); new `:555` and `:778`): `status = am_bus_instruction_boundary(...); machine->bus.cpu_req_end = machine->timing.cck; return status;`. The stopped branch (Ref `:384-406`, new `:561-583`) stamps nothing, so a stopped CPU's request is never valid (D-A2.6).
- **The comment** (Ref `:254-258`, new `:431-435`): replaced. Draft text: *"(2) THE BOUNDARY POLL, at the START of the step ... the 68000 samples interrupts 'between instruction executions' (UM Sec 6.3.2); Figure 5-11 (UM p.5-10) places the sample at the falling edge that ends S4 of the instruction's LAST BUS CYCLE. R0563 (ADR-0023 Amendment A2, CC-41): for a level a REGISTER WRITE changed, the sample is the request CCK of that last bus cycle and a write is not seen before t_w + 3; for a level a chipset EVENT changed, the sample stays the boundary CCK (H-7 restated)."*

### 2.5 Headers and the H-7 comment sweep

The sentences that say the sample is "the boundary CCK (H-7 ...) ... Figure 5-11 is not legible in the sources on hand" are replaced in: Ref `include/aminds/am_chipset.h:3267-3272` (the `am_chipset_ipl` contract: it says what the function reports, and gains "the poll reads am_chipset_ipl_at, A2"), `am_machine.h:260`, `am_bus.h:262`; new `include/aminds/am_chipset.h:3261-3267`, `am_machine.h:317`, `am_bus.h:265`. The Reference's go through the patch.

### 2.6 What does not change

`chipset->ipl`'s derivation and its two derivation points (ADR-0023 D3); D4's composition and the connector's `external_ipl`; the level-7 edge rule; the CPU's mask comparison inside `am_cpu_request_autovector_interrupt`; the exception entry (X-C7, C-IA1); `am_chipset_custom_write_offset`; the Copper, the audio engine, the CIAs, the PORTS/EXTER re-assert (R0530); every chipset event's raise CCK.

---

## 3. The new machine's own obligations (not in the Reference)

1. **The barrier hash and its coverage check** (`tests/check_hash_coverage.sh`; `src/machine/am_machine.c:1121-1205` the HASH-EXCLUSIONS table; `LH` lists `:1270` group 1 for the bus, `:1280` group 3 for the chipset): every new field is machine state and is HASHED: the bus's three in group 1 beside `prev_ipl`/`external_ipl`; the chipset's six in group 3 beside `cs->ipl`. `ipl_clock` is a copy of `timing.cck`, which group 0 hashes (`:1262`): it MAY instead go in the exclusions table with the reason "a copy of timing.cck written at every chipset tick; timing.cck is hashed in group 0", the form `den_hpos` has (`:1176`); Gate 3 chooses and says which. **Consequence:** the complete barrier hash changes for every run in which a window opens, so the barrier streams of the three titles change; every committed barrier-hash golden that covers a run with an INTREQ/INTENA write changes (Gate 3 greps for them: `releases/R0559_Lazy_Audio/tests/host/r0559_copper_barriers.golden` is one, `golden/` has none); they are regenerated where they live.
2. **`am_chipset_state_equal`** (`:1597`) compares every byte up to `aud_lazy_debt` (3 ranges), so the new fields are covered by placement (2.1); a test asserts two machines with different window states compare unequal (5, T-EQ).
3. **Size pins** that the new bytes move: `src/hal/rpi4/main.c:250` (`sizeof(am_machine_t) == 1486048u`), `tests/machine/test_disk_drive.c:1416` and `:1434` (the same, with their long history comments), `src/hal/rpi4/mmu.h` (the comment `:32`); the compiler's figure is taken at Gate 3 and the comments are extended in the project's form ("R0563 (ADR-0023 A2, Gate 3): was ... "). The disk-block offset assertions (`src/hal/rpi4/main.c:278-286`) are untouched: the new chipset fields follow them.
4. **`check_audio_lazy_structure.sh`** (named in `am_machine.c:1597`'s comment): re-run; the three representation fields stay last.
5. **Scanline determinism** (A2.10): nothing reads the new state outside the bus process; `tests/check_denise_process_structure.sh`, `check_component_observation.sh` re-run and unchanged. The cores schedule (`AM_CORES`): the bus process is core 0 and owns the chipset tick, the poll and the CPU; `src/machine/am_cores.c` does not read the IPL (grep at Gate 1: no `ipl` in `am_cores.c`); Gate 3 re-greps and runs the cores libraries' tests.
6. **Performance** (§7.3): host speed and the board's `throttled` are read at Gate 3 against R0559's baseline (the shipped image `kernel8-r0559-shipped.img`'s figures); the rule adds one 64-bit store per CCK and two loads and a compare per instruction. Not measured at Gate 1.

---

## 4. Existing tests

**Named by H-7:** `tests/machine/test_machine_boundary_poll.c:33` and `:1208`: only the sentence "(H-7's convention)" about `am_chipset_ipl` and its boundary CCK; it gains "for chipset events" and its checks are untouched (they pass on the prototype).

**Measured to change (prototype on the new machine port, `prototype_machine_tests.txt`):**
- `tests/machine/test_machine_interrupts.c`: `:635` (the soft-interrupt chain) and the NMI-by-composition chain (`:927`): **9 checks fail**, because the test writes INTENA/INTREQ through the harness and asserts the next poll takes the interrupt. Amended where it lives: one executed NOP between the write and the expected entry (the entry is expected at the second poll; the first asserts "not yet", the new behaviour), the expected pc/mask/frame/`prev_ipl` checks moved with it. The "paula_level" assertions are unchanged (`am_chipset_ipl` is eager).
- `tests/machine/test_copper.c:1571` and `tests/machine/test_agnus_skeleton.c:910`: **pass with the step-end stamp** (they advance time by thousands of CCK between the write and the step); without it they fail 2 and 3 checks (stale request). Gate 3 confirms on the real tree; if either still fails it is amended like the first.

**Possibly affected, not measured (Gate 3 runs the whole `ctest`):** `tests/machine/test_audio_dma.c` (passed on the prototype), R0530's `test_irq_level.c`, `test_irq_chain.c`, `test_irq_copper.c` (pass on the first prototype for the new machine; each is built twice, so the Reference build is the other half: they must pass on both), R0559's `test_audio_lazy_diff.c` and `test_audio_lazy_copper.c` (a new-machine-versus-Reference differential with random register programs: it must still show zero differences once both trees carry the rule; it needs both corrected before it can say anything), and every test that did not build in the ad-hoc build (cores, R0555, R0562, the Denise/Paula suites).

---

## 5. New tests

**File:** `releases/R0563_Eon_Interrupt_Sampling/tests/host/test_ipl_write_latency.c`, ONE SOURCE BUILT TWICE (against `aminds_machine` and, as `_ref`, `aminds_reference` with `R0563_TREE_REFERENCE`), registered in `CMakeLists.txt` in a block modelled on R0530's (`CMakeLists.txt:2485-2498`); `add_test(NAME ipl_write_latency ...)` and `ipl_write_latency_ref`. Harness: `#define main orig_main` + `#include` of `tests/machine/test_machine_interrupts.c`'s helpers is how Gate 1's scenarios were run (`evidence/scenario_*_scratch.c.txt`); the real file includes `releases/R0462_Drive_And_Medium/tests/host/drive_host_harness.h` as R0530's `r0530_common.h` does, or copies the helpers (the Reference has no `am_paula`: guard as `r0530_common.h` does). Written BEFORE the change; each case must FAIL on the unchanged tree and pass after. **Numbers marked "printed" are what the prototype printed** (`evidence/scenario_*_output.txt`); T9 and T10 were NOT run at Gate 1 and state the rule's expectation only. "base" is the unmodified machine.

**Convention for all cases:** the write's CCK `t_w` is read from the chipset's own stamp (`m.chipset.ipl_clock`) AFTER the write, not from `timing.cck` before it (a timed access waits for its slot: in the scenario the write at `timing.cck` 38 took effect at 40).

| # | name | scenario (chip RAM program at the preamble's pc `pc0`; INTENA `$C004` written first and 3 NOPs run so its window is over) | expected | base |
|---|---|---|---|---|
| **T1** | CPU rise: not at the writing instruction's boundary | `move.w #$8004,$DFF09C` (opcode `$33FC`, 8 bytes) then NOPs; CPU mask 0 | after the step that executes the move: level 1 presented by `am_chipset_ipl`; the NEXT step does not enter (pc advances over a NOP); the one after enters (pc = level-1 handler). Printed: after the move `pc` 0x112; step 2 `pc` 0x114, not taken; step 3 `pc` 0x210, taken | step 2 enters |
| **T2** | CPU fall: the Disable race | SOFT pending and INTEN set with the CPU mask at 7; `move.w #$4000,$DFF09A`; then the test sets mask 0 between steps | the step after the Disable enters (pc = handler) although `am_chipset_ipl` already reads 0. Printed: pc 0x210, level 0 | no entry |
| **T3** | STOP wake, register write | `stop #$2000` (`$4E72`, `$2000`), CPU stopped; then a write of INTREQ SOFT from the test | three stopped steps (starting at `t_w`, `t_w+1`, `t_w+2`), the entry on the fourth, which starts at `ipl_hold_until` = `t_w + 3`. Printed: t_w 32, until 35, steps start at 32, 33, 34, 35 | entry at the first step |
| **T4** | chipset event inside the window is NOT masked | INTENA = INTEN + VERTB + SOFT written earlier; beam at (311, 225); INTREQ SET SOFT written directly (`am_chipset_custom_write`) at that CCK; two ticks later the frame wrap latches VERTB | `am_chipset_ipl_at(t_w + 2)` = 3 (the event, presented at once) and `(t_w + 3)` = 3; at `t_w + 1` = 0. Printed: 0 / 3 / 3. **The research candidate's one-old-level slot returns 0 at `t_w + 2`: this case is the mutant that separates the designed rule from it.** | n/a |
| **T5** | enable in the window holds the level, not the event (D-A2.5) | beam (311, 225); INTENA SET INTEN + VERTB written directly; VERTB latched two ticks later | `intreq` has VERTB, `am_chipset_ipl` = 3, `ipl_at(t_w + 2)` = 0, `(t_w + 3)` = 3. Printed: VERTB=1, eager 3, 0 / 3 | n/a |
| **T6** | the unit: rise and fall at the chipset | INTENA `$C004`, elapse 10; INTREQ SET SOFT; then (elapse 10) INTENA clear `$4000` | rise: `ipl_at(t_w)` 0, `(t_w + 2)` 0, `(t_w + 3)` 1 (printed 0, 0, 1); fall: `(t_w + 2)` 1, `(t_w + 3)` 0 (printed 1, 0). `am_chipset_ipl` is eager (1, then 0) throughout | n/a |
| **T7** | reset clears the window | an open window; then `am_chipset_reset` | `ipl_at(any)` 0; the six chipset fields 0; after `am_machine_reset` the three bus fields 0 and the first poll samples at its own CCK. Printed: 0, 0/0/0/0 | n/a |
| **T8** | overlapping writes merge (D-A2.4) | INTENA `$C00C` earlier; INTREQ SET SOFT at `t1` (direct), two CCK later INTREQ SET PORTS | `ipl_at(t1 + 3)` 0, `(t2 + 2)` 0, `(t2 + 3)` 2: both effects together at `t2 + L`; eager level 2. Printed with `t1` 38, `t2` 40: 0, 0, 2 | n/a |
| **T9** | the same-bit residual, pinned (D-A2.4) *(not run at Gate 1)* | beam (311, 225); INTENA has VERTB; INTREQ SET VERTB written at that CCK; the wrap latches VERTB again two ticks later | `ipl_at(t_w + 2)` = 0 (the event's bit is the write's bit and reads as before the write), `(t_w + 3)` = 3. **Not measured at Gate 1:** Gate 3 writes it and records the values; the expectation is D-A2.4's | n/a |
| **T10** | the Copper writer *(not run at Gate 1)* | a Copper list (real Copper, DMACON copper + master on; the setup of `test_copper.c:1571`) with `MOVE #$8004,INTREQ`; the CPU runs NOPs with INTENA `$C004` | the step that enters satisfies `cpu_req_cck(of the step before it) >= t_w + 3` and the step before it satisfied `cpu_req_cck < t_w + 3`, with `t_w` the stamp at the Copper's write | entry one boundary earlier |
| **T11** | the AUDxDAT entry | AUD0 idle, DMA off, AUD0 interrupt clear, INTENA INTEN + AUD0; `move.w #$0000,$DFF0AA` (AUD0DAT; INTENA `$C080`, DMA off) from the CPU | like T1: the AUD0 level (4) is presented one boundary after the writing instruction's. Printed: after the move `am_chipset_ipl` 4, pc 0x112; step 2 pc 0x114, not taken; step 3 pc 0x240 (handler 4), taken | step 2 enters |
| **T12** | a stale request is not used | INTENA `$C004`, two NOP steps; then INTREQ SOFT is written (timed), the test advances time with `am_bus_elapse` by 1,000 CCK, and steps | the step enters at once (sample = the poll's own CCK, because `cpu_req_end != timing.cck`; the request of the timed write's own bus cycle is stale and ignored). Printed: pc 0x210, taken. Without the stamp (the first prototype) two older suites that advance time the same way failed 5 checks | enters |
| **T-EQ** | state equality sees the window | two machines run alike; one gets an open window | `machine_state_equal` is false; true again after the window is consumed and both are driven alike | n/a |

**Reference versus new machine (the Oracle's unit form):** T1, T2, T3, T6, T8 run in a differential mode too: the same program on a machine of each tree, state compared after every step through the tree's own equality (as R0530's `r0530_common.h` does for the two trees), zero differences.

**Mutants** (`tests/host/mutate_ipl_write_latency.sh`, as R0530's `mutate_irq_level.sh`; each must be KILLED by at least one case): M1 L = 2; M2 L = 4; M3 rises only (no hold on a fall: T2, T6); M4 the sample is the poll's CCK, never the request (T1); M5 the AUDxDAT site does not note (T11); M6 the Copper path does not note (T10); M7 the single old-level slot instead of the masks (T4); M8 the window is not cleared by reset (T7); M9 the step-end stamp dropped (T12); M10 `cpu_req_valid` not cleared by the poll, so a stopped CPU keeps a stale request (T3); M11 a changed-bit test replaced by a level-changed test (T8, T4); M12 `am_chipset_ipl_at` stores its result (T-EQ and the memcmp rule).

**Text check** (`tests/host/check_ipl_text.sh`, as R0530's `check_level_latch_text.sh`): both trees carry the same `ipl_level_of`, `ipl_note_write`, `am_chipset_ipl_at`, the same constant and the same three note sites; the comment at the poll names A2 and CC-41.

---

## 6. The Reference patch, its manifest and the tag; the goldens

1. **The patch:** `reference/corrections/R0563_register_write_latency.patch`, ONE file for the release (R0556's R4 a), a unified diff against the named commit plus R0530, R0531, R0549, R0551, R0556, R0557 applied in order (paths `a/src/machine/...`, `a/include/aminds/...`, "so its line numbers are exact for the sequential application", as R0557's does). Files: `src/machine/am_chipset.c`, `am_bus.c`, `am_machine.c`; `include/aminds/am_chipset.h`, `am_bus.h`, `am_machine.h` (the comment sweep). Procedure of `reference/README.md`, "The procedure" 1-6: `git apply --check` strictly on a clean extract of the named commit plus the previous patches, then apply; make `reference/src` and `reference/include` equal the result; regenerate `reference/MANIFEST.sha256` (every file and one line per patch); add the README table row (sha256, "R0563 (ADR-0023 Amendment A2 ...)", tag `frozen-reference-r0563`); `tests/check_reference_frozen.sh` must pass. R0563's row says, as R0556's does, whether the patch applies to the named commit alone (it does not: it changes lines R0551 and R0556 introduced, to be checked).
2. **The tag:** `frozen-reference-r0563`, set at the freeze commit by the session; the old tags stay.
3. **Regenerate-and-compare, step 6 of the procedure:** re-export the three titles with the corrected Reference (`tools/refexport`, the commands of `docs/gate0/tools/run3.sh`; the ROM and the diskettes are read in place, never into the tree) into a scratch directory and compare the F lines with `golden/`.
   - **Expected, from the Gate 1 prototype, and the check:** `golden/workbench_13/manifest.txt` **68** F lines (fields 453-454, 604-605, 634-635, 706-707, 738-739, 762-763, 794-795, 883-884, 898-899, 912-913, 1357-1358, 1853-1854, 1890-1891, 1909-1910, 1978-1979, 2117-2118, 2138-2139, 2282-2283, 2354-2355, 2406-2407, 2418-2419, 2469-2470, 2501-2502, 2525-2526, 2533-2534, 2682-2683, 2698-2699, 2717-2718, 2738-2739, 2813-2814, 2834-2835, 2922-2923, 2955-2956, 3141-3142; audio hash and sample count only), `golden/capricorn_one/manifest.txt` **1** (field 219, frame hash), `golden/state_of_the_art/manifest.txt` **1** (field 4008, frame hash); the three END totals `afad6b6db3edfa06`, `c2ef45e269d68d29`, `6bbc51705a9f06ba` (from `ab299a347df68471`, `26f31b66fe4dd40a`, `a0440995fdf06bda`); every `S` stage line unchanged (`golden/*/stages.txt` and the manifest's `S` lines). `evidence/prototype_changed_f_lines.txt` lists the 70.
   - **If the patch's output is not exactly this, the release STOPS at Gate 3**: each additional or missing line is traced (the Gate 0 method: `tools/addprobe.py` and the interrupt/register-write probe) and judged neutral or not before anything is committed, and a non-neutral one returns to Francesco. The committed goldens change ONLY on the lines the comparison shows, and the release names each (A2.9 item 1 is the list; the three judgements are G0 t2 section 2).
4. **`golden/` regenerated** in the same commit as the new machine's change, because `tests/` and the Oracle compare against them; the board hash method (`check_board_hash.sh`, R0522) is run for the new barrier hash (3.1).

---

## 7. The Oracle at epsilon = 0 (§17.8)

After the new machine carries the rule: the Perceptual Oracle on the three titles on the host, **ε = 0**, exactly as R0556/R0557 did (R0559's `tests/host/oracle_r0559.sh` is the recipe; `tools/oracle`); the same on the cores schedule (`AM_CORES` default image's library). The Reference is the corrected one. **Any difference is a bug in one of the trees**, not a tolerance: both carry the same functions and the same state, so the barrier streams must agree on every published frame and audio hash. Gate 3 also runs T1/T2/T3/T6/T8's differential form (5). The Oracle on *Eon* (the host check of 8) is run for the first 5,700 fields, and the wolf head's frames of fields 5580-5640 are compared pixel for pixel between the two trees (not committed; ADF-derived pixels stay out of the repository).

---

## 8. *Eon*'s host check (the wolf part on time)

The research's measure (EW §2, §4): the script interpreter's op 3 at `$C05FD4` and the music counter `$C08764`, with the due time in `d2`; `late` = counter - due.
- **Tool:** `tools/research/eon_wolf_regs.c` from `research-eon-wolf` (`--bp C05FD4 --peek C08764`; `evidence/eon_late_wrapper.sh.txt` is the research scratch's wrapper, copied); built against each tree (the Reference's sources and the new machine's library). The release carries it as `releases/R0563_Eon_Interrupt_Sampling/tests/host/eon_script_check.sh` with the C source in `tools/research/` form (no ROM or ADF byte in either; both read in place).
- **Expected, Reference (the prototype's printed rows; field, due, counter, late):** 447/0/-6/-6, 1197/743/743/0, **1664/1200/1209/9**, 2312/1857/1857/0, 3055/2600/2600/0, 3798/3343/3343/0, 4170/3715/3715/0, **4913/4458/4458/0**, 5656/5201/5201/0 (base, unmodified: 1686/1200/1231/31 and **5052/4458/4597/139**). The wolf part's switch at field 4913 with late 0 is the acceptance of "the part on time".
- **The main loop's cadence** (EW §4): `$C033A2` reached on every field (breakpoint at `$C033A2`: fields 4400, 4401, 4402 ...), not every second; the new machine reads the same.
- **The pictures** (not measured at Gate 1): frames every 20 fields from 5560 to 5700 on the corrected Reference and on the new machine: the lower flock across the gap, then the wolf head about fields 5580-5640, then the planet from about 5660 (EW §7 on the candidate). Equality between the two trees is the Oracle's; "the wolf head is the wolf head" is a look by the session on the first frames, as the research did (described in words in the record; no pixels committed).

---

## 9. The board sitting (outline only; Francesco alone: CLAUDE.md, "the one named exception")

The session prepares the image and the table and stops. **Nothing here is claimed done.**
- **The image:** the shipped image with R0563's machine (named by the session at the freeze; the delivery directory `/home/francesco/aminds-target-images/` holds only the current sitting's kernels, with `SHA256SUMS`, as the memory rule says), the cores schedule and the flip on, no research option.
- **The sitting table** (kernel, log name, outcome to verify; one row per item):
  1. **The three titles' board Oracle**: *Workbench 1.3*, *Capricorn One*, *State of the Art*, the board's complete hash compared with the host run (`tools/board_compare.sh`): PASS expected, the new barrier hash (3.1) being the same on both. His reading of the pictures and sound as usual ("nessun rallentamento", `throttled` 0).
  2. ***Eon* with the swap gesture** (disk A, then disk B as at R0529/R0543): the wolf part on time, the lower bird flock present, the wolf head present; no stutter, no lag, music and picture together.
  3. **One visible side effect to ask about**: *Capricorn One*'s start (a 30-CCK white/black split moving for one field, A2.9 item 1): a screen look at the title's first seconds; judged neutral on the host, no board reading exists.
  4. The write test and the swap are NOT part of this release's rows unless he asks (R0549's "test scrittura no" precedent).
- **A skip is his** ("le salto"): rows skipped pass to the register, as R0557's did.

---

## 10. Order of work at Gate 3 (after the blind Gate 2 and his ratification)

1. The new tests first (5), against both unchanged trees: all cases FAIL (T4-T9, T-EQ cannot even compile for lack of `am_chipset_ipl_at`: the stub and the fail-first rule are stated in the file's header, as R0556's).
2. The Reference patch (6), strict apply, manifest, README, `check_reference_frozen.sh`; the new tests pass on `_ref`; regenerate-and-compare (6.3): the 70 lines or stop.
3. The new machine (2, 3); the tests pass on `aminds_machine`; amend `test_machine_interrupts.c`; run the whole `ctest` and the `verify` script; read every failure against section 4.
4. Hash, size pins, goldens, board hash method (3).
5. The Oracle (7), the *Eon* check (8), the mutants (5), the text check.
6. The session's freeze documents; the register edits and annotations of A2.6; the tag; the board image prepared and handed off (9).

**Rework rule:** if the real tree disagrees with a number printed in this file, the file is corrected first and the difference is reported, as R0559's reworks were; a disagreement in the 70 lines is not a rework, it is a stop (6.3).
