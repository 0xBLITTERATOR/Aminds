# R0437 — Gate 2 Architecture Review (attempt 1, blind, independent)

**Subject:** `docs/adr/0045-paula-audio-output.md` — Paula's audio output
DAC path (byte selection, volume, stereo sides). Amends ADR-0029 in place,
discharging the DAC stored-not-consumed bundle and SRC-4.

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
  model: **opus** (the Gate 0 escalation of Gates 2/3 to Opus). This is the
  correct model for an escalated Gate 2 per the Gate Model Policy.

**Method:** Every AHRM fact re-fetched with `curl -k` from
`amigadev.elowar.com/read/ADCD_2.1/Hardware_Manual_guide/` (cached to
scratchpad) and read stripped of markup; every code claim re-read from
`src/machine/am_chipset.c` and `include/aminds/am_chipset.h` at the cited
lines. Findings are stated as re-derived from source, not from the ADR.

---

## VERDICT: FAIL — bounded remediation

One substantive correctness blocker (**B-1**, the volume-latch / `volcntrld`
question), plus six conditions. The mechanism is sound, the AHRM facts the
ADR cites are all correct, D1 and D4 are faithful and fully supported, and
the blocker is well-scoped and remediable. But as written the ADR would send
Gate 3 to consume the **raw** volume register continuously, which is
historically unfaithful (§7.3 priority 1), internally contradictory about
*where* volume enters the sample, and silently drops `volcntrld` — an action
ADR-0029 explicitly deferred to *this* release. That is more than editorial;
D2/D3 must be re-derived and the amendment re-reviewed before Gate 2 can
pass.

---

## Per-decision verification

### D1 — Byte selection (penhi picks the high byte first, then the low byte): VERIFIED CORRECT

- **AHRM node00DA** (re-fetched, 4033 bytes): "Sound data is organized as a
  set of eight-bit data items ... Each data word ... consists of two
  samples. Sample values can range from -128 to +127." And: "The data is
  stored in byte address order with the first digitized amplitude value at
  the lowest byte address." The 68000/Amiga reads a word big-endian, so the
  byte at the **lowest address is the high byte** of the word — hence the
  first sample = high byte. The ADR's "high byte first, then the low byte"
  is exactly what the source supports.
- **node00D7** (2193 bytes): "Each audio channel includes an eight-bit
  digital-to-analog converter" — the 8-bit signed interpretation is correct.
- **Code:** `aud_service` reads the word via `am_memory_storage_read16`
  (`am_chipset.c:4805`) and delivers it as the AUDxDAT event; `pbufld1`
  copies the holding latch to the output buffer verbatim —
  `aud_outbuf[channel] = aud_dat[channel]` (`am_chipset.c:4712`). The state
  encoding confirms the order: `AM_CHIPSET_AUD_OUT_HI = 2 /* 010 - high byte
  ... (penhi) */` and `AM_CHIPSET_AUD_OUT_LO = 3 /* 011 - low byte ...
  (/penhi) */` (`am_chipset.h:1195-1196`); the arcs run 010 → 011 (high then
  low) at `am_chipset.c:4943` and `:4995`. So `penhi ? (aud_outbuf >> 8) :
  (aud_outbuf & 0xFF)` selects the lowest-address byte first. Consistent
  with both the AHRM and the code. **No action.**

### D2 — Volume (out = signed_sample × volume, 0..64, linear in amplitude): FACTS CORRECT; consumption model is the blocker (see B-1)

- **AHRM node00DC** (2990 bytes): "There is a six-bit volume register ...
  You can specify values from 64 to 0 ... 65 volume levels." Table 5-2: 64 =
  0 dB, 48 = −2.5, 32 = −6.0, 16 = −12.0. Re-derived: 20·log10(48/64) =
  −2.499 dB; 20·log10(32/64) = −6.02 dB; 20·log10(16/64) = −12.04 dB. So
  **linear in amplitude**, out ∝ sample × volume/64 — the ADR's arithmetic
  is exactly right. "at volume 64, with maximum data values of -128 to 127,
  the voltage output is between +.4 volts and -.4 volts" confirms the
  full-scale statement.
- **Overflow / saturation:** −128 × 64 = −8192, +127 × 64 = +8128; int16
  range is −32768..+32767, so the product cannot overflow int16 and "no
  saturation" is correct. **Verified.**
- **The 65-level encoding at volume 64:** the header records it —
  `am_chipset.h` (aud_vol comment) and `am_chipset.c:1817-1819`: "node0017's
  65-level encoding - bit 6 forces maximum output, bits 5-0 give the 64
  levels". Re-derived: for any 7-bit register value v, the bit-6 decode
  `(v & 0x40) ? 64 : (v & 0x3F)` equals `min(v & 0x7F, 64)` for every input
  — so the ADR's word "clamped to 0..64" is arithmetically equivalent to the
  documented decode. It is **not** obviously so to a future reader; see C3.
- **What is wrong:** D2 says "out = signed_byte × volume" where volume is
  the stored `aud_vol`. That is the **raw register**, not the value the
  hardware's DAC actually multiplies by. See **B-1**.

### D3 — Output representation (aud_output[4] + accessor): SOUND SHAPE, MISLOCATED RECOMPUTE

- The per-channel `int16 aud_output[4]` field and a pure-read accessor
  `am_chipset_audio_output()` returning the four samples with their stereo
  sides is the right shape and correctly mirrors the display precedent
  (`am_chipset_display_line`, `am_chipset.h:3464`; `am_display_line_t` at
  `:2627`). No layer leakage: the machine layer exposes a representation, the
  HAL/sink is the next release. Consistent with the ADR-0044 pattern and
  Layer Responsibility (§14.2) / No Leakage (§14.3). **This part is fine.**
- **But the recompute trigger set is factually wrong.** D3 says
  aud_output is "recomputed where `penhi`, `aud_outbuf` or `aud_vol` change —
  **inside the existing audio engine**." Re-derived from the code: `penhi`
  and `aud_outbuf` do change inside the engine (the state arcs and `pbufld1`,
  `am_chipset.c:4712, 4943, 4995`), but **`aud_vol` does not**. `aud_vol` has
  exactly one non-reset writer — `am_chipset_custom_write` case 4,
  `am_chipset.c:1823` — which is on the **write path**, not in `aud_tick`.
  The attach volume delivery also lands there (aud_deliver →
  am_chipset_custom_write, `am_chipset.c:4647, 4696`; this is ADR-0029 D5's
  "one spelling, three writers", and the comment at `:1778` confirms
  `aud_vol` has exactly one writer). So "recompute where aud_vol changes,
  inside the engine" names a site that does not exist. This is the same
  cluster as B-1 and is resolved by it; see B-1 and C1.

### D4 — Stereo sides (SRC-4: 0,3 → LEFT, 1,2 → RIGHT): VERIFIED CORRECT, source conflict correctly adjudicated

- **AHRM node00D9** (2507 bytes), main text: "Channels 1 and 2 are connected
  to the left-side stereo output jack. Channels 0 and 3 are connected to the
  right-side output jack." (web = 0-3 → R-L-L-R). Its footnote (Belage, Nov
  2020) records the **printed manual, Amiga HRM 1e, 6th print, August 1988,
  p.136**: "Channels 0 and 3 are connected to the left-side ... Channels 1
  and 2 ... right-side", and states "0-3 = L-R-R-L, which is **identical how
  the real hardware works**." The ADR's resolution — **0,3 = LEFT, 1,2 =
  RIGHT**, printed manual + real hardware, web R-L-L-R a recorded error —
  is exactly what the source supports, and Historical Fidelity (§7.3 #1)
  is the correct tie-breaker. **No action.** (The web-vs-printed disclosure
  is complete and honest, satisfying §6.4.)

### D5 — What is NOT decided: CORRECT

No HAL boundary, no Pi 4 device, no mixing, no pacing/elastic audio, no
filter (node00EE), no change to ADR-0029 arcs/counters/interrupts/attach/DMA.
This matches Gate 0 (F-AO4) and correctly leaves the ADR-0008 HAL trigger to
the next release — the ADR does **not** fire it here, which is right because
this release produces no output device. **No action.** (I checked node00EE
and node00EF: the LED low-pass filter and the direct/non-DMA path are
genuinely separate concerns, correctly deferred.)

### D6 — Gate 3 bounds / Gate 4 obligations: INCOMPLETE if B-1 is fixed faithfully

The file list and obligations are reasonable, but two claims need scoping:
- If B-1 is remediated by modelling `volcntrld` (the faithful option), a new
  working field (e.g. `aud_volcnt[4]`) is added to `am_chipset_t`. D6's blast
  radius currently names only `aud_output[4]` and must be widened; see C5.
- "the existing audio suites and their goldens stay byte-identical" — the
  cross-instance determinism memcmps stay green regardless (both instances
  compute the same new field). But a golden that is a **whole-struct
  snapshot/hash** would legitimately change once a new non-zero field
  exists. The claim is true only for goldens that capture ADR-0029
  *observables* (slots, counters, interrupts, attach); it is not
  automatically true for struct-level goldens. See C4.

---

## Findings

### B-1 (BLOCKER, Historical Fidelity §7.3 #1 + No Magic §7.2 + No Fabricated Knowledge §6.4) — the DAC must consume the LATCHED volume (volcntrld), not the raw AUDxVOL register; the ADR drops volcntrld silently

Re-derived from the primary source and the model:

- Figure 5-8's glossary (as ADR-0029 transcribed it) lists **`volcntrld`**
  as an action on the `pbufld1` arcs. In the real Paula the volume that
  drives the multiplying DAC is a **volume counter/latch loaded from AUDxVOL
  at `volcntrld`** — i.e. once per word period, at `pbufld1`. ADR-0029
  deliberately gave `volcntrld` no effect ("no volume counter exists,
  because the DAC path is deferred", `am_chipset.c:4737, 4925`;
  `am_chipset.h:1817-1819`) and **named its consumption as this release's
  job** ("the DAC stored-not-consumed bundle (aud_outbuf/aud_vol
  consumption) ... owner: that release", ADR-0029 Consequences/freeze rows).
- ADR-0045 consumes `aud_vol` as the **raw register**, continuously, and
  does not mention `volcntrld` at all. Consequence, re-derived: a guest that
  writes AUDxVOL mid-word-period would, on real hardware, keep the volume
  latched at the previous `pbufld1` until the next `pbufld1`; the ADR's model
  applies the new register value at the next recompute instead. The two
  disagree in the output representation. This is an observable Historical
  Fidelity divergence, on the axis the priority order ranks first.
- It is also a **No Magic / No Fabricated Knowledge** defect: `volcntrld` is
  a documented hardware action that ADR-0029 explicitly parked for this
  release, and ADR-0045 neither models it nor records a justified divergence
  from it. "aud_vol consumption" is therefore only *partially* discharged.
- It is compounded by the D3 recompute-site contradiction: `aud_vol` changes
  on the write path, so "recompute where aud_vol changes, inside the engine"
  cannot be implemented as stated.

**The clean resolution (recommended), which fixes fidelity AND the recompute
contradiction AND the quiescence question at once:** model the volume latch.
Add `aud_volcnt[4]` (or reuse the existing `aud_vol` semantics with a new
latch field), load it from `aud_vol` at the three `pbufld1` sites
(`aud_pbufld1`, `am_chipset.c:4710`) — this is `volcntrld` acquiring its
deferred effect — and compute `aud_output = signed_byte × aud_volcnt`. Then:
(a) the DAC consumes the *latched* volume, faithful to node00DC + Figure
5-8; (b) `aud_output` changes **only inside `aud_tick`** (at `pbufld1` and at
the 010→011 flip), so D3's "inside the engine" becomes true and no write-path
recompute is needed; (c) a mid-word AUDxVOL write is picked up at the next
`pbufld1`, exactly as hardware does. See C1/C2/C5/C6 for the mechanics.

An acceptable alternative, **only if** Francesco prefers the simpler
raw-register model: keep raw `aud_vol` but **record the divergence
explicitly** as a convention with owner and reopening trigger (per the
project's residuals-need-owner-trigger rule), and fix the recompute site so
it is not described as "inside the engine" when it is not. I do not
recommend this: the faithful option is well-supported by the source, no
harder to verify, and strictly better on §7.3.

**Sites to change:** ADR §D2 (what volume is multiplied), §D3 (recompute
inputs and location), §D6 (blast radius). Implementation target for the
latch: `aud_pbufld1` (`am_chipset.c:4710`) and the accessor/recompute.

### F-2 (quiescence interaction — the R0432 B-1 lesson; resolved by B-1's fix, flagged per task) — a write-path recompute WOULD collide with `aud_quiet`; the latch approach does not

The task asks specifically whether computing `aud_output` needs `aud_tick`
to run when a channel is quiescent. Re-derived:

- `aud_tick` returns immediately when all four channels are quiescent
  (`aud_quiet == 0x0F`, `am_chipset.c:5177`) and `continue`s past any
  individual quiescent channel (`:5181`). A quiescent channel's arcs do not
  run.
- **If** the recompute were placed on the write path for `aud_vol` (the only
  place `aud_vol` changes), a volume write to a *quiescent* channel would
  recompute its `aud_output` — but the channel is idle and, on hardware, its
  DAC holds the last latched sample/volume; `volcntrld` does not run while
  idle. So a write-path recompute would produce a **non-hardware** change to
  a quiescent channel. This is precisely the R0432 quiescence-gate hazard.
- **The latch approach avoids it entirely:** with `aud_output` recomputed
  only on the arcs (`pbufld1`, the penhi flip), a quiescent channel is
  simply skipped and holds its last `aud_output` — a faithful sample-and-hold
  — and computing it never requires forcing `aud_tick` to run for a
  quiescent channel. This is the additive, state-neutral outcome D3 wants,
  and it is another reason to adopt B-1's recommended fix.

The ADR does not currently discuss this at all; the interaction is real and
must be settled by the remediation. Folded into C1.

---

## Conditions (each with the exact site)

- **C1 — Pin the recompute location and instants.** After B-1, state in D3
  that `aud_output` is recomputed **inside `aud_tick`** at exactly two arc
  instants: (i) `pbufld1` (011→010 steady, plus the 101→010 and 000→010
  entries) — new word + `volcntrld` → high byte × latched volume; (ii) the
  010→011 flip (`am_chipset.c:4982`) — low byte × latched volume. State that
  a quiescent channel is not recomputed and holds its last value
  (sample-and-hold). Site: ADR §D3; implementation `aud_pbufld1`
  (`am_chipset.c:4710`) and the 010→011 arc (`:4982`).

- **C2 — Specify the reset value.** `aud_output[4]` (and `aud_volcnt[4]` if
  added) must be zero-initialised in the reset path alongside
  `aud_vol`/`aud_outbuf` (`am_chipset.c:602-625`), so a reset machine reports
  silence and state-neutrality of reset holds. Site: ADR §D6; reset function
  `am_chipset.c` ~line 622.

- **C3 — State the clamp==decode equivalence (No Magic §7.2).** D2 calls the
  volume "clamped to 0..64" but the register is the 65-level bit-6 encoding.
  Record that `min(v & 0x7F, 64)` equals the documented decode
  `(v & 0x40) ? 64 : (v & 0x3F)` for every input, so Gate 3 may implement
  either and a future reader is not left wondering where bit 6 went. Site:
  ADR §D2.

- **C4 — Scope the "goldens stay byte-identical" claim.** Distinguish
  cross-instance determinism memcmps (unaffected — both instances compute the
  same new field) from any recorded golden that snapshots the whole struct
  (which will legitimately change once `aud_output`/`aud_volcnt` are non-zero
  and must be regenerated). The state-neutrality guarantee holds for ADR-0029
  *observables*; `aud_output` is by definition new state. Site: ADR §D6
  obligation (1)/(2) and Consequences bullet 3.

- **C5 — Update the blast radius.** If B-1 is fixed by modelling `volcntrld`,
  D6 must name the added working field (`aud_volcnt[4]` or equivalent) and
  note that `machine_state_equal`'s whole-struct memcmp covers it
  automatically (as the header's memcmp-coverage comments record,
  `am_chipset.c:214-228`). Site: ADR §D6 Files/blast radius.

- **C6 — Name the idle/disabled accessor behaviour.** State what
  `am_chipset_audio_output()` reports for a channel that is idle or has its
  DMA turned off mid-output: the held last sample (hardware sample-and-hold),
  not a forced zero, so a later sink is not handed an invented value. Site:
  ADR §D3.

---

## Observations (non-blocking)

- **O-1 — Completeness against ADR-0029's deferrals is otherwise good.** Of
  the rows ADR-0029 owned to "the audio-output release": SRC-4 is fully
  discharged (D4, verified); the ADR-0008 HAL trigger is correctly
  re-pointed forward (D5), not fired; `aud_outbuf` consumption is discharged
  (D1). Only the `aud_vol` half of the DAC bundle is incomplete (B-1). No
  other ADR-0029 deferral (CC-22, CC-23, SRC-5, SRC-6, ADKCON disk/serial
  bits, both-attached length accounting) belongs to this release, and the ADR
  correctly leaves them alone.
- **O-2 — Alternatives section is honest and correct.** (A) per-channel not
  pre-mixed, (B) multiply belongs in the model, (C) web stereo rejected, (D)
  no filter/saturation — all sound and all match the source. The one gap is
  that no alternative addresses the raw-vs-latched volume question (B-1);
  adding it as a considered alternative would strengthen the record.
- **O-3 — D1's correctness depends on `am_memory_storage_read16` being
  big-endian**, which is the established model convention for every chip
  pointer read; no change needed, but worth a one-line note so the "high byte
  = first sample" chain is explicit end to end.
- **O-4 — Smallest Correct Change (§6.5):** modelling `volcntrld` is not
  scope creep — it is the faithful completion of the exact action ADR-0029
  deferred to this release, and it is the *smallest* change that makes D3's
  "inside the engine" claim true. It stays within the release's remit.

---

## Recommendation to Francesco

The ADR is close and its AHRM grounding is solid — D1 and D4 are exactly
right, the volume arithmetic is right, the layering is right. The one real
problem is that D2/D3 consume the raw AUDxVOL register instead of the
volume the hardware's DAC actually multiplies (the `volcntrld`-latched
value ADR-0029 parked for this release), and describe the recompute as
happening "inside the engine" at a site (`aud_vol`'s write path) that is not
inside the engine. Modelling the volume latch fixes the fidelity gap, the
recompute contradiction, and the quiescence interaction together, and keeps
the read-out genuinely additive.

**Recommended disposition:** remediate B-1 (preferably by modelling
`volcntrld`) and apply C1–C6, then re-run this Gate 2 as attempt 2 before the
amendment is carried to freeze. This review is a recommendation; approval
authority past Gate 2 is yours.
