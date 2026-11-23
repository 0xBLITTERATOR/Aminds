# Gate 0 Research Protocol — the two-family source discipline

**Standing:** non-normative guide, subordinate to the Manifest
(§11.1). It is the operational enforcement of §6.4 (No Fabricated
Knowledge) and §7.2 (No Magic) for Gate 0 research: it turns "was the
ground truth actually sourced?" into checks a Gate 2 reviewer can run
mechanically against the research record, instead of advice the
record can nod at. Commissioned by Francesco (2026-08-28, in writing)
after six defects across four releases fell into two recurring
families. Prospective from here: it does not reopen frozen releases.

**Why two families, stated up front:** the first four founding cases
are failures to CONSULT a source (it was never fetched, or never
read). The last two are failures to WEIGH sources that were all
consulted. A checklist tuned only for "did you search everywhere"
would have passed both SRC-1 and F-13's ADR-0027 recurrence
untouched — in both cases everything HAD been searched and read. The
two families are therefore separate sections with separate
checklists, and a research record must satisfy both.

---

## Family A — completeness: a source was never consulted

**The rule, once:** *No convenience boundary — chapter scope,
cached-but-unread status, a completeness claim about fetching, a
text layer's word count, presumed relevance — may substitute for a
search of the signal's or register's name across the full node
corpus, followed by an actual reading of what the search returns.*

**The three mechanisms observed so far** (the commissioning prompt
named two; the repository's own records show the four occurrences
split across three — recorded here as found, per the prompt's own
instruction to verify):

- **A1 — false fetch-completeness:** the record claims a subtree or
  appendix was "fetched complete" and it was not. R0404's Appendix F
  ("fetched complete this session" — five nodes unfetched, one of
  which, node0153, contradicted a decided convention); R0407's RKM
  ch. 26 (the falsely-complete subtree disproved CC-6's silence
  premise and forced I-4).
- **A2 — survey by text layer:** a source survey states what the
  PDF's text layer surrenders, not what its page count says the
  document contains. R0408: the UM's Appendix B was scanned images,
  invisible to text search; the survey missed it until Gate 2.
- **A3 — reading selection:** a node in cache counted as consulted
  without being read, including via a chapter-level relevance
  heuristic. R0409: six on-topic cached nodes unread (F-AG10…F-AG15);
  node018A's beam-register bit table lives in ch. 8 only because of
  the light pen, and "ch. 8 = disk/parallel, not relevant" swallowed
  it — a chapter-level exclusion eating a register-level source.

**The founding cases, cited (four — the count verified against the
records; the attempt-1 reviewer's own count said "third", skipping
R0408, and was corrected in R0409's release document):**

1. R0404 Appendix F — erratum recorded at R0405 (release document §3;
   `CUSTOM_CHIPSET_MILESTONE_STATE.md`, the R0404-erratum block).
2. R0407 RKM ch. 26 — R0407's release document and the state file's
   "four errata now recorded" block.
3. R0408 the scanned Appendix B — same block (the G4 decoder in
   R0408's docs/ is the repair's artifact).
4. R0409 the six unread nodes — ADR-0025's status block ("the
   completeness family's FOURTH occurrence");
   `releases/R0409_Agnus_Beam_And_Arbiter/docs/gate2_review_attempt1.md`
   F-1, verbatim.
5. **R0395/R0414 the unread figure (mechanism A2 at corpus scale,
   the FIFTH occurrence):** the AHRM cache was text-complete but
   not source-complete — nineteen nodes exist only as images, and
   Figure 6-9, the source of the fixed DMA slot grid, was never
   opened; R0395 anchored the grid's regions from axis-label
   proximity ("discharged by arithmetic" settled the COUNTS, never
   the anchors), and three releases were built on anchors off by
   two to four colour clocks before R0413's Gate 2 forced the
   figure to be fetched and read. Two corollary lessons: (a) a
   consistency guard between two spellings of one value (R0412's
   formula-vs-grid assertion) catches DRIFT and is BLIND to a
   common-mode error both spellings inherit from the same unread
   source; (b) a BLAST-RADIUS inventory is itself a completeness
   problem — sweep the repository for the affected values in every
   spelling and disposition every hit; "the releases known to have
   touched it" is this family's A3 mechanism wearing different
   clothes. Citations: ADR-0030; `releases/R0414_Grid_Anchor_Corrective/`
   (the calibrated reading and both sweeps in `docs/evidence/`).

**Operational checklist — the record must CONTAIN these, so Gate 2
can check them without trusting prose:**

- [ ] **A-i.** For every register/signal/mechanism the release
  decides on: the record shows a search of its name (and its
  documented aliases) across the ENTIRE node corpus — never filtered
  by chapter, section, or presumed relevance.
- [ ] **A-ii.** Every node that search returned is LISTED in the
  record with a one-line disposition: **used** (cited), **consulted
  and irrelevant** (with the one-line why), or **not read** — and a
  "not read" disposition on an on-topic node is a finding the record
  must resolve before Gate 2, not a status it may carry into it.
  A node in cache with no disposition recorded is NOT a consulted
  source, full stop.
- [ ] **A-iii.** Any completeness claim ("fetched complete",
  "swept to the leaves") is shown, not asserted: extract the link
  graph and diff it against the cache (the R0405 corrective).
- [ ] **A-iv.** A source survey states what the document's page
  count says it contains, not what its text layer surrenders; pages
  with no text layer are named as such and read as images or
  decoded (the R0408 corrective).
- [ ] **A-iv-bis (operational, installed after R0416's B-8):**
  corpus CONTENT sweeps run with `LC_ALL=C /bin/grep -a` — this
  environment's default `grep` (an ugrep wrapper) SILENTLY returns
  nothing for content matches inside the AHRM's ISO-8859 nodes
  (file-list sweeps are unaffected; the defect cost the project a
  legend it owned: node0060's own definition of "ER"). A silent
  tool failure is a Family-A miss wearing a working tool's clothes.
- [ ] **A-iv-ter (operational, installed after R0416's B-14):**
  before asserting a phrase is ABSENT from a hard-wrapped document,
  flatten newlines first —
  `tr '\n' ' ' < f | tr -s ' ' | LC_ALL=C /bin/grep -o -i -E '.{60}PHRASE.{60}'`.
  A line-based negative result over wrapped prose is not evidence
  of absence (the phrase "SEVEN signatures" survived three
  consecutive review greps by straddling a line break).
- [ ] **A-iv-quinquies (operational, installed after R0439's Gate 2
  attempt 2, C-1):** a sweep whose pattern is wrapped in a context
  window — `.{N}(PATTERN).{N}` — is a CONTEXT PRINTER, not a
  completeness sweep: a node whose only match lies within N characters
  of the flattened text's start or end does not match at all (R0439's
  phrase sweep lost six nodes that way, 55 against 61). Sweep with the
  bare pattern (`grep -q`) for the node LIST, then print context
  separately for the nodes found. A sweep's node count is evidence only
  when the matcher and the printer are different commands.
- [ ] **A-v.** The record never writes "the sources do not state X"
  without stating what they DO state adjacent to X (the R0407
  corrective).

---

## Family B — source weighting: every source was consulted, weighed wrong

**Explicitly a different failure mode from Family A, not a variant:**
in both founding cases the search was complete and every relevant
node had been read. The defect was in the weighing.

**The rule, once:** *A source's authority on the specific claim it is
cited for is assessed on its own terms — never by counting how many
other sources agree, and never by trusting an isolated sentence
without cross-checking it against convergent independent evidence.*

**The two mechanisms observed so far:**

- **B1 — false majority:** a numerical tally overrides the one
  source that specifically constrains the claim, with
  non-discriminating sources counted as votes. SRC-1 (R0410,
  ADR-0026): the "2-to-1" against node0089's "this will disable
  sprite 7" counted two abstentions ("one or more", "some sprites" —
  each equally compatible with either answer) as votes; retracted on
  record, node0089 promoted to the constraint the sprite release
  must satisfy.
- **B2 — trusted isolation:** a single outlier sentence taken as
  authoritative without testing it against the convergent body.
  F-13 (coined at R0395: node0048's parity labelling reverses
  ch. 6's) — whose dissent ADR-0027 revision 1 then followed AGAIN,
  putting the Copper on odd slots against F-13's already-ratified
  resolution; it lost at Gate 2 against the manual's own Figure 6-9
  and the project's own frozen grid data (every even CCK grid-free —
  our own `am_chipset.h` transcribes the figure's box "slots
  available for Blitter, Copper and 68000").

**The founding cases, cited:** SRC-1 —
`releases/R0410_Bitplane_DMA/docs/gate2_review_attempt2.md` (the
finding) and `research_bitplane_dma_ground_truth.md:152-173` (the
retraction as attempt 4 verified it). F-13's ADR-0027 recurrence —
`releases/R0411_Copper/docs/gate2_review_attempt1.md` (blocker F-2)
and ADR-0027's status block; F-13's origin is R0395's record.

**An admitted secondary evidence class (Francesco's ruling, 2026-09-10,
ratifying ADR-0036 Amendment A1 — "ratifico"; recorded here because this
protocol outlives every milestone):** *the universally observed behaviour
of original Commodore system software on the original machine it shipped
with* is admitted as a SECONDARY evidence source (Manifest §4.3.1's
"additional information sources … when their reliability is evaluated"),
on these terms, every time it is used:
- it is used only for what original hardware visibly shows (for the
  founding case: the Kickstart 1.3 hand screen's closed outline and
  contained fills) — never for a pixel position, a timing figure or any
  detail the observation cannot carry;
- only original-hardware observation counts — emulator captures are not
  admitted (circular);
- the input must be exact and verifiable (the software identified by its
  sha256, the relevant code decoded at stated offsets, never quoted as
  bytes);
- its reliability is evaluated in writing at each use (failure modes: a
  wrong decode; a different model defect producing the same symptom);
- it never overrides a primary-source statement; it decides only cases
  the primary sources leave undefined, and the decision it supports is a
  convention with a hardware trigger;
- Francesco's own recollection of original hardware, when he offers it,
  is an instance of this class (first use, 2026-09-10: the hand screen's
  disk label reads upside down on a real A500).
Founding case: ADR-0036 A1.5 (C-BL20/C-BL21), R0450.

**An admitted secondary source: emulator source code for chipset
behaviour (Francesco's ruling, 2026-09-11, ratifying ADR-0027 Amendment
A1: "Ratifico tutto"; "Ammetto winUaE e vaniva come riscontro
secondario").** The published source code of **WinUAE** and **vAmiga** is
admitted as a SECONDARY cross-check on custom-chip behaviour. It sits on
the same footing as Emu68 for the CPU. The terms apply every time it is
used:
- **Hypothesis grade only.** It decides nothing the primary sources
  state. It supports only a convention with a hardware trigger, where the
  primary sources are silent.
- **Never a code donor.** It is read, never copied into Aminds (WinUAE is
  GPL, vAmiga is MPL-2.0).
- **Cited at a pinned commit.** Not a branch, and not an annotated tag
  object. For example, WinUAE `5.0.0` is commit `975a167c`.
- **Reliability evaluated in writing.** The two implementations often
  share one rule, so their independence is not presumed. FS-UAE runs
  WinUAE's core and is not a further source. A disagreement between
  revisions is recorded as a dissent.
- **Not a change to the class above.** Emulator CAPTURES remain
  inadmissible as observations of original hardware (circular). This
  ruling admits reading an emulator's source as a statement of its
  authors' understanding, not its output as evidence about the machine.

Founding case: ADR-0027 A1.2 and A1.3 (CC-18′), R0458.

**Extended to disk formats (Francesco's ruling, 2026-09-13, ratifying
ADR-0060 S6: "solo per S6 estendere l'ammissione di WinUAE/vAmiga ai
formati del disco").** The same WinUAE and vAmiga admission, on the same
terms, also covers **the Amiga disk's on-disk format**: the sector header
and data checksums, the MFM clock bit at block boundaries, and the ADF
container's order, and — Francesco, asked directly: "Gap e traccia dentro"
— the gap length and the track length in bit cells (R0462 G1, G2a, G3,
G4); and — asked again the same day, "Ammetti WinUAE/vAmiga" — the drive's rotation
speed (G2b), which no primary source consulted gives. Other drive
mechanics (step, settle, motor timing, sense lines) stay AHRM questions and
are not covered. Founding case: R0462.

Native USB Input's sources (the USB, HID and xHCI specifications, the PCIe implementations, the vendor documents) are graded by ADR-0088 (Francesco's rulings of 2026-11-21 and 2026-11-22).

**Third-party code in the image (Francesco's ruling, 2026-09-13,
ratifying ADR-0060 S2/S3; the full reading of his ratification confirmed
when asked: "Tutto ADR-0060, S6 = (a)").** This is not a source class. It is recorded
here because it sits beside the "never a code donor" rule and must not be
confused with it. **FatFs R0.16 with patch 2** is admitted as the platform
filesystem library, on ADR-0060 S3's terms:
- it lives in `third_party/fatfs/`, as upstream files or files derived by
  the recorded procedure (CRLF normalised, patch 1 then patch 2), each
  pinned by sha256 and checked, with `ffconf.h` the only project-owned file;
- its licence notice is retained where upstream carries it;
- it is HAL-only and single-context, and never included by `src/machine/`,
  each enforced by a repository check;
- every upgrade is its own release, and caller obligations bound
  CVE-2026-6686 and CVE-2026-6688.

This admits one library into the Raspberry Pi 4 kernel image. (The RP2040
keyboard firmware already links the Pico SDK and TinyUSB, unpinned and
never decided under these terms; that is a registered reconciliation.) It
sets **no precedent**: any other third-party
code needs its own decision, and emulator source remains never a code
donor.

**Operational checklist:**

- [ ] **B-i.** Any claim resting on a SINGLE source states what
  independent evidence was checked against it before it was treated
  as settled — the project's own derived/frozen data, a second
  primary-source passage, or a worked example inside the source
  itself. "The manual says so" alone settles nothing an outlier
  could unsettle.
- [ ] **B-ii.** Where sources disagree, the resolution names WHY the
  winning source is more authoritative on that specific point
  (a figure over a gloss; an executable listing over a comment; the
  register summary over a narrative sentence) — never merely that
  more sources said so.
- [ ] **B-iii.** A count is not a resolution: "N of M agree" without
  stating what the dissenting minority actually says, and whether
  the N discriminate at all, is an UNRESOLVED claim. A source
  compatible with both answers is an abstention, and abstentions
  are not votes (SRC-1's exact defect).
- [ ] **B-iv.** A recorded outlier stays recorded: once a conflict
  is resolved on the record (as F-13 was at R0395), a later release
  that wants to follow the loser must reopen the resolution
  explicitly, with new evidence — never silently inherit half of
  the outlier's sentence.

---

## Relationship to the Manifest, and how Gate 2 uses this

Both families are §6.4 violations in different dress: Family A
fabricates by OMISSION (deciding as if the unconsulted source did
not exist), Family B by MISWEIGHING (deciding as if authority were
arithmetic). §7.2 is why the checklists demand the record SHOW its
search, dispositions, and resolutions rather than assert them: a
reviewer at Gate 2 checks A-i…A-v and B-i…B-iv against artifacts in
the record — the search shown, the disposition list, the link-graph
diff, the named authority of each winning source. A research record
that satisfies this guide can still be wrong; it can no longer be
wrong INVISIBLY.

The guide is deliberately not merged into
`CONCURRENT_RELEASE_PROTOCOL.md` (release ordering and model policy)
and not housed in a milestone state file (which becomes closed
history when its milestone ends): this discipline outlives every
milestone that does hardware research from here on, including
Historical Boot and Historical Validation.

### A-iv-quater — follow the links; a text sweep cannot reach a figure

**Installed 2026-08-29, after R0418's Gate 2 attempt 3.** Figure
nodes in the AHRM cache contain nothing but a filename
(`Hard_Pics/8-3.pic` is a whole node). **No text pattern can ever
return one**, however complete the pattern is — they are reachable
only by following the links out of nodes already in the union.

R0418 paid for this three times over. Three consecutive Gate 0
passes claimed figure completeness ("the two figures"), while the
chapter's port sections carry four; the one never opened was
**Figure 8-3, "Joystick to Counter Connections"** — the gate-level
schematic of the exact quadrature decode that two Gate 2 rounds had
just failed on. It was linked from a node the record had marked
USED. When it was finally decoded it *confirmed* the model, but that
is luck, not method: the same blind spot had already let R0395's
unread Figure 6-9 stand for nineteen releases (Family A's fifth
founding case).

The rule: for every node dispositioned USED, extract its outbound
links, and disposition every figure node among them by **opening the
image**, not by inferring its content from the prose that links it.
State the figure count and list them. "The figures" is not a
disposition; a named list with per-figure content is.

The corollary for completeness claims generally: a sweep is complete
with respect to a *reachability relation*, not just a pattern. When
a source family is unreachable by the tool in use — images, tables
rendered as pictures, anything whose text layer is empty — say so
explicitly and name the second mechanism that reaches it.
