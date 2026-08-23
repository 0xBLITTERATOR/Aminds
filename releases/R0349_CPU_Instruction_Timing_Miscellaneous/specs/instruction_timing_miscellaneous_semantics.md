# R0349 — Technical Specification: Table 8-12 Miscellaneous Timing Data

Release: R0349_CPU_Instruction_Timing_Miscellaneous
Authority: ADR-0014 (Accepted, R0326) — Decision 1, Decision 5's
Classes C and P, and Sec 8.3's quarantine, whose **last** entry this
Release discharges.

## 1. Objective

Attach Table 8-12's 64 rows plus ILLEGAL, closing the table and the
quarantine list.

## 2. Scope: 65 rows

| Family | Rows |
|---|---|
| MOVE to SR (`move_sr_*`, 12 modes) | 12 |
| MOVE from SR (`move_sr_dest_*`, 8 modes) | 8 |
| MOVE to CCR (`move_ccr_*`, 12 modes) | 12 |
| CHK (`chk_w*`, 11 modes) | 11 |
| ANDI/EORI/ORI to CCR and SR | 6 |
| EXG (3), EXT (2), MOVE USP (2) | 7 |
| SWAP, LINK, UNLK, RTS, RTE, RTR, TRAPV, RESET | 8 |
| **ILLEGAL** (central entry, gate only) | 1 |
| | **65** |

NOP and STOP were attached by R0326's proof set and are untouched.

## 3. Composition

`<ea>`-taking families compose their printed base with Table 8-1's
Word column, where the Dn and An rows contribute `0(0/0)`:

```
CHK          base 10(1/0)   + Table8-1[mode]
MOVE to CCR  base 12(1/0)   + Table8-1[mode]
MOVE to SR   base 12(2/0)   + Table8-1[mode]
MOVE from SR Register 6(1/0); Memory base 8(1/1) + Table8-1[mode]
```

Everything else is a complete printed cell.

## 4. X-C5 — RTR, settled from the code

R0326 Sec 8.3 flagged RTR on **semantic** grounds, unlike MOVEM's two
cells which were flagged on column-pattern grounds. That difference
made it settleable directly:

| | Documented | Real |
|---|---|---|
| RTS | 16(4/0) | (3/0) |
| RTE | 20(5/0) | (4/0) |
| RTR printed 20(2/0) | (2/0) | (4/0) — real **exceeds** documented |
| RTR registered 20(5/0) | (5/0) | (4/0) — −1, like its siblings |

`handle_rtr` performs exactly the four word-equivalent reads R0326
argued it must. The printed value would have the model exceeding the
documented figure, which prefetch cannot produce. **X-C5** registers
`20(5/0)`, published as `CONVENTION`. The page image was not
obtained — the session cannot — so Sec 8.3's alternative route applies.

## 5. X-P13 — 21 forms, S-1 prefetch

| Forms | Documented | Real |
|---|---|---|
| MOVE to SR, 12 modes | base r = 2 + EA | one lower |
| ANDI/EORI/ORI to CCR and SR, 6 | (3/0) | (2/0) |
| RTS, RTE, RTR | see Sec 4 | one lower |

Uniform −1 read, writes identical. The existing
`expect_recorded_difference` helper is reused: its S-1 wording is
correct for all 21.

## 6. The MOVE to CCR / MOVE to SR asymmetry, explained

R0326 noted it and declined to quarantine it. Measurement explains it:
MOVE to CCR matches at **all 12** modes; MOVE to SR is one read higher
at **all 12**. MOVE to SR can change the S and T bits, so real hardware
refills the prefetch queue; MOVE to CCR touches only condition codes
and does not. The printed asymmetry records a behavioural difference,
which is why leaving it unquarantined was correct.

## 7. S-4 / X-P14 — an inconsistency inside this model

MOVE from SR to memory documents `8(1/1)` — the read-modify-write shape
CLR shares, and which R0338 confirmed this model implements for CLR
(`handle_clr_w_ai` performs a real `data_read16` into `discarded`, with
a source comment citing real hardware).

`handle_move_sr_dest_*` do not: they write without reading first, at all
seven memory modes.

The cause is therefore neither prefetch nor a manual artefact but an
inconsistency between two handlers in this codebase documenting the same
bus shape. Registered as **S-4** with exception entry **X-P14** and its
own helper, whose message names the CLR contrast — folding it into
X-P13's S-1 wording would have recorded a false cause, the same trap
avoided for TAS (R0340) and MOVEM (R0347).

**Not repaired here.** Making the handlers read before writing is
CPU-architecture work, outside a data batch's scope (Manifest Sec 6.5).
Recorded in the milestone state file's gaps registry, as Scc's missing
memory forms were at R0341.

## 8. Publication placement

- **TRAPV** publishes in the V-clear branch. Table 8-12's row is the
  no-trap cost; the trap path is Table 8-14's entry, published
  centrally and deliberately left alone here.
- **CHK** publishes inside `chk_check_bounds`, on its in-bounds branch
  only. The helper gained one parameter (the cell) because it is the
  only place that knows the outcome. Publishing in the callers before
  the tail call was tried first and rejected: a frozen R0326-era test
  asserts CHK leaves `am_cpu_t` byte-for-byte unchanged on the failure
  path, and `last_instruction_timing` is part of that struct.
- **ILLEGAL** gets a gate flip and no constant; its cost is Table
  8-14's entry, published centrally. Its −1 read is the same phenomenon
  and the same code path X-P2 records for TRAP — the entry-level
  exception rows describe the entry sequence, not the triggering
  instruction — so it is asserted against X-P2 rather than given a new
  number.

## 9. Error contract

Unchanged from ADR-0014.

## 10. Out of scope (disclosed)

Every item in the Release Document's Section 6 Excluded list.
