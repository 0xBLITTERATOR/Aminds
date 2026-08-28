# ADR-0032 — The Serial UART

- **Status:** **Proposed** (2026-08-28). R0417, the Paula phase's
  third release.
- **Ground truth:** R0417's record F-SR1…F-SR6 (65-node union,
  corrected tools); R0407's backbone; R0416's seam precedent;
  R0415's DiagROM evaluation (ratified by execution of its prompt).

## Context

Paula's UART is the model's first BIT-SERIAL machinery: no DMA, no
grid slots, no arbiter surface — a CPU-driven device whose timing
is the SERPER counter (N+1 colour clocks per bit) and whose pins
(RXD/TXD) are the model's first character-stream boundary to the
outside world. It is also the release that unlocks R0415's DiagROM
slice: the first external-oracle run of the whole chipset.

## Decisions

1. **State (in `am_chipset_t`, all reset 0, lines explicit):**
   `ser_per` u16 (SERPER raw: LONG 15, RATE 14-0); `ser_dat` u16
   (the TX buffer; 0 = empty — sourced: an all-zeros write starts
   nothing, F-SR2, so zero IS the empty sentinel, stated);
   `ser_tsr` u16 (the TX shift register) + `ser_tx_cnt` u16 (the
   per-bit CCK countdown) + `ser_tx_started` u8; `ser_rsr` u16
   (the RX shift register) + `ser_rx_cnt` u16 + `ser_rx_nbits` u8;
   `ser_datr` u16 (the received word: STP/STP-DB8/DB7-0); `ser_rxd`
   u8 (the live pin level, idle 1); `ser_ovrun` u8. TWELVE scalars.
2. **TX (F-SR2, the machine):** a nonzero SERDAT write loads
   `ser_dat`; when `ser_tsr` is idle, the word moves to it (start
   bit prepended mechanically), `ser_dat := 0`, **TBE (INTREQ
   bit 0) raised at the move** — SERDATR.TBE is the LEVEL
   (`ser_dat == 0`), the interrupt the EDGE (SRC-8's
   reconciliation, F-SR4). Bits shift LSB-first, one per
   (RATE+1) CCK; **TSRE = the shift register holds only the
   final 1** (the source's own idle rule — no bit counter needed
   for TX: the data's own 1s carry it); a new nonzero load
   restarts. **UARTBRK (ADKCON bit 11, its owner): while set, TXD
   is held 0** regardless of the shifter.
3. **RX (F-SR3):** the RXD seam is **BIT-LEVEL (F-SR6's evidence
   adopted):** `am_chipset_serial_rx(chipset, level)` sets the
   live pin (SERDATR.RXD reads it — the direct bit test works);
   the receiver watches for the start edge (1→0), samples mid-bit
   every (RATE+1) CCK, collects 8/9 bits (LONG) + the stop; on
   completion `ser_datr` loads, **RBF (INTREQ bit 11) raised**;
   if INTREQ.RBF is still set at the NEXT completed character,
   **OVRUN sets** (one character time, the source's own window);
   OVRUN clears when INTREQ bit 11 is cleared (the write-path
   observes the clear — the R0407 backbone's own SET/CLR route).
4. **TX observable:** `am_chipset_serial_tx(chipset)` returns the
   live TXD level (the seam's read side); a bench/tools consumer
   samples it — or, for byte convenience, the tools layer decodes
   the bit stream (the HOST BRIDGE is tools-side, never model
   state — §14.2: the model has pins, the harness has bytes).
5. **Registers:** SERDAT $030 W (the machine event), SERDATR $018
   R (composed live: OVRUN|RBF|TBE|TSRE|RXD|the word — a PLAIN
   read select, no side effect: clearing is INTREQ's, node01A3),
   SERPER $032 W (direct store). Three rows in the one table;
   ADKCON bit 11 consumed.
6. **No DMA, no slots, no arbiter/trace/bus change** — the UART
   never touches storage (structural: it has no pointer). The
   engine (`ser_tick`) sits with `aud_tick`/`dsk_tick` before
   `derive_ipl` (it raises TBE/RBF; the same D7 reasoning);
   ordering among the three free (disjoint state and INTREQ
   bits — stated per §16.4). Register writes seen at N+1.
7. **The DiagROM instrument (R0415's adoption, scoped):**
   `tools/fetch_diagrom.sh` (official binary, gitignored — the
   SingleStepTests shape, MANDATORY under its license) + a
   tools-side harness: `am_memory_load_rom` + reset + run + TX
   bit-stream decode at the harness. NOT in `verify` (like
   MCL68/the corpus: run when available). Its first run's findings
   feed future releases; the AI-authorship boundary stands (any
   DiagROM defect is FRANCESCO'S to report, never AI-drafted).
8. **Deferred, named:** RS232 pinout/handshake lines (physical,
   out of scope); the CIA SDR keyboard serial (the CIA deferred
   list's); baud tolerance analysis (DiagROM's 373 vs the
   manual's 371 for 9600 — a real-hardware tolerance note,
   recorded, no model impact: the model is exact at N+1).

## Alternatives rejected

- **(A) Word-granular seam (CC-25's shape)** — rejected (F-SR6):
  it erases RXD's direct bit test and UARTBRK's observable; the
  UART's own semantics (TSRE's shifted-out-1 rule, the start-edge
  watch) are bit-level.
- **(B) Host bridge as model state** — rejected: §14.2 — the
  model has pins; bytes are the harness's decode.
- **(C) A TX bit counter** — rejected: the source's own idle rule
  (the final 1) makes the data self-terminating; a counter would
  be a second spelling of the same information.
- **(D) SERDATR as READ_EFFECT** — rejected: node01A3 is explicit
  that clearing is INTREQ's job; the read has no side effect.

## Consequences

- Blast radius: 12 scalars, 3 decode rows, ADKCON bit 11
  consumption, `ser_tick` + call, the two seam entries. The
  THIRTEEN machine_state_equal call sites cover the state
  automatically; test_serial_uart's becomes the fourteenth.
- No existing suite touches $018/$030/$032 (to be verified by the
  select sweep at Gate 3, the B-5 lesson — reads AND writes).
- Rows at freeze: SRC-8 (TBE mirror wording), the 371-vs-373
  tolerance note, the CIA-SDR deferral pointer, the seam-as-
  future-host-bridge note (the R0416 M-3 lesson: a SEAM, not a
  contract).
- Gate 2 before freeze; Gate 3 Opus per rule 13 (bit-serial
  timing, a new engine class).

## Future implications

- The host bridge (bare-metal serial console ↔ the modeled TXD)
  is the audio-output-era work's sibling; the seam is where it
  plugs, without re-deciding the UART.
- DiagROM's menu (RX side) becomes drivable the same way once a
  harness feeds `am_chipset_serial_rx`.
