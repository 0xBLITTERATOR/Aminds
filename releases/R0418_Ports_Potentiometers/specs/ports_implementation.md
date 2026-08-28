# R0418 — Ports/Potentiometers — Implementation Specification

Authority: below the Manifest and the Release Document, above the
acceptance tests (§11.1). Binding where it is more specific than
ADR-0033; where the two disagree, the ADR wins and this file is the
defect.

## 1. State

In `am_chipset_t`, appended after the serial block, in this order:

```c
    /* R0418 ports/potentiometers. Index i = port*2 + axis,
     * axis 0 = X, 1 = Y: 0=P0X 1=P0Y 2=P1X 3=P1Y (ADR-0033 D1).
     * Port 0 is the manual's "port 1" (LEFT, J12). */
    uint8_t  pot_cnt[4];      /* reset 0    */
    uint8_t  pot_target[4];   /* reset 0; in-band 0..255, all real */
    uint8_t  pot_open;        /* reset 0x0F; bit i = never crosses  */
    uint8_t  pot_running;     /* reset 0                            */
    uint8_t  pot_resetline;   /* reset 0; discharge-window countdown*/
    uint16_t potgo;           /* reset 0; raw POTGO word            */
    uint8_t  pot_pin;         /* reset 0x0F; external drive (CC-32) */
    uint8_t  joy_cnt[4];      /* reset 0; FULL 8-bit counters       */
    uint8_t  joy_pins;        /* reset 0xFF; bit port*4+axis*2+q    */
```

`am_chipset_reset` sets each explicitly (it may not memset — the
`initialized` flag must survive).

## 2. Decode rows (seven, in the one table)

| Offset | Name | Class | Select |
|---|---|---|---|
| $00A | JOY0DAT | READ | port 0 counters |
| $00C | JOY1DAT | READ | port 1 counters |
| $012 | POT0DAT | READ | port 0 pot counts |
| $014 | POT1DAT | READ | port 1 pot counts |
| $016 | POTGOR | READ | the composed port picture |
| $034 | POTGO | WRITE | `potgo`, START |
| $036 | JOYTEST | WRITE | all four counters' bits 7-2 |

Read compositions (Y high byte, X low byte):

```
JOYxDAT = (joy_cnt[port*2+1] << 8) | joy_cnt[port*2+0]
POTxDAT = (pot_cnt[port*2+1] << 8) | pot_cnt[port*2+0]
POTGOR  = sum over i of ( pin_level(i) << (8 + 2*i) )      /* all other bits 0 */
```

with, per ADR-0033 D4,

```
out_i = (potgo >> (9 + 2*i)) & 1
dat_i = (potgo >> (8 + 2*i)) & 1
pin_level(i) = ((pot_pin >> i) & 1) & (out_i ? dat_i : 1)
```

POTGOR's bits 15/13/11/9 (OUT enables), 7-1 (Paula revision ID) and
0 (START) all read 0 — do **not** mask and return `potgo`.

## 3. The pot stage — once per line

Runs at the existing post-tick `hpos == 0` boundary, after the CIA-B
TOD work (ADR-0033 D6).

```
if (pot_resetline > 0) { pot_resetline--; return; }
for i in 0..3:
    if !(pot_running & (1<<i)) continue;
    if (pot_open & (1<<i))            pot_cnt[i]++;        /* wraps 255->0 */
    else if (pot_cnt[i] < pot_target[i]) pot_cnt[i]++;
    else                              pot_running &= ~(1<<i);
```

POTGO write handler (effective at N+1, D7):

```
potgo = word;
for i in 0..3: if (word >> (9+2*i)) & 1 -> pot_running &= ~(1<<i);   /* CC-31 */
if (word & 1) {                                    /* START */
    pot_cnt[0..3] = 0;
    pot_running = 0x0F & ~(the OUT-set channels);
    pot_resetline = (timing->standard == NTSC) ? 7 : 8;   /* node010D */
}
```

The window value is read from the machine profile, never a literal 8.

## 4. The quadrature stage — every CCK

```
phase(i):  d = (joy_pins >> (i*2 + (i&1 ? 0 : 0))) ...   /* see below */
```

Concretely, for counter index `i = port*2 + axis`, its pin pair sits
at `b = port*4 + axis*2`: direct = bit `b`, quadrature = bit `b+1`.
Figure 8-2's decode (node017F):

```
D1 = !quad ;  D0 = direct ^ quad ;  p = (D1 << 1) | D0
```

Each CCK, for each of the four counters: compute `p` from the pins;
let `q = joy_cnt[i] & 3`. If `p == (q+1) & 3` increment `joy_cnt[i]`;
if `p == (q+3) & 3` decrement it; if `p == q` do nothing; if
`p == (q+2) & 3` (illegal, both pins changed) do nothing — CC-35.
Increment/decrement wrap (node0181). The counter's low two bits
therefore always equal the live phase, which is why no separate
previous-phase field exists and why JOYTEST leaves them alone.

JOYTEST write handler:

```
joy_cnt[port*2+1] = (joy_cnt[port*2+1] & 3) | ((word >> 8) & 0xFC)   /* Y */
joy_cnt[port*2+0] = (joy_cnt[port*2+0] & 3) | ( word       & 0xFC)   /* X */
```
for both ports (node0039: both ports at once, bits 7-2 only).

## 5. Seams

```c
void am_chipset_pot_target(am_chipset_t *c, uint8_t i, uint16_t count);
        /* count 0..255 -> pot_target[i], clears pot_open bit i;
         * count >= 256 (AM_CHIPSET_POT_OPEN) -> sets pot_open bit i */
void am_chipset_pot_pins(am_chipset_t *c, uint8_t levels);  /* bits 3-0 */
void am_chipset_joy_pins(am_chipset_t *c, uint8_t port,
                         uint8_t x, uint8_t xq, uint8_t y, uint8_t yq);
```

Seams set state only; they raise nothing, take no bus cycle, and are
callable at any time (node010A/010B: the registers "are always valid
and may be read at any time"). Absent postures are the resets:
all pots open, all pins idle high.

## 6. §17.6 accuracy classification

| Mechanism | Class | Source / row |
|---|---|---|
| Seven selects, Y/X byte order | sourced | node0038/39/3A/3B, node0180/0187 |
| Discharge window 7 NTSC / 8 PAL | **sourced, profile-keyed** | node010D; fig8_5; the 262−7=255 closure |
| Per-line compare, hold on cross | sourced | node0186 verbatim |
| Wrap past 255 | sourced | node0186; scoped by node0188 |
| Figure 8-2 quadrature decode | sourced | node017F (truth table) |
| Table 8-3 decodes; idle $0000 | sourced | node0183, node010B |
| JOYTEST bits 7-2, both ports | sourced | node0039 |
| POTGOR = pin, wired AND | sourced | node018B pull-up idiom; fig8_6 read row |
| POTGOR zeros elsewhere; ID 7-1 = 0 | sourced + I-8 row | fig8_6; node003B "presently 0" |
| OUT-disconnect, no resume | **convention CC-31** | node018B silent on counter fate |
| `pot_pin` reset $0F | **convention CC-32** | pull-up is software's act |
| POTGOR during discharge window | **convention CC-33** | undocumented |
| Per-CCK phase sampling | **convention CC-34** | node0038's table "reference only" |
| Illegal quadrature transition | **convention CC-35** | undocumented |
| Stop-at-cross vs latch-at-cross | **SRC-10, resolved (stop)** | node0186+fig8_5 vs node010D step 3 |
| "up to 300 µs" settle | recorded, not modelled | node018B; row |
| POTxDAT "(E)" ECS difference | recorded | node0060 legend, node00AC |
