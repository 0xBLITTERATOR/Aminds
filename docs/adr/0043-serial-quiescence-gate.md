# ADR-0043 — The serial quiescence gate: skipping a transmitter at rest and a receiver hunting on an unchanged pin

- **Status:** **Proposed** (Gate 1 draft, 2026-09-04; **revised the same
  day after Gate 2 attempt 1** — blind Opus,
  `releases/R0434_Serial_Quiescence_Gate/docs/gate2_review_attempt1.md`,
  FAIL with bounded remediation: the mechanism D1–D3 verified correct
  at every branch and every writer; B-1 the keyboard suites do NOT use
  the RXD seam (they feed CIA-A's SP/CNT through `am_cia_serial_input`),
  so D4's keyboard scenario and the seam-clear mutation's detector were
  built on a wrong fact — replaced by seam-driven scenarios of this
  release's own; B-2 the ordering statement is ADR-0032 **D7**, not D6,
  and the sentence quoted was the CODE COMMENT's, not the ADR's;
  C-1–C-8 applied, marked "*attempt 1: Cn*"). Targeted second pass
  pending on D4/D5 and the Amends clause. **Model, read from the settings files:** project
  `.claude/settings.json` — `permissions` only; user file — `"model":
  "opus"` (Gates 0/1 on Opus: a rule-13 deviation, recorded under rule
  14; Gate 0 escalates Gates 2 and 3 to Opus). Release document:
  `releases/R0434_Serial_Quiescence_Gate/R0434_Serial_Quiescence_Gate.md`.
- **Date:** 2026-09-04.
- **Release:** R0434 (RTF-3's third release). Gate 0 record:
  `releases/R0434_Serial_Quiescence_Gate/docs/research_gate0.md` —
  F-SQ1–F-SQ5; F-SRn and ADR-0032's D1–D6 are R0417's.
- **Amends, in place and dated (at Gate 3):** **ADR-0032 D7** (*attempt
  1: B-2* — D6 is the register table; the ordering decision is D7:
  "`ser_tick` with aud/dsk before `derive_ipl`; ordering among the three
  FREE (disjoint state and INTREQ bits …)" — annotated, not changed: the
  freedom between `ser_tick` and its neighbours is untouched by a gate
  that reads only serial fields, and the freedom between the TWO HALVES
  inside `ser_tick` — which lives in the code comment at `ser_tick`,
  "so the order between them is FREE", not in ADR-0032's text — is
  re-verified: each half's flag is re-derived from that half's own
  fields immediately after that half's arc, so the gate adds no
  cross-half read — the opposite of what R0432 found in ADR-0029 D7,
  recorded so the two cases are not confused); the engine header's "can
  run with every DMA channel off" (unchanged and sharpened: the gate is
  keyed on the halves' own state, never on DMACON). No arc, no convention
  (CC-28's sampling phase, m-13's 0 = empty) changes (*attempt 1: C-2* —
  the first draft called the phase convention "C-SR", a name that exists
  nowhere in the register).
- **Governing instruction:** Francesco, Prompt 3 §3.1 — observable
  equivalence argued, every gating scalar invalidated at every write
  that could change the answer.
- **Ground truth:** AHRM node01A1–node01A5, node003D/node003E (via
  R0417's record and ADR-0032); the model's ratified arcs.
  Emu68/WinUAE not consulted.

## Context

`ser_tick` runs the transmitter's and the receiver's arcs every colour
clock. On the reference target the engine, idle, measured 11.8 s of the
idle guest's 140.4 s (87.7 ns/CCK — session 1), and with the audio and
Denise gates in it is essentially the whole remaining gap between the
gated machine (23.5 s) and the floor (12.1 s) (session 2;
`attribution.md` §8.1). The host proxy weighed it at 1.25 ns/CCK — a
70× host→target factor, the largest of any engine — which is why it
ranked last among the gates on the host and first now. The Gate 0
record derives, from the ratified arcs, that a transmitter at rest and a
receiver hunting on an unchanged pin each perform exactly one
idempotent store per colour clock (F-SQ1), that only a SERDAT write and
the RXD seam can end those states (F-SQ2, F-SQ3), and the equivalence
that follows (F-SQ4).

## Decisions

### D1 — State: `ser_quiet`, two bits, reset 0x03

`am_chipset_t` gains `uint8_t ser_quiet`, declared after `den_hist`
beside R0433's flags (the memcmp-prefix suites compare up to
`offsetof(den_hist)`): **bit 0 (TX)** set iff `ser_tsr ==
AM_CHIPSET_SER_TSR_IDLE && ser_dat == 0 && ser_tx_cnt == 0`; **bit 1
(RX)** set iff `ser_rx_cnt == 0 && ser_rx_prev == ser_rxd`. The third
TX term is R0432's lesson applied before a reviewer has to — and it
guards a whole BIT INTERVAL, not one clock (*attempt 1: C-7*): the shift
that brings `ser_tsr` to $0001 reloads `ser_tx_cnt = RATE + 1`, so for
that entire final interval (372 colour clocks at the suite's 9600-baud
SERPER) the first two terms already hold and only the third excludes
quiescence; the rest arc zeroes the count on the clock after it reaches
1 (F-SQ1). Both bits are pure functions of current state,
re-derived at the arc's own site (D2), so — unlike R0433's sprite flag
— each equals its definition at every inter-tick instant: the precedent
is the derived per-CCK scalars of R0410–R0426 and R0432's `aud_quiet`.
Reset and init: 0x03 (`ser_tsr` = $0001, `ser_dat` 0, `ser_tx_cnt` 0,
`ser_rx_cnt` 0, `ser_rxd` = `ser_rx_prev` = 1 — ADR-0032 D1's reset
column), each with its own line.

### D2 — Invalidation and re-derivation

- **The SERDAT write case** (the only writer of `ser_dat` outside the
  arcs and reset — an all-zeros write stores nothing and, by the same
  token, need not clear the bit, but the clear is unconditional because
  a rule with no exception is the one a reader can verify): `ser_quiet
  &= ~1`.
- **The RXD seam `am_chipset_serial_rx`** (the only writer of `ser_rxd`
  outside reset and init; the CPU cannot write it; *attempt 1: B-1* —
  its only clients today are R0417's own suite and the DiagROM/loopback
  harness: the keyboard path does NOT use it, it feeds CIA-A's SP/CNT
  through `am_cia_serial_input`): `ser_quiet &= ~2`. Several
  seam calls between two ticks each clear the bit; the next tick's arc
  compares the final level with `ser_rx_prev`, as the ungated model
  does.
- **In `ser_tick`, immediately after each arc that ran, that half's bit
  is re-derived from its definition** (three compares for TX, two for
  RX) — one line after `ser_tx` and one after `ser_rx`; the arcs are
  untouched. This is the only place a bit is SET.
- **Reset and init** both set 0x03 with their own lines (D1; *attempt
  1: C-8* — init is a required sibling site, R0432's R-7 and R0433's
  R-2).
- **Not invalidated, with the reason (F-SQ1, F-SQ4):** SERPER (the
  interval is read only when a bit is loaded; neither predicate reads
  `ser_per`); ADKCON's UARTBRK (a mask applied in
  `am_chipset_serial_tx` — the TXD observable, ADR-0032 D5 — never in
  the tick; *attempt 1: C-1* corrected the name); INTREQ/INTENA (the
  arcs raise, never read, TBE/RBF); SERDATR reads (they compose from
  state and clear nothing).

### D3 — The tick

```c
static void ser_tick(am_chipset_t *chipset, int *changed)
{
    if (chipset->ser_quiet == 0x03u) {
        return;                         /* at rest AND hunting on an unchanged pin */
    }
    if ((chipset->ser_quiet & 0x01u) == 0u) {
        ser_tx(chipset, changed);
        ser_requiet_tx(chipset);        /* the one place bit 0 is SET */
    }
    if ((chipset->ser_quiet & 0x02u) == 0u) {
        ser_rx(chipset, changed);
        ser_requiet_rx(chipset);        /* the one place bit 1 is SET */
    }
}
```

The order between the halves stays free (the `ser_tick` comment's
statement, re-verified — ADR-0032 D7 governs the engine's order among
its neighbours): each re-derivation reads only its own half's fields.

### D4 — The proof: equivalence at every instant, and the serial-state golden

**The argument (F-SQ4).** For a quiescent TX the ungated clock performs
`ser_tx_cnt = 0` — a no-op by the third term; for a quiescent RX it
performs `ser_rx_prev = ser_rxd` — a no-op by the second term; neither
sets `changed`, raises TBE or RBF, or touches any other field. Every
input of each predicate is written only by the SERDAT case, the seam,
the arcs, reset and init (F-SQ4); the first two clear the bit in the
write itself; the arcs are followed by the re-derivation. Identical
state at every instant.

**The instrument — the serial-state golden** (`tests/machine/frozen/serial_state_<scenario>.golden`,
the R0432/R0433 artifact shape): per colour clock — `cck`, the eleven
ADR-0032 D1 scalars in D1's order, `intreq & 0x0801` (TBE, RBF), the
TXD level `am_chipset_serial_tx` reports, and the IPL. Two-commit
shape: commit 1 the suite with `--generate` and the goldens from the
UNMODIFIED engine (parent = the last pre-edit commit, recorded), commit
2 the gate. Scenarios: R0417's groups 2–7 as scenario functions
(transmit end to end at 9600 baud, UARTBRK, receive end to end in both
LONG modes, OVRUN, the interrupts, the PAL/NTSC timing pair); the loopback harness R0417's group 7 uses (`am_chipset_serial_tx` fed
back into the seam every clock — the seam's heaviest client) as a
scenario (*attempt 1: B-1* — the first draft named "the keyboard
receive path", which never touches this seam); and this release's own: (i)
100 idle frames; (ii) SERDAT written while idle, then $0000, then a
second word before the first finishes; (iii) the last-bit interval — the
TX bit 0 on EVERY clock of the final bit interval after the shifter
reaches $0001 (372 clocks at 9600 baud) and 1 on the clock the rest arc
zeroes the count (*attempt 1: C-7*); (iv) RXD
driven 1→0→1 by two seam calls between one pair of ticks (no character;
the bit clears and re-sets); (v) RXD held 0 (a break) for longer than a
character, then released — one character then silence (ADR-0032's
edge-hunting reason); (vi) SERPER changed and UARTBRK set/cleared while
idle; (vii) a word transmitted with UARTBRK set (the shifter runs, the
pin reads 0).

### D5 — Gate 3 bounds and Gate 4 obligations

**Files:** `include/aminds/am_chipset.h` (the field after `den_hist`;
the engine's description), `src/machine/am_chipset.c` (`ser_tick`, the
two re-derivation helpers, the SERDAT case, `am_chipset_serial_rx`,
reset, init; the engine header's "every DMA channel off" and D6's
"order … FREE" comments annotated, not deleted), a new
`tests/machine/test_serial_quiescence.c` with its generator mode, the
goldens, `CMakeLists.txt`, the release folder, ADR-0032's annotation,
the live register (`CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d, interim);
`src/hal/rpi4/main.c`/`mmu.h` ONLY if the measured `sizeof` changes
(the reviewer measured it with the byte inserted: `am_chipset_t` 8,056
and `am_machine_t` 1,319,000 unchanged — not expected to). **No new
structural script, and the reason (*attempt 1: C-4*, R0433's standard
that "no new check" is a conclusion to justify):** no serial structural
script exists and creating a fourth engine script is new scope (§6.5);
the precedent is R0432, which added a mask with a remote invalidation
site to an engine without a script and pinned the constraint in its
suite instead. The constraint is therefore PINNED IN THE NEW SUITE as a
structural assertion over the source: `ser_quiet` is cleared in exactly
two places (the SERDAT case and `am_chipset_serial_rx`) and set in
exactly four (`am_chipset_init`, `am_chipset_reset`, and the two
re-derivation helpers, both called only from `ser_tick`). **No other
file.** No frozen suite changes — verified by the sweep, every term
checked to match at least once in the file it is for (*attempt 1: C-3*:
two of the first draft's terms matched nothing and would have reported
a clean sweep falsely): `ser_tick`, `ser_quiet`, `at rest`, `hunting`,
`UARTBRK IS NOT HERE`, `every DMA channel off`, `order between them is`
(the comment line-wraps before FREE), and the code patterns
`am_chipset_serial_rx(`, `chipset->ser_rx_prev`, `chipset->ser_tx_cnt`,
`chipset->ser_dat =`; plus, in `tests/`, `every colour clock` (four hits
in `test_serial_uart.c`, each to disposition).

**Obligations:**
1. Goldens from the unmodified engine (commit 1); reproduced byte for
   byte (commit 2); generation deterministic.
2. The invariant, both bits: `bit ⟹ predicate` and `predicate ⟹ bit`
   at every inter-tick instant of every scenario (both bits are pure);
   `ser_quiet == 0x03` directly after `am_chipset_reset`, no clock in
   between, AND after `am_machine_reset` (whose twenty colour clocks
   both halves spend quiescent — *attempt 1: C-5*: the composition path
   every suite uses is the instant the check would otherwise miss).
3. R0417's 111 checks and the full `verify` unchanged and green (the
   keyboard suites are unaffected by construction: they do not call the
   seam — *attempt 1: B-1*).
4. Scenario (iii): the TX bit is 0 on EVERY clock of the final bit
   interval (from the shift to $0001 until the count reaches 1 — 372
   clocks at 9600 baud) and 1 on the clock the rest arc zeroes the
   count (*attempt 1: C-7* — the one-sample form would have killed the
   `ser_tx_cnt == 0` mutation by a single clock).
5. Scenario (iv): two seam calls between two ticks, no character
   started, the RX bit cleared by each call and set again after the
   next tick.
6. Scenario (v): one character then silence — identical golden.
7. The host figure: `timed68k` Release before and after, same session,
   **against the post-R0433 host base measured in that session** (about
   24 ns/CCK — `attribution.md` §4's 62.77 is the pre-gate base and no
   longer applies; *attempt 1: C-6*) — expected ≈ 1 ns/CCK, i.e. ≈ 4%
   of that base, a number labelled as the proxy's; the target figure
   (expected large: session 1's 88 ns/CCK of the ungated 1,042, i.e.
   about half of the gated machine's remaining 85) is owed to RTF-3's
   campaign.
8. **Mutations Gate 3 must catch:** each predicate term dropped (`ser_tx_cnt
   == 0` — scenario iii; `ser_dat == 0` — scenario ii; `ser_rx_prev ==
   ser_rxd` — scenario iv; `ser_rx_cnt == 0` — any receive); the SERDAT
   clear removed (a word never sent); the seam clear removed (a
   character never received — scenarios iv, v and R0417's receive group
   through the seam; *attempt 1: B-1*); the re-derivation placed
   before the arc; the early return keyed on `ser_quiet != 0` instead of
   `== 0x03` (one half frozen); reset or init leaving a bit 0 (the
   direct post-reset check); the HAL figure edited without measuring.

## Alternatives considered and rejected

- **(A) Gate on "no serial traffic expected" (e.g. INTENA's serial bits
  clear).** Rejected: a program may poll SERDATR without interrupts
  (DiagROM does, ADR-0032 D2's polling contract) and the receiver must
  catch a start edge whatever INTENA holds.
- **(B) One bit for both halves.** Rejected: the keyboard bridge drives
  the seam while the transmitter is at rest (and DiagROM transmits while
  nothing is received); two bits let the idle half stay gated.
- **(C) Gate the receiver on `ser_rx_cnt == 0` alone.** Rejected: the
  hunt writes `ser_rx_prev` every clock; without the equality term a
  pin change between ticks would be missed until the next tick that
  happened to run the arc — the R0432 B-1 class, caught here at Gate 1.
- **(D) Re-derive at the line boundary (R0433's sprite shape).**
  Rejected: the arcs run only when their half is not quiescent, so
  re-deriving right after them costs nothing on an idle machine and
  keeps both bits pure.
- **(E) Do nothing: the host says 2%.** Rejected: the target says 8% of
  the ungated machine and about half of the gated machine's remaining
  idle cost (`attribution.md` §8.1).

## Consequences

- An idle serial engine costs one load and one compare per colour
  clock; a transmitting or receiving half costs what it did plus two or
  three compares per clock.
- ADR-0032 D6's "order between the halves is free" is re-verified and
  kept; the engine header's "every DMA channel off" stays true.
- One byte, expected in tail padding; the HAL figure measured, not
  predicted.
- The serial-state golden joins the audio and Denise goldens under
  `tests/machine/frozen/`.
- The ungated-engine pattern's third and last measurable instance is
  closed; what remains per clock is the floor (CPU, memory, bus, clock,
  CIAs, POT) and the gated engines' entry costs.
- Live-register rows at the freeze: "R0434 — target figure owed" on
  the RTF-3 campaign row; no convention.

## Future implications

- Next-event scheduling (E1) would consume `ser_quiet` as "the UART has
  no next event".
- If a later measurement shows the CIA E-tick or the POT stage above
  the noise, the same shape applies to them.
