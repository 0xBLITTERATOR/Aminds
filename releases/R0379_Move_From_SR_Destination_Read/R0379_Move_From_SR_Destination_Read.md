# R0379 — MOVE from SR Performs Its Destination Read

**Status:** FROZEN — **Date:** 2026-08-25 — **New ADR:** none.

## 1. The defect, and who found it

This model published a bus read it did not perform.

`k_timing_move_sr_dest_ai` is `{ 12u, 2u, 1u }` — twelve clocks, **two
reads**, one write — while `handle_move_sr_dest_ai` performed one
instruction fetch and one write. Seven memory forms, all the same.

**The campaign brief offered corroboration; the repository had something
better.** R0349 found this exact defect on 2026-08-23, registered it as
numbered deviation **X-P14 / S-4**, wrote a dedicated test asserting the
deviation, and recorded in the milestone state:

> *"S-4/X-P14: incoerenza trovata NEL MODELLO — `move_sr_dest` scrive
> senza il read documentato mentre `clr` lo esegue; registrata, non
> riparata."*

R0379 repairs it. The campaign did not discover this defect; it created
the conditions to close a defect the project had already named.

## 2. Gate 0 — is the read architectural?

**Against the Authorized source, not against the corpus.**

**Table 8-12, verbatim:** `MOVE from SR — 6 (1/0) | 8 (1/1)+`.

The memory base is `8(1/1)+`: one read, one write, plus the effective
address. And **Table 8-1's own preamble** states that an EA time

> *"includes fetching any extension words, computing the address, and
> **fetching the memory operand**."*

So the second read in the composed `12(2/1)` **is** that operand fetch.
The manual accounts for a read at the destination of an instruction that
never uses the value.

**Two independent corroborations, neither of them the reason:**

- `handle_clr_*` has performed this read all along, with a source comment
  citing real hardware. CLR's memory base is the same `8(1/1)+`.
- The R0367 corpus's transaction logs show it directly. For
  `MOVE SR,(A6)+`, opcode `40DE`: `r` at `$0021EDCC`, then the prefetch,
  then `w` at **the same address**. The value read is discarded — read
  42569, wrote 8966.

**Gate 0's second question — discarded or participating — is answered by
that log: discarded.** Only the cycle is real.

## 3. Scope, named by evidence rather than generalised

The brief says to correct sibling handlers if they share the defect, and
**not** to generalise beyond what the evidence names. Measured over the
corpus's transaction logs, non-faulting cases with a memory destination:

| instruction | reads its destination | verdict |
|---|---|---|
| MOVE from SR | **1118 / 1118 (100%)** | defective — fixed here |
| Scc | **2096 / 2096 (100%)** | defective — fixed here |
| CLR | 3197 / 3197 (100%) | **already correct** |
| MOVE to memory | 15/754, 48/2116, 23/731 (2–3%) | **does not read** |

MOVE's 2–3% are cases whose **source** is the same address as its
destination, so the read is the source operand. MOVE is correctly
excluded.

**Scc is this campaign's own defect, not an inherited one.** R0368 added
Scc's memory forms, derived its cells from Table 8-6's `8(1/1)+` — and
implemented them through `ea_write`, which does not read. It published
the two-read cell and performed one read, exactly as MOVE from SR did.
Owned and closed here.

## 4. The change

- The seven `handle_move_sr_dest_*` memory forms perform the destination
  read before the write, following `handle_clr_*`'s established pattern
  including its trap handling.
- `ea_write` gains a `read_destination_first` parameter — **a parameter
  and not a default**, because the evidence names which instructions do
  this and which do not. Two call sites: `handle_move_generic` passes 0,
  `resolve_scc` passes 1.

## 5. One §24.2 redefinition, named

`expect_move_from_sr_missing_read`
(`tests/machine/test_cpu_timing_access_count.c`) asserted the
**deviation**: that the model performed one fewer read than it
published. It now asserts **equality**, redefined in place and
positively, with R0349's parameter left as written so the two releases
can be read against each other.

## 6. Result

| | before | after |
|---|---|---|
| SSW defined bits differing, whole corpus | 2,000 | **1,022** |

**978 closed — exactly the figure the brief predicted for the
MOVEfromSR family**, and the frame instrument now reports MOVEfromSR's
SSW defined bits at **978 / 978, 100%**.

Scc: **2500 / 2500 on all five dimensions** against the reference
vectors.

## 7. A discrepancy with the brief, recorded

§4.2 states that 986 (PC-relative) + 978 (this release) *"exhausts the
SSW defined-bit divergences exactly. Two causes, no residue."*

Measured: 2,000 before, 1,022 after. If R0380 closes 986, **36 cases
remain**. The brief's "no residue" is not what the instrument reports,
and R0380 should expect a residue and identify it rather than assume the
arithmetic closes.

## 8. Verification

- `verify`: **25,446 PASS, zero FAIL.**
- MCL68 frontier: `ALL_DONE` at 1,611,724 — the ratchet ran and held.
- Before/after measured with R0378's instrument over all 127 families.
- Untouched, as the campaign requires: the instruction register, the
  program counter, and the eleven undefined SSW bits.
