# ADR-0043 — The serial quiescence gate: skipping a transmitter at rest and a receiver hunting on an unchanged pin

- **Status:** **Proposed** (Gate 1 draft, 2026-09-04). Blind Gate 2
  review pending. **Model, read from the settings files:** project
  `.claude/settings.json` — `permissions` only; user file — `"model":
  "opus"` (Gates 0/1 on Opus: a rule-13 deviation, recorded under rule
  14; Gate 0 escalates Gates 2 and 3 to Opus). Release document:
  `releases/R0434_Serial_Quiescence_Gate/R0434_Serial_Quiescence_Gate.md`.
- **Date:** 2026-09-04.
- **Release:** R0434 (RTF-3's third release). Gate 0 record:
  `releases/R0434_Serial_Quiescence_Gate/docs/research_gate0.md` —
  F-SQ1–F-SQ5; F-SRn and ADR-0032's D1–D6 are R0417's.
- **Amends, in place and dated (at Gate 3):** **ADR-0032** D6 (the
  tick: "two halves that share a register pair and nothing else, so the
  order between them is FREE" — still true, and STATED as re-verified:
  each half's flag is re-derived from that half's own fields
  immediately after that half's arc, so the gate adds no cross-half
  read — the opposite of what R0432 found in ADR-0029 D7, recorded so
  the two cases are not confused); the engine header's "can run with
  every DMA channel off" (unchanged and sharpened: the gate is keyed on
  the halves' own state, never on DMACON). No arc, no convention
  (C-SR's phase, m-13's 0 = empty) changes.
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
TX term is R0432's lesson applied before a reviewer has to: the last
bit's exit leaves `ser_tx_cnt` at 1 for one clock and the rest arc
zeroes it (F-SQ1). Both bits are pure functions of current state,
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
  outside reset; the CPU cannot write it): `ser_quiet &= ~2`. Several
  seam calls between two ticks each clear the bit; the next tick's arc
  compares the final level with `ser_rx_prev`, as the ungated model
  does.
- **In `ser_tick`, immediately after each arc that ran, that half's bit
  is re-derived from its definition** (three compares for TX, two for
  RX) — one line after `ser_tx` and one after `ser_rx`; the arcs are
  untouched. This is the only place a bit is SET.
- **Not invalidated, with the reason (F-SQ1, F-SQ4):** SERPER (the
  interval is read only when a bit is loaded; neither predicate reads
  `ser_per`); ADKCON's UARTBRK (a mask applied in
  `am_chipset_serial_tx_level`, never in the tick); INTREQ/INTENA (the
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

The order between the halves stays free (ADR-0032 D6): each
re-derivation reads only its own half's fields.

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
TXD level `am_chipset_serial_tx_level` reports, and the IPL. Two-commit
shape: commit 1 the suite with `--generate` and the goldens from the
UNMODIFIED engine (parent = the last pre-edit commit, recorded), commit
2 the gate. Scenarios: R0417's groups 2–7 as scenario functions
(transmit end to end at 9600 baud, UARTBRK, receive end to end in both
LONG modes, OVRUN, the interrupts, the PAL/NTSC timing pair); the
keyboard receive path's byte delivery through the seam (R0420's driver,
as a scenario, not by modifying its suite); and this release's own: (i)
100 idle frames; (ii) SERDAT written while idle, then $0000, then a
second word before the first finishes; (iii) the last-bit exit — the
clock where `ser_tx_cnt` goes 1 → 0 and the TX bit 0 → 1; (iv) RXD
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
(one more byte after `den_hist`; R0433 measured seven bytes of tail
padding before its two, so five remain — not expected to). **No other
file.** No frozen suite changes — verified by the sweep: `ser_tick`,
`ser_quiet`, `at rest`, `hunting`, `every colour clock`, `UARTBRK IS
NOT HERE`, `every DMA channel off`, `order between them is FREE`, and
the code patterns `am_chipset_serial_rx(`, `chipset->ser_rx_prev`,
`chipset->ser_tx_cnt`, `chipset->ser_dat =`.

**Obligations:**
1. Goldens from the unmodified engine (commit 1); reproduced byte for
   byte (commit 2); generation deterministic.
2. The invariant, both bits: `bit ⟹ predicate` and `predicate ⟹ bit`
   at every inter-tick instant of every scenario (both bits are pure);
   `ser_quiet == 0x03` directly after `am_chipset_reset`, no clock in
   between.
3. R0417's 111 checks, the R0419/R0420 keyboard suites and the full
   `verify` unchanged and green.
4. Scenario (iii): the TX bit is 0 on the clock the last stop bit's
   count reaches 1 and 1 on the next.
5. Scenario (iv): two seam calls between two ticks, no character
   started, the RX bit cleared by each call and set again after the
   next tick.
6. Scenario (v): one character then silence — identical golden.
7. The host figure: `timed68k` Release before and after, same session
   — expected ≈ 1 ns/CCK, a small number labelled as the proxy's; the
   target figure (expected large: session 1's 88 ns/CCK) is owed to
   RTF-3's campaign.
8. **Mutations Gate 3 must catch:** each predicate term dropped (`ser_tx_cnt
   == 0` — scenario iii; `ser_dat == 0` — scenario ii; `ser_rx_prev ==
   ser_rxd` — scenario iv; `ser_rx_cnt == 0` — any receive); the SERDAT
   clear removed (a word never sent); the seam clear removed (a
   character never received — R0420's path); the re-derivation placed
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
  pin change between ticks would be missed for one clock — the R0432
  B-1 class, caught here at Gate 1.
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
