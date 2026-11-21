# R0565 - Gate 1 specification: the seven corrections, rule by rule, with their state, their changes in both trees, and their acceptance tests

2026-11-22. Opus 5.5 (the release's rule-14 deviation). Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit eb8c6adf. Excepted are the five points of `docs/gate1/ratifica.md`'s DA DECIDERE section: E-1, CC-45, G4, C-IL6's line-312 case and CC-48 (1). For each, this spec states the recommended reading, and Gate 3 implements it named as pending; an answer other than the recommendation changes only the named lines and tests. It is the input of the blind Gate 2 (Opus, his Q10 a) and of Gate 3 (Opus).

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
   if (ta_underflowed && (cia->cra & AM_CIA_CRA_SPMODE) != 0u && cia->sdr_out_left != 0u) {
       cia->sdr_out_left--;
       if (cia->sdr_out_left == 0u) {
           icr_raise(cia, AM_CIA_ICR_SP);
           if (cia->sdr_out_pending != 0u) { cia->sdr_out_pending = 0u; cia->sdr_out_left = 16u; }
       }
   }
   ```
   `ta_underflowed` is set only when Timer A runs (START, INMODE 0), so a stopped timer holds the count, and a one-shot timer stops itself after its underflow (CC-43).
3. **CRA write** (`case AM_CIA_REG_CRA`, `:687`): before `cia->cra` is overwritten, test old SPMODE = 1 and new SPMODE = 0, and if so set `sdr_out_left = 0`, `sdr_out_pending = 0` (CC-44). The handshake block (`:700-760`) is unchanged.
4. **CC-45** needs no code: rule 1's test is made on the CRA at the write.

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

**Mutants:**
- B-M1: 16 -> 15;
- B-M2: drop the pending reload;
- B-M3: drop CC-44's clear;
- B-M4: count with SPMODE ignored.

Each is killed by at least one of T-B1 to T-B6.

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

**Existing tests to amend where they live:**
- `tests/machine/test_bitplane_dma.c:1017` (`{ 1, 0x0018u, 0x00D8u, 49u, "hires $18/$D8 = 49 (the +1 unit at $DC, SUPPRESSED ..." }`) becomes 50;
- `:1556` (`last == 0x00DBu && ... 49u * 4u`) becomes $DF and 50 x 4.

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
   | MOVE/MOVEA (`op >> 12` in {1, 2, 3}; size 1 byte, 3 word, 2 long) | `2 + src`, if `is_write == 0`; `2 + src + dst`, if `is_write` (src = `ea_extension_bytes(op>>3&7, op&7, size)`; dst = `ea_extension_bytes(op>>6&7, op>>9&7, size)`) |
   | `0000 1000 xx eeeeee` (static bit ops) | `2 + 2 + ea(op)` |
   | `0000 ddd1 xx 001 aaa` (MOVEP) | `2 + 2` |
   | `0000 ddd1 xx eeeeee` (dynamic bit ops) | `2 + ea(op)` |
   | `0000 xxx0 ss eeeeee` (ORI/ANDI/SUBI/ADDI/EORI/CMPI) | `2 + (ss == 10 ? 4 : 2) + ea(op)` |
   | `0100 1x00 1s eeeeee` with mode >= 2 (MOVEM) | `2 + 2 + ea(op)` |
   | `0100 1110 0101 0rrr` (LINK) | `2 + 2` |
   | `0100 1110 0111 0010` (STOP) | `2 + 2` |
   | `0100 1110 01xx xxxx`, every other (TRAP, UNLK, MOVE USP, RESET, NOP, RTE, RTS, TRAPV, RTR) | `2` |
   | `0110 cccc dddddddd` (Bcc/BSR) | `dddddddd == 0 ? 4 : 2` |
   | `0101 cccc 11 001 rrr` (DBcc) | `4` |
   | every other opcode with an `<ea>` in bits 5-0 (lines 4, 5, 8, 9, B, C, D, E memory forms, including CHK, DIVx, MULx, LEA, PEA, JMP, JSR, TAS, Scc, the shifts' memory form) | `2 + ea(op)`, the size from the instruction's size field where the `<ea>` may be immediate (only sizes 2 and 4 differ, and only for #imm, which makes no access) |
   | register-only forms (`<ea>` mode 0 or 1, or a register-pair form: ADDX/SUBX/ABCD/SBCD/CMPM/EXG) | `2` |

   Gate 3 writes it as a switch on `op >> 12` with these rows, and T-E-LEN (below) proves it against the handlers.
4. The comments of the primitive and of the eight wrappers (`:2234-2265`) are annotated; the `:1950` frame comment names A1.
5. **E-1 (b), only if he chooses it:** a second table after rule 3 for MOVE writes (WinUAE `gencpu.cpp:3256-3264`) and for SUBX/SBCD/ADDX/ABCD/CMPM/MOVE from SR. Its values are written into the amendment text first, then here. Under (a) nothing more.

**Tests** (`tests/host/test_games_e_ae_pc.c`, the CPU bench of `tests/machine/test_cpu_address_error.c` by inclusion). X = $001000, SSP = $004000, vector 3 at $0C = $00002000. After the fault: SSP = $003FF2; the frame is, at $3FF2, SSW, access address, IR $0000, SR, and PC at $3FFC. The table gives the **stacked PC** (all fail on base except T-E14 and T-E15, which pin the unchanged cases):

| id | instruction at X (bytes) | setup | stacked PC |
|---|---|---|---|
| T-E1 | `TST.L $0001.W` ($4AB8 $0001) | - | **$001004**; SSW $0015; address $00000001 |
| T-E2 | `TST.W $00001001.L` ($4A79 $0000 $1001) | - | $001006 |
| T-E3 | `TST.W (A0)` ($4A50) | A0 = $1001 | $001002 |
| T-E4 | `TST.W (d16,A0)` ($4A68 $0000) | A0 = $1001 | $001004 (Moira's dissent: $001002) |
| T-E5 | `TST.W (d8,A0,D0.W)` ($4A70 $0000) | A0 = $1001, D0 = 0 | $001004 |
| T-E6 | `TST.W (d16,PC)` ($4A7A $0001) | - | $001004 (FC 6, SSW $0016) |
| T-E7 | `MOVE.L $00001001.L,(d16,A1)` ($2379 $0000 $1001 $0010) | source fault | $001006 |
| T-E8 | `MOVE.L D0,(d16,A1)` ($2340 $0000) | A1 = $1001 | $001004 |
| T-E9 | `MOVE.L $00002000.L,$00001001.L` ($23F9 $0000 $2000 $0000 $1001) | dest fault | **$00100A** (the 10-byte case) |
| T-E10 | `MOVEM.L (d16,A0),D0-D7` ($4CE8 $00FF $0000) | A0 = $1001 | $001006 |
| T-E11 | `JSR (A0)` ($4E90) | SSP odd ($4001) | $001002; `RTS` ($4E75) with SSP odd gives $001002 |
| T-E12 | `PEA (d16,A0)` ($4868 $0000) | SSP odd | $001004; `LINK A6,#-4` ($4E56 $FFFC) with SSP odd gives $001004; `BSR.W` ($6100 $0010) with SSP odd gives $001004 |
| T-E13 | `CMPM.W (A0)+,(A1)+` ($B348) | A1 odd | $001002; `ADDX.W -(A0),-(A1)` ($D348) with A0 odd gives $001002 (WinUAE's extra adjustment for these is E-1's) |
| T-E14 | `JMP $1001.W` ($4EF8 $1001), then the next execution | instruction-fetch fault | $001001 (unchanged, CC-47 second clause) |
| T-E15 | direct bench call of `am_cpu_raise_address_error` after `am_cpu_init` (`cur_opcode` 0 = ORI.B #imm,D0) with pc $1000 | data | $001004 |

In every case IR = $0000, and the SSW and address are as today. The data wrappers' fault address rules (R0382's low-word-first +2) are unchanged and pinned in T-E9's companion `MOVE.L D0,-(A1)` (A1 = $1003: address $1001, PC $001002).

**T-E-LEN, the decoder's exhaustiveness** (host, not a unit test of one case). For every opcode 0..$FFFF that the dispatch index decodes (`g_dispatch_index[op] != 0`), with the instruction placed at X:
- the registers are set so every operand is even and in chip RAM, and the extension words are chosen (displacements 0, absolute addresses $2000, branch displacements so that the branch is not taken where it has a condition);
- the instruction is executed once on the bench.

Then:
- **for every non-flow-control opcode,** `ae_consumed_bytes(op, 1)` equals `cpu.pc - X` after the execution;
- **for MOVE/MOVEA,** `ae_consumed_bytes(op, 0)` equals 2 + the source operand's `ea_extension_bytes`;
- **flow-control opcodes** (Bcc, BSR, DBcc, JMP, JSR, RTS, RTE, RTR, TRAP, TRAPV, CHK, STOP, illegal, line A/F) are checked against the explicit lengths of the table above.

Expected: 0 mismatches. The count of opcodes checked in each class is recorded.

**The structural premise** (A1.2 item 5) becomes `tests/host/check_ae_pc_premise.sh`: `specs/tools/ae_pc_scan.py.txt` on both trees, one known false positive (`resolve_scc`) and no other.

**Mutants:**
- E-M1: push `cpu->pc` (the base);
- E-M2: MOVE source = 2 + src + dst;
- E-M3: the static-bit-op row without its 2;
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
2. At the epilogue (`:56041`), after the existing fetch-ahead test: `if (status == AM_OK && (cpu->pc & 1u) != 0u) cpu->trace_pending = 0u;` (CC-48 (1)). It is written next to the existing `(cpu->pc & 1u) == 0u` so the compiler shares the test.
3. `am_cpu_raise_exception` (`:1874`): on success, `if (vector_number == 4u || vector_number == 8u || vector_number == 10u || vector_number == 11u) cpu->trace_pending = 0u;` (D2).
4. `am_cpu_raise_address_error` (`:1924`): on success, `cpu->trace_pending = 0u;` (D2).
5. `timing_exception_entry_cell` (`:1758`): add `if (vector_number == 9u) { n = 34; r = 4; w = 3; return 1; } /* Trace, Table 8-14 */`. The comment's "9 (Trace): no code generates it yet" (`:1731`) is annotated.
6. New public primitive, `am_status_t am_cpu_take_trace(am_cpu_t *cpu, am_memory_t *memory)` (declared in `am_cpu.h`):
   - it rejects NULL and uninitialized, and an absent pending trace (`AM_ERROR_INVALID_ARGUMENT`);
   - then `status = am_cpu_raise_exception(cpu, memory, 9u)`;
   - on success it sets `trace_pending = 0` and `stopped = 0`;
   - on failure it leaves both untouched, the untouched-on-failure contract.

   `raise_exception` publishes the Trace cell (rule 5) and clears T (`:1912`).
7. `am_cpu_init` (memset) and `am_cpu_reset` (`:1827`): `trace_pending = 0` (reset's explicit field list).
8. `am_machine_step` (Ref `am_machine.c:219`, new `:336`). A new clause, before the boundary poll's level computation (it precedes `present = ...`, Ref `:356` / new `:558`, and every interrupt code above it). It is placed after the step's existing entry checks (NULL, initialized) and before the interrupt level is read:
   ```
   if (machine->cpu.trace_pending) {
       status = am_cpu_take_trace(&machine->cpu, &machine->memory);
       if (status != AM_OK) { settle_status = am_bus_settle(...); if (settle_status != AM_OK) return settle_status; return status; }
       status = am_bus_instruction_boundary(&machine->bus, machine->cpu.last_instruction_timing.n, &machine->memory);
       machine->bus.cpu_req_end = machine->timing.cck;   /* R0563 D-A2.2's step-end stamp */
       return status;
   }
   ```
   Gate 3 reads the step's first lines in both trees (the new machine's `am_machine_step` has the cores schedule's glue above the poll) and places the clause where no instrument or schedule hook is skipped. Every hook the interrupt clause (ii) passes through, the trace clause passes through too. The placement is recorded with its line numbers.
9. The new machine: `trace_pending` and `cur_opcode` are hashed in the barrier's group 2, after `last_instruction_timing`.

**Tests** (`tests/host/test_games_f_trace.c`; a composed machine, `am_machine_step`, synthetic memory). Common setup:
- X = $001000, SSP = $004000, SR = $A000 (T, S, IPL 0);
- vector 9 at $024 = $002000, vector 32 at $080 = $003000, level-3 autovector at $06C = $005000;
- NOP at $2000, $3000 and $5000.

| id | program at X | steps | expected |
|---|---|---|---|
| T-F1 | `NOP` | 2 | step 1 executes, `trace_pending` 1. Step 2: PC $002000, SR $2000, SSP $003FFA, (SSP) = $A000, (SSP+2).L = $00001002; step 2's published cell 34/4/3 EXACT. **Fails on base** (PC $1004 after 2 steps). |
| T-F2 | SR = $2000; `MOVE #$A000,SR` ($46FC $A000); `NOP` | 3 | no trace after the MOVE; step 3 is the trace of the NOP (stacked PC $1006). **Fails on base.** |
| T-F3 | `ANDI #$7FFF,SR` ($027C $7FFF) | 2 | traced: stacked SR $A000, PC $1004; the handler runs with SR $2000. **Fails on base.** |
| T-F4 | `TRAP #0` ($4E40) | 2 | step 1: the TRAP frame (SR $A000, PC $1002) at $3FFA; PC $3000. Step 2: the trace frame at $3FF4, SR $2000, PC $00003000; PC $2000. **Fails on base.** |
| T-F5 | an illegal opcode ($4AFC); separately `TST.L $0001.W` | 1, then 2 | the illegal or AE frame; `trace_pending` 0; step 2 executes the handler's NOP (no trace frame). Regression-shaped, **fails on a mutant**. |
| T-F6 | `NOP`, with Paula presenting level 3 (INTENA/INTREQ set before step 1) | 3 | step 2: the trace frame (SR $A000, PC $1002). Step 3: the interrupt frame above it (SR $2000, PC $2000) at $3FF4; PC $5000. Running on, the level-3 handler's RTE (put at $5000) returns to $2000. **Fails on base.** |
| T-F7 | `STOP #$A000` ($4E72 $A000) | 2 | step 1: `stopped` 1, SR $A000. Step 2: `stopped` 0; frame SR $A000, PC $1004; PC $2000. **Fails on base** (stays stopped). |
| T-F8 | `JMP $1001.W` ($4EF8 $1001) | 2 | no trace frame; step 2 is the instruction-fetch Address Error with stacked PC $1001 (CC-48 (1), and E's T-E14). Regression guard against the base, **fails on a mutant without D8**. |
| T-F9 | SR = $2000; at X an `RTE` whose stacked SR is $A000 (prepared on the stack) | 2 | the instruction after the RTE is traced, the RTE is not. Then with SR $A000 at the RTE's start: the RTE is traced. **Fails on base.** |
| T-F10 | line A opcode ($A000) | 1 | line-A frame; no trace (D2). |
| T-F11 | T-F6's sequence, recording `bus.cpu_req_cck` | - | the poll of step 3 samples at the trace entry's last bus cycle (equal to the value after step 2); `cpu_req_end` after step 2 = `timing.cck` after step 2 (D5) |
| T-F12 | `DIVU #0,D0` ($80FC $0000) | 2 | divide-by-zero frame (vector 5); then the trace frame stacking the vector-5 handler's address (D3). **Fails on base.** |

**Mutants:**
- F-M1: the clause after the poll (killed by T-F6);
- F-M2: vector 6/7/32 dropping the trace (T-F4, T-F12);
- F-M3: no D8 (T-F8);
- F-M4: T sampled after dispatch (T-F2, T-F3);
- F-M5: `stopped` not cleared (T-F7).

**Existing tests and the corpus.** Some CPU suites set T in SR as fixture data (e.g. `tests/machine/test_cpu_addi.c:183`, `test_cpu_addq.c:421`, `test_cpu_address_error.c:104`). They call `am_cpu_execute_instruction` directly, so they see only `trace_pending` change. Any whole-struct comparison that now differs is listed and amended where it lives. Suites that step a machine with T set are found by running verify; every new failure is classified (a test-intent fixture, or a rule now in force) and recorded. The R0367 corpus harness (CPU only) must report unchanged figures, plus the count of vectors with T set initially.

---

## G. VPOSW bit 15 and the field flop (ADR-0040 A1 / ADR-0025 A1; C-IL3, C-IL6)

**State.** None new.

**Changes (both trees).**
1. **`am_timing.c`, `am_timing_tick`** (`:150-199`):
   ```
   if (timing->hpos == current_line_length(timing)) {
       timing->hpos = 0u;
       timing->long_line ^= 1u;
       timing->vpos = (uint16_t)(timing->vpos + 1u);
       if (timing->vpos >= frame_line_count(timing)) {          /* C-IL6: at the line wrap, >= */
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
| T-G4 | LOF 1; VPOSW $0000 at line 312, hpos 100 | line 312 completes; the field wraps at its end (313 lines); the next field 312; the clock never shows `vpos` 313 (C-IL6). Under the scratch's `==` this case runs away: the mutant. |
| T-G5 | LOF 1 written; LACE 1 at the next wrap | the next fields alternate starting with a toggle of the written value (C-IL2). Regression shape. |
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

Note (`docs/gate1/ratifica.md`, NOTE): under G every title's output changes, so the standing skip rule ("skip titles whose PC output equals a board-passed version") alone would not skip *State of the Art* and *Capricorn One*; R0563 kept their rows for that reason (its Gate 3 (5), `7ce57431`). His Q9 a, three rows, is the later and specific decision and stands.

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
