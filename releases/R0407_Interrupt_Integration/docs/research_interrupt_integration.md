# R0407 — Gate 0 research record: the interrupt backbone

Model/effort configured: per `.claude/settings.json` (no pin) and the
session in force. All quotations below verified against the cached
HTML directly; caches: `ahrm/` (session scratchpad, from R0404),
`r0407/` (fetched this release — the R0405 lesson applied: **fetched
to the leaves BEFORE designing**).

## Sources fetched this release (all previously uncached)

| node | guide | title |
|---|---|---|
| 0165 | AHRM | Setting and Clearing Bits (index) |
| 0166 | AHRM | Set and Clear (bit 15 protocol) |
| 0167 | AHRM | Master Interrupt Enable (INTEN) |
| 0168 | AHRM | External Interrupts (EXTER/PORTS) |
| 0169 | AHRM | Vertical Blanking Interrupt (VERTB) |
| 016A | AHRM | Copper Interrupt |
| 016B-016E | AHRM | Audio / Blitter / Disk / Serial interrupt bits |
| 0302-0303, 0306-0309, 030B, 030D-030F | RKM Libraries | ch. 26 Exec Interrupts — **NOT the complete subtree, though revision 1 claimed it was** (erratum: nodes 0301, 0304, 0305, 030A, 030C were missed and fetched only at Gate 2 — the second occurrence of the completeness failure mode after R0404's) |
| 0301, 0304, 0305, 030A, 030C | RKM Libraries | fetched at Gate 2: ch. 26 index; Interrupt Priorities (nesting); NMI ("does not pass through the 4703 interrupt controller circuitry"); Handler Register Usage ("D1 Contains the 4703 INTENAR and INTREQR registers values AND'ed together"); Server Register Usage ("clearing could cause the loss of an interrupt on PORTS or EXTER") |
| 010D | RKM Devices | CIA Resource |

Already cached: AHRM 0160-0164 (ch. 7 head), 016F (Figure 7-4),
0036/0037 (INTENA/INTREQ register summaries), 0152 (8520 /IRQ pin).

## Findings

- **F-II1 (node0164/0036/0037):** four addresses — INTENA $DFF09A (W,
  set/clear), INTENAR $DFF01C (R), INTREQ $DFF09C (W, set/clear),
  INTREQR $DFF01E (R); all Paula ("P"). "Bit 15 has no meaning in the
  read-only addresses." INTREQ "may be polled"; the processor uses the
  write address "to force a certain kind of interrupt to be processed
  (software interrupt)" and "to clear interrupt request flags once the
  interrupt process is completed"; "These status bits are **not
  automatically reset** when the interrupt is serviced."
- **F-II2 (node0166):** the set/clear protocol verbatim — bit 15
  SET/CLR; 1-bits selected, 0-bits "will not be affected"; set some /
  clear others = two writes.
- **F-II3 (node0167):** INTEN (bit 14) "is the master interrupt
  enable bit. If this bit is a 0, it disables all other interrupts…
  This bit is used for enable/disable only. It creates no interrupt
  request."
- **F-II4 (node0168):** "Bit 13, EXTER, becomes a 1 when the system
  line called INT6\* becomes a logic 0… Bit 3, PORTS, becomes a 1
  when the system line called INT2\* becomes a logic 0." Levels 6 and
  2 respectively.
- **F-II5 (node0036 + Figure 7-4/node016F):** the complete bit→level
  map: TBE/DSKBLK/SOFT=1, PORTS=2, COPER/VERTB/BLIT=3, AUD0-3=4,
  RBF/DSKSYN=5, EXTER=6. Figure 7-4 confirms and adds Exec's software
  priorities (not hardware behaviour).
- **F-II6 (RKM node0303, the hardware chain verbatim):** Paula's
  "interrupt control logic notices this new signal and performs two
  primary operations. First, it **records that the interrupt has been
  requested by setting a flag bit in the INTREQ register**. Second,
  it examines the INTENA register to determine whether the
  corresponding interrupt **and the interrupt master** are enabled.
  If both are enabled, the 4703 **generates an interrupt request by
  placing the priority level of the request onto the three 68000
  interrupt control input lines**." Then the documented autovector
  entry ($064-$07C) — matching ADR-0012's implementation exactly.
- **F-II7 (node0161):** level 7 "is not generated anywhere in the
  current system. The raw interrupt lines… are brought out to the
  expansion connector and can be used to generate this level 7
  interrupt for debugging purposes." — NMI is a *connector*
  capability, not a Paula output.
- **F-II8 (node0169/016A):** VERTB "causes an interrupt at line 0
  (start of vertical blank)"; COPER is the Copper's to set. Both are
  future components' sources; the register bits exist now.
- **F-II9 (RKM node010D, cia.resource):** system software touches CIA
  ICR only through SetICR()/AbleICR(); CIA-A = level 2, CIA-B =
  level 6 — consistent with the PORTS/EXTER wiring, nothing more
  hardware-specific stated.

## The clear-while-low question — re-decided at Gate 2

Revision 1 declared this a genuine silence and adopted level sampling
(CC-6). **The premise was false**: RKM node030C — unfetched at the
time — warns that "clearing could cause the loss of an interrupt on
PORTS or EXTER", a hazard that exists only under **edge** detection
(under level sampling a clear is undone within one observation and no
loss is possible by construction). Together with F-II4's transition
wording ("becomes a 1 when … becomes a logic 0"), edge is the
supported reading: **interpretation I-4** (ADR-0023 D5), with the
residual disclosed (node030C could also describe shared-line loss
generally) and the level alternative recorded with its symmetric
cost. Discharge: Paula documentation or hardware evidence.

## F-II10 (added at Gate 2)

- **rkm_0305 (NMI):** "Although this interrupt cannot be generated by
  the Amiga hardware itself, it can be generated on the expansion bus
  by external hardware. Because this interrupt does not pass through
  the 4703 interrupt controller circuitry, it is capable of violating
  system code critical sections." — the connector is a second driver
  of the IPL wires, outside Paula (grounds ADR-0023 D4's bus
  placement and CC-9's wired-lines composition).
- **rkm_0304:** "interrupts may nest only in the direction of higher
  priority" (grounds the highest-level inference); the 8520s
  "generate the INT2 and INT6 interrupts".
- **rkm_030A:** handler D1 = "the 4703 INTENAR and INTREQR registers
  values AND'ed together" (corroborates the gate).
