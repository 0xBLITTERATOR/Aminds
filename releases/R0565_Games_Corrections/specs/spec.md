# R0565 - Gate 1 specification: the seven corrections, rule by rule, with their state, their changes in both trees, and their acceptance tests

2026-11-22. Opus 5.5 (the release's rule-14 deviation). Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21. This is the Gate 2 rework of attempt 1 (`docs/gate2/blind_review_1.md`; `docs/gate2/response_1.md`) and attempt 2 (`docs/gate2/blind_review_2.md`, C-2..C-6, N-1..N-3; `docs/gate2/response_2.md`), which changes no rule; the first ratified text is `eb8c6adf`. The five DA DECIDERE points are decided by his answers, as received (`docs/gate0/risposte.md`, 2026-11-22): E-1 *"a: solo questa istruzione (Recommended)"*; G4 *"a: solo l'accensione (Recommended)"*; CC-45, the C-IL7 line-312 case and CC-48 (1) *"a: tutte raccomandate (Recommended)"*; the sitting *"a: tre righe (Recommended)"*. Each is the reading this spec already stated. It is the input of the blind Gate 2 (Opus, his Q10 a) and of Gate 3 (Opus).

**Authority.** The ratified amendment texts govern this spec (§11.1). Where the two disagree, the text wins and this file is fixed. Line numbers are those of the worktree `r0565-gate0` at `79689ce4` (`main` with R0563's freeze merged), written **Ref** (`reference/...`) and **new** (`src/...`, `include/...`). The new machine's headers are `include/aminds/`, the Reference's `reference/include/aminds/`.

**Gate 3 works on a `main` that carries R0563** (his Q11 a), with the Reference patch cut after R0563's (ADR-0023 A1).

| section | correction | text |
|---|---|---|
| A | WORDSYNC | `docs/gate1/adr_0031_a3.md` |
| B | CIA output | `adr_0022_a2.md` |
| C | chip RAM repeat | `adr_0016_a1.md` |
| D | hires $D8 | `adr_0026_a3.md` |
| E | Address Error PC | `adr_0011_a1.md` |
| F | trace | `adr_0087.md` |
| G | VPOSW/LOF | `adr_0040_a1_0025_a1.md` |

The other sections:
- H, the goldens: `specs/goldens_plan.md`;
- I, the Reference patch: `specs/reference_correction_plan.md`;
- J, the new machine's own obligations;
- K, the Oracle and the games;
- L, performance;
- M, the board;
- N, the order of work.

The pacing finding is `specs/pacing_313.md`.

**Common to every section.**
- Each rule changes in both trees, in the same release, with the same text: the Reference by the patch (I), the new machine by ordinary edits.
- Every comment, header and register row that states the old rule is **annotated**, never silently rewritten (frozen text is only annotated). Each annotation names the release and the amendment.
- A release's new tests go in `releases/R0565_Games_Corrections/tests/host/` (CLAUDE.md), and reuse existing harnesses by inclusion.
- An older test's assertion of a rule that a ratified amendment changed is amended **where it lives**, annotated "R0565 ADR-xxxx Ay". Each is listed below.
- Every new test is written first, and must **fail on the base** where the rule changes, or be declared a regression guard where it does not (R0563 C-8's split). Each rule has at least one **mutant** that the new tests kill (R0556/R0563 precedent: `tests/host/mutate_games.sh`).
- Builds and runs follow the session rules: `TMPDIR=/home/francesco/aminds-build/tmp nice -n 19`, build trees under `/home/francesco/aminds-build/`, at most two heavy jobs at once. The ROM and ADFs are read in place, never copied or committed, and no ADF-derived pixels go in committed files.

---

## A. The WORDSYNC gate (ADR-0031 A3, CC-42)

**Rule.** In `am_chipset_custom_write`'s DSKLEN case, the start branch (bit 15 now and before) clears `dsk_synced` right after `chipset->dsk_active = 1u;`. Nothing else changes.

**State.** None new.

**Changes.**
- Ref `reference/src/machine/am_chipset.c:2197`, new `src/machine/am_chipset.c:2214`: add `chipset->dsk_synced = 0u;` after the `dsk_active` store.
- Annotate:
  - the block at Ref `:2185-2191` / new `:2202-2208`;
  - "NOT CLEARED HERE: `dsk_synced`" at Ref `:2223` / new `:2240`;
  - the word-feed comment at Ref `:3457-3460` / new `:3481-3484`;
  - the header text `am_chipset.h:2040-2045` (both trees).

**Tests** (`tests/host/test_games_a_wordsync.c`; the disk harness of `tests/machine/test_disk_dma.c` / R0476's suite by inclusion). Each drives the controller with a synthetic word stream (no ADF): words `W0..Wn`, a sync word `S` = DSKSYNC, ADKCON WORDSYNC set, a READ of LENGTH 4.

| id | sequence | expected |
|---|---|---|
| T-A1 | disarm; `S` passes; arm; start; then `S`, `D1 D2 D3 D4` | the four words admitted are `D1..D4`. Base: the words after the first `S` are admitted at once, the `S` after the start is data, and the buffer is shifted. **Fails on base.** |
| T-A2 | disarm; arm; `S` passes; start; `S`, `D1..D4` | as T-A1. **Fails on base.** |
| T-A3 | start, sync, two words admitted; start again (bit 15 written over the running transfer); `X1`; `S`; `D1..D4` | `X1` not admitted; `D1..D4` admitted (CC-42). **Fails on base.** |
| T-A4 | disarm; `S` passes | INTREQ DSKSYN set (regression guard, F-DK4) |
| T-A5 | start; `S`; `D1`; DMACON DSKEN off for one slot; on; `D2` | `D2` admitted without a new sync (regression guard, M-11) |
| T-A6 | WORDSYNC clear; start; `D1..D4` | admitted from the first word (regression guard) |

**Mutant A-M1:** remove the new line. T-A1, T-A2 and T-A3 must fail.

**Existing tests to amend:** none expected. R0476's T-cases that assert "not cleared at arming" stay true (arming still clears nothing). Gate 3 runs the disk suites and lists any assertion found to depend on a pre-start match.

---

## B. The CIA serial output (ADR-0022 A2, CC-43/44/45)

**State.** In `am_cia_t` (`include/aminds/am_cia.h:197` and the Reference's), after `port_b_input`:

```
uint8_t sdr_out_left;     /* Timer A underflows still to go in an output-mode transmission; 0 = idle (ADR-0022 A2) */
uint8_t sdr_out_pending;  /* 1 = SDR rewritten during a transmission: the next byte (ADR-0022 A2) */
```

They are zeroed by `am_cia_init`'s `memset` (`am_cia.c:20`); no other init code is needed. In the new machine, `hash_cia` (`src/machine/am_machine.c:1271-1284`) adds both after `port_b_input`.

**Rules, exactly.**
1. **SDR write** (`am_cia_write`, `case AM_CIA_REG_SDR`, `am_cia.c:660-669`, both trees):
   ```
   cia->sdr = value;
   if ((cia->cra & AM_CIA_CRA_SPMODE) != 0u) {
       if (cia->sdr_out_left == 0u) cia->sdr_out_left = 16u;
       else cia->sdr_out_pending = 1u;
   }
   ```
2. **Tick** (`am_cia_e_tick`, after Timer A's `timer_step`, `am_cia.c:168-171`, before Timer B's block):
   ```
   if (ta_underflowed && cia->sdr_out_left != 0u) {
       cia->sdr_out_left--;
       if (cia->sdr_out_left == 0u) {
           icr_raise(cia, AM_CIA_ICR_SP);
           if (cia->sdr_out_pending != 0u) { cia->sdr_out_pending = 0u; cia->sdr_out_left = 16u; }
       }
   }
   ```
   `ta_underflowed` is set only when Timer A runs (START, INMODE 0), so a stopped timer holds the count, and a one-shot timer stops itself after its underflow (CC-43).
   **No SPMODE test here** (Gate 2 finding 10). `sdr_out_left != 0` implies SPMODE = 1: a transmission starts only from a write with SPMODE = 1 (rule 1), and CC-44 zeroes the count on 1 -> 0 (rule 3). A test would be redundant and its mutant (Gate 1's B-M4) unkillable. The invariant is asserted instead by T-B10. The amendment's "each underflow ... while SPMODE = 1 and a transmission is running" stays true by that invariant.
3. **CRA write** (`case AM_CIA_REG_CRA`, `:687`): before `cia->cra` is overwritten, test old SPMODE = 1 and new SPMODE = 0, and if so set `sdr_out_left = 0`, `sdr_out_pending = 0` (CC-44). The handshake block (`:700-760`) is unchanged.
4. **CC-45** needs no code: rule 1's test is made on the CRA at the write.
   **The order of a write against an underflow in the same colour clock** (Gate 2 N5). `am_chipset_tick` runs the CIA's E tick at every CCK with `cck % AM_TIMING_E_PERIOD_CCK == 0` (Ref `am_chipset.c:10455-10469`, new `:8195-8209`). `enter_one_cck` ticks the chipset before any CPU transfer at that CCK, so a CPU write to SDR or CRA lands after that CCK's E tick. Therefore:
   - an underflow in the write's own colour clock happened before the write and is not counted;
   - the first counted underflow is at the next E tick that underflows Timer A.

   This is the general case, not a corner (Gate 2 attempt 2, N-3): ESYNC places every CPU access to a CIA at an E anchor (`src/machine/am_bus.c:755-785`), so every CPU write to SDR or CRA lands in a colour clock that is itself an E tick. T-B11 (machine-level) pins it.

The number 16 is a named constant, `AM_CIA_SDR_OUT_UNDERFLOWS` (16u), whose comment cites node0140's two figures and the inference.

**Tests** (`tests/host/test_games_b_cia_output.c`, a bare `am_cia_t` driven by `am_cia_e_tick`, plus one machine-level case):

| id | setup | expected |
|---|---|---|
| T-B1 | latch 3 (TALO 3, TAHI 0), CRA = $57; SDR = $00; tick and count TA underflows (ICR TA bit, read-and-clear) | ICR SP clear after 15 underflows, set at the 16th, not before. **Fails on base** (never set). |
| T-B2 | as T-B1; a second SDR at underflow 5 | SP at 16; reading ICR clears it; SP again at 32. A third SDR after 32 gives SP at 48. **Fails on base.** |
| T-B3 | CRA = $56 (SPMODE, not START); SDR; 100 E ticks | no SP. Then CRA = $57: SP 16 underflows later (CC-43). **Fails on base.** |
| T-B4 | one-shot (RUNMODE = 1), START; SDR | one underflow counted, the timer stops. Re-START and repeat 15 times: SP at the 16th restart (CC-43). **Fails on base.** |
| T-B5 | CRA = $57; SDR; 8 underflows; CRA = $17 (SPMODE 0) | `sdr_out_left == 0 && sdr_out_pending == 0`; no SP through 100 more underflows (CC-44). Regression guard on base. |
| T-B6 | CRA = $17; SDR; CRA = $57 | no SP through 100 underflows (CC-45). Regression guard on base. |
| T-B7 | ICR mask SP set ($88) | at the 16th underflow, IR set and `irq_line` 1; on the machine, CIA-A's /IRQ raises PORTS in INTREQ (ADR-0023 A1). **Fails on base.** |
| T-B8 | the R0419/R0420 keyboard suites | pass unmodified: the handshake pulse on SPMODE 0->1 and `sp_drive_low` are unchanged |
| T-B9 | `am_cia_reset` mid-transmission | both fields 0 |
| T-B10 | every test above, after each CIA call | `sdr_out_left != 0` implies `cra & SPMODE` (the invariant that replaced the tick's test) |
| T-B11 (machine-level: a composed machine, the CPU writing through the bus) | latch 0, so that Timer A underflows at every E tick; the CPU writes SDR | ESYNC places every CPU access to a CIA at an E anchor (`src/machine/am_bus.c:755-785`: the whole E wait elapses before the transfer, "that is what puts the caller's transfer AT THE ANCHOR"), so N5's ordering applies to **every** CPU write to SDR or CRA, not to a special case. That anchor's own underflow is not counted, and SP is raised at the 16th underflow after it (Gate 2 N5; attempt 2 N-3) |
| T-B12 | CRA = $57; SDR; run to the 16th underflow (SP raised); do **not** read ICR; then CRA = $17 (SPMODE 0); then read ICR | ICR bit 3 (SP) reads set: CC-44 abandons the transmission's counters, never an SP already raised. Kills B-M4 (attempt 2, C-6) |

**Mutants:**
- B-M1: 16 -> 15;
- B-M2: drop the pending reload;
- B-M3: drop CC-44's clear;
- (Gate 1's B-M4, "count with SPMODE ignored", is withdrawn. With the redundant test dropped it is no longer a mutation (Gate 2 finding 10). B-M4 is now: CC-44's clear also drops the SP already raised. It is killed by T-B12, not by T-B5, which turns SPMODE off before any SP (Gate 2 attempt 2, C-6).)

Each is killed by at least one of T-B1 to T-B12: B-M1 by T-B1, B-M2 by T-B2, B-M3 by T-B5, B-M4 by T-B12.

**Existing tests to amend:** none expected (no test writes SDR in output mode). Gate 3 lists any found.

---

## C. Chip RAM repeated through $1FFFFF (ADR-0016 A1, CC-46)

**State.** None.

**Rule, exactly** (`am_memory.c`, both trees):
- `k_window_table`'s first row (`:125`) becomes `{ 0x000000u, 0x1FFFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED }`. Its comment becomes "512 KB chip repeated through $1FFFFF (ADR-0016 A1, CC-46)", and the removed "$080000-$0FFFFF ... deliberately undecoded" comment lines (`:126-127`) are kept as an annotation.
- In `resolve_cycle` (`:156-174`) the row's offset becomes `r.offset = masked - k_window_table[i].base; if (r.kind == AM_MEMORY_REGION_CHIP) r.offset &= (AM_MEMORY_CHIP_SIZE - 1u);`.
- `resolve_timed_cycle` is unchanged: the overlay tests `masked < 0x40000` before the table.

**Performance check (Gate 3, before the board build).** `resolve_cycle` is inlined into `am_memory_read16`/`write16` (SC2, Gate 0 t3 section 5). The table form adds one masking AND on the CHIP row; Gate 0's form added a range test before the loop. Gate 3 builds both on the host, measures R0563's C-10 benchmark (`docs/gate3` precedent) on *Workbench 1.3*, and keeps the table form unless it costs more than Gate 0's form beyond the run-to-run spread. The choice and the figures are recorded.

**Tests** (`tests/host/test_games_c_chip_repeat.c`; the memory-map harness of `tests/machine/test_memory_map.c` by inclusion, with a synthetic ROM image, never the real ROM):

| id | case | expected |
|---|---|---|
| T-C1 | write16 $1234 at $080000 | read16 $000000 = $1234. Also $ABCD at $0F0000 reads at $070000; $5A5A at $100000 reads at $000000; $C3C3 at $1FFFFE reads at $07FFFE; a long at $17FFFE splits across $07FFFE/$000000 (each 16-bit cycle resolves alone, U1). **Fails on base.** |
| T-C2 | timed read at $0F0000 and at $070000 on the same CCK phase with bitplane DMA claiming the slots | equal grant CCKs (ARBITRATED). **Fails on base** (UNCONDITIONED). |
| T-C3 | OVL asserted | $000000 reads the ROM image's word 0; $080000 reads `chip[0]` (CC-46). **Fails on base.** |
| T-C4 | storage write16 at $0F0000 | `am_memory_read16` at $070000 sees it, and the storage read at $0F0000 equals the CPU's read (A1.2 item 2). **Fails on base.** |
| T-C5 | $200000 and $C80000 | still DEVICE and UNMAPPED ($0000; writes ignored). Regression guard. |

**Mutants:**
- C-M1: limit $0FFFFF (T-C1's $100000 case);
- C-M2: no offset mask (T-C1);
- C-M3: class UNCONDITIONED (T-C2);
- C-M4: overlay repeated (T-C3).

**Existing tests to amend where they live:**
- `tests/machine/test_memory_map.c:96-98` ($080000 and $1FFFFE read $0000) become the repeat;
- `:387` (a storage write at $080000, now chip RAM).

Gate 3 greps the suite for the other addresses (`test_machine_timed_bus.c`, `test_cpu_reset.c`, `test_cpu_instruction_cycle.c`, `test_blitter_line_kickstart.c`; R0450's, R0462's and R0556's host tests use these constants) and lists every assertion that depended on UNMAPPED.

---

## D. Hires DDFSTOP at $D8 (ADR-0026 A3)

**State.** None.

**Rule, exactly** (`bpl_ddf_window`, Ref `:4188-4245`, new `:4212-4269`):
- keep `uint16_t clamped_stop = stop;` after the clamp (`:4200-4202`), before CC-15's return;
- the extra-unit test (Ref `:4239`, new `:4263`) becomes:
  ```
  if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {
      last = (uint16_t)(stop + w.unit);
  }
  ```
  For a clamped stop of $D8 the A1 rounding never moves `stop` ($D8 is on the grid or the rounding would pass $D8), so `stop == clamped_stop == $D8` there and `last` = $DC.

  > **[Annotated by D-A3.1 (A3.2), the addendum to ADR-0026 Amendment A3 (R0565), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); 2026-11-22.]** *In the new machine this test is written `if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {`, the same function (0 of 2,097,152 inputs differ, `tests/host/check_d_addendum_equiv.sh`), because with the text above the board compiler lays out the per-colour-clock function differently and Spooky Town's t = 10 failed rule L (inferred cause; `docs/gate4/t10_investigation.md`). The Frozen Reference keeps the text above (`docs/adr/0026-bitplane-dma.md`, D-A3.1).*

**Tests** (`tests/host/test_games_d_hires_d8.c`; the group-5 harness of `tests/machine/test_bitplane_dma.c` by inclusion). The hires word count, and the last claimed cell, from `bpl_ddf_window` through `am_ep_bpl_class`:

| DDFSTRT/DDFSTOP | words | last cell | kind |
|---|---|---|---|
| $30/$D8 | **44** | $DF | **fails on base** (43, $DB) |
| $18/$D8 | **50** | $DF | **fails on base** (49) |
| $1C/$D8 | **49** | $DF | **fails on base** (48) |
| $3C/$D8 | **41** | $DF | **fails on base** (40) |
| $30/$FF | **44** | $DF | **fails on base** |
| $38/$D4 | 41 | $DB | guard; Gate 0's patch gives 42 |
| $30/$D4 | 43 | $DB | guard; Gate 0's patch gives 44 |
| $18/$D4 | 49 | $DB | guard; Gate 0's patch gives 50 |
| $3C/$D4 | 40 | $D7 | guard |
| $3C/$D0 | 40 | $D7 | guard; A1 |

Lores guards: $18/$D8 = 25, $38/$D0 = 20.

- **T-D-SWEEP:** the full raw range 0..255 x 0..255 in both modes, against the base's rule (the R0465 `rule_equivalence_full_range.py` shape, or `specs/tools/ddf_sweep.py.txt` ported into C). Expected:
  - **exactly 8,800 hires pairs differ**, each by +1 word, each with a masked-clamped stop of $D8;
  - every result at a clamped stop of $D8 equals `(stop - start)/4 + 2`;
  - **0 lores pairs** differ.
- **T-D-LINE:** a machine run of one line at $30/$D8 hires, four planes. Exactly 44 words per plane are fetched, the CPU is denied at $DC-$DF and not at $00-$17, and the line ends at $E2 as before.

**Mutants:**
- D-M1: Gate 0's "always" (killed by $38/$D4);
- D-M2: the base (killed by $30/$D8);
- D-M3: `clamped_stop >= $D4` (killed by $38/$D4).

**Existing tests to amend where they live** (completed by Gate 2 condition 3):
- `tests/machine/test_bitplane_dma.c:1017` (`{ 1, 0x0018u, 0x00D8u, 49u, "hires $18/$D8 = 49 (the +1 unit at $DC, SUPPRESSED ..." }`) becomes 50;
- `:1556` (`last == 0x00DBu && ... 49u * 4u`) becomes $DF and 50 x 4;
- the test's own oracle `ddf_units` (`:304-324`) and `ddf_end`: the extra-unit test gains `|| clamped_stop == 0x00D8u` (the oracle keeps the clamped stop as the engine does);
- `:1308` (`last == (mode ? 0x00DBu : 0x00DFu)` on the extreme $0000/$FFFF windows) becomes $DF in both modes;
- `:1642-1652` (the "$D8 GUARD" on hires $3C/$D8: 40 words, `last == 0x00DBu`, oracle end $DC, "never $E0") becomes 41 words, last $DF, end $E0. The rounding guard itself is still asserted.

**Comments and constants annotated** (both trees; no value changes):
- `bpl_ddf_window`'s fact 4 and A1 block;
- the denial-loop bound (Ref `:4073` / new `:4097`) and the line-wrap backstop's "$DB in hires" (Ref `:4331` / new `:4354`);
- "to at most 49" (Ref `:4452` / new `:4475`);
- the landing cap's "at most (220 - 24)/4 = 49 landings" (`am_chipset.h` Ref `:2888` / new `:2901`);
- `include/aminds/am_denise.h:21` ("49 in a hires line"): **`AM_DEN_LAND_CAP` 64 still covers 50**.

ADR-0026's own texts (D2 `:167-169`, A1.3.2, A1.3.3, A1.4, A1.7, A1.8) are annotated as `docs/gate1/adr_0026_a3.md` A3.5 lists.

Gate 3 runs `test_sprite_dma.c` and `test_denise_playfield.c` (both name $D8) and lists any further dependency.

---

## E. The Address Error's stacked PC (ADR-0011 A1, CC-47; E-1 his)

**State.** `am_cpu_t` (`include/aminds/am_cpu.h`, both trees; identical struct) gains, after `reset_line` (`:19367`):

```
/* The opcode word of the instruction being executed (ADR-0011 A1, R0565). Written by am_cpu_execute_instruction
 * immediately before dispatch, read only by am_cpu_raise_address_error's ae_consumed_bytes. 0 after init and reset. */
uint16_t cur_opcode;
```

(ADR-0087's `trace_pending` follows it; section F.)

**Changes (`am_cpu.c`, both trees).**
1. `am_cpu_execute_instruction`: `cpu->cur_opcode = opcode;` immediately before `status = entry->handler(cpu, memory, opcode);` (`:56012`). The row-less fallback (`:56008`) also stores it before raising vector 4, so the field always names the opcode being executed.
2. `am_cpu_raise_address_error` (`:1924`), the PC push (`:1957`):
   ```
   pushed_pc = (is_instruction != 0u) ? cpu->pc : cpu->pc + ae_consumed_bytes(cpu->cur_opcode, is_write);
   status = am_memory_write32(memory, new_ssp + 10u, pushed_pc);
   ```
3. `ae_consumed_bytes(uint16_t op, uint8_t is_write)`: new, static, beside the primitive. It returns 2 + the extension bytes consumed before the faulting access, built on the existing `ea_extension_bytes(mode, reg, size)` (`:12012`). Let `ea(op)` = `ea_extension_bytes((op >> 3) & 7, op & 7, size)`.

   **The case table, in this order:**

   | opcode class | returns |
   |---|---|
   | MOVE/MOVEA (`op >> 12` in {1, 2, 3}) | `2 + src`, if `is_write == 0`; `2 + src + dst`, if `is_write`. Here src = `ea_extension_bytes(op>>3&7, op&7, nb)` and dst = `ea_extension_bytes(op>>6&7, op>>9&7, nb)`, where **nb is the size in BYTES**, converted from MOVE's size code: 1 -> 1, 3 -> 2, 2 -> 4 (Gate 2 finding 5; `ea_extension_bytes` tests `size == 4u` for a long immediate) |
   | `0000 1000 xx eeeeee` (static bit ops) | `2 + 2 + ea(op)` |
   | `0000 ddd1 xx 001 aaa` (MOVEP) | `2 + 2` |
   | `0000 ddd1 xx eeeeee` (dynamic bit ops) | `2 + ea(op)` |
   | ORI/ANDI/EORI to CCR and to SR (`$003C`, `$007C`, `$023C`, `$027C`, `$0A3C`, `$0A7C`) | `4` (opcode + one immediate word; no memory access, so never reached at a fault; listed so the table is complete, Gate 2 finding 5) |
   | `0000 xxx0 ss eeeeee` (ORI/ANDI/SUBI/ADDI/EORI/CMPI, every other) | `2 + (ss == 10 ? 4 : 2) + ea(op)` |
   | `0100 1x00 1s eeeeee` with mode >= 2 (MOVEM) | `2 + 2 + ea(op)` |
   | `0100 1110 0101 0rrr` (LINK) | `2 + 2` |
   | `0100 1110 0111 0010` (STOP) | `2 + 2` |
   | `0100 1110 01xx xxxx`, every other (TRAP, UNLK, MOVE USP, RESET, NOP, RTE, RTS, TRAPV, RTR) | `2` |
   | `0110 cccc dddddddd` (Bcc/BSR) | `dddddddd == 0 ? 4 : 2` |
   | `0101 cccc 11 001 rrr` (DBcc) | `4` |
   | line E: `1110 xxxx ss xxxxxx` with `ss != 11` (register shifts and rotates: bits 5-3 are a count/register and a type, **not** an addressing mode) | `2` (Gate 2 finding 5: read as an `<ea>`, ROR.W D1,D0 would decode as abs.W) |
   | line E memory form `1110 0xx0 11 eeeeee` / `1110 0xx1 11 eeeeee` | `2 + ea(op)` |
   | every other opcode with an `<ea>` in bits 5-0 (lines 4, 5, 8, 9, B, C, D memory forms, including CHK, DIVx, MULx, LEA, PEA, JMP, JSR, TAS, Scc) | `2 + ea(op)`, the size from the instruction's size field where the `<ea>` may be immediate (only sizes 2 and 4 differ, and only for #imm, which makes no access) |
   | register-only forms (`<ea>` mode 0 or 1, or a register-pair form: ADDX/SUBX/ABCD/SBCD/CMPM/EXG) | `2` |

   Gate 3 writes it as a switch on `op >> 12` with these rows. T-E-LEN (below) proves it against the handlers, and T-E-PREMISE against the fault itself. The rows that can never be reached at a data fault (register-only forms, the CCR/SR immediates, register shifts) are kept so the function has no undefined input, but they are not part of T-E-LEN's claim.
4. The comments of the primitive and of the eight wrappers (`:2234-2265`) are annotated; the `:1950` frame comment names A1.
5. **E-1 is (a)**, his answer *"a: solo questa istruzione (Recommended)"*: no second table. WinUAE's adjustments are row R-AE-PREFETCH, whose scope is MOVE writes, ADDX/SUBX/CMPM in .W/.L and MOVE from SR (Gate 2 N1: SBCD and ABCD are byte-only and never raise a data Address Error).

**Tests** (`tests/host/test_games_e_ae_pc.c`, the CPU bench of `tests/machine/test_cpu_address_error.c` by inclusion). X = $001000, SSP = $004000, vector 3 at $0C = $00002000. After the fault: SSP = $003FF2; the frame is, at $3FF2, SSW, access address, IR $0000, SR, and PC at $3FFC. The table gives the **stacked PC** (all fail on base except T-E14, which pins the unchanged instruction-fetch case. T-E15 changes too: on the base it stacks $001000, and under A1 $001004 (Gate 2 attempt 2, N-1)):

| id | instruction at X (bytes) | setup | stacked PC |
|---|---|---|---|
| T-E1 | `TST.L $0001.W` ($4AB8 $0001) | - | **$001004**; SSW $0015; address $00000001 |
| T-E2 | `TST.W $00001001.L` ($4A79 $0000 $1001) | - | $001006 |
| T-E3 | `TST.W (A0)` ($4A50) | A0 = $1001 | $001002 |
| T-E4 | `TST.W (d16,A0)` ($4A68 $0000) | A0 = $1001 | $001004 (Moira's dissent: $001002) |
| T-E5 | `TST.W (d8,A0,D0.W)` ($4A70 $0000) | A0 = $1001, D0 = 0 | $001004 |
| T-E6 | `CMP.W (d16,PC),D0` ($B07A $0001) | - | $001004 (FC 6, SSW $0016). [Gate 1 had `TST.W (d16,PC)`, which a 68000 does not have: PRM p.4-193, *"PC relative addressing modes do not apply to MC68000"*. The model raises vector 4 for $4A7A. Gate 2 finding 6.] |
| T-E7 | `MOVE.L $00001001.L,(d16,A1)` ($2379 $0000 $1001 $0010) | source fault | $001006 |
| T-E8 | `MOVE.L D0,(d16,A1)` ($2340 $0000) | A1 = $1001 | $001004 |
| T-E9 | `MOVE.L $00002000.L,$00001001.L` ($23F9 $0000 $2000 $0000 $1001) | dest fault | **$00100A** (the 10-byte case) |
| T-E10 | `MOVEM.L (d16,A0),D0-D7` ($4CE8 $00FF $0000) | A0 = $1001 | $001006 |
| T-E11 | `JSR (A0)` ($4E90) | **user mode** (SR = $0000), USP odd ($4001), SSP even ($4000), A0 = $2000 | $001002, frame at $3FF2 on the SSP; SSW $0001 (FC 1 user data, R/W = 0: the push is a write); `RTS` ($4E75) with USP odd gives $001002, SSW $0011 (a read) |
| T-E12 | `PEA (d16,A0)` ($4868 $0000) | user mode, USP odd, SSP even | $001004; `LINK A6,#-4` ($4E56 $FFFC) gives $001004; `BSR.W` ($6100 $0010) gives $001004 |
| | [Gate 1 had an odd SSP in supervisor mode. The Address Error frame would then itself be pushed to an odd SSP: that is the double fault, R-AE-DOUBLE, and it contradicts "SSP = $003FF2". Gate 2 finding 6.] | | |
| T-E13 | `CMPM.W (A0)+,(A1)+` ($B348) | A1 odd | $001002; `ADDX.W -(A0),-(A1)` ($D348) with A0 odd gives $001002 (WinUAE's extra adjustment for these is E-1's) |
| T-E14 | `JMP $1001.W` ($4EF8 $1001), then the next execution | instruction-fetch fault | $001001 (today's value, unchanged and out of scope: a disclosed divergence from UM 6.3.9.1's "in the vicinity of the current instruction", row R-AE-FETCHPC; Gate 2 finding 1) |
| T-E15 | direct bench call of `am_cpu_raise_address_error` after `am_cpu_init` (`cur_opcode` 0 = ORI.B #imm,D0) with pc $1000 | data | $001004 (base: $001000; **fails on base**) |
| T-E16 | `ADDI.L #1,(A0)` ($0690 $0000 $0001) | A0 = $1001 | **$001006** (the immediates row's long case, `ss == 10 ? 4 : 2`; E-M3's killer, attempt 2 C-4) |

In every case IR = $0000, and the SSW and address are as today. The data wrappers' fault address rules (R0382's low-word-first +2) are unchanged and pinned in T-E9's companion `MOVE.L D0,-(A1)` (A1 = $1003: address $1001, PC $001002).

**T-E-LEN, the decoder's exhaustiveness** (host, not a unit test of one case). For every opcode 0..$FFFF that the dispatch index decodes (`g_dispatch_index[op] != 0`) **and that can raise a data Address Error**, with the instruction placed at X. "Can raise one" means it has a word or long memory operand, or an implicit stack access; excluded are register-only forms, byte-only forms (the static and dynamic bit operations on memory, Scc, TAS, NBCD, ABCD/SBCD, the .B sizes), **MOVEP (its accesses are bytes)**, the CCR/SR immediates and the register shifts. The classifier is written from the opcode tables, and its counts per class are recorded (Gate 2 finding 5).
- the registers are set so every operand is even and in chip RAM, and the extension words are chosen (displacements 0, absolute addresses $2000, branch displacements so that the branch is not taken where it has a condition);
- the instruction is executed once on the bench.

Then:
- **for every non-flow-control opcode,** `ae_consumed_bytes(op, 1)` equals `cpu.pc - X` after the execution;
- **for MOVE/MOVEA,** `ae_consumed_bytes(op, 0)` equals 2 + the source operand's `ea_extension_bytes`;
- **flow-control opcodes** (Bcc, BSR, DBcc, JMP, JSR, RTS, RTE, RTR, TRAP, TRAPV, CHK, STOP, illegal, line A/F) are checked against the explicit lengths of the table above.

Expected: 0 mismatches. The count of opcodes checked in each class is recorded.

**T-E-PREMISE, the dynamic premise test** (Gate 2 finding 5; corrected by attempt 2, C-5). For every opcode of T-E-LEN's set, the instruction is executed with its accessed memory operand at an odd address, or with the stack pointer odd, in user mode with an even SSP, for the implicit stack forms.
- **Forms whose `<ea>` is computed and not accessed** (LEA, JMP, and the `<ea>` of PEA and JSR) get no odd-`<ea>` case. PEA's and JSR's stack push gets the odd-USP case.
- **MOVE/MOVEA get two cases each**, an odd source and, for MOVE, an odd destination.

The test asserts:
- that an Address Error is raised;
- that the stacked PC equals X + `ae_consumed_bytes(op, is_write)`, with **`is_write = ((SSW & $0010) == 0)`**: the SSW's R/W bit is 1 for a read (`am_cpu.c:1949`), the inverse of the function's argument;
- that the SSW and the access address are as today. **The oracle for "as today"** is the same case run on the base tree (`main` before R0565), recorded by the test's generator and compared field by field, all but the frame's PC. This proves `cpu->pc` was still X at the fault, for every opcode, which the regex scan cannot. Expected: 0 mismatches.

**The structural premise** (A1.2 item 5) becomes `tests/host/check_ae_pc_premise.sh`: `specs/tools/ae_pc_scan.py.txt` on both trees, one known false positive (`resolve_scc`) and no other.

**Mutants:**
- E-M1: push `cpu->pc` (the base);
- E-M2: MOVE source = 2 + src + dst;
- E-M3: the immediates row's `(ss == 10 ? 4 : 2)` replaced by `2`. It is killed by T-E16 ($001004 instead of $001006) and by T-E-LEN's long immediates. Gate 1's E-M3 (the static-bit-op row without its 2) is withdrawn as equivalent (Gate 2 attempt 2, C-4). Static bit operations on memory are byte-only and on Dn register-only, so that row, like the MOVEP and dynamic-bit-op rows, is never reached at a data fault;
- E-M4: `cur_opcode` stored after dispatch.

**Existing tests to amend where they live.** Gate 3 runs the CPU suites and lists every assertion of the pushed PC (+0). Candidates by grep: `tests/machine/test_cpu_address_error.c`, `test_cpu_address_error_sp_relative.c`, `test_cpu_move_matrix.c` (its AE frames), `test_cpu_timing_exposure.c`, `test_cpu_dispatch_index.c` (`cur_opcode` in any whole-struct comparison). The R0367 corpus harness excludes the PC (`CORRECTNESS_CAMPAIGN_STATE.md:460-463`) and must report unchanged figures. If the corpus is fetched (`tools/fetch_vectors.sh`), its stacked-PC agreement with A1 is reported per family, as information.

---

## F. The trace exception (ADR-0087, CC-48)

**State.** `am_cpu_t`, after `cur_opcode`:

```
/* 1 when the instruction now executing began with SR.T set and has not been dropped (ADR-0087 D1-D3, D8);
 * the next machine step takes the trace. Writers: am_cpu_execute_instruction, am_cpu_raise_exception (4, 8, 10, 11),
 * am_cpu_raise_address_error, am_cpu_take_trace, am_cpu_init/reset. The machine loop only reads it. */
uint8_t trace_pending;
```

**Changes (both trees).**
1. `am_cpu_execute_instruction` (`am_cpu.c:55882`), beside `cpu->reset_line = 0;` (`:55912`):
   `cpu->trace_pending = (uint8_t)((cpu->sr & AM_CPU_SR_TRACE) != 0u);`
   It runs before the odd-PC check (`:55914`), so an odd-PC fault drops it through the primitive.
   **On any non-`AM_OK` return** of `am_cpu_execute_instruction`, `trace_pending` is cleared before returning (Gate 2 finding 7). A failed execution is retried as the same work (ADR-0015 D6, "the same work is attempted again"). If the flag survived, the next step's trace clause would take a trace instead of retrying. The retry samples T again at its own top. This is the untouched-on-failure contract applied to the one field written ahead of dispatch. T-F13 pins it.
2. At the epilogue (`:56041`), after the existing fetch-ahead test: `if (status == AM_OK && (cpu->pc & 1u) != 0u) cpu->trace_pending = 0u;` (CC-48 (1)). It is written next to the existing `(cpu->pc & 1u) == 0u` so the compiler shares the test.
3. `am_cpu_raise_exception` (`:1874`): on success, `if (vector_number == 4u || vector_number == 8u || vector_number == 10u || vector_number == 11u) cpu->trace_pending = 0u;` (D2).
4. `am_cpu_raise_address_error` (`:1924`): on success, `cpu->trace_pending = 0u;` (D2).
5. `timing_exception_entry_cell` (`:1758`): add `if (vector_number == 9u) { n = 34; r = 4; w = 3; return 1; } /* Trace, Table 8-14 */`. The comment's "9 (Trace): no code generates it yet" (`:1731`) is annotated.
6. New public primitive, `am_status_t am_cpu_take_trace(am_cpu_t *cpu, am_memory_t *memory)` (declared in `am_cpu.h`):
   - it rejects NULL and uninitialized, and an absent pending trace (`AM_ERROR_INVALID_ARGUMENT`);
   - then `status = am_cpu_raise_exception(cpu, memory, 9u)`;
   - **only on success** it sets `trace_pending = 0` and `stopped = 0`;
   - on failure it leaves both untouched, the untouched-on-failure contract, so the next step retries the trace entry. ADR-0087 D4's bullets are re-ordered to say the same (Gate 2 finding 7).

   `raise_exception` publishes the Trace cell (rule 5) and clears T (`:1912`).
7. `am_cpu_init` (memset) and `am_cpu_reset` (`:1827`): `trace_pending = 0` (reset's explicit field list).
8. **The trace clause, placed exactly** (Gate 2 finding 8). In the Reference it goes in `am_machine_step` (`reference/src/machine/am_machine.c:219`). In the new machine it goes in the **static `machine_step`** (`src/machine/am_machine.c:408`), the step proper, not in the public wrapper `am_machine_step` (`:336`) with its cores glue. In both it goes **immediately after clause (1)'s `machine->bus.cpu_word_cycles = 0u;`** (Ref `:251`, new `:440`), so the trace step does not charge the previous step's word cycles to its boundary, and before the boundary poll's level computation (Ref `:356`, new `:558`). The comment *"THE OBLIGATION TO REVISIT IS NAMED HERE ... whoever adds a second boundary-pending source (trace, or an external reset) must implement Table 6-3's ordering at this point"* (Ref `:274-280`, new `:463-469`) is annotated as discharged for trace by ADR-0087 D4. The external reset stays named.
   ```
   if (machine->cpu.trace_pending) {
       status = am_cpu_take_trace(&machine->cpu, &machine->memory);
       if (status != AM_OK) { settle_status = am_bus_settle(...); if (settle_status != AM_OK) return settle_status; return status; }
       status = am_bus_instruction_boundary(&machine->bus, machine->cpu.last_instruction_timing.n, &machine->memory);
       machine->bus.cpu_req_end = machine->timing.cck;   /* R0563 D-A2.2's step-end stamp */
       return status;
   }
   ```
   Every hook between clause (1) and the poll that the interrupt clause (ii) passes through, the trace clause passes through too. The wrapper's glue (presentation entry, cores checks) runs around `machine_step` unchanged. Gate 3 records the final line numbers.
9. The new machine: `trace_pending` and `cur_opcode` are hashed in the barrier's group 2, after `last_instruction_timing`.

**Tests** (`tests/host/test_games_f_trace.c`; a composed machine, `am_machine_step`, synthetic memory). Common setup:
- X = $001000, SSP = $004000, SR = $A000 (T, S, IPL 0);
- vector 9 at $024 = $002000, vector 32 at $080 = $003000, level-3 autovector at $06C = $005000, vector 5 at $014 = $006000, vector 6 at $018 = $006100, vector 7 at $01C = $006200;
- NOP at $2000, $3000, $6000, $6100 and $6200; **RTE ($4E73) at $5000** (the level-3 handler), so T-F6 can run on (Gate 2 finding 9: Gate 1's setup put a NOP at $5000 and its T-F6 an RTE there).

| id | program at X | steps | expected |
|---|---|---|---|
| T-F1 | `NOP` | 2 | step 1 executes, `trace_pending` 1. Step 2: PC $002000, SR $2000, SSP $003FFA, (SSP) = $A000, (SSP+2).L = $00001002; step 2's published cell 34/4/3 EXACT. **Fails on base** (PC $1004 after 2 steps). |
| T-F2 | SR = $2000; `MOVE #$A000,SR` ($46FC $A000); `NOP` | 3 | no trace after the MOVE; step 3 is the trace of the NOP (stacked PC $1006). **Fails on base.** |
| T-F3 | `ANDI #$7FFF,SR` ($027C $7FFF) | 2 | traced: stacked **SR $2000** (the SR after the instruction completes: UM 6.3.8 copies it at the trace's start, and `am_cpu_raise_exception` pushes the current SR), PC $1004; the handler runs with SR $2000. **Fails on base.** [Gate 1 had $A000, which cannot occur; attempt 2 C-3] |
| T-F4 | `TRAP #0` ($4E40) | 2 | step 1: the TRAP frame (SR $A000, PC $1002) at $3FFA; PC $3000. Step 2: the trace frame at $3FF4, SR $2000, PC $00003000; PC $2000. **Fails on base.** |
| T-F5 | an illegal opcode ($4AFC); separately `TST.L $0001.W` | 1, then 2 | the illegal or AE frame; `trace_pending` 0; step 2 executes the handler's NOP (no trace frame). Regression-shaped, **fails on a mutant**. |
| T-F6 | SR = **$A300** (T, S, interrupt mask 3); INTENA = $C020 and INTREQ = $8020 set beforehand (level 3 pending, masked); at X **`MOVE #$A000,SR`** ($46FC $A000), which lowers the mask with an SR write, not a register write, so CC-41 hides nothing (attempt 2, C-2) | 3 | step 1: the poll does not take level 3 (3 is not above mask 3); the MOVE executes, traced. **Step 2: the trace entry** (frame SR $A000, PC $1004; SR becomes $2000). **Step 3: the interrupt** (frame SR $2000, PC $00002000, above the trace frame; PC $5000). The RTE at $5000 returns into the trace handler at $2000. F-M1 (the clause after the poll) instead takes the interrupt at step 2. **Fails on base.** |
| T-F6b | INTENA = $C020 set beforehand, INTREQ clear; at X `MOVE.W #$8020,$DFF09C` ($33FC $8020 $00DF $F09C): the traced instruction raises the request by a register write | 3+ | a **guard for CC-41's composition (D5)**, not F-M1's killer. Under CC-41 the level is hidden from step 2's sample in the correct machine and in the mutant alike. Step 2 is the trace entry (frame SR $A000, PC $1008). The interrupt follows at the first poll whose sample CC-41 lets see it, computed from the recorded `cpu_req_cck`. The interrupt frame lands above the trace frame. **Fails on base.** |
| T-F7 | `STOP #$A000` ($4E72 $A000) | 2 | step 1: `stopped` 1, SR $A000. Step 2: `stopped` 0; frame SR $A000, PC $1004; PC $2000. **Fails on base** (stays stopped). |
| T-F8 | `JMP $1001.W` ($4EF8 $1001) | 2 | no trace frame; step 2 is the instruction-fetch Address Error with stacked PC $1001 (CC-48 (1), and E's T-E14). Regression guard against the base, **fails on a mutant without D8**. |
| T-F9 | SR = $2000; at X an `RTE` whose stacked SR is $A000 (prepared on the stack) | 2 | the instruction after the RTE is traced, the RTE is not. Then with SR $A000 at the RTE's start: the RTE is traced. **Fails on base.** |
| T-F10 | line A opcode ($A000) | 1 | line-A frame; no trace (D2). **Regression guard: passes on base** (attempt 2, N-2). |
| T-F11 | T-F6b's sequence (the request raised by the traced instruction), recording `bus.cpu_req_cck` | - | the first poll after the trace step samples at the trace entry's last bus cycle (equal to the value after step 2); `cpu_req_end` after step 2 = `timing.cck` after step 2 (D5) |
| T-F12 | `DIVU #0,D0` ($80FC $0000) | 2 | divide-by-zero frame (vector 5, handler $6000); then the trace frame stacking $00006000 and SR $2000 (D3). **Fails on base.** |
| T-F13 | a traced NOP whose execution is made to fail. **The failure is induced by clearing `memory.initialized`** before the step and restoring it after: `am_memory_prefetch_read16` then returns `AM_ERROR_NOT_INITIALIZED` (`src/machine/am_memory.c:1303-1311`), and `am_cpu_execute_instruction` returns it before dispatch (attempt 2, N-3) | 1, then the same step again with the memory restored | after the failure `trace_pending` is 0 and the CPU untouched; the retried step executes the NOP and sets `trace_pending`; the following step takes the trace (Gate 2 finding 7). **Fails on a mutant** that keeps the flag. |
| T-F14 | `CHK D1,D0` ($4181) with D0 = $FFFF (negative) | 2 | CHK frame (vector 6, handler $6100); then the trace frame stacking $00006100 (D3; Gate 2 finding 9). **Fails on base.** |
| T-F15 | `TRAPV` ($4E76) with V set (SR = $A002) | 2 | TRAPV frame (vector 7, handler $6200); then the trace frame stacking $00006200 (D3). **Fails on base.** |

**Mutants:**
- F-M1: the clause after the poll (killed by T-F6, the $A300 form; attempt 2 C-2);
- F-M2: vector 5/6/7/32 dropping the trace (T-F4, T-F12, T-F14, T-F15);
- F-M6: `trace_pending` kept on a failed execution (T-F13);
- F-M3: no D8 (T-F8);
- F-M4: T sampled after dispatch (T-F2, T-F3);
- F-M5: `stopped` not cleared (T-F7).

**Existing tests and the corpus.** Some CPU suites set T in SR as fixture data (e.g. `tests/machine/test_cpu_addi.c:183`, `test_cpu_addq.c:421`, `test_cpu_address_error.c:104`). They call `am_cpu_execute_instruction` directly, so they see only `trace_pending` change. Any whole-struct comparison that now differs is listed and amended where it lives. Suites that step a machine with T set are found by running verify; every new failure is classified (a test-intent fixture, or a rule now in force) and recorded. The R0367 corpus harness (CPU only) must report unchanged figures, plus the count of vectors with T set initially.

---

## G. VPOSW bit 15 and the field flop (ADR-0040 A1 / ADR-0025 A1; C-IL3, C-IL7)

**State.** None new.

**Changes (both trees).**
1. **`am_timing.c`, `am_timing_tick`** (`:150-199`):
   ```
   if (timing->hpos == current_line_length(timing)) {
       timing->hpos = 0u;
       timing->long_line ^= 1u;
       timing->vpos = (uint16_t)(timing->vpos + 1u);
       if (timing->vpos >= frame_line_count(timing)) {          /* C-IL7: at the line wrap, >= */
           timing->vpos = 0u;
           timing->frame += 1u;
           if (timing->lace) timing->lof = (uint8_t)(timing->lof ^ 1u);   /* C-IL2; C-IL3 re-decided: kept */
       }
   }
   ```
   The comments at `:150-164` (the invariant) and `:183-194` (the three conventions) are annotated. `frame_line_count`'s comment ("nothing writes any other value") stays true: the new setter stores 0 or 1.
2. **`am_timing.c/.h`**: `am_status_t am_timing_set_field_long(am_timing_t *timing, int is_long)`. It rejects NULL and uninitialized, stores `is_long != 0`, and advances nothing (beside `am_timing_set_interlace`, `:227`).
3. **`am_chipset.h`** (both trees): `AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE` added to the class enum (`:678-716`), with its comment (G1).
4. **`am_chipset.c`, `am_chipset_custom_decode`**: `case 0x002Au: select = AM_CHIPSET_CUSTOM_VPOSW; cls = AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE; break;`, with a new select name `AM_CHIPSET_CUSTOM_VPOSW` (beside DSKLEN's case, Ref `:2954`, new `:2979`). `am_chipset_custom_write` never receives it (the memory routes the class), and a defensive `default` keeps that true. Gate 3 checks the Copper's path: `cop_move_allowed` refuses $02A before the decode (`:4614` / `:4620`), and the test T-G9 pins it.
5. **`am_memory.c`, `custom_reg_for_cycle`** (Ref `:354-409`): `case AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE: if (!is_write || memory->bus == NULL || memory->timing == NULL) return 0; break;`.
6. **`am_memory.c`, `path_word_write`** (Ref `:784`, new `:805`): inside the claimed branch, before the offset dispatch, `if (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE) { (void)am_bus_field_flop_write(memory->bus, (int)((value >> 15) & 1u)); return; }`. The status is discarded on the structural argument the function already states. `timed_byte_write` is unchanged: its claimed-register branch ignores every class but STROBE (CC-7).
7. **`am_bus.c/.h`**: `am_status_t am_bus_field_flop_write(am_bus_t *bus, int is_long)` calls `am_timing_set_field_long(bus->timing, is_long)`. It rejects NULL and uninitialized as every bus entry does.
8. **`include/aminds/am_memory.h:413-416`** (both trees): the "VPOSW ... DELIBERATELY NOT CLAIMED" sentence is annotated, since bit 15 is claimed.
9. The HAL: no code (`specs/pacing_313.md` section 7), annotations only, at Gate 3:
   - `src/hal/rpi4/main.c:1694-1717`, `:2784`, `:1164-1167`;
   - `include/aminds/am_pointing_model.h:79-84`;
   - `am_audio_rs_window.h:50-52`;
   - `tools/refexport/refexport.c:37`.

**Tests** (`tests/host/test_games_g_vposw.c`; a composed machine for the write path, a bare clock for the tick):

| id | case | expected |
|---|---|---|
| T-G1 | PAL, LACE 0, LOF 0; at line 255 of field N the CPU writes VPOSW $8000 | VPOSR read on the next instruction has bit 15 = 1; field N wraps after line 312 (313 lines, 71,051 CCK); `am_timing_lines_per_frame` reads 313 after the write. **Fails on base.** |
| T-G2 | continue 10 fields, LACE 0 | each 313 lines. **Fails on base** (312). |
| T-G3 | LOF 1; VPOSW $0000 at line 100 | that field has 312 lines. **Fails on base** (LOF unwritable; LOF is 1 only under LACE). |
| T-G4 | LOF 1; VPOSW $0000 at line 312, hpos 100 | line 312 completes; the field wraps at its end (313 lines); the next field 312; the clock never shows `vpos` 313 (C-IL7). Under the scratch's `==` this case runs away: the mutant. |
| T-G5 | LOF 1 written (Kickstart's state); LACE set before the next wrap | that wrap toggles 1 -> 0: the first interlaced field is **SHORT** (312), then 313, alternating; VPOSR bit 15 reads 0, 1, 0 ...; with LOF 0 (no VPOSW write) the first is long, as today (Gate 2 finding 11: G2's consequence for C-IL2's phase). **Fails on base** for the LOF-1 half. |
| T-G6 | LOF 1; a RESET instruction | LOF 1 after it, and the following fields 313 (C-IL3). **Fails on base.** |
| T-G7 | `am_timing_reset` | LOF 0. Guard. |
| T-G8 | byte write $80 to $DFF02A | LOF unchanged (CC-7). Guard. |
| T-G9 | a Copper MOVE to $02A | refused; the Copper halts (CC-18'); LOF unchanged. Guard. |
| T-G10 | VPOSW $8001 at line 50 | `vpos` unchanged (V8 not written); VHPOSW $FFFF moves nothing. Guard. |
| T-G11 | memory without a bus | VPOSW is the placeholder (ignored). Guard. |
| T-G12 | the old and new field tests (`==` every CCK vs `>=` at the line wrap) over every existing interlace suite's sequence, 10,000 fields each | identical clocks (equivalence without a mid-field write) |

**Mutants:**
- G-M1: the wrap forces 0 (T-G2);
- G-M2: `==` kept (T-G4);
- G-M3: VPOSW applied at the next wrap (T-G1's same-field 313);
- G-M4: the byte path claims it (T-G8).

**Existing tests to amend where they live:**
- `tests/machine/test_agnus_skeleton.c:949-983` (VPOSW unclaimed): for bit 15;
- `tests/machine/test_interlace_timing.c`, group 7 (`:1058-1103`, C-IL3's "forced to 0" arm, its `:686` and `:1368` messages);
- every test that counts a field's lines across a non-interlaced wrap after a long field (C-IL3's old consequence).

The timing suites that drive a bare clock never write VPOSW and keep 312.

---

## H. The goldens (see `specs/goldens_plan.md`)

---

## I. The Reference patch (see `specs/reference_correction_plan.md`)

---

## J. The new machine's own obligations

1. **The size pins.** `sizeof(am_cpu_t)` grows by `cur_opcode` and `trace_pending` (`am_cpu_t` ends after `int reset_line`, so the growth may be 0 or 4 bytes by padding). `sizeof(am_cia_t)` grows by 2 (twice, inside `am_chipset_t`).
   - Gate 3 measures `am_cpu_t`, `am_cia_t`, `am_chipset_t`, `am_bus_t` and `am_machine_t` (OFF and CORES) and updates `src/hal/rpi4/main.c:252-255` and `tests/machine/test_disk_drive.c:1411-1434`, each annotated "R0565 (...): was ...", as R0563 did.
   - The `_Static_assert` that `aud_lazy_left` ends `am_chipset_t` (`src/machine/am_chipset.c:6000`) must still hold: the CIAs are earlier members.
2. **`am_chipset_state_equal`** (`src/machine/am_machine.c:1654`) covers the CIA fields by its `memcmp` ranges, and needs no change. Gate 3 confirms with T-B9's machine variant (two machines differing only in `sdr_out_left` compare unequal).
3. **The barrier hash** gains `sdr_out_left` and `sdr_out_pending` (`hash_cia`), and `cur_opcode` and `trace_pending` (group 2). The barrier pins are regenerated **only after** the Oracle at epsilon = 0 passes (R0563 G2 C-5).
4. **`check_cck_structure.sh --verify`** (D-A3.8, R0563) is expected to read **DIFFERS**: SC1 by D (`bpl_ddf_window` is inlined into `enter_one_cck`), and possibly by G's tick rewrite; SC2 by C and G (`am_memory_read16`/`write16`). So the sitting's Spooky Town rule-L row is mandatory (M, row 1). Gate 3 records the script's output for the board image.
5. **R-FLIP-SCAN** (ADR-0078): no FP/SIMD is introduced; `check_smp_flip.sh` passes.
6. **`check_bus_discipline.sh`** passes. Memory -> bus (`am_bus_field_flop_write`) is the R0467 shape. If a check lists the bus entries memory may call, the new one is added deliberately, with a comment.
7. **Twin texts.** A new `tests/host/check_r0565_twins.sh` extracts the seven rules' code from both trees and requires them equal, statement for statement:
   - the DSKLEN line;
   - the CIA output block;
   - the window row and offset mask;
   - `bpl_ddf_window`'s clause;
   - `ae_consumed_bytes`;
   - the trace clause and primitive;
   - the tick's wrap.

   This is R0563's `check_ipl_text.sh` shape.

   > **[Annotated by D-A3.1 (A3.2), the addendum to ADR-0026 Amendment A3 (R0565), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); 2026-11-22.]** *For D, statement for statement but for ONE declared, exact substitution (D-A3.1 (A3.2)): the Reference's condition line becomes, in the new machine, the reason comment and the equivalent condition; `check_r0565_twins.sh` requires each text exactly once and the functions otherwise equal character for character.*

8. **The cores schedule** (Denise on core 1, the flip on core 2): the Oracle at epsilon = 0 with `AM_CORES` on the five titles (R0563 precedent).

## K. The Oracle at epsilon = 0, and the games

- **The acceptance set** (§17.8): *Workbench 1.3*, *Capricorn One*, *State of the Art*. The new machine against the corrected Reference, serial and cores, frames, audio and F lines all EQUAL. Also *Spooky Town* and *Eon*, as R0563 ran them.
- **The games** (host, the corrected machine against the corrected Reference, Oracle PASS, and each reaching gameplay, described in words). These are Gate 0's nine runs (`docs/gate0/evidence/games_all.txt`) repeated on the real patch, with Gate 0's input scripts:
  - *Pang*; *Double Dragon* with keys; *Shinobi* with keys; *Toki*; *Lionheart* (trainer text read); *Last Ninja 3* (disk 2); *Arkanoid* (no SPACE);
  - the regression pair, *Xenon* and *Turrican*.
- **Gate 0's regression list, which it did not run under "all"** (`t3` section 6): *Bomb Jack*, *Bubble Bobble*, *Altered Beast*, *Giana Sisters*, *Samurai*, *Double Dragon* (joystick), and *Fire and Ice* (plays on main; after about four minutes of loading). Each must reach the point it reached on main, with the Oracle PASS.

## L. Performance (host first; the board decides, M row 1)

- R0563 C-10's host benchmark: median of runs, the instrument's spread stated, on *Workbench 1.3* and *Spooky Town*, base `main` against R0565.
- Host stop threshold: a slowdown above **+3 %** on either title stops Gate 3 for a look before any board image is built (R0563's precedent threshold). It is recorded either way.
- Predicted, not measured, from the hot-path additions:
  - one byte store and one SR test per instruction (F), one 16-bit store per instruction (E);
  - one test per machine step (F);
  - one AND per CHIP access (C);
  - the tick's wrap test moved under the line wrap, which removes a per-CCK compare (G);
  - one extra clause in `bpl_ddf_window`, computed once per line or per register write, by how `am_ep_bpl_class` caches (D).

## M. The board (outline only; Bare-Metal Target Validation is Francesco's alone)

His Q9 a gives three rows. Kernels and sha256 are written at Gate 4, and the images are built at Gate 4 in `/home/francesco/aminds-target-images/`, one folder per kernel.

| kernel | log name | result to check |
|---|---|---|
| `kernel8-r0565-f-spooky.img` (the F image, *Spooky Town* in the drive) | `r0565_f_spooky.log` | rule L: `lead_min_us >= -5000` in every window (`rule_l_reader.py`); `throttled` 0; `ratio` 100; picture and sound as usual, no crackle. Mandatory by D-A3.8 (J item 4). Pacing does not move rule L's margin (`specs/pacing_313.md` section 2), so a failure points at the corrections' code shape. |
| `kernel8-r0565-shipped.img` (*Workbench 1.3*) | `r0565_wb13.log` | board Oracle PASS (`board_compare` against the host run of the same machine); after t = 5 s the status line's `aw: fields=` reads 249 or 250 (313-line fields, not 250/251); `ratio` 100; the flip block's `frep` about one per 12.6 s beyond its usual count (recorded, not judged); picture stable, sound continuous |
| `kernel8-r0565-shipped.img` (*Shinobi* in the drive) | `r0565_shinobi.log` | with the real keyboard: any key after the title, and the game does not freeze (B, through the RP2040). With the real joystick (port 2): fire at the title, "MISSION ONE", the ninja moves left and right, the timer counts down (E, G; R-DM-JOY). |

Note (`docs/gate1/ratifica.md`, NOTE): under G every title's output changes, so the standing skip rule ("skip titles whose PC output equals a board-passed version") alone would not skip *State of the Art* and *Capricorn One*; R0563 kept their rows for that reason (its Gate 3 (5), `7ce57431`). His Q9 a, three rows, is the later and specific decision; asked again, his answer as received was *"a: tre righe (Recommended)"* (`docs/gate0/risposte.md`, 2026-11-22). Three rows.

## N. The order of work at Gate 3 (after the blind Gate 2 and his ratification)

0. The ratified texts are written into `docs/adr/` (ADR-0031, ADR-0022, ADR-0016, ADR-0026, ADR-0011, ADR-0040, ADR-0025; ADR-0087 new), with the annotations.
1. Tests first, A to G. They fail on `main` where the rule changes; this is recorded.
2. The change, both trees: the Reference by the patch (I), with `MANIFEST.sha256`, the README row and `check_reference_correction_r0565.sh`; the new machine; the twin check; the amended older assertions; the size pins. Then verify PASSES.
3. The mutants: every one killed.
4. The goldens regenerated and compared (H), in one commit, revertible alone.
5. The Oracle at epsilon = 0 (K), serial and cores; then the barrier pins (J item 3).
6. The games and the regression list (K), described in words.
7. Performance (L).
8. The board images (M) and `check_cck_structure.sh`'s reading; the record; the Italian run sheet.
