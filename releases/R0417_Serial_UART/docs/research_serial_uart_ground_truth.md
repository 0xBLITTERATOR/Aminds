# R0417 — Serial UART — Gate 0 Research Record

**Under `GATE0_RESEARCH_PROTOCOL.md`**, swept with the corrected
tools (A-iv-bis: `LC_ALL=C /bin/grep -a`; phrase checks
A-iv-ter-flattened).

## The sweep (A-i)

`LC_ALL=C /bin/grep -la -iE "serial|SERDAT|SERPER|UARTBRK|RBF|TBE|
baud|RS232|uart"` across all 745 nodes: **65 nodes**, all
dispositioned (11 USED, read in full this session). **The widened
alias sweep (m-12, executed at Gate 2 attempt 1):**
`TSRE|OVRUN|RXD|TXD|"stop bit"` adds NINE nodes, every one a
false positive (BLTxDAT/SPRxDATB/POTxDAT matching "TXD",
"MTRXD-" matching "RXD") — dispositioned by the reviewer, adopted
here; the union is unchanged.

## Disposition of all 65 nodes (A-ii)

| node | disposition |
|---|---|
| node0001 | CONSULTED - front matter/untitled |
| node0003 | CONSULTED - front matter/untitled |
| node0006 | CONSULTED - front matter/untitled |
| node000A | CONSULTED - front matter/untitled |
| node0011 | CONSULTED - front matter/untitled |
| node0012 | USED - ADKCON bit 11 UARTBRK "Forces a UART break (clears TXD) if true" - its owner arrives |
| node0023 | CONSULTED - front matter/untitled |
| node0027 | CONSULTED - front matter/untitled |
| node0036 | USED - INTENA summary (backbone, re-read) |
| node003D | USED - App A SERDAT $030 W (S+D8..D0 layout) / SERDATR $018 R — **its bit-8 "STP-DB8: Stop bit if LONG" gloss is INVERTED against ch. 8's Table 8-9 and against node003D's own transmit diagram: SRC-9, ch. 8 wins (the R0416 SRC-7 shape)** |
| node003E | USED - App A SERPER $032 W: LONG 15, RATE 14-0 |
| node0040 | CONSULTED - front matter/untitled |
| node0060 | CONSULTED - front matter/untitled |
| node00C8 | CONSULTED - front matter/untitled |
| node00F4 | CONSULTED - front matter/untitled |
| node00F5 | CONSULTED - front matter/untitled |
| node0100 | CONSULTED - front matter/untitled |
| node0102 | CONSULTED - front matter/untitled |
| node0105 | CONSULTED - front matter/untitled |
| node0106 | CONSULTED - front matter/untitled |
| node0107 | CONSULTED - front matter/untitled |
| node0108 | CONSULTED - front matter/untitled |
| node0111 | CONSULTED - front matter/untitled |
| node0117 | CONSULTED - front matter/untitled |
| node012E | CONSULTED - front matter/untitled |
| node012F | CONSULTED - front matter/untitled |
| node013E | CONSULTED - front matter/untitled |
| node013F | CONSULTED - front matter/untitled |
| node0140 | CONSULTED - front matter/untitled |
| node0141 | CONSULTED - front matter/untitled |
| node0142 | CONSULTED - front matter/untitled |
| node0146 | CONSULTED - front matter/untitled |
| node0165 | USED - ch.7 set/clear conventions (re-read) |
| node016E | CONSULTED - front matter/untitled |
| node016F | CONSULTED - front matter/untitled |
| node0173 | CONSULTED - front matter/untitled |
| node017C | CONSULTED - front matter/untitled |
| node0197 | CONSULTED - front matter/untitled |
| node019F | CONSULTED - front matter/untitled |
| node01A0 | USED - the UART: 110 to >1M bps, 8/9 bits, overrun detection, RBF/TBE/TSRE |
| node01A1 | USED - SERPER: N+1 colour clocks per bit; SERPER=(3,579,545/baud)-1 NTSC, PAL constant given; 9600 -> 371 |
| node01A2 | USED - LONG (SERPER bit 15): 9-bit receive; start + 8/9 data + >=1 stop expected |
| node01A3 | USED - SERDATR bits verbatim (Table 8-9): OVRUN mirror reset via INTREQ bit 11; RBF mirror; TBE — **SRC-8, RESOLVED: ch. 8's level reading wins** (the R0416 SRC-7 shape; full resolution in F-SR4); TSRE; one character time to clear RBF before OVERRUN |
| node01A4 | USED - TX: SERDAT write starts transmission; internal shift register; TBE when SERDAT free; LSB first; start bit auto; TSRE = a 1 in the BIT-SHIFTED-OUT POSITION, rest zeros (== $0001 — the position clause, B-2), AND the buffer empty (node01A3+node003D convergent, B-15d); new nonzero load restarts |
| node01A5 | USED - stop bits are part of the written word; all-zeros write starts NOTHING |
| node01AB | CONSULTED - front matter/untitled |
| node01AC | CONSULTED - example listing |
| node01AD | CONSULTED - front matter/untitled |
| node01AE | CONSULTED - front matter/untitled |
| node01BF | CONSULTED, irrelevant - glossary entry |
| node0211 | CONSULTED, irrelevant - glossary entry |
| node0227 | CONSULTED, irrelevant - glossary entry |
| node0234 | CONSULTED, irrelevant - glossary entry |
| node023D | CONSULTED - front matter/untitled |
| node023F | CONSULTED - front matter/untitled |
| node026D | CONSULTED, irrelevant - index page |
| node0277 | CONSULTED, irrelevant - index page |
| node0279 | CONSULTED, irrelevant - index page |
| node027C | CONSULTED, irrelevant - index page |
| node027F | CONSULTED, irrelevant - index page |
| node0282 | CONSULTED, irrelevant - index page |
| node0283 | CONSULTED, irrelevant - index page |
| node0284 | CONSULTED, irrelevant - index page |
| node0285 | CONSULTED, irrelevant - index page |
| node02C8 | CONSULTED - front matter/untitled |
## Findings

- **F-SR1 — the registers** (node003D/003E + ch. 8): SERDAT $030 W
  (the transmit buffer; the STOP BIT IS PART OF THE WRITTEN WORD —
  layout 0…0 S D8 D7…D0; the word's length is set by the stop
  bit's position); SERDATR $018 R (OVRUN 15, RBF 14, TBE 13,
  TSRE 12, RXD 11 — the pin's live level for direct bit test;
  **the data-field composition is PER-MODE — SRC-9 (rev 3; rev 1
  adopted App A's condition-free "STP 9, STP-DB8 8" label, the
  reading that LOST at Gate 2 on three grounds): ch. 8's Table
  8-9 wins — LONG=0: DB7-0 at 7-0, STP at 8, bit 9 reads 0 (conventional, the window-placeholder
  precedent — m-27; bit 10 "not used at this time" likewise);
  LONG=1: DB7-0 at 7-0, DB8 at 8, STP at 9. Grounds: (i) ch. 8
  is coherent with its own bit 9 (the stop moves up BECAUSE DB8
  takes 8); (ii) node003D contradicts its OWN transmit diagram
  four lines above (S above D8); (iii) App A's gloss would give
  LONG mode two stop bits and eight data bits, contradicting
  LONG's definition. Trigger: hardware evidence; owner: the
  milestone release flow**); SERPER $032 W (LONG 15 = 9-bit
  receive; RATE 14-0: **N+1 colour clocks per bit** — the manual's
  own formula SERPER=(3,579,545/baud)−1 NTSC, 3,546,895 PAL;
  9600 → 371). ADKCON bit 11 UARTBRK ("forces a UART break
  (clears TXD)") — stored since R0413, its OWNER arrives here.
- **F-SR2 — TX** (node01A4/01A5): a SERDAT write starts
  transmission (start bit auto-generated, NOT in the register);
  the word moves to an internal output shift register; **TBE
  (INTREQ bit 0, level 1) fires when SERDAT is free again**; bits
  shift LSB-first, one per (N+1) CCK; **TSRE = a 1 in the
  BIT-SHIFTED-OUT POSITION with all other bits 0 (== $0001, the
  position clause) AND the buffer empty (node01A3 + node003D
  convergent — B-15d)** — "any number or combination of data and
  stop bits may be specified"; **an all-zeros SERDAT write starts
  NOTHING** (node01A5's own sentence).
- **F-SR3 — RX** (node01A2/01A3): expects start + 8/9 data (LONG)
  + ≥1 stop; samples every N+1 CCKs; on completion the shift
  register transfers to SERDATR, **RBF (INTREQ bit 11, level 5)**
  raised; the program has ONE character time (8-10 bit times) to
  clear INTREQ.RBF before **OVRUN** sets; OVRUN resets by
  resetting INTREQ bit 11.
- **F-SR4 — SRC-8, RESOLVED (rev 3; rev 1 carried it as an open
  residual against the ADR's own resolution — B-15b):** ch. 8's
  Table 8-9 ("NOT a mirror — interrupt occurs when the buffer
  BECOMES empty… This is also true when the buffer is empty")
  WINS over App A's one-word "(mirror)": SERDATR.TBE is the LEVEL
  `ser_dat == 0`; INTREQ bit 0 is the EDGE at the buffer→shifter
  move. The decisive observable: clear INTREQ bit 0 without
  writing SERDAT — TBE still reads 1. Corroborations: ch. 8 also
  calls OVRUN a "mirror" of an INTREQ bit that DOES NOT EXIST
  (node0036 has no OVRUN bit) — "mirror" is loose on both sides;
  and **DiagROM's own polling loop (B-17): `btst #5,$dff018`
  (earlystart.s:1051/1081 — a BYTE read of the high lane, bit 5
  of it = word bit 13 = TBE, DiagROM's own C comment agreeing)
  requires TBE = 1 at reset — under App A's mirror reading it
  would read 0, DumpSerial would time out 40 times and then
  DISABLE ITS OWN SERIAL OUTPUT for the rest of the run
  (earlystart.s's .onetoomany / bit-31 latch). The release's
  headline instrument depends on this resolution.** Trigger:
  hardware evidence; owner: the milestone release flow.
  *(Attempt 1's motivating claim that DiagROM's stream contains
  NUL padding is CORRECTED per B-iv: DumpSerial terminates ON the
  NUL and never transmits $0100 — the $00-byte case stands on the
  register's own legality, not on DiagROM — m-26.)*
- **F-SR5 — the boundary**: RXD/TXD are pins. The model's seam
  (the R0416 D2 shape, test-injection now, the host bridge
  later): `am_chipset_serial_rx_input(chipset, level-or-word?)` —
  Gate 1 decides the granularity — and a TX observable. **The
  DiagROM slice (R0415's adopted recommendation) rides here**: the
  official binary fetched-not-committed, `am_memory_load_rom` +
  reset, the modeled TX stream captured — the chipset's first
  external oracle run, as this release's documented validation
  INSTRUMENT (like MCL68: run when available, never in verify).
- **F-SR6 — granularity.** The UART is genuinely bit-serial
  (RXD's direct bit test; sampling every N+1 CCK; break = TXD
  held low). A word-granular seam (CC-25's shape) would erase
  RXD/UARTBRK observables; a BIT-granular model costs a per-CCK
  counter per direction — cheap, and the registers' own semantics
  (TSRE's shifted-out-1 rule) are bit-level. Gate 1 decides;
  the record's evidence points BIT-LEVEL.

## Scope handed to Gate 1

The UART as Paula-side machinery: the six-register surface, TX/RX
shift machinery at N+1-CCK bit timing, TBE/RBF/OVRUN via the
backbone, UARTBRK consuming ADKCON bit 11, the RXD/TXD seam, the
DiagROM instrument. NO DMA (the UART is CPU-driven — no grid
slots, no arbiter surface). NEW ADR (ADR-0032); Gate 2 before
freeze; Gate 3 escalation per rule 13 (a new engine class:
bit-serial timing).
