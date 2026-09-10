# R0449 — Gate 0 research record (opened 2026-09-10; IN PROGRESS)

Protocol: `docs/guides/GATE0_RESEARCH_PROTOCOL.md` (two families —
completeness with per-node dispositions; source weighting). Corpus: the
AHRM node cache (`scratchpad/ahrm_full/`, 746 nodes; content sweeps with
`LC_ALL=C /bin/grep -a`). The RKRMs are NOT available locally (readiness
record, Part B); every fact that needs them is labelled. The ROM's own
behaviour on the host model is EVIDENCE about model + ROM, never a
hardware source (milestone rule 2). Seed: `research/Historical_Boot_Readiness/findings.md`
— its sweeps are re-run here where a fact is decided.

## F-KS1 — The ROM image, its entry and its size (SOURCED)

- node0171: the reset ROM copy at `$000000`; word 0 an ID, word 1 `JMP`
  (`$4EF9`), the next two words the initial PC; "The OVL bit in one of
  the 8520 Chips disables the overlay."
- node02E3: the ROM size is read at `ROMEND − $14`; the initial PC at
  `4(a0)`.
- Read from the image (offsets): `$0000` `1111 4EF9 00FC 00D2`
  (ID, JMP, PC `$FC00D2`); `$000C` `0022 0005` (34.5); `$03FFEC`
  `0004 0000` (size 256 KB — matches node02E3). Sha256 `ee05862d…`,
  262,144 bytes, native order.
- Model: `am_memory_load_rom` accepts exactly this size onto the ratified
  window `$FC0000–$FFFFFF` (ADR-0016 D1); the host dry run confirms the
  reset takes SSP `$11114EF9` / PC `$FC00D2` and runs (readiness Part D).

## F-KS2 — Reset, overlay and the first instructions (SOURCED + EVIDENCE)

- node0171 (as above) and ADR-0016 D4/D5 (the overlay derived from CIA-A
  PRA bit 0 after any PRA/DDRA write; 256 KB overlaid — H-M6's width
  convention).
- Evidence (readiness Part D, `ks13_18s.log:2`): by frame 17 CIA-A
  `DDRA=$03 PRA=$02` — the ROM drove OVL low and the LED bit high — and
  `ovl=0`; the feared push under the overlay (G3) did not occur: no step
  failure, execution continued into exec. H-M6 stays a convention with
  its trigger (an access in `$040000–$07FFFF` under OVL, never observed).

## F-KS3 — The disk sense lines with no drive / no diskette (SOURCED) — the fact this release decides

Sweep `CHNG|DSKCHANGE|DSKRDY|RDY-|TK0|DSKTRACK0|WPRO|DSKPROT` over the
corpus → node0117, node014A (CIA-A port maps: PA5 RDY*, PA4 TK0*, PA3
WPRO*, PA2 CHNG*), node018F (Table 8-5), node01AA (the disk interface
signals), node0110 (pin list — read: signal names only). All read;
dispositions: 0117/014A used (the port bits), 018F/01AA used (the
semantics), 0110 index only.

**REPAIRED TWICE (Gate 2 attempts 1 and 2).** Attempt 1 found node0111
unswept; attempt 2 found that the repair had again listed hits from
memory rather than from the sweep's output (protocol A-ii, repeated by
the repair — the lesson: **a disposition table is generated from the
command's output, never typed**), and that node01AB — the actual target
of node01AA's RDY- "See below" ("ID" links to node01AB) — was unread,
while node0111 is node0110 pin 1's "See below". Both sweeps, complete,
from their output on the cache (746 nodes, `LC_ALL=C /bin/grep -a -l -E`):

*Sweep 1 — `CHNG|DSKCHANGE|DSKRDY|RDY-|TK0|DSKTRACK0|WPRO|DSKPROT` —
11 nodes:*

| node | title | disposition |
|---|---|---|
| 00FB | E / Amiga I/O Connector Pins / External Disk | USED — the A500 DB23; "SEL1B* is not drive 1, but rather the first external drive. Not all select lines may be implemented." (D1) |
| 0110 | E / External Disk Interface Spec. / Pin Assignment (J7) | USED — pins 1, 11, 14, 15 (the four lines), pin 8 (MTRXD* setup/hold — a system constraint, not a sense timing) |
| 0114 | E / Internal Connectors / Internal Disk | USED — the internal drive's J10: SEL0B*, CHNG*, TK0*, WPRO*, RDY*, MTR0D* (D1, C-DK2) |
| 0117 | E / Port Signal Assignments for 8520 CIAs | USED — PA2–PA5, PB3–PB6 |
| 012E | F 8520 CIAs (appendix main node) | consulted — the CIA-A/B address map; duplicates 014A's port bits |
| 014A | F 8520 CIAs / Port Signal Assignments | USED — the port bits (corroborates 0117) |
| 018F | 8 / Disk Timing / CIAAPRA/PRB — disk selection, control and sensing | USED — Table 8-5 (PA2's "remains low until a disk is inserted AND a step pulse is received"; PA5 abstains on the empty case) |
| 01A9 | H External Disk Connector Interface / Summary Table | USED — the sense pins' class "I/O … (1k pullup)" (D2's not-DF0 row) |
| 01AA | H External Disk Connector Interface / Signals When Driving a Disk | USED — the four lines' semantics; RDY-'s "See below" → 01AB |
| 01AB | H External Disk Connector Interface / Device I.D. | USED — the identification sequence; its I.D. table ("Reserved ($0000 0000)", "Amiga standard 3.25($FFFF FFFF)"); no inversion stated (SRC-DK1) |
| 025F | D Index | index |

*Sweep 2 — `CHNG|DSKCHANGE|DSKRDY|RDY[-*]|TK0|DSKTRACK0|WPRO|DSKPROT|SEL[0-3]|identification`
— 26 nodes (sweep 1's 11 plus):*

| node | title | disposition |
|---|---|---|
| 000C | 1 / Development Guidelines / 68010–040 compatibility | irrelevant (the exception frame's "type identification") |
| 0042 | A / STREQU, STRHOR, STRLONG, STRVBL | irrelevant (STRLONG "identification") |
| 0060 | (register table) | irrelevant (STRLONG's "identification"; the node also lists DENISEID) |
| 00A2 | C / Determining Chip Revisions | irrelevant (chip IDs) |
| 00A9 | C / Genlock Extensions | irrelevant (the ZDBPSEL bitplane-select bits) |
| 00AB | C / Other ECS Modifications | irrelevant |
| 00AD | C / ECS Registers | irrelevant |
| 00F6 | E / Parallel Port | irrelevant (parallel RDY*) |
| 0102, 0103, 0104 | E / Parallel Interface Spec. (J8, timing) | irrelevant (parallel RDY*) |
| 0111 | E / External Disk Interface Spec. / Identification Mode | USED — the loop "from an external device"; "$0000 0000 - no drive present"; "active low and must therefore be inverted to be consistent with the above table" (D2, SRC-DK1) |
| 018B | 8 / Controller Port / Digital I/O | irrelevant (POTGO bits 07-01, "chip revision identification number") |
| 0261 | Disk Index | index |
| 02C8 | K / AUTOCONFIG / Register Bit Assignments | irrelevant (board identification) |

*Reached by following links, not by either pattern (stated as such):*
node0003 and node0006 (Introduction — USED for D1: the built-in drive and "up to three additional disk drives"); node018E (Disk Subsystem Timing, Chinon diagrams — consulted: times DRIVE SELECT → STEP and STEP → TRACK 00, no sense output against a select; "avoid using this information in applications");
node0112 (External Disk Interface Spec. / Limitations — USED: "A maximum
of 3 external devices may reside on this interface, but specific
implementations may support fewer external devices"; point 3's device
pull-ups on the Amiga's open-collector outputs); node0135 (PBON — USED:
"overrides the DDRB control bit and forces the appropriate PB line to
become an output"; PB6 is SEL3*).

- node01AA, CHNG- (pin 11): *"A selected drive will drive this signal low
  whenever its internal 'disk change' latch is set. This latch is set
  when the drive is first powered on, or whenever there is no diskette in
  the drive. To reset the latch, the system must select the drive, and
  step the head. Of course, the latch will not reset if there is no
  diskette installed."* node018F PA2: *"The signal goes low whenever a
  disk is removed. It remains low until a disk is inserted AND a step
  pulse is received."*
- node01AA, TK0-: *"A selected drive pulls this signal low whenever its
  read-write head is on track 00."* (node018F PA4: the same, with the
  step-outward prohibition.)
- node01AA, RDY-: *"When a disk drive's motor is on, this line indicates
  the selected disk is installed and rotating at speed. The driver
  ignores this signal. When the motor is off this is used as a ID data
  line."* node018F PA5: *"only valid when the motor is ON, at other times configuration information may obscure the meaning of this input."*
- node01AA, WPRO-: *"A selected drive pulls this signal low whenever it
  has a write-protected diskette installed."*
- node018F PB7: *"All drive motors turn off after system reset. After
  turning on the motor, software must further wait for one half second
  (500ms), or for the DSKRDY* line to go low."*
- node01AA, DRESB-: at power-up the drives are reset (~1 s), at RESET
  ~17 µs; drives respond by shutting their motor flip-flops off.

*The paragraph below is rev 1's reading, SUPERSEDED by ADR-0055 rev 2
(which gates on SEL0* only — DF0 present and empty, no external drives —
and returns node01AA's "the driver ignores" to RDY-'s motor-on meaning,
citing node0111 for the motor-off one). Kept for the record.*

**What the sources decide, and what they leave to a convention.** All
four lines are driven by *a selected drive*; with DF0 selected and no
diskette: CHNG* LOW (the latch is set at power-on and cannot be reset
without a diskette) — SOURCED; WPRO* HIGH (no write-protected diskette
installed) — SOURCED; TK0* is about the head's position, undefined for
"no diskette" but a real drive's head parks somewhere — the model's
posture "no drive, no medium" (ADR-0031) makes TK0* HIGH the honest
answer until a drive layer exists — CONVENTION; RDY* HIGH with the motor
off (ID line, ignored by the driver) — SOURCED for the motor-off case,
and with the motor on and no diskette the line stays high ("indicates
the selected disk is installed and rotating") — SOURCED by reading.
With NO drive selected the lines are pulled up (the model's idle `$FF`
per node0131/node0153, already in place). **So the release's one
model-side fact is: with a drive selected and no diskette, CIA-A PA2
reads 0; PA3/PA4/PA5 read 1** — and the readiness dry run shows that
exactly this (PA2 low) is what lets the ROM past its disk probe.
Whether the model needs "selected" (CIA-B PRB SEL0* low) to gate PA2, or
may drive it low unconditionally in the no-drive posture, is a design
question for the ADR: unconditional is simpler and equals "no drive
answers"; gated is what the wiring does. Hardware returns CHNG* HIGH
when no drive is selected (pull-up) — SOURCED by the "a selected drive
will drive this signal low" wording.

## F-KS4 — Why no hand with the diskette absent (EVIDENCE — investigation running)

The readiness dry run's open question (Part D, D2 third bullet). The
Gate 0 host investigation (`docs/gate0_hand_investigation.md`, when it
lands) classifies it as model defect / ROM behaviour / undecidable, with
the register timeline and the polling loop decoded. **Until it lands,
the release's visible outcome is stated as "the first frame the ROM
paints", not "the hand screen".**

## F-KS5 — The ROM loading path on the target (a HAL build decision; no hardware fact)

Constraint (milestone rule 1): the image never enters the tree or a
pushed artefact. Options: (A) configure-time embedding from an
out-of-tree path (`AMINDS_KICKSTART_ROM`), generated header in the build
directory, `.gitignore`d, the `tools/embed_guest.py` shape — chosen as
the working option: it reuses a proven mechanism and keeps the flat
image self-contained (no SD file I/O exists in the HAL); (B) firmware
placement of the image at a fixed address via `config.txt` — NOT
verified against the Raspberry Pi firmware documentation (not local),
not asserted; (C) an SD-card file loader in the HAL — new HAL surface,
out of §6.5 for this release. Decision at Gate 1; the `.gitignore` entry
and a build-time check that refuses to embed anything not matching the
recorded sha256 are part of (A).

## F-KS6 — H-6 (interrupt entry short by 3..7.5 CCK): disposition in writing

ADR-0024 D5 records the deviation (one-sided, the model performs no IACK
cycle; hardware's autovectored acknowledge is an E cycle of 10..19
clocks) and names its resolution: "a dedicated release makes the entry's
IACK cycle ESYNC, reusing this mechanism unchanged." Its row's trigger —
"no later than the Historical Boot milestone opens" — has fired.
**Disposition: CARRIED into this milestone as its own release, R0451
(IACK as an ESYNC cycle; R0450 is the blitter LINE correction found by this Gate 0), opened after R0449's Gate 1 and before any
Historical Validation work** — not folded into R0449 (§6.5: R0449 is the
ROM path and the disk lines; the IACK cycle is a timing mechanism with
its own suites). Magnitude for R0449's purposes: at the boot's interrupt
rate (VERTB 50 Hz + CIA timers) the bias is well under 0.1 % of machine
time — it cannot change what the ROM paints; it is a fidelity debt, not
a boot risk (ESTIMATED from the rate; the release that repays it
measures it).

## Dependency analysis (model policy) — provisional

New architecture: NO new machine state; ONE new observable convention
(the disk lines under "no drive"), which amends ADR-0031's posture — an
ADR (small) or an amendment; a new HAL build path and runner (no HAL
boundary change: the runner is `guest.c`'s shape without the guest). If
F-KS4 finds a model defect, its own dependency analysis decides.
Provisional: Gate 2 by `gate-architecture-review` (Opus) for the ADR;
Gates 3–4 main session. **Decided at Gate 1 (2026-09-10), per Gate 2
attempt 1 §8: Gate 3 on Opus (`gate-new-mechanism-implementation`) —
rule 13's plain text for an escalated release; no Fable escalation.**
