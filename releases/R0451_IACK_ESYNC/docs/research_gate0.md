# R0451 — Gate 0 research record: the autovectored interrupt acknowledge

**Date:** 2026-09-10. **Scope:** the release document's questions 1 and
4 (sources; dependency analysis and model policy). Questions 2 and 3
(the measured blast radius, golden regeneration) are in
`blast_radius.md`, which this record cites for every measured number.

**Model and effort, as configured (No Magic, §7.2; rule 14):** this Gate
0 was executed by a subagent the main session launched, running on
**Opus 5** (`claude-opus-5`). The repository's `.claude/settings.json`
carries no model key (a `permissions` block only); the user-level
`~/.claude/settings.json` sets `model: claude-fable-5-1[1m]` for the main
session and carries no `effortLevel` key (read, not assumed). Rule 13 of
the Gate Model Policy puts Gate 0 on Sonnet; running it on Opus was the
orchestrating session's choice for a parallel Gate 0 and is recorded here
as a deviation from that default, not as an escalation decision (the
escalation decision is §5 below).

**Protocol:** `docs/guides/GATE0_RESEARCH_PROTOCOL.md`, both families.
Every sweep below is a bare-match node list (A-iv-quinquies), run with
`LC_ALL=C /bin/grep -a` (A-iv-bis); its output is committed verbatim as
`evidence/sweeps_out.txt`, produced by `evidence/tools/sweeps.sh`, and the
disposition tables in §6 are GENERATED from that file by
`evidence/tools/dispositions.py`, which refuses to run if any hit lacks a
disposition. Nothing in §6 was typed from memory.

---

## 1. The corpus, stated by page count (A-iv)

| source | form | what the page count says | what the text layer surrenders | the second mechanism for the rest |
|---|---|---|---|---|
| **M68000 8-/16-/32-Bit Microprocessors User's Manual** (Motorola 1993, Freescale reprint; "UM") | `MC68000UM.pdf`, 2,318,145 bytes, sha256 `89b690b1…efda18e1`, fetched this session from `cache.nxp.com/docs/en/reference-manual/MC68000UM.pdf` (the `www.nxp.com` path returned a 404 page) — 189 physical pages, the same 189-page reprint R0404/R0408 used | Sections 1–11, Appendix A, **Appendix B (pp. 185–189 = B-1…B-5)** | 184 pages carry text; **pp. 185–189 carry none** — they are five CCITT-G4 scans (2144 px wide; image objects 677/681/685/689/693), exactly as R0408 found | decoded with R0408's committed `g4dec.py` (every one of 13,512 rows closes at exactly 2144 px — re-measured), all five pages READ as images; Figures B-4/B-5/B-6's state axes counted programmatically (glyph clusters), §F-IA2 *[label corrected 2026-09-11, B-2: was §F-IA3]* |
| the UM's vector-drawn figures (e.g. Figure 5-11) | line art in the content stream, labels in the text layer | — | labels only | **rendered** from the page's path operators by `evidence/tools/pdfdraw.py` (no raster tool exists on this host) and read; label positions taken from the text matrix by `pdfpos.py` (§F-IA5 *[label corrected 2026-09-11, B-2: was §F-IA7]*) |
| **M68000 Family Programmer's Reference Manual** (M68000PM/AD Rev. 1; "PRM") | `M68000PRM.pdf`, 4,725,896 bytes, sha256 `06e4864b…9914661f`, fetched from `cache.nxp.com`; **RC4-40 encrypted** (Standard handler V1/R3) — the reason R0325 recorded it as unextractable | 646 physical pages | after decryption with the empty user password (verified against `/U`) and LZW decoding of the content streams (`pdfdecrypt.py`): 644 pages carry text | pp. 1 and 646 have no text layer: both are full-page DCT images, opened — the front cover ("PROGRAMMER'S REFERENCE MANUAL (Includes CPU32 Instructions)", M68000PM/AD REV. 1) and the back cover (Motorola contacts) |
| **Amiga Hardware Reference Manual** ("AHRM") | the session's node cache `scratchpad/ahrm_full/`, 746 nodes | — | the text of every node | figure nodes are unreachable by text; the one node dispositioned USED below (node014B) was link-followed: its outbound links are node014A, node014C and node0240 (the index) — **no figure node** (A-iv-quater) |
| ROM Kernel Reference Manuals | **not available locally** (milestone rule 2) | — | — | every Amiga-software fact below is cited to the project's existing record (R0407's F-II6) or labelled |

*[Added 2026-09-11 (Gate 2 attempt 2, M-11): the use of the User's Manual
under §4.3.1. That list names the Programmer's Reference Manual, not the
UM. The project's standing disclosure for the UM is R0325's research record,
row S2 (`releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`):
"the same vendor's canonical source for bus operation and instruction
timing — the PRM does not carry Section 8's timing tables at all". It is
the same substitution ADR-0012's Context discloses. This record rests on the
UM throughout under that disclosure. The PRM is swept as a second corpus
(§6) and decides nothing here.]*

**A correction to a standing note, recorded because it misleads (A-v):**
R0404's research record says that in this reprint the cross-reference
"Appendix B M6800 Peripheral Interface" resolves to §10 material and that
"there is no prose Appendix B". That is false for this file: the UM's own
table of contents (p. 6, folio xi) lists "Appendix B M6800 Peripheral
Interface — B.1 Data Transfer Operation …", and pp. 185–189 are that
appendix, in prose and figures, as scans. R0408's Gate 2 already repaired
the consequence; the R0404 sentence itself (frozen, §11.2) stands
unannotated and is named here so the next reader does not trust it.
*[Correction, 2026-09-11 (Gate 2 attempt 1, B-1): "§11.2" is the wrong
citation. Manifest §11.2 is the authority order after a freeze; the rule
that a frozen release's artifacts are not modified is §36.2.]*

---

## 2. Findings

### F-IA1 — What the autovectored IACK cycle IS (SOURCED)

- **A CPU-space read cycle.** UM §5.1.4, p. 5-9: "A CPU space cycle,
  indicated when the function codes are all high, is a special processor
  cycle. … Only the interrupt acknowledge cycle, in which A16–A19 are
  high, applies to all the microprocessors described in this manual."
  Table 6-1 (p. 6-3): FC2–FC0 = 111 is "CPU Space", the classification
  "used by interrupt acknowledge cycles".
- **Its address.** p. 5-10: "The interrupt acknowledge cycle places the
  level of the interrupt being acknowledged on address bits A3–A1 and
  drives all other address lines high." *[Added 2026-09-11 (Gate 2
  attempt 3, C-5): the MC68000's own statement is §3.1 "ADDRESS BUS
  (A23–A1)", p. 3-3: "During interrupt acknowledge cycles, address lines A1,
  A2, and A3 provide the level number of the interrupt being acknowledged,
  and address lines A23–A4 are driven to logic high." It names no A0, and it
  is the most direct source for the recorded address.]* §3.1, p. 3-4: "address lines A1,
  A2, and A3 provide the level number of the interrupt being acknowledged,
  and address lines A23–A4 and A0 are driven to logic high." (A0 exists as
  a pin only on the 8-bit-capable parts: Figure 3-1, p. 3-1, gives the
  MC68000's address bus as A23–A1.)
- **Its width.** p. 5-10, Figure 5-11's note: "Although a vector number is
  one byte, both data strobes are asserted due to the microcode used for
  exception processing. The processor does not recognize anything on data
  lines D8 through D15 at this time." — a word-strobed read.
- **Its termination when autovectored.** p. 5-10: "Alternately, the
  interrupt acknowledge cycle can be autovectored. The interrupt
  acknowledge cycle is the same, except the interrupting device asserts
  VPA instead of DTACK. For an autovectored interrupt, the vector number
  used is $18 plus the interrupt level. This is generated internally by
  the microprocessor when VPA (or AVEC) is asserted on an interrupt
  acknowledge cycle." §3.7, p. 3-8, on VPA: "This input also indicates
  that the processor should use automatic vectoring for an interrupt."
- **It is an M6800 read cycle.** Appendix B §B.2, p. B-4 (scan, read):
  "During an interrupt acknowledge cycle while the processor is fetching
  the vector, VPA is asserted, and the processor (or external circuitry)
  asserts VMA and completes a normal M6800 read cycle as shown in Figure
  B-6. For the interrupt vector, the processor uses an internally
  generated vector number called an autovector. The autovector
  corresponds to the interrupt level being serviced. The seven autovectors
  are decimal vector numbers 25–31." (R0408's F-ES6, re-read and
  confirmed this session.)
- **No data transfer.** The vector number is generated internally; nothing
  on the data bus is used. ADR-0024 D4's "transfer at the anchor" is
  therefore VACUOUS for the IACK — what the IACK contributes is its
  duration and the instant it ends, never a value.

**B-i (independent evidence checked):** four passages in two different
chapters *[sic — four: corrected 2026-09-11, Gate 2 attempt 2 M-12]* (§3, §5, §6, Appendix B) and two independent figures (5-11,
B-6) describe the same cycle consistently; the PRM's Table B-1 (p. B-2)
gives the same vectors 25–31 at $064–$07C as the UM's Table 6-2 (p. 6-7)
and ADR-0012's implementation. No source disagrees.

### F-IA2 — Its E-phase dependence (SOURCED; one premise HYPOTHESIS)

- **The mechanism.** p. B-4: "After recognizing VPA, the processor assures
  that enable (E) is low by waiting, if necessary, and subsequently
  asserts VMA. … Once selected, the peripheral runs its cycle during the
  high portion of the E signal. … The cycle length is entirely dependent
  on the relationship of the assertion of VPA to the E clock." §5, p. 5-4
  (and its siblings, §6 below): "When VPA is asserted during S4, the cycle
  becomes a peripheral cycle (refer to Appendix B M6800 Peripheral
  Interface)." E: §3.7, p. 3-8 — "A single period of clock E consists of
  10 MC68000 clock periods (six clocks low, four clocks high). This signal
  is generated by an internal ring counter that may come up in any state.
  … The E signal is a free-running clock that runs regardless of the state
  of the MPU bus."; p. B-2 — "Enable has a 60/40 duty cycle".
- **The bounds, re-measured from the scans (not inherited):** Figure B-4
  (p. B-3) axis `S0 S2 S4` + **6** `w` + `S6` = **10 clocks** (best case);
  Figure B-5 (p. B-3) `S0 S2 S4` + **15** `w` + `S6` = **19 clocks**
  (worst case) — the glyph clusters of each label row counted by program
  (`evidence/tools/crop.py` crops; 13 and 20 label groups respectively,
  widths separating `S`-labels from `w`-labels). Both confirm R0408's
  F-ES4/F-ES5.
- **Figure B-6 itself (p. B-5, "Autovector Operation Timing Diagram"),
  opened and counted:** 20 labels, one per clock — `S0 S2 S4 S6` (the
  "NORMAL CYCLE" bracket, 4 clocks) then `S0 S2 S4` + **10** `w` + `S6`
  (the "AUTOVECTOR OPERATION" bracket), then `S0 S2`. The drawn autovector
  cycle is **14 clocks** — ONE instance inside the 10..19 range, as a
  timing diagram of a phase-dependent cycle must be; it is not a bound and
  is not used as one. Its E trace falls at the autovector's `S6`, which is
  ADR-0024 I-5's anchor (§10.11 note 2; F-ES2/F-ES3) — the same anchor.
- **The premise the reuse carries — labelled HYPOTHESIS (VPA-ASAP):**
  p. B-4: "When external circuitry asserts VPA as soon as possible
  following the assertion of AS, the assertion of VPA is recognized on
  the falling edge of S4. In this case, no extra wait states are inserted
  (waiting for the assertion of VPA). The only wait states inserted are
  those required to synchronize with the E clock." ADR-0024's cost
  function (5 + ((5 − cck%5)%5) CCK, best case 10 clocks) is exactly this
  case. **No authorized source says when the A500 asserts VPA** — for a
  CIA access or for the IACK (§F-IA8's AHRM sweep: nothing *[label corrected
  2026-09-11, Gate 2 attempt 3 B-1: §F-IA6 (the AHRM sweeps of §6.3); F-IA8
  is the VMA/CIA-decode finding]*). ADR-0024
  adopted the premise implicitly for every CIA access in R0408; it was
  never numbered. R0451 inherits it and should NUMBER it at Gate 1 (owner
  R0451; trigger: an authorized A500 source for the VPA decode timing, or
  bus-trace evidence). If hardware asserted VPA later than S4, every IACK
  and every CIA access would be longer by the same late-assertion delay —
  one-sided, like H-6 itself.
  *[Correction, 2026-09-11 (Gate 2 attempt 1, C-2): "longer by the same
  delay" is wrong in shape. The cycle ends at the first E anchor at or
  after start + 5 CCK; a VPA recognised d CCK late moves that minimum to
  start + 5 + d, and the cycle still ends on an anchor. Each cycle is
  therefore longer by a whole number of E periods, ⌊d/5⌋ or ⌈d/5⌉
  depending on its start phase — for d < 5 CCK, unchanged or exactly one
  E period (5 CCK) longer — and only the MEAN over uniformly distributed
  phases equals d. One-sided stands. ADR-0024 A1.2.5 carries the
  corrected statement.]*

### F-IA3 — Table 8-14, its footnote, and the composition rule (SOURCED)

- **The table is the UM's, §8.12, printed p. 8-11 (physical p. 127):**
  "Interrupt 44 (5/3)*", footnote "* The interrupt acknowledge cycle is
  assumed to take four clock periods." The section's header (p. 8-10/8-11):
  "The numbers of clock periods include the times for all stacking, the
  vector fetch, and the fetch of the first instruction of the handler
  routine."
- **The composition rule is the manual's own, Section 8's opening,
  p. 8-1:** "In this data, it is assumed that both memory read and write
  cycles consist of four clock periods. **A longer memory cycle causes the
  generation of wait states that must be added to the total instruction
  times.**" Read together with the footnote, the entry's hardware total is
  **44 − 4 + L = 40 + L clocks**, L the acknowledge's own length. This is
  not a model convention; it is the table's stated condition and the
  section's stated rule for when the condition is not met.
  *[Qualified, 2026-09-11 (Gate 2 attempt 1, M-2): "not a model
  convention" overstates it slightly. p. 8-1 speaks of "a longer memory
  cycle"; that the acknowledge is one of the cycles the rule covers rests
  on the bridge below — the table counts the acknowledge among its five
  reads (this decomposition, and Table 9-19's footnote naming it among the
  cycles "assumed to take four clock periods"). 40 + L is a well-supported
  reading of two passages of one manual, not a sentence the manual
  prints; ADR-0024 A1.1 adopts it as such.]*
- **The decomposition (B-i, a worked cross-check inside the source):**
  (5/3) is 8 bus cycles × 4 = 32 clocks, so 44 leaves **12 internal
  clocks**. The MC68008's Table 7-15 (p. 7-11) prints "Interrupt 72
  (9/6)*": 15 byte cycles × 4 = 60, leaving the **same 12**; the
  MC68010's Table 9-19 (p. 9-13) prints "Interrupt* 46 (5/4)" with the
  footnote "The interrupt acknowledge and breakpoint cycles are assumed to
  take four clock periods." Three tables, three bus widths, one internal
  count and one assumption: the IACK is one of the five counted reads, at
  four clocks. (Recorded as found: Table 7-15's single-asterisk footnote
  is **not printed** on p. 7-11 — only "+" and "**" are; the asterisk
  stands on the Interrupt row with no note. It changes nothing.)
  *[Correction, 2026-09-11 (Gate 2 attempt 2, B-3): "three bus widths, one
  internal count" is wrong on both counts. The MC68010's bus is 16 bits
  like the MC68000's (Figure 3-1 draws both with A23–A1 / D15–D0), so the
  three tables cover two bus widths. Table 9-19's 46 (5/4) is 9 cycles × 4
  = 36, which leaves **10** internal clocks, not 12 (its entry performs
  four writes). What stands: the MC68000 (44 − 32) and the MC68008
  (72 − 60) share the same 12 internal clocks. Table 9-19's contribution is
  its footnote alone, which names the acknowledge among the cycles
  "assumed to take four clock periods". ADR-0024 A1.1 uses the 12 only for
  the MC68000/MC68008 pair and Table 9-19 only for its footnote.]*
- **Hardware range, and the model's:** L = 10..19 (F-IA2) → entry **50..59
  clocks = 25..29.5 CCK**, i.e. **+6..+15 clocks** over the printed 44.
  Under CC-11 (ADR-0024 D3) the model realizes L ∈ {10, 12, 14, 16, 18}
  → 25..29 CCK before any chip-bus slot wait, **+3..+7 CCK** over X-C7's
  22. ADR-0024 D5's "+6..15 clocks (3..7.5 CCK)" is right.
  **The release document's question 2 says "every entry longer by 6..19
  clocks" — that is wrong** (19 is the acknowledge's own worst case, not
  the increment); the correct increment is +6..+15 clocks on hardware,
  +3..+7 CCK in the model's E component, and — measured in
  `blast_radius.md` — up to +8 CCK once the chip-bus slot parity wait
  (H-3) that can follow an E-anchored cycle is included.
- **The model already has the accounting.** ADR-0024 D4 charges an
  instruction's documented total in full with the E wait composing on top
  (`am_bus_instruction_boundary` subtracts two NOMINAL CCK per granted
  word cycle, whatever the cycle really cost). If the IACK is performed as
  one granted ESYNC word cycle, the entry's published n can stay **44**:
  the IACK's nominal 2 CCK sit inside the 22, its (dur − 2) sit on top,
  and the machine charges exactly 20 + dur — the manual's 40 + L. **The
  scratch implementation measured exactly this** (`blast_radius.md` §2:
  20 + dur + slot wait, every probed entry). No new accounting is needed.

### F-IA4 — A misattributed citation, in two live documents (BLOCKING-CLASS; repair at Gate 1)

"**the PRM's Table 8-14**" appears in **ADR-0024 D5** ("the PRM's Table
8-14 prints 44(5/3) as the entry's total") and in **R0451's own release
document** (twice: "X-C7 = MC68000 PRM Table 8-14's 44(5/3)" and "the
PRM's Table 8-14"). The PRM carries no such table: its Section 8 is
"INSTRUCTION FORMAT SUMMARY" (p. 8-1 of the PRM) and the only Section-8
tables in its whole text layer are **Table 8-1** (Conditional Predicate
Field Encoding) and **Table 8-2** (Operation Code Map); sweep PRM-S7
(`Table 8-14|execution times?|44 ?\(5/3\)`) returns **0 hits** over 644
text pages; it has no execution-time tables at all (R0325's S2 note
already said so, without having been able to read the PRM). The table is
the **UM's Table 8-14, §8.12, p. 8-11**. ADR-0013 ("User's Manual Table
8-14") and ADR-0015 ("Table 8-14", no manual named) are correct; the
code comments say "Table 8-14" without a manual.

Under Francesco's ruling of 2026-09-06 (a citation to a document that
does not carry the claim is blocking), this must be repaired before Gate
2: the release document is live and is corrected at Gate 1; ADR-0024 is
ratified, so its D5 sentence is annotated in place by the Gate 1
amendment (the annotation practice ADR-0054/ADR-0038 used), never
silently edited. The repository sweep that found exactly these two
files is §6.4.

**A second, smaller point in the same sentence (B-ii):** ADR-0024 D5 says
"two authorized sources now stand in tension". They do not: Table 8-14
and Appendix B are the same manual, and the table CONDITIONS its value on
a four-clock acknowledge while §8's opening rule says what to do when the
condition fails (F-IA3). There is no conflict to weigh — a conditional
figure and the value of its condition compose. Gate 1 should restate D5
that way rather than resolve a tension that was never there.

### F-IA5 — Where the acknowledge sits in the entry (ORDER sourced; OFFSET not sourced)

- **Figure 5-11, "Interrupt Acknowledge Cycle Timing Diagram" (p. 5-10),
  OPENED** — rendered from its vector paths (`evidence/tools/pdfdraw.py`)
  and measured, labels positioned from the text matrix (`pdfpos.py`).
  Its four bottom brackets, left to right (x in points): **"LAST BUS CYCLE
  OF INSTRUCTION (READ OR WRITE)"** (136–257), **"STACK PCL (SSP)"**
  (268–305), **"IACK CYCLE (VECTOR NUMBER ACQUISITION)"** (316–425),
  **"STACK AND VECTOR FETCH"** (434–514). The line art under them: AS
  asserted at 168–230 (R/W low: the drawn last cycle is a write), at
  **330–395** (R/W high, FC changed to CPU space at ≈ 292 and back at
  ≈ 407, A3–A1 driven 316–404, data on **D7–D0 only** at 354–394, DTACK
  at 359–394 — the IACK, vectored form), and at 440–500 (R/W low: a
  write). **The line art draws no AS cycle under the "STACK PCL" bracket.**
  The text-layer state axis says otherwise: its runs are
  `S0S1S2S3S4S5S6S7S0` (x 136), `S1` (259), `S2S3S4S5` (273), `S6S7S0`
  (327), `S1S2S3S4wwwwS5S6` (369) — i.e. a full S0–S7 cycle, a second
  full S0–S7 cycle, then `S0 S1 S2 S3 S4 w w w w S5 S6`. The two layers of
  one figure disagree about the second cycle.
  *[Added, 2026-09-11 (Gate 2 attempt 1, C-3): they disagree about WHAT
  precedes the acknowledge — an idle interval of about two clocks (line
  art) or a full bus cycle (text layer) — but agree that something of
  NON-ZERO length does. A placement with a zero offset (P0) is therefore a
  departure from the figure, not a convention over a silence; ADR-0024
  A1.2.4 labels it so and grounds it on H-2.]*
- **What that settles (B-ii):** both layers agree on the ORDER — a
  "STACK PCL" step, then the IACK, then the remaining stacking and the
  vector fetch — and that order is the only thing taken from the figure.
  §6.2 (p. 6-4) lists "2. Obtain the exception vector. 3. Save the current
  processor context." and §6.3.2 (p. 6-12) narrates the IACK before
  "saving … program counter, and status register"; those are logical-step
  lists, and for BUS-CYCLE order a bus timing diagram outranks a step list
  — but this diagram cannot give the IACK's **offset** from the
  instruction boundary (how long the pre-IACK "STACK PCL" interval is),
  because its own layers contradict each other there. **The offset is
  NOT sourced.**
- **Why it matters:** the IACK's length is a function of the CCK it starts
  at (mod 5). For a given boundary, the E phase the IACK sees depends on
  what precedes it inside the entry. The model today performs the vector
  read FIRST and the pushes after (ADR-0015's Future Implications already
  record "this model reads the vector before the frame pushes; hardware
  pushes first"). Gate 1 must therefore fix a **placement convention**,
  numbered, with its trigger (bus-trace evidence — the Visual68000 track,
  where ADR-0015 already parked the entry's internal cycle order). The
  blast radius was measured at two placements (`blast_radius.md` §3): the
  set of affected suites and goldens is identical; per-entry values differ
  (uncontended Kickstart entries: 25..30 CCK at P0, 26..32 at P1).

### F-IA6 — The Amiga side: the autovectoring is recorded, the VPA timing is not (SOURCED + HYPOTHESIS)

- The Amiga's use of the seven autovectors is the project's standing
  record: R0407's F-II6 (RKM node0303, the INTREQ → INTENA → IPL chain,
  then the autovector entry at $064–$07C) and ADR-0012/ADR-0023. The RKRMs
  are not available locally to re-read (milestone rule 2); nothing here
  depends on more than what F-II6 already quotes.
- The AHRM, swept for VPA, VMA, autovector, interrupt acknowledge/IACK,
  M6800/6800, the E clock and vector/CPU-space/function-code terms (§6.3):
  **no node describes the A500's interrupt acknowledge, and none says when
  the A500 asserts VPA** for it (or for a CIA access). What it does say:
  the expansion connector carries /VPA, E Clock and /VMA (node00FE, names
  only); the A3000's Zorro II bus drops /VPA and /VMA (node0292);
  "Zorro III interrupts can be handled Zorro II style, via autovectors"
  (node02B1) and an A3000 "automatic autovector timeout" (node02AC) — both
  A3000-context statements, consistent with autovectoring and silent on
  A500 timing: abstentions (B-iii), not votes.
- `docs/A500_R6 Glossary 1989.pdf` (committed incidentally in 71f8eaa1; an
  amigawiki.org schematic rebuild, "Rev.1.37 (02.09.2012)", "for private
  use only") was opened: its text layer carries net names (`_VPA` on the
  CPU and on Gary's pin list, `_FC(2:0)`, `E`) and no cycle behaviour. It
  is not an authorized source (§4.3.1) and is not used.
- **Consequence:** the Amiga-specific premise of the whole mechanism —
  VPA asserted in time to be recognized at S4 — is **HYPOTHESIS VPA-ASAP**
  (F-IA2), shared with every CIA access since R0408.

### F-IA7 — CPU space is outside ADR-0016's address map (SOURCED; the one new interface)

The model decides a cycle's class by the ADDRESS WINDOW it resolves to
(ADR-0016 D1/D3; `resolve_timed_cycle` in `am_memory.c`). The IACK's
address, `$FFFFF0 | level<<1`, falls in the System ROM row
(`$FC0000–$FFFFFF`, UNCONDITIONED). A CPU-space cycle is not a memory
access: its function code is 111 (Table 6-1) and its class comes from
VPA, not from a window. Performing it through the six accessors would
make it a 2-CCK ROM read — silently the wrong class (§7.2). The reuse of
ADR-0024 therefore needs **one new entry point**: a memory-module call
that issues one timed word cycle with class ESYNC and NO storage transfer
and NO window resolution (the scratch's `am_memory_iack_cycle`,
`evidence/scratch_iack.diff`). It keeps ADR-0015 D13's guarantee (the CPU
still makes zero storage-sextet calls) and passes
`tests/check_bus_discipline.sh` unchanged (measured, `blast_radius.md`
§2). *[Qualified 2026-09-11 (Gate 2 attempt 1 C-5, attempt 2 M-1): it
passes because check (3)'s pattern cannot see the new function, which is
a blind spot, not compliance. ADR-0024 A1.2.2 extends the check and adds
a confinement check.]* Two representation questions follow for Gate 1: the bus trace has no
function-code field, so an IACK record is distinguishable from a ROM read
only by the pair (address `$FFFFFx`, class ESYNC) — sufficient, but a
decision; and the MC68000 has no A0 pin, so the recorded address's A0 is
a representation choice (the scratch records A0 = 0).

### F-IA8 — VMA during the autovector cannot select a CIA (SOURCED)

p. B-5: "Since VMA is asserted during an autovector operation, care should
be taken to prevent an unintended access to the device. An unintended
access could occur if the peripheral address were on the address bus
during the autovector operation." AHRM node014B: "The system hardware
selects the CIAs when the upper three address bits are 101." The IACK
drives A23–A4 high (upper three bits 111), so no 8520 is selected: the
IACK has no CIA side effect to model, and the scratch's bypass of the
address map (F-IA7) is consistent with the hardware decode.

### F-IA9 — Only the interrupt entry has an acknowledge (SOURCED)

The breakpoint acknowledge is MC68010-only: PRM p. 4-53, "For the MC68000
and MC68008, the breakpoint cycle is not run, but an illegal instruction
exception is taken"; UM p. 5-11. Every other exception's vector number is
generated internally (p. 6-11). The change is confined to the autovectored
interrupt entry; Table 8-14's other rows are untouched.

---

## 3. What ADR-0024's mechanism covers unchanged, and what it does not

| ADR-0024 element | applies to the IACK? |
|---|---|
| D2 cost function `5 + ((5 − cck%5)%5)` CCK | **unchanged** — Figure B-6 is Appendix B's M6800 read cycle, the cycle D2 costs; the scratch calls the existing ESYNC branch of `am_bus_cpu_cycle` |
| D3 / CC-11 (E edges on the even clock grid) | **unchanged** — same parity, same five phases |
| D4 transfer at the anchor | **vacuous** (no data used); the anchor is still where the IACK ends |
| D4 accounting (documented total in full, E wait on top) | **unchanged, and it is the §8 rule** (F-IA3); published n stays 44 |
| CC-12 (post-tick ordering) | not applicable (nothing is read) |
| the ESYNC class reached by address window (ADR-0016 D1 row) | **NOT applicable** — CPU space has no window; one new entry point (F-IA7) |
| D5 (keep X-C7 as the entry's full cost) | **re-decided** — this release's purpose |
| the implicit VPA-ASAP premise | **inherited, to be numbered** (F-IA2) |

---

## 4. Answers to the release document's questions 1 and 4

**Question 1 (the sources).** Appendix B's IACK is an M6800 read cycle
(F-IA1), E-synchronized with a length of 10..19 clocks set by where VPA
falls against E (F-IA2); Figure B-6 draws one 14-clock instance. Table
8-14's 44(5/3) counts the IACK as one of its five reads at four clocks
(F-IA3, cross-checked across three tables); §8's own rule adds a longer
cycle's wait states to the total, so the entry is 40 + L clocks. The
remaining entry clocks — 12 internal, three stack writes, the two vector
reads, the two handler-prefetch reads — are unchanged; Figure 5-11 orders
a "STACK PCL" step before the IACK and the rest after it, but its offset
is not sourced (F-IA5). ADR-0024's anchor rule applies unchanged (§3).
Two defects in the release's own inputs: the misattributed "PRM's Table
8-14" (F-IA4, blocking-class) and the "6..19 clocks" increment (F-IA3;
correct: +6..+15 clocks, model +3..+7 CCK E-part).

**Question 4 (dependency analysis).** No new CPU state; no new machine
state (the cost is computed from `cck`, as ADR-0024 D2 already does); no
HAL change; ADR-0024's cost, parity, anchor and accounting reused
unchanged. New: (a) a CPU-space bus cycle — the first timed cycle not
resolved through ADR-0016's window table and not carrying a storage
transfer, reached through one new memory-module entry point; (b) the
overturning of a ratified convention (X-C7 as the entry's full cost,
ADR-0015 D10 / ADR-0024 D5); (c) a placement convention (F-IA5); (d) the
numbering of the VPA-ASAP premise (F-IA2); (e) the trace representation
of a CPU-space cycle (F-IA7). ADR-0024 D5's own words ("reusing this
mechanism unchanged") are true of the mechanism and incomplete about the
path to it.

## 5. Recommended Gate 1 shape and model policy (the Gate 0 decision, rule 10)

- **Gate 1: an amendment to ADR-0024 (Amendment A1), not a new ADR.** The
  mechanism is ADR-0024's, D5 names this exact resolution, and the only
  new surface (the CPU-space entry point) exists solely to reach D2.
  Contents the measurements support: D5 re-decided (the IACK is an ESYNC
  cycle; the published cell stays Table 8-14's 44(5/3) with the E wait
  composing on top per D4 and UM §8's rule — whether its kind becomes
  EXACT or stays CONVENTION is the amendment's call, now that the
  footnote's premise is modelled rather than assumed); X-C7 re-based (an
  annotation on ADR-0015 D10, whose number stays); X-P16's IACK half
  discharged (the entry's real reads become 3 of the documented 5 — the
  handler-prefetch pair remains, see `blast_radius.md` §7); the placement
  convention (F-IA5), numbered with its trigger; VPA-ASAP numbered with
  its trigger (F-IA2); the CPU-space entry point and its contracts (no
  window, no transfer, class ESYNC, width WORD, failure contract
  identical to the other accessors); the trace representation (F-IA7);
  the named casualties (the one suite, `blast_radius.md` §2); the two
  citation repairs (F-IA4, the "6..19" figure). ADR-0016 gains a one-line
  controlled extension (CPU space is not a window) — noted by the
  amendment, per ADR-0024's own §24.2 precedent.
- **Model policy — ESCALATED under rule 13**, on two grounds found here:
  a genuinely new bus-cycle kind on the timed bus path (the R0408
  precedent: its Gate 3 ran on Opus "per rule 13 — bus timing path"), and
  a ratified convention overturned (the release document's own reason for
  a blind Opus Gate 2). Therefore: **Gate 2 — `gate-architecture-review`
  (Opus), blind; Gate 3 — `gate-new-mechanism-implementation` (Opus)**;
  Gates 1, 4 and 5 on the Sonnet default, Gate 4 escalating only on a
  finding (rule 13's second bullet). The scratch diff is small (≈ 25
  functional lines); the escalation is for the path it touches, not its
  size, and is recorded here once so no later Gate re-decides it.
- **Host-only is sufficient** (`blast_radius.md` §6): no target golden
  moves and the Kickstart 1.3 hand screen is pixel-identical.

---

## 6. Sweep records (generated — see the header)

### 6.1–6.3 Source sweeps: UM (189 pp.), PRM (646 pp.), AHRM (746 nodes)

The UM's image-only pages 185–189 (B-1…B-5) are not reachable by any text
pattern; they were READ as decoded images, all five, and every figure on
them opened: B-1 (Figure B-1, M6800 data-transfer flowchart), B-2
(Figures B-2 external VMA circuit, B-3 external VMA timing), B-3 (Figures
B-4 best case, B-5 worst case — axes counted), B-4 (§B.1 prose, §B.2
prose), B-5 (Figure B-6 — axis counted). The UM's list of figures (p. 9,
xiv) names exactly these six Appendix B figures.

*[Regenerated 2026-09-11 (Gate 2 attempt 2, B-2): the tables below were
generated with finding labels from an earlier numbering of the findings,
and one row cited a nonexistent F-IA10. `evidence/tools/dispositions.py`
was corrected so that each label names the finding that actually cites the
page (checked mechanically: the F-IA section containing "p. <folio>"), and
the tables were regenerated from the same `sweeps_out.txt`. Dispositions
unchanged except p115 (7-10): USED → consulted, since no finding cites that
page. The hits and their counts are unchanged.]*
*[Regenerated again 2026-09-11 (Gate 2 attempt 3, C-5): dispositions are now
given PER HIT where a page hits two sweeps for different reasons
(`dispositions.py`'s `O` table). UM-S4's p031 (3-3) was "irrelevant — MC68008
signal-group figures", a reason true only of that page's UM-S1 hit. It is
§3.1 "ADDRESS BUS (A23–A1)", the MC68000's own statement of the acknowledge
address, and is now USED (F-IA1). UM-S4's p034 (3-6) was "'acknowledge' =
bus grant acknowledge". The hit is §3.5's "interrupt acknowledge (FC2–FC0
and A19–A16 high)", now consulted.]*

**UM-S1** `VPA\|valid peripheral address` - 31 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| p029 | 3-1 | **USED** - Figure 3-1 (MC68000, MC68HC000, MC68010): ADDRESS BUS A23-A1 - the MC68000 has no A0 pin (F-IA1) |
| p030 | 3-2 | **irrelevant** - Figure 3-2 (MC68HC001) and following signal-group figures (names only) |
| p031 | 3-3 | **irrelevant** - MC68008 signal-group figures |
| p036 | 3-8 | **USED** - Sec 3.7: E = 10 clocks (6 low/4 high), free-running, phase undefined at power-on; VPA "also indicates that the processor should use automatic vectoring for an interrupt" (F-IA1, F-IA2) |
| p038 | 3-10 | **irrelevant** - Table 3-4 signal summary (directions/levels) |
| p041 | 4-3 | **consulted** - 8-bit-bus (Sec 4) read-cycle walk: same "When VPA is asserted during S4, the cycle becomes a peripheral cycle" - corroborates 5-4, not needed |
| p043 | 4-5 | **consulted** - as 4-3 (8-bit write cycle) |
| p045 | 4-7 | **consulted** - as 4-3 (8-bit read-modify-write) |
| p046 | 4-8 | **consulted** - as 4-3 (RMW write half, S16) |
| p050 | 5-4 | **USED** - word read-cycle walk: "When VPA is asserted during S4, the cycle becomes a peripheral cycle (refer to Appendix B)" (F-IA2) |
| p052 | 5-6 | **consulted** - write-cycle walk, same S4 sentence |
| p054 | 5-8 | **consulted** - RMW read half, same S4 sentence |
| p055 | 5-9 | **USED** - Sec 5.1.4 CPU Space Cycle: FC all high; "Only the interrupt acknowledge cycle, in which A16-A19 are high, applies to all the microprocessors described in this manual" (F-IA1) |
| p056 | 5-10 | **USED** - IACK/autovector prose ("the interrupting device asserts VPA instead of DTACK"; vector = $18 + level; "both data strobes are asserted") and Figure 5-11 - rendered from its vector paths and read (F-IA1, F-IA5) |
| p057 | 5-11 | **irrelevant** - breakpoint acknowledge cycle (MC68010 only), Figure 5-12 |
| p078 | 5-32 | **irrelevant** - Sec 5.8 asynchronous operation: VPA "only for M6800 peripheral cycles" |
| p098 | 6-13 | **consulted** - Sec 6.3.3/6.3.4: DTACK, VPA (AVEC) or BERR terminate an IACK; spurious/uninitialized vectors - no decision here |
| p099 | 6-14 | **irrelevant** - Sec 6.3.6: MC68010 breakpoint acknowledge |
| p147 | 10-7 | **irrelevant** - DC characteristics (VPA input leakage) |
| p148 | 10-8 | **irrelevant** - DC characteristics |
| p151 | 10-11 | **irrelevant** - AC specs #40/#43 (ns-level VMA/E relations) |
| p155 | 10-15 | **consulted** - Sec 10.11 and its note 2 (E falls with the strobes) - ADR-0024 I-5's anchor source, unchanged by this release |
| p156 | 10-16 | **consulted** - Figure 10-6 best case - R0408's F-ES1, corroborated here by Figure B-4 (10 clocks) |
| p157 | 10-17 | **irrelevant** - AC specs (MC68EC000) |
| p158 | 10-18 | **irrelevant** - asynchronous input setup #47 (VPA among the inputs) |
| p165 | 10-25 | **irrelevant** - MC68EC000 AC specs (#44 AS negated to VPA negated) |
| p171 | 11-2 | **irrelevant** - pin assignment |
| p172 | 11-3 | **irrelevant** - pin assignment |
| p173 | 11-4 | **irrelevant** - pin assignment |
| p174 | 11-5 | **irrelevant** - pin assignment |
| p175 | 11-6 | **irrelevant** - pin assignment |

**UM-S2** `VMA\|valid memory address` - 21 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| p009 | xiv | **index** - List of figures: B-1..B-6, incl. "B-6 Autovector Operation Timing Diagram" - the Appendix B figure count (six), all six opened |
| p029 | 3-1 | **USED** - Figure 3-1 (MC68000, MC68HC000, MC68010): ADDRESS BUS A23-A1 - the MC68000 has no A0 pin (F-IA1) |
| p030 | 3-2 | **irrelevant** - Figure 3-2 (MC68HC001) and following signal-group figures (names only) |
| p036 | 3-8 | **USED** - Sec 3.7: E = 10 clocks (6 low/4 high), free-running, phase undefined at power-on; VPA "also indicates that the processor should use automatic vectoring for an interrupt" (F-IA1, F-IA2) |
| p038 | 3-10 | **irrelevant** - Table 3-4 signal summary (directions/levels) |
| p147 | 10-7 | **irrelevant** - DC characteristics (VPA input leakage) |
| p148 | 10-8 | **irrelevant** - DC characteristics |
| p151 | 10-11 | **irrelevant** - AC specs #40/#43 (ns-level VMA/E relations) |
| p152 | 10-12 | **irrelevant** - AC specs (bus arbitration) |
| p155 | 10-15 | **consulted** - Sec 10.11 and its note 2 (E falls with the strobes) - ADR-0024 I-5's anchor source, unchanged by this release |
| p156 | 10-16 | **consulted** - Figure 10-6 best case - R0408's F-ES1, corroborated here by Figure B-4 (10 clocks) |
| p157 | 10-17 | **irrelevant** - AC specs (MC68EC000) |
| p159 | 10-19 | **irrelevant** - bus arbitration timing figure (VMA pin drawn) |
| p160 | 10-20 | **irrelevant** - as 10-19 |
| p161 | 10-21 | **irrelevant** - as 10-19 |
| p162 | 10-22 | **irrelevant** - as 10-19 |
| p165 | 10-25 | **irrelevant** - MC68EC000 AC specs (#44 AS negated to VPA negated) |
| p171 | 11-2 | **irrelevant** - pin assignment |
| p172 | 11-3 | **irrelevant** - pin assignment |
| p173 | 11-4 | **irrelevant** - pin assignment |
| p174 | 11-5 | **irrelevant** - pin assignment |

**UM-S3** `auto-?vector` - 3 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| p009 | xiv | **index** - List of figures: B-1..B-6, incl. "B-6 Autovector Operation Timing Diagram" - the Appendix B figure count (six), all six opened |
| p056 | 5-10 | **USED** - IACK/autovector prose ("the interrupting device asserts VPA instead of DTACK"; vector = $18 + level; "both data strobes are asserted") and Figure 5-11 - rendered from its vector paths and read (F-IA1, F-IA5) |
| p092 | 6-7 | **consulted** - Table 6-2: autovectors 25-31 at $064-$07C - ADR-0012 fact, re-confirmed, no decision |

**UM-S4** `interrupt acknowledge\|IACK\|acknowledge cycle` - 16 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| p007 | xii | **index** - List of figures: 5-11 "Interrupt Acknowledge Cycle Timing Diagram" (5-10), 5-12 - locator; 5-11 opened (F-IA5) |
| p025 | 2-11 | **irrelevant** - instruction summary: BKPT "run breakpoint acknowledge cycle" (MC68010 only) |
| p031 | 3-3 | **USED** - Sec 3.1 "ADDRESS BUS (A23-A1)": "During interrupt acknowledge cycles, address lines A1, A2, and A3 provide the level number of the interrupt being acknowledged, and address lines A23-A4 are driven to logic high." - the MC68000's own statement of the acknowledge address, with no A0 (F-IA1) |
| p032 | 3-4 | **USED** - Sec 3.1/3.2: during an IACK "address lines A1, A2, and A3 provide the level number ... A23-A4 and A0 are driven to logic high"; vector on D7-D0 (F-IA1) |
| p034 | 3-6 | **consulted** - Sec 3.5: the interrupt request "must remain asserted until the processor signals interrupt acknowledge (FC2-FC0 and A19-A16 high)" - consistent with F-IA1's CPU-space cycle, no decision |
| p055 | 5-9 | **USED** - Sec 5.1.4 CPU Space Cycle: FC all high; "Only the interrupt acknowledge cycle, in which A16-A19 are high, applies to all the microprocessors described in this manual" (F-IA1) |
| p056 | 5-10 | **USED** - IACK/autovector prose ("the interrupting device asserts VPA instead of DTACK"; vector = $18 + level; "both data strobes are asserted") and Figure 5-11 - rendered from its vector paths and read (F-IA1, F-IA5) |
| p057 | 5-11 | **irrelevant** - breakpoint acknowledge cycle (MC68010 only), Figure 5-12 |
| p088 | 6-3 | **USED** - Table 6-1: FC2-FC0 = 111 is CPU Space, "used by interrupt acknowledge cycles" (F-IA1; F-IA7 by table name) |
| p089 | 6-4 | **USED** - Sec 6.2: the four logical steps of exception processing (F-IA5) |
| p096 | 6-11 | **USED** - Sec 6.2.5: "For interrupts, the vector number is obtained by a processor bus cycle classified as an interrupt acknowledge cycle" (F-IA9) |
| p097 | 6-12 | **USED** - Sec 6.3.2 narrative: copy SR, set S, suppress T, set mask, then the IACK, then the stacking and vector fetch (F-IA5) |
| p098 | 6-13 | **consulted** - Sec 6.3.3/6.3.4: DTACK, VPA (AVEC) or BERR terminate an IACK; spurious/uninitialized vectors - no decision here |
| p099 | 6-14 | **irrelevant** - Sec 6.3.6: MC68010 breakpoint acknowledge |
| p127 | 8-11 | **USED** - Table 8-14: "Interrupt 44 (5/3)*", footnote "* The interrupt acknowledge cycle is assumed to take four clock periods." (F-IA3, F-IA4) |
| p140 | 9-13 | **USED** - Table 9-19 (MC68010): "Interrupt* 46 (5/4)", footnote "The interrupt acknowledge and breakpoint cycles are assumed to take four clock periods." - B-i corroboration of the footnote only (F-IA3) |

**UM-S5** `M6800([^0-9]\|$)` - 17 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| p002 | vii | **index** - TOC: "3.7 M6800 Peripheral Control" - locator only |
| p006 | xi | **index** - TOC: lists Appendix B with B.1/B.2 in this reprint (the pages are the scanned B-1..B-5, pp.185-189) - locator |
| p008 | xiii | **index** - List of figures: 10-6 (best-case M6800 timing) - locator |
| p009 | xiv | **index** - List of figures: B-1..B-6, incl. "B-6 Autovector Operation Timing Diagram" - the Appendix B figure count (six), all six opened |
| p036 | 3-8 | **USED** - Sec 3.7: E = 10 clocks (6 low/4 high), free-running, phase undefined at power-on; VPA "also indicates that the processor should use automatic vectoring for an interrupt" (F-IA1, F-IA2) |
| p041 | 4-3 | **consulted** - 8-bit-bus (Sec 4) read-cycle walk: same "When VPA is asserted during S4, the cycle becomes a peripheral cycle" - corroborates 5-4, not needed |
| p043 | 4-5 | **consulted** - as 4-3 (8-bit write cycle) |
| p045 | 4-7 | **consulted** - as 4-3 (8-bit read-modify-write) |
| p046 | 4-8 | **consulted** - as 4-3 (RMW write half, S16) |
| p050 | 5-4 | **USED** - word read-cycle walk: "When VPA is asserted during S4, the cycle becomes a peripheral cycle (refer to Appendix B)" (F-IA2) |
| p052 | 5-6 | **consulted** - write-cycle walk, same S4 sentence |
| p054 | 5-8 | **consulted** - RMW read half, same S4 sentence |
| p055 | 5-9 | **USED** - Sec 5.1.4 CPU Space Cycle: FC all high; "Only the interrupt acknowledge cycle, in which A16-A19 are high, applies to all the microprocessors described in this manual" (F-IA1) |
| p057 | 5-11 | **irrelevant** - breakpoint acknowledge cycle (MC68010 only), Figure 5-12 |
| p078 | 5-32 | **irrelevant** - Sec 5.8 asynchronous operation: VPA "only for M6800 peripheral cycles" |
| p155 | 10-15 | **consulted** - Sec 10.11 and its note 2 (E falls with the strobes) - ADR-0024 I-5's anchor source, unchanged by this release |
| p156 | 10-16 | **consulted** - Figure 10-6 best case - R0408's F-ES1, corroborated here by Figure B-4 (10 clocks) |

**UM-S6** `(^\|[^A-Za-z])E (clock\|signal\|goes\|rises\|falls\|output)\|[Ee]nable \(E\)\|ENABLE \(E\)` - 2 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| p036 | 3-8 | **USED** - Sec 3.7: E = 10 clocks (6 low/4 high), free-running, phase undefined at power-on; VPA "also indicates that the processor should use automatic vectoring for an interrupt" (F-IA1, F-IA2) |
| p155 | 10-15 | **consulted** - Sec 10.11 and its note 2 (E falls with the strobes) - ADR-0024 I-5's anchor source, unchanged by this release |

**UM-S7** `Table 8-14\|exception processing execution times` - 5 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| p115 | 7-10 | **consulted** - Sec 7.12 header (MC68008 exception times) - locates Table 7-15; the B-i cross-check itself cites p. 7-11 (F-IA3) |
| p116 | 7-11 | **USED** - Table 7-15: MC68008 Interrupt 72(9/6)* - same 12 internal clocks as 44(5/3); the single-asterisk footnote is NOT printed on this page (only "+" and "**") - recorded (F-IA3) |
| p126 | 8-10 | **USED** - Sec 8.12: "The numbers of clock periods include the times for all stacking, the vector fetch, and the fetch of the first instruction of the handler routine" (F-IA3) |
| p127 | 8-11 | **USED** - Table 8-14: "Interrupt 44 (5/3)*", footnote "* The interrupt acknowledge cycle is assumed to take four clock periods." (F-IA3, F-IA4) |
| p140 | 9-13 | **USED** - Table 9-19 (MC68010): "Interrupt* 46 (5/4)", footnote "The interrupt acknowledge and breakpoint cycles are assumed to take four clock periods." - B-i corroboration of the footnote only (F-IA3) |

**PRM-S1** `VPA\|valid peripheral address` - 0 hits (from `sweeps_out.txt`)

- none (disposition: a recorded absence)

**PRM-S2** `VMA\|valid memory address` - 0 hits (from `sweeps_out.txt`)

- none (disposition: a recorded absence)

**PRM-S3** `auto-?vector` - 1 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| p629 | B-2 | **consulted** - Table B-1: vectors 25-31 = Level 1-7 Interrupt Autovector at $064-$07C - corroborates UM Table 6-2, no decision |

**PRM-S4** `interrupt acknowledge\|IACK\|acknowledge cycle` - 1 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| p157 | 4-53 | **irrelevant** - BKPT: breakpoint acknowledge (MC68010+); "For the MC68000 and MC68008, the breakpoint cycle is not run" (the text layer splits "VPA" as "VP" here, which is why PRM-S1 is empty) |

**PRM-S5** `M6800([^0-9]\|$)` - 0 hits (from `sweeps_out.txt`)

- none (disposition: a recorded absence)

**PRM-S6** `(^\|[^A-Za-z])E (clock\|signal\|goes\|rises\|falls\|output)\|[Ee]nable \(E\)\|ENABLE \(E\)` - 0 hits (from `sweeps_out.txt`)

- none (disposition: a recorded absence)

**PRM-S7** `Table 8-14\|execution times?\|44 ?\(5/3\)` - 0 hits (from `sweeps_out.txt`)

- none (disposition: a recorded absence)

**AHRM-S1** `VPA\|valid peripheral` - 4 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| node000A | - | irrelevant - false hit ("Devpac" contains "vpa") |
| node00FE | - | consulted - expansion-connector pin list: /VPA (48), E Clock (50), /VMA (51) are on the connector; names only, no cycle behaviour |
| node0292 | - | irrelevant - A3000 Zorro II bus: /VPA and /VMA ABSENT there; not the A500 |
| node02C9 | - | irrelevant - Zorro signal-name table |

**AHRM-S2** `VMA\|valid memory address` - 3 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| node00FE | - | consulted - expansion-connector pin list: /VPA (48), E Clock (50), /VMA (51) are on the connector; names only, no cycle behaviour |
| node0292 | - | irrelevant - A3000 Zorro II bus: /VPA and /VMA ABSENT there; not the A500 |
| node02C9 | - | irrelevant - Zorro signal-name table |

**AHRM-S3** `auto-?vector` - 3 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| node000C | - | irrelevant - 68010+ compatibility (autovectors relocatable by VBR) |
| node02AC | - | consulted - Zorro III quick interrupts; "an automatic autovector timeout" (A3000 bus controller) - an abstention for the A500's IACK timing |
| node02B1 | - | consulted - Zorro III interrupts "can be handled Zorro II style, via autovectors" - consistent with the Amiga's autovectoring, silent on A500 VPA timing (abstention) |

**AHRM-S4** `interrupt acknowledge\|IACK\|acknowledge cycle\|INTACK` - 0 hits (from `sweeps_out.txt`)

- none (disposition: a recorded absence)

**AHRM-S5** `M6800([^0-9]\|$)\|6800 ` - 4 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| node0291 | - | irrelevant - A3000 bus-change index |
| node0292 | - | irrelevant - A3000 Zorro II bus: /VPA and /VMA ABSENT there; not the A500 |
| node029E | - | consulted - Zorro III clocks: E "four 7M clocks high, six clocks low, as per the 68000 spec" - corroborates UM 3.7's duty cycle (B-i), no decision |
| node02B0 | - | consulted - same E-clock sentence (Zorro II/III clock signals) |

**AHRM-S6** `(^\|[^A-Za-z])E (clock\|Clock\|signal\|cycle)\|E-clock\|ECLK\|[Ee]nable \(E\)` - 6 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| node00FE | - | consulted - expansion-connector pin list: /VPA (48), E Clock (50), /VMA (51) are on the connector; names only, no cycle behaviour |
| node0292 | - | irrelevant - A3000 Zorro II bus: /VPA and /VMA ABSENT there; not the A500 |
| node029E | - | consulted - Zorro III clocks: E "four 7M clocks high, six clocks low, as per the 68000 spec" - corroborates UM 3.7's duty cycle (B-i), no decision |
| node02B0 | - | consulted - same E-clock sentence (Zorro II/III clock signals) |
| node02BD | - | irrelevant - bus loading, E clock listed |
| node02C9 | - | irrelevant - Zorro signal-name table |

**AHRM-S7** `vector number\|interrupt vector\|CPU space\|function code` - 5 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| node01AD | - | index - list of figures (K-8 "Interrupt Vector Cycle" is a Zorro III drawing inside node02AC, read there) |
| node028F | - | irrelevant - Zorro III rationale (vector cycles of Zorro III) |
| node02A2 | - | irrelevant - Zorro function-code gating |
| node02AC | - | consulted - Zorro III quick interrupts; "an automatic autovector timeout" (A3000 bus controller) - an abstention for the A500's IACK timing |
| node02B4 | - | irrelevant - Zorro III address-space types from FC |

**AHRM-S8** `A12` - 5 hits (from `sweeps_out.txt`)

| hit | folio | disposition |
|---|---|---|
| node00FE | - | consulted - expansion-connector pin list: /VPA (48), E Clock (50), /VMA (51) are on the connector; names only, no cycle behaviour |
| node0117 | - | consulted - CIA-A at BFEx01 (A12*), CIA-B at BFDx00 (A13*) |
| node014A | - | consulted - same port/address table |
| node014B | - | USED - "The system hardware selects the CIAs when the upper three address bits are 101" (F-IA8: an IACK at $FFFFFx cannot select a CIA although VMA is asserted); outbound links: node014A, node014C, node0240 (index) - no figure node |
| node02C9 | - | irrelevant - Zorro signal-name table |


### 6.4 Repository sweep — the misattributed "PRM's Table 8-14" (F-IA4)

Output committed as `evidence/sweep_prm_table_8_14.txt` (all tracked
files at `b2ba6bfd`, newlines flattened per A-iv-ter, bare per-file match
per A-iv-quinquies; this release's own `docs/` excluded). Two patterns —
the specific one and a widened one catching any Section-8 timing table
attributed to the PRM — return the same two files and no others:

| file | disposition |
|---|---|
| `docs/adr/0024-e-synchronized-access.md` | D5: "the PRM's Table 8-14 prints 44(5/3)" — **misattributed; annotate in place at the Gate 1 amendment** (ratified text is never silently edited) |
| `releases/R0451_IACK_ESYNC/R0451_IACK_ESYNC.md` | "X-C7 = MC68000 PRM Table 8-14's 44(5/3)"; "the PRM's Table 8-14" — **misattributed; correct at Gate 1** (live release document) |

### 6.5 Figures opened (A-iv-quater), with content

| figure | where | how opened | content used |
|---|---|---|---|
| Figure 5-11 Interrupt Acknowledge Cycle Timing Diagram | UM p. 5-10 | vector paths rendered, labels positioned | bracket order; the two layers' disagreement (F-IA5) |
| Figure 5-10 CPU Space Address Encoding | UM p. 5-9 | text layer (the figure is labels and bit fields) | CPU-space type field A19–A16 = 1111 for the IACK (consistent with F-IA1) |
| Figure B-1 M6800 Data Transfer Flowchart | UM p. B-1 (scan) | G4-decoded, read | "the data is latched as E goes low internally" (R0408 F-ES2, re-read) |
| Figures B-2 / B-3 External VMA circuit / timing | UM p. B-2 (scan) | G4-decoded, read | MC68008 VMA generation — irrelevant to the MC68000 |
| Figures B-4 / B-5 best / worst case | UM p. B-3 (scan) | G4-decoded; axes counted by program | 10 / 19 clocks (F-IA2) |
| Figure B-6 Autovector Operation Timing Diagram | UM p. B-5 (scan) | G4-decoded; axis counted by program | the autovector is an E-synchronized M6800 read; drawn instance 14 clocks (F-IA2) |
| Figure 10-6 best-case M6800 timing | UM p. 10-16 | not re-opened (R0408 F-ES1; value corroborated by B-4 here) | — |
| AHRM figures | — | node014B (the only USED AHRM node) links to no figure node | — |

---

## 7. Residuals this record hands to Gate 1 (each with an owner and a trigger)

| item | owner | trigger |
|---|---|---|
| VPA-ASAP premise (F-IA2) — to be NUMBERED (it covers every CIA access since R0408 as well) | R0451 Gate 1 | an authorized A500 source for VPA decode timing, or bus-trace evidence |
| IACK placement inside the entry (F-IA5) — a numbered convention | R0451 Gate 1 | bus-trace evidence (Visual68000 track, where ADR-0015 parked the entry's cycle order) |
| trace representation of a CPU-space cycle (F-IA7) | R0451 Gate 1 | — (a decision, not a hypothesis) |
| the two citation repairs (F-IA4) and the "6..19" increment (F-IA3) | R0451 Gate 1 | before Gate 2 |
| R0404's stale "no prose Appendix B" sentence (§1) | recorded here; frozen, not edited | — |
