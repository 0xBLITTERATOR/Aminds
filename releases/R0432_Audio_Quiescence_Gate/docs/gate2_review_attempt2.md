# R0432 — Gate 2 Architecture Review, attempt 2 (targeted blind pass)

**Release:** R0432 — Audio quiescence gate (RTF-3, first release).
**Subject:** ADR-0041 as revised after attempt 1, and
`docs/research_gate0.md` as re-sourced. **Repository state:** `main` at
`71b410c`. **Date:** 2026-09-04. **Reviewer:** blind pass — this review
was formed against the Manifest, the Roadmap, ADR-0029, the engine
source at HEAD and the AHRM corpus, and `gate2_review_attempt1.md` was
opened only afterwards, to check the closures item by item.

**Model, read from the settings files (Manifest §7.2; Gate Model
Policy rule 14).** The project's `.claude/settings.json` carries a
`permissions` block and nothing else — no `model`, no `fallbackModel`,
no `effortLevel`. `~/.claude/settings.json` carries `"model": "opus"`
and no `effortLevel` key. The Machine Timing design-phase override does
**not** apply (that phase closed 2026-08-24; this release belongs to
Real-Time Fidelity Recovery), so this subagent runs on its ordinary
frontmatter default. **Configured model: Opus.** No fallback was
observed during this invocation. Attempt 1's O-1 stands unchanged and
is carried forward: neither settings file carries an `effortLevel` key,
so `CLAUDE.md`'s claim that the user file "already forces
`effortLevel: max` globally" remains untrue of the files as they stand.

**Scope of this pass, as attempt 1's verdict asked:** D1, D2 and D4
after the B-1 repair; the re-sourced F-AQ3 (B-2); and C-1..C-10 by
inspection. Attempt 1's boundary analysis, sweep reproduction and O-3
list are not re-derived.

---

## 1. The repaired predicate: every writer enumerated

The predicate is `aud_state[x] == IDLE && !aud_on(x) && aud_percnt[x]
== aud_per[x]`. I enumerated every writer of each of its four inputs at
HEAD and matched it to a D2 invalidation site or to the per-iteration
re-derivation. The enumeration **closes**.

| input | every writer at HEAD | covered by |
|---|---|---|
| `aud_state[x]` | `am_chipset_reset` `:573-576`; `aud_dat_write_event` `:4522`; `aud_arc` `:4641`, `:4651`, `:4668`, `:4675`, `:4711`, `:4756`, `:4790`, `:4848` | reset sets the mask to 0x0F directly; the AUDxDAT write-site clear; the post-`aud_arc` re-derivation |
| `dmacon` (DMAEN/AUDxEN) | `am_chipset_reset` `:330`; the shared SET/CLR store `:2109-2113` — **the only two** | reset; D2's DMACON tail clear |
| `aud_per[x]` | `am_chipset_reset` `:545-548`; **one** other site, `:1652` | reset; the AUDx write-site clear |
| `aud_percnt[x]` | `am_chipset_reset` `:565-568`; `aud_dat_write_event` `:4520`; `aud_arc` `:4640`, `:4644`, `:4702`, `:4719`, `:4755`, `:4770`, `:4841` | reset; the AUDxDAT write-site clear; the re-derivation |

Four checks the enumeration depends on, verified rather than assumed:

- **`aud_per` has exactly one non-reset writer** (`:1652`). Because
  `aud_deliver` composes a select and routes through
  `am_chipset_custom_write` (`:4415-4422`), the **attach delivery, the
  DMA arrival and the CPU/Copper write are all the same site**. D2's
  six-register rule therefore catches the attach delivery by
  construction, exactly as D2 bullet 4 claims. ADR-0029 D5's "one
  spelling, three writers" is load-bearing here, and this release is the
  first to lean on it.
- **`aud_arc` has exactly one call site** (`:4888`, inside `aud_tick`)
  and **eight `return` statements**. D2's chosen shape — one line in
  `aud_tick` after the call, `aud_arc` untouched — is the only one that
  does not disturb ADR-0029 D2's arc-by-arc transcription. C-3's shape
  is correct and §6.5-compliant.
- **A quiescent channel never delivers.** The 000 self-arc
  (`:4642-4645`) carries no `pbufld`, so no `aud_attach` call can
  originate from a channel the gate skips.
- **`aud_service`'s skip is exact.** Its early return
  (`:4568-4570`) precedes every side effect *including* the
  `dma_slot_taken` write at `:4593`, and `!aud_on` holds by definition
  of quiescent. D3's argument is correct as written.

### Witnesses (compiled against `src/machine/*.c` at `71b410c` and run)

| # | scenario | result |
|---|---|---|
| W1 | ch0 exits 011→000 at perfin, `per`=8 | exit clock: `percnt`=1, `per`=8, **not quiescent**; next clock: `percnt`=8, **quiescent** |
| W2 | ch0 exits 001→000 (AUD0EN cleared) | exit clock: `percnt`=8=`per`, **quiescent on the exit clock itself** |
| W3 | ch0 exits 101→000 | exit clock: `percnt`=8=`per`, **quiescent on the exit clock itself** |
| W4 | ch0 attach-PER delivery into quiescent ch1 | delivery clock: `per[1]` 5→170 **and** `percnt[1]`=170 — the receiving channel's self-arc consumes it in the **same** colour clock |
| W5 | AUD0PER written while quiescent | stale for one clock, reloaded at the next tick — both models |
| W6 | value-neutral writes (AUD0VOL; DMACON BPLEN-only) | the definition stays **true** while D2 clears the bit |
| W7 | AUDxDAT written with AUDxIP pending | `datpend` set, channel stays in 000, re-quiesces after one clock; INTREQ's clear re-arms nothing |

**W1 confirms B-1's repair is right and load-bearing.** **W2 and W3
falsify one sentence the repair added** — see Condition 3. **W4
confirms D2's dependency (iii)** and opens Condition 1. **W7 answers
the two questions the brief asked directly:** `aud_datpend` needs no
term in the predicate (it is computed but never read in `aud_arc`'s
IDLE case, `:4628-4645`), and INTREQ's later clear re-arms nothing —
`aud_dat_write_event` is reachable only from the AUDxDAT write case, so
the next write is indeed the only trigger, as the ADR says.

## 2. D4's argument: does it hold at every instant?

**Yes.** For a channel in 000 with DMA off the ungated colour clock
performs `aud_percnt := aud_per` and nothing else — no `changed`, no
bus cycle, no interrupt, no other field; and that assignment is a no-op
exactly when the predicate's third term holds. The two can differ only
(a) after a write to `aud_per` (which is one site, cleared) or (b) on a
clock a channel enters 000 by an action-less exit arc (re-derived after
that arc). Both are covered. The equivalence stands, and it stands at
every instant, not merely at boundaries.

Two things the gate does **not** need, both checked: `aud_datpend` (W7)
and ADKCON (`aud_ap`/`aud_av` are read at `:4707`, `:4744`, `:4838` and
inside `aud_attach` at `:4462`/`:4467` — never by a channel in 000, and
never by a channel the gate skips, since a quiescent channel never
delivers).

One pre-existing engine behaviour surfaced by W7 and worth recording,
though it is **identical in both models and therefore not this
release's**: a `datpend` left set by a write made while AUDxIP was
pending survives in 000 and drives 001→101 the moment DMA is later
enabled, with no word ever fetched (W7's last two lines). That is
ADR-0029's, not ADR-0041's. It does mean D5 obligation 6's *"the
channel stays quiescent until INTREQ is cleared AND the next write
arrives"* is incomplete: enabling DMA also moves it. See Condition 5.

## 3. Where D4's argument is right but D1's *invariant* is wrong

D2 calls its DMACON rule *"the cheap, **over-approximate** rule"* and
its six-register rule likewise clears bits that need no clearing. D1
nevertheless states the invariant as an **equality** — *"bit x ==
definition(x) holds at every colour-clock boundary after the chipset
tick"* — and D5 obligation 2 turns that equality into a required
acceptance assertion at every colour clock.

The equality is false, and it is false by design:

- **W6** shows a value-neutral write (AUD0VOL, or a DMACON write that
  touches only BPLEN) leaving the definition **true** for a channel
  whose bit D2 has just cleared.
- The window is not closed by the "after the chipset tick" qualifier,
  because **ADR-0029 D7 already norms the opposite** (`0029:160-166`):
  *"a Copper or CPU write to any audio register at CCK N lands AFTER
  `aud_tick`'s point in the tick"*. `aud_tick` is at `:7500` and
  `cop_tick` at `:7652`. A Copper MOVE to DMACON — the commonest idiom
  there is — therefore leaves the mask over-approximate **at the tick
  boundary the assertion is taken at**.

This does not touch the equivalence: over-approximation is the safe
direction, and it is the direction that makes the cheap rules correct.
What it breaks is the obligation Gate 3 would implement, which would
either fail or be silently weakened — the worse outcome. The invariant
must be stated in the two parts it actually has (Condition 2), and D5
obligation 10's claim that *"reset leaving the mask 0"* is caught by
the invariant check needs re-grounding, since the soundness direction
alone does not catch it.

## 4. The ordering ADR-0029 D7 calls free is not free — and R0432 is about to freeze it

D2 bullet 4 correctly identifies that the gate depends on `aud_tick`'s
**ascending** channel order. ADR-0041 then frames this as a narrowing
introduced by this release (`0041:129-131`, `:326-329`). **It is not.
The order was already not free, in the ungated model, and the
difference is guest-observable.**

`am_chipset.c:4862-4869` gives the reason D7 rests on: the attach
delivery writes channel x+1's period/volume latch, *"a back-up latch
neither channel's arcs read within the same colour clock, because both
are consumed at reload points of the receiving channel's own later
arcs."* That is false. The 000 self-arc **is** a reload point and it
**is** in the same colour clock (W4). So is the receiving channel's own
`percntrld` at 010→011.

Witnessed, by rebuilding the ungated engine with `aud_tick`'s loop
reversed and changing nothing else — two channels in direct mode with
ATPER0 set and **equal periods**, so that the modulator's delivery and
the carrier's own reload arc coincide:

```
        k  st0 pc0 per0  st1  pc1  per1
ASC     7   3   8    8    3   320  320     <- ch0 delivers, then ch1 reloads: 320
DESC    7   3   8    8    3     8  320     <- ch1 reloads first: 8, then ch0 delivers
ASC    15   0   1    8    3   312  320     <- ch1 still in the main loop
DESC   15   0   1    8    0     1  320     <- ch1 has already exited to 000
```

321 of 600 colour clocks differ and the two never re-converge: channel
1's exit from the main loop, and every interrupt and fetch that would
follow it in DMA mode, move by hundreds of colour clocks. Equal
attach periods are not a contrived case — they are how a modulator
drives its carrier.

R0432 neither causes this nor changes it (both models use the same
ascending loop), so it does not send the release backward. But R0432 is
the release that **depends** on the ordering and the release that is
about to **freeze a two-frame per-clock golden over an attach
scenario**, which would make an unrecorded choice permanent. Under
§16.3 and §7.2 the freedom claim must be corrected before that golden
is generated, and the ordering must be rowed as a convention with an
owner and a trigger — the shape this project already uses for CC-22,
SRC-5 and SRC-6. The AHRM does not settle the delivery/reload race
within one colour clock; the four state machines are concurrent in
hardware. Ascending is a model choice, and it must be labelled one.

The repair is inside R0432's already-declared bounds: D5 already lists
`src/machine/am_chipset.c` and "ADR-0029's annotation". No code change,
no new research, no scope expansion.

## 5. The golden as a specified artifact (C-10), and the R0396 re-label (C-5)

**C-10 — closed, with one correction.** D4 now specifies location,
record format, the fourteen ADR-0029 D1 fields in D1's order, the
trailing `adkcon`/`dmacon & 0x020F`/`intreq & 0x0780`/`dma_slot_taken`/
IPL, the driver, the generator and its check mode, the length bound and
the commit-order mechanism. Checked: the field list matches ADR-0029
D1's order (`am_chipset.h:1737-1783`) and is fourteen; `0x020F` is
DMAEN + AUDxEN and `0x0780` is INTREQ bits 7-10, both correct; two PAL
frames is 2 × 312 × 227 = **141,648** records, correct. It is a
specified artifact. The one correction is the pinned parent hash — see
Condition 6.

**C-5 — closed, and the re-label is right.** The bus trace has exactly
two record sites (`am_bus.c:516` on the CPU transfer, `:727` on the
instruction boundary); audio DMA emits nothing. Stronger still, the
audio slots are odd (`$0D + 2x`) and `am_chipset.h:2660` records that
*"an odd-slot wait is the grid, not a refusal, and is not reported"* —
so audio cannot even reach the CPU's `steal_wait` directly. The
obligation is genuinely a **non-interference** check and nothing more,
which is exactly what D4 now says. Re-labelling it was correct; leaving
it labelled as an audio-timing check would have been vacuous.

## 6. F-AQ3 (B-2) — string-matched against the corpus

Every fragment of the re-sourced finding is verbatim, matched
whitespace-normalised against `corpus_flat.txt` **and** against the
named node files:

| fragment | in corpus | in named node |
|---|---|---|
| node0013 — "This register is the audio channel x (x=0,1,2,3) DMA data buffer." | HIT | `node0013` |
| node0013 — "It contains 2 bytes of data … to the audio output pins." | HIT | `node0013` |
| node0013 — "(LSB = 3 MV) The DMA controller automatically transfers data to this register from RAM." | HIT | `node0013` |
| node0013 — "The processor can also write directly to this register." | HIT | `node0013` |
| node0013 — "words outputted=length" (the disposition row) | HIT | `node0013` |
| node00F2 — "In interrupt-driven operation, transfer to the main loop (states 010 and 011) occurs immediately after data is written by the processor." | HIT | `node00F2` |

The four fabricated phrases occur **zero** times in the corpus, and a
repository-wide sweep finds them in exactly two places: the disclosure
note at `research_gate0.md:110-111` and attempt 1's own review at
`:479-501`, which is the finding itself. **No live use survives.** The
node0013 disposition row (`:56`) is correct, carries both quotations,
and names the attempt-1 correction. **B-2 is closed.**

## 7. Closure table

| item | closed | evidence |
|---|---|---|
| **B-1** the predicate | **YES** | third term present in D1, D2's re-derivation, D4, D5-7 and D5-10; W1 shows it is load-bearing; the writer enumeration in §1 closes |
| **B-2** F-AQ3 | **YES** | §6 — six fragments verbatim, four fabricated phrases dead |
| **C-1** attach delivery + two orderings | **YES** (framing → C-1 below) | D2 bullet 4; both mutations in D5-10; W4 confirms it is real |
| **C-2** DMACON tail site | **YES** | D2 names the tail, the `reg ==` guard and R0417's precedent; verified at `:2109-2144` |
| **C-3** re-derivation shape | **YES** | one line after `aud_arc`; `aud_arc` has one call site and eight returns, both verified |
| **C-4** three `sizeof` sites + `fifty-seven` | **PARTIAL** | sizeof sites correct (`main.c:99`, `:114`, `mmu.h:22`); the term is in the sweep — but mislabelled and under-enumerated (Condition 4), and the predicted delta is falsified (Condition 4) |
| **C-5** R0396 re-label | **YES** | §5 — verified at the source |
| **C-6** F-AQ5(b)'s reason | **YES** | D2's "Not invalidated" bullet routes the consequence through the write path |
| **C-7** node01CE | **YES** | `research_gate0.md:64` — FALSE POSITIVE, same family as node0291 |
| **C-8** the C-CX3 comparison | **YES** | removed; disclosed at `research_gate0.md:180` |
| **C-9** live-register referent | **YES** | premises re-verified at HEAD (Roadmap v1.4 still has zero "RTF" hits; no RTF state file); `CUSTOM_CHIPSET_MILESTONE_STATE.md:630` §3d exists and is described correctly |
| **C-10** the golden | **YES** (bar the hash) | §5; arithmetic and masks re-derived |

Also verified factually: `test_audio_dma.c` contains exactly **230**
`CHECK(` calls, and its "fifty-seven fields" assertions enumerate the
fields **explicitly** (`:2003-2016`), so adding `aud_quiet` does not
turn any of the 230 red. The invariance constraint holds.

---

## 8. Findings

### Blockers

**None.** The predicate, the invalidation set, the tick and the
equivalence argument are correct and closed. B-1 and B-2 are closed.

### Conditions (to be applied to the ADR text **before** ratification)

- **C-1 — Re-frame the ordering, and row it.** ADR-0029 D7's *"their
  order among themselves is FREE — stated, not accidental"*
  (`0029:169-170`) and the reason given at `am_chipset.c:4862-4869` are
  **false**, witnessed in §4 with a guest-observable divergence.
  Replace ADR-0041's "narrowed by this release" (`:129-131`, `:326-329`)
  with the accurate statement: the ascending order was **already**
  load-bearing at R0413, because an attach delivery lands in the same
  colour clock as the receiving channel's own reload arc; R0432 adds a
  second dependency on the same ordering (the mask is read live per
  iteration). Correct the code comment at `:4862-4869` — it is in a
  file D5 already opens. Correct ADR-0041's *"Live-register rows at the
  freeze: none new (no convention)"* (`:340`): **a convention row is
  owed** — the ascending channel order, owner the milestone release
  flow, trigger hardware evidence about the intra-colour-clock
  delivery/reload race. **This must close before the goldens are
  generated**, since generating them freezes the choice.
- **C-2 — State the invariant in its two parts.** Replace D1's equality
  (`:79-80`) and D5 obligation 2 (`:250-251`) with: **soundness**, at
  every instant — *bit x set ⟹ definition(x) true* (this is what the
  equivalence needs, and it is what the acceptance suite can assert
  every colour clock); and **completeness**, at the end of any tick in
  which nothing wrote that channel's inputs after `aud_tick`'s point —
  *bit x == definition(x)*. Cite ADR-0029 D7's write-ordering contract
  (`0029:160-166`) as the reason the second is conditional, and D2's own
  "over-approximate" wording as the reason the first is the real
  invariant. Re-ground D5 obligation 10's *"reset leaving the mask 0 …
  caught by the invariant check"* (`:282-283`) on a direct post-reset
  check (`aud_quiet == 0x0F`), which soundness alone does not give.
- **C-3 — Correct the exit-arc claim the B-1 repair introduced.** D1's
  *"a channel becomes quiescent one clock after entering 000"*
  (`:75-76`) and D5 obligation 7's *"on the clock a channel leaves 011
  (or 001, 101) for 000 … the bit is 0 on the exit clock and 1 after the
  reload"* (`:265-270`) are true **only** of the 011→000 exit, and only
  when `aud_per != 1`. W2 and W3 show 001→000 and 101→000 leave
  `aud_percnt == aud_per` (no arc between the 000→001 load and the exit
  touches `aud_percnt`), so the channel is quiescent **on the exit clock
  itself**. Gate 3 writing that obligation literally would produce a
  failing assertion. State the three exits separately.
- **C-4 — Finish C-4.** (a) The predicted size delta is **falsified by
  measurement**: adding `uint8_t aud_quiet` after `aud_datpend[4]`
  leaves `sizeof(am_machine_t)` at **1,319,000** and
  `sizeof(am_chipset_t)` at **8,056**, on host gcc *and* on
  `aarch64-linux-gnu-gcc` — the byte lands in existing padding. So
  Consequences' *"`sizeof(am_machine_t)` grows by one byte plus
  alignment; the HAL assertion moves"* (`:330`) is wrong, and D5's
  "+1 byte plus alignment" (`:231-232`) is exactly the kind of
  prediction `main.c:99` records this project getting wrong before.
  Delete the prediction, keep "measured, not predicted", and add "the
  figure updated without measuring" to D5-10's mutation list. (b) The
  sweep mislabels `fifty-seven` as *"the select count"* (`:243`) — it is
  ADR-0029 D1's **field** count, `14 fields ×4 + adkcon` (`0029:56-58`);
  the audio *selects* number 24. (c) The sweep enumerates five hits in
  `test_audio_dma.c` but omits three inside its own declared scope:
  `src/machine/am_chipset.c:515`, `include/aminds/am_chipset.h:62` and
  `:1713`. `:515` — *"every one of their fifty-seven fields has its own
  [line in `am_chipset_reset`]"* — **becomes false** when reset gains
  `aud_quiet = 0x0F`. Disposition all eight.
- **C-5 — Complete D5 obligation 6.** *"the channel stays quiescent
  until INTREQ is cleared AND the next write arrives"* (`:262-264`) is
  incomplete: enabling DMA also moves it, and a `datpend` left set by
  the refused write drives 001→101 immediately, with no word fetched
  (W7). Say so, and attribute it to ADR-0029 where it belongs — it is
  identical in both models and is not this release's defect.
- **C-6 — Unpin the golden's parent hash.** D4 names *"commit
  `b27d9f4`"* (`:204`). That commit is a research commit of 2026-09-04
  and `main` has since advanced to `71b410c`. Nothing is currently
  wrong (`git diff b27d9f4 HEAD -- src/ include/ tests/` is empty, so
  the engine bytes are identical), but the hash will be wrong the moment
  Gate 3 branches. Keep the *rule* D4 already states — the goldens'
  commit parent is the last commit before any engine edit, and Gate 3
  records that parent's hash and the goldens' sha256 — and delete the
  pinned value.

### Observations

- **O-1** — ADR-0041 attributes to ADR-0029 D7 the quoted phrase *"the
  order among the four channels is free"* (`:129`, `:327`). Those are
  the **code comment's** words (`am_chipset.c:4862`); D7 says *"their
  order among themselves is FREE"*. In a release whose previous attempt
  failed on a fabricated quotation, quoting the wrong artifact is worth
  fixing: drop the quotation marks or quote D7's actual words. The
  ADR-0029 *"no enable gate"* quotation in the Amends section, by
  contrast, is accurate against `:4871-4876`.
- **O-2** — The golden's proposed home, `tests/machine/golden/`, is a
  new directory; the project's existing frozen-artifact precedent that
  D4 itself cites lives at `tests/execution/frozen/rulez68k.golden`.
  Either location is defensible; the ADR should say in one line why it
  is not `tests/machine/frozen/`, so that the next engine's golden
  (Denise's) inherits a stated convention rather than a coin flip.
- **O-3** — This release is the first to depend on ADR-0029 D5's "one
  spelling, three writers" for **correctness** rather than for tidiness:
  the single `aud_per` write site is what makes D2's six-register rule
  catch the attach delivery. That is a good outcome and worth naming in
  Consequences — it is the concrete payoff of a decision taken at R0413
  on architectural grounds alone.
- **O-4** — Attempt 1's O-1 (no `effortLevel` key in either settings
  file) is re-verified and carried forward, still outside this
  release's bounds.
- **O-5** — The reusable lesson attempt 1 handed to R0433 (*a
  quiescence predicate must include every equality the idle arc would
  restore*) is correctly recorded in D1. This pass adds a second for
  R0433's Gate 2: **an engine's "the order among its channels/units is
  free" claim must be re-tested, not inherited, by the first release
  that depends on it** — R0432 found such a claim false the moment it
  leaned on it, and Denise's per-line publication has the same shape.
- **O-6** — No Gate 0 or Gate 1 rework. All six conditions are text
  repairs to ADR-0041, one ADR-0029 annotation, one code comment and one
  live-register row, every one inside D5's already-declared file bounds.
  The Objective's *"no observable difference at any instant"* is, on
  this pass's independent enumeration and seven witnesses, **true**.

---

## 9. Verdict

# PASS WITH CONDITIONS

Conditions C-1 through C-6 above, applied to ADR-0041's text (and to
`am_chipset.c:4862-4869`'s comment) **before** ratification, not
deferred to Gate 3. C-1 additionally must close before the goldens are
generated.

**What attempt 1's two blockers asked for has been delivered.** The
predicate now has the term the exit arcs require, the invalidation set
closes over every writer of all four of its inputs, and F-AQ3 is
sourced from text that is verifiably in the corpus. The release's
central claim — that a channel in 000 with its DMA off can be skipped
with no observable difference at any instant — is, as far as this pass
can establish, **true**.

**What remains is a class attempt 1 could not have found, because it
only becomes reachable once the predicate is right:** three of the
conditions (C-1, C-2, C-3) are defects in the *claims about* the
repaired predicate rather than in the predicate, and two of them would
have produced a Gate 3 that either wrote a failing acceptance assertion
or silently weakened one. C-1 is the one that matters most, and it is
the only one that reaches outside this release: a ratified ADR says an
ordering is free, the ordering is not free, the difference is
guest-observable, and R0432 is days away from freezing a per-clock
golden over it.

**Is ADR-0041 now ratifiable?** **Yes — after the condition pass, not
as it stands at `71b410c`.** The decisions themselves (D1's predicate
and placement, D2's invalidation set, D3's tick, D4's argument and
instrument, D5's bounds) are sound and I recommend them. Francesco
should know that ratifying ADR-0041 now also means ratifying an
**amendment to ADR-0029 D7** — C-1 corrects a ratified decision's
factual claim and adds a convention row — and that is a second
ratification act, not a footnote to the first.

**Authority.** This is a recommendation for Francesco's approval, not a
completed gate-pass. Gate 2 approval, the ratification of ADR-0041 and
the amendment of ADR-0029 are his alone (Manifest §6.3, *Human and AI
Collaboration*; Roadmap §3).

---

**Evidence generated** (scratchpad only; no repository file other than
this review was created or modified). Under
`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/`:
`witness.c` (W1–W7, compiled against `src/machine/*.c` at `71b410c`);
`desc/am_chipset.c` and `order.c` (§4's ascending-vs-descending
comparison, the only edit being `aud_tick`'s loop direction);
`probe.c` / `inc/` (the `sizeof` measurement, host and
`aarch64-linux-gnu-gcc`); and the F-AQ3 string match over
`ahrm_full/corpus_flat.txt` and the node files.
