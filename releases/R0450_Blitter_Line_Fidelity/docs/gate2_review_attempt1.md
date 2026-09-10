# R0450 Gate 2 — Architecture Review, attempt 1 (blind): ADR-0036 Amendment A1, the LINE start bit and the D pointer

**Reviewer:** `gate-architecture-review` subagent, invoked by the R0450
session, 2026-09-10. **Blind:** no expected verdict was given.

**Model and effort (rule 14, §7.2), stated before anything else.** This
Gate ran on the subagent's frontmatter default, **Opus** (the serving
model identifies as `claude-opus-5`). The Machine Timing design-phase
override does not apply: that phase closed 2026-08-24 (`CLAUDE.md`), and
`HISTORICAL_BOOT_MILESTONE_STATE.md` §"Model policy" says this milestone
has no pin. No Fable→Opus substitution happened and none was needed.
Effort: neither settings file in force has an `effortLevel` key (the
repository's `.claude/settings.json` holds only `permissions`; the
user-level file holds `permissions`, a session `model` and a
notification flag), so the effort actually applied cannot be read from
the settings and is not asserted here. Escalation basis: Gate 0's
dependency analysis (`docs/research_gate0.md`, "Dependency analysis").
Per this Gate's charter, that finding is not re-litigated.

**Scope reviewed:** `docs/adr/0036-blitter.md` lines 1051–1181
(Amendment A1), read against the rest of ADR-0036, which is ratified
context; the R0450 release document and Gate 0 record; R0449's
`docs/gate0_hand_investigation.md` and its evidence under
`tests/host/gate0_hand/`; `src/machine/am_chipset.c`,
`include/aminds/am_chipset.h`, `tests/machine/test_blitter.c`,
`tests/check_blitter_structure.sh`; AHRM nodes 001A, 001D, 001E, 001F,
0020, 011F, 0128, 0129, 012D, 02DF, 02E0 (read myself, `LC_ALL=C` text
extraction); the Kickstart image read-only at file offsets $56C0–$578F
(printed to the terminal only; nothing copied; decoded below as
mnemonics and offsets, no instruction words quoted).

---

## 1. Verdict

**FAIL, bounded remediation.** This is a recommendation to Francesco;
final approval is his (Manifest, *Human and AI Collaboration*; Roadmap
§3).

**The engineering is right.** Both model defects are real and located
exactly where the amendment says they are. Both corrections are the
smallest ones that fix them. Neither correction touches AREA mode.
D11's listing oracles give identical results under the amended rule,
which I checked from the code path and confirmed by a scratch build run
outside the repository (§5). I endorse the direction of the amendment,
its two datapath decisions, the choice of amending ADR-0036 rather than
writing a new ADR, and the triggers of C-BL20 and C-BL21 in substance.

**The amendment still cannot go to ratification as written.** There
are two blocking record defects:

- **B-1.** One sentence of the reconciliation credits node012D with an
  example it does not carry. Francesco's standing ruling makes this
  blocking whatever its weight.
- **B-2.** Three on-topic register nodes (001D, 001E, 001F) came back
  from the Gate 0 record's own sweep, were filed as "index hits" and
  were never read. One of them, node001F, bears on two of the
  amendment's clauses.

Several conditions also bear on substance:

- Narrowing C-BL13 "to AREA mode" orphans the B-texture rule that LINE
  mode depends on (C-2).
- The evidence the amendment relies on is a class §4.3.1 does not list,
  so it needs Francesco's explicit admission, not the phrase "the same
  standing every C-BL row has" (C-3).
- §7.5 requires an alternatives section, and there is none (C-4).
- As specified, the Gate 4 oracle is not well-defined for two of
  Kickstart's own lines. It also names "sixteen" programs where the
  evidence holds twenty-eight, and half of those cannot detect a
  failure (C-7).

Every remedy is a text change or a test-specification change. None
changes either datapath decision, and a second attempt should be quick.

---

## 2. What is genuinely new

Three things are new; the rest of the change is ordinary.

1. **An evidence class not used before in this project to re-decide a
   ratified convention.** C-BL20 and C-BL21 rest on an inference: the
   ROM's register program (decoded against the PRM), plus the historical
   fact that this ROM draws its hand screen on the A500 it shipped in.
   Every earlier C-BL row filled a corpus silence with reasoning from
   inside the corpus. This amendment chooses between readings, and
   re-renders a case D4 had already called "unpredictable results", on
   evidence from outside the corpus. The milestone will face this
   question again and again (§4.3: "What behavior of the original
   machine allowed this application to work?"). That is why C-3 asks for
   an explicit, reusable ruling.
2. **`blt_a_hold` gains a third writing site with a new timing.** The
   LINE start bit becomes a function of state at BLTSIZE time
   (`blt_adat`, START), no longer of state at the BLTADAT write. The
   other two writing sites are the BLTADAT load (`am_chipset.c:2367-2371`)
   and the AREA word pipeline (`am_chipset.c:6210`). The LINE advance at
   `:6409-6421` also moves the bit.
3. **BLTDMOD becomes dead in LINE mode.** The model now reads a
   documented setup register for nothing in one mode. That is a
   deliberate departure from node0129's and node001F's setup
   prescriptions ("BLTCMOD and BLTDMOD must both be preloaded with the
   width"), argued from the ROM.

Nothing else is new: no state, no field, no `sizeof` change, no new
component relationship, no change to any engine's order, and no change
to the bus or the HAL.

---

## 3. Priority order (§7.3) and architectural boundaries

**§7.3.**

1. **Historical Fidelity.** The amendment is decisively better: under
   the ratified rule the machine cannot draw the reference Kickstart's
   boot screen, and under the amended rule it can.
2. **Architectural Correctness.** The amendment makes A's treatment
   *more* uniform. Ratified D3 step 0 already found that A's load-time
   value is superseded at use in AREA mode (Figure 6-4's alternative).
   The amendment extends the same rule to LINE mode (see C-1).
3. **Maintainability.** Small cost: one more writing site of
   `blt_a_hold`, which the header comment must list (C-8).
4. **Reproducibility.** Deterministic, no change.
5. **Performance.** One branch per BLTSIZE write, negligible.
6. **Development Convenience.** Played no part.

No priority conflict is present.

**Boundaries.**

- **Layer Responsibility (§14.2), No Leakage (§14.3), HAL boundaries
  (§14.4):** not touched. The change lives in `src/machine` only, and no
  host type or HAL call enters.
- **State Ownership (§15.6):** touched, and it holds. `blt_a_hold` stays
  the blitter's, written only inside `am_chipset.c` by the blitter's own
  functions. The storage-writer licence (ADR-0031 D9 / ADR-0036 D5,
  `check_bus_discipline.sh` check 4) is unaffected, because no new
  memory writer is added.
- **Component Isolation (§16.2), No Hidden Coupling (§16.3):** no new
  coupling. One coupling becomes visible and should be written down: the
  LINE start bit now depends on BLTSIZE-time START *and* on
  `blt_adat`'s content at that instant. `blt_adat` is also the register
  a DMA fetch overwrites (C-BL17). That interplay already existed under
  the ratified rule (an AREA A-fetch left `blt_a_hold` holding a pipeline
  word), so it is not new. It is simply unmentioned.

---

## 4. Is a new ADR required (§7.5)?

**No. An in-place amendment of ADR-0036 is the right shape**, for three
reasons:

- The change re-decides two rules *inside* D4's datapath and three
  convention rows of D10.
- It creates no component, state, boundary or interface.
- Its alternatives and consequences are all local to ADR-0036.

This matches project practice (ADR-0054 Amendment A1; ADR-0036's own
Gate 3 annotations). A new ADR would split the LINE datapath's
definition across two documents, which works against §7.4 (a reader
should find it in one place).

**Two qualifications.**

- §7.5's content requirements apply to an amendment too. The problem,
  the chosen solution and the consequences are present; the
  **alternatives considered are not** (C-4).
- The **evidence-class decision** (C-3) belongs neither in an ADR nor
  buried in a blitter amendment. It is a governance ruling for
  Francesco. If he grants it, it should be recorded as a standing rule in
  `HISTORICAL_BOOT_MILESTONE_STATE.md`, where the next release that
  needs it will find it.

---

## 5. The six questions, answered

### A. Are the defects real and correctly located? Does the fix touch only them?

**Defect 1, the start bit, is real.** `am_chipset_custom_write`'s
BLTADAT case (`am_chipset.c:2367-2371`) stores
`blt_a_hold := blt_rot16(value, BLTCON0>>12)`, using the count in force
*at the write*. `blt_start` (`:6130-6153`) never touches `blt_a_hold`.
`blt_line_pixel` then presents
`a = blt_a_hold & blt_afwm & blt_alwm` (`:6344`). A LINE blit therefore
starts at whatever the BLTADAT write left behind.

**The ROM's order, verified by reading the image.**

| offset | decoded instruction | register written |
|---|---|---|
| $56E8 | MOVE.W D1,$62(A0) | BLTBMOD |
| $56EC–$56F0 | MOVE.W D2,D1 / SUB.W D0,D1 / MOVE.W D1,$64(A0) | BLTAMOD |
| $56F4–$56F6 | MOVEQ #-1,D1 / MOVE.L D1,$44(A0) | BLTAFWM:BLTALWM |
| $56FA | MOVE.W #$8000,$74(A0) | **BLTADAT** |
| $5700 | MOVE.W (A2),$60(A0) | BLTCMOD |
| $5716–$571A | ADDQ.W #1,D0 / ASL.W #6,D0 / ADDQ.W #2,D0 | builds BLTSIZE |
| $5740–$5782 | per-plane loop | see below |

Inside the per-plane loop, after the BBUSY wait idiom
(`BTST #6,2(A0)` twice at $5754/$575A):

| offset | decoded instruction | register written |
|---|---|---|
| $5766 | MOVE.L D5,$40(A0) | **BLTCON0:BLTCON1** |
| $576A | MOVE.W A3,$52(A0) | BLTAPTL |
| $576E | MOVE.L D7,$48(A0) | BLTCPT |
| $5772 | MOVE.L D7,$54(A0) | BLTDPT, **from the same register** |
| $5776 | MOVE.W D6,$72(A0) | BLTBDAT |
| $577A | MOVE.W D0,$58(A0) | BLTSIZE |

The loop closes with ADDQ.B #1,D1 / CMP.B D1,D2 / BNE.S $5740. The
amendment's order and offsets are correct.

**Two facts the amendment does not state** (C-5, M-6):

- **BLTADAT is written once, before the plane loop.** The second plane's
  LINE blit of every pair (#6, #10, …, #36) starts **with no ADAT load
  at all**. Under the ratified rule it inherited the first plane's
  *final* bit (after that line's last advance), not a stale rotation.
  For #10, after the vertical #9, that is x = 176 against START's 183.
- **BLTCPT and BLTDPT are written from the same register D7.** So the
  ROM guarantees C = D at setup.

**Defect 2, the D pointer, is real.** On a vertical step
`blt_line_pixel` does `dm = blt_modulo(blt_mod[3])` (`:6429`) and
applies it to `blt_pt[3]` (`:6434`). The ROM never writes BLTDMOD:
`dmod=0000` in all 143 recorded programs, and there is no $066 store in
the decoded window. So every vertical step moved C by 40 and D by 0.

**Does the rendering fix exactly these two and leave AREA alone? Yes.**

- The `blt_start` change is conditioned on `BLT_LINE` at BLTSIZE.
- In AREA mode, `blt_a_hold` is overwritten per word
  (`:6210`, D3 steps 1–2) before any read. The only reader outside the
  AREA pipeline is `blt_line_pixel` (`:6344`; I grepped every
  `blt_a_hold` site).
- The D-modulo change is inside `blt_line_pixel`'s vertical branch
  (`:6428-6437`), which runs only in LINE mode.
- No AREA path reads a value either change produces.

**Does "D steps by BLTCMOD" differ observably from "D := C"?**

In the amended rule, C and D move identically at every step (both by
±2 on a word wrap, `:6412-6424`; both by ±CMOD on a vertical step), so
`blt_pt[3] − blt_pt[2]` is invariant during a blit. The two renderings
therefore differ in exactly two classes of program the model can run:

- (i) **BLTCPT ≠ BLTDPT at BLTSIZE.** Every pixel lands at the D offset
  under "steps by CMOD", and at C under "D := C".
- (ii) **A CPU or Copper write to BLTCPT or BLTDPT during a running LINE
  blit.** C-BL6 makes such writes land immediately. Under "steps by
  CMOD" the new offset persists; under "D := C" it is erased at the next
  pixel.

Nothing else can observe the difference. The pointers are write-only
(C-BL10). The final-pointer continuation (node0020) is equal whenever
the two pointers were equal at the start. The mask is applied
identically to both.

**Trigger.** C-BL21's trigger names class (i) correctly. Class (ii) is
C-BL6's territory and should be said so (M-5). A third rendering is
also consistent with the ROM evidence and is not named: pixel 0 at
BLTDPT's address and later pixels at C's address. Trigger (i) tells
all three apart, which is right, but the alternatives list must name
it (C-4).

### B. Evidence standing (§6.4, §4.3.1); node characterisations; misattribution

**Admissibility.**

- §4.3.1 lists three primary sources for the reconstructed machine. It
  then allows that "Additional information sources may be considered
  only when their reliability is evaluated". It also says unsupported
  behavioural assumptions "must be explicitly marked as hypotheses" and
  "cannot become architectural dependencies until confirmed".
- The milestone's rule 2 reserves to Francesco the admission of any
  non-authorized source (the Emu68 precedent).
- The premise "Kickstart 1.3 draws its hand screen on a real A500" is
  in none of the three sources available here. The RKRMs are not
  available locally, so their silence is unverified, not established.

My assessment: **the inference is strong enough to base a convention
on, but only by Francesco's explicit admission of the evidence class.**

- **Why strong.** The ROM is the production ROM of the reference
  configuration. Under the stale-START hypothesis, line #9 would start
  seven pixels off (x = 176 instead of 183), the outline would stay
  open, and the flood would leak across the bitmap: a catastrophic,
  universally visible failure that did not happen on real machines. The
  decoded register order (ADAT before CON0, no ADAT per plane, no
  BLTDMOD) comes from the artefact itself, via the PRM.
- **Why an admission is needed.** The inference also leans on
  model + ROM evidence: that the model's flood leaks without the lines
  shows *that* a stale START breaks the drawing. That part is evidence
  about model + ROM, not about hardware (rule 2), and the amendment says
  so correctly.
- **What is wrong in the draft.** The amendment's phrase "the same
  standing every C-BL row has" (`0036-blitter.md:1153-1155`) is
  inaccurate. The other rows fill silences by reasoning inside the
  corpus. This one brings evidence from outside it. That is C-3.

**Are node011F and node012D fairly characterised?** I read both nodes
in full.

- **node011F: partly.** The amendment (`:1118-1120`) calls "node011F's
  sentence … a WARNING to programmers ("will lead to unpredictable
  results"), not a description of the result". The quoted first sentence
  is accurate, and true of that sentence. But the node goes straight on:
  > "For instance, if the last person left BSHIFT to be "4", and I load
  > BDATA with "1" and then change BSHIFT to "2", the resulting BDATA
  > that is used is "1<<4", not "1<<2". The act of loading one of the
  > data registers "draws" the data through the machine and shifts it."

  That is a described result (for B) and a general mechanism statement
  ("one of the data registers"). Ratified ADR-0036 itself cites exactly
  that example as a *sourced result*: D3 step 0; C-BL13's sourced part
  "a disabled B presents the load-time value (node011F's warning
  example)"; Alternatives (c), which that example rules out. The draft's
  characterisation therefore (a) omits the adjacent sentences that
  answer it (Family A-v), and (b) contradicts the ratified reading of
  the same node without annotation. This is a selective reading, not a
  misattribution: the quoted text is quoted correctly. It is a
  condition, C-1.
- **Adjacent and unused: node0128.** The Gate 0 record lists it as read
  in full. It says "The A shift value should be set to the x coordinate
  of the first point (x1) modulo 15". That identifies START with the A
  shift, which makes node011F's advice ("load the … data registers only
  after setting the shift count in BLTCON0/BLTCON1") apply to LINE-mode
  A by the corpus's own naming. The honest statement is therefore: for
  the ROM's order, the corpus's only word is "unpredictable results".
  Ratified D4 turned that into a convention (the stale count); the
  amendment turns it into a better-evidenced one (C-1).
- **node012D: not fairly characterised. BLOCKING (B-1).** The node's
  key point reads, in full, "Shifts are done on immediate data as soon
  as it is loaded". The node carries no example for that bullet. Its
  foot links three listings: Clearmem, Simpleline and Rotatebits. The
  amendment (`:1120-1121`, echoed in the Gate 0 record F-BLK4 at
  `research_gate0.md:57-58`, "exemplified on B") says "node012D's key
  point is stated for the blitter in general and its example is the B
  texture". There are two readings, and neither survives:
  - If "its example" means the BSHIFT/BDATA example, that example is
    **node011F's**, not node012D's. It is also not a texture: it is
    plain BDATA in an AREA-mode context. The claim is attributed to the
    wrong document and misdescribed.
  - If "its example" means node012D's linked Rotatebits (whose
    immediate B data is a texture), the description is selective. The
    same node links Simpleline, and Rotatebits itself also loads
    immediate **A** data (BLTADAT = $8000 after BLTCON0, in LINE mode).
    That is exactly the channel and mode the amendment says neither
    node addresses. Calling the node's example "the B texture" hides
    the one example that is on point. That example is in the manual's
    order, so it does not discriminate; that is fine, but it has to be
    said.

  Under Francesco's standing ruling (ADR-0047 ratification,
  2026-09-06), a citation that makes a node carry something it does not
  is **blocking regardless of its weight**, and precedent does not
  lower that.
- **Other citations, checked and correct:**
  - node0129: "BLTDMOD = width of the bitplane in bytes"; BLTAPT =
    (4·dy) − (2·dx); "x1 modulo 15".
  - node001A: "The A bit is automatically moved across the word by the
    hardware".
  - node0020: "(2Y-X)". Quoted correctly, but see C-6 on how it is
    characterised.
  - D4's own "stale count's rotation" sentence (`:339-341`).

### C. Do D11's listing oracles give identical results under the amended rule?

**Yes, and the reason is slightly broader than the amendment says.**

- **simpleline.asm (node02DF)** writes BLTCON0, BLTCON1, CMOD, DMOD,
  AMOD, then BLTADAT, masks, CPT, DPT and SIZE on *every* call. At the
  ADAT write the count is START and BLTCON1 already has LINE = 1, so
  `blt_rot16` rotates right. At BLTSIZE, under the amendment, the same
  START is used and LINE = 1 again gives a right rotation: the same
  value. The listing writes CMOD = DMOD = width, so D-by-CMOD equals
  D-by-DMOD.
- **rotatebits.asm (node02E0)** writes BLTADAT **once** and then issues
  d0 blits. Blits 2..d0 get no fresh ADAT load. They stay identical only
  because the rotatebits line is vertical with dy = 0: AMOD = −60,
  BMOD = 0 and APTL = −30 keep SIGN = 1 for ever, so the bit never moves
  and `blt_a_hold` after one blit equals `rot16($8000, d1)`, which is
  exactly what the amendment recomputes. CMOD = DMOD = 2, so the D
  change is inert. (`test_blitter.c:1986` runs d0 = 1 anyway.)
- **The amendment's claim needs widening** (C-5). "With the manual's
  order the two rules give the same value" (`0036-blitter.md:1101-1105`)
  is true per blit only when the ADAT load follows that blit's final
  BLTCON0 write. It is also true for a following blit when the previous
  LINE blit made no horizontal step.
- **Confirmed by execution, outside the repository.** I copied `src/`,
  `include/` and `tests/` to the scratchpad and applied the two changes:
  `blt_start` under `BLT_LINE` sets
  `blt_a_hold = blt_rot16(chipset, blt_adat, BLTCON0>>12)`, and the
  vertical step uses `dm = cm`. I built `test_blitter` against both
  copies and diffed the two outputs: **identical, both "ALL BLITTER
  CHECKS PASSED"**. That covers group 7 (clearmem ×2, simpleline in 8
  octants, rotatebits for d1 = 0, 5, 15) and group 1's LINE-mode decode
  check (`:485-490`). The write path is unchanged, so that check still
  sees the load-time value.

### D. C-BL20/21 triggers; narrowed C-BL13; C-BL4's rewording; what else is now contradicted

- **C-BL20's trigger** is right for the case it names. It misses the
  *continuation* case: a LINE blit issued with no ADAT load since a
  previous LINE blit that moved the bit. That is the ROM's second-plane
  pattern, and old and new rules differ there. It is decided jointly by
  ratified D1 ("ASH and BSH do not mutate") and C-BL20, and the trigger
  should name it (C-5).
- **C-BL21's trigger** is right (see A). Class (ii) belongs to C-BL6.
  Owners are not stated for either new row (M-4).
- **Narrowed C-BL13 for AREA mode is still true.** Every AREA path is
  untouched: A re-derived per word, B presented as loaded, the rotation
  form, DESC-at-write, old-word untouched.
- **But narrowing C-BL13 as a whole "to AREA mode" is too broad**
  (`:1114-1117`). C-BL13 also carries B's load-time rotation and its
  *rotation* form, and LINE mode depends on both:
  - D4 step 2 and C-BL5 read "the load-rotated B value".
  - D3 step 0 says the rotation form "is chosen because it is the only
    form under which the LINE texture keeps all sixteen bits (D4,
    rotatebits.asm)". The convention's own justification is a LINE
    listing.
  - Narrowed as drafted, C-BL5 has nothing to stand on, and a LINE-mode
    BLTADAT load *during* a running LINE blit (which still overwrites
    the moving bit through the mode-blind write path) is left with no
    convention except C-BL6's generic one.

  This is C-2.
- **C-BL4's rewording is half right.**
  - node0020 does print "(2Y-X)" and node0129 prints (4·dy) − (2·dx).
  - But **node001F**, unread (B-2), prints AMOD/BMOD as "(4Y-4X) and
    (4Y)". Appendix A thus pairs a 1× accumulator with 2× modulos. That
    is not a consistent Bresenham at any scale. node0020 is not "the 1×
    scale" in any sense the ROM follows.
  - The ROM's program is a *consistent* 1× triple. From the decode:
    BLTBMOD = 2dy, BLTAMOD = D2 − D0, and BLTSIZE = (D0+1)<<6 | 2. With
    h = dx + 1 (e.g. #5: $05C2 → 23), D0 = dx, so D2 = 2dy − dx. The
    logged BLTAPTL values (#13 ⇒ 10, where 2dy − dx = 11) are consistent
    with this value having bit 0 cleared by D1's pointer mask ($07FFFE)
    whenever dx is odd: 7 of the 14 plane-1 programs, exactly the
    odd-dx ones. That A3 = D2 was not decoded (it lies outside the
    window), so this is an inference.
  - The loss is **decision-neutral**: an odd accumulator plus even
    increments is never zero, so `e ≥ 0 ⇔ e − 1 ≥ 0`.
  - But D1's C7 note (`:120`) says the mask "does not corrupt it for the
    documented setup … a program loading an odd BLTAPTL loses its bit 0".
    Kickstart is now such a program, and the ADR must say why that is
    harmless (C-6).
  - **C-BL4's tie rule is now consequential for the boot screen.** Line
    #27 (APTL = 0: a zero-term line, exactly C-BL4's trigger case) and
    line #33 (one zero term mid-line) each place one pixel by the tie
    convention: (122,95) against (123,95), and (110,109) against
    (110,108). The other 12 plane-1 lines are tie-free. The register row
    should record this (C-6).
- **Other places in ADR-0036 now contradicted or incomplete and not
  annotated** (all C-8):

  | location | problem |
  |---|---|
  | D1 `blt_a_hold` row (`:123`) | lists writers (a) and (b); now also (c), BLTSIZE in LINE mode |
  | D1 `blt_pt[0]` row, C7 note (`:120`) | see C-6 |
  | D2 row $058 (`:152`) | an exhaustive list of BLTSIZE's effects; now incomplete |
  | D2 row $070–$074 (`:154`) | should point to the LINE supersession |
  | D3 step 0 (`:219-221`) | "observable only in LINE mode (D4)" is now false: after the amendment A's load-time value has no observable in either mode, except a load during a running blit (C-BL6) |
  | D4 preamble (`:309`, "twice the scale") | superseded wording |
  | D4 step 1 (`:321-341`) | "the loaded, load-shifted A value … the stale count's rotation" |
  | D4 step 6 (`:378-380`) | "±BLTDMOD to `blt_pt[3]`" |
  | D10 C-BL4, C-BL5, C-BL13 rows | need the new wording |
  | Alternatives, "One uniform rule for immediate data" (`:936-949`) | its (c) relies on the warning example as a result |
  | Consequences (`:1026-1029`) | "Kickstart 1.3's own use of the blitter (graphics.library) becomes possible to run" was false as ratified; R0449 is the evidence |

  The amendment says "D4 amended in place". These annotations must
  exist before ratification, or be listed as Gate 3 obligations with
  the exact passages named.

### E. The Gate 3/4 plan

**Is "the Bresenham line between the endpoints" well defined? Not for
two of the lines, and the test must say what it computes.**

I decoded all 28 LINE programs from the committed logs and simulated
the amended D4 independently in Python, not from the model's code. The
results:

- **Twelve of the fourteen plane-1 lines** (#5, 9, 13, 15, 17, 19, 21,
  23, 25, 29, 31, 35) contain no zero-accumulator decision. Both
  tie-breaking rules give the same set, and the endpoint Bresenham is
  well defined.
- **#27 and #33 depend on the tie rule.** Under the model's C-BL4
  (SIGN = 0 at acc = 0, so the minor step is taken) they match the
  patched run's pixel diffs exactly. Under the other rule they differ by
  one pixel each.

The test must therefore compute, per program:

- (x1, y1) from BLTCPT and START.
- The octant from SUD/SUL/AUL.
- dx = h − 1 (cross-checked against (BMOD − AMOD)/2 at the ROM's
  scale) and dy = BMOD/2.
- (x2, y2) from those.
- Pixel k at major offset k and minor offset
  **j_k = ⌊(2·k·dy + dx) / (2·dx)⌋**, where ties resolve toward the
  minor step.

It must also state that #27 and #33 assert **C-BL4's convention**, not a
hardware fact.

**Other problems with the specified test** (all C-7):

- **"Sixteen" does not match the evidence.** The logs hold **28** LINE
  programs, 14 plane pairs: #5/6, #9/10 and #13–#36. The same "16"
  appears in the release document (`:29`, `:41`), in the amendment
  (`:1163`) and in the investigation (§5). Enumerate them by number.
- **The committed log is a register snapshot at BLTSIZE, not the ROM's
  write stream.** It records neither BLTSIZE nor the write order. The
  order is committed only for the first pair
  (`draw_register_write_order_first_line_pair.log`). And A= is the
  post-mask pointer. "Register values as the ROM wrote them, in the
  ROM's order" is not what the evidence holds. Either commit a
  per-program write stream (values as written, in order, including
  BLTSIZE and the *absent* ADAT write before each second-plane blit), or
  state how h and the order are derived.
- **The fourteen plane-2 programs (LF $2A = C·¬A with texture $FFFF)
  write zeros into a zeroed plane.** Every one shows "0 px changed", so
  as recorded they cannot detect a failure. Yet they are the programs
  that exercise the *no-ADAT-load continuation*. Pre-set plane 2 on the
  line's pixels, and run each pair in the ROM's order with no ADAT
  write before the second blit.

**Convention probes.**

- The C-BL20 probe (ASH changed between the ADAT load and BLTSIZE) is
  right; add the continuation probe.
- The C-BL21 probe (BLTDMOD ≠ BLTCMOD) rejects the old rule but **cannot
  tell D-by-CMOD from D := C**. Add BLTCPT ≠ BLTDPT, so that the chosen
  rendering is asserted and not merely the rejected one.

**Structural clauses.**

- "`blt_mod[3]` read in `blt_line_pixel` nowhere" can be implemented in
  `check_blitter_structure.sh`'s existing style: comment-stripped
  source, a `sed` range on the function, `grep -c` = 0.
- "`blt_a_hold` assigned in `blt_start` exactly once, under `BLT_LINE`"
  can be checked for the count. The "under `BLT_LINE`" part is fragile
  at grep level. Pair it with a white-box behavioural assertion (C-9):
  - An AREA BLTSIZE leaves `blt_a_hold` as the load left it.
  - A LINE BLTSIZE sets `rot16(blt_adat, START)`.

**Gate 4 end to end.** The frame is model + ROM evidence (rule 2). There
is no hardware reference image of the hand, so "complete hand" means:
the display is enabled, and the drawing is complete and contained. Two
of its pixels rest on C-BL4. Say so in the acceptance text.

### F. §6.5, §7.3, §7.5: minimal, permitted, right shape

- **Minimal (§6.5).** Two local edits in one translation unit, no
  state, no header field. The Gate 3 bound "no header" is too narrow
  only for a *comment*: `am_chipset.h:2310-2319` lists `blt_a_hold`'s
  writers (C-8).
- **Permitted direction.** A dated in-place amendment of a ratified
  ADR, held for Francesco's ratification (§6.3, §11.2 respected: no
  frozen document is edited). The release correctly keeps R0426's frozen
  records untouched.
- **Right shape.** An amendment, as argued in §4.
- **§7.3.** Satisfied, as argued in §3.
- **§7.5.** Unmet only for alternatives (C-4).

---

## 6. Findings

### BLOCKING

**B-1: node012D is credited with an example it does not carry.**

- Where: `0036-blitter.md:1120-1121`, and the same in the Gate 0 record
  F-BLK4, `research_gate0.md:57-58`.
- The problem: "node012D's key point is stated for the blitter in
  general and its example is the B texture". node012D carries no example
  for that bullet. The BDATA/BSHIFT example is node011F's, and it is not
  a texture. If Rotatebits is meant, the same node's linked listings
  load immediate **A** data in LINE mode (Simpleline, and Rotatebits
  itself), which is the case the amendment says no node addresses.
- Why blocking: under Francesco's standing ruling (2026-09-06), a
  citation that makes a document carry something it does not is
  blocking regardless of consequence. Precedent does not downgrade it.
- **Remedy:** replace the clause with what the node carries. Suggested:
  "node012D's key point is general and has no worked example; its
  linked listings (Simpleline, Rotatebits) load immediate A — and
  Rotatebits immediate B — only after setting the count, so they do not
  discriminate". Correct F-BLK4 in the same way.

**B-2: three on-topic nodes came back from the record's own sweep,
were filed as "index hits", and were never read (Family A-ii, A3
mechanism).**

The Gate 0 record's pattern
(`LINE|line mode|BLTADAT|BLTDMOD|immediate|start bit|SING|texture`, run
with `LC_ALL=C /bin/grep -a`) returns **35 nodes**. The record
dispositions about ten by name and files "the rest" as index hits
(`research_gate0.md:13-15`). Among "the rest" are three
register-summary nodes whose LINE DRAW text is on point:

| node | register | LINE DRAW text | bears on |
|---|---|---|---|
| **node001D** | BLTSIZE | "should be done last, after all pointers and control registers have been initialized" | — |
| **node001E** | BLTxDAT | "BLTADAT is used as an index register and must be preloaded with 8000" | supports F-BLK1 |
| **node001F** | BLTxMOD | "BLTAMOD and BLTBMOD … (4Y-4X) and (4Y) … BLTCMOD and BLTDMOD must both be preloaded with the width" | F-BLK2 (unchanged in conclusion) and F-BLK5 / C-BL4 (changes the text; C-6) |

Precedent: R0409 attempt 1, F-1 (unread on-topic nodes = BLOCKING);
the protocol's A-ii ("a node in cache with no disposition recorded is
NOT a consulted source").

**Remedy:**

- Give each of the 35 hits its one-line disposition.
- Read and use 001D, 001E and 001F. Fold node001F into F-BLK2 and
  F-BLK5, node001E into F-BLK1, and node0128's "The A shift value" into
  F-BLK1 and F-BLK4.
- Record the erratum as the completeness family's next occurrence, as
  the protocol requires.

### CONDITIONS (apply in the same revision)

**C-1: rewrite the immediate-data reconciliation** (`:1114-1125`;
F-BLK4).

- State what node011F carries: the warning, the B result ("1<<4"), and
  the general mechanism sentence.
- State that node0128 names START "the A shift value", so the warning's
  advice covers LINE-mode A, and the corpus's only word on the ROM's
  order is "unpredictable results".
- State that ratified D3 step 0 already found A's load-time value
  superseded at use in AREA mode (Figure 6-4). The amendment extends
  that ratified A-channel rule to LINE mode and replaces D4's convention
  for an undefined case with a better-evidenced one. It contradicts no
  sentence: the load-time shift still happens and is superseded, as in
  AREA.
- Annotate D3 step 0 and the Alternatives entry accordingly.

**C-2: narrow C-BL13 by channel and consequence, not by mode.**

- C-BL13 keeps governing every load in both modes: WHEN, the rotation
  form and DESC-at-write.
- In LINE mode, the A value a pixel uses is re-derived at BLTSIZE
  (C-BL20), just as in AREA mode it is re-derived per word.
- B's load-time rotation stays in force in LINE mode as C-BL5's source.
- A load during a running LINE blit overwrites the moving bit through
  the mode-blind write path; that case is C-BL6's (say so).
- C-BL5's row and D4 step 2 then remain anchored.

**C-3: ask for an explicit admission of the evidence class, and
evaluate its reliability** (`:1142-1155`).

- Name the class: the universally observed behaviour of original
  Commodore system software on the original A500. It is not in
  §4.3.1's list, and the RKRMs are unavailable, so their silence is
  unverified.
- Write the reliability evaluation required by §4.3.1's "additional
  information sources" clause.
- Replace "the same standing every C-BL row has" with a request to
  Francesco for a ruling (milestone rule 2).
- If granted, record it as a standing rule in the state file.

**C-4: add the alternatives section (§7.5).** Each alternative should
name the program that tells it apart from the chosen rule, and the
reason it was rejected.

- For the start bit:
  - *At BLTSIZE*: chosen.
  - *Re-derived per pixel from ADAT with a moving count*: needs START to
    mutate or a new position scalar, which is new state and contradicts
    D1's non-mutation.
  - *Re-rotated at the BLTCON0 write*: couples BLTCON0's write path to
    ADAT and to BLTCON1 state at write time, and reintroduces exactly
    the write-order dependence the amendment removes.
- For the D pointer:
  - *D steps by BLTCMOD*: chosen, the smallest change.
  - *D := C per pixel*.
  - *Pixel 0 at BLTDPT, later pixels at C's address*: consistent with
    every C = D program. The reviewer is aware that literature which is
    not admitted (emulator and demoscene sources, not authorized under
    §4.3.1 or milestone rule 2) describes a behaviour of this shape. It
    is named here only so the list is complete and C-BL21's trigger is
    known to be live, not as evidence.

**C-5: complete the "Why" and the equivalence claim.**

- The ROM loads BLTADAT once per line, before the plane loop
  ($56FA < $5740), so each second-plane blit started from the first
  plane's final bit under the ratified rule.
- The amended rule changes every LINE blit not immediately preceded by
  its own ADAT load after its final BLTCON0 write.
- Restate `:1101-1105` with that precise condition, and give the
  rotatebits reason (dy = 0, the bit never moves).
- Add the continuation case to C-BL20's trigger.

**C-6: rewrite C-BL4 and D1's C7 note.**

- Cite node0020 ("2Y-X"), **node001F** ("4Y-4X", "4Y"), node0128 and
  node0129 (a consistent 2× setup), and the ROM (a consistent 1× triple,
  decoded above).
- The model is scale-free for any consistent triple.
- At 1× the accumulator is odd whenever dx is odd, and D1's mask drops
  bit 0 (the logged values of the 7 odd-dx programs). This is
  decision-neutral: odd plus even increments never reaches 0. Say so in
  D1's C7 note.
- Record in the C-BL4 register row that Kickstart's hand contains a
  zero-term line (#27) and a mid-line tie (#33), so C-BL4's tie rule
  places two boot-screen pixels.

**C-7: specify the Gate 4 line test precisely** (see E).

- Enumerate the 28 programs by number and correct "sixteen" in the
  release document, the amendment and the investigation's hand-off.
- Commit the per-program write stream, or state the derivation of h
  and the order.
- Give the oracle formula j_k = ⌊(2k·dy + dx)/(2dx)⌋ with the tie rule
  named as C-BL4, and mark #27 and #33 as asserting the convention.
- Make the LF $2A programs discriminating: pre-set plane 2 and run the
  pairs in the ROM's order.
- Add the BLTCPT ≠ BLTDPT probe and the continuation probe.
- The test drives registers directly and embeds no ROM code (milestone
  rule 1).

**C-8: widen the Gate 3 bounds to the comments and annotations the
change makes stale, and sweep for them** (blast-radius rule).

- `am_chipset.h:2310-2319`: `blt_a_hold`'s writer list. Comment only;
  `sizeof` unchanged.
- The header comments of `blt_start` (`am_chipset.c:6106-6129`) and
  `blt_line_pixel` (`:6312-6338`, "TWICE THE SCALE").
- The BLTADAT write-path comment (`:2329-2360`).
- `test_blitter.c:2007`'s message ("vertical major step through
  BLTCMOD/BLTDMOD").
- The state-file rows for C-BL4 and C-BL13.
- The ADR-0036 passages listed under D.
- `CMakeLists.txt`, for the new test's target, its `add_test` and its
  `verify` dependency.

**C-9: implementation discipline.**

- Compute the start bit with `blt_rot16` (its "one spelling",
  `:5970-5992`; it rotates right because LINE = 1 at BLTSIZE), not with
  a second inline rotation as the scratch patch did.
- Back the "under `BLT_LINE`" structural clause with the white-box
  assertion described in E.

### MINOR

**M-1.** "159 of the ≈ 430 pixels" (`:1061-1062`) does not reproduce
from the committed log. The 14 plane-1 programs specify
Σ(dx+1) = **351** pixels. Correct the figure or show its derivation
(§7.2).

**M-2.** The release document's Scope (`R0450_…md:32-34`) says "the
programs use LF $CA with texture $FFFF". The line programs use **LF $EA**
(plane 1, A + C) and **LF $2A** (plane 2, C·¬A); $CA is the flood
segments' AREA function. "Texture $FFFF" and "ONEDOT not exercised"
are correct: SING = 0 in all 28.

**M-3.** "fourteen LINE blits" (`:1061`): they are fourteen line pairs,
28 LINE blits, 14 of them visible.

**M-4.** State the owner of C-BL20 and C-BL21 (R0450 / the milestone
release flow). D10's header default names R0426.

**M-5.** C-BL21: say that a pointer write during a running LINE blit is
C-BL6's case.

**M-6.** Record that BLTCPT and BLTDPT are written from one register
(D7 at $576E/$5772). That is *why* Kickstart cannot tell "D by CMOD"
from "D := C", which strengthens the trigger's rationale.

**M-7.** The investigation cites `am_chipset.c:6432-6435`; on main the
vertical step is at `:6428-6437`. Trivial line drift.

**M-8 (an observation for R0449, not this amendment).**
`gate0_hand_investigation.md` quotes about a dozen Kickstart instruction
words verbatim, as hex, next to their offsets. Milestone rule 1 says the
ROM's "bytes may not" be committed. Whether short decoding quotations
fall under that rule is L1-d-adjacent and Francesco's call. This review
deliberately records offsets and mnemonics only.

---

## 7. Gate 2 recommendation

**FAIL, bounded remediation**, for Francesco's decision.

- **Endorsed:** both defects, both corrections, AREA mode untouched,
  D11's oracles unaffected (verified by execution), the amendment shape,
  and the substance of C-BL20 and C-BL21.
- **Required before a second attempt:** B-1 (correct one clause) and
  B-2 (disposition the 35 hits; read and use 001D, 001E and 001F).
- **To apply in the same revision:** C-1 to C-9.
- **Francesco's own decision, separate from the review:** the evidence
  class (C-3). A ruling there, recorded once, will serve every later
  Historical Boot release that meets the same question.
