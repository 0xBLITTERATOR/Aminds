# Specification — The Illegal Instruction Fallback

## S-1 — An opcode with no dispatch row raises vector 4

Through `am_cpu_raise_exception` (ADR-0009), with ILLEGAL's own group-2
frame: six bytes, the faulting instruction's **unadvanced** PC, the
pre-exception SR, and `(old_sr | SUPERVISOR) & ~TRACE`.

Both engines take it — the indexed dispatcher and
`test_cpu_dispatch_index.c`'s reference linear scan — so full
opcode-space identity between them is preserved rather than redefined.

## S-2 — The 11,512, classified exhaustively

The one actively harmful failure mode is a **legal** encoding among
them: trapping it would convert a decode gap into a plausible exception
and hide it.

**All 11,512 carry a named structural rule. Zero are legal MC68000
encodings.** The classification was produced independently at Gate 2 —
not by the session proposing the change — and was itself corrected
twice by the reference corpus, which is the discipline working rather
than an argument for skipping it.

| count | rule |
|---|---|
| 2,256 | `<ea>` 7/5–7/7 — no such addressing mode exists |
| 1,952 | MOVEQ with bit 8 set (MOVEQ requires it clear) |
| 1,098 | MOVE to a destination that is not alterable |
| 976 | `0100 rrr 1 0x` — unassigned on the 68000 |
| 488 | MOVE.b with an `An` destination (no MOVEA.b) |
| 488 | `1110 1xx x 11` — 68020 bitfield space |
| 400 | MOVE.b with an `An` source |
| 366 | line-0 immediate with size field `11` |
| 320 | `<ea>,Dn` byte form with an `An` source |
| 288 | `Dn,<ea>` into a destination that is not memory-alterable |
| 256 ×3 | `<ea>,Dn` / DIVx-MULx-xxxA / PACK-UNPK space |
| 244 | `0000 111 0` — MOVES, 68010+ |
| … | 20 further rules, each named |
| **11,512** | **total — nothing unexplained** |

Every rule traces to the MC68000 Programmer's Reference Manual's own
per-instruction `<ea>` tables.

**The corpus check is corroboration, not proof, and must not be
described as decisive.** All 41,766 distinct opcodes it exercises are
covered — but 12,258 covered opcodes it never exercises, and it says
nothing whatever about the 11,512. A sampling oracle silent on 23% of
what it does cover establishes nothing by silence about a disjoint set.
Its real value here is as a **validator of the classifier**: the
classifier calls 0 of those 41,766 illegal.

## S-3 — The distinction is LOST at the call site, and relocated to the instruments

"This opcode is not implemented in Aminds" and "this opcode is illegal
on a 68000" become one answer, which is what hardware gives.

**The distinction does not vanish — it moves.** Four programs derived
it from the removed status: `amcheck`, `am68k_vectors.c`,
`mcl68_run.c`, `test_cpu_move_matrix.c`. **They are where the guarantee
now lives**, which is why R0402 repairs all four rather than deferring
them. Gate 2's verdict turned on exactly that: deferring them would
have traded a working, loud safety mechanism for a promise.

## S-4 — Normative: one mechanism for detecting a decode gap

**Seed vector 4 with a recognisable sentinel and test where the PC
landed.**

- For the reference-vector runner and MCL68 it is decisive by
  construction: both execute only legal encodings, so **any** vector-4
  entry is a decode gap.
- For a source-parse cross-check it is decisive **less the finite set
  of opcodes that legitimately own a vector-4 row**, which is exactly
  `{0x4AFC}` — ISA-reserved, so a constant that cannot rot.

This is what makes ADR-0021 Decision 4's retained `0x4AFC` row
load-bearing rather than merely documentary. A change to the fallback
must be made to `handle_illegal` too: the two are byte-for-byte
indistinguishable in effect, measured.

## S-5 — Normative: read what a test is FOR before applying an instruction it carries

R0387 wrote into two tests: *"when this check one day FAILS because the
model decodes all 65,536 opcodes, this test has outlived its subject and
should be deleted, not repaired."*

**One of the two was deleted on that instruction. The other must not
be.** `test_a_failed_step_keeps_granted_time_and_is_deterministic`'s
subject was never an undecoded opcode — it is **ADR-0015 Decision 6**,
which does not expire, and it asserts two properties nothing else
asserts: that a grant which happened cannot be uncharged, and that
failure is deterministic on retry. The undecoded opcode was merely the
cheapest way to reach a failing execution with a grant already charged.

It moves to an **injected accessor failure**, which is the one remaining
path that fails *after* a bus cycle is granted — a NULL or uninitialised
machine fails before any cycle and charges 0 CCK.

## S-6 — No independent oracle corroborates this change

The reference corpus contains only legal encodings — which is what makes
it useful for everything else and useless here. MCL68 executes a real
program. **The acceptance evidence is purpose-built tests written
alongside the change, which is the weakest validation posture in this
campaign.** A large PASS count does not change that, and no document may
let it imply otherwise.

What the corpus *does* establish is a **regression** guarantee: zero
decode gaps and zero new divergences across 317,500 cases.
