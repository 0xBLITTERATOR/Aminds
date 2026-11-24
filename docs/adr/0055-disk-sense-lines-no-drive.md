# ADR-0055 — The internal drive, present and empty: the disk sense lines on CIA-A PA2–PA5, derived from CIA-B's SEL0* before every guest read

- **Status:** **RATIFIED by Francesco 2026-09-10 ("ratifico") — including D1's machine configuration: DF0 present and empty, no external drives. SHIPPED by R0452 (merged 2026-09-10).** The Gate 2 history (three blind Opus attempts) is in `releases/R0452_Disk_Sense_Lines/docs/adr_history.md`. **AMENDED by Amendment A2 (ADR-0091, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"):** D1's configuration gains the external drives as machine profiles (option (iii) in scope for Amiga-standard drives only); in a build with AM_EXT_DRIVES the select's application moves from the chipset to the bus (D2's row "not DF0", D3); SRC-DK1 becomes load-bearing and is resolved for node0111. Dated notes at D1 (iii), D2, D3 and the register rows.
- **Owner release:** R0452 (split from R0449 on 2026-09-10 under Manifest §28.3; the Gate 0–2 records remain in R0449's folder).
- **Amends in place (the complete surface):** ADR-0031 Context (`docs/adr/0031-*.md:68-71`, "No drive, no medium" → "the internal drive present, no medium"); ADR-0031 D2's absent-drive posture sentence (`:132-134` — STANDS unchanged: "no calls → read DMA waits indefinitely, DSKBYTR stays empty (faithful: no medium, no data)"); ADR-0031 D9's CIABPRB deferral (`:313-314` — **partially discharged**: the SELECT bits' meaning for the sense lines; step, side and motor stay deferred to the drive layer); ADR-0022 D1's wiring-data decision and the field comment `include/aminds/am_cia.h:177-186` (`port_a_input` bits 2–5 become derived wiring); `am_cia_port_a_pin`'s header comment (`am_cia.h:214-222` — for CIA-A bits 2–5 the value is as of the last PRA read, C-1); ADR-0022 D5's FLAG/INDEX deferral (unchanged, named).
- **Ground truth:** AHRM node0003 and node0006 (the built-in drive; up to three additional drives), node01AA (signals when driving a disk), node01AB (device I.D., Appendix H), node01A9 (summary table: the sense pins' 1 kΩ pull-ups), node0110 (J7 pin assignment), node0111 (identification mode, Appendix E), node0112 (limitations), node0114 (the internal drive's J10 connector), node00FB (external disk connector), node018F (Table 8-5), node018E (disk subsystem timing, Chinon), node0117/node014A (CIA port maps), node0135 (PBON); R0449 Gate 0 F-KS3 (`docs/research_gate0.md`, both sweeps' complete hit lists from their output); the host evidence of this ADR (D6: the gated runs, the PRB log). The ROM's behaviour on the host model is evidence about model + ROM, never a hardware source (milestone rule 2).

## Context

Kickstart 1.3's trackdisk selects DF0 through CIA-B PRB and reads CIA-A
PA2 (DSKCHANGE*), PA3 (DSKPROT*), PA4 (DSKTRACK0*), PA5 (DSKRDY*). The
model's CIA port inputs idle at `$FF` (ADR-0022 D1: "Ports A and B have
passive pull-up devices", node0131; "a read of the ports will return all
highs because of passive pull-ups", node0153). With PA2 at 1 the ROM, on
the host model, **arms a track read the model can never complete**
(ADR-0031 D2: "no calls → read DMA waits indefinitely") and parks in
exec's idle STOP for ever (readiness record Part D; Gate 0 investigation
§4(d)). Driving PA2 low lets the boot past that point into strap's
drawing of the hand. What the probe *concludes* is not decoded; that it
passes is observed (milestone rule 2).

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
  has a write-protected diskette installed."* node0110 pin 14: *"Asserted
  by selected, write-protected disk."*
- node01AA, TK0-: *"A selected drive pulls this signal low whenever its
  read-write head is on track 00."* node0110 pin 15: *"Asserted by
  selected drive when read/write head is positioned over track 0."*
- node01AA, RDY-: *"When a disk drive's motor is on, this line indicates
  the selected disk is installed and rotating at speed. The driver
  ignores this signal. When the motor is off this is used as a ID data
  line. See below."* — "the driver ignores" attaches to the motor-on
  READY meaning, and **"ID" links to node01AB** (Appendix H, Device
  I.D.). node018F PA5: *"The drive will pull this line low when the motor
  is known to be rotating at full speed. This signal is only valid when
  the motor is ON, at other times configuration information may obscure
  the meaning of this input."* (it says nothing of an empty drive — an
  abstention on that case, consulted, m-1). node0110 pin 1: *"If motor
  on, indicates disk installed and up to speed. If motor not on,
  identification mode. See below."* — whose "See below" is **node0111**
  (Appendix E, Identification Mode).
- The two identification nodes: **node01AB** gives the sequence — motor
  on, select, deselect, motor off, select, deselect, then 32
  select/read-RDY/deselect iterations (34 selects in all) — and *"Convert the 32 values of RDY- into a two 16-bit
  word … This 32-bit quantity is the device I.D."*, with a table whose
  first rows are *"0000 … 0000 Reserved ($0000 0000)"* and *"1111 …
  1111 Amiga standard 3.25($FFFF FFFF)"*; it says nothing about
  inverting the line. **node0111** gives the same loop for *"an external
  device"*, the table *"$0000 0000 - no drive present. $FFFF FFFF -
  Amiga standard 3.25 diskette."*, and *"The serial input data is active
  low and must therefore be inverted to be consistent with the above
  table."*
- The population: node0117/node014A/node018F — PB3 SEL0* selects the
  **internal** drive, PB4/5/6 SEL1*/2*/3* the **external** 1st/2nd/3rd;
  node00FB (A500 external disk connector): *"SEL1B* is not drive 1, but
  rather the first external drive. Not all select lines may be
  implemented."*; node0112: *"A maximum of 3 external devices may reside
  on this interface, but specific implementations may support fewer
  external devices."*; **node0114** (Internal Connectors / Internal
  Disk, J10): the internal drive's own connector — SEL0B* pin 10, CHNG*
  2, TK0* 26, WPRO* 28, RDY* 34, and a drive-0 motor line MTR0D* (pins 4
  and 16) instead of the external interface's MTRXD*.
- The pull-ups: node01A9 (summary table): the sense pins RDY- (1),
  CHNG- (11), WPRO- (14), TK0- (15) are class *"I/O input in driver, but
  bidirectional input (1k pullup)"*.

## Decisions

### D1 — The machine: DF0 present and empty; no external drives (a configuration statement — Francesco's)

**The reference A500 has its internal drive DF0 present — node0003:
*"Built-in 3.5 inch double sided disk drive with expansion floppy disk
ports for connecting up to three additional disk drives"*; node0006:
*"Floppy disk storage is provided by a built-in, 3.5 inch floppy disk
drive"*; node0114 is Appendix E's (unqualified) internal-connector listing,
read for the reference machine — with no diskette in it; no external drive is attached
(node00FB, node0112: the external selects may be unimplemented or
unpopulated); no medium exists anywhere.** It reconciles with ADR-0031:
the DRIVE exists (it answers the sense lines); the MEDIUM does not, and
ADR-0031 D2's ratified posture — *"no calls → read DMA waits
indefinitely, DSKBYTR stays empty (faithful: no medium, no data)"* —
stands verbatim (m-8: whether a present, empty drive delivers any words
to a non-sync read is not in the corpus; D4 names it for the drive
layer).

The configuration alternatives, in one place (m-7):
- **(i) DF0 present and empty — chosen.** The reference A500 as it
  ships; the boot passes the probe on the host (D6).
- **(ii) No drive at all** — ADR-0031's literal "no drive, no medium".
  Faithful to a machine without a drive, which the reference A500 is not
  (node0114 documents its internal connector). Observed (model + ROM): with
  SEL0* low the pulled-up PA2 reads 1, the ROM arms a track read, and the
  boot stalls; that the ROM "believes a diskette is present" is the
  HYPOTHESIS the observation is consistent with.
- **(iii) DF0 plus one or more external drives.** Out of scope: an
  external drive answers node01AB's identification sequence with its
  device I.D., which needs the drive layer's shift register.

> **[Amendment A2 to ADR-0055 (ADR-0091 D1.4, D4.3, D4.4, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** Option (iii) is IN SCOPE as machine profiles (his "a: profilo di macchina (Recommended)"), for Amiga-standard 3.5-inch external drives only: their identification, $FFFF FFFF after node0111's inversion, is RDY* LOW on all 32 iterations, so no shift register is needed for it [INF, ADR-0091 D4.3]; other units need the shift register and stay out of scope (R-XD-525). The reference profile (`am_machine_profile_a500_pal`) is still (i): DF0 alone (ADR-0091 D1.2).
- **(iv) DF0 with a medium (an ADF).** Out of scope for R0449: the ADF
  layer is release 2 (D4); it is the configuration that boots Workbench.

### D2 — The four lines, as a function of what is selected

Let `sel0` be CIA-B PB3's **pin** level (D3).

| selected | PA2 CHNG* | PA3 WPRO* | PA4 TK0* | PA5 RDY* | standing |
|---|---|---|---|---|---|
| DF0 (`sel0` = 0) | **0** | 1 | 1 | 1 | PA2, PA3 SOURCED (node01AA, node0110); PA4 CONVENTION C-DK1; PA5 with the motor on SOURCED (node01AA: nothing "installed and rotating"; node018F abstains on the empty case), with the motor off CONVENTION C-DK2 |
| not DF0 (`sel0` = 1) | 1 | 1 | 1 | 1 | SOURCED: every sense line is driven by "a selected drive" (node01AA's CHNG-, WPRO-, TK0- entries literally; RDY-'s "the selected disk"); SEL1–3* select nothing on this machine (D1); the lines sit at their pull-ups (node01A9's 1 kΩ on pins 1, 11, 14, 15; the CIA's own passive pull-ups, ADR-0022 D1) |

Bit order spelled out: PA2 is bit 2 … PA5 is bit 5 of CIA-A's port A;
with DF0 selected, PA5..PA2 read `1 1 1 0` (`port_a_input & $3C =
$38`); otherwise `$3C`.

> **[Amendment A2 to ADR-0055 (ADR-0091 D1.4, D4.3, D4.4, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** In a build with AM_EXT_DRIVES the row "not DF0 (`sel0` = 1)" holds only while no attached external drive is selected: the bus composes the value as the AND of the answers of every attached drive whose own select (SEL0*-SEL3*, PB3-PB6) is low, `$3C` with none selected [the AND of two: INF]; with no drive attached it returns this table's values ($38 with SEL0* low, $3C otherwise). On the DF0 profile the values are this table's (ADR-0091 D4.4; spec 5.2).

**The identification protocol on the unpopulated external selects —
evidence, a source conflict, and a register row (B-1).** A program that
runs node01AB's sequence on SEL1–3* reads RDY* = 1 on all 32 iterations
(pull-ups). The two identification nodes disagree on what that means:
node0111 inverts ("active low and must therefore be inverted") and reads
`$0000 0000` = *"no drive present"*; node01AB states no inversion and
lists `$0000 0000` as *"Reserved"* and all ones as *"Amiga standard
3.25"*. **Weighing (protocol B-ii/B-iii):** node0111 is the only node
that states an inversion; node01AB abstains on the point — it neither
affirms nor denies one — so node0111 governs the inversion; the label of
`$0000 0000` ("no drive present" in E, "Reserved" in H) is a genuine
conflict with no model impact (the model decides the line, not the
label) and is recorded as **SRC-DK1**. The rejected reading, named (m-1):
node01AB taken literally — no inversion — would decode the pull-up
all-ones as `$FFFF FFFF`, "Amiga standard 3.25", i.e. a standard drive on
every unpopulated select; node0111's explicit inversion governs instead.

**Host evidence (model + ROM, milestone rule 2) — observed:** on the
current main library with the gated derivation emulated
(`research/Historical_Boot_Readiness/tools/ks_prb.c`, built as
`gcc -O2 -I include -o ks_prb research/Historical_Boot_Readiness/tools/ks_prb.c build/libaminds_machine.a`;
`runs/ks13_gated_prb_450.log`, 450 frames, CIA-B PB pins sampled at
instruction granularity), Kickstart 1.3 runs node01AB's sequence on each
of SEL1*, SEL2*, SEL3* at frame 108 — 34 select falling edges per unit
(one with the motor on, 33 with it off; steps 3–4 in one PRB write); on
DF0 none of that pattern (30 select edges at frames 320–445, motor off,
around step pulses); DF1–3 are never selected again in 450 frames; no
stall. **Inferred (HYPOTHESIS, consistent with the observation and with
node0111's inverted reading):** that the ROM concluded "no drive" on
DF1–3.

**C-DK2 (DF0's RDY* with the motor off).** What the corpus says about
the identification mechanism's scope: node0111 describes it "from an
external device", and node01AB sits under the *External* Disk Connector
Interface — neither states it for the internal drive, so whether an
internal drive presents an ID stream is not in the corpus. Beside that,
the motor statements do NOT exclude the internal drive from latching the
motor line: node018F PB7 — *"Each drive will latch the motor signal at
the time its select signal turns on"*; node01AA — MTRXD- *"is the motor
control line for all four disk drives"* and *"All external drives must
have logic equivalent to a D flip-flop"*. (node0114's MTR0D* on the
internal connector is at most an inference about separate wiring, and is
not relied on.) Observed: Kickstart 1.3 does not run the sequence on DF0
(host PRB log, 450 frames). The model presents RDY* = 1.

**C-DK1 (TK0* = 1 on DF0).** The sources define TK0* by the head's
position; the model has no head. "Not over track 0" keeps a program from
concluding a position the model cannot hold; a program that steps
outward until TK0* goes low would step for ever — the drive layer's cue.

### D3 — Where and when: refreshed before every guest read, from the pin, through two CIA entries

**Staleness is made unobservable to the guest, not impossible to store**
(C-1). The four bits are visible to a guest only through a read of CIA-A
PRA — every CPU access to a CIA goes through `am_memory.c`'s one byte
read and one byte write function, and nothing else in `src/` reads CIA-A
bits 2–5 (verified at Gate 2 attempt 2, §6 Q1). **Immediately before
every such read the machine recomputes them** from CIA-B PB3's pin. The
value is stored in `port_a_input` between reads — a cache of the wiring,
correct as of the last PRA read — so no write, DDR change, timer
underflow or RESET can reach the guest stale. Readers OUTSIDE the guest
(a debugger, a state dump, a future drive-layer diagnostic) must call
`am_chipset_disk_sense` first — the rule ADR-0054 D4 set for
`am_chipset_denise_sync` — and `am_cia_port_a_pin`'s header comment says
so for CIA-A bits 2–5.

> **[Amendment A2 to ADR-0055 (ADR-0091 D1.4, D4.3, D4.4, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** In a build with AM_EXT_DRIVES the chipset no longer applies SEL0* itself: `am_chipset_disk_sense` takes the value as the bus composes it (D2's note above), and the bus reads the selects through `am_chipset_disk_drive_pins`, which then also returns PB4-PB6 (SEL1*-SEL3*). The refresh's site and timing (before every guest read of CIA-A PRA, from the pins) are unchanged (ADR-0091 D4.4; spec 5.1, 5.3).

- **The pin, not the register:** a new public CIA entry
  `int am_cia_port_b_pin(const am_cia_t *cia, uint8_t bit)` — PB `bit`'s
  effective level: the latch where DDRB makes it an output, the
  pulled-up input level where it does not, and node0135's PBON override
  on PB6/PB7 (ADR-0022 D5; the entry reuses the static `prb_read`,
  `am_cia.c:243-258`, so there is one spelling). PB3 (SEL0*) is not a
  PBON bit; the entry is general because the drive layer will read SEL3*
  through it.
- **The write, masked:** a new public CIA entry `am_status_t
  am_cia_port_a_input_bits(am_cia_t *cia, uint8_t mask, uint8_t value)`
  sets only the `mask` bits of `port_a_input`. The derivation calls it
  with the literal mask `0x3Cu` (pinned by the structural clause, C-2),
  so PA0 (OVL), PA1 (LED), PA6 and PA7 cannot be touched.
- **The function:** `am_status_t am_chipset_disk_sense(am_chipset_t
  *chipset)` in `am_chipset.c` — the module that owns both CIAs — reads
  `am_cia_port_b_pin(&chipset->cia_b, 3u)` and writes CIA-A through
  `am_cia_port_a_input_bits(&chipset->cia_a, 0x3Cu, sel0 ? 0x3Cu :
  0x38u)`. It returns `AM_ERROR_INVALID_ARGUMENT` for NULL and
  `AM_ERROR_NOT_INITIALIZED` for an uninitialised chipset, AM_OK
  otherwise (m-6).
- **The call site:** `src/machine/am_memory.c`'s CIA read dispatch
  (`:560-564`), immediately before `am_cia_read`, when the target is
  `&memory->chipset->cia_a` and the register is PRA:
  `(void)am_chipset_disk_sense(memory->chipset);` — its status discarded
  for the structural reason the same function already gives for
  `am_cia_read` (`:540-551`): an attached chipset is always initialised
  (`am_machine_init` is the one wiring site), and a failure would leave
  the previous (pulled-up or last-derived) value, never an invented one.
  Memory→Chipset calls from this function family are the ratified
  direction (the OVL clause, `:642-646`; `am_chipset_custom_strobe`,
  `:632`).
- **State and determinism:** no new field; `sizeof(am_machine_t)`
  unchanged. Two machines on identical trajectories perform identical
  reads, so the existing `machine_state_equal` memcmps, which cover
  `port_a_input`, need no new instrument (m-4: the count is not stated —
  they are in eighteen test files today).
- **Timing (B-2):** *the corpus gives no select-to-sense settling time.
  The only timing it gives around a select edge is node0110 pin 8's
  1.4 µs MTRXD* setup and hold, a constraint on the system, not on the
  drive's outputs. The model answers at the ESYNC anchor of the PRA
  read, which ADR-0024 D2/D4 place (D2's 5..9 CCK transfer, D4's anchor)
  at least one E period after the PRB write's own anchor.* The disk
  timing node node018E (Chinon diagrams, with the caution "you should
  avoid using this information in applications") times DRIVE SELECT →
  STEP (1 µs min) and STEP → TRACK 00, but no sense output against a
  select — so the absence claim holds.

### D4 — What it does not decide

A drive with a diskette and the ADF layer (release 2 — it replaces D2's
DF0 row with the drive's state and retires C-DK1/C-DK2); whether a
present, empty drive delivers words to a non-sync read (m-8, the drive
layer's question); external drives and their device I.D. (a configuration
change, D1 (iii)); the INDEX* pulse on CIA-B FLAG (ADR-0022 D5's deferral);
step, side and motor semantics (ADR-0031 D9's remaining deferral);
DSKBYTR and the DMA data path (ADR-0031 D2); any statement about what
trackdisk concludes (evidence only, D6).

### D5 — Tests and checks

`tests/machine/test_disk_sense.c`, in `verify`, through the machine's
timed CIA path (CPU-visible reads of `$BFE001`, writes of `$BFD100` and
`$BFD300`):
1. Reset → PA5..PA2 read `1111` (DDRA input on those bits).
2. DDRB bit 3 output, PRB bit 3 low (DF0 selected) → `1110`; PRB bit 3
   high → `1111`.
3. Ordering: PRB bit 3 low written FIRST with DDRB bit 3 input → `1111`;
   then DDRB bit 3 made output → `1110` on the next read with no PRB
   write; then DDRB bit 3 back to input → `1111`.
4. SEL1*/SEL2*/SEL3* each low alone (outputs) → `1111`.
5. The answer is identical with PB7 (MTR*) low or high.
6. **Overlay hazard, output form:** CIA-A DDRA = `$03`, PRA = `$02` (the
   ROM's values at its OVL release); a PRA read with DF0 selected leaves
   PA0, PA1, PA6 and PA7 of `port_a_input` unchanged (asserted on the
   field before and after) and the memory overlay state unchanged.
7. **Overlay hazard, reset form (C-2):** from reset (DDRA = `$00`, PA0 an
   input, the overlay asserted), select DF0, read PRA, then write DDRA =
   `$00` so the re-derivation at `am_memory.c:642-646` runs: the overlay
   is still asserted and `port_a_input` bit 0 is still 1.
8. A CIA-A DDRA output bit among 2–5 overrides the derived input.
9. **RESET instruction:** after DF0 selected and a read, RESET
   (`am_machine.c:453-455` → `am_chipset_reset` → both CIAs re-init) →
   the next read `1111`.
10. **PBON:** CIA-B CRA PBON set with Timer A running — the DF0 answer
    is unaffected by underflows, and `am_cia_port_b_pin(cia_b, 6)`
    follows the timer's output.
11. The unit entries: `am_cia_port_a_input_bits` with mask `$3C` never
    changes bits 0, 1, 6, 7 for all 256 values; NULL and uninitialised
    rejected.

**Structural clause** (the counted-writer-set idiom of
`tests/check_blitter_structure.sh` (2)/(3) and
`tests/check_bus_discipline.sh` (4); registered in `verify` beside them —
`CMakeLists.txt` ~:3058-3063 and ~:3102), **over all of `src/`** (m-5:
the HAL includes `am_cia.h`, and a future fire-button driver would write
PA6/PA7; `tests/` is out of scope — `test_cia_core.c:152` writes the field
legitimately): `port_a_input` assigned only in `am_cia.c`;
`am_cia_port_a_input_bits(` called from exactly one function,
`am_chipset_disk_sense`, and there with the literal `0x3Cu` (C-2);
`am_chipset_disk_sense(` called from exactly one site, in `am_memory.c`;
and no `src/` caller passes `am_cia_port_a_pin(` a CIA-A bit 2–5.

### D6 — The end-to-end criterion, pre-declared and measured

It runs **outside `verify`** (the ROM never enters the tree; `verify`
runs on a clean checkout) as a Gate 3/4 instrument run whose log is the
committed evidence: the readiness instrument
(`research/Historical_Boot_Readiness/tools/ks_dryrun.c`) **unmodified, no
forced bit**, on the amended library, 500 PAL frames.

**GO** (what the instrument prints on its status line at frame 500):
`stopped=0`, `dsk_len=4000` (no read armed), `bplcon0=0302` and
`diwstrt=0581` (strap's own view — the copper list the Gate 0
investigation decoded at `COP2LC = $B888`), `pra=FC` (the sign that the
gating is active: the ungated run ends at `F8`, the difference coming
from a read-modify-write of PRA with DF0 deselected — m-2), and the PC
not parked at `$FC0F94`. **NO-GO:** `stopped=1` at `$FC0F94` with
`dsk_len` armed (the pre-ADR behaviour), or any other end state; a NO-GO
goes back to Gate 1/Gate 2, never to a silent switch to an ungated form.

**Measured before ratification** — the gated derivation of D2/D3
emulated at instruction granularity (`tools/ks_gated.c`; it computes
SEL0* from CIA-B's PB3 pin and writes only PA2–PA5):
- current library, 500 frames (`runs/ks13_gated_500.log`): **GO** —
  `stopped=0 dsk_len=4000 bplcon0=0302 diwstrt=0581 pra=FC`, the PC in
  graphics' flood scanner. The gated and ungated runs match at every
  status line except the PRA latch, so **no control-flow decision in 500
  frames depended on PA2–PA5 read with DF0 deselected**; anything beyond
  that is HYPOTHESIS (m-2);
- the LINE-corrected scratch library of R0450's Gate 0, 700 frames
  (`runs/ks13_gated_lineFix_700.log`): **GO**, and by frame 400
  `dmacon=03D0`, `color1=000` — the ROM's hand screen
  (`runs/ks13_gated_lineFix_700_hand.png`);
- the CIA-B PRB log (`runs/ks13_gated_prb_450.log`): the identification
  sequence on SEL1–3* at frame 108, none on DF0 (D2) — sampled at
  instruction granularity, which cannot miss a select edge (each PRB
  write is its own instruction).

The hand itself is R0450's acceptance, not this ADR's.

## Alternatives considered and rejected

- **(A) Drive PA2 low unconditionally** (the Gate 0 experiments' form).
  Rejected: every sense line is driven by "a selected drive"; with DF0
  deselected the hardware reads pull-ups (node01A9).
- **(B) Configuration (ii), no drive at all** (the idle `$FF`). Rejected
  in D1: not the reference A500, and the boot stalls (measured).
- **(C) The drive layer now.** Rejected (§6.5): release 2; D2's DF0 row
  is its no-diskette subset and is replaced, not contradicted.
- **(D) RDY* low on DF0.** Rejected: nothing is installed and rotating
  (node01AA); node018F abstains on the empty case; the Gate 0 experiments
  showed the value irrelevant to the boot path.
- **(E) Gate on SEL0–3*** (revision 1). Rejected: three external drives
  no source and no configuration decision puts there.
- **The seam:** (E1) derive at the PRB write — rejected: the event set is
  not closed (DDRB writes; PBON underflows); (E2) derive per colour clock
  — rejected: a per-CCK cost for a value read a few times per second;
  (E3) a CIA-side input-provider callback — rejected for now: it moves
  board wiring into the chip's interface and every port read of both
  CIAs pays an indirect call; named as the drive layer's option; (E4) a
  bound drive object now (`am_kbd_bind`'s shape) — rejected (§6.5): an
  object with no state beyond a table; (E5, chosen) refresh before every
  CIA-A PRA read, from the pin, through two public CIA entries.

## Consequences

The host boot passes the trackdisk probe with the gated derivation and,
with R0450, reaches the hand screen (D6, measured). One configuration
statement, one function, two public CIA entries, one call site, one test
suite, one structural clause; ADR-0031 and ADR-0022 annotated in place at
the passages in the header. `sizeof(am_machine_t)` unchanged; every golden
and frozen guest unaffected — no frozen guest reads CIA-A PRA with DF0
selected (verified at Gate 4, not assumed).

## Future implications

- **Release 2 (the drive and ADF layer)** replaces D2's DF0 row with a
  drive's state (a diskette, a change latch reset by a step, a head, a
  motor, write protection, INDEX on CIA-B FLAG), reusing
  `am_cia_port_b_pin` and the D3 call site, or (E3)'s provider; it
  retires C-DK1/C-DK2 and answers m-8's question.
- **External drives** (configuration (iii)) need node01AB's I.D. shift
  register on RDY*, clocked by the select cycles; SRC-DK1's label
  conflict does not affect that model.

> **[Amendment A2 to ADR-0055 (ADR-0091 D1.4, D4.3, D4.4, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** Done for the Amiga-standard drive without the shift register (D1 (iii)'s note); SRC-DK1 is load-bearing from ADR-0091 (its Context 3).
- **Other ROMs** read the same lines; the decision is the wiring.

## Register rows (entered as PROPOSED in `HISTORICAL_BOOT_MILESTONE_STATE.md` with this revision — m-9)

| row | status | trigger; owner |
|---|---|---|
| **C-DK1** TK0* = 1 on DF0 (no head position modelled) | convention, PROPOSED (R0449) | a program that steps outward waiting for TK0*, or hardware evidence of a head-less answer; owner: the drive layer (Historical Boot release 2) |
| **C-DK2** RDY* = 1 on DF0 with the motor off — the internal drive's ID answer is not in the corpus (node0111 "from an external device"); Kickstart 1.3 does not identify DF0 (host PRB log, 450 frames) | convention, PROPOSED (R0449) | a program that runs the identification sequence on SEL0*, or evidence of what an internal drive answers; owner: the drive layer |
| **SRC-DK1** the `$0000 0000` I.D. label: "no drive present" (node0111) vs "Reserved" (node01AB); node0111 alone states the inversion; node01AB read literally (no inversion) would decode the pull-up all-ones as "Amiga standard 3.25" — the rejected reading | source conflict, no model impact, PROPOSED (R0449) | an authorized source that settles the label (the RKRM *Devices* manual, when available); owner: R0449 / the drive layer *[Amendment A2 to ADR-0055 (ADR-0091 D1.4, D4.3, D4.4, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"): "source conflict, no model impact, PROPOSED" becomes "load-bearing from ADR-0091; resolved for node0111 by GATE0_RESEARCH_PROTOCOL rule B-ii": node0111 is the only node that speaks to the polarity of the bits on the wire, node01AB abstains; RKRM `resources/disk.h` (V37) agrees with node0111 after its inversion for the $0000/$FFFF pair only (ADR-0091 Context 3).]* |
| **D1's configuration** DF0 present and empty, no external drives | configuration, RATIFIED 2026-09-10 | Francesco adding a drive or a medium; owner: Francesco *[Amendment A2 to ADR-0055 (ADR-0091 D1.4, D4.3, D4.4, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"): the trigger FIRED for the drives: Francesco added DF1-DF3 as machine profiles (Roadmap v2.4, "a: approvo (Recommended)"; his "a: profilo di macchina (Recommended)"); the reference profile keeps DF0 alone.]* |

## Amendment A1 (R0471, RATIFIED 2026-09-19, revision 2) — the fire-button seam D5 anticipated: a second named caller, with its own literal mask

**Status: RATIFIED by Francesco, 2026-09-19 ("Ratifico tutte le adr"),
revision 2**, together with **ADR-0034 Amendment A1 revision 8** — one decision
in two documents, and the pair he was asked to take together. **This one could
not have stood alone:** without it the fire button and the left mouse button
cannot reach CIA-A at all, because D5's structural clause fences the only entry
that writes PA6/PA7.

*Revision 2 (2026-09-19) redates revision 1, which was dated 2026-09-18 and kept
that date after two normative paragraphs were added on the 19th — the NULL and
uninitialised guards, and the statement that the fire entry carries no
call-site clause. A heading that outlives its own normative changes misdates
what is being ratified.*

**Why this amendment exists, in D5's own words.** D5's structural clause is
scoped *"over all of `src/`"* and states its reason inline: *"(m-5: the HAL
includes `am_cia.h`, and **a future fire-button driver would write PA6/PA7**)"*.
**That driver is R0471.** The clause was written in anticipation of this exact
release, which is why the correct move is to amend it deliberately rather than
to route around it — and why R0471's Gate 0 record was **wrong** to call
`am_cia_port_a_input_bits` a seam that "exists and is FREE". It is deliberately
fenced, and the fence works: the guard's clause (2) demands exactly three
arguments and the **literal** text `0x3Cu`, so strict that even
`(uint8_t)0x3Cu` fails it (`tests/check_disk_sense_structure.sh:58,:189`).

**What D5 actually protects, and what it does not.** Its purpose is that **the
disk derivation** cannot reach PA0 (OVL), PA1 (LED), PA6 or PA7 — not that
those pins are unreachable by anything. The left mouse button and the fire
buttons live on PA6/PA7 (node0117, node012E, node0183: *"The fire buttons for
ports 0 and 1 are connected to bits 6 and 7 of CIAAPRA"*, active low). Admitting
a second caller with a **disjoint** literal mask preserves the property D5
exists for, exactly.

### A1.1 — The decision

**D5's structural clause is amended to a two-caller set**, each with its own
literal mask, the masks disjoint:

| caller | literal mask | reaches |
|---|---|---|
| `am_chipset_disk_sense` | `0x3Cu` | PA2–PA5, the disk sense lines (unchanged) |
| `am_chipset_fire_pins` | `0xC0u` | PA6, PA7 — the fire buttons and the left mouse button |

**The second caller is named, not described (C-1).** D5's idiom is a counted
set of **named** functions and `check_disk_sense_structure.sh` attributes by
name, so "the pointing model's port-A entry" would have been unimplementable
as a guard clause.

**ITS SIGNATURE IS FIXED HERE, AND ONLY HERE (B-1).**

```c
am_status_t am_chipset_fire_pins(am_chipset_t *chipset, uint8_t value);
```

**Its guards match every sibling seam:** `AM_ERROR_INVALID_ARGUMENT` for a NULL chipset and
`AM_ERROR_NOT_INITIALIZED` for an uninitialised one, before anything is
written — the same two `am_chipset_disk_sense` returns and the same shape
`am_chipset_pot_pins` and `am_chipset_joy_pins` carry. **An entry admitted to a
guarded seam must not be the one entry that trusts its caller.**

**And it carries NO call-site clause, deliberately.** D5
binds `am_chipset_disk_sense` to a single site in `am_memory.c` because the
disk derivation has a *before-the-read* obligation: the sense lines must be
re-derived before every guest PRA read, and a second caller would break the
guarantee. **The fire pins have no such obligation** — they are a level the
model asserts at its own cadence and the guest reads whenever it likes — so
binding them to a site would constrain nothing and forbid the per-field
re-assertion ADR-0034 A1.2(9) requires. The asymmetry is correct on the merits
and is stated here so a later reader does not read it as an omission.

**The mask is a literal inside the body and never a parameter**, and the
argument is **composed into a local** before the call, exactly as
`am_chipset_disk_sense` does and for the reason its own comment gives: the
guard *"reads this call's arguments from its own line and FAILS CLOSED on any
nested parenthesis"*. So the body is

```c
if (chipset == NULL)            return AM_ERROR_INVALID_ARGUMENT;
if (!chipset->initialized)      return AM_ERROR_NOT_INITIALIZED;
value = (uint8_t)(value & 0xC0u);
return am_cia_port_a_input_bits(&chipset->cia_a, 0xC0u, value);
```

*(An earlier draft of ADR-0034 A1 wrote `am_chipset_fire_pins(chipset, 0xC0u,
…)`, passing the mask through. That function could not pass the guard this
amendment requires — two documents naming one function with two incompatible
shapes, which A1.1's own last sentence forbids. ADR-0034 A1 states no
signature of its own; this is the single place it is stated.)*

`0xC0u` is free: it occurs nowhere in `am_cia.c`, `am_chipset.c` or
`am_cia.h`, and PA6/PA7 exist today only in prose. The clause's other three
legs are **unchanged**: `port_a_input` assigned only in `am_cia.c`;
`am_chipset_disk_sense(` referenced from exactly one site in `am_memory.c`; no
`src/` caller passes `am_cia_port_a_pin(` a CIA-A bit 2–5.

### A1.2 — What must change with it

1. **`tests/check_disk_sense_structure.sh` clause (2)** becomes a
   counted-writer-set of **two PAIRS**, each pair binding one named function
   to one literal mask — **`am_chipset_disk_sense` with `0x3Cu` and
   `am_chipset_fire_pins` with `0xC0u`, and no other combination of the two**.
   It still fails on any third reference and still rejects a cast. The idiom
   is unchanged; only the admitted set grows by one, deliberately and by name.

   **The pairing is normative, not incidental (B-2).** An earlier wording said
   "two named functions with their two literal masks", which admits a
   set-to-set reading under which `am_chipset_disk_sense(…, 0xC0u, …)` passes
   — **the disk derivation writing the fire buttons**, which is exactly what
   A1.3 rejects *"outright"* and what D5 exists to prevent.

   **What the guard does today, read rather than assumed.** It does **not**
   pair them. It applies two *independent* filters to the same reference set:
   the referencing function must be `am_chipset_disk_sense`
   (`check_disk_sense_structure.sh:172-174`), and — separately — every mask
   argument must be the literal `0x3Cu` (`:189-191`). Under one admitted
   caller the two are indistinguishable from a pairing, which is why the
   distinction has never mattered. **With two callers they are not**: the mask
   filter as written would demand `0x3Cu` of `am_chipset_fire_pins` too and
   reject it outright. So the guard must be *rewritten* to test pairs, not
   merely *extended* — and the amendment says so rather than claiming the code
   already does it. *(An earlier wording of this paragraph asserted exactly
   that, and was false: a citation defect inside the sentence repairing a
   citation defect.)*
2. **`tests/machine/test_disk_sense.c` case 11** gains the complementary
   assertion: `am_cia_port_a_input_bits` with mask `0xC0u` **never changes bits
   0–5**, over all 256 values — the mirror of the existing `0x3Cu` sweep, which
   stands unchanged.
3. **`tests/machine/single_tu_link_stubs.c` is NOT touched** — and the reason
   is its own header: it exists because two frozen releases compile
   `am_chipset.c` into themselves, and *"Any future release that adds another
   cross-module reference from `am_chipset.c` extends this file."* The pointing
   model is **not** called from `am_chipset.c`, so no new cross-module
   reference appears and the frozen harnesses stay byte-identical.
4. **FOUR stale citations in D5's ratified text, repaired at ratification —
   one found by a reviewer, three by this session's own sweep afterwards.**
   The pinned blast-radius rule says the affected artefacts are found by
   sweeping, and the first sweep covered the wrong line range:
   - the guard's registration is cited as *"`CMakeLists.txt` ~:3058-3063 and
     ~:3102"*; those lines now carry CPU test suites and the guard is at
     **`:3315`**;
   - **the entry is given as one-argument**, `am_chipset_disk_sense(am_chipset_t
     *chipset)`, while the shipped function takes two —
     `(am_chipset_t *chipset, uint8_t sense_bits)` (`am_chipset.h:3592`,
     `am_chipset.c:3415`), amended by ADR-0061 for the drive layer;
   - the CIA write is quoted inline as
     `am_cia_port_a_input_bits(&chipset->cia_a, 0x3Cu, sel0 ? 0x3Cu : 0x38u)`;
     the shipped body composes a local first — `value = sel0 ? (uint8_t)0x3Cu :
     sense_bits;` — **because the guard fails closed on a nested parenthesis**,
     and the `0x38u` literal is now `sense_bits`;
   - the call site is cited at `am_memory.c` *"`:560-564`"* and is at **`:599`**;
     the RESET path is cited at `am_machine.c` *"`:453-455`"*, which is ADR-0023
     commentary, and is at **`:504`**.

   None of these changes anything D5 decides, and none is this amendment's
   defect. They are repaired in the same pass because a second reader should
   not have to rediscover them.

### A1.3 — Alternatives

- **Reach PA6/PA7 by writing `port_a_input` directly.** Rejected: clause (1)
  confines that field to `am_cia.c`, and the confinement is the point — board
  wiring goes through the entry, never the field.
- **Widen `0x3Cu` to cover PA6/PA7.** Rejected outright: it would let the
  **disk derivation** write the fire buttons, destroying precisely the property
  D5 exists to guarantee.
- **Leave D5 alone and put the buttons somewhere else.** There is nowhere else:
  node012E's Appendix F table fixes `BFE001 pra /FIR1 /FIR0 …`, and the guard
  correctly forbids any second caller. Routing around a guard that is doing its
  job is how a guard gets quietly relaxed (R0467 Gate 2, C4).

### A1.4 — Decisions for Francesco

1. **Ratify together with ADR-0034 Amendment A1.** Neither is implementable
   alone: without this one the fire button cannot reach CIA-A; without that one
   there is nothing to deliver.
