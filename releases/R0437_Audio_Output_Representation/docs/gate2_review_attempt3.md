# R0437 — Gate 2 Architecture Review (attempt 3, blind, independent)

**Subject:** `docs/adr/0045-paula-audio-output.md` — Paula's audio output
DAC path (byte selection, volume via a LIVE register read, stereo sides).
Amends ADR-0029 in place, discharging the DAC stored-not-consumed bundle
and SRC-4. This attempt re-reviews the B-2 remediation, which **changed the
mechanism again**: the `aud_volcnt` volume latch of attempt 2 is dropped;
`aud_outsample[4]` (the selected signed byte) is stored at two arc instants
and the accessor multiplies it by the volume read **live** at call time.

**Nature of this gate:** QUALITY gate. Francesco ratified the ADR-0029
amendment in advance ("emendo, procedi" / "ratifica, procedi"); this review
verifies correctness, completeness and faithfulness and reports
blockers/conditions. It does not gate consent.

**Model and effort this review ran on (read from the settings files, per No
Magic §7.2):**
- Project `/home/francesco/projects/Aminds/.claude/settings.json`: a
  `permissions` block plus `additionalDirectories` only — **no `model` key,
  no effort key** (matches CLAUDE.md's "carries no model pin").
- User `/home/francesco/.claude/settings.json`: `"model": "opus"`,
  `agentPushNotifEnabled`, and a `permissions` block — **no
  `effortLevel`/`effort` key present**. CLAUDE.md asserts the user file
  "forces `effortLevel: max` globally", but that key is **not present in the
  file as read** — so Max effort is **not confirmable from the settings
  files** and is recorded here as unreadable rather than assumed.
- Configured model: **opus** (Gate 0's escalation of Gates 2/3 to Opus for
  this genuinely-new-mechanism release). Running model reported by the
  environment: `claude-opus-4-8`. Correct model for an escalated Gate 2 per
  the Gate Model Policy. R0437 is a Custom Chipset milestone release, **not**
  the Machine Timing design phase, so the Fable/Max design-phase override
  does not apply (confirmed against CLAUDE.md's override section, now closed).

**Method:** Every AHRM/RKM fact re-fetched with `curl -sk` from
`amigadev.elowar.com/read/ADCD_2.1/{Hardware,Devices}_Manual_guide/` and read
stripped of markup (node0017, node00F2, node00E7, node00DA, node00DC,
node00D7, node00D9; Devices node0035). Every code claim re-read from
`src/machine/am_chipset.c` and `include/aminds/am_chipset.h` at the cited
lines. Findings are re-derived from source, not taken from the ADR.

---

## VERDICT: PASS WITH CONDITIONS

The mechanism decision is now correct and faithful. The live-read design
**genuinely closes both prior blockers** — B-1 (the fabricated *value* latch)
and B-2 (the wrong `volcntrld` arc + the fabricated ADR-0029 citation) — and
the deep investigation's finding is reproduced correctly: dropping the latch
and reading AUDxVOL live is the historically faithful model (§7.3 #1), and
ADR-0029's arc table is correctly left unamended. D1–D5, C7 and the
quiescence/state-neutrality analysis all verify clean against the primary
sources and the code.

**One blocking condition stands between this ADR and Gate 3 (C1):** §D6 (the
"Gate 3 bounds" section) and one Consequences bullet were **not swept when
the mechanism changed** — they still name attempt 2's `aud_volcnt` latch and
stored `aud_output` product, instruct a "volcntrld latch load at pbufld1",
and count "two added working fields". Read literally, D6 directs Gate 3 to
build the **exact mechanism the investigation rejected and D3 replaced**.
Because D6 is the section Gate 3 implements from, this contradiction is
load-bearing, not cosmetic — it is the same class of defect as B-2 (an ADR
statement contradicting the ADR's own governing content), and it must be
reconciled before the amendment is carried forward. It requires **no new
derivation, no re-investigation, and no re-ratification** — only a
consistency sweep of D6/Consequences to D3's live-read vocabulary. Hence PASS
WITH CONDITIONS rather than FAIL: the architecture is right; one section of
the document was left describing the superseded architecture.

---

## Prior-blocker disposition

### B-1 (attempt 1 — the DAC must multiply by the volcntrld-LATCHED volume, not the raw register): CLOSED, by supersession
Attempt 1 was right that the *raw continuous read* was unexamined, but its
proposed fix — a `volcntrld`-loaded volume **value** latch — was itself
wrong, as the deep investigation later established. The current ADR carries
no value latch. The DAC-consumes-AUDxVOL question is now answered by a live
read (D2/D3), which is the faithful resolution. B-1's underlying concern
(don't consume volume unfaithfully) is satisfied; B-1's proposed *mechanism*
is correctly abandoned and recorded as rejected alternative (E). **Closed.**

### B-2 (attempt 2 — `volcntrld` placed on 011→010 against ADR-0029's binding arc table, with a fabricated citation): CLOSED
Re-derived independently:
- The ADR no longer loads any volume latch on any arc. There is no
  `volcntrld` arc-set claim to be false, and no citation of "ADR-0029's
  table" for a `011→010` volume load. The fabricated citation is gone.
- ADR-0029's binding arc table is explicitly left **unchanged** (D2 line 92;
  Amends line 40; alternative (F) lines 205-207). I confirmed against the
  code that `011→010` (`am_chipset.c:5019-5075`) carries no `volcntrld`, and
  the two entry arcs carry the "volcntrld has no effect - no volume counter
  exists" markers (`:4737`, `:4925`) — the model and ADR-0029 agree, and
  ADR-0045 now agrees with both. No undisclosed §6.3 amendment.
- The figure-vs-hardware conflict B-2 flagged is resolved, not buried: the
  investigation showed there is **no** conflict — `volcntrld` is a raster
  phase-reset (a counter with no `volcount`/`volfin`), the value is read
  live, so Figure 5-8 (entry-arc-only `volcntrld`) and mid-playback volume
  envelopes (node00E7, RKM node0035) are simultaneously true. **Closed.**

---

## Live-read faithfulness (task point 1) — VERIFIED, grounded not fabricated

I spot-checked the investigation's load-bearing citations directly:

- **node0017 (AUDxVOL):** re-fetched. "Bits 6,5,4,3,2,1,0 specify 65 linear
  volume levels"; "06 — Forces volume to max (64 ones, no zeros)"; "05-00 —
  Sets one of 64 levels (000000=no output, 111111=63 1s, one 0)." This is
  verbatim the duty-pattern / bit-6 encoding D2 relies on. **Grounded.**
- **node00F2 (state machine):** re-fetched. Confirms "In the 010 state the
  upper byte is output, and in the 011 state the lower byte is output";
  "clocked at the clock constant rate (3.58 MHz NTSC)"; interrupts on
  011→010. The glossary's volume-latch-vs-counter distinction and the absence
  of `volcount`/`volfin` are as the investigation transcribed (verified there
  at 16×; my read corroborates the byte-order and cadence half directly).
  **Grounded.**
- **node00E7 (Modulating Sound):** re-fetched. "Amplitude modulation … often
  used to produce vibrato or tremolo effects"; "data words from the modulator
  channel are written into the corresponding registers of the modulated
  channel each time the period register of the modulator channel times out."
  A modulated channel's volume changes mid-playback with no arc of its own —
  exactly the behaviour a live read reproduces and a value latch would break.
  **Grounded.**
- **RKM Devices node0035 (ADCMD_PERVOL):** re-fetched. Change volume of a
  write "in progress … immediately … to produce vibratos, glissandos,
  tremolos, and volume envelopes." Commodore's own statement, a §4.3.1
  source, that a mid-playback volume change takes effect without a DMA
  restart. **Grounded.**

**Is dropping the latch correct given the investigation? Yes.** A value latch
loaded only at the entry arcs (the only arcs carrying `volcntrld`) would
freeze volume for the whole playback and break every envelope/tremolo the
sources above describe — the opposite of Historical Fidelity. A live read of
`aud_vol` at accessor call time makes mid-playback volume changes visible
within R0437's per-sample granularity, which is ≤ the hardware's ≤64-CCK
raster latency (the exact sub-raster latency is investigation residual R2,
below every source in hand and below this release's granularity). Faithful to
the bound the sources establish. **Verified.**

## Byte selection / C7 (task point 2) — VERIFIED CORRECT

Re-derived from the code:
- `aud_pbufld1` (`am_chipset.c:4710-4714`) loads `aud_outbuf[channel] =
  aud_dat[channel]` and carries the attach-volume delivery. It is called from
  exactly three arcs — the write-path entry `000→010` (`:4747`), the DMA
  entry `101→010` (`:4929`), and the steady word load `011→010` (`:5063`) —
  and **every one of the three sets `aud_state := AM_CHIPSET_AUD_OUT_HI`
  immediately afterward** (`:4748`, `:4937`, `:5074`). So at the `pbufld1`
  instant the machine has just loaded a fresh word and is entering state 010,
  which outputs the **high** byte (node00F2; header `am_chipset.h:1195`).
  Storing `(int8)(aud_outbuf >> 8)` there is correct for all three arcs.
- The `010→011` flip (`:4982`, `aud_state := AM_CHIPSET_AUD_OUT_LO`) is the
  single site where the machine begins outputting the **low** byte of the
  *same* word (that arc runs no `pbufld1`, so `aud_outbuf` is unchanged).
  Storing `(int8)(aud_outbuf & 0xFF)` there is correct.
- **The C7 caution is exactly right and load-bearing.** `aud_pbufld1` runs
  *before* `aud_state` is updated and is shared across arcs, so a store that
  read `aud_state` to pick the byte would read the *previous* state
  (011/101/000) — an off-by-one. D3/C7's instruction to select the byte
  **explicitly from `aud_outbuf`** per instant (high at `pbufld1`, low at the
  flip), not from `aud_state` mid-arc, avoids this precisely. Because all
  three `pbufld1` arcs lead to 010, storing the high byte unconditionally
  inside `aud_pbufld1` is unambiguous; the flip store is a distinct single
  site. The `010`-self (`:4942-4946`) and `011`-self (`:4994-4997`) arcs only
  decrement `aud_percnt` and hold the byte — no store, correctly, and the
  live-volume read still tracks any volume change during the hold. **The DAC
  byte the ADR outputs in 010 is the high byte and in 011 the low byte:
  verified.**

## Quiescence / R0432 `aud_quiet` (task point 3) — CONFIRMED; no change needed

- `aud_outsample` is stored only inside `aud_arc`'s active-state arcs, called
  from `aud_tick` (`:5188`), which returns early when all four channels are
  quiescent (`:5177`) and `continue`s past any individual quiescent channel
  (`:5181`). A quiescent channel's arcs never run → its `aud_outsample` is
  **never re-stored** → it holds its last byte (faithful sample-and-hold).
  So storing only at the arc instants means the quiescence gate is untouched.
  **Confirmed.**
- Reading `aud_vol` **live in the accessor** does not interact with the gate:
  `am_chipset_audio_output()` is a pure read outside `aud_tick`; it neither
  sets nor reads `aud_quiet` and forces no tick. The edge attempt 2 checked
  (a volume write un-quiescing an idle channel for one tick, `:1785`) is now
  even more clearly inert — under the live read there is no recompute
  anywhere, so the un-quiesce tick (state 000, a no-op `aud_percnt := aud_per`
  before `aud_requiet` re-quiesces at `:5100-5111`) cannot disturb any stored
  sample. **`aud_quiet`'s predicate needs no change. Confirmed.**

## State-neutrality & goldens (task point 4) — CONFIRMED

`aud_outsample[4]` is new machine state. Every ADR-0029 observable — slots,
storage reads, counters (`aud_percnt`/`aud_lencnt`), interrupts (INTREQ,
`aud_intreq2`), the attach dataflow, DMA — is untouched; the read-out is
purely additive. The four audio suites' observables stay byte-identical.
Cross-instance determinism memcmps are unaffected (both instances compute the
same new field); any whole-struct golden legitimately regenerates once
`aud_outsample` is non-zero. Golden regeneration is therefore expected, not a
regression. **Confirmed** — with the naming caveat in C1 below (D6 states this
correctly in substance but under the wrong field names).

## Completeness (task point 5)

- **D1 (byte order):** VERIFIED. node00DA: "first digitized amplitude value
  at the lowest byte address"; the chip word read `am_memory_storage_read16`
  is big-endian, so lowest address = high byte = first sample. The 8-bit
  signed interpretation matches node00D7 (eight-bit DAC) and node00DA
  (-128..+127). Correct.
- **D4 (stereo, SRC-4):** VERIFIED. node00D9 web text says 1,2=left/0,3=right;
  its own footnote records the printed manual (HRM 1e, 6th print, 1988,
  p.136) and real hardware as 0,3=left/1,2=right. D4 = 0,3 LEFT / 1,2 RIGHT,
  adjudicated on Historical Fidelity (§7.3 #1) with the web edition recorded
  as the error. Fully supported and honestly disclosed (§6.4). Correct.
- **Reset init:** reset zeroes `aud_vol[0..3]` (`am_chipset.c:602-605`) and
  `aud_outbuf[0..3]` (`:622-625`); C2 correctly requires `aud_outsample`
  zeroed alongside them (naming caveat: D6 says `aud_volcnt`/`aud_output` —
  C1). The construction `memset(chipset,0,sizeof(*chipset))` (`:209`) covers
  it belt-and-braces; the explicit per-field line is the file's discipline.
- **Idle behaviour (C6):** held last byte × live volume, never a forced zero —
  matches the display precedent and is exactly what the store placement
  delivers. Correct.
- **Residuals correctly deferred:** off-channel silence gating (investigation
  R3) and the 55.4-kHz raster (R4) are named as later-release concerns, not
  decided here (D3 line 128; D5). Consistent with the investigation's owners
  and triggers. Correct.
- **Anything a Gate 3 would have to invent?** Only the D6/D3 contradiction
  (C1). With D6 reconciled, the recompute instants, byte selection, reset,
  accessor shape, stereo map and volume decode are all pinned; nothing else
  is left to invention.

---

## Findings

### C1 (BLOCKING — No Magic §7.2 + blast-radius-sweep discipline; must be fixed before Gate 3) — §D6 and one Consequences bullet still describe attempt 2's rejected latch mechanism, contradicting D3

When the mechanism changed from the `aud_volcnt` latch (attempt 2) to the
live read (attempt 3), D3 and alternatives (E)/(F) were rewritten but **§D6
and Consequences were not swept.** As written they instruct Gate 3 to build
the superseded, investigation-rejected mechanism. Exact sites in
`docs/adr/0045-paula-audio-output.md`:

- **Line 156-157 (D6 Files):** "the **volcntrld latch load at `pbufld1`**,
  the **`aud_output` recompute** at the two arc instants" — D3 has no latch
  load and no stored product recompute; the product is computed **live in the
  accessor**.
- **Line 158-159 (D6 Files, header):** "the **`aud_volcnt[4]` and
  `aud_output[4]` fields**" — D3 (line 108) adds **one** field,
  `aud_outsample[4]` (int8). There is no `aud_volcnt`; there is no stored
  `aud_output` product.
- **Line 160 (D6 / C2 reset):** "**`aud_volcnt`/`aud_output`**
  zero-initialised" — must read `aud_outsample`.
- **Line 167 (D6 / C5 blast radius):** "the **two added working fields**" —
  under the live read there is exactly **one** new field.
- **Line 173-177 (D6 golden scope + obligation 6):** "once
  **`aud_volcnt`/`aud_output`** are non-zero"; "(6) a golden of
  **`aud_output`** across a known waveform + volume" — should be
  `aud_outsample` (the stored byte) and the accessor's returned product.
- **Line 217 (Consequences bullet 3):** "the whole-struct golden regenerates
  because **`aud_volcnt`/`aud_output`** are new state (C4)" — should be
  `aud_outsample`.

(Note: line 204, alternative (E), is **correct** — it states the live read
"needs no `aud_volcnt` field", which is the intended post-remediation truth.
That single correct mention makes the D6/Consequences residue unambiguously a
missed sweep, not a deliberate two-field design.)

This is load-bearing because D6 is the section Gate 3 implements from: a Gate
3 taking D6 literally would add two fields, load a volume latch at `pbufld1`,
and store a product — precisely the mechanism the deep investigation
disproved. It is the same defect class as B-2 (an ADR statement contradicting
the ADR's own governing content), which is why it blocks. The remediation is
mechanical and requires no new derivation: **rewrite §D6 and Consequences
bullet 3 to D3's live-read vocabulary** — one new field `aud_outsample[4]`
(int8), stored at the two arc instants; no latch, no `volcntrld` effect (the
existing `am_chipset.c:4737/4925` "no volume counter exists" markers stay
literally true and D6 should say so); the volume-scaled sample computed live
in the accessor; blast radius = one field, covered by `machine_state_equal`'s
whole-struct memcmp (`am_chipset.c:209-230`); goldens regenerate because
`aud_outsample` is new state. **Sites:** ADR §D6 (lines 156-177), Consequences
(line 217).

### O-1 (observation, non-blocking) — the model applies a volume change instantly; disclose it rests on residual R2
The accessor's live read applies a volume write at 0 CCK; hardware applies it
within ≤64 CCK (the raster). Both fall inside D2's "≤64 CCK" bound and the
difference is below R0437's per-sample granularity (investigation R2). This is
faithful, but a one-line pointer in D2 that the instant-application choice is
covered by R2 (owner/trigger already recorded in the investigation) would
make the chain explicit end to end (§7.2). Not required for the gate.

### O-2 (observation, non-blocking) — attach-volume tremolo is handled for free by the live read
An attach-volume delivery writes the modulated channel's `aud_vol` (via
`aud_pbufld1` → `aud_attach`), and because the accessor reads `aud_vol` live,
the modulated channel's output tracks it with no arc of its own — exactly
node00E7's tremolo. Worth a sentence in D2/D3 as confirmation that the
node00E7 case the investigation raised is satisfied by construction. Not
required.

### O-3 (observation, non-blocking) — D6 obligation wording otherwise sound
Beyond the field-name sweep (C1), D6's obligations (1) suites green, (3)
volume math at 0/16/32/48/64 against node00DC, (4) stereo map asserted, (5)
determinism, (6) a golden reproduced byte-for-byte are the right Gate 4
witnesses. A Gate 4 witness for the live-volume behaviour (write AUDxVOL
mid-playback and assert the accessor value changes before the next
`pbufld1`/flip; and the attach-volume case) — the investigation's suggested
witness — would directly exercise the one thing this remediation turns on;
recommend D6 adopt it.

---

## Boundary check (Manifest §14.2/§14.3/§16.2/§16.3/§15.6)

- **Layer Responsibility (§14.2) / No Leakage (§14.3):** the machine layer
  produces a per-channel representation (`aud_outsample` + a live-volume
  accessor + stereo side); no HAL, no device, no mixing. Mirrors the ADR-0044
  display-sink precedent (`am_chipset_display_line`). Clean; D5 correctly
  parks the HAL trigger for the next release.
- **State Ownership (§15.6):** `aud_outsample` is owned solely by the audio
  engine, written only at the two arc instants, read by the accessor. No
  shared ownership introduced.
- **Component Isolation / No Hidden Coupling (§16.2/§16.3):** the read-out is
  additive; no ADR-0029 arc, counter, interrupt, attach path or DMA is
  touched, and `aud_quiet` is untouched. The only cross-channel path
  (attach-volume) is pre-existing and unchanged. No hidden coupling added.

No boundary is violated by the design. (§6.3 architectural authority: the ADR
correctly leaves ADR-0029's ratified arc table unamended, so no ratification
is triggered by the mechanism itself; the C1 sweep is editorial and needs no
ratification either.)

---

## Recommendation to Francesco

The third mechanism is the right one. The live read reproduces the deep
investigation's finding faithfully, both prior blockers (B-1, B-2) are
genuinely closed, and D1–D5, byte selection (C7), quiescence and
state-neutrality all verify clean against primary sources and the code. The
architecture passes.

The one thing standing in the way of Gate 3 is that §D6 (the Gate-3 bounds)
and one Consequences bullet were never swept when the latch was dropped —
they still name `aud_volcnt`/`aud_output` and a "volcntrld latch load", i.e.
the mechanism the investigation rejected. A Gate 3 implementing from D6
literally would build the wrong thing. The fix is a mechanical vocabulary
sweep to D3's live-read model (one field `aud_outsample[4]`, no latch,
accessor-live volume); it needs no re-derivation, no re-investigation, and no
re-ratification.

**Recommended disposition:** apply C1 (rewrite §D6 + Consequences bullet 3 to
the live-read vocabulary; optionally fold in O-1/O-2/O-3), then this Gate 2
PASSES. Because the remaining defect is a bounded editorial sweep of an
already-correct decision, I do not judge a fourth full blind attempt
necessary after C1 — a confirmation that the D6 sweep matches D3 is
sufficient, at your discretion. This review is a recommendation; approval
authority past Gate 2 is yours.
