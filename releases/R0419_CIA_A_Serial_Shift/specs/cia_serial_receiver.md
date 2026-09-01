# R0419 — CIA-A Serial Receiver — Implementation Specification

Authority: below the Manifest and the Release Document, above the
acceptance tests (§11.1).

## 1. State (five members, in `am_cia_t`)

| Field | Type | Reset | Source |
|---|---|---|---|
| `sdr_shift` | u8 | 0 | the shift register, **distinct from `sdr`** (node013F); node0153's "All other registers are reset to zero" |
| `sdr_bits` | u8 | 0 | CNT rising edges accumulated, 0..7 |
| `sp_ext` | u8 | **1** | external drive on SP; open drain + pull-up (node0141) |
| `cnt_ext` | u8 | **1** | external drive on CNT; same |
| `sp_drive_low` | u8 | 0 | 1 = this CIA pulls SP low (SPMODE=1) |

`am_cia_init` memsets and then sets `sp_ext = cnt_ext = 1`;
`am_cia_reset` routes through `am_cia_init`, so both agree by
construction.

## 2. The receiver

node013F is the whole mechanism: "In input mode, data on the SP pin is
shifted into the shift register on the rising edge of the signal
applied to the CNT pin. After eight CNT pulses, the data in the shift
register is dumped into the serial data register and an interrupt is
generated."

```
pin_sp  = sp_ext AND NOT sp_drive_low          /* open drain, node0141 */
on CNT 0->1, and only while (cra & SPMODE) == 0:
    sdr_shift = (sdr_shift << 1) | pin_sp      /* MSB first, node0140 */
    if (++sdr_bits == 8):
        sdr      = sdr_shift                   /* the EIGHTH pulse only */
        sdr_bits = 0
        icr_raise(ICR_SP)                      /* ICR bit 3, node0143  */
```

`sdr` is untouched between transfers, so a guest reading mid-byte sees
the previous byte — the observable that makes the separate shift
register worth modelling.

## 3. The handshake

CRA bit 6 SPMODE (node0147: `0=input / 1=output`). Writing CRA sets
`sp_drive_low` from that bit, so setting SPMODE pulls the open-drain
SP line low and clearing it releases the line — which is node0198's
"pulsing the SP line low then high", the ≥85 µs pulse of node0173, and
DiagROM's `bset #6 … bclr #6`. **CC-37** covers the unsourced part
(the idle output level); the observable is agreed by both sources.

While SPMODE selects output, external CNT edges clock nothing in. The
partial bit count survives the toggle: nothing in the corpus says the
shift register clears.

## 4. Seam

```c
am_status_t am_cia_serial_input(am_cia_t *cia, int sp_level, int cnt_level);
int         am_cia_sp_pin (const am_cia_t *cia);
int         am_cia_cnt_pin(const am_cia_t *cia);
```

`am_status_t` and index/NULL validation, the house shape. Any nonzero
level stores 1 (the `am_chipset_serial_rx` convention). **The step
happens in the seam**, for ADR-0033 D3's reason: the shift register
has no model-side timebase — CNT *is* its clock — so a caller's rate
cannot override a timebase that does not exist. The caller must
present each distinct line state once; a skipped CNT rising edge is a
lost bit, exactly as on the wire. The pin accessors are total (a NULL
chip reads the idle level).

## 5. §17.6 accuracy classification

| Mechanism | Class | Source |
|---|---|---|
| Shift on CNT rising edge, input mode | sourced | node013F |
| Eighth pulse → SDR + interrupt | sourced | node013F, node0198 |
| SP = ICR bit 3; read clears; mask gates /IRQ | sourced | node0142, node0143 |
| MSB first | sourced | node0140 |
| SPMODE selects input/output | sourced | node0147 |
| Handshake = guest pulls SP low | sourced | node0198, node0173; DiagROM corroborates |
| SP/CNT open drain, wired AND | sourced | node0141 |
| SP idle level in output mode with no transmission | **convention CC-37** | unsourced; observable agreed |
| Partial shift count survives an SPMODE toggle | derived from silence — no documented clear | — |
| Rising edge only (vs node0198's loose "each transition") | resolved, F-KB4 | node013F governs |
| SDR **output** mode (Timer A baud, CNT out) | **not modelled**, deferred | node0140 |
| Timer A counting CNT edges (CRA5 INMODE=1) | **not modelled**, known corner | node0146; ADR-0034 accuracy note |
