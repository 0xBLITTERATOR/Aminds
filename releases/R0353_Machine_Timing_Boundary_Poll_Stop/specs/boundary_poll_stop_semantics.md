# R0353 — Technical Specification: Boundary Poll, Clause (ii), STOP, X-C7

Authority: ADR-0015 Decisions 10/11 (Accepted subject to ratification;
reviewed by both Gate 2 passes). Parent contracts: ADR-0012 (the
composed interrupt entry and its re-examination trigger, honoured
here), ADR-0013 Decision 2 (the step's three clauses).

## 1. `am_chipset` — the presented level

```c
typedef struct am_chipset {
    int initialized;
    uint8_t ipl;   /* the interrupt level the chipset PRESENTS on
                    * IPL2-IPL0. F-11's semantics: the request IS the
                    * level being held. 0 at init and reset. No source
                    * writes it before Paula (Custom Chipset); tests
                    * drive it as deterministic interface state. */
} am_chipset_t;
am_status_t am_chipset_ipl(const am_chipset_t *chipset, uint8_t *out_level);
```
`am_chipset_tick` remains a no-op. `am_chipset_reset` zeroes `ipl`.

## 2. `am_cpu` — the stopped state and X-C7

- `am_cpu_t` gains `int stopped;` (execution state, CPU-owned,
  Sec 15.6). Zero at init and reset.
- `handle_stop` sets `cpu->stopped = 1` after its existing effect (the
  header's "halt half unobservable" comment is updated — it is now
  observable through the machine step; P2-R4).
- `am_cpu_request_autovector_interrupt`, when it reports the entry
  taken: clears `cpu->stopped` (the documented exit from the stopped
  state, US Manual Sec 6/STOP) and publishes
  **X-C7 = Table 8-14's Interrupt row `44(5/3)`, kind `CONVENTION`**
  (the four-clock-acknowledge footnote disclosed; H-6 stays open; the
  E-clock refinement belongs to the CIA work). The "publishes NOTHING"
  doc-comment paragraph is replaced by the X-C7 contract (P2-R4). The
  CPU module remains the only writer of CPU state — the machine loop
  never writes `cpu->stopped` (union item 13).
- NOT-taken calls stay byte-for-byte side-effect-free (existing
  contract: cpu and memory untouched; no publication).

## 3. `am_bus` — the sample history

`am_bus_t` gains `uint8_t prev_ipl;` (0 at init/reset): the level the
poll saw at the PREVIOUS boundary. Owner: the bus — the sampler is the
machine's, so the history is too (ADR-0012's open choice, closed by
ADR-0015 D10). Consumer: level-7 edge detection only.

## 4. `am_machine_step` — the complete three-clause definition

At the step's start (H-7's convention: the boundary CCK, before
anything else):

1. `level ← am_chipset_ipl(&m->chipset)`.
2. **Level-7 edge rule**: present `level` to the CPU only if
   `level != 7 || bus.prev_ipl != 7` (a held 7 must not retrigger —
   NMI is edge-sensitive; levels 1–6 are level-sensitive and the CPU's
   own mask gating decides them). Then `bus.prev_ipl ← level`.
3. If presented: `am_cpu_request_autovector_interrupt(cpu, memory,
   level, &taken)`. Its frame pushes and vector read are timed bus
   cycles (they run through the six accessors on the attached memory —
   nothing new to wire). If `taken`: **this step IS clause (ii)** —
   charge the boundary with X-C7's published `n = 44` through
   `am_bus_instruction_boundary` (the entry published CONVENTION
   44(5/3); the step reads `last_instruction_timing.n` exactly as
   clause (iii) does — one charging path, no special case), and
   return. On a non-`AM_OK` return: settle and propagate (D6's failure
   contract, unchanged).
4. If `cpu->stopped`: **clause (i)** — `am_bus_elapse(&m->bus, 1)`;
   return. (A stopped CPU is never offered an instruction; it leaves
   the stopped state only through clause (ii) above — ADR-0012's two
   halves, together, in this one function.)
5. Otherwise: **clause (iii)** exactly as R0352 built it.

Priority (Table 6-3), documented where the poll lives: at a boundary
the only externally pending exception is the interrupt; the
instruction's own exceptions arise inside clause (iii) and publish
through the central publisher — there is nothing to arbitrate until a
second boundary-pending source exists (Custom Chipset's obligation to
revisit is named in the header comment).

## 5. The structural confirmation (ADR-0013 D5/D6; ADR-0012's trigger)

R0324-style, against the implemented bus path, recorded in this
Release's docs: (a) the pushed SR during a wired interrupt entry is the
pre-exception copy — asserted by test through the bus (read the frame
from storage after a taken, timed entry); (b) no call of any kind lies
between the composed entry's return and the mask update (traced in
code, cited by line); (c) no participant reachable from the catch-up
loop has any path to `am_cpu_t` (am_chipset_tick's translation unit
contains no am_cpu reference — check_bus_discipline.sh already
enforces; restated as this Release's obligation discharged).

## 6. Worked numbers (binding)

X-C7 charge: entry publishes 44(5/3) → documented 22 CCK. Real granted
cycles during a wired entry: 3 frame-push word writes + 2 vector-read
word cycles = 5 cycles = 10 CCK (+ parity waits); remainder
22 − 10 = 12 CCK (fewer if waits — waits are on top; remainder is
against granted cycle time only, exactly clause (iii)'s engine).
Documented (5/3) vs real (4/3): one read short — the handler-prefetch
S-1 pair member already recorded as X-P2's phenomenon; asserted with
`expect_recorded_difference`-style bookkeeping in the new suite.
A stopped CPU: each undisturbed step = exactly 1 CCK.

## 7. Out of scope (disclosed)

Paula/real sources; E-clock (H-6); trace; any change to the six
accessors, the storage sextet, the grant loop or the charging engine
(zero diff on `am_bus.c`'s existing functions beyond the new field's
init/reset lines; zero diff on `am_memory.*`).
