# R0413 — Audio DMA — Gate 0 Research Record

**Under `GATE0_RESEARCH_PROTOCOL.md`.** Source: the complete 745-node
AHRM cache (closure re-verified at R0412's blind review) **plus one
figure fetched THIS release** (A-iv fired: Figure 5-8 exists only as
a GIF — see F-AU5). This record opens the **Paula phase** (component
order position 5) and scopes its FIRST release: the audio channels.
The phase's decomposition, decided here and inherited by the later
releases: audio DMA (this release) → disk DMA (H-M8's trigger fires
there) → serial UART → controller ports/potentiometers.

## The sweep (A-i)

`grep -laiE` across ALL 745 nodes, exact patterns:
`audio` = 99; `disk` = 86; `paula` = 69 (inflated: the Appendix A
chip-column legend prints "Paula" in every register node);
`AUD.{0,2}LC` 12, `AUD.{0,2}LEN` 10, `AUD.{0,2}PER` 11,
`AUD.{0,2}VOL` 8, `AUD.{0,2}DAT` 7, `ADKCON` 14,
`DSK.{0,2}PT` 10, `DSKLEN` 11, `DSKDAT` 4, `DSKSYNC` 16,
`DSKBYTR` 9, `SERDAT|SERPER` 13, `POTGO|POTINP|POT.{0,2}DAT` 18. *(Attempt 1's
Gate 2 additionally swept every Figure 5-8 signal name — napnav,
pbufld, penhi, the counters, dmasen, intreq2, the attach bits —
finding no node outside this union; recorded per its A-i run,
m-9.)*
**Union of all patterns: 209 nodes**, every one dispositioned below.

## Disposition of all 209 nodes (A-ii)

| node | disposition |
|---|---|
| node0000 | CONSULTED - front matter/untitled TOC node |
| node0001 | CONSULTED - front matter/untitled TOC node |
| node0003 | CONSULTED, irrelevant - ch.1 overview matter |
| node0004 | CONSULTED, irrelevant - ch.1 overview matter |
| node0005 | CONSULTED, irrelevant - ch.1 overview matter |
| node0006 | CONSULTED, irrelevant - ch.1 overview matter |
| node0007 | CONSULTED, irrelevant - ch.1 overview matter |
| node0008 | CONSULTED, irrelevant - ch.1 overview matter |
| node000A | CONSULTED, irrelevant - ch.1 overview matter |
| node000B | CONSULTED, irrelevant - ch.1 overview matter |
| node000D | CONSULTED, irrelevant - ch.1 overview matter |
| node0011 | CONSULTED - front matter/untitled TOC node |
| node0012 | USED - ADKCON/ADKCONR $09E W/$010 R, full bit table (disk bits 8-14 stored-not-consumed this release) |
| node0013 | USED - AUDxDAT $0AA W, P; interrupt condition ("data used" after length exhausted) |
| node0014 | USED - AUDxLCH/LCL $0A0/$0A2, 18-bit location, A column; NOT a pointer |
| node0015 | USED - AUDxLEN $0A4 W P, words |
| node0016 | USED - AUDxPER $0A6, min 124 color clocks stated in the summary itself |
| node0017 | USED - AUDxVOL $0A8: bit 6 forces max, 5-0 levels - the 65-level encoding |
| node0018 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0019 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node001A | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node001B | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node001C | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node001D | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node001E | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node001F | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0020 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0021 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0022 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0023 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0024 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0025 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0026 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0027 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0028 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0029 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node002A | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node002B | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node002C | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node002D | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node002E | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node002F | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0030 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0031 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0032 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0033 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0034 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0035 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0036 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0037 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0038 | CONSULTED - controller ports/potentiometers: their release reads it at its own Gate 0 |
| node0039 | CONSULTED - controller ports/potentiometers: their release reads it at its own Gate 0 |
| node003A | CONSULTED - controller ports/potentiometers: their release reads it at its own Gate 0 |
| node003B | CONSULTED - controller ports/potentiometers: their release reads it at its own Gate 0 |
| node003C | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node003D | CONSULTED - serial UART: the serial release reads it at its own Gate 0 |
| node003E | CONSULTED - serial UART: the serial release reads it at its own Gate 0 |
| node003F | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0040 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0041 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0042 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0043 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0044 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0045 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0046 | CONSULTED, irrelevant here - matched via the appendix chip-column legend ("Paula"); not an audio register |
| node0047 | CONSULTED - front matter/untitled TOC node |
| node0048 | CONSULTED, irrelevant here - Copper chapter (R0411 territory) |
| node0053 | CONSULTED, irrelevant here - Copper chapter (R0411 territory) |
| node0060 | CONSULTED - front matter/untitled TOC node |
| node0067 | CONSULTED, irrelevant here - playfield chapter (R0410 territory) |
| node0068 | CONSULTED, irrelevant here - playfield chapter (R0410 territory) |
| node0069 | CONSULTED, irrelevant here - playfield chapter (R0410 territory) |
| node006B | CONSULTED, irrelevant here - playfield chapter (R0410 territory) |
| node0082 | CONSULTED, irrelevant here - playfield chapter (R0410 territory) |
| node0091 | CONSULTED, irrelevant here - playfield chapter (R0410 territory) |
| node0092 | CONSULTED, irrelevant here - playfield chapter (R0410 territory) |
| node00AB | CONSULTED, irrelevant - ECS (outside Roadmap section 12) |
| node00AC | CONSULTED, irrelevant - ECS (outside Roadmap section 12) |
| node00AD | CONSULTED, irrelevant - ECS (outside Roadmap section 12) |
| node00D5 | CONSULTED - front matter/untitled TOC node |
| node00D6 | USED - sound theory framing; the sample concept, amplitude limits 127/-128 |
| node00D7 | USED - four channels, 8-bit DAC each, two samples per scan line, DMA vs direct modes |
| node00D8 | USED - the six setup steps |
| node00D9 | USED - stereo wiring; the web-vs-print DISCREPANCY on channel sides (footnote: printed 1e says 0-3 = L-R-R-L, matching hardware; web says R-L-L-R) - recorded as a source conflict, no model impact (no audio output device in scope) |
| node00DA | USED - byte order (first sample lowest byte), word alignment, chip RAM requirement |
| node00DB | USED - AUDxLC = LOCATION not pointer (reread at each block end); LEN in words |
| node00DC | USED - VOL 0-64, 6-bit register |
| node00DD | USED - PER = CCK ticks per sample, countdown, min 124 NTSC/123 PAL, max 65535 |
| node00DE | USED - one slot per channel per line, two samples/line, the 28,867 max and 124 minimum derivation |
| node00DF | USED - period formula worked example (447) |
| node00E0 | USED - DMAEN+AUDxEN start; Table 5-3 |
| node00E1 | USED - stopping; the <2-periods resume disclosure |
| node00E2 | USED - the summary sequence |
| node00E3 | CONSULTED - section index page |
| node00E4 | USED - back-up registers; interrupt fires AFTER location/length latched; repeat-on-silence |
| node00E5 | USED - the DMA action sequence a-d (back-up copies, the latch interrupt, per-slot retrieval) |
| node00E6 | CONSULTED - multi-tone programming advice, no register content beyond ch.5 core |
| node00E7 | USED - ADKCON attach semantics: modulator data -> next channel period/volume latches; word formats; channel 3 modulates nothing |
| node00E8 | CONSULTED - high-quality-sound intro; no register/DMA content for this release |
| node00EA | CONSULTED - sampling-rate theory; no register/DMA content for this release |
| node00EB | CONSULTED - efficiency advice; no register/DMA content for this release |
| node00ED | CONSULTED - aliasing theory; no register/DMA content for this release |
| node00EE | CONSULTED - the fixed low-pass filter (analog, out of scope); no register/DMA content for this release |
| node00EF | USED - direct (non-DMA) mode: interrupt per word output; last value persists |
| node00F0 | CONSULTED - musical scale table (programming aid, no hardware content) |
| node00F1 | CONSULTED - decibel table (programming aid) |
| node00F2 | USED - THE state machine: 8 states, signal glossary, pipelining discard, per-line requests, ~14-clock data return, attach request timing; Figure 5-8 fetched as GIF (node02DC) and READ - the A-iv duty discharged, full arc transcription in F-AU5 |
| node00F3 | CONSULTED - front matter/untitled TOC node |
| node00F4 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node00F5 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node00FA | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node00FB | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node00FC | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0100 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0106 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0109 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node010D | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node010E | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node010F | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0110 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0111 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0112 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0113 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0114 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0115 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0116 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node0117 | CONSULTED, irrelevant - connector/pinout appendix (physical interface, out of model scope) |
| node012B | USED - 4 cycles audio DMA (2 bytes per channel) on the fixed grid (re-read) |
| node013E | CONSULTED - CIA appendix (R0405-6 territory; matched on "serial"/"disk" port wording) |
| node014A | CONSULTED - CIA appendix (R0405-6 territory; matched on "serial"/"disk" port wording) |
| node0165 | CONSULTED - ch.7 interrupt/DMA matter already modelled at R0407/R0409 (016B/016D/0170 handled above) |
| node016B | USED - AUD0-3 = INTREQ bits 7-10, LEVEL 4, block-done (DMA) / buffer-ready (manual) |
| node016D | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node016F | CONSULTED - ch.7 interrupt/DMA matter already modelled at R0407/R0409 (016B/016D/0170 handled above) |
| node0170 | USED - DMACON Table 7-6: AUDxEN bits 3-0 under DMAEN (re-read) |
| node0178 | CONSULTED, irrelevant - keyboard appendix |
| node017C | CONSULTED - front matter/untitled TOC node |
| node017E | CONSULTED - controller ports/potentiometers: their release reads it at its own Gate 0 |
| node0186 | CONSULTED - controller ports/potentiometers: their release reads it at its own Gate 0 |
| node0187 | CONSULTED - controller ports/potentiometers: their release reads it at its own Gate 0 |
| node018B | CONSULTED - controller ports/potentiometers: their release reads it at its own Gate 0 |
| node018C | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node018D | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node018E | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node018F | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0190 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0191 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0192 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0193 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0194 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0195 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node0196 | CONSULTED - disk subsystem: the DISK DMA release (next in the Paula phase) reads it in full at its own Gate 0 |
| node01A0 | CONSULTED - serial UART: the serial release reads it at its own Gate 0 |
| node01A1 | CONSULTED - serial UART: the serial release reads it at its own Gate 0 |
| node01A2 | CONSULTED - serial UART: the serial release reads it at its own Gate 0 |
| node01A3 | CONSULTED - serial UART: the serial release reads it at its own Gate 0 |
| node01A4 | CONSULTED - serial UART: the serial release reads it at its own Gate 0 |
| node01A5 | CONSULTED - serial UART: the serial release reads it at its own Gate 0 |
| node01A7 | CONSULTED - ch.8 non-audio interface matter; owning release named above |
| node01A8 | CONSULTED - front matter/untitled TOC node |
| node01A9 | CONSULTED, irrelevant - external disk connector appendix |
| node01AA | CONSULTED, irrelevant - external disk connector appendix |
| node01AB | CONSULTED, irrelevant - external disk connector appendix |
| node01AC | CONSULTED - example listing; sinewave.asm is the audio one (above) |
| node01AD | CONSULTED - front matter/untitled TOC node |
| node01AE | CONSULTED - front matter/untitled TOC node |
| node01B4 | CONSULTED, irrelevant - glossary entry |
| node01B5 | CONSULTED, irrelevant - glossary entry |
| node01B6 | CONSULTED, irrelevant - glossary entry |
| node01BA | CONSULTED, irrelevant - glossary entry |
| node01BC | CONSULTED, irrelevant - glossary entry |
| node01D9 | CONSULTED, irrelevant - glossary entry |
| node01EF | CONSULTED, irrelevant - glossary entry |
| node01F0 | CONSULTED, irrelevant - glossary entry |
| node01FF | CONSULTED, irrelevant - glossary entry |
| node0212 | CONSULTED, irrelevant - glossary entry |
| node021B | CONSULTED, irrelevant - glossary entry |
| node0222 | CONSULTED, irrelevant - glossary entry |
| node0226 | CONSULTED, irrelevant - glossary entry |
| node023A | CONSULTED - front matter/untitled TOC node |
| node023D | CONSULTED - pin allocation; no behavioral content |
| node023E | CONSULTED - pin allocation; no behavioral content |
| node023F | CONSULTED - front matter/untitled TOC node |
| node0245 | CONSULTED, irrelevant - index page |
| node0248 | CONSULTED, irrelevant - index page |
| node024A | CONSULTED, irrelevant - index page |
| node0253 | CONSULTED, irrelevant - index page |
| node0254 | CONSULTED, irrelevant - index page |
| node0255 | CONSULTED, irrelevant - index page |
| node025F | CONSULTED, irrelevant - index page |
| node0261 | CONSULTED, irrelevant - index page |
| node0263 | CONSULTED, irrelevant - index page |
| node0264 | CONSULTED, irrelevant - index page |
| node0266 | CONSULTED, irrelevant - index page |
| node026D | CONSULTED, irrelevant - index page |
| node0272 | CONSULTED, irrelevant - index page |
| node0275 | CONSULTED, irrelevant - index page |
| node0277 | CONSULTED, irrelevant - index page |
| node0278 | CONSULTED, irrelevant - index page |
| node0279 | CONSULTED, irrelevant - index page |
| node027C | CONSULTED, irrelevant - index page |
| node027D | CONSULTED, irrelevant - index page |
| node027F | CONSULTED, irrelevant - index page |
| node0280 | CONSULTED, irrelevant - index page |
| node0285 | CONSULTED, irrelevant - index page |
| node0288 | CONSULTED, irrelevant - index page |
| node029D | CONSULTED, irrelevant - Zorro appendix |
| node02AB | CONSULTED, irrelevant - Zorro appendix |
| node02D9 | USED - sinewave.asm: the manual/'s own worked audio program (Gate 3 vector) |
No on-topic node carries "not read": the 33 USED nodes were read in
full this session; the disk/serial/port CONSULTED groups are SCOPE
dispositions naming their owning release (each re-reads its own set
at its own Gate 0 — the R0412 precedent), not unread cache entries.

## Findings

- **F-AU1 — the four channels and their slots (anchors CORRECTED
  by R0414).** Four audio DMA channels, "4 cycles for audio DMA
  (2 bytes per channel)" (node012B) — the grid's AUDIO region:
  odd positions **$0D/$0F/$11/$13, channel x at $0D+2x**. Since
  R0414 this is a TRANSCRIPTION — the channel numbers 0-3 are
  PRINTED beneath the figure's cells — so **I-10 is DISCHARGED**
  (rev 1 grounded it in an unsourced header comment; the Gate 2
  F-3 repair forced the figure's reading, which became R0414).
  One slot per channel per line (node00DE); at most one word per
  line per channel. Odd slots: never CPU/Copper-eligible — audio
  denies nobody; and under R0414's clamp invariant audio is also
  structurally beyond any DDF program ($13 < $18).
- **F-AU2 — the register map** (node0060/App A): per channel x,
  base $0A0+16x: AUDxLCH/LCL (18-bit LOCATION, A column, "not a
  pointer register" — node0014), AUDxLEN ($A4+16x, words, P),
  AUDxPER ($A6+16x, P, "minimum period is 124 color clocks" in the
  summary's own words), AUDxVOL ($A8+16x: bit 6 FORCES MAX, bits
  5-0 the 64 levels — the 65-level encoding, node0017), AUDxDAT
  ($AA+16x, P, processor-writable). ADKCON $09E W / ADKCONR $010 R
  (node0012, full bit table; bits 8-14 are DISK bits — stored, not
  consumed, the disk release's). All audio registers W-only except
  ADKCONR.
- **F-AU3 — location vs pointer, and the back-up registers.**
  AUDxLC is re-read at each block end (node00DB: "each time the
  system retrieves the last audio word, it uses the contents of
  these location registers"); at DMA start the hardware copies LEN
  and LC to BACK-UP (working) registers and raises the channel
  interrupt "immediately after" the copy (node00E4/00E5's a-d
  sequence) — the keep-one-step-ahead idiom. The working pointer
  and counter are INTERNAL state; the software-visible registers
  are never modified by the channel.
- **F-AU4 — interrupts** (node016B): AUD0-3 = INTREQ bits 7-10,
  LEVEL 4 (wired since R0407) — "audio block done" in DMA mode
  (fires ONE WORD PERIOD AFTER the last word begins output — the boundary where it has been USED; the start-of-output reading here was RETRACTED at rev 4, see F-AU14b);
  buffer-ready per WORD in manual/direct mode (node00EF: interrupt
  after one data word has been output).
- **F-AU5 — THE STATE MACHINE (node00F2 + Figure 5-8; THE BINDING
  SPELLING of the arc table is ADR-0029 D2 — this finding is the
  reading's provenance and cites the table, per §11.1 (rev 3, M-1) — the figure exists only as node02DC.gif,
  invisible to the text layer: the A-iv duty fired and was
  discharged with a purpose-written GIF87a→PNG decoder in the
  scratchpad; the image read at full resolution).** Eight states
  per channel, clocked at CCK: 000 idle; 100/110/111 unused → 000.
  Arc transcription (parentheses = cause, brackets = action):
  - 000 self: [percntrld].
  - 000→001 (AUDxON): [lencntrld, AUDxDR, dmasen, percntrld] — the
    figure's own NOTE: "Except for this case, dmasen is true only
    when LENFIN=1. Also, AUDxDSR = AUDxDR · dmasen".
  - 001→000 (/AUDxON). 001→101 (AUDxON · AUDxDAT): [AUDxIR,
    lencount if /lenfin] — the PIPELINING DISCARD: "the first data
    word must be thrown away" (node00F2 text), and the latch
    interrupt fires HERE.
  - 101→000 (/AUDxON). 101→010 (AUDxON · AUDxDAT): [volcntrld,
    percntrld, pbufld1, AUDxDR if napnav].
  - 010 self: [percount], [penhi] (high byte to DAC).
  - 010→011 (perfin): [pbufld2 if AUDxAP; AUDxDR if (AUDxAP &
    AUDxON); percntrld; AUDxIR if intreq2 occurred & AUDxAP &
    AUDxON; AUDxIR if (AUDxAP & AUDxON) — the literal print (B-1/SRC-5; rev 2 wrote /AUDxON by symmetry)] — attach-period requests
    ride this transition.
  - 011 self: [percount], [/penhi] (low byte).
  - 011→010 (perfin · napnav-family): [lencntrld if (lenfin &
    AUDxON & AUDxDAT); lencount if (/lenfin & AUDxON & AUDxDAT);
    intreq2 if (lenfin & AUDxON & AUDxDAT); pbufld1; AUDxDR if
    (AUDxON & napnav); percntrld; AUDxIR if intreq2 occurred &
    AUDxON & napnav; AUDxIR if (napnav & /AUDxON)] (corrected in place, rev 3 — F-1) — **AUDxIR if (napnav · /AUDxON)** — the Gate 2 review's F-1: rev
    1 transcribed /napnav here, inverting the everyday manual-mode
    word interrupt; the reviewer proved napnav is NOT overlined
    (16× crop, archived in the review) and the glossary agrees
    (napnav = "condition for NORMAL DMA and interrupt requests").
    Interrupts are generated on every word transition 011→010 in
    interrupt-driven operation.
  - **011→010 CAUSE, read at 3× magnification:
    (perfin · (AUDxON + /AUDxIP))** — continue while DMA is on, OR
    (manual mode) while the interrupt was cleared in time.
  - **011→000 exit, transcribed LITERALLY (the Gate 2 review's
    F-2 — rev 1's "arc line artifact" story was wrong and is
    withdrawn):** the figure prints `perfin · ‾(AUDxON + ‾AUDxIP‾)‾`
    — a GRAND negation bar spanning the whole parenthesis plus an
    inner bar over AUDxIP, with a `+` glyph identical to the
    continue arc's (the reviewer de-rotated the label at 46° and
    7-14×; crops archived with the review). One De Morgan step:
    `perfin · /(AUDxON + /AUDxIP)` = **perfin · /AUDxON · AUDxIP**
    — the exit is the LITERAL COMPLEMENT of the continue cause as
    the draftsman wrote it. The answer rev 1 reached was right;
    its stated evidence was not. The node's prose agrees ("as long
    as the interrupt is cleared in time … remains in the main
    loop; otherwise … idle").
  - 000→010 DIRECT (AUDxDAT · /AUDxON · /AUDxIP): [volcntrld,
    percntrld, pbufld1, AUDxIR] — the interrupt-driven (manual)
    entry: a processor AUDxDAT write with DMA off enters the main
    loop immediately.
  Signal glossary transcribed from the node's own list (AUDxON,
  AUDxIP, AUDxIR, intreq1/2, AUDxDAT, AUDxDR, AUDxDSR, dmasen,
  percntrld/percount/perfin, lencntrld/lencount/lenfin, volcntrld,
  pbufld1/2, AUDxAV, AUDxAP, penhi, napnav, sq2-0).
- **F-AU6 — request/data timing.** "DMA requests and restart
  requests are transferred to Agnus once each horizontal line, and
  the data comes back about 14 clock cycles later" (node00F2; the
  clock cycle stated as 280 ns = CCK). The request cadence is
  per-line; the fetch lands in the channel's own grid slot. The
  "about 14" latency is APPROXIMATE in the source and interacts
  with H-M7's 3-CCK custom-register pin — a design decision at
  Gate 1, disclosed either way.
- **F-AU7 — period semantics.** PER = CCK ticks per sample,
  countdown, reload at word/byte transitions (percntrld on the
  transitions per F-AU5); min 124 NTSC / 123 PAL (node00DD),
  hardware summary prints "minimum period is 124 color clocks";
  values below the minimum repeat the buffered samples (node00F2:
  "the two samples in the buffer register will be repeated" — up
  to 1.79 MHz carriers).
- **F-AU8 — ADKCON attach dataflow** (node00E7 + node0012): a
  channel with ATPERx/ATVOLx set stops producing sound and its
  DATA WORDS are written into the NEXT channel's period/volume
  latches each time the MODULATOR's period times out; both-attached
  alternates volume (word 1, bits 6-0) then period (word 2, full
  16); channel 3 attaches to nothing (output disabled only);
  lengths of modulator and modulated channels independent. The
  attach request timing is F-AU5's own (pbufld2/AUDxAP arcs).
- **F-AU9 — enable/disable.** DMAEN + AUDxEN (DMACON bits 3-0)
  gate the channel (node00E0); disabling then re-enabling restarts
  from the top "almost always" — the <2-periods resume disclosure
  (node00E1) is the source's own indeterminacy note, to be modelled
  by the state machine's own mechanics (a channel still in the
  main loop with its back-up intact continues — no invented timer).
- **F-AU10 — the manual's own worked vectors:** the 16-word sine
  table (node00DA), length 16, the 447-period 1 KHz example
  (node00DF), the DMACON start idiom (node00E0), sinewave.asm
  (node02D9) end-to-end.
- **F-AU11 — SRC-4 (recorded, not modelled): the stereo-side
  conflict.** The web AHRM (node00D9) says channels 0-3 = R-L-L-R;
  the printed 1st edition (quoted in the node's own footnote) says
  L-R-R-L "which is identical [to] how the real hardware works".
  No model impact this release (no audio OUTPUT device in scope —
  the DAC byte stream is stored-not-consumed); the row's trigger:
  the release that gives audio a physical output (bare-metal
  audio), which must resolve the sides then.
- **F-AU12 — what is observable with no DAC.** No audio output
  device exists in the reference model (bare-metal audio is a
  future milestone concern). Observable NOW: slot claims on the
  audio grid slots, storage reads (pointer cadence, the pipelining
  discard, block wrap), the per-channel counters and state, the
  interrupts at their documented instants, the attach dataflow
  (modulator words LANDING in the next channel's latches —
  register-observable), ADKCON state. The DAC sample stream
  (penhi's byte selection, volume application) is
  stored-not-consumed — the I-6/LACE shape.

- **F-AU13 (the Gate 2 F-3 repair, completed via R0414):** the
  corpus's 19 image-only nodes are ALL fetched now (R0414's work —
  the corpus is source-complete). The audio chapter's four other
  figures, read and dispositioned: node02D7 (Fig 5-1, a sine
  waveform illustration — theory, no register content), node02D8
  (Fig 5-2, digitized amplitude values — matches the in-text
  table), node02DA (Fig 5-3, the example sine wave — matches
  node00DF's sample list), node02DB (Fig 5-4, joined tones —
  illustration). None bears on a decision. Figure 6-9's reading
  became R0414 (the grid anchor corrective, RATIFIED); this
  release inherits the corrected audio anchors from it.
- **F-AU14 — the three B-ii resolutions (the Gate 2 review's
  F-8):** (a) THE LATCH INTERRUPT'S INSTANT — node00E5 puts it at
  step c (before data retrieval), the figure on 001→101 (the
  first arrival). The figure WINS (a state diagram over a
  programming narrative), and the two RECONCILE: AUDxDSR =
  AUDxDR·dmasen means the back-up location copy happens AT that
  first restart fetch — "immediately after the copy" and "on the
  first arrival" are one instant told two ways. (b) THE
  BLOCK-DONE INSTANT — **re-resolved at rev 4 (attempt 3's B-6),
  with node0013 in the tiebreak: AUDxIR fires one word period
  AFTER the last word begins output** (the intreq2 pipeline;
  node0013's "the data in this register has been used"; node016B's
  "has been accessed"); node00F2's "just as the last word starts
  its output" describes the RESTART request, which fires exactly
  there — all sources reconcile. Rev 2's resolution (AUDxIR at the
  start-of-output instant) is RETRACTED. (c) THE TERMINAL COUNT — node00DD says
  "counts down to 0", the glossary says perfin at VALUE 1. The
  manual's own arithmetic decides (node00DE: 3,579,545/28,867 =
  124 ticks at minimum period 124): the effective interval must
  be exactly PER clocks, which perfin-at-1 delivers with the
  value 1 itself counted as one tick — the off-by-one that makes
  the 447 vector pass or fail, stated.
- **F-AU15 — CC-22's second reading (the review's F-9):** the "14
  clock cycles" sentence may describe request-transfer→slot
  latency: a per-line transfer near the line's head plus ~14 CCK
  lands ON the audio slots ($0D-$13 = 13-19) — under that reading
  the model's serve-at-slot is EXACT and nothing is compressed.
  The row is kept CONSERVATIVE (the source is ambiguous between
  the two readings), with the observable sharpened: only the
  AUDxDAT-arrival CCK relative to the slot could differ, and no
  software-visible interval depends on it.
- **Sweep correction (the review's F-18):** `AUD.{0,2}DAT` = 7
  (rev 1 printed 5; the two extra are node0011 and node01AC, both
  already dispositioned — the union unaffected).

- **F-AU16 (folded in at Gate 4 — transcribed at Gate 3 under
  §6.4 rather than guessed):** the ADKCON attach bit POSITIONS,
  which D4 and item 8 named by function but no artifact gave by
  number — node0012: **bit 4+x = USE(x)P(x+1)** (period), **bit
  x = USE(x)V(x+1)** (volume), channel 3's two bits "modulate
  nothing" (output disable only). This confirms the ADR's
  non-audio ownership split exactly (14-13/12/10/9/8 disk, 11
  serial). Also transcribed at Gate 3 into the suite's comments:
  node00E0's Table 5-3 (DMACON bit x = AUDxEN), Table 5-4's
  alternation, node00E1, node00DF's 447, node00DA's table,
  node02D9's sinewave.asm.

## Scope handed to Gate 1

The four-channel audio engine per F-AU5's transcribed machine:
per-channel state + period/length/volume counters + back-up
location/length, the six registers × 4 in the one decode table,
ADKCON/ADKCONR (audio bits live in the attach dataflow, disk bits
stored), slot claims on the audio grid slots, interrupts, direct
mode, NULL-storage posture. NO audio output. NEW ADR (ADR-0029):
genuinely new architecture (a third engine class: request-driven
fixed-slot DMA with internal counters) — Gate 2 independent review
before freeze, Gate 3 escalation per rule 13. **The ADR-0008
Exec-Architecture principle ratification is due no later than this
release's Gate 2 (§3's owed list) — flagged for the handoff.**

---

## ERRATUM CANDIDATE (found 2026-08-28, executing the Gate 2 F-3 repair): THE GRID ANCHORS

**Status: reported to Francesco, work HALTED pending his decision —
this touches ratified content (§6.3).**

Executing Gate 2 attempt 1's F-3 ("fetch and read Figure 6-9"), all
NINETEEN image-only nodes of the corpus were fetched (the full
`Hard_Pics` set — the corpus is now source-complete, not merely
text-complete) and **Figure 6-9 (node02D4, 2400×400) was read at
full resolution and at 3-4× crops, with the axis calibrated
programmatically** (ticks extracted by pixel scan: $0 at x=39, then
exactly 20 px/CCK through $27 — $8=199, $10=359, $18=519, $20=679 —
the figure's own "adjusted chart" footnote applies beyond ~$28).
Cell rectangles extracted the same way. The evidence crops and the
decoder are archived in `evidence/`.

**What the figure actually shows (left half, calibration clean):**

- **DISK DMA TIME: three cells at $07, $09, $0B** (cell starts
  x=179/219/259 = CCK 7/9/11 exactly), inside the figure's own
  labeled arrow.
- **AUDIO DMA TIME: four cells at $0D, $0F, $11, $13, printed
  channel numbers 0 1 2 3 beneath them** — the per-channel
  assignment is SOURCED, not interpreted (what I-10 hypothesized,
  and two positions lower than the frozen grid's $11-$17).
- **SPRITE DMA TIME: eight PAIRS numbered 0-7 beneath, sprite 0 =
  ($15, $17) — BEFORE the $18 clamp arrow** — region ending right
  after pair 7 = ($31, $33), where the figure's arrow terminates
  (~$34); pairs 5-7 drawn under the wide-display steal
  illustration.
- **The $18-clamp caption corroborates the shifted layout in its
  own words:** "Data fetch cannot begin any sooner than cycle $18.
  This allows the user to wipe out MOST of the sprites … but
  leaves the audio and disk DMA untouched." Under the frozen grid
  (sprites $19-$37) a $18 window reaches ALL EIGHT sprites —
  "most" would be false; under the figure's layout sprite 0
  ($15/$17) is untouchable — "most" (7 of 8) is exact. Audio at
  $0D-$13 untouched ✓.
- **node0089 re-derived under the figure's layout:** DDFSTRT $30
  lores claims odd plane cells $31=P4, $33=P2, $35=P3, $37=P1
  (R0410's frozen pattern, unchanged); sprite 7 = ($31,$33) is
  damaged from BPU≥2 and fully from BPU≥4; **sprite 6 ($2D,$2F)
  is NEVER touched by a $30 window at any depth** — "this will
  disable sprite 7" becomes exact and exhaustive without
  BPU-parameterization. (R0412's dissolution argument survives in
  SHAPE — wider windows reach lower sprites, node012B's "one or
  more" — but its slot identities were computed on the shifted
  grid.)

**What this contradicts (the erratum's blast radius):**

1. **R0395's frozen grid** (`am_chipset_slot_class`): disk
   $09-$0D (H-M8), audio $11-$17, sprite $19-$37 → the figure
   says $07-$0B, $0D-$13, $15-$33. Refresh: the figure draws its
   cells at ~$01/$03/$05 with the fourth adjusted out of frame
   (its own footnote) — the refresh count survives, disk's
   H-M8 convention DISSOLVES (the figure legibly shows the three
   positions — H-M8's own trigger, fired and answered).
2. **ADR-0028 (RATIFIED)**: the slot formula $19+4n/$1B+4n, the
   steal table's slot identities, I-9's row. The in-order
   assignment is CONFIRMED (numbers 0-7 printed); the anchor
   moves −4.
3. **R0412's frozen suite assertions** (sixteen positions, the
   steal table, group 7) and **R0413's design** (audio slots).
4. The R0395 H-5 note "discharged by arithmetic, without the
   figure being read again": the arithmetic settled the COUNTS
   correctly; the region ANCHORS were taken from the axis labels
   nearest the regions and are wrong by −2 (disk) and −4
   (audio/sprite).

**What was verified UNCHANGED:** the odd-parity rule (every cell
sits on an odd CCK — confirmed cell by cell); the counts (4/3/4/16);
the in-order assignments (now sourced); R0410's bitplane pattern is
NOT reopened by this reading (its own evidence chain stands; the
$38+ cells' parity is not legible enough at this scan to re-derive,
and nothing here contradicts it).

**Not decided here.** Re-anchoring the grid amends ratified ADRs
and frozen releases — Francesco's alone (§6.3, §11.1). The
recommendation carried to him: a dedicated corrective release
(grid re-anchor + R0412 corrective sweep + rows), then R0413
resumes on the corrected grid.

### The erratum's blast radius, SWEPT not enumerated (2026-08-28, on Francesco's question)

The first inventory named four artifacts from knowledge — the A3
mechanism ("the releases known to have touched it") wearing the
erratum's own clothes. The corpus-wide sweep (patterns: the region
bounds, both hex spellings of every anchor, the formulas, H-M8, the
assignment phrases; raw output archived as
`evidence/grid_erratum_sweep.txt`) returns **33 files**, dispositioned:

**Normative-live (the corrective release corrects them):**
`src/machine/am_chipset.c` (the grid function, the sprite formula),
`include/aminds/am_chipset.h` (grid comments, the audio
"channels 0-3 in order" comment — the unsourced editorial line F-3
exposed), `tests/machine/test_sprite_dma.c` (the sixteen position
assertions and the steal table), **`tests/machine/test_chipset_slot_grid.c`
— R0395's own suite, asserting every wrong anchor ($09/$0D disk,
$11-$17 audio, $18-$37 sprite, the H-M8 comment): NOT in the first
inventory, found only by this sweep**, `CUSTOM_CHIPSET_MILESTONE_STATE.md`
(the live register's H-M8/I-9 rows), `docs/adr/0029-audio-dma.md` and
this release's own documents (unfrozen), and `docs/adr/0028-sprite-dma.md`
(RATIFIED — amended by the corrective ADR's Amends block, never edited).

**Frozen-historical (never edited — §11.2; the corrective release's
erratum section points at them):** the R0395 folder (release
document, spec S-4/S-5, validation report, READMEs), R0397's
opening plan, ADR-0025 (ratified; cites H-M8 as then-open — true
when written), the archived Gate 2 review reports of R0409, R0410,
R0412 and this release (verbatim records), R0412's frozen release
document/design/spec/record, and `CORRECTNESS_CAMPAIGN_STATE.md`
(closed history; holds H-M8's full-text row).

**Coincidences (no action):** `releases/R0293.../abcd_sbcd_semantics.md`
(0x19 is a BCD arithmetic result), `tests/machine/test_machine_cia.c`
(0x37 is a CIA timer latch value), R0405's review (CIA hex values).
