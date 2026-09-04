# R0434 (Serial quiescence gate) — Gate 0 research record

**Status:** COMPLETE 2026-09-04. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Real-Time
Fidelity Recovery, RTF-3 — its third release, opened on the second
target session's finding (`research/RealTime_Fidelity_Recovery/attribution.md`
§8.1): with the audio and Denise gates in, the gated machine runs the
idle guest in 23.5 s against a floor of 12.1 s, and the ungated serial
engine alone measured 11.8 s (88 ns/CCK) in session 1 — essentially the
whole remaining idle gap. **Model in force, read from the settings
files:** project `.claude/settings.json` — `permissions` only; user
file — `"model": "opus"` (Gates 0/1 on Opus: a rule-13 deviation,
recorded under rule 14).

## Scope researched

What the serial engine does per colour clock when nothing is being
sent or received: the transmitter's rest arc and the receiver's
hunting arc, what each consumes and produces, which events can start a
transmission or a reception, and therefore the exact condition under
which the per-clock evaluation can be skipped with no observable
difference at any instant — the same shape as R0432 (ADR-0041) and
R0433 (ADR-0042), with the lessons those two Gate 2s left: the predicate
must include every equality the idle arc would restore (R0432 B-1), and
a re-derivation placed anywhere but at the arc's own site is a
liveness question to be stated (R0433 C-3).

## Sources, two families

- **Historical:** the AHRM's chapter 8 serial section and Appendix A —
  node01A1 (SERPER: "N+1 color clocks occur between samples of the
  state of the input pin (for receive) or between transmissions of
  output bits (for transmit)"), node01A2 (the receiver "expects to see
  one start bit, eight or nine data bits, and at least one stop bit"),
  node01A3 (SERDATR: TBE, TSRE, RBF, RXD, OVRUN), node01A4 ("Immediately
  after you write the data into this register, the system will begin
  the transmission"), node01A5, node003D/node003E (the register
  summaries), node0012 (UARTBRK) — all sourced at R0417 as F-SR1–F-SR5
  and transcribed into ADR-0032's decisions, which are the model's
  normative spelling.
- **Model:** `ser_tick`, `ser_tx`, `ser_rx`, `ser_bit_interval`, the
  SERDAT/SERPER/ADKCON write cases, `am_chipset_serial_rx` (the RXD
  seam — whose only clients are R0417's suite and its loopback harness:
  the keyboard path feeds CIA-A through `am_cia_serial_input` and never
  touches it; *Gate 2 attempt 1, B-1*), `am_chipset_serial_tx` (the TXD
  observable, ADR-0032 D5), reset and init; `tests/machine/test_serial_uart.c`
  (R0417's 111 checks).
- **Measurement:** target, session 1: NO_SERIAL saved 11.82 s / 87.7
  ns/CCK of BASE's 140.4 s; with the two gates in (session 2), 23.5 s
  against a 12.1 s floor. Host proxy: 1.25 ns/CCK of 62.77 — the host
  under-weighed this engine by a factor of ~70 against the target
  (`attribution.md` §7.3), which is why it ranked fifth on the host and
  first now.

## The sweep (A-i)

Corpus: the 745-node mirror. Pattern, case-insensitive:
`SERDATR|SERDAT|SERPER|TSRE|TBE|RBF|start bit|stop bit|UARTBRK|RXD|TXD`.
**42 of 745 nodes** have hits; the terms are short and the pattern is
deliberately wide, so most hits are other subsystems' — dispositioned
below by the term that matched. A-iv-quater: the chapter's figures
(8-12 "transmit data" per ADR-0032 D1) were opened at R0417; this
release changes no arc and re-opens none. A-iv-bis: Python `re` on the
flattened corpus.

| node | matched terms | disposition |
|---|---|---|
| node003D | SERDAT, SERDATR, TBE, TSRE, RBF, RXD, STOP BIT | **USED** — F-SQ1 (the register summary: TSRE/TBE/RBF/RXD definitions; "Reset by loading into buffer") |
| node003E | SERPER | **USED** — F-SQ1 (RATE, LONG) |
| node01A1 | SERPER | **USED** — F-SQ2 (the interval rule) |
| node01A2 | SERPER, START BIT, STOP BIT | **USED** — F-SQ3 (what the receiver expects) |
| node01A3 | SERDAT, SERDATR, TBE, TSRE, RBF, RXD, UARTBRK, STOP BIT | **USED** — F-SQ1, F-SQ4 (RXD is the live pin; the interrupt bits) |
| node01A4 | SERDAT, TBE, TSRE, START/STOP BIT | **USED** — F-SQ4 (transmission begins on the SERDAT write) |
| node01A5 | SERDAT, START/STOP BIT | CONSULTED — the word's layout (F-SR5 at R0417) |
| node0012 | UARTBRK, TXD | CONSULTED — UARTBRK is a mask on the pin (ADR-0032 D2) |
| node0011, node0060, node01AD, node023F, node024B, node0278, node027F, node0285 | index / summary rows | CONSULTED — indexes |
| node0036, node016E, node016F | RBF, TBE | CONSULTED — INTENA/INTREQ bit names (R0407/R0417) |
| node00F5, node0106, node0107, node023D | RXD, TXD | CONSULTED — connector pins and electrical timing (Appendix E/J); no engine fact |
| node01AC | SERDAT, SERDATR, SERPER, RXD | CONSULTED — hw_examples.i equates |
| node001E, node011B, node0129 | TXD ("BLTxDAT"), START BIT (line mode) | FALSE POSITIVE — blitter |
| node0040, node00BA, node00BB, node00C7, node00C8 | RXD ("SPRxDATA"), START/STOP BIT (sprite words) | FALSE POSITIVE — sprites |
| node00A8, node00AA | STOP BIT, START BIT | FALSE POSITIVE — ECS display/blits |
| node00FB, node0110, node0111, node01A9, node01AA, node01AB | RXD ("RXD" inside disk-connector pin names) | FALSE POSITIVE — disk connector |
| node0137 | START BIT | FALSE POSITIVE — CIA timer control |
| node018B | START BIT | FALSE POSITIVE — controller port |

## Findings

### F-SQ1 — The transmitter's rest and the receiver's hunt, from the ratified model (ADR-0032 D1–D3)

TX per colour clock (`ser_tx`): if `ser_tx_cnt > 1` count down and
return (inside a bit interval); else if the shift register is not the
idle posture (`ser_tsr != $0001`) shift one bit and reload the count;
else if `ser_dat == 0` set `ser_tx_cnt = 0` and return ("nothing to
send — at rest"); else move the buffer into the shifter with the start
bit prepended, clear the buffer, reload the count, raise TBE. So **at
rest — `ser_tsr == $0001`, `ser_dat == 0` — the whole per-clock effect
is `ser_tx_cnt = 0`**, a no-op once `ser_tx_cnt` is already 0 (it is 0
one clock after the last stop bit: the count reaches 1, the idle arc
sets it 0). R0432's lesson applies literally: the predicate must
include `ser_tx_cnt == 0`, because the shift that brings the shifter to
$0001 reloads the count to RATE + 1, and for that whole final bit
interval — 372 clocks at 9600 baud — the first two terms hold while the
count runs down; the rest arc zeroes it on the clock after it reaches 1
(*Gate 2 attempt 1, C-7* corrected "for one clock").

RX per colour clock (`ser_rx`): with `ser_rx_cnt == 0` (hunting), read
the pin level; if the previous sample was 1 and the level is 0, a start
edge — arm the receiver (`ser_rsr = 0`, `ser_rx_nbits = 0`,
`ser_rx_cnt = 3·(RATE+1)/2`, CC-28's phase convention); then
`ser_rx_prev = level` and return. So **while hunting with the pin
unchanged — `ser_rx_prev == ser_rxd` — the whole per-clock effect is
`ser_rx_prev = ser_rxd`**, a no-op. The interval and the data-bit count
are computed at the top of the function on every clock and consumed only
below the hunt (they are pure of `ser_per`).

Neither idle arc sets `changed`, raises an interrupt, or makes a bus
cycle. Under UARTBRK the pin is masked at the TXD DERIVATION
(`am_chipset_serial_tx`), not in the tick — ADR-0032 D2's "a mask
on the pin, never a stop of the shifter".

### F-SQ2 — What can start a transmission (node01A4, verbatim)

"Immediately after you write the data into this register, the system
will begin the transmission at the baud rate you selected." A SERDAT
write, and nothing else: the model's SERDAT case stores `ser_dat` (an
all-zeros write does nothing — ADR-0032 m-13); the next tick's arc
performs the move. SERPER changes the interval consumed at the next
load; ADKCON's UARTBRK masks the pin; neither starts anything.

### F-SQ3 — What can start a reception (node01A2, node01A1)

"The receive circuitry expects to see one start bit" — the 1→0 edge on
the input pin, sampled every colour clock while hunting (node01A1: the
interval rule governs the samples AFTER the start). The pin is the
seam `am_chipset_serial_rx(chipset, level)`, which sets `ser_rxd` and
"raises nothing and adds no derivation point" (ADR-0032 D3). It is the
only writer of `ser_rxd` outside reset; the CPU cannot write it
(SERDATR's RXD bit READS it). So the only event that can end the
receiver's quiescence is a seam call that changes the level — and the
tick after it sees `ser_rx_prev != ser_rxd`.

### F-SQ4 — The observable-equivalence argument

Define **TX quiescent** iff `ser_tsr == $0001 && ser_dat == 0 &&
ser_tx_cnt == 0`; **RX quiescent** iff `ser_rx_cnt == 0 && ser_rx_prev
== ser_rxd`. For a quiescent half the ungated model's colour clock
performs, respectively, `ser_tx_cnt = 0` (a no-op by the third term)
and `ser_rx_prev = ser_rxd` (a no-op by the second term) and nothing
else (F-SQ1). The inputs of each predicate are written only by: the
SERDAT case (`ser_dat`); the seam (`ser_rxd`); the arcs themselves
(`ser_tsr`, `ser_tx_cnt`, `ser_rx_cnt`, `ser_rx_prev`); reset and init.
Therefore: clear the TX flag at the SERDAT write and the RX flag at the
seam; re-derive each flag from its definition immediately after its arc
runs; and the gated and ungated models hold identical state at every
instant. SERPER and ADKCON writes need no invalidation: neither
predicate reads `ser_per` or `adkcon`, and the ungated idle arcs
consume neither (F-SQ1). Multiple seam calls between two ticks (the
input bridge delivers bytes as they arrive) each clear the flag; the
next tick's single arc compares the final level with `ser_rx_prev`,
exactly as the ungated model would.

### F-SQ5 — What the corpus does NOT say, and is not needed

Nothing here is a hardware question; the gate is a statement about the
model's own ratified arcs (as R0433's F-DQ5). No convention is
proposed; CC-28 (the sampling phase) and ADR-0032's m-13 (0 = empty) are
consumed unchanged.

## Dependency analysis — model policy

The change is inside one engine's per-CCK evaluation, the third
instance of the ungated-engine pattern the dossier named and the last
one above the noise on the target. **Opus for Gates 2 and 3** — the
same escalation and for the same reason as R0432; the two previous
gates' Gate 2s each found a real defect in a predicate this small.

## What the ADR must decide

D1 the mask (`ser_quiet`, two bits, declared after `den_hist` with
R0433's flags; reset 0x03 — tsr idle, buffer 0, counts 0, pin and
previous sample both MARK); D2 invalidation (SERDAT case → TX bit;
seam → RX bit; each arc followed by its re-derivation inside
`ser_tick`; reset and init); D3 the tick; D4 the serial-state golden
(the eleven ADR-0032 D1 scalars, INTREQ's TBE/RBF bits, the derived TXD
level, `am_chipset_ipl`, per colour clock; scenarios from R0417's
groups 2–7 plus this release's own: SERDAT written while idle; RXD
driven 1→0→1 between two ticks; the last-bit exit (`ser_tx_cnt` 1 → 0);
SERPER changed while idle; UARTBRK set and cleared while idle; a break
looped back; 100 idle frames); D5 bounds, sweep terms (`ser_tick`,
`ser_quiet`, `at rest`, `hunting`, `UARTBRK IS NOT HERE`, `every DMA
channel off`, `order between them is`, `am_chipset_serial_rx(`,
`ser_rx_prev`, `ser_tx_cnt`, each verified to match in its file),
obligations and mutations (each term dropped; the re-derivation before
the arc; the seam clear removed; the SERDAT clear removed; reset/init
leaving a bit 0 — with a direct post-reset check).
