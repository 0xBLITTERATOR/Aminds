# R0449 Gate 2 — Architecture Review, attempt 1 (blind): ADR-0055, the disk sense lines under the no-drive posture

**Reviewer:** `gate-architecture-review` subagent, invoked by the R0449
session, 2026-09-10. **Blind:** no expected verdict was given, and the
invoking session's own view of the ADR was not supplied.

**Model and effort, recorded before anything else (rule 14, §7.2).**
This Gate ran on the subagent's ordinary frontmatter default, **Opus**
(the model actually serving the request identifies as `claude-opus-5`,
1M context). The Machine Timing design-phase override does **not**
apply — that phase closed 2026-08-24 (`CLAUDE.md`, the CLOSED section)
and `HISTORICAL_BOOT_MILESTONE_STATE.md` §"Model policy" states this
milestone carries **no** pin. No Fable→Opus substitution occurred and
none was needed; nothing was escalated or de-escalated silently.
Effort: neither settings file in force carries an `effortLevel` key
(`.claude/settings.json` holds a `permissions` block only; the
user-level `~/.claude/settings.json` holds `permissions`, a session
`model` pin and a notification flag), so the effort actually applied is
**not observable from the settings** and is not asserted here — stated
rather than assumed, per §7.2. Escalation basis: rule 13 (Gate 0's
dependency analysis, `docs/research_gate0.md` §"Dependency analysis").
Per this Gate's own charter that finding is not re-litigated.

---

## 1. Verdict

**FAIL** (recommendation to Francesco; final approval is his — Manifest,
*Human and AI Collaboration*; Roadmap §3).

The release's central answer is right and is properly sourced: **a
selected drive with no diskette pulls DSKCHANGE\* low, and that is the
one bit that unblocks the boot.** node01AA carries it verbatim, the
gating is the wiring's own, and the alternatives section rejects the
right rivals for the right reasons. Nothing in this review asks for a
different machine behaviour on PA2.

The ADR nevertheless cannot go to ratification as written, on three
blocking grounds: **(B-1)** one of its four sourced values rests on a
clause node01AA does not carry — and the corpus node that does govern
that value, node0111 (*Identification Mode*), was never swept; **(B-2)**
D3 declares its event set complete ("the two events that can change it")
and it is not, by D3's own text; **(B-3)** D1 decides, without argument
and without a source, that the machine has **four** drives. Each remedy
is surgical, and none of them changes PA2's value; a re-attempt should
be cheap.

---

## 2. What is genuinely new

Three things, named precisely, because the rest of the change is
ordinary:

1. **The first production writer of a CIA port-input pin from outside
   the CIA module.** `port_a_input` exists and is documented as wiring
   data whose bits "a future driver (keyboard, disk) lowers … by wiring,
   not by patching the chip" (`include/aminds/am_cia.h:177-186`), but no
   production code has ever written it — the only writers today are
   `am_cia_init` (`src/machine/am_cia.c:39-40`) and one test
   (`tests/machine/test_cia_core.c:152`). This release makes the field
   live.
2. **The first consumption of CIA-B PRB's *drive* meaning.** ADR-0031 D9
   defers it by name: "CIABPRB drive select/step consumption (the ports
   are modeled CIA state already — their DRIVE meaning arrives with the
   drive layer)" (`docs/adr/0031-disk-dma.md:313-314`). ADR-0055
   partially discharges that deferral one release early, for the select
   bits only.
3. **A change of machine posture, not merely of a value.** ADR-0031
   states "No drive, no medium, no ADF layer exists" (`:68-71`) and
   "Absent-drive posture: no calls → read DMA waits indefinitely"
   (`:132-134`). PA2 = 0 is, in node01AA's own terms, the answer of *a
   drive that is present and empty* — no drive at all reads the pull-up.
   The model therefore stops being a machine with no drive and becomes a
   machine with an empty one. That is the genuinely new architectural
   statement, and the ADR never makes it.

What is **not** new, and correctly so: no new machine state
(`sizeof(am_machine_t)` unchanged); no new HAL surface; no bus, arbiter
or timing change; no new module.

---

## 3. Findings

### BLOCKING

**B-1 — A misattributed citation on PA5, and the node that governs PA5
was never swept.**

ADR-0055's Context renders node01AA's RDY- entry as: "motor on —
*'indicates the selected disk is installed and rotating at speed'*;
motor off — **an ID data line the driver ignores**"
(`docs/adr/0055-disk-sense-lines-no-drive.md:29-31`), and D1 reuses the
clause as a reason: "with the motor off the ID line is ignored" (`:43`).

node01AA says (verified verbatim in the cache): *"When a disk drive's
motor is on, this line indicates the selected disk is installed and
rotating at speed. **The driver ignores this signal.** When the motor is
off this is used as a ID data line. See below."* The "driver ignores"
sentence attaches to the **ready** indication, not to the ID line. The
ADR moves it, and the moved claim is not merely unsupported — it is
contradicted by the corpus:

- **node0110** (pin 1, RDY\*): *"If motor on, indicates disk installed
  and up to speed. If motor not on, identification mode. See below."*
- **node0111** (*E / External Disk Interface Specification /
  Identification Mode*), the node node01AA's "See below" points at:
  *"An identification mode is provided for reading a 32-bit serial
  identification data stream from an external device … enter a loop
  where SELxB\* is driven active, read serial input data on RDY\*
  (pin 1), and drive SELxB\* inactive … DEFINED IDENTIFICATIONS —
  `$0000 0000 - no drive present.` `$FFFF FFFF - Amiga standard 3.25
  diskette.` … The serial input data is active low and must therefore be
  inverted to be consistent with the above table."*

Per Francesco's ruling of 2026-09-06 (ADR-0047 ratification; §6.4), a
citation to a document that does not carry the claim is **BLOCKING**,
and the milestone state file repeats it in its standing rules.

The remedy is small and it *improves* the decision. The model's PA5 = 1
(motor off, selected) is not an ignored line: read 32 times through the
ID loop it yields all ones, which inverted is `$00000000` = **"no drive
present"** — which is precisely the posture the release means to
present, and it is SOURCED (node0111), not a hand-wave. Rewrite the
clause, cite node0111, and state the consequence: **the model answers
the ID protocol with "no drive present" on every unit** while
simultaneously answering CHNG\* as a drive that exists (see B-3). One of
those two answers has to be chosen deliberately and the other disclosed
as a residual with owner (the drive layer) and trigger.

Note the mechanism of the miss for the record: F-KS3's sweep pattern is
`CHNG|DSKCHANGE|DSKRDY|RDY-|TK0|DSKTRACK0|WPRO|DSKPROT`
(`docs/research_gate0.md:40`). node0111 spells the signal `RDY*`, not
`RDY-`, and node0110 — the node that *links* it and whose own pin-1 text
names identification mode — was dispositioned "index only"
(`:43-45`). This is the A-iv-quater shape of a Family-A miss
(`docs/guides/GATE0_RESEARCH_PROTOCOL.md`, "a sweep is complete with
respect to a *reachability relation*, not just a pattern"): a USED node's
outbound link to the decisive node was not followed.

**B-2 — D3's event set is declared complete and is not, by D3's own
text.**

D3 is titled "a derived input, computed at **the two events that can
change it**" and lists reset and "every CIA-B PRB write"
(`:56-63`). Two events are missing, and the first is named in D3's own
next sentence:

1. **DDRB writes.** D3 says the derivation "reads CIA-B `prb`/`ddrb`
   (output bits only count as driven; an input bit reads its pull-up
   1 = deselected)" (`:62-63`). A value the derivation reads is a value
   whose change must re-run it. The ordinary guest sequence is DDRB
   first, then PRB, which hides the defect; the reverse order (or any
   later DDRB write, e.g. a driver releasing the port) leaves a stale
   answer. D5's own case (3) — "PRB with DDRB bit 3 as input →
   deselected regardless of `prb`" (`:80-81`) — passes or fails
   depending on the order the test writer happens to choose, which is
   the signature of an unclosed event set.
2. **PBON on PB6 — and it changes the answer with no register write at
   all.** node0135, transcribed into ADR-0022 D5
   (`docs/adr/0022-cia-8520-pair.md:190-195`) and implemented at
   `src/machine/am_cia.c:247-256`: *"This function overrides the DDRB
   control bit and forces the appropriate PB line to become an output."*
   PB6 is **SEL3\*** (node0117/node014A). With CIA-B CRA PBON set,
   SEL3\*'s level is Timer A's output, which changes on **underflow** —
   an event with no write anywhere. Reading raw `prb`/`ddrb` is
   therefore not "the wiring's answer" for SEL3\*, which is the ground
   D2 stands on.

This matters beyond tidiness because a derived duplicate that can go
stale is the one failure mode this codebase has already paid for once:
`am_machine.c:399-402` records it for the overlay — "revision 1's
divergent state, where the overlay was on while CIA-A said off and the
next PRA write would silently drop the ROM mid-boot, is unreachable by
construction." ADR-0055 must reach the same "by construction" standard.

Three closures are available and the ADR should pick one explicitly:
(i) enumerate the full event set (reset; PRB, DDRB, CRA, CRB writes to
CIA-B; and the E-tick when either PBON is set); (ii) derive from the
**pin** through a CIA accessor that carries node0135's override (the
`prb_read` logic, exposed as a `port_b_pin`), which removes (i)'s
write-event list for direction but not the timer-underflow case;
(iii) recompute at the point of **use** — a chipset entry called on the
CIA-A PRA read path, which makes staleness unrepresentable at the cost
of one call per PRA read. If PBON-on-SEL3\* is instead ruled out of
scope, it needs a convention row with owner and trigger, not silence
(the boot observed at Gate 0 leaves CIA-B's timers unused —
`gate0_hand_investigation.md:23` — so the cost of excluding it is
disclosed, not zero).

**B-3 — D1 decides that the machine has four drives, without a source
and without saying so.**

D1 gates on "any of CIA-B PRB bits 3–6 (SEL0–3\*)" (`:39-40`), and D5
case (2) freezes it as a test: "each of DF1–3 the same" (`:79`). The
corpus distinguishes the units by name — node0117/node014A: "PB3.. SEL0\*
select **internal** drive", "PB4/5/6.. SEL1\*/2\*/3\* select **external**
1st/2nd/3rd drive"; node018F: "PB3 DSKSEL0\* Select drive 0 (internal
drive)"; node0112 (*Limitations*): "A maximum of 3 external devices may
reside on this interface, **but specific implementations may support
fewer**". The ratified reference machine is a bare A500 (pinned machine
configuration, 2026-08-24) with its internal drive and no external
enclosure. On that machine SEL1–3\* select nothing and the sense lines
stay at their pull-ups — exactly D2's answer, not D1's.

So as written the ADR asserts three drives that do not exist, under a
decision labelled "the wiring's answer". Under §7.3 priority 1 that is
the wrong way round: Historical Fidelity says gate on **SEL0\*** and
leave SEL1–3\* to D2's pull-ups.

The same finding has a second half, which is the one that reconciles
this ADR with ADR-0031: **the ADR never states which machine it is
presenting.** PA2 = 0 *is* the assertion "a drive is present and empty"
(node01AA: the latch belongs to the drive, and only "a selected drive
will drive this signal low"). ADR-0031 says "No drive, no medium"
(`:68-71`). Both cannot stand unqualified. The honest posture — and the
one that matches the release's own objective — is: **the internal drive
DF0 is present and empty; no external drives are attached; no medium
exists, so the data path is unchanged (ADR-0031 D2 stands verbatim).**
Say it in one sentence in D1, annotate ADR-0031's Context and D2 in
place, and B-3 is closed. Note that this is a machine-*configuration*
statement of the kind Francesco has previously fixed in writing (chip/
slow RAM, no fast RAM, Kickstart 1.3), so it belongs in front of him at
ratification, explicitly, not implied by a bitmask.

### CONDITIONS

**C-1 — Name the call site, and prefer a CIA entry to a cross-module
field write.** D3 says "`am_chipset.c` derives … at every CIA-B PRB
write" (`:57-60`). There is no CIA-B PRB write event inside
`am_chipset.c`: CIA register writes are dispatched in
`src/machine/am_memory.c:636-647` (`timed_byte_write`), which is also
where the OVL re-derivation lives (`:642-646`). As written D3 is not
implementable in the module it names. The precedent to follow is exactly
that OVL clause — memory, having performed the write, calls one entry
(`am_chipset_custom_strobe` at `am_memory.c:632`, inside that same
function, shows Memory→Chipset is already an allowed, ratified
direction) — with the derivation function itself in
`am_chipset.c`, which is the module that owns both CIA instances
(`am_chipset.c:334-339`, `:983-988`) and is therefore the right home for
board wiring. Second half: prefer a public CIA entry (the
`am_cia_serial_input` shape, `src/machine/am_kbd_model.c:147-149`) over
poking `cia_a.port_a_input` from another translation unit. §16.3 asks
for explicit communication paths, §15.6 for one authoritative owner, and
the drive layer of release 2 will need the same entry — build it once.

**C-2 — Record D3's own alternatives (§7.5).** The Alternatives section
argues the *value* and the *gating* (A–D) and says nothing about the
*seam*, which is the genuinely new part. ADR-0031 D2 sets the house form
("The nearest in-house alternative, considered (§7.5): a passive input
FIELD in the CIA `port_x_input` shape — rejected because …",
`:127-132`). Record at least: a CIA-side input provider/callback; a
bound drive object now (the `am_kbd_bind` shape); derive-at-read;
derive-per-tick — and why the chosen one wins.

**C-3 — Enumerate the amendment surface exactly.** ADR-0031's own Gate 2
history made this a house rule (its B-7: "The amendment surface,
complete"). ADR-0055 currently says "ADR-0031 … posture" and "ADR-0022 …
idle `$FF`" (`:4`). Name the passages for in-place annotation:
ADR-0031 Context `:68-71` ("No drive, no medium"); ADR-0031 D2's
"Absent-drive posture" sentence `:132-134` (stands, and say that it
stands); ADR-0031 D9's CIABPRB deferral `:313-314` (**partially
discharged** — the select bits only; step/side/motor remain deferred);
ADR-0022 D1's wiring-data decision and the field comment at
`include/aminds/am_cia.h:177-186`; ADR-0022 D5's FLAG/INDEX deferral
(unchanged, named). Also fix the count: "`port_a_input`'s idle `$FF`
gains **one derived bit**" (`:4`) — four bits are derived (PA2–PA5),
even though only one of them is ever 0 today.

**C-4 — §7.5's required sections.** The ADR has problem, alternatives,
chosen solution and consequences, but **no "Future implications"**
section (ADR-0031 carries one; §7.5 lists it). Add it, and add the house
"Ground truth" line naming F-KS3, the Gate 0 hand investigation §4 and
the nodes actually used (including node0111 after B-1).

**C-5 — D5's five cases are not sufficient.** Add, at minimum:
(i) **the overlay-hazard case** — PA0/PA1/PA6/PA7 of `port_a_input` are
*unchanged* by the derivation. PA0 is OVL, and memory derives the
overlay from that pin (`am_memory.c:644-645`); a whole-byte write in
`dsk_sense_update` would silently take the ROM out from under the boot.
This is the highest-value test in the set and it is missing;
(ii) the **DDRB-after-PRB ordering** case (B-2);
(iii) the **RESET-instruction** path — `am_machine.c:453-455` →
`am_chipset_reset` → both CIAs re-init: the lines return to pull-ups
(and Kickstart's cold start executes RESET, so this path is live, not
theoretical);
(iv) whichever of B-2's PBON and B-3's population dispositions survives
gets a case or an explicit row;
(v) state that the twelve `machine_state_equal` memcmps already cover
`port_a_input` (the ADR-0031 Consequences precedent), so determinism
needs no new instrument.
Also give the structural clause its exact grep shape: the idiom in
`tests/check_blitter_structure.sh` (2)/(3) and
`tests/check_bus_discipline.sh` (4) is a counted writer-set sweep over
named translation units, and it is registered in `verify`
(`CMakeLists.txt:3058-3063`). "Written in `dsk_sense_update` and reset
only" is a fact about `src/machine/*.c`; `tests/machine/test_cia_core.c:152`
writes the field legitimately and must be outside the sweep's scope.

**C-6 — The end-to-end criterion needs to be pre-declared properly, and
it cannot live in `verify`.** "The readiness instrument, UNMODIFIED (no
forced bit), passes the probe" (`:83-85`) is a **real oracle** — but
only if three things are said. (a) It runs **outside** `verify`: the ROM
image never enters the tree (milestone rule 1) and `verify` must run on
a clean checkout, so this is a Gate 3/4 instrument run whose *log* is
the committed evidence. (b) Its observable must be named, not described:
the Gate 0 timeline already gives committable anchors — the trackdisk
probe at frames ~321–325 and strap's LoadView with `COP2LC = $B888` at
frame ~355 (`gate0_hand_investigation.md:19-20`). (c) **The gated form
is unmeasured.** Every Gate 0 experiment drove the lines unconditionally
— (a) TK0\* low, (b) RDY\* low, (c) all four low, all "identical to
baseline" (`gate0_hand_investigation.md:26`) — and none exercised
selection gating or a per-unit population. So the criterion is a genuine
go/no-go, and the ADR should pre-declare the path if it fails: back to
Gate 1/Gate 2 with the finding, never a silent switch to the ungated
form (the condition-trigger discipline; rule 14's spirit).

**C-7 — Gate 1 is not closed, and Gate 2 cannot substitute for it.**
`R0449_Kickstart_Cold_Start.md` still carries "## Scope (**to be fixed at
Gate 1**)" (`:36`) and "## Acceptance (**draft, to be pre-declared at
Gate 1**)" (`:66`), while the milestone state file defines this
release's Gate 1 as "the release document + the ADR". ADR-0055 fixes
scope item (3) only; items (1) the ROM loading path, (2) the runner and
(5) H-6's disposition are still drafts, and H-6 is in fact disposed of
in the Gate 0 record (F-KS6) without the release document following. §4.1
(architecture before implementation) and §11.1 (the authority order runs
through an *approved* Release Document) both want Gate 1 closed before
the ADR is ratified and Gate 3 opens. This is the one finding that
sends the release backward rather than merely amending the ADR.

**C-8 — Repair the Gate 0 record, not only the ADR.** Add node0111 and
node0112 to F-KS3 with dispositions (node0111 **used**: the motor-off
semantics and the `$0000 0000`/`$FFFF FFFF` table; node0112 **used** or
consulted: point 3's pull-up list covers pins 8–10/16–21 and *not* the
sense pins 1/11/14/15, which corroborates D2), correct the sweep pattern
to catch `RDY*`, and record the lesson in the terms the protocol already
uses: node0110 was dispositioned "index only" while carrying the pointer
("See below") to the node that governs the value the release decides.

### MINOR

- **m-1** Context: "With PA2 low the probe concludes 'no diskette' and
  the boot proceeds to **strap's hand screen**" (`:16-18`). This
  release's own Gate 0 says the hand is *not* drawn (blitter LINE defect
  → R0450); the measured outcome is strap's polling loop and a white
  frame. Also "the probe concludes 'no diskette'" is an inference about
  trackdisk's internals that the investigation did not decode — label it
  HYPOTHESIS (milestone rule 2) or state only what was observed.
- **m-2** Consequences: "the boot proceeds past the trackdisk probe on
  the model **exactly as on a diskette-less A500**" (`:105-106`). No
  hardware reference run exists; soften to the measured claim.
- **m-3** D2 attributes to node01AA that "every line is driven by 'a
  selected drive'" (`:52-53`). Three of the four entries say so
  literally; RDY-'s own wording is "the selected disk". The
  generalisation is sound but should be quoted precisely (§6.4 hygiene,
  and node0111 now supplies RDY-'s deselected behaviour directly).
- **m-4** D5 case (2) writes the expected pattern as "0111" (`:78`)
  without saying whether it reads PA2→PA5 or PA5→PA2. In a test
  specification, spell the bits.
- **m-5** C-DK1's row gives a trigger but its owner is left implicit
  ("which is the drive layer's cue", `:47-48`). The standing rule is
  owner **and** trigger, named.
- **m-6** One sentence is worth adding for §7.2: hardware's select-to-
  sense answer is not instantaneous (node01AA specifies 1.4 µs setup and
  hold for MTRXD\* around SELxB\*), while the model answers within the
  same ESYNC transfer. No model change is proposed — under ADR-0024 D4
  the write takes effect at the anchor and any later read is a separate
  E cycle, so guest-visible ordering is correct — but the ADR claims to
  give "the wiring's answer" and should say where it stops.
- **m-7** D5's end-to-end line reaches into R0450 ("and, with R0450, the
  hand"). Keep R0449's own binding criterion R0450-independent; the hand
  belongs to R0450's acceptance.

---

## 4. §7.3 priority order

- **Historical Fidelity (1).** PA2 = 0 and PA3 = 1 are transcription;
  PA5 = 1 is defensible and becomes *sourced* once node0111 is cited
  (B-1); PA4 = 1 is an honest, labelled convention (C-DK1) whose only
  known hazard — node018F's own "Software must not attempt to step
  outwards when this signal is active", inverted into "a program that
  steps outward for ever" — is named with a trigger. Where fidelity is
  actually violated is B-3: three drives that the reference machine does
  not have. Everything else in the release respects priority 1.
- **Architectural Correctness (2).** The seam is defensible but
  under-specified (C-1) and its event set is open (B-2). No layer is
  inverted, no boundary is crossed that ADR-0022 D1 did not already
  anticipate in writing.
- **Maintainability (3).** One function, one structural check, one
  convention row: the right size. C-3 and C-4 are what make it findable
  in two years.
- **Reproducibility (4).** No new state; the memcmps cover the field for
  free. The only reproducibility risk is B-2's staleness, which would
  make the state depend on write order rather than on machine state.
- **Performance (5).** A handful of instructions on the CIA-B write path
  (or one call per CIA-A PRA read under B-2 option (iii)) — below the
  noise of an ESYNC access that already costs 5–9 CCK. Not a factor.
- **Development Convenience (6).** Correctly not decisive anywhere;
  Alternative (A) (drive PA2 low unconditionally) was the convenient one
  and was rejected on the wiring — the right call, and the same
  reasoning applied one step further is what closes B-3.

## 5. Boundaries touched

- **§14.2 Layer Responsibility.** Touched. The derivation sits at the
  machine-model layer only; nothing reaches around a layer *provided*
  the call site is the memory write path already licensed for the OVL
  (C-1). Poking another module's struct field would be the bypass §14.2
  forbids in spirit.
- **§14.3 No Leakage.** Not touched. No platform detail enters; the
  values come from the AHRM.
- **§14.4 HAL boundaries.** Not touched by this ADR. (The release's ROM
  loading path is a HAL build question — F-KS5, Gate 1, C-7.)
- **§15.6 State Ownership.** Touched, and this is the sharpest boundary
  question. `port_a_input` is CIA state; ADR-0022 D1 defines it as
  *wiring* data whose level an external driver sets — so the owner of
  the *field* is the CIA and the owner of the *level* is the wiring.
  That is coherent only if the level is set through the CIA's own
  interface (C-1) and if it can never go stale (B-2).
- **§16.2 Component Isolation.** Preserved: the CIA remains
  independently testable (`test_cia_core` untouched), and the derivation
  is observable through the ordinary PRA read.
- **§16.3 No Hidden Coupling.** At risk exactly once: a chipset function
  silently mutating CIA-A's pins in response to a CIA-B register write
  is an implicit path unless it is one named entry with a named caller
  and a structural check. With C-1 and D5's structural clause it is
  explicit; without them it is precisely the "implicit communication
  path" §16.3 prohibits.
- **§16.4 Component Communication.** Touched by B-2: "event generation,
  event consumption, ordering rules" is the section that makes an
  incomplete event set an architectural defect rather than a bug.

## 6. Does this need an ADR? (§7.5)

**Yes — keep ADR-0055 as a separate ADR; do not fold it into ADR-0031.**
Three reasons, stated because "no new ADR" would have been the cheaper
answer: (i) the change straddles two ratified ADRs (0031's posture and
0022's port model) and an amendment inside one of them would hide half
of itself from the other's reader; (ii) it partially discharges a
*named* deferral of ADR-0031 D9, and a deferral's discharge is a
decision with its own alternatives; (iii) it establishes a reusable
mechanism — the first derived CIA input — that the drive layer, the
mouse and the fire buttons will all reach for, which is the §7.5 test
("understandable independently from the original author"). The ADR count
in the milestone state file should record it as such at freeze.

## 7. The six questions, answered

**A. Sourcing and labelling.** Checked against the cache, quote by
quote. node01AA's CHNG-, TK0-, WPRO- and the motor-on half of RDY- are
**verbatim and correct**; node018F's PA2 ("remains low until a disk is
inserted AND a step pulse is received") and PA5 ("only valid when the
motor is ON") are **verbatim and correct**; node0117/node014A carry the
port maps as cited. PA2 SOURCED, PA3 SOURCED (an empty drive has no
write-protected diskette to pull the line), PA4 CONVENTION and honestly
labelled. **One citation is misattributed — B-1**, and the labelling of
PA5 as SOURCED survives only after the citation is repaired to node0111,
which also changes what PA5 = 1 *means* (an ID stream reading "no drive
present").

**B. Gating, DDRB, timing, and the full event set.** The gating is the
right reading of "a selected drive will drive this signal low" — with
the SEL0-vs-SEL1–3 correction of B-3. The DDRB treatment is correct per
ADR-0022's port model and node0131 (an input bit is undriven and reads
its pull-up, so the drive sees a deselected line); `port_read` at
`src/machine/am_cia.c:238-241` is the implementation of exactly that
rule. Timing is fine: under ADR-0024 D4 a CIA write takes effect at the
anchor, so a PRB write followed by a PRA read in a later access sees the
new answer — the OVL derivation has run in that same position since
R0406 and is the existence proof. **"Derive at the PRB write" is not
sufficient — B-2** (DDRB writes; node0135's PBON override on PB6 =
SEL3\*, which moves with a timer underflow and no write at all).
**CIA-A DDRA changes need no derivation** — `port_read` composes latch
and input at read time, so an output bit already wins; the ADR is right
not to list DDRA as an event, and D5 case (5) is the right way to prove
it. Say so explicitly rather than by omission.

**C. Is the chipset the right seam?** Yes, with C-1 applied. The chipset
is the only module that owns both CIA instances, which makes it the
board-wiring level; ADR-0022 D1 pre-authorised exactly this use of
`port_a_input` in writing. The two live precedents differ in direction
and both are instructive: the **overlay** (ADR-0016/0022 D6) derives
*out of* a CIA pin into memory, and its clause lives at the write site
in `am_memory.c` — the call-site pattern to copy; the **keyboard**
(ADR-0034) drives *into* a CIA through a public entry from a separate
module bound at the HAL edge — the interface pattern to copy. A "drive
object" now is correctly rejected under §6.5 (D4/Alternative (C)), but
the ADR should say that release 2's drive layer is expected to take over
this same entry, so the hand-over is a substitution of caller rather
than a rewrite. Hidden coupling: contained if C-1 and the structural
clause land; not contained if the field is written directly from another
translation unit with only prose to say so.

**D. Contradiction with ADR-0031, and the hand-over.** No contradiction
with **CC-25** (word-granular feed), CC-26, CC-27 or D3's read engine:
this ADR touches no data path, and ADR-0031 D2's "no calls → read DMA
waits indefinitely" remains true and remains faithful for an empty
drive. The real collision is at the **posture** level (B-3) and at
**D9's deferral**, which this ADR partially discharges without naming
(C-3). The D4 hand-over is clean in shape — D1's constants are the
no-diskette subset of the drive layer's state — with one wrinkle worth
recording: when the drive layer arrives, a *present* drive must answer
the ID protocol with RDY\* **low** (node0111's inversion), so D1's
PA5 = 1 will be replaced, not extended. D4 already says "replaces", so
the wrinkle is a sentence, not a redesign.

**E. Tests and checks.** Implementable — the idioms exist
(`tests/check_blitter_structure.sh`, `tests/check_bus_discipline.sh`,
both wired into `verify` at `CMakeLists.txt:3055-3063`) and the machine
is drivable through ordinary timed writes. Not sufficient as listed:
see **C-5** (the PA0/OVL non-disturbance case above all) and **C-6**
(the end-to-end criterion is a real oracle, but an out-of-`verify` one,
and it is the only check that exercises the gating the ADR actually
chose).

**F. §6.5/§7.3/§7.5 and the evidence/decision separation.** The change
is minimal in the right way — no new state, no drive layer, no INDEX,
no step machinery — and the separation the milestone requires is
**kept**: the line semantics are decided from the AHRM, and Kickstart's
reaction appears as evidence from the Gate 0 record. Two lapses only,
both MINOR: m-1 (an undecoded ROM conclusion stated as fact, and a hand
screen this release cannot draw) and m-2 (an "exactly as on real
hardware" comparison with no reference run). A new ADR is the right
shape (§6 above).

## 8. Gate 3 model decision (rule 13/14, recorded here as this Gate's
own obligation)

**Gate 3 runs on Opus**, per rule 13's plain text for an escalated
release ("Gate 2 … and Gate 3 … run on Opus"). The Gate 0 record's
provisional line "Gates 3–4 main session"
(`docs/research_gate0.md:141-142`) must be corrected at Gate 1 or
justified in writing; a main session on Sonnet would be a rule-14
deviation, recordable but not silent. **No Fable escalation is
recommended:** the one question in this release that looked like a
primary-source question — what RDY\* means with the motor off — is
answered by a node already in the cache (node0111), and B-1's remedy is
a citation repair, not an investigation. If Gate 3 or Gate 4 surfaces a
genuinely subtle behavioural question (most plausibly: what Kickstart
1.3's trackdisk does with the ID answer once B-3 is decided), rule 13's
second bullet applies to that finding alone, with its reason recorded.

## 9. What a re-attempt must contain

1. B-1 repaired: node0111 cited, the "driver ignores" clause returned to
   RDY-'s motor-on meaning, and the ID-mode consequence stated (value or
   disclosed residual with owner and trigger).
2. B-2 closed: one of the three closures chosen and written as the
   complete event set — or a stated convention row for the excluded
   case.
3. B-3 decided: the drive population named (recommended: DF0 present and
   empty, SEL1–3\* pull-ups) and the posture sentence added, with
   ADR-0031's Context/D2 annotated in place.
4. C-1…C-8 applied. C-7 in particular is a Gate 1 action, not an ADR
   edit.
5. The minors folded in.

None of these changes PA2's value, the gating principle, or the
release's objective. The decision this ADR exists to make is sound; what
fails is its completeness and two of its citations — and this project
has been explicit, more than once, that those are not lesser defects.

---

**Gate 2 verdict: FAIL** — presented as a recommendation for Francesco's
approval, not as a completed gate-pass. Re-attempt after the three
blocking findings are applied; the conditions may be applied in the same
revision and re-checked in the same pass.
