# R0449 session — boot 3 (`kernel8-r0456-diag-ks-clean.img`, R0456 diagnostic), 2026-09-11

**Capture:** `../tests/target/03-R0456diag_boot3_ks_clean_target.log`, raw
UART as pasted. The paste ends at the `[R0456-DIAG]` line, before the
Kickstart stage's own lines. The image is R0449's Kickstart image plus two
things: the drawn half cleaned to the PoC before every flip, and both
halves cleared at the Kickstart stage's start (research branch
`research/r0456-diag-clean-ks`, `7c1e25f4`, never merged).

**Francesco's report:** "La scala non scoppietta, no nessun sfarfallio di
colore prima della mano, i trattini non sono presenti. Sembra tutto
perfetto ma durante l'avvio sento suoni dall'uscita audio e mentre la
scala suona le 8 bande colorate lampeggiano."

**Photograph:** `../tests/target/03-R0456diag_boot3_hand_photo.jpg`,
sent by Francesco. The session scrutinised it against the host frame
`../tests/host/ks13_gated_lineFix_fr700_hand.png`:
- a uniform white field, with no streak anywhere, left, right or at the
  edges;
- the hand, the floppy and the label in the host frame's shapes and
  colours: blue body, grey shutter with its dark window, black outline,
  "AMIGA Workbench" upside down, "V1.3" upright;
- the same position, right of centre;
- the host frame's black columns at the far right are not distinguishable
  in the photo. The HDMI scaler's overscan can crop them. This is a
  question for R0456's clean-slate decision, not a mismatch.

The boot 1 photograph (with the streaks) was pasted into the conversation
and exists as no file; its content is described in
`gate4_target_boot1.md`.

## Readings

1. **G4T-F1 is CONFIRMED** (and photographed). The streaks of boot 1 are gone with the clean
   before the flip. The diagnosis ("the paced present flips without
   cleaning the drawn half to the PoC") moves from HYPOTHESIS to MEASURED,
   by the one change that removes the symptom.
2. **The cost of the clean, first sight.** In the scale stage, which
   presents through the same flip, `max_drain_gap_us` = 82, against 22–23
   without the clean (boots 1 and 2). So the clean adds roughly 60 µs to
   the longest core wait, still under the FIFO's 144 µs, and the scale is
   clean by ear. Boot 4 measures the cost against the R-PO figures.
3. **R0453's target confirmation: PASS.** The scale does not crackle
   (Francesco's ear, this boot), with `fifo_empty_drains` = 0 and a
   status line every Amiga second. Boots 1 and 2 had the same counters.
4. **No colour flicker before the hand** (Francesco). This answers the
   register row "Unbounded denial under a Copper MOVE run": the model, on
   the Pi, shows no flicker during the Copper-held phase. There is nothing
   to investigate unless Francesco recalls a flicker on the real A500.
5. **New finding G4T-F2: the eight bands flash while the scale plays.**
   - R0436's stage draws the bands into ONE half of the double buffer and
     flushes it. The scale stage then presents through the governor's
     flip, which alternates the halves every field: the bands in one, the
     other half's untouched content in the other.
   - This is independent of the diagnostic change, and present since the
     scale stage presented through the flip (R0444/R0447).
   - **Owner:** R0456 — clear both halves at the start of every stage that
     presents. The diagnostic did it only at the Kickstart stage.
6. **Sounds at start-up.** Two sounds are by design and announced on the
   UART:
   - R0438's stage plays "~3s tone on the LEFT channel of the 3.5mm jack";
   - the scale is R0447's LISTEN test.

   Kickstart itself makes no tone. Its one expected event is a DC step at
   ≈ 6.4 s, possibly one click. **Asked Francesco** whether what he hears
   is one of these, or something else.
   **Francesco's answer (2026-09-11): the sounds came after the scale and
   before the Kickstart screen.** That is the Kickstart stage's
   Copper-held phase, where boot 1's counters show the FIFO emptying again
   and again: `fifo_empty_drains` 0 → 142 at t=5 s → 219 at t=10 s, then
   flat, with steps of up to 11.2 ms of wall time (G3-F1).
   - **Why an empty FIFO is audible.** `PWM_CTL` is `0x2121`: PWEN1,
     USEF1, PWEN2, USEF2, with **RPTL1 = RPTL2 = 0**, which is "0:
     Transmission interrupts when FIFO is empty" (§8.6). The datasheet
     forbids anything else here: "sharing channels must have their RPTL
     bit set to zero".
   - So every starvation interrupts the output, a click, and no PWM setting
     can hold the last sample while the core is away.
   - **This is the audible confirmation of G3-F1's audio side, and of
     R0454's purpose.** Owner: R0454 (DMA delivery). R0449's acceptance 7
     was already scoped to exclude that phase.
