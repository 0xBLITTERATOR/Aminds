# ADR-0059 Amendment A1 — Gate 2 attempt 1, the review as returned

Blind review by the `gate-architecture-review` subagent, **Opus 5**, against
commit **`279da864`**, clean tree, on **revision 1**. The Machine Timing
design-phase override is closed, so the Gate Model Policy's ordinary rules are
in force and **no model substitution occurred or needs recording** under rule
14. **No file was edited.**

Reproduced as returned. The session's verification and the repairs are in
`gate2_attempt1_disposition.md`.

---

## 0. What I could and could not verify myself

**I verified not one A2 or PL citation.** I confirmed A1's disclosure is
literally true on this host: `pdftotext`, `mutool`, `pdfgrep`, `pdftoppm` are
absent, and `pypdf` and `fitz` do not import. The three SDA PDFs exist in
`docs/references/` and are git-ignored. Every SD-Association-sourced claim below
is taken on the Gate 0 record's word, exactly as A1 declares, and **this PASS
does not certify them.**

**The disclosure is adequate under §6.4**, and I say that as a conclusion, not a
courtesy. §6.4 forbids *inventing*; it does not forbid carrying a reading
forward. A1.3 does three things that make the carry auditable: it tags every
citation E-1…E-10 back to the record that read it, it states the tooling gap as
a gap rather than as completeness, and it refuses to paraphrase A2 §3.10.1 steps
(10)–(15) precisely because writing their substance from memory would be
fabrication. That last refusal is the strongest evidence the discipline is real
— an author willing to fabricate would have paraphrased six steps rather than
register them as owed.

Everything else, I checked. All twelve line-number citations into the frozen
R0463 specification resolve and carry the quoted text; every code citation I
tested resolves (`am_storage_rpi4.c:216-217`, `:220`, `:353-364`, `:386`,
`:464-476`, `:898`; `am_sd_rpi4.c:253-254`, `:257-258`; `am_sd_rpi4.h:82`,
`:204`; `ff.c:1147`, `:4049-4053`, `:4164-4167`; `am_drive.c:418-433`;
`test_sd_rpi4.c:1455`, `:1463-1465`, `:1468-1469`; `test_storage_rpi4.c:875`;
`make_storage_images.sh:90/103/119/138`). The spelling-check arithmetic is
exact: 19 fragments → 20, 25 driver codes → 26, both verified against
`tools/check_r0463_line_spelling.sh:125` and `:179`. The board arithmetic
reconciles to within rounding: 1,760 × 3,285 µs = 5,781,600 against
`stop=5781233us`; 1,760 × 461 µs = 811,360 against `stop=811242us`;
5.781 / 5 = +15.6 %; 5,000,000 / 1,760 = 2,841 µs.

---

## 1. What is genuinely new

Gate 0 found new architecture and I am not re-litigating it, but the review has
to name the surface precisely, because A1 itself does not:

**The genuinely new thing is a write-behind boundary inside the HAL storage
seam.** Until A1, `disk_write` was synchronous to the card: when the call
returned, the sectors were on the medium, and the seam owned nothing that had
not arrived. A1 gives the seam a **pending run** — a first LBA, a block count,
and a **borrowed pointer into the medium's 901,120 bytes** — held across call
boundaries and discharged at one of five points. That is new state with a new
lifetime rule, and it decouples "the call returned" from "the card has it". No
prior release in this repository has put a buffer, even a zero-copy one, below a
filesystem seam.

A second, weaker new thing follows from it: **an invariant inverts**.
`disk_ioctl(CTRL_SYNC)` stops being a documented no-op asserting *"Nothing is
buffered below this seam"* (`src/hal/rpi4/am_storage_rpi4.c:386`) and becomes the
mechanism that makes the assertion true. A structural guarantee becomes a
procedural one.

Everything else in A1 is a command-encoding change: CMD25 with a counted Block
Count, an explicit CMD12, a DAT-line reset, a state check, and a doubled timeout
on three waits. Those are new *values* in an existing transaction shape, not new
architecture. I verified the four "no" claims independently: no new machine
state, no `src/machine/` edit, no third-party code, and no new HAL interface
boundary — `failed_lba` is a nullable callback added to an already-injected
structure (`src/hal/rpi4/am_storage_rpi4.h:102-106`).

So Gate 0's escalation was right, for one narrow reason, and the rest of the
release is ordinary. A1's own claim that the amendment is "narrow by
construction" is true of the *decision text* and slightly understates the *seam*.

---

## 2. Against the Priority Order (§7.3)

**Historical Fidelity** is engaged and correctly directed. C-SW1 already ratifies
that machine time stops; what remains fidelity-relevant is the stop's *duration*,
and D7.6's bound is the instrument that reads it. A 5.78 s held frame is a real
deficit against Francesco's 2026-09-04 ruling. A1 attacks the cost where the
measurement says it lives — 95 % in the card's per-block program cycle — and not
where it would be easier to attack. Alternative E (raise the bound to 6 s) is
rejected on exactly the right grounds: Francesco's numeric-trigger rule admits a
one-off exception for an *occasional* deficit, and this one is structural, so
raising it would be moving the target.

**Architectural Correctness** is where the design earns its verdict. A1 had a
genuine fork — put the coalescing above the seam (A-direct, simpler state) or
below it. Above the seam, D5's *"one `f_write` of 901,120 bytes"* and D4's call
list would both have needed amending, and ratification item 2 would have moved.
Below the seam, both stay literally true and the deferral is invisible to FatFs —
which is not a trick, because FatFs's own `sync_fs` already defines the flush
point for exactly this shape (`third_party/fatfs/ff.c:1147`). A1 chose below,
said why, and kept guard 2's per-sector check on *arrival* so that the
whitelist's protection does not depend on the deferral at all.

**Maintainability**: ~60 lines, one struct, five enumerable flush points. The one
debt incurred — a comment that becomes false — A1 requires to be rewritten citing
its section rather than quietly deleted.

**Reproducibility**: `runs=` is the right instrument, and the fourth host image
with `csize > 1` closes a hole I verified is real (all three existing images are
built `spc = 1`).

**Performance** sits where §7.3 puts it, and this is the clearest evidence the
priority order was applied rather than quoted: the alternative that would have
delivered ~99 % of the win (B) is rejected on *correctness*, and ACMD23 on
*crash-window* grounds, both ahead of the performance argument for them.

**Development Convenience** decides nothing here.

---

## 3. Boundaries touched, and how

| boundary | touched? | finding |
|---|---|---|
| **§14.2 Layer Responsibility** | yes, held | The deferral lives wholly inside the HAL storage unit. |
| **§14.3 No Leakage** | not touched, and *protected* | `src/machine/` is untouched. Alternative B would have needed either a machine-side dirty map (ADR-0061 D1's own text — core architecture) or an 880 KiB HAL shadow. Rejecting B keeps a platform performance need out of the machine model — an argument stronger than the two A1 makes, and not made. |
| **§14.4 HAL boundaries** | yes, unchanged in shape | The one interface addition is nullable. |
| **§15.6 State Ownership** | **yes — and A1 under-declares it** | D9 enumerates the storage unit's static state and states *"It owns **no image bytes**"*. The pending run holds a **borrowed pointer into the medium** across a call boundary. Strictly, "owns no image bytes" still holds. But D9's enumeration is now incomplete. See C-4. |
| **§16.2 Component Isolation** | yes, improved | Coalescing is asserted against a block device that records every `(lba, count)`. |
| **§16.3 No Hidden Coupling** | yes, and this is the right answer | A deferral *is* an implicit path between `disk_write` and a later `f_sync`. A1 converts it into an explicit one: five flush points **and no others**, the failing phase named, the LBA of the block that actually failed, and the inversion declared rather than edited quietly. |

---

## 4. The eight attack points

**1. Is the narrowing honest?** In substance yes, in form no — `grep -c
CONV-SD5` now returns **12**, not 0, because A1 itself introduced them. All
eighteen combined hits are at line 689 or later, so **no decision of the ratified
body names either convention**, which is the claim that matters. See C-1.

**2. Is §24.2 correctly invoked?** Yes, and it is the part of A1 I would change
least. The honest scope note — that §24.2 is titled *Backward Compatibility of
Machine Behavior* and this is HAL behaviour, declared under its discipline anyway
— is exactly the right call.

**3. H-1.** Honestly bounded in the ways that matter, over-claimed in one:
*"There is no intermediate result"* is not supported by the mechanism A1 itself
cites — PL p. 77 [51] describes **finite** write buffers, which predicts a
continuum. See C-5.

**4. The seam's deferral — I hunted for a broken invariant and did not find
one.** Guard 2's arrival check is untouched and runs before any deferral. A
refusal path discards the pending run, writing strictly *less* than R0463 did.
The success-path disarm at `:912` precedes the guard-5 check at `:913-918`, so a
flush failure still suppresses the completion line through the existing branch.
The medium's bytes cannot move during the stop, so the borrowed pointer is sound.
The one genuinely new coupling is C-4.

**5. The three disclosed gaps.** Two are correctly classed. **The first I would
not defer to Gate 3 as written**: the pre-CMD12 *Command Inhibit (DAT)* wait
stays at 500 ms and now contains the last block's program busy. See C-3.

**6. Alternative B's rejection.** CONV-SD2 as ratified says only *"The driver
uses no card-detect."* The identical-layout clause lives in D5 guard 1. The
attribution is loose, the substance correct. See M-5.

**7. Is the acceptance sufficient?** Yes, on both halves. §6.3 names what is
deliberately *not* tested and why, including the honest refusal to write a host
"performance" assertion that would only measure the fake.

**8. New defects in A1 itself:** C-1 through C-7 and M-1 through M-5.

---

## 5. Does this need a new ADR (§7.5)? No — and here is why that is a conclusion

No new component, no new boundary *between* components, no new machine state; it
modifies a surface ADR-0059 D5/D8/D9 already own. Splitting it into ADR-0062
would make D5's guards readable only by cross-reference. §7.5's five required
elements are all present inside A1. **This release adds no ADR and amends one.**

---

## 6. Findings

### Blockers

**None.** I state that plainly rather than manufacture one. Nothing in A1 asserts
a hardware behaviour the record does not carry, nothing contradicts the frozen
text in a way that changes an outcome, and nothing I traced through the seam
breaks an invariant R0463's host suite proved.

### Conditions

**C-1 — the `grep -c` claim is false in the file that carries it.** `:743-746`
instructs the reader to run a check that now returns **12** and **7**. The
narrowing argument rests on this one sentence, so a reader who runs it has cause
to distrust everything built on it. *Repair:* state the substance, and sweep the
same claim wherever it is spelled — `sd_write_speed.md:678-679`,
`research_gate0.md:304-306`, `R0466_SD_Write_Speed.md:43-47`, and the R0466 row
of `PLATFORM_INPUT_MILESTONE_STATE.md`.

**C-2 — §4.1 step 6's command enumeration is relied on but not superseded.** The
frozen response check is a **closed list** (`sd_storage_path.md:521`), and its
DAT-line-reset clause names only CMD17 and CMD24 (`:529-531`). R0466's spec
routes CMD25 and CMD12 through it and calls it "unchanged" — but §1's
supersession table names steps 5 and 7 and **not step 6**, and closes with *"and
nothing else"*. Under §11.1 the frozen enumeration still governs and contradicts
the new error path. *Repair:* add `§4.1 step 6, :521-548` to the table.

**C-3 — ratification item 2 may be known-incomplete.** `:824-830` keeps *Command
Inhibit (DAT)* at 500 ms while the register row at `:1169` records that whether
an Abort command waits it is undecided. *Repair:* make item 2 conditional.

**C-4 — the medium extent is not available where I-seam needs it, and D9's state
list is not updated.** `g.med_lo`/`g.med_hi` are set only in the load path
(`:668-669`), cleared at every load start (`:647-648`), and used only under
`g.mode == SEAM_LOAD` (`:324`). `am_storage_writeback` never re-derives them
(`:754-795`). Left as written, the arrival rule would classify every data write
as a window write and the release would deliver `runs=1761` — legible, not
dangerous, but **nothing**. *Repair, two clauses:* (a) re-derive the extent
before arming; (b) record that D9's owned-state list gains the pending run.

**C-5 — soften H-1's binary framing.** *Repair:* keep "does not fail
gracefully", drop "no intermediate result".

**C-6 — the board's `runs=` criterion can fail on correct behaviour.** `:1108`
states it as *"reads **2**"* while A1.5's own note records that a fragmented copy
correctly reads *f* + 1. Given that board sittings are the project's scarcest
resource, repair it before the sitting.

**C-7 — Gate 0's per-node dispositions are not *in* the record.** A-ii requires
every node a sweep returns to be listed with a one-line disposition.
`research_gate0.md:71-73` says the lists are *"held with the record"* — and
`:5-6` says the extracts *"lived only in the session scratchpad"*. They are gone.
The licence constraint explains why the *text* cannot be committed; it does not
explain why a list of page numbers with one-line dispositions could not be.
Family B's checklist, by contrast, is well satisfied — one cross-check is
recorded as **unresolved rather than asserted** (`:215`), which is the discipline
working.

### Minors

- **M-1.** CONV-SD5′ adds **CMD11** to "CONV-SD5's surviving clauses"; the frozen
  CONV-SD5 names only ACMD6 and CMD6. CMD11 belongs to item 9's signalling
  decision (ADR-0059 D2 / CONV-SD3).
- **M-2.** The supersession row cites `:1241-1243`, which includes CONV-SD7's row.
  Only `:1241-1242` are superseded.
- **M-3.** `:882` cites "ADR-0060 S3.4" for a rule that is ADR-0059 D8/D9's.
- **M-4.** 0.288 s in the release document against 0.290 s in A1; and "a 15 %
  reduction" is 15.7 % on A1's own figures.
- **M-5.** *"whole-image write-back is what makes that harmless"* is A1's own
  inference, not ratified text; mark it as such.

---

## 7. Does anything send the release backward?

**Not to Gate 0, and not on scope.** To Gate 1 narrowly and without reopening a
decision: C-2, C-4, C-6 and C-3's wording are repairs to
`releases/R0466_SD_Write_Speed/specs/sd_write_speed.md`; C-7 is an appendix to
the Gate 0 record. None changes what Francesco is being asked to ratify; they
make the ratification mean what it says.

---

## 8. Gate 2 verdict

**PASS WITH CONDITIONS** — seven conditions, five minors, **no blockers**.

A recommendation for Francesco's approval, not a gate-pass. I have no authority
to move the release past Gate 2 (Manifest, *Human and AI Collaboration*; Roadmap
§3).

**Recommended sequence:** apply C-1…C-7 and the minors as **A1 revision 2**
together with the Gate 1 spec repairs, then take it to Francesco. I do not think
a further blind attempt is warranted — every condition is textual or spec-level,
none reopens a decision, a hypothesis, or an alternative, and the design itself
is sound.

**What Francesco is actually being asked to accept**, stated once, since that is
what ratification is for: a release that returns either the whole gain or none of
it, decided by one board sitting; a seam that defers, so one class of device
failure surfaces one phase later than today; and a doubled per-block timeout on a
run that carries no aggregate bound. The write's correctness — proven on real
hardware and by an independent tool — is preserved in every branch, and if H-1 is
refuted the recorded position is no worse than today's, with ACMD23 and then
alternative B already named.
