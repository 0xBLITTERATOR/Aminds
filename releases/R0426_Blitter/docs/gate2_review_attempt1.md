# Gate 2 — Architecture Review (attempt 1) — R0426 / ADR-0036

**Reviewer:** Opus 5 (`gate-architecture-review`), blind/independent —
no sight of the drafting session, every in-repo fact and every AHRM
quote re-derived here.
**Model in force:** Opus, effort Max (ordinary frontmatter default; the
Machine Timing Fable pin is closed — `.claude/settings.json` carries a
`permissions` block only, no model key). No fallback observed.
**Date:** 2026-09-02.
**Verdict: FAIL with bounded remediation** — the architectural thesis is
sound and must be preserved intact; nine blockers, all concrete, none
requiring a redesign of the slot model or the datapath.

Gate 0's escalation finding is not re-litigated: the blitter is
genuinely new architecture (first participant that can take an ODD slot,
first with a yield decision about the CPU, second storage writer, live
BBUSY/BZERO/BFD). That much is confirmed by reading the code.

---

## Endorsed (preserve through remediation)

These are right, and several are better founded than the ADR claims.

- **The slot model (D6).** The three-part open-slot test — not REFRESH,
  no fixed channel took this CCK, no `bpl_claimed`/`cop_claimed` — is
  correct against F-BL10/F-BL11 and correct against the code. I verified
  the priority arithmetic falls out structurally rather than by
  inspection: `dsk_tick`, `aud_tick`, `spr_tick`, `bpl_tick` and
  `cop_tick` all run before a `blt_tick` placed last, so the blitter can
  deny only the 68000 — exactly node012B's order — and nothing else in
  the tick can observe it. Figure 6-9's legend is verbatim as quoted
  (I re-read `fig6_9_full.png`): *"Slots available for Blitter, Copper
  and 68000 ✳"*, *"✳ These operations only take slots if the associated
  operation is being performed"*.
- **The C-BL1 reversal (D5).** Reversing the Gate 0 draft — every step,
  idle included, holds one obtained slot — is the correct call and the
  correct direction of the §7.3 priority order. Both supporting quotes
  verified verbatim: node002F *"disables /BLS pin, preventing micro from
  stealing any bus cycles while blitter DMA is running"*; node012B *"the
  blitter will keep the bus for every available Chip memory cycle. This
  could potentially be every cycle"*. Amending the record in place with
  the audit trail kept is the right handling.
- **The fill mechanism (D3 step 6).** I re-derived it bit by bit against
  node0122's four worked words and it reproduces all four EXACTLY:
  IFE/FCI=0 → `00111100 00011000`; EFE/FCI=0 → `00011100 00001000`;
  IFE/FCI=1 → `11100111 11111111`; EFE/FCI=1 → `11100011 11110111`. The
  FCI bit-2 adjudication over node0122's own "bit 3" prose is correct
  (node001A prints FCI 02, IFE 03, EFE 04).
- **The LINE stepper (D4 step 6).** It is textbook Bresenham at 2× scale
  and it matches the setup coefficients exactly: acc₀ = 4dy − 2dx =
  2(2dy − dx); SIGN=0 → minor step and acc += 4(dy−dx) = BLTAMOD;
  SIGN=1 → acc += 4dy = BLTBMOD. The tie rule (acc = 0 → minor step) is
  independently corroborated by simpleline.asm's `bpl lineover`, which
  leaves SIGNFLAG clear at zero — stronger than the ADR's own citation.
- **The START convention and the texture index.** simpleline.asm settles
  both: `ror.l #4,d0 / swap d0 / or.w #$BFA,d0` gives START = x1 & 15
  (the record's "modulo 16" resolution is right), and BLTADAT $8000 is
  written *after* BLTCON0 in both listings. rotatebits.asm's transposition
  works exactly under pixel k ↔ texture bit (BSH − k) mod 16 with
  BSH = 15, LF = $CA (D = A·B + ~A·C, so B matters only at the A bit).
  The B-replication residual is honestly named.
- **The template's shape.** N = 2 + [B∈U] + [C∈U ∧ D∈U] is node012A's
  rule read correctly (verified verbatim), and the D-slot rule (with any
  source, the D slot writes the previous word) is node0127's *"the first
  two sets of sources are fetched before the first destination is
  written"* rendered correctly.
- **The `am_bus.c` bound.** The claim that Gate 3 touches the arbiter
  twice and no more holds: `cpu_slot_is_eligible` is three lines of
  scalar reads plus the parity macro, and the `steal_wait++` branch is a
  single site. ADR-0015's pull model is genuinely not disturbed.
- **`check_bus_discipline.sh` check (4).** Verified: it sweeps
  `src/machine/*.c` and `continue`s past `am_chipset.c` explicitly, so a
  second writer inside that TU leaves the check's *logic* untouched. The
  ADR's reading is exact.
- **CC-27.** node001C's *"This is a dummy address and cannot be read by
  the micro"* is verbatim and is a sentence DSKDATR's node does not
  have. Keeping BLTDDAT out of CC-27 is correct.
- **§6.4 sampling.** Every quote I sampled is verbatim and correctly
  attributed except the two in c2 below: node012B (four separate
  quotes), node002F, node012D, node011F, node0122, node0126, node0123,
  node0127 (Table 6-2 transcribed exactly), node012A, node001A, node0128,
  node0129, node001C, node0060, node005D, node005A, node0059, node0020,
  node011B, node0120, node012C, and the Figure 6-9 legend.

---

## Blockers

### B1 — The BLIT interrupt is latched but never presented

D8 sets `intreq |= AM_CHIPSET_INT_BLIT` inside `blt_tick` and asserts
this is *"R0407's pattern — the disk's DSKBLK and the UART's TBE do
exactly this"*. It is not, and the ADR's own D6 is why.

`am_chipset_tick` has exactly one in-tick derivation site
(`am_chipset.c:4886`): `if (changed) { derive_ipl(chipset); }`, fed by
`aud_tick`, `dsk_tick`, `ser_tick` (all of which take `&changed`), the
VERTB frame wrap and the two CIA edges. That block runs **before**
`bpl_tick`, `cop_tick` and `spr_tick`. D6 makes `blt_tick` run LAST, as
a stated constraint — i.e. strictly after the derive block. `derive_ipl`
is documented "EAGER, NEVER LAZY" (`am_chipset.c:176-179`) and
`am_chipset_ipl` returns the stored `chipset->ipl` (`am_chipset.c:691`).

Consequence: a blit that ends at CCK c latches bit 6 and the presented
level does not move. It moves only when something unrelated sets
`changed` — worst case the next frame's VERTB, ~20 ms later — or when a
program writes INTENA/INTREQ/DMACON (the second derivation point,
`am_chipset.c:1711`). D11's Gate 4 obligation 4 ("BLIT in INTREQ at the
end instant **and the level-3 IPL presented**") cannot pass, and D11's
Gate 3 bounds do not license the fix.

The ADR must decide the derivation point and record what it amends:
(a) `blt_tick` calls `derive_ipl` itself — a genuine THIRD in-tick point,
amending ADR-0023 D3's "exactly two derivation points" (the AUDxDAT and
`am_chipset_disk_input` precedents are *new callers of the second point*,
which this is not); (b) move the `if (changed)` block to the tail of
`am_chipset_tick` — behaviourally identical for the existing sources
(nothing between reads `chipset->ipl`) but it contradicts the "BEFORE
THE DERIVE BLOCK IS A CONSTRAINT" rationale ADR-0029 D7, ADR-0031 D7 and
ADR-0032 D6 each wrote into the code; (c) accept a defined delay and
prove it bounded. ADR-0023 D3 belongs in the Amends header either way.

### B2 — The load-time transform of immediate data is decided against two unquoted node011F passages

D3 step 0 / C-BL13 decide that a BLTADAT/BLTBDAT write stores a 32-bit
**rotation** of the written word. Two passages of node011F bear directly
on that and appear in neither the ADR nor the Gate 0 record:

1. The warning's own worked example: *"if the last person left BSHIFT to
   be "4", and I load BDATA with "1" and then change BSHIFT to "2", the
   resulting BDATA that is used is "1<<4", not "1<<2"."* `1<<4` = $0010.
   A right rotation by 4 of $0001 gives $1000; a zero-filled right shift
   gives $0000. The manual's own number matches neither.
2. Figure 6-4's *"alternative but more subtle way"*: A preloaded $FFFF,
   *"an A shift of five, a first word mask of all ones"*, offered as
   equivalent to the AFWM = $07FF form that passes pixels 5-15. That
   equivalence holds **only** under a zero-filled right shift at load
   ($FFFF >> 5 = $07FF). Under the ADR's rotation, ror($FFFF,5) = $FFFF
   and the manual's alternative would disturb pixels 0-4 — i.e. the ADR
   makes the manual's own worked alternative wrong.

The only evidence *for* the rotation is rotatebits.asm — a LINE-mode
listing, which constrains only the texture. And D4 already states the
texture as an **index** ("pixel k reads bit ((BSH − k) mod 16) of the
word the program wrote"), a formulation that needs no claim at all about
what a load does to AREA-mode immediate data. The ADR forces one rule on
both modes ("the same rule is then used for A for uniformity") and takes
an unsourced, twice-contradicted decision where none was required.

Remediate by quoting both passages, naming the Family-B winner, and
either adopting the per-mode reading (AREA immediate data as node011F's
two examples show; LINE texture as the index D4 already has) or keeping
the uniform rotation with the contradiction on the record and in
C-BL13's trigger. As drafted this is a §6.4 hole in a load-bearing
decision, and the Alternatives section omits the alternative the manual
itself supports.

### B3 — D11.1's rotatebits oracle contradicts D4's own START convention

D4 defines START as *"the x position within the word, 0 = bit 15"*, and
rotatebits.asm puts the caller's `d1` straight into START
(`ror.w #4,d1 / and.w #$f000,d1 / or.w #$bca,d1`). The A bit is therefore
$8000 >> START, i.e. **bit (15 − d1)** of each array word — not bit d1.
D11 obligation 1 asserts *"word k bit d1 = raster bit 15−k"*, which would
fail against a correct implementation (or be "fixed" by breaking it).
The listing's own comment calls d1 "the number of the bit to set", which
is the loose usage; simpleline.asm settles the convention, because
START = x1 & 15 must select pixel x1 and a bitplane word's pixel n is
bit 15−n. Correct D11.1 to bit (15 − d1), and state the START derivation
(it is derived from simpleline, not printed anywhere — node001A says only
"Starting point of line (0 thru 15 hex)").

### B4 — D5's Table 6-2 claim is an overclaim, and the flush justification is false

(a) *"Every one of Table 6-2's fifteen non-empty rows is generated by
this template (re-verified row by row while drafting)"* is wrong. I
generated all sixteen rows from the ADR's own template for a three-word
blit and compared them to node0127 as printed. Six match exactly (F, E,
A, 7, 5, 3). Three are the flush outliers the very next paragraph names
(9, B, D: printed one slot longer). **Six more are not named anywhere**
— C, 8, 6, 4, 2, 1 — where the table truncates the template's trailing
idles at the end of the last word (row 4 prints 7 slots where the
template gives 9; row 1 prints 5 where the template gives 6). Row 0 is
already recorded. So the paragraph contradicts itself one line later and
still understates the divergence by six rows.

This is not cosmetic: D5's own end instant is *"the last idle of a blit
with no pending destination"*, so the truncation is directly observable
in BBUSY's clear and the BLIT latch for six of sixteen USE codes, and
D11 obligation 2 asserts the sequence "CCK by CCK against the template
and the flush". Record the truncation as a named convention with a
trigger, exactly as row 0 and rows 9/B/D are.

(b) *"The immediate form is chosen because it is what the manual's own
formula `t = n × H × W / 7.16` prices — no extra slot"*. The formula
prices N·W·H slots; the immediate flush is one slot **more** than that.
Row F, the row the sentence also appeals to, prints 13 slots against the
formula's 12. The defensible reason is that the immediate form is the
*smallest* departure from the formula and is what rows F/7/5/3 draw; as
written the stated reason is false (§7.2).

(c) The Gate 0 record's F-BL8 slots-per-word list prints "C: 2" where
node012A's rule gives 3 (row C is A+B; B always adds two ticks). The ADR
endorses that reading ("F-BL8 did the same reading"). Correct the record.

### B5 — R0426 has no Release Definition Document

`releases/R0426_Blitter/R0426_Blitter.md` does not exist. The folder
contains `docs/research_gate0.md` and three empty directories. Manifest
§30.2 makes `RXXXX_ShortName.md` part of the mandatory structure and
§30.3 makes it "the entry point of each release" — objective, scope,
exclusions, constraints, expected behavior, completion criteria, and the
machine configuration baseline (§10.2) — and calls it "the engineering
contract of the release". Roadmap §13 says the same. Manifest §11.1 puts
the Active Release Document second in the authority order, immediately
under the Manifest: R0426 currently has no second authority, and the
Gate 2 invitation itself named a file that is not there. Every other
release in this milestone has one. This is a Gate 0 deliverable; it must
exist and state the exclusions (ECS, per-thief attribution, the deferred
oracles) before Gate 2 can be re-attempted.

### B6 — C-BL18's start instant is false on the Copper path

C-BL18 and D5 state one start instant: "the first step executes in the
first `blt_tick` after the BLTSIZE write's colour clock". That is right
for the CPU (the timed access asks the bus, the CCK is ticked, the grant
happens, and the store lands after that CCK's `blt_tick`). It is **wrong
for the Copper**: `cop_execute` dispatches the MOVE through
`am_chipset_custom_write_offset` inside `cop_tick`, which D6 places
before `blt_tick` in the *same* colour clock, so a Copper-started blit
takes its first step in the write's own CCK. The blitter registers are
inside the CDANG window and the ADR explicitly keeps them Copper-
reachable, so this path is live, not hypothetical. ADR-0026, ADR-0027
and ADR-0028 each state their own "a Copper MOVE at N is seen at ..."
contract in the ADR; this one must too, and C-BL18 must be split or
qualified.

### B7 — `dma_slot_taken` has no owner, and the setter's direction is mis-stated

(a) §15.6 requires one authoritative owner per state element and says
outright *"Shared state must not exist without explicit architectural
definition."* `dma_slot_taken` is written by three engines and read by a
fourth; D1 says only that it "is NOT a blitter scalar" and D6 names no
owner. The property that actually makes it safe is never stated: the
three producers' slot ranges are **disjoint** ($07-$0B disk, $0D-$13
audio, $15-$33 sprite — `am_chipset_slot_class`), so at most one writes
it in any colour clock and the three-writer scalar is single-writer per
CCK. Without that invariant on the record, a future engine that also
writes it (Denise's, or a re-anchored grid) is an undetectable §16.3
hidden coupling. Name the owner, state the invariant, and give Gate 4 a
structural check for the writer set alongside D11.7's `blt_claimed` one.

(b) The Alternatives section justifies `am_chipset_note_cpu_denied` as
being "in the direction the pull model already flows (bus asks chipset;
here the bus tells it one bit)". The pull model flows chipset → bus (the
bus reads recorded facts through const inline predicates). This setter
is the **first** bus → chipset write outside `am_chipset_tick` and it
inverts that direction. The decision is defensible — the chipset has no
view of a refused CPU access, and the ADR says so — but it must be
argued as an inversion of ADR-0015's arrow, against §14.2/§16.3, not as
a continuation of it.

### B8 — CC-24 is not carried, and the blitter is the first release that makes it observable

D6's rule 1 excludes `AM_SLOT_CLASS_REFRESH`, which today is exactly
three positions — `am_chipset.c:95-96` classifies $01/$03/$05 and its own
comment says "CC-24: the 4th at -1, unplaced". node0042 states *"There
are four refresh time slots"* and Figure 6-9 draws four cells. Until now
this cost nothing: every participant was confined to its own fixed class
or to the even class, and no even slot is a refresh slot. The blitter is
the first engine that can take any open odd slot, so the model now hands
a blit **one extra slot per scan line** that the hardware would not.
That is a §7.3-1 fidelity consequence of an inherited convention and it
must be named in the ADR with CC-24's owner and trigger, not left in the
Gate 0 record only. It also bounds what D11 obligation 2's timing
assertions can honestly claim.

### B9 — clearmem.asm, designated a Gate 4 oracle, carries a bug the corpus itself annotates

D11 obligation 1 runs clearmem.asm "as a program". The corpus node
(node02DE) carries a footnote on the `dorest` block: *"Roy Schneider says
(in March 2019): I found a bug in the Blitter based memory clear function
[...] This must be 'd1'. Otherwise you overwrite memory."* — the listing
writes `move.w d0,BLTSIZE(a1)` where `d1` holds the size. Neither the
Gate 0 record's node02DE disposition (which cites the listing as the
authority for chained blits and pointer continuation) nor D11.1 mentions
it. A Gate 4 test that assembles the listing as printed and asserts the
intended clear will fail, or will be made to pass by bending the model.
State which variant is run and what the bug does under this model — the
pointer-continuation property the oracle is actually for survives either
way, but it has to be said.

---

## Conditions (closable by an ADR/record edit, not blocking on their own)

- **c1 — C-BL7 mischaracterises node0059.** The ADR says node0059 "lists
  the bit but gives no SKIP semantics". node0059 names it *"The
  blitter-finished-disable bit"* and adds *"(See "Using the Copper with
  the Blitter" below.)"* — a pointer to node005D's definition. Either
  correct the justification, or reconsider: applying BFD to SKIP is both
  the reading the cross-reference supports and the model with fewer
  special cases.
- **c2 — two citation errors in D1.** *"the least significant bit is
  ignored"* is node011B (*"Because the blitter works only on words, the
  least significant bit of the address is ignored"*) and node012D (*"The
  least significant bit of all pointers and modulos is ignored"*), not
  node0020, which gives only the 18-bit width. The mask's real source is
  node011B's *"On machines with 512 KB of Chip memory, the most
  significant 13 bits are ignored"* — 32−13 = 19 bits, which is exactly
  `AM_CHIPSET_BPL_PT_MASK`; cite it, it is the strongest sentence the ADR
  has for the chip-RAM-only claim.
- **c3 — the masks on a DISABLED A channel are SOURCED, not
  conventional.** node011F's Figure 6-4 example preloads A with $FFFF,
  sets AFWM $07FF / ALWM $FFF0 and says *"We do not enable the A DMA
  channel, but only the B, C, and D channels, since we want to use the A
  channel as a simple row mask."* C-BL13's third half should move from
  convention to finding; the residual register is one item lighter.
- **c4 — the register count is wrong.** Consequences says "22 WRITE
  registers"; D2 lists 20 ($040-$058 = 13, $060-$066 = 4, $070-$074 = 3).
  $05A/$05C/$05E stay on the placeholder and $000 is unchanged.
- **c5 — the double-`btst` idiom is not a probe.** On Fat Agnus — the
  ratified A500 part, and the whole point of D2's BBUSY-at-write
  decision — BBUSY is already set at the *first* btst, so the idiom
  discriminates nothing. node0123 offers it precisely because "not all
  machines will use these newer chips". Keep it as a compatibility
  check; let the white-box read in the write's own CCK be the probe. This
  matters given R0418's three vacuous suites.
- **c6 — `steal_wait` attribution.** The field is ADR-0026's; the "any
  Agnus DMA claimant" definition is ADR-0027's widening (ADR-0027 Amends;
  `am_bus.c:298`). The Amends header credits ADR-0026 for both.
- **c7 — two missing macros.** D2/D5/D7 use BLTEN and BLTPRI by name;
  `am_chipset.h` has DMAEN/BPLEN/COPEN/SPREN/DSKEN/AUD0 and neither of
  these. Consequences lists "one INT bit" and should list the two DMACON
  bit macros Gate 3 adds. (The stored-mask claim itself checks out:
  `AM_CHIPSET_DMACON_MASK` = $07FF covers bits 6 and 10.)
- **c8 — the hot path is not costed.** The third predicate lands in
  `cpu_slot_is_eligible`, which that file calls "the hottest path in the
  machine" and for which `AM_SLOT_CPU_ELIGIBLE` was made a macro rather
  than a call. One sentence under §7.3-5, and the same for `blt_tick`
  running on every CCK.
- **c9 — D11's Gate 3 bounds are incomplete against D5's own text.** D5
  names two artifacts to reword (check (4)'s PASS message, the disk
  channel's "only call" comment at `am_chipset.c:4250`) that D11 does not
  list; and ADR-0027's retiring BFD note lives in `cop_execute`
  (`am_chipset.c:3066-3069`), not in `cop_tick`, which is the only
  function D11 exempts. Under §6.5 the bounds should be exhaustive.
- **c10 — C-BL13 does not cover the DESC dependence.** D3 step 0 makes
  the load-time rotation's *direction* depend on BLTCON1's DESC bit as of
  the write. No source says so, and a program that writes BLTCON1 after
  BLTxDAT gets a different value. Fold it into C-BL13's convention text
  and trigger.

---

## Observations (not conditions)

- **Liveness.** With BLTPRI = 1 the arbiter's denial loop has no bound:
  a 1024×64 four-channel blit holds the bus for ~262,000 CCK ≈ 15 frames,
  during which a CPU ARBITRATED access spins in
  `am_bus_cpu_cycle`'s `while (!cpu_slot_is_eligible(bus))`. That is
  historically faithful and the R0411 retirement of the bounded-denial
  guarantee already anticipated it, but the blitter enlarges it by three
  orders of magnitude and Sec 24.3's diagnostic-step-budget residual is
  now the only relief. Worth one line in Consequences.
- **The register window is ARBITRATED.** `$DFF000-$DFFFFF` is
  `AM_BUS_ACCESS_ARBITRATED` (`am_memory.c:123`), so a program polling
  DMACONR during a BLTPRI = 1 blit is itself starved until the blit ends.
  Faithful, and an amusing consequence worth naming.
- **The slow-RAM argument is correct.** $C00000-$C7FFFF is ARBITRATED
  (`am_memory.c:119`) but a $07FFFE-masked pointer cannot reach it, so
  the ratified configuration's "invisible to the custom chips" holds
  arithmetically. The ADR is right.
- **The accumulator survives the pointer mask.** `AM_CHIPSET_BPL_PT_MASK`
  clears bits 31-19 and bit 0; 4dy − 2dx is always even and its int16
  sign lives in bit 15, so D1's "masked after every write and every
  advance" does not corrupt D4's SIGN. Correct, but unstated — say it,
  because it looks wrong on first reading.
- **`blt_seq[5]` is one wider than the template needs** (max N = 4, and
  LINE is 4). Harmless; if it is for the flush, say so.
- **Keeping the blitter in `am_chipset.c` is load-bearing, not just
  economical.** Check (4) excludes that TU by name; a future split into
  `am_blitter.c` would break the guard. The §6.5 choice is right and the
  §16.2 cost (a ~6,000-line participant TU) is acceptable, but the
  coupling to the guard should be recorded so a later refactor does not
  discover it.
- **ECS exclusion is correct against Roadmap §12** and the additive
  posture ($05A/$05C/$05E left on the placeholder) is the right shape.
- **Gate 0 protocol compliance is otherwise good.** The sweep pattern is
  genuinely wide, all 101 nodes are dispositioned, all 22 chapter nodes
  read, both image nodes opened under A-iv-quater (Figure 6-9 verified
  here against R0414's decode), and the four Family-B conflicts are
  correctly adjudicated — I re-derived the "x1 modulo 16" one from
  simpleline's shifts and the FCI one from node001A. The failures are B2
  (a fifth and sixth conflict not seen), B4(c) (an arithmetic slip) and
  B9 (an oracle's annotated bug).

---

## Boundaries touched

- **§14.2 Layer Responsibility.** Touched and mostly respected: the bus
  keeps arbitration, the chipset keeps the engine. The one new edge is
  `am_chipset_note_cpu_denied` — see B7(b); the bus does not bypass the
  chipset to reach blitter internals, it reports one bit through the
  chipset's own inline interface, which is the right shape once argued
  as an inversion rather than a continuation.
- **§14.3 No Leakage.** Not touched. No platform detail enters; the
  blitter's memory path is `am_memory_storage_read16/write16`, the same
  overlay-blind, chip-only sextet ADR-0026 D4 and ADR-0031 D9 established.
- **§14.4 HAL boundaries.** Not touched. The blitter has no HAL surface;
  correctly, the ADR says nothing about one.
- **§15.6 State Ownership.** Touched, and the one place it is not yet
  satisfied is `dma_slot_taken` (B7a). Everything else has a single
  owner: the blitter scalars are the blitter's, `blt_cpu_denied` is
  chipset-owned and bus-written (a notification, not a second owner),
  `blt_busy`/`blt_zero` compose into DMACONR at read time without
  entering `AM_CHIPSET_DMACON_MASK`, and the pointers stay scalars so the
  eleven cross-instance memcmp determinism suites cover them for free.
- **§16.2 Component Isolation.** Touched. The blitter is independently
  observable (`blt_step_kind` is a good instrument and D11.2 uses it
  properly) and independently testable at the white-box level. The cost
  is the size of `am_chipset.c`; accepted, see Observations.
- **§16.3 No Hidden Coupling.** Touched in three places. Two are made
  explicit and correct: `blt_tick`'s last-position ordering constraint
  (with a structural Gate 4 check) and the Copper WAIT's read of
  `blt_busy` one CCK behind. The third — `dma_slot_taken`'s three
  writers — is currently implicit (B7a). B6's Copper-start asymmetry is
  a §16.4 ordering rule that exists in the code and not in the ADR.
- **§16.4 Component Communication.** Event generation/consumption for the
  BLIT interrupt is broken as specified (B1). Every other interaction is
  ordered explicitly.
- **§7.3 priority order.** Correctly applied where the ADR faced a
  conflict: C-BL1's reversal chooses fidelity over the simpler model, the
  LINE per-pixel write chooses fidelity over pipeline symmetry, and the
  fill's ascending-mode misbehaviour is reproduced rather than papered
  over. The two places fidelity is not first are B2 (a datapath rule
  chosen for uniformity against two source passages) and B8 (an inherited
  three-slot refresh class silently costing one slot per line).
- **§7.5 ADR requirement.** A new ADR is unambiguously required and
  ADR-0036 is the right vehicle: it carries problem, alternatives
  actually considered (nine of them, several genuinely weighed),
  solution, consequences and future implications. The five §7.5 elements
  are all present; the defects above are completeness and accuracy
  defects inside them, not a missing ADR.
- **§6.5 Smallest Correct Change.** Respected. No refactoring is smuggled
  in; the arbiter gains two lines; the three fixed engines gain one write
  each. The bounds are incomplete rather than too wide (c9).
- **§4.1 / §6.3.** Architecture precedes implementation, and the ADR
  correctly presents itself for Francesco's ratification.

---

## Verdict

**FAIL with bounded remediation.** Blockers **B1-B9** above, each
concrete and closable. Nothing here asks for a redesign: the slot model,
the arbiter predicate, the priority ordering, the fill mechanism, the
Bresenham stepper, the texture index, the pipeline template and the
C-BL1 reversal all survive intact and should be preserved verbatim
through the remediation. B1 is the only blocker that changes a decision
(the BLIT interrupt's derivation point, and the ADR-0023 D3 amendment it
entails); B2 may change one datapath rule; B5 is a missing mandatory
artifact that belongs to Gate 0; the rest are corrections to claims,
citations, oracles and residual bookkeeping.

Re-attempt Gate 2 on the corrected artifacts (ADR-0036, the Gate 0
record, and a Release Definition Document that exists) before this is
carried to Francesco.

**This is a recommendation, not a gate-pass.** Approval authority over
Gate 2 and over ADR-0036's ratification rests with Francesco alone
(Manifest, *Human and AI Collaboration*; §6.3; Roadmap §3).
