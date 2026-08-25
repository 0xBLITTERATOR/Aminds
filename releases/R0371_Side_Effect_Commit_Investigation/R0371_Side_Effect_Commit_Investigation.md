# R0371 — Side-Effect Commit on an Address Error: an Investigation

**Status:** FROZEN — **Date:** 2026-08-25
**Machine behaviour changed:** **none.**
**ADR-0019:** **Withdrawn.** Its central decision is refuted by this
release's own evidence.

## 1. What this release is, and why it is not what it set out to be

It set out to change the CPU. It ends by proving it should not, yet.

R0370 left `ADDX.W/L` and `SUBX.W/L` memory forms measurably wrong.
Investigation traced that to whether an addressing mode's register side
effect survives an Address Error — a question ADR-0017 Decision 4 had
answered by restatement, and had itself registered as §24.3 debt "to be
resolved against a primary source by whichever release next revisits
it."

ADR-0019 was drafted claiming a single rule: the side effect commits
before the access and is never rolled back. **Its Gate 2 review returned
FAIL** with nine blocking findings, one of which (F-7) was that the
evidence covered a single instruction at a single size while the change
would alter the layer serving MOVE, Scc and BTST.

Gathering that broader evidence **refuted the rule.**

## 2. The measured matrix

Every figure below is reproducible from a decoded corpus file by
`tools/vecquery_sideeffect.py`, committed by this release precisely so
that no number here has to be taken on trust (Gate 2, F-18).

Cases are restricted to those where an operand's **own** access faults.
For MOVE, only forms with a **single** memory access are counted —
`Dn → -(An)/(An)+` and `-(An)/(An)+ → Dn` — because attributing a fault
to the wrong operand invents counterexamples, which it did twice while
this evidence was being assembled (§4).

| instruction | mode | size | side effect | cases |
|---|---|---|---|---|
| MOVE | `-(An)` src | word | **committed** | 31 |
| MOVE | `-(An)` dst | word | **committed** | 21 |
| MOVE | `(An)+` src | word | **committed** | 16 |
| MOVE | `(An)+` dst | word | *unchanged* | 26 |
| MOVE | `-(An)` src | long | **committed** | 18 |
| MOVE | `-(An)` dst | long | *unchanged* | 27 |
| MOVE | `(An)+` src | long | *unchanged* | 25 |
| MOVE | `(An)+` dst | long | *unchanged* | 22 |
| ADDX | `-(An)` | word | **committed** | 817 |
| ADDX | `-(An)` | long | *unchanged* | 829 |
| SUBX | `-(An)` | word | **committed** | 854 |
| SUBX | `-(An)` | long | *unchanged* | 827 |

Within each row the result is **unanimous** — no row mixes outcomes.

## 3. Why no rule can be stated

Two candidate rules were tested against the matrix and both fail:

- **"It always commits"** — ADR-0019's claim. Refuted by every
  *unchanged* row, 1,956 cases.
- **"Word commits, long does not"** — the obvious repair, and it fits
  ADDX and SUBX exactly. **Refuted by MOVE.** `MOVE.L -(A6),D2` with A6
  odd leaves A6 at A6 − 4, committed, with the group-0 frame pushed;
  `ADDX.L -(A5),-(A0)` with A5 odd leaves A5 **unchanged**. Same
  addressing mode, same operand size, same direction — a read — and
  opposite outcomes.

So the behaviour is **instruction-specific**, not a property of the
addressing mode. A rule stated at the level of the effective-address
layer — which is what ADR-0019 proposed and what the layer's shape
invites — cannot express it.

Two readings remain open, and this release deliberately chooses neither:

1. Real 68000 microcode genuinely differs between MOVE's and ADDX's
   routines. Plausible: they are different microcode paths.
2. MAME is inconsistent here. Its own README warns that its bugs are
   reproduced in the corpus, and R0367's S-6 exists for exactly this.

**Distinguishing them needs evidence this project does not have**: a
bus-level hardware trace, or Motorola microcode documentation. Adopting
either reading now would be fabricated knowledge (Manifest §6.4), and
ADR-0019's Decision 1 would have written the wrong one into the layer.

## 4. Errors this release made, and how they were caught

Recorded because the process, not the conclusion, is what generalises.

**Two analysis errors produced false counterexamples**, both mine, both
in the direction of making the data look inconsistent:

- The first MOVE.w pass reported the `-(An)` destination as split 120
  committed / 41 unchanged. The 41 were cases where the **source**
  address was also odd and faulted first, so the destination register
  was correctly never touched. The filter checked only source modes 3
  and 4 and ignored the other memory modes — which were exactly the
  mixed ones.
- 26 ADDX.W cases appeared to fault without pushing a frame. All 26 had
  `Ay == A7`: the predecrement moved A7 by 2 and the frame moved it 14
  more, so the observed delta was 16 and the test looked for exactly 14.

**Three reporting errors in the original evidence**, found by the Gate 2
review and corrected in place:

- `761 committed + 0 unchanged` was presented as exhausting 817 cases.
  The missing 56 were `Ay == A7`, ambiguous because the exception
  switches privilege — explained for a different table and not this one.
- The 269-case table was a **subset** of the 817, so "1,086 relevant
  cases" double-counted.
- The corpus was called "hardware-derived" in the two load-bearing
  sentences and "emulator-derived" only where Francesco reads to decide.
  It is MAME-microcode-derived and now says so uniformly.

The tool committed by this release exists so that none of these classes
can recur silently: the A7 ambiguity and the A7-plus-frame delta are
handled explicitly and named in the output, and MOVE is restricted to
single-access forms by construction.

## 5. What is delivered

- `tools/vecquery_sideeffect.py` — the reproducible query, committed.
- The measured matrix above, and the Gate 2 verdict, in `docs/`.
- ADR-0019 marked **Withdrawn**, with its refutation recorded in it.
- The §24.3 debt **re-registered, far better characterised**: it is no
  longer "ADDX.W/L are 67%/89%" but a per-instruction, per-mode,
  per-size matrix with unanimous rows and one named contradiction.

## 6. What is NOT delivered

No change to `src/` or `include/`. `git diff` on both is empty.

`ADDX.W/L` and `SUBX.W/L` remain measurably wrong against the corpus,
and this release does not improve them. That is the correct outcome: the
only change that would improve those numbers is one this release has
just demonstrated it cannot justify.

## 7. Verification

`cmake --build build --target verify` — zero FAIL, unchanged. This
release could not break anything; it changes no code.
