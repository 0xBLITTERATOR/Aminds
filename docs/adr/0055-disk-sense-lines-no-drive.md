# ADR-0055 — The internal drive, present and empty: the disk sense lines on CIA-A PA2–PA5, derived from CIA-B's SEL0* at the moment they are read

- **Status:** PROPOSED 2026-09-10, **revision 2** (after Gate 2 attempt 1, blind Opus, FAIL — B-1…B-3, C-1…C-8, m-1…m-7, all applied here; `releases/R0449_Kickstart_Cold_Start/docs/gate2_review_attempt1.md`). Blind Gate 2 attempt 2 pending; ratification Francesco's — **including a machine-configuration statement (D1) of the kind he fixes in writing.**
- **Owner release:** R0449 (Historical Boot, release 1).
- **Amends in place (the complete surface, C-3):** ADR-0031 Context (`docs/adr/0031-*.md:68-71`, "No drive, no medium" → "the internal drive present, no medium"); ADR-0031 D2's absent-drive posture sentence (`:132-134` — STANDS unchanged: no medium, no data, read DMA waits; stated so here); ADR-0031 D9's CIABPRB deferral (`:313-314` — **partially discharged**: the SELECT bits' meaning for the sense lines; step, side and motor stay deferred to the drive layer); ADR-0022 D1's wiring-data decision and its field comment (`include/aminds/am_cia.h:177-186` — `port_a_input` bits 2–5 become derived wiring, the other four bits unchanged); ADR-0022 D5's FLAG/INDEX deferral (unchanged, named).
- **Ground truth:** AHRM node01AA (the disk interface signals), node0110 (pin assignment J7), node0111 (identification mode), node0112 (limitations), node018F (Table 8-5), node0117/node014A (CIA port maps), node0135 (PBON); R0449 Gate 0 F-KS3 (`docs/research_gate0.md`, repaired per C-8) and the host investigation §4 (`docs/gate0_hand_investigation.md`); the gated experiment of this revision (D6). The ROM's behaviour on the host model is evidence about model + ROM, never a hardware source (milestone rule 2).

## Context

Kickstart 1.3's trackdisk selects DF0 through CIA-B PRB and reads CIA-A
PA2 (DSKCHANGE*), PA3 (DSKPROT*), PA4 (DSKTRACK0*), PA5 (DSKRDY*). The
model's CIA port inputs idle at `$FF` (ADR-0022 D1: "Ports A and B have
passive pull-up devices", node0131; "a read of the ports will return all
highs because of passive pull-ups", node0153). So PA2 reads 1 whatever
is selected, and on the host the ROM then **arms a track read the model
can never complete** (ADR-0031 D2: no medium, "read DMA waits
indefinitely") and parks in exec's idle STOP for ever (readiness record
Part D; Gate 0 investigation §4(d)). Driving PA2 low (Gate 0 experiments,
ungated) lets the boot past that point into strap's polling loop and
graphics' drawing of the hand — which the model then draws wrongly for
an unrelated reason (the blitter LINE defect, R0450). **What the probe
concludes from the lines is not decoded; that it passes is observed**
(milestone rule 2, m-1).

The sense lines are the answer of a DRIVE, and the corpus is specific
about which drive answers and when:

- node01AA, CHNG-: *"A selected drive will drive this signal low
  whenever its internal 'disk change' latch is set. This latch is set
  when the drive is first powered on, or whenever there is no diskette
  in the drive. To reset the latch, the system must select the drive,
  and step the head. Of course, the latch will not reset if there is no
  diskette installed."* node0110 pin 11: *"Drive's change flop is set at
  power up or when no disk is not installed [sic]. Flop is reset when
  drive is selected and the head stepped, but only if a disk is
  installed."* node018F PA2: *"It remains low until a disk is inserted
  AND a step pulse is received."*
- node01AA, WPRO-: *"A selected drive pulls this signal low whenever it
  has a write-protected diskette installed."* node0110 pin 14:
  *"Asserted by selected, write-protected disk."*
- node01AA, TK0-: *"A selected drive pulls this signal low whenever its
  read-write head is on track 00."* node0110 pin 15: *"Asserted by
  selected drive when read/write head is positioned over track 0."*
- node01AA, RDY-: *"When a disk drive's motor is on, this line indicates
  the selected disk is installed and rotating at speed. The driver
  ignores this signal. When the motor is off this is used as a ID data
  line. See below."* — **"the driver ignores" attaches to the motor-on
  READY meaning** (rev 1 moved it onto the ID line; B-1). node0110 pin 1:
  *"If motor on, indicates disk installed and up to speed. If motor not
  on, identification mode."* node0111 (the "see below"): an
  identification mode *"for reading a 32-bit serial identification data
  stream from an external device"*, read on RDY* by 32 select/deselect
  cycles with the motor off; *"$0000 0000 - no drive present. $FFFF FFFF
  - Amiga standard 3.25 diskette."*; *"The serial input data is active
  low and must therefore be inverted."* node018F PA5: *"only valid when
  the motor is ON, at other times configuration information may obscure
  the meaning of this input."*
- node0117/node014A/node018F: PB3 SEL0* selects the **internal** drive;
  PB4/5/6 SEL1*/2*/3* the **external** drives 1st/2nd/3rd. node0112:
  *"A maximum of 3 external devices may reside on this interface, but
  specific implementations may support fewer."* node0112 point 3 lists
  the pull-ups a DEVICE provides on the Amiga's open-collector outputs
  (pins 8–10, 16–21) — the sense pins 1/11/14/15 are not among them.

## Decisions

### D1 — The machine: DF0 present and empty; no external drives (a configuration statement — Francesco's)

**The reference A500 has its internal drive, DF0, present, with no
diskette in it; no external drive is attached; no medium exists
anywhere.** This is the machine the release presents. It is a
configuration statement of the same kind as the ratified 2026-08-24
configuration (512 KB chip + 512 KB slow RAM, no fast RAM, Kickstart 1.3)
and it goes to Francesco as such. It reconciles with ADR-0031: the DRIVE
exists (it answers the sense lines), the MEDIUM does not (the data path
stays ADR-0031 D2's "no calls → read DMA waits", which is exactly what a
drive with no diskette delivers). Rev 1's "any of SEL0–3*" gave the
machine four drives without a source (B-3); it is withdrawn.

### D2 — The four lines, as a function of what is selected

Let `sel0` be CIA-B PB3's **pin** level (D3 says how it is read).

| selected | PA2 CHNG* | PA3 WPRO* | PA4 TK0* | PA5 RDY* | standing |
|---|---|---|---|---|---|
| DF0 (`sel0` = 0) | **0** | 1 | 1 | 1 | PA2, PA3 SOURCED (node01AA, node0110); PA4 CONVENTION C-DK1; PA5 SOURCED with the motor on (node01AA: nothing "installed and rotating"), CONVENTION C-DK2 with the motor off |
| not DF0 (`sel0` = 1) | 1 | 1 | 1 | 1 | SOURCED: every sense line is driven by "a selected drive" (node01AA's CHNG-, WPRO-, TK0- entries literally; RDY-'s "the selected disk"); SEL1–3* select nothing on this machine (D1), so the lines sit at their pull-ups (ADR-0022 D1) |

Bit order spelled out (m-4): PA2 is bit 2 … PA5 is bit 5 of CIA-A's
port A; with DF0 selected the four bits read, from PA5 down to PA2,
`1 1 1 0`, i.e. `port_a_input & $3C = $38`; deselected `$3C`.

**What the ID protocol answers (B-1's consequence, stated).** With the
motor off, a program that runs node0111's 32-cycle loop on an EXTERNAL
select (SEL1–3*) reads 1 on RDY* every cycle; inverted, `$0000 0000` =
**"no drive present"** — the correct and SOURCED answer for this machine
(D1). On SEL0* the same loop also reads all ones → "no drive present",
while CHNG* says DF0 exists. node0111 defines the protocol for "an
external device"; whether a real internal drive answers it is not in the
corpus. **C-DK2** records the model's answer for DF0 with the motor off
(RDY* = 1) with its owner and trigger (the register below).

**C-DK1 (TK0* = 1 on DF0).** The sources define TK0* by the head's
position; the model has no head. "Not over track 0" is the choice that
keeps a program from concluding a position the model cannot hold; a
program that steps outward until TK0* goes low would step for ever on
this model — the drive layer's cue.

### D3 — Where and when: derived at the moment of use, from the pin, through two CIA entries

**The event set is not enumerated, because the answer is computed when
it is observed** (B-2, closure (iii)). The four bits are visible to a
program only through a read of CIA-A PRA. At every such read, and only
then, the machine computes them from CIA-B PB3's pin level — so no
write, no DDR change, no timer underflow and no RESET can leave a stale
answer between the event and the observation, because there is no stored
answer to go stale. This is the same "compute when observed" discipline
R0446 made the Denise pipeline's (ADR-0054 D1), and it reaches the
"unreachable by construction" standard `am_machine.c:399-402` records
for the overlay.

- **The pin, not the register:** a new public CIA entry
  `int am_cia_port_b_pin(const am_cia_t *cia, uint8_t bit)` returns PB
  `bit`'s effective level — the latch where DDRB makes it an output, the
  pulled-up input level where it does not, **and node0135's PBON
  override on PB6/PB7** (ADR-0022 D5, implemented at
  `src/machine/am_cia.c:247-256` inside the static `prb_read`, which the
  entry reuses so there is one spelling). PB3 (SEL0*) is not a PBON bit,
  so PBON cannot move DF0's select; it is carried because the entry is
  general and the drive layer will read SEL3* through it (C-1: build it
  once).
- **The write, masked:** a new public CIA entry
  `am_status_t am_cia_port_a_input_bits(am_cia_t *cia, uint8_t mask,
  uint8_t value)` sets only the `mask` bits of `port_a_input`. The
  derivation calls it with mask `$3C`, so **PA0 (OVL), PA1 (LED), PA6
  and PA7 (the fire buttons) cannot be touched by construction** (C-5(i):
  memory derives the overlay from PA0's pin, `am_memory.c:644-645`; a
  whole-byte write would take the ROM out from under the boot).
- **The call site, named (C-1):** `src/machine/am_memory.c`'s CIA read
  dispatch (`:560-564`), immediately before `am_cia_read`, when the
  target is `chipset->cia_a` and the register is PRA: one call
  `am_chipset_disk_sense(memory->chipset)`. Memory→Chipset calls from
  this function family are already the ratified direction (the OVL
  clause in the write half, `:642-646`; `am_chipset_custom_strobe`,
  `:632`). The function itself lives in `am_chipset.c`, the module that
  owns both CIA instances and is therefore the home of board wiring; it
  is the ONLY caller of `am_cia_port_a_input_bits` in `src/`.
- **State and determinism:** no new field; `sizeof(am_machine_t)`
  unchanged. `port_a_input` bits 2–5 hold the lines as of the last CIA-A
  PRA read (reset: `$FF`, pull-ups); between reads nothing observes
  them. Two machines on identical trajectories perform identical reads,
  so the twelve `machine_state_equal` memcmps that already cover
  `port_a_input` (ADR-0031's Consequences precedent) need no new
  instrument (C-5(v)).
- **Timing (m-6):** hardware's select-to-sense answer is not
  instantaneous (node0110 pin 8: 1.4 µs setup/hold of MTRXD* around
  SELxB*); the model answers at the ESYNC transfer of the PRA read.
  Under ADR-0024 D4 the PRB write takes effect at its own anchor and the
  PRA read is a separate E cycle at least one E period later, so the
  guest-visible order is the hardware's; the ADR's "wiring's answer"
  stops at the settling time, which the model does not represent.

### D4 — What it does not decide

A drive with a diskette and the ADF layer (release 2 of this milestone —
it replaces D2's DF0 row with the drive's state and retires C-DK1/C-DK2);
external drives (a configuration change, Francesco's); the INDEX* pulse
on CIA-B FLAG (ADR-0022 D5's deferral, unchanged); step, side and motor
semantics (ADR-0031 D9's remaining deferral); DSKBYTR and the DMA data
path (ADR-0031 D2, unchanged); any statement about what trackdisk
concludes (evidence only, D6).

### D5 — Tests and checks

`tests/machine/test_disk_sense.c`, in `verify`, through the machine's
timed CIA path (CPU-visible reads of `$BFE001`, writes of `$BFD100` /
`$BFD300`):
1. Reset → PA5..PA2 read `1111` (DDRA input on those bits).
2. DDRB bit 3 output, PRB bit 3 low (DF0 selected) → `1110`; PRB bit 3
   high → `1111`.
3. **Ordering (B-2):** PRB bit 3 low written FIRST with DDRB bit 3 input
   → `1111` (an input select bit reads its pull-up = deselected); then
   DDRB bit 3 made output → `1110` on the next read with no PRB write;
   then DDRB bit 3 back to input → `1111`.
4. SEL1*/SEL2*/SEL3* each low alone (outputs) → `1111` (D1: no external
   drives).
5. The answer is identical with PB7 MTR* low or high.
6. **The overlay hazard (C-5(i)):** with CIA-A DDRA = `$03` and PRA =
   `$02` (the ROM's own values at its OVL release), a PRA read with DF0
   selected leaves `am_cia_port_a_pin(cia_a, 0)` and the memory overlay
   state unchanged, and PA1/PA6/PA7 of `port_a_input` unchanged
   (asserted on the field before and after).
7. A CIA-A DDRA output bit among 2–5 overrides the derived input
   (port_read's rule, ADR-0022) — the derivation never fights an output.
8. **RESET instruction (C-5(iii)):** after DF0 selected and a read, the
   machine executes RESET (`am_machine.c:453-455` → `am_chipset_reset`
   → both CIAs re-init) → the next read `1111` (DDRB back to input).
9. **PBON (B-2):** CIA-B CRA PBON set with Timer A running — the DF0
   answer is unaffected by Timer A underflows (PB3 is not a PBON bit),
   and `am_cia_port_b_pin(cia_b, 6)` follows the timer's output (the
   entry is general).
10. The unit-level entries: `am_cia_port_a_input_bits` with mask `$3C`
    never changes bits 0, 1, 6, 7 for all 256 `value`s; rejects NULL
    and an uninitialized CIA.

**Structural clause** (the counted-writer-set idiom of
`tests/check_blitter_structure.sh` (2)/(3) and
`tests/check_bus_discipline.sh` (4), registered in `verify` beside
them, `CMakeLists.txt:3058-3063`): over `src/machine/*.c` (tests are out
of scope — `tests/machine/test_cia_core.c:152` writes the field
legitimately), `port_a_input` is assigned only in `am_cia.c` (init/reset
and inside `am_cia_port_a_input_bits`), and `am_cia_port_a_input_bits(`
is called from exactly one function, `am_chipset_disk_sense`, which is
called from exactly one site, in `am_memory.c`.

### D6 — The end-to-end criterion, pre-declared (C-6)

It runs **outside `verify`** — the ROM never enters the tree (milestone
rule 1) and `verify` runs on a clean checkout — as a Gate 3/4 instrument
run whose log is the committed evidence: the readiness instrument
(`research/Historical_Boot_Readiness/tools/ks_dryrun.c`) **unmodified,
no forced bit**, on the amended library, 500 PAL frames.
**GO** (observables the unmodified instrument prints on its status
lines): at frame 500, `stopped=0`, `dsk_len=4000` (no read armed —
DMAEN clear), `bplcon0=0302` and `diwstrt=0581` (strap's own view, the
values of the copper list the Gate 0 investigation decoded at
`COP2LC = $B888`), and the PC not parked at `$FC0F94`. **NO-GO:**
`stopped=1` at `$FC0F94` with `dsk_len` armed (the rev-0 behaviour), or
any other end state.
**NO-GO:** anything else; the finding goes back to Gate 1/Gate 2, never
a silent switch to an ungated form (condition-trigger discipline). The
hand itself is R0450's acceptance, not this ADR's (m-7).

**Measured before ratification (this revision):** the gated derivation
of D2/D3, emulated at instruction granularity in a copy of the
instrument (`research/Historical_Boot_Readiness/tools/ks_gated.c`),
on the current library and on the LINE-corrected scratch library of
R0450's Gate 0 (`runs/ks13_gated_500.log`, `runs/ks13_gated_lineFix_700.log`):
**GO on both.** Current library, frame 500: `stopped=0 dsk_len=4000
bplcon0=0302 diwstrt=0581`, the PC in graphics' flood scanner — the same
end state as the ungated Gate 0 run, so gating on SEL0* alone changes
nothing the boot observes (Kickstart selects DF0 before it reads the
lines; DF1–3 read pull-ups and the boot does not stall on them).
LINE-corrected library: by frame 400 `dmacon=03D0` (bitplane DMA on),
`color1=000` (strap's palette written), the PC in trackdisk's polling —
**the "insert Workbench" hand screen, drawn by the ROM, in its four
colours** (`runs/ks13_gated_lineFix_700_hand.png`; white 268,628, `$77C`
7,600, black 6,502, `$BBB` 1,814 pixels of the 912 × 312 frame). The
disk label's text renders upside down in that frame; whether the ROM's
image is drawn that way on hardware is not in the corpus — a question
for Francesco's scrutiny of the target capture, not a finding here.

## Alternatives considered and rejected

- **(A) Drive PA2 low unconditionally** (the Gate 0 experiments' form).
  Rejected: every sense line is driven by "a selected drive"; with DF0
  deselected the hardware reads pull-ups.
- **(B) Leave the idle `$FF`.** Rejected: it asserts a diskette that does
  not exist and parks the boot behind an unfinishable read (measured).
- **(C) The drive layer now.** Rejected (§6.5): release 2; D2's DF0 row
  is its no-diskette subset and is replaced, not contradicted.
- **(D) RDY* low on DF0** ("motor spun up"). Rejected: nothing is
  installed and rotating (node01AA); the Gate 0 experiments showed the
  value irrelevant to the boot path.
- **(E) Gate on SEL0–3* (rev 1).** Rejected (B-3): it gives the machine
  three external drives no source and no configuration decision puts
  there.
- **The seam (C-2):** (E1) *derive at the PRB write* (rev 1) — rejected:
  the event set is not closed (DDRB writes; PBON underflows with no
  write) and a stored duplicate can go stale; (E2) *derive per colour
  clock in the chipset tick* — rejected: correct but pays a per-CCK cost
  (R0439/R0446 measured what per-clock work costs) for a value read a
  few times per second; (E3) *a CIA-side input-provider callback* (the
  CIA asks a bound provider on every port read) — rejected for now: it
  moves board wiring into the chip's interface and every port read of
  both CIAs would pay an indirect call; it is the natural shape for the
  drive layer if that layer needs per-read state beyond four bits, and
  is named as its option; (E4) *a bound drive object now* (the
  `am_kbd_bind` shape, ADR-0034) — rejected (§6.5): an object with no
  state beyond a constant table; release 2 builds it; (E5, chosen)
  *derive at the PRA read, from the pin, through two public CIA
  entries* — no stored answer, no event list, one call on the one path
  that can observe the result, and the two entries are what release 2
  reuses.

## Consequences

The host boot proceeds past the trackdisk probe on the model with the
gated derivation, and — with R0450 — reaches the hand screen (D6, measured). One configuration statement (D1), one
derivation function, two public CIA entries, one call site, one test
suite, one structural clause; ADR-0031 and ADR-0022 annotated in place at
the passages listed in the header. C-DK1 and C-DK2 enter the register
with owner and trigger. `sizeof(am_machine_t)` unchanged; every golden
and frozen guest unaffected (no frozen guest reads CIA-A PRA with a drive
selected — to be verified at Gate 4, not assumed).

## Future implications

- **Release 2 (the drive and ADF layer)** replaces D2's DF0 row with the
  drive's state (a diskette, a change latch that resets on step, a head
  with a track, a motor, write protection, INDEX on CIA-B FLAG), reusing
  `am_cia_port_b_pin` for the selects and the D3 call site or (E3)'s
  provider if its state needs it; C-DK1/C-DK2 retire there.
- **External drives** are a configuration change (D1), Francesco's; the
  D2 table gains rows, the ID protocol (node0111) then answers `$FFFF
  FFFF` for a standard drive — a shift register on RDY* clocked by the
  select cycles, which the drive layer must model.
- **Kickstart 2.0+ and other ROMs** read the same lines; nothing here is
  Kickstart-specific — the decision is the wiring; the ROM's reaction is
  evidence.

## Register rows (carried into `HISTORICAL_BOOT_MILESTONE_STATE.md` at Gate 5)

| row | status | trigger; owner |
|---|---|---|
| **C-DK1** TK0* = 1 on DF0 (no head position modelled) | convention, R0449 | a program that steps outward waiting for TK0*, or hardware evidence of a head-less answer; owner: the drive layer (Historical Boot release 2) |
| **C-DK2** RDY* = 1 on DF0 with the motor off — node0111's ID loop on SEL0* reads "no drive present" while CHNG* says DF0 exists | convention, R0449 | a program that runs the ID loop on SEL0*, or evidence of what an internal drive answers; owner: the drive layer |
| **D1's configuration** DF0 present and empty, no external drives | configuration, R0449 — ratified with this ADR | Francesco adding a drive or a medium; owner: Francesco |
