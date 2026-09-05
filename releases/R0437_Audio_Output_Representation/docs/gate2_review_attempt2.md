# R0437 — Gate 2 Architecture Review (attempt 2, blind, independent)

**Subject:** `docs/adr/0045-paula-audio-output.md` — Paula's audio output
DAC path (byte selection, the volume latch, stereo sides). Amends ADR-0029
in place, discharging the DAC stored-not-consumed bundle and SRC-4. This
attempt re-reviews the B-1 remediation, which **changed the mechanism**
(introduced a `volcntrld`-latched volume, `aud_volcnt[4]`).

**Nature of this gate:** QUALITY gate. Francesco ratified the ADR-0029
amendment in advance ("emendo, procedi"); this review verifies correctness,
completeness and faithfulness, and reports blockers/conditions as usual. It
does not gate consent.

**Model and effort this review ran on (read from the settings files, per No
Magic §7.2):**
- Project `/home/francesco/projects/Aminds/.claude/settings.json`: a
  `permissions` block only — **no `model` key, no effort key** (matches the
  ADR's own statement and CLAUDE.md's "carries no model pin").
- User `/home/francesco/.claude/settings.json`: `"model": "opus"`, and **no
  `effortLevel`/`effort` key present**. CLAUDE.md asserts the user file
  "forces `effortLevel: max` globally", but that key is **not present in the
  file as read** — so Max effort is **not confirmable from the settings
  files** and is recorded here as unreadable rather than assumed. Configured
  model: **opus** (the Gate 0 escalation of Gates 2/3 to Opus). Running
  model reported by the environment: `claude-opus-4-8`. This is the correct
  model for an escalated Gate 2 per the Gate Model Policy.

**Method:** Every AHRM fact re-fetched with `curl -k` from
`amigadev.elowar.com/read/ADCD_2.1/Hardware_Manual_guide/` (node00F2, the
state-machine text + glossary) and read stripped of markup; every code claim
re-read from `src/machine/am_chipset.c` and `include/aminds/am_chipset.h` at
the cited lines; every arc claim checked against ADR-0029's **binding arc
table** (§Decisions 2, F-6, the normative spelling verified at up to 16× by
two independent reads). Findings are stated as re-derived from source, not
from the ADR.

---

## VERDICT: FAIL — bounded remediation

The B-1 remediation adopted the right **shape** — a latched volume
(`aud_volcnt[4]`), a per-channel `aud_output[4]`, recompute confined to
`aud_tick`, sample-and-hold on quiescent channels. C2–C6 are closed, the
quiescence interaction (task point 3) is correctly resolved, and
state-neutrality (task point 4) holds. **But the remediation introduced a
new, load-bearing factual error (B-2): it places the `volcntrld` volume-latch
load on all three `pbufld1` arcs — including the steady `011→010` word load —
and cites "ADR-0029's own table" as authority. ADR-0029's binding arc table
does the opposite: `volcntrld` is printed on the two ENTRY arcs (`101→010`
and `000→010`) and is NOT on `011→010`.** The ADR has confused `pbufld1`'s
three sites (ADR-0029 D4, attach-volume delivery) with `volcntrld`'s two
sites. This is (a) a No Fabricated Knowledge / No Magic defect (§6.4/§7.2) —
a primary-source claim contradicted by the source it cites; (b) an
undisclosed amendment to ADR-0029's ratified normative arc table (§6.3); and
(c) an unresolved, undisclosed Figure-5-8-vs-real-hardware conflict on the
§7.3-priority-1 axis, on the exact value this release exists to produce
(`aud_output` under a mid-playback volume change). The defect is well-scoped
and remediable, but it is more than editorial: **where the volume latch loads
must be re-derived from Figure 5-8 and the discrepancy resolved and
disclosed before Gate 2 can pass.** I recommend routing the figure/hardware
question to `gate-deep-investigation`.

---

## Blocker re-verification

### B-1 (attempt 1: use the volcntrld-LATCHED volume, not the raw register) — SHAPE CLOSED, SITE SET WRONG (folds into B-2)

The remediation added `aud_volcnt[4]` (the latch) and made the DAC multiply
`signed_byte × aud_volcnt` (ADR §D2/D3). That is the faithful shape and it
closes the raw-register defect attempt 1 raised, AND it removes the write-path
recompute that would have collided with R0432 quiescence — both correct. So
the *direction* of B-1 is honoured. **However, attempt 1's own remedy text
("load it from `aud_vol` at the three `pbufld1` sites") pre-supposed that
`volcntrld` fires at all three `pbufld1` arcs, and the ADR faithfully copied
that premise. Re-derived from the binding source, that premise is false.**
See B-2. B-1 is therefore *not* fully closed: the *what-volume* half is fixed,
the *when-latched* half is wrong.

### B-2 (NEW BLOCKER — No Fabricated Knowledge §6.4 + No Magic §7.2 + Architectural Authority §6.3 + Historical Fidelity §7.3-#1) — `volcntrld` is placed on `011→010` against ADR-0029's binding arc table; the figure-vs-hardware conflict is neither resolved nor disclosed

Re-derived from the primary source and ADR-0029's normative transcription:

- **ADR-0045 D2 claim (ADR text, D2):** "Figure 5-8 loads the volume latch by
  the `volcntrld` action at `pbufld1` (arcs 101→010, 000→010, **and the
  steady 011→010 word load** — ADR-0029's own table), once per word period."
  D3/C1 then load `aud_volcnt` at all three `pbufld1` sites (`aud_pbufld1`,
  `am_chipset.c:4710`, reached from `000→010` @4747, `101→010` @4929,
  `011→010` @5063).
- **ADR-0029's binding arc table (the normative spelling, F-6, verified at
  16× by two independent reads — `docs/adr/0029-audio-dma.md`):**
  - `101→010` (line 96): `[volcntrld, percntrld, pbufld1, ...]` — **volcntrld present.**
  - `000→010` (line 102): `[volcntrld, percntrld, pbufld1, AUDxIR]` — **volcntrld present.**
  - `011→010` (line 100): `[lencntrld if…; lencount if…; intreq2 if…; pbufld1; AUDxDR if…; percntrld; AUDxIR if…; AUDxIR if (napnav·/AUDxON)]` — **volcntrld ABSENT.** The transcription is exhaustive (it lists seven-plus actions including `percntrld`), so the omission is a statement, not an oversight.
- **The model's own code agrees with ADR-0029, not with ADR-0045:** the
  `011→010` arc at `am_chipset.c:5019-5075` lists its actions in the comment
  and in code and contains **no** `volcntrld` marker, whereas the two entry
  arcs carry the explicit "volcntrld has no effect - no volume counter exists"
  markers (`am_chipset.c:4737` for `000→010`, `:4925` for `101→010`). There is
  **no** such marker on `011→010` — because the figure prints no `volcntrld`
  there to mark.
- **The conflation:** ADR-0029 D4 (lines 127-129) says **`pbufld1`** has three
  sites — `011→010`, `101→010`, `000→010` — *for attach-VOLUME delivery*.
  ADR-0045 has taken `pbufld1`'s three sites and asserted `volcntrld` fires at
  all three. `pbufld1` (load the output buffer) and `volcntrld` (reload the
  volume counter) are different signals with different arc sets in the figure.
- **Why it is load-bearing, re-derived:** the glossary (node00F2) lists
  `percntrld/percount/perfin`, `lencntrld/lencount/lenfin`, but for volume
  **only `volcntrld`** — there is no `volcount`/`volfin`, so the "volume
  counter" does not count; `volcntrld` is simply "reload the DAC-side volume
  from the back-up latch (AUDxVOL, or attach-volume delivery)." The figure
  reloads it on the two arcs that (re)enter the main loop and NOT on the steady
  word loop — the same figure that DOES reload `percntrld` every word. So, read
  literally, a mid-DMA-playback write to AUDxVOL would **not** reach the DAC
  until the channel re-enters via `AUDxON` toggling (`000→001→101→010`): the
  volume would be frozen for the whole playback. ADR-0045's model instead
  reloads it every word (`011→010`), so a mid-playback AUDxVOL write takes
  effect at the next word boundary.
- **The two models differ in `aud_output` — the exact value this release
  produces — whenever a guest changes AUDxVOL during continuous DMA playback,
  which is near-universal in Amiga music (volume envelopes, tremolo).** This is
  a divergence on Historical Fidelity, the first priority in §7.3.

Three things are wrong, independently of which model is ultimately correct:

1. **The citation is fabricated (§6.4, a non-negotiable).** The ADR asserts
   Figure 5-8 / "ADR-0029's own table" loads the latch at `011→010`; the cited
   table says the opposite. A reader who trusts the citation is misled.
2. **It silently amends a ratified normative table (§6.3).** If `volcntrld`
   really belongs on `011→010`, ADR-0029's binding arc table (F-6) is wrong and
   this amendment corrects it — a ratification act that must be surfaced to
   Francesco and recorded, exactly as R0432 surfaced its amendment of ADR-0029
   D7's "order is FREE." ADR-0045 makes the change without disclosing it.
3. **A genuine primary-source conflict is left unadjudicated (§6.4, the Gate 0
   two-family discipline).** Figure 5-8 as transcribed says volume loads only
   at entry; real-hardware behaviour (volume changes take effect during DMA
   playback) says otherwise. This is the same *kind* of conflict the ADR
   handles well for SRC-4 (web-vs-printed) and ADR-0029 handles for SRC-5/SRC-6
   — a disclosed divergence with winner, residual, trigger and owner. Here it
   is undisclosed and simply asserted away with a wrong citation.

**Required remediation (bounded):**
- Re-derive `volcntrld`'s arc set directly from Figure 5-8 (the image, not the
  prose) — this is a primary-source figure question and I recommend handing it
  to `gate-deep-investigation` (Fable), together with the hardware-behaviour
  question "does a mid-DMA-playback AUDxVOL write take effect within a word
  period?"
- Then either **(a)** keep `volcntrld` on the two entry arcs only (figure-
  faithful), reload `aud_volcnt` only at `101→010`/`000→010`, and record the
  volume-frozen-during-playback consequence as a disclosed residual with owner
  and reopening trigger; or **(b)** put `volcntrld` on `011→010` as well, but
  record it as a **named divergence from Figure 5-8's printed arc** (winner:
  hardware behaviour; residual: the printed figure; trigger: hardware
  evidence; owner: the milestone flow — the SRC-5/SRC-6 template), AND amend
  ADR-0029's binding arc table in the same act, surfaced to Francesco as a
  ratification. Do not cite ADR-0029's table for (b); it must be corrected, not
  quoted.
- Fix the false citation in D2 regardless of (a)/(b).

**Sites to change:** ADR §D2 (the `volcntrld` arc-set claim + citation), §D3/C1
(the recompute/latch-load site set), and — if (b) — ADR-0029 §Decisions 2 arc
table (`011→010` row) plus a disclosed-divergence note. Implementation target:
`aud_pbufld1` (`am_chipset.c:4710`) is reached from all three arcs, so the
latch load must be gated on the arc, not placed unconditionally inside
`aud_pbufld1` (which also carries attach-volume delivery and the entry loads).

---

## Condition re-verification (attempt 1's C1–C6)

### C1 — recompute location and instants: CLOSED for byte/instant structure; volume-reload-site portion subsumed by B-2

- The two recompute instants are correctly identified and the byte selection
  per instant is correct: **(i)** at `pbufld1` a new word is loaded
  (`aud_outbuf[channel] = aud_dat[channel]`, `am_chipset.c:4712`) and the
  state becomes `AUD_OUT_HI` (010) — high byte current; the three `pbufld1`
  arcs are `000→010` (@4747-4748), `101→010` (@4929-4937) and the steady
  `011→010` (@5063-5074). **(ii)** the `010→011` flip (@4982) makes the state
  `AUD_OUT_LO` (011) — low byte current. The header confirms the mapping:
  `AUD_OUT_HI = 2 /* 010 - high byte to the DAC (penhi) */`,
  `AUD_OUT_LO = 3 /* 011 - low byte to the DAC (/penhi) */`
  (`am_chipset.h:1195-1196`).
- **Completeness re-derived (task point 2):** `aud_output` = selected-byte ×
  latched-volume changes only when `aud_outbuf` changes (only at `pbufld1`),
  the state selector flips (only `010↔011`), or `aud_volcnt` reloads (at
  `volcntrld`). The `010`-self (@4943-4946) and `011`-self (@4994-4997) arcs
  only decrement `aud_percnt` and hold the byte — no recompute needed, and the
  ADR correctly does not recompute there. The idle/exit arcs (`101→000` @4900,
  `011→000` @4999-5017) carry no `pbufld1` — the last `aud_output` holds. So
  the two instants are complete **for the byte and the word**; the only
  incompleteness is *when the volume reloads*, which is B-2.
- **New implementation hazard for Gate 3 (O-1 below):** at a `pbufld1` arc the
  code sets `aud_state := AUD_OUT_HI` *after* calling `aud_pbufld1`. A recompute
  that reads `aud_state` to pick the byte would, if run inside `aud_pbufld1`,
  read the *previous* state (011/101/000) — an off-by-one. The ADR names the
  high byte explicitly for instant (i), so the spec is unambiguous, but Gate 3
  must hardcode high/low per instant (or recompute after the state assignment),
  not key off `aud_state` mid-arc.

### C2 — reset init: CLOSED
Reset zeroes `aud_vol[0..3]` (`am_chipset.c:602-605`) and `aud_outbuf[0..3]`
(`:622-625`); the ADR (§D6/C2) instructs Gate 3 to zero `aud_volcnt`/`aud_output`
alongside them (~line 622), so a reset machine reports silence. Site correctly
named. (Belt-and-braces: the `memset(chipset, 0, sizeof(*chipset))` at
`:209` already zeroes the whole struct at construction; the explicit reset
lines are the per-field discipline the file follows.)

### C3 — clamp==decode equivalence: CLOSED
D2 records `min(v & 0x7F, 64) == (v & 0x40) ? 64 : (v & 0x3F)`. Re-derived: for
bit-6 set, LHS = min(64..127, 64) = 64 = RHS; for bit-6 clear, LHS =
(0..63) = RHS. Holds for every input. Consistent with the stored-raw AUDxVOL
(`am_chipset.h:1743`, `am_chipset.c:1817-1823`). No Magic satisfied.

### C4 — golden scope: CLOSED
D6 obligation (2) and Consequences bullet 3 correctly separate cross-instance
determinism memcmps (unaffected — both instances compute the same new fields)
from any whole-struct golden (legitimately regenerated once `aud_volcnt`/
`aud_output` are non-zero). `aud_output` is new state, not an ADR-0029
observable. Correct.

### C5 — blast radius: CLOSED
D6 names both added working fields (`aud_volcnt[4]`, `aud_output[4]`) and notes
`machine_state_equal`'s whole-struct memcmp covers them automatically. Verified
against the coverage comment at `am_chipset.c:209-230` ("the … test files'
cross-instance memcmp"), which rests on the `memset(chipset,0,sizeof(*chipset))`
at `:209` keeping padding zero. No determinism plumbing to add. Correct.

### C6 — idle/disabled accessor behaviour: CLOSED
D3 states `am_chipset_audio_output()` reports the held last sample for idle/
disabled channels (hardware sample-and-hold), never a forced zero. This matches
the display precedent (`am_chipset_display_line`, `am_chipset.h:3464`). Correct
— and it is exactly what the latch/recompute placement delivers (see task
point 3).

---

## Task-point findings

### Task point 3 — quiescence interaction (C6 / R0432 `aud_quiet`): CONFIRMED SOUND; `aud_quiet` needs no change

Re-derived from the code. The recompute and the `volcntrld` load live entirely
inside `aud_arc`'s active-state arcs (`pbufld1` in states 001/101/011 and the
write-path `000→010`; the flip in `010`). `aud_tick` skips a channel whose
`aud_quiet` bit is set (`am_chipset.c:5181` `continue`) and returns early when
all four are quiescent (`:5177`), so a quiescent channel's `aud_arc` never runs
→ no `pbufld1`, no `volcntrld`, no recompute → it holds its last `aud_output`.
Faithful sample-and-hold. The one edge worth checking: a write to AUDxVOL
clears the receiving channel's quiescence bit
(`am_chipset.c:1785`, "one spelling, three writers"), so a volume write to an
*idle* channel un-quiesces it for one tick. On that tick the channel is in
state `000` and takes only the `000`-self arc
(`am_chipset.c:4869-4871`, `aud_percnt := aud_per`, a no-op) — **no `pbufld1`,
no flip, so no recompute** — then `aud_requiet` (`:5100-5111`) re-quiesces it.
So even the un-quiesce path does not recompute a truly-idle channel's output.
`aud_quiet`'s predicate does **not** need to change. This confirms attempt 1's
F-2 and closes the R0432 quiescence hazard. (Note: this reasoning is
independent of B-2's a/b resolution — both keep the recompute inside the arcs.)

### Task point 4 — state-neutrality (D6, the four ADR-0029 suites): CONFIRMED
`aud_volcnt`/`aud_output` are new fields; every ADR-0029 *observable* — slots,
storage reads, counters (`aud_percnt`/`aud_lencnt`), interrupts (INTREQ,
`aud_intreq2`), the attach dataflow, DMA — is untouched by the read-out, which
is purely additive. The four audio suites' observables stay byte-identical;
whole-struct goldens regenerate (C4). This holds regardless of how B-2 is
resolved, because B-2 only affects the values of the two *new* fields, never an
ADR-0029 observable.

### Task point 5 — what attempt 1 missed now that the mechanism changed
B-2 is precisely this: attempt 1's B-1 remedy text ("load it from `aud_vol` at
the **three** `pbufld1` sites") baked in the unverified premise that
`volcntrld` fires wherever `pbufld1` does. The ADR adopted it faithfully. The
blind re-derivation against ADR-0029's binding arc table is what surfaces it.
D1 (byte order) and D4 (stereo sides) remain fully verified — node00DA (byte
order, big-endian first-sample-at-lowest-address, re-confirmed at
`am_memory_storage_read16`) and node00D9 (0,3=LEFT / 1,2=RIGHT, printed manual
+ hardware over the web edition, §7.3-#1) are unchanged from attempt 1 and are
correct.

---

## Observations (non-blocking)

- **O-1 — Gate 3 byte-vs-state ordering (from C1).** State the recompute so it
  does not read `aud_state` mid-arc: at each `pbufld1` arc `aud_state` is
  assigned *after* `aud_pbufld1` returns, so the high byte must be selected
  explicitly at instant (i), the low byte at the `010→011` flip (ii). Site:
  ADR §D3; implementation `aud_pbufld1` (`am_chipset.c:4710`) and the flip
  (`:4982`).
- **O-2 — gate the latch load on the arc, not on `aud_pbufld1`.** Because
  `aud_pbufld1` is shared by all three `pbufld1` arcs AND carries attach-volume
  delivery, whichever arc set B-2 settles on, the `volcntrld` reload must be
  placed on those specific arcs, not unconditionally inside `aud_pbufld1`.
- **O-3 — the `percntrld`-vs-`volcntrld` asymmetry is the tell.** The `011→010`
  arc reloads `percntrld` every word but (per the figure) not `volcntrld`. That
  deliberate asymmetry is the strongest internal evidence that the figure
  really does load volume only at entry — which is exactly why the
  figure-vs-hardware conflict (B-2) must be investigated, not assumed away in
  either direction.
- **O-4 — Alternatives (E).** The ADR's rejected alternative (E) argues against
  the raw continuous read on the grounds that hardware uses the latch. That
  reasoning is sound *only* once B-2 fixes where the latch loads; as written,
  (E)'s "loaded once per word period at `pbufld1`" repeats the same
  mis-citation and should be corrected in the same pass.

---

## Conditions (each with the exact site)

- **B-2 (blocking) — re-derive and disclose the `volcntrld` arc set.** Correct
  the D2 claim/citation; settle whether `volcntrld` loads at `011→010`
  (option b, with a named Figure-5-8 divergence + an ADR-0029 arc-table
  amendment surfaced as a ratification) or only at the two entry arcs
  (option a, with a disclosed volume-frozen-during-playback residual);
  recommend routing the figure/hardware question to `gate-deep-investigation`.
  Sites: ADR §D2, §D3/C1, alternative (E); ADR-0029 §Decisions 2 arc table if
  option b; implementation `aud_pbufld1` (`am_chipset.c:4710`) gated per-arc.
- **C7 (from O-1/O-2) — pin the Gate 3 recompute mechanics.** Select the byte
  explicitly per instant (not by reading `aud_state` mid-arc), and place the
  `volcntrld` reload on the specific arc(s) B-2 settles, not unconditionally in
  `aud_pbufld1`. Sites: ADR §D3; `am_chipset.c:4710`, `:4982`.

(Attempt 1's C1–C6 are otherwise CLOSED as recorded above; C1's volume-reload-
site portion is folded into B-2.)

---

## Recommendation to Francesco

The remediation fixed the *shape* B-1 asked for — a latched volume, a
per-channel signed output, recompute confined to the engine, sample-and-hold
on idle channels — and C2–C6, the quiescence interaction and state-neutrality
all hold. The one real problem is that, in adopting the latch, the ADR states
*where* the volume latch loads by citing ADR-0029's binding arc table for
something that table does not say: it puts `volcntrld` on the steady `011→010`
word arc, where Figure 5-8 (as ADR-0029 transcribed it at 16×) prints it only
on the two entry arcs. That is a fabricated citation on a §7.3-priority-1
value, it silently amends a ratified arc table, and it buries a real
figure-vs-hardware conflict that deserves the same disclosure SRC-4/SRC-5/SRC-6
got. Because it decides the exact number `aud_output` this release exists to
produce (under the near-universal case of a mid-playback volume change), it is
a blocker.

**Recommended disposition:** hand the `volcntrld`-arc question (figure image +
hardware behaviour) to `gate-deep-investigation`; remediate B-2 per its finding
(disclosing whichever way it resolves, and surfacing any ADR-0029 arc-table
amendment as a ratification); apply C7; then re-run this Gate 2 as attempt 3.
This review is a recommendation; approval authority past Gate 2 is yours.
