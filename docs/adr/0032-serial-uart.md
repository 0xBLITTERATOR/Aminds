# ADR-0032 — The Serial UART

- **Status:** **RATIFIED by Francesco, in writing, 2026-08-28**
  ("Ratifico ADR-0032, TX+RX confermato" — the TX-only override
  explicitly declined by him, closing the scope question).
  Previously: Accepted subject to ratification (2026-08-28,
  revision 3 + the attempt-3 condition pass, flattened-sweep-
  verified zero survivors). Attempt 2
  FAILED revision 2 on B-15 (the research record never opened —
  three repairs unlanded there), B-16 (the design's three retired
  copies) and B-17 (the DiagROM claim naming the wrong bit), with
  M-18…M-21/m-22…m-27 — all applied as revision 3 (the record
  opened and git-proven; the DiagROM correction verified exact
  against its sources; M-18's move condition unbound). Attempt 3
  returned PASS WITH CONDITIONS (B-28 the release doc's one
  surviving copy; the revision labels; four one-liners — applied,
  flattened-sweep-verified). Revision 1
  FAILED Gate 2 on four blockers (report archived): B-1 SERDATR
  bit 8 INVERTED between the two sources (→ SRC-9, ch. 8 winning
  on three grounds — including Appendix A contradicting its OWN
  transmit diagram four lines above); B-2 the TSRE paraphrase
  dropped the source's POSITION clause and corrupted the $00
  character (walked mechanically by the reviewer); B-3 two reset
  values wrong against the sources' own idle pictures; B-4 the
  state table did not close. Rev 2 applies all of it plus
  M-5…M-9/m-10…m-14. **The reviewer's TX-only re-scope option was
  DECLINED by the orchestrating session** (recorded in the release
  document with reasons; Francesco may override). R0417, the Paula
  phase's third release.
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

1. **State (in `am_chipset_t`) — ELEVEN scalars, the table CLOSED
   (B-4; the count computed from the list; rev 1's `ser_tx_started`
   DELETED — it had no stated meaning, R0416's M-4 shape):**
   | scalar | type | reset | role |
   |---|---|---|---|
   | `ser_per` | u16 | 0 | SERPER raw (LONG 15, RATE 14-0) |
   | `ser_dat` | u16 | 0 | the TX buffer; **0 = empty is a CONVENTION (m-13)** — node01A5's all-zeros-starts-nothing is about transmission, not encoding; behaviorally indistinguishable, labelled |
   | `ser_tsr` | u16 | **$0001** | the TX shift register — **reset to the idle posture, Figure 8-12's own picture** ("all zeros from last shift" + the one bit); start bit encoded by PREPEND: on move, `ser_tsr := (word << 1)` (LSB 0 = the start bit, transmitted first) — no phase flag needed |
   | `ser_tx_cnt` | u16 | 0 | per-bit CCK countdown (RATE+1) |
   | `ser_rsr` | u16 | 0 | the RX shift register |
   | `ser_rx_cnt` | u16 | 0 | RX bit-interval countdown |
   | `ser_rx_nbits` | u8 | 0 | bits collected this character |
   | `ser_datr` | u16 | 0 | the received word (composition per SRC-9) |
   | `ser_rxd` | u8 | **1** | the live pin level — **idle is MARK (B-3a)**; the seam sets it |
   | `ser_rx_prev` | u8 | 1 | the pin's previous per-CCK sample — **the start-EDGE detector's memory (B-4): edge-hunting chosen over level-hunting** because a sustained break (UARTBRK looped back) must yield ONE character then silence, not an endless stream of $00 |
   | `ser_ovrun` | u8 | 0 | the overrun latch |
   Reset lines explicit (field-by-field, the house pattern — a
   nonzero reset has the CIA $FFFF precedent).

2. **TX (F-SR2, the machine — B-2/B-3 repaired):** a nonzero
   SERDAT write loads `ser_dat` (an all-zeros write does nothing
   AND raises no TBE edge — m-13, stated); **when `ser_tsr == 0x0001` — the SHIFTER half ALONE (M-18:
   rev 2 bound "idle" to two predicates, and the full-predicate
   reading deadlocks TX since a pending word makes it false)** —
   the word moves AT THE BIT BOUNDARY, the load REPLACING the
   shift (`ser_tsr := ser_dat << 1` — shifting first would emit a
   phantom start bit; loading a boundary early would truncate the
   stop bit); from the stopped state the SERDAT write itself
   restarts the bit counter. Then `ser_dat := 0`,
   **TBE (INTREQ bit 0) raised at the move** (the edge; SERDATR's
   bit 13 is the LEVEL `ser_dat == 0` — SRC-8, resolved below).
   Bits shift out LSB-first, one per (RATE+1) CCK. **TSRE,
   transcribed LITERALLY (B-2): the predicate is
   `(ser_tsr == 0x0001) && (ser_dat == 0)`** — "a 1 bit present in
   the BIT-SHIFTED-OUT POSITION and the rest zeros" (node01A4,
   the position clause kept: `== 0x0001`, never popcount) **AND
   the buffer empty** (node01A3: "after BOTH the word currently in
   the shift register AND the word placed into SERDAT have been
   transmitted"; node003D: "Reset by loading into buffer" — two
   convergent sources, B-3c). **Evaluated BEFORE each shift**
   (B-2's order clause: check-after runs away forever on the legal
   write $0001; check-before terminates every word — executed by
   the reviewer). At reset the predicate reads 1 — grounded on node003D ("Reset
   by loading into buffer") and node01A3's idle wording (B-3b).
   **DiagROM's actual polling loop waits on TBE (bit 13), not
   TSRE — `btst #5,$dff018` at earlystart.s:1051/1081 is a BYTE
   read of the high lane, bit 5 = word bit 13, DiagROM's own C
   comment agreeing (B-17's correction; rev 2 promoted attempt
   1's hazard into a fact with the wrong bit) — and TBE reads 1
   at reset through D4's SRC-8 resolution: under App A's losing
   mirror reading, DumpSerial would time out 40 times and latch
   its own serial output OFF (.onetoomany, bit 31) — the decisive
   external corroboration, recorded in F-SR4.**
   Worked anchors, from the reviewer's own walk: $01AB = 10 bit
   times; $03AB (two stop bits) = 11; **$0100 (the byte $00) = 10
   — the case rev 1's paraphrase truncated to 2**. **UARTBRK
   (ADKCON bit 11, its owner): TXD held 0 while set — a MASK on
   the pin, not a stop of the shifter** (both sources' wording);
   release resumes the shifter's level. **LONG affects RECEIVE
   ONLY (m-14c): transmit length is set purely by the stop bit's
   position.**

3. **RX (F-SR3 — B-1/B-4/M-5/M-6 repaired):** the seam
   `am_chipset_serial_rx(chipset, level)` sets `ser_rxd` (the
   live pin; SERDATR.RXD reads it; **the seam raises nothing and
   adds NO derivation point** — unlike `am_chipset_disk_input`,
   which derives; RBF is raised inside `ser_tick`, feeding
   `changed` — m-14d). The receiver, per CCK while hunting:
   sample; a 1→0 edge against `ser_rx_prev` starts a character;
   **CC-28 — the sampling PHASE is a CONVENTION (M-6: "mid-bit"
   appears NOWHERE in the corpus; node01A1 gives only the
   INTERVAL "N+1 color clocks between samples"): the first data
   sample is taken floor(3·(RATE+1)/2) CCK after the edge (the
   start bit's span + half a bit, floor for odd intervals), then
   every (RATE+1)** — trigger: hardware evidence or a primary
   source on the phase; owner: the milestone release flow.
   Collect 8 (LONG=0) or 9 (LONG=1) data bits LSB-first, then
   sample the stop bit; **the stop bit is SAMPLED AND STORED,
   NEVER CHECKED (m-14b): SERDATR has no framing-error bit — the
   register cannot report what node01A2's "expects" invites**.
   **SRC-9 — the composition (B-1, ch. 8's Table 8-9 winning
   over App A on three grounds: coherence with its own bit 9;
   App A contradicting its own transmit diagram; App A's gloss
   yielding two stop bits and eight data bits in LONG mode,
   contradicting LONG's definition):** LONG=0: DB7-0 at bits 7-0,
   STP at bit 8, bit 9 reads 0 (conventional, the placeholder precedent — m-32); LONG=1: DB7-0 at 7-0, DB8 at 8,
   STP at 9. **Bits 10 and the mode-unused positions read 0 — CONVENTIONAL,
   the window-placeholder precedent (m-14a/m-32), not a Table 8-9
   transcription.**
   On completion `ser_datr` loads and **RBF (INTREQ bit 11)
   raises. OVRUN (M-5, the mechanism LABELLED AS INFERENCE): sets
   when a character COMPLETES while INTREQ bit 11 is still
   pending** — the manual's "up to one full character-receive
   time (8 to 10 bit times; 11 at LONG)" is this rule's
   back-to-back worst case, not a separate timer. **The overrun
   character LOADS `ser_datr` (the overwrite DECIDED): the new
   word is present, the unread one destroyed** — "another byte of
   data was received before the previous byte was picked up",
   rendered deterministically; the choice conventional — **CC-29's own row (M-19)**. OVRUN clears when **INTREQ bit 11 specifically**
   is cleared (m-14e: the shared SET/CLR tail's first engine-state
   write, keyed on that bit alone — §16.3, named).

4. **SERDATR's exact composition (SRC-8 RESOLVED with a winner —
   M-9; rev 1's open residual retired):** bit 15 = `ser_ovrun`
   (its own latch — ch. 8 calls it a "mirror" of an INTREQ bit
   that DOES NOT EXIST in node0036's table: the word is loose on
   both sides, recorded); bit 14 = INTREQ bit 11 (a TRUE mirror,
   both sources agree); **bit 13 = the LEVEL `ser_dat == 0` —
   NOT INTREQ bit 0** (ch. 8 wins: its parenthetical carries the
   reason and the corroborating sentence "this is also true when
   the buffer is empty"; the decisive observable: clear INTREQ
   bit 0 without writing SERDAT and TBE still reads 1); bit 12 =
   the TSRE predicate (D2); bit 11 = `ser_rxd` live; bits 9-0 per
   SRC-9. A PLAIN read select (no side effect — node01A3's own
   "you must reset INTF_RBF in INTREQ" only makes sense if the
   read clears nothing). *(node01A3's bit-13 entry beginning
   "When bit 14 is a 1…" is the manual's own typo — recorded so
   nobody later "discovers" RBF gating TBE.)*

5. **TX observable (m-11):** `am_chipset_serial_tx(chipset)`
   returns the live TXD level; **the consumer polls once per CCK,
   after the tick, and TXD is stable across the whole bit
   interval** — at RATE=0 (1 CCK/bit) the phase contract is what
   makes the single sample per bit well-defined. The byte decode
   is tools-side (§14.2), and **the harness takes its rate from
   the MODELED SERPER** (DiagROM writes 373 → 374 CCK/bit), never
   an assumed constant.

   > **ANNOTATED 2026-09-04 by R0434 (ADR-0043) — UNCHANGED, and the
   > mention is the point.** The gate skips a half's arc, never this
   > observable: `am_chipset_serial_tx` is a pure read of `ser_tsr`
   > bit 0 under ADKCON's UARTBRK mask, it is not called from
   > `ser_tick`, and neither quiescence predicate reads `adkcon`. So
   > UARTBRK needs no invalidation — setting or clearing it on an idle
   > machine leaves `ser_quiet` at 0x03 while TXD changes, which
   > R0434's suite drives directly rather than argues (scenario
   > `peridle`, group G7) — and the polling contract above is
   > unaffected: the level a consumer reads once per colour clock
   > after the tick is the same level the ungated model produced, at
   > every colour clock of every one of the eighteen frozen goldens.

6. **Registers:** SERDAT $030 W (the machine event), SERDATR $018
   R (plain read, D4), SERPER $032 W (store). Three rows; ADKCON
   bit 11 consumed. **The select sweep is DONE (the reviewer
   executed it with a positive-control-validated probe: zero hits
   on $018/$030/$032 across all 134 binaries)** — Gate 3 inherits
   the result, not the task.

7. **No DMA, no slots, no arbiter/trace/bus change** — structural
   twice over (no pointer; no DMACON bit). `ser_tick` with
   aud/dsk before `derive_ipl`; ordering among the three FREE
   (disjoint state and INTREQ bits {0,11} vs {7-10} vs {1,12} —
   verified against the backbone); **relative to `bpl_tick`
   vacuously free (no slot, no storage)**. Register writes seen
   at N+1.

   > **ANNOTATED 2026-09-04 by R0434 (ADR-0043, RATIFIED) — the
   > ordering above is UNCHANGED, and it was RE-VERIFIED rather than
   > inherited.** R0434 puts a quiescence gate inside `ser_tick`
   > (`ser_quiet`, two bits). The gate reads ONLY serial fields —
   > `ser_tsr`, `ser_dat`, `ser_tx_cnt` for the transmitter,
   > `ser_rx_cnt`, `ser_rx_prev`, `ser_rxd` for the receiver — and no
   > audio, disk, INTENA or DMACON state whatever, so the freedom this
   > decision gives `ser_tick` **among its three neighbours** is
   > untouched: the disjointness argument above is about state and
   > INTREQ bits, and the gate adds neither. Nothing here is amended.
   >
   > **A second freedom, and it is NOT this decision's — it is the CODE
   > COMMENT's.** The sentence "two halves that share a register pair
   > and nothing else, so the order between them is FREE" lives at
   > `ser_tick` in `src/machine/am_chipset.c` and appears nowhere in
   > this ADR (Gate 2 attempt 1's B-2 corrected an earlier draft of
   > ADR-0043 that attributed it here). It too was re-verified at
   > R0434's Gate 3 and it holds: each half's flag is re-derived from
   > **that half's own fields** immediately after **that half's** arc,
   > by a helper that reads nothing the other half writes, so swapping
   > the two blocks inside `ser_tick` still gives identical state at
   > every instant. **The gate adds no cross-half read** — which is the
   > opposite of what R0432 found in ADR-0029 D7 (where reversing
   > `aud_tick`'s channel loop became guest-observable, and that
   > decision had to be amended). The two cases are recorded side by
   > side here so a later reader does not confuse them.
   >
   > **The code comment's own citation was wrong and is corrected in
   > the same act:** it read "(ADR-0032 Decision 6)", and item 6 above
   > is the REGISTER TABLE; this item, 7, is the ordering decision it
   > describes. Corrected at `src/machine/am_chipset.c`. The same stale
   > citation survives at `tests/machine/test_serial_uart.c:1064`,
   > which ADR-0043 D5 puts explicitly out of R0434's bounds
   > (§6.5) — **owner: the next release that edits that file for a
   > reason of its own; trigger: any edit to R0417's suite.**

8. **The DiagROM instrument (R0415's adoption, scoped):**
   `tools/fetch_diagrom.sh` (official binary, gitignored — the
   conservative license reading and the SingleStepTests precedent,
   m-10) + the tools-side harness (`am_memory_load_rom` + reset +
   TX decode at the harness's SERPER-derived rate). NOT in
   `verify`. The AI-authorship boundary stands.

9. **ADR-0008, dispositioned (M-7, the ADR-0029 D8 shape):** this
   release does NOT fire ADR-0008's HAL trigger — nothing calls a
   platform service; the byte bridge is tools-side by D5. The
   trigger stays where ADR-0029 D8 re-pointed it (the bare-metal
   audio-output release) — noting that the bare-metal serial
   console is ADR-0008's own founding case, so THAT release
   inherits both the audio and serial HAL surfaces together.

10. **Deferred, named:** RS232 pinout/handshake (physical); the
    CIA SDR keyboard serial (the CIA list's); the 371-vs-373
    tolerance note (recorded; the manual TRUNCATES its own 371 —
    371.87 exact — noted so nobody "corrects" it); the host
    bridge's buffering/rate-adaptation (the seam does NOT carry
    it — the softened Future-implications claim).

## Alternatives rejected

- **(E — added at rev 2, the reviewer's M-8) The CIA
  `port_x_input` FIELD shape** — the nearest in-house precedent,
  CLOSER here than at R0416 (a pin level is state, not an event).
  Substantially ADOPTED: `am_chipset_serial_rx(chipset, level)` is
  semantically the field-set — the function wrapper kept only for
  encapsulation, raising nothing, deriving nothing.
- **(A) Word-granular seam (CC-25's shape)** — rejected (F-SR6):
  it erases RXD's direct bit test and UARTBRK's observable; the
  UART's own semantics (TSRE's shifted-out-1 rule, the start-edge
  watch) are bit-level.
- **(B) Host bridge as model state** — rejected: §14.2 — the
  model has pins; bytes are the harness's decode.
- **(C) A TX bit counter** — rejected: the source's own idle rule
  (the 1 in the SHIFTED-OUT POSITION — m-31: the position rule,
  never popcount) makes the data self-terminating; a counter would
  be a second spelling of the same information.
- **(D) SERDATR as READ_EFFECT** — rejected: node01A3 is explicit
  that clearing is INTREQ's job; the read has no side effect.

  > **Annotated by R0429 (ADR-0039 D2), 2026-09-04:** still true, and
  > the rejection is unaffected by the class gaining a second member.
  > READ_EFFECT now holds DSKBYTR $01A and CLXDAT $00E — and neither
  > is SERDATR, on this decision's own grounds.

## Consequences

- Blast radius: ELEVEN scalars (computed from D1's table), 3
  decode rows, ADKCON bit 11 consumption, `ser_tick` + call, the
  two seam entries. The THIRTEEN machine_state_equal definitions
  cover the state automatically; test_serial_uart's becomes the
  fourteenth.
- No existing suite touches $018/$030/$032 — **EXECUTED at Gate 2
  by the reviewer (positive-control-validated probe, 134 binaries,
  zero hits)**; Gate 3 inherits the result.
- Rows at freeze: **SRC-8 RESOLVED (ch. 8's level reading wins; DiagROM's own loop
  the corroboration; trigger: hardware evidence; owner: the
  milestone release flow)**,
  **SRC-9** (the bit-8 inversion; trigger: hardware evidence;
  owner: the milestone release flow), **CC-28** (the sampling
  phase; trigger/owner as rowed) and **CC-29** (the overrun
  overwrite, its own number — M-19; trigger: hardware evidence;
  owner: the milestone release flow), the loose-"mirror" note (OVRUN's
  phantom INTREQ bit), node01A3's bit-14 typo, the 371-truncation
  and 373-tolerance notes, the CIA-SDR pointer, the seam note (a
  SEAM — the host bridge's buffering is NOT carried).
- Gate 2 before freeze; Gate 3 Opus per rule 13 (bit-serial
  timing, a new engine class).

## Future implications

- The host bridge (bare-metal serial console ↔ the modeled TXD)
  is the audio-output-era work's sibling; the seam is where it
  plugs — the bridge brings its OWN buffering and rate adaptation,
  which the seam does not carry.
- DiagROM's menu (RX side) becomes drivable the same way once a
  harness feeds `am_chipset_serial_rx`.
