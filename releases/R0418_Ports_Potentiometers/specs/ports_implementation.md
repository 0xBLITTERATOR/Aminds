# R0418 — Ports/Potentiometers — Implementation Specification

**Revision 3 (2026-08-29)**, against ADR-0033 rev 4. Authority:
below the Manifest and the Release Document, above the acceptance
tests (§11.1). Binding where it is more specific than ADR-0033;
where the two disagree, the ADR wins and this file is the defect.

## 1. State, init and reset

In `am_chipset_t`, appended after the serial block, in this order:

```c
    /* R0418 ports/potentiometers. Index i = port*2 + axis,
     * axis 0 = X, 1 = Y: 0=P0X 1=P0Y 2=P1X 3=P1Y (ADR-0033 D1).
     * Port 0 is the manual's "port 1" (LEFT, J12). */
    uint8_t  pot_cnt[4];      /* reset 0                            */
    uint8_t  pot_target[4];   /* reset 0; in-band 0..255, all real;
                               * canonicalised to 0 while open      */
    uint8_t  pot_open;        /* reset 0x0F; bit i = never crosses  */
    uint8_t  pot_running;     /* reset 0                            */
    uint8_t  pot_resetline;   /* reset 0; discharge-window countdown*/
    uint16_t potgo;           /* reset 0; raw POTGO word            */
    uint8_t  pot_pin;         /* reset 0x0F; external drive (CC-32) */
    uint8_t  joy_cnt[4];      /* reset 0; FULL 8-bit counters, low
                               * two bits = the live pin phase      */
    uint8_t  joy_pins;        /* reset 0xFF; bit port*4 + axis*2 + q*/
```

**Both entry points set the three nonzero fields explicitly.**
`am_chipset_init` memsets the whole struct (which is what keeps the
padding byte before `potgo` deterministic, and the fourteen
whole-struct `memcmp` determinism checks legitimate) and then
assigns `pot_open = 0x0F`, `pot_pin = 0x0F`, `joy_pins = 0xFF`.
`am_chipset_reset` assigns all nine explicitly — it may not memset,
because `initialized` has to survive. This is R0417's own discipline
for `ser_tsr`/`ser_rxd`/`ser_rx_prev`, and it exists because
`am_machine_init` reaches an initialised-not-reset machine: a field
set only by reset would be wrong there, and here it would leave
`joy_cnt & 3 = 0` against a pin phase of 2 — an incoherent pair.

Reset coherence, stated: `joy_pins` $FF decodes to phase 0 on both
pairs, which is what makes `joy_cnt` 0 correct; `pot_pin` $0F (open
switch, reads 1) and `pot_open` $0F (open switch, high resistance)
are the same physical fact in the two views (node010D).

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

All seven carry node0060's `*` — **not writable by the Copper** —
and the existing `cop_move_allowed` already enforces it for every
offset below $040. No new gate is needed; the fact is recorded so
that no test is written with a Copper MOVE.

Read compositions (Y high byte, X low byte):

```
JOYxDAT = (joy_cnt[port*2+1] << 8) | joy_cnt[port*2+0]
POTxDAT = (pot_cnt[port*2+1] << 8) | pot_cnt[port*2+0]
POTGOR  = sum over i of ( pin_level(i) << (8 + 2*i) )   /* all other bits 0 */
```

with, per ADR-0033 D4,

```
out_i = (potgo >> (9 + 2*i)) & 1
dat_i = (potgo >> (8 + 2*i)) & 1
pin_level(i) = ((pot_pin >> i) & 1) & (out_i ? dat_i : 1)
```

POTGOR's bits 15/13/11/9 (OUT enables), 7-1 (Paula revision ID) and
0 (START) all read 0 — do **not** mask and return `potgo`.

## 3. The pot stage — once per line, inside the tick

Runs at the existing post-tick `hpos == 0` boundary, after the CIA-B
TOD tick and after the `vpos == 0` sub-block (ADR-0033 D6).

```
if (potgo & 1) {                       /* START, deferred from the write */
    pot_cnt[0..3] = 0;
    pot_running   = 0x0F & ~(the OUT-set channels of potgo);
    pot_resetline = (timing->standard == AM_TIMING_STANDARD_NTSC) ? 7 : 8;
    potgo        &= ~1u;               /* consumed: POTGOR reads START as 0 */
}
if (pot_resetline > 0) { pot_resetline--; }
else {
for i in 0..3:
    if !(pot_running & (1<<i)) continue;
    if (pot_open & (1<<i))               pot_cnt[i]++;   /* wraps 255->0 */
    else if (pot_cnt[i] < pot_target[i]) pot_cnt[i]++;
    else                                 pot_running &= ~(1<<i);
```

POTGO write handler (a CPU write, effective at N+1 — D7). It stores
and disconnects, and **defers START to the stage above**:

```
/* CARRY A PENDING START FORWARD. Between the write and the next line
 * boundary, bit 0 is REAL STATE; a plain assignment destroys it, and
 * the losing sequence is node0186's START followed by node018B's
 * pull-up idiom - two moves a driver writes back to back inside one
 * vertical blank. */
potgo = word | (potgo & 1);         /* START bit included, consumed later */
for i in 0..3: if (word >> (9+2*i)) & 1 -> pot_running &= ~(1<<i);   /* CC-31 */
```

**Why START cannot be handled here** (ADR-0033 D2): the window
length depends on the video standard, and `am_chipset_custom_write`
has no `timing` parameter and can be given none — the chipset holds
no pointer, and §15.6 gives the machine profile exactly one owner,
so caching `standard` in `am_chipset_t` is forbidden by this file's
own reasoning for VPOSR. The window value is read from the profile
in the stage, never from a literal and never from a copy.

**The reference instant.** The window consumes the first 7 (NTSC) or
8 (PAL) line boundaries *after the write lands*; the count advances
once per boundary thereafter. NTSC full scale is therefore reached
262 boundaries after the write — exactly one frame later, which is
when node0186/node0187 say the guest reads.

## 4. The quadrature step — in the seam, not in the tick

The pins change only when `am_chipset_joy_pins` is called, so that
call is the pin-change event and performs the step. There is no
per-CCK sampler and no sampling convention (ADR-0033 D3).

For counter index `i = port*2 + axis`, its pin pair sits at bit
`b = 2i` (direct: H or V) and `b+1` (quadrature: HQ or VQ) of
`joy_pins`. Figure 8-2's decode (node017F):

```
D1 = !quad ;  D0 = direct ^ quad ;  p = (D1 << 1) | D0
```

Then, with `q = joy_cnt[i] & 3` and `d = (p - q) & 3`:

```
d == 1 -> joy_cnt[i]++                              /* wraps; node0181 */
d == 3 -> joy_cnt[i]--                              /* wraps; node0181 */
d == 0 -> unchanged
d == 2 -> joy_cnt[i] = (joy_cnt[i] & 0xFC) | p      /* CC-35: the low two
                                                       bits ALWAYS track the
                                                       pins (node0038); only
                                                       the upper six holding
                                                       still is conventional */
```

The ±1 branches leave the low two bits equal to `p` by arithmetic,
so the invariant "bits 1-0 = the live phase" holds after every
branch, for every input, at every instant.

JOYTEST write handler:

```
joy_cnt[port*2+1] = (joy_cnt[port*2+1] & 3) | ((word >> 8) & 0xFC)   /* Y */
joy_cnt[port*2+0] = (joy_cnt[port*2+0] & 3) | ( word       & 0xFC)   /* X */
```
for both ports (node0039: both ports at once, bits 7-2 only; the low
two are the phase and are left alone).

## 5. Seams

```c
#define AM_CHIPSET_POT_OPEN ((uint16_t)0x0100u)   /* "never crosses" */

am_status_t am_chipset_pot_target(am_chipset_t *c, uint8_t i, uint16_t count);
am_status_t am_chipset_pot_pins(am_chipset_t *c, uint8_t levels);
am_status_t am_chipset_joy_pins(am_chipset_t *c, uint8_t port,
                                uint8_t x, uint8_t xq, uint8_t y, uint8_t yq);
```

All three return `am_status_t`, the shape every existing chipset
entry point uses (`am_chipset_serial_rx`, `am_chipset_disk_input`,
`am_chipset_disk_output`); the sole exception in the header,
`am_chipset_serial_tx`, is a pure getter and ADR-0032 argues it.
Each returns `AM_ERROR_INVALID_ARGUMENT` for NULL, for `i > 3`, for
`port > 1`, for `levels > 0x0F`, and for a `count` that is neither
0…255 nor exactly `AM_CHIPSET_POT_OPEN`;
`AM_ERROR_NOT_INITIALIZED` for an uninitialised chipset.

`am_chipset_pot_target` with a count in 0…255 stores it and clears
`pot_open` bit `i`; with `AM_CHIPSET_POT_OPEN` it sets `pot_open`
bit `i` **and zeroes `pot_target[i]`** (the canonicalisation D1
requires). `am_chipset_pot_pins` sets the four digital levels.
`am_chipset_joy_pins` sets the port's four pin levels and performs
§4's step on that port's two counters.

**Level normalisation, specified rather than left to Gate 3:** the
four level arguments of `am_chipset_joy_pins` follow the house
convention `am_chipset_serial_rx` states in its own comment — **any
nonzero stores 1** ("the am_memory_set_overlay convention, so a
caller passing a mask or a raw sample cannot smuggle a third level
into a two-level line"). Without it, `x = 2` would corrupt the
adjacent pin's bit and silently falsify `D0 = direct ^ quad`.

Seams take no bus cycle, raise no interrupt, and are callable at any
time — node010B: "The JOY[0/1]DAT registers are always valid and may
be read at any time", which is literally true here because the step
is the seam. Absent postures are the resets: all pots open, all pins
idle high.

## 6. §17.6 accuracy classification

| Mechanism | Class | Source / row |
|---|---|---|
| Seven selects, classes, Y/X byte order | sourced | node0038/39/3A/3B, node0180/0187, node0060 |
| None Copper-writable | sourced | node0060's `*`; node00AC's CDANG range |
| Discharge window 7 NTSC / 8 PAL | sourced, profile-keyed | node010D |
| Per-line compare, hold on cross | sourced | node0186 verbatim |
| Wrap past 255 | sourced | node0186; scoped by node0188 |
| No in-screen wrap for a legal input | sourced for NTSC, **rowed for PAL** | node0188's 16.6 ms is the NTSC frame |
| Figure 8-2 decode (D1 = ¬VQ, D0 = V⊕VQ) | sourced | node017F truth table |
| ±1 stepping on a single-phase change | **derived** from Figure 8-2's two cases | walked for Case 1 and Case 2 |
| Table 8-3 decodes; idle $0000 | **derived** from the decode above | checked against node0183/node010B |
| Direction signs (right/down increment) | sourced | node017F, node010A |
| Counter wrap both directions | sourced | node0181 |
| JOYTEST bits 7-2, both ports | sourced | node0039 |
| POTGOR = the pin | sourced | node018B's pull-up idiom |
| Wired-AND composition | **derived** from node018B's three configurations | |
| POTGOR zeros elsewhere; ID 7-1 = 0 | sourced + I-8 row | fig8_6; node003B "presently 0" |
| OUT-disconnect, no resume | convention **CC-31** | node018B silent on the counter |
| `pot_pin` reset $0F | convention **CC-32** | pull-up is software's act |
| POTGOR level for a pot-connected pin | convention **CC-33** | undocumented at any time |
| Upper six bits on a delta-2 sample | convention **CC-35** | carry direction undocumented |
| `pot_open` reset population | convention **CC-36** | no default documented |
| Stop-at-cross vs latch-at-cross | **SRC-10**, resolved (stop), 3-to-1 | node0186 + fig8_5 + node003A vs node010D step 3 |
| "up to 300 µs" settle | recorded, not modelled | node018B; row |
| POTxDAT "(E)" ECS difference | recorded | node0060 legend, node00AC |
| **The reference instant is WRITE-relative** | **derived** | node010D counts "the first 7/8 horizontal DISPLAY lines" (field-relative); the two coincide for node0186's documented usage (POTGO in the vertical blank) and diverge for a mid-frame write. Figure 8-5's caption ("starts eight horizontal lines after POTGO is written") supports the write-relative reading. Owner: the milestone release flow; trigger: a guest that writes POTGO mid-frame. |
| **START lands 0-1 line late** | **convention, rowed** | hardware dumps the capacitors at the write instant; the model at the next line boundary, because the window's length needs the profile. Bounded: <= 63.5 us, <= 1 count. Owner: the milestone release flow; trigger: a guest that can observe the one-line offset. |
| **Quadrature step instant = the seam call** | **derived**, from node0038's "Each counter is clocked by signals from two controller pins" — the counter has no model-side timebase, so the pins are its clock; the `am_chipset_disk_input` seam shape, not `am_chipset_serial_rx`'s | carries the call-granularity contract (ADR-0033 D3), bounded by node0181's 200 counts/inch and 38 in/s |
| Figure 8-3's gate-level decode | sourced (second witness) | node02E5: an inverter and an XOR per axis into the counter's low cells |
| POTGOR's reset read = **$5500** | derived from D4 + the resets | four pins high at bits 14/12/10/8; the only non-zero reset read in this window besides VPOSR's chip ID |

**SRC-10's equivalence, caveated (Gate 2 attempt 3, M-10):** the
stop and latch readings are observationally identical for every
*crossing* input, but NOT for a never-crossing one — under the latch
reading POTxDAT would hold 0, under the stop reading it free-runs
and wraps. CC-36 makes never-crossing the default posture of all
four channels, so design suite 5(c) is SRC-10's de-facto witness and
is named as such.

*(CC-30 and CC-34 are retired unused and not reassigned — see
ADR-0033's Consequences.)*

## 7. Blast radius beyond the model

`include/aminds/am_chipset.h` (nine fields, seven constants, three
seam declarations, `AM_CHIPSET_POT_OPEN`) and `CMakeLists.txt` — and it is **four** points, not three:
`add_executable`, `target_link_libraries`, `add_test`, the `verify`
COMMAND chain **and** the `verify` DEPENDS list. No
`target_compile_definitions` is needed; R0417's is specific to its
DiagROM harness paths. are both touched and were omitted from revision 2's
statement of the radius.

## 8. The §7.7 witness amendment

`tests/machine/test_serial_uart.c:513` asserts that $034 decodes
`CLASS_NONE`. R0418 claims $034 (POTGO). The assertion is
re-pointed at **$DFF1F8** — inside node0060's permanently unlisted
$1E6-$1FC block, unused anywhere in the tree, and distinct from
$1F6, R0416's existing permanent witness — with a comment naming
R0418 as $034's claimant so R0417's no-mirrors point is preserved
rather than deleted.
