# R0437 — Deep investigation: when is AUDxVOL sampled for the DAC? (Gate 2 attempt 2, B-2)

**Agent:** `gate-deep-investigation`. **Model actually in force:** Fable 5.1
(`claude-fable-5-1`), the subagent's frontmatter model — no fallback occurred.
**Effort:** no `effortLevel` key was found by grep in either
`.claude/settings.json` or `~/.claude/settings.json` as read this session, so
Max effort is *not confirmable from the settings files*; recorded rather than
assumed (§7.2). R0437 belongs to the Custom Chipset milestone, not the Machine
Timing design phase, so the Fable/Max override does not apply here anyway.
**Date:** 2026-09-05. **Scope:** one bounded question; no code, ADR or spec
edited. This file is input to ADR-0045 attempt 3, not a replacement for it.

## 1. The question

During continuous DMA playback (steady loop 010↔011, never passing 101 again),
does a write to AUDxVOL take effect — and when? Figure 5-8 prints `volcntrld`
only on the two entry arcs (101→010, 000→010), which ADR-0029's binding table
transcribes faithfully; yet Amiga music applies volume envelopes by writing
AUDxVOL every frame without restarting DMA. ADR-0045 attempt 2 resolved the
tension by asserting `volcntrld` on 011→010 too, citing ADR-0029's table for
it — a citation the reviewer correctly found false (B-2).

## 2. Primary-source evidence (Manifest §4.3.1 order)

### 2.1 AHRM Figure 5-8 itself (image `node02DC.gif`, 1216×990, read at native resolution)

Re-derived from the picture, not the prose. `volcntrld` is printed on exactly
two arcs:

- 101→010: `[volcntrld, percntrld, pbufld1, AUDxDR if napnav]`
- 000→010: `(AUDxDAT · /AUDxON · /AUDxIP)` … `[volcntrld, percntrld, pbufld1, AUDxIR]`

The steady 011→010 arc carries `[pbufld, AUDxDR if (AUDxON & napnav),
percntrld]`, the `[lencntrld if …, lencount if …, intreq2 if …]` bracket and
the `AUDxIR if …` bracket — **no `volcntrld`**. ADR-0029's arc table (F-6) is
correct and needs no amendment. (Limit: no image-crop tooling exists in this
environment — no PIL/ImageMagick — so this is a native-resolution read; the
labels were legible and agree with ADR-0029's two recorded 16× reads.)

### 2.2 AHRM node00F2, "The Audio State Machine" — the glossary

- `volcntrld` — "Reload **volume counter** from back-up latch."
- `AUDxAV` — "Attach volume. Send data to **volume latch** of next channel
  instead of to D->A converter."
- The machine "is clocked at the clock constant rate (3.58 MHz NTSC)."
- The glossary defines `percntrld/percount/perfin` and
  `lencntrld/lencount/lenfin`, but for volume **only `volcntrld`**: there is no
  `volcount` and no `volfin`. The volume counter is therefore not stepped by
  state-machine actions and never "finishes" in a way the machine branches on.

Two distinct objects appear in the manual's own vocabulary: the **volume
latch** (the AUDxVOL back-up latch — the register the program and attach mode
write) and the **volume counter** (an internal counter that `volcntrld`
reloads). They are not the same thing, and this is the crux.

### 2.3 AHRM Appendix A, node0017, `AUDxVOL` — the decisive entry

> Bits 6,5,4,3,2,1,0 specify 65 linear volume levels as shown below.
> 06 — **Forces volume to max (64 ones, no zeros)**
> 05-00 — **Sets one of 64 levels (000000 = no output; 111111 = 63 1s, one 0)**

The AHRM describes each volume level as a pattern of **ones and zeros out of
64** — i.e. the volume is realised as a duty cycle: the DAC output is enabled
("1") for `volume` slots out of every 64 and disabled ("0") for the rest, with
64 being the special "always on" case. This is the AHRM's own statement of the
mechanism the glossary's "volume counter" serves: a 6-bit counter running at
the colour clock defines a 64-slot raster, and the DAC is gated by comparing
the raster position against the volume latch. (The comparator itself is not
spelled out anywhere in the AHRM — see §5, residual R1 — but the ones/zeros
text plus the glossary's counter/latch distinction is the primary evidence.)

### 2.4 AHRM node00E7, "Modulating Sound" — attach volume during steady playback

"The data words from the modulator channel are written into the corresponding
registers of the modulated channel each time the period register of the
modulator channel times out." Amplitude modulation "is often used to produce
vibrato or **tremolo** effects." The modulated channel is in continuous DMA
playback; nothing in Figure 5-8 fires `volcntrld` on the *modulated* channel
when the *modulator* delivers a word (the delivery goes to the "volume latch of
next channel", glossary `AUDxAV`). For the manual's own tremolo to exist, the
DAC's effective volume must follow the volume latch **without** a `volcntrld`
event. The figure and the tremolo are consistent only if the volume VALUE is
read live from the latch — which is exactly what §2.3's mechanism does.

### 2.5 AHRM node00DC / node00F1 — value semantics (unchanged)

65 levels, 64..0, linear in amplitude (Table 5-2: 32 → −6 dB, 16 → −12 dB).
Nothing about latching cadence. Silent on the question at hand.

### 2.6 RKM Devices (priority 2), audio.device, node0035 `ADCMD_PERVOL`

> "ADCMD_PERVOL lets you change the volume and period of a CMD_WRITE that is
> **in progress**. The change can take place **immediately** or you can set
> the ADIOF_SYNCCYCLE flag to have the change occur at the end of the cycle.
> This is useful to produce vibratos, glissandos, tremolos, and **volume
> envelopes** in music."

node0033 (`CMD_WRITE`) separately provides `ADIOF_PERVOL` to set volume/period
*at the start* of a sound. audio.device implements the "immediately" case by
writing AUDxVOL under running DMA; the "end of cycle" variant is a software
wait, which only makes sense if the hardware applies the write sooner than a
waveform cycle. **This is Commodore's own statement, in a §4.3.1 source, that
a mid-playback AUDxVOL write takes effect without a DMA restart.**

### 2.7 MC68000 PRM

Not applicable (no CPU semantics involved).

## 3. Secondary corroboration (labelled; reliability evaluated before use)

- **Henryk Richter, "Amiga Paula vs. System Theory (Dear Paula)"**, Univ. of
  Rostock, `bax.comlab.uni-rostock.de/dl/Paula_SystemTheoretic.pdf` — HIGH
  reliability for the raster: oscilloscope measurements on the author's own
  A4000 and A1200 (Fig. 1, 3, 6). §2.1: "The volume levels 0…63 will force the
  DAC into a periodic approximation mode … the DAC works in a raster of pulse
  sequences being 64 ticks … apart. The maximum volume level 64 disables the
  fixed DAC sampling raster." §2.4: "It establishes the aforementioned raster
  of T = 64/3579545 s in which it will perform an operation cycle similar to a
  PWM. Within each cycle, an impulse is generated which will be canceled out by
  a negative impulse of the same amplitude after a number of time steps
  corresponding to the volume setting, i.e. T_v = v/3579545 s with v ∈
  [1…63]." Fig. 6: 500 Hz square at volumes 16/32/48 vs 64, measured at
  Paula's pins. The author states Paula's internal schematics are not public
  and reasons from signal observation — honest about the same limit we have.
  (He cites Toni Wilen for a 45° phase note between same-side channels; that
  detail is not relied on here.)
- **Linus Åkesson, "The Paulimba" (2023)**, `linusakesson.net/music/paulimba`
  — MEDIUM-HIGH: practitioner text tied to a hardware-verified instrument,
  self-labelled "an oversimplification": "Paula lets us set the volume
  independently for each channel, from 0 to 64, and we can even change it
  while the sample is playing … updating the volume register as we go …
  Paula increments a 6-bit counter on every clock cycle … as long as the
  counter is less than the specified volume level, sound is emitted. Since
  the 6-bit counter wraps around every 64 cycles, the sound is effectively
  resampled at 1/64 of the Paula clock frequency, about 55.42 kHz." Volume 64
  bypasses the resampling.
- **0xABADCAFE/paula-hdr README** — LOW (real-Paula validation marked "todo");
  used only as an independent restatement of the same counter-compare model.
- **Emu68 (michalsc/Emu68)** — checked via the GitHub tree API (396 entries):
  it is a 68k JIT with no Paula/Agnus/Denise model (`src/M68k_*.c`, no
  chipset files); the chipset is real hardware on PiStorm. **Not applicable**
  to this question; recorded so it is not assumed to have been consulted.
- **WinUAE** — not consulted, per instruction.

All secondary sources agree with each other and with §2.3/§2.6; none
contradicts the AHRM. None resolves the exact sub-raster latency (§5, R2).

## 4. Reconciliation: why Figure 5-8 and volume envelopes are both true

`volcntrld` does **not** copy the volume VALUE into a DAC-side register. It
(re)starts the 6-bit **volume counter** — the phase of the 64-slot raster —
when the channel enters the main loop (DMA start via 101→010, direct mode via
000→010), aligning the raster to the first sample. In the steady loop nothing
reloads it: the counter free-runs modulo 64 at the colour clock (which is
exactly why Åkesson's "choose a period that is a multiple of 64" advice and
Richter's fixed 55.4 kHz raster make sense — the raster is phase-locked at
channel start and then runs on its own). The volume VALUE is never latched by
the state machine at all: it is the AUDxVOL back-up latch ("volume latch"),
read live by the gate comparison in every raster cycle.

So: the figure is right (`volcntrld` on entry arcs only — it is a phase
reset), the envelope behaviour is right (the value is live), ADR-0029's table
is right, and the Gate 2 reviewer's step "`volcntrld` is simply reload the
DAC-side volume from the back-up latch" is the one inference that does not
hold — the counter is a counter, not a value copy, and it has no `volcount`
because its counting is not a state-machine action.

Consequences for the write's visibility: a mid-playback AUDxVOL write (or an
attach-volume delivery) changes the duty cycle within at most one raster
cycle — **≤ 64 CCK ≈ 18 µs** — i.e. **sub-sample** (the minimum period is
123/124 CCK per byte, ≥ 246 CCK per word). It is not "at the next word
boundary" (attempt 2's model, up to ~a word late and blind to the second
byte of a word) and not "at DMA restart" (attempt 2's reading of the figure).
Whether the write lands in the current raster cycle or the next one is below
every source in hand (R2) and below R0437's per-sample granularity.

## 5. Residuals (honest, §6.4) — each with owner and reopening trigger

- **R1 — comparator vs. down-counter.** The AHRM says "reload volume counter
  from back-up latch" and "64 ones, no zeros"; it does not say whether the
  counter is a free-running up-counter compared against the latch (Åkesson's
  description) or a down-counter loaded with the volume each raster cycle.
  Both give identical duty cycles and identical sub-sample visibility of a
  write; the difference is unobservable at R0437's granularity. *Hypothesis
  adopted for documentation only:* free-running counter + live compare.
  Owner: the release that first models the 64-CCK raster (the audible-output /
  filter release, node00EE). Trigger: a CCK-resolution capture on real
  hardware or die-level Paula documentation.
- **R2 — exact sub-raster latency (0–64 CCK)** of an AUDxVOL write. No source
  states it. Owner/trigger: as R1. Irrelevant to any R0437 observable.
- **R3 — volume application while idle (state 000).** Under the live-value
  model a stopped channel's held DAC byte is still gated by AUDxVOL (this is
  the mechanism behind the universal tracker practice of silencing a channel
  by writing volume 0 without touching DMA, and behind the DC "click" when DMA
  is disabled on a non-zero byte). The AHRM does not state it; it follows
  from §2.3's gate being independent of the state machine. Marked as
  secondary-corroborated practice, not AHRM text. Owner: R0437's Gate 4 may
  choose to test it as a documented convention; trigger: hardware evidence.
- **R4 — the 55.4 kHz raster is itself audible** (Richter §2.1: volumes < 64
  resample the DAC to 55.42 kHz, an intermodulation source; volume 64 does
  not). Not a R0437 concern (R0437 produces per-sample values, not a
  waveform), but a Historical Fidelity item the audible-output release must
  own explicitly rather than inherit silently. Owner: that release; trigger:
  its Gate 0.
- **R5 — same-side channel pairs share one DAC** (Richter §4, crediting
  Wilen's measurements). Out of R0437's scope; noted for the mixing release
  so it is not rediscovered.

## 6. Recommendation for ADR-0045 D2/D3

**Adopt (a): the DAC multiply uses the live AUDxVOL back-up latch (`aud_vol`,
decoded to 0..64) at every point where a channel's output sample is
produced.** Drop the `aud_volcnt` value latch of attempt 2; do not add
`volcntrld` to 011→010; do not defer the write to a word boundary.

- **Not (b)** (value latched at entry arcs only): contradicts RKM node0035,
  AHRM node00E7's tremolo, and every secondary source.
- **Not (c)** (value reloaded per word at 011→010): requires amending a
  correct ratified table, and is itself unfaithful — the hardware applies the
  write within ≤ 64 CCK, before the next byte, let alone the next word.

Two implementation shapes satisfy (a); either is acceptable, the first is
smaller:

- **(a1) — recommended.** Store per channel only the currently selected
  signed byte (`penhi ? high : low`, updated at `pbufld1` and at the 010→011
  flip, exactly C1's two instants). Compute `signed_byte × volume(aud_vol)`
  in the accessor `am_chipset_audio_output()` (or wherever the sample is
  consumed). The volume is then always live with zero extra recompute sites;
  a quiescent channel holds its **byte** (the faithful sample-and-hold) while
  its volume still tracks the register (R3). `volcntrld` stays a marked no-op
  on its two entry arcs — the existing "no volume counter exists" comments
  remain literally true (the counter models the raster phase, which R0437
  does not represent) and should say so.
- **(a2)** Keep a stored `aud_output` product, recomputed at C1's two arc
  instants **and** whenever `aud_vol` changes (the AUDxVOL write path and the
  attach-volume delivery into the next channel). Same observable; more sites;
  attempt 2's sentence "not recomputed on the AUDxVOL write path … so a write
  mid-word does not disturb the current sample" must be reversed either way —
  on hardware a mid-word write **does** change the current sample's amplitude.

**Authority implication.** Option (a) requires **no amendment to ADR-0029's
binding arc table**: `volcntrld` remains on 101→010 and 000→010 exactly as
ratified; only its *meaning* gains a documented note (raster-phase reset, no
R0437 observable), which is annotation, not amendment. The changes fall
inside ADR-0045 — a draft ADR still in its own Gate 2 loop — so they are
absorbed by attempt 3 and covered by Francesco's ratification of ADR-0045
itself; nothing already ratified is reopened. D2's false citation must be
removed regardless. This is a narrow implementation question, **not**
architecturally significant: no hand-back to Gate 2 for ADR-0029 is needed.

**Suggested Gate 4 witness** (for the release's owner to adopt or not): during
a steady DMA loop, write AUDxVOL between two arc instants and assert the
accessor's value changes before the next `pbufld1`/`penhi` instant (a1) or at
the write (a2); and the attach-volume case, where the modulator's delivery
changes the modulated channel's output without any arc of the modulated
channel firing (node00E7).

## 7. Sources consulted (all fetched this session)

AHRM (ADCD 2.1 web edition, `amigadev.elowar.com/read/ADCD_2.1/Hardware_Manual_guide/`):
node00F2 (state machine + glossary), node02DC.gif (Figure 5-8), node0017
(AUDxVOL), node0013 (AUDxDAT), node00DC, node00E7, node00D7, node00E0,
node00EF, node00F1. RKM Devices (`…/Devices_Manual_guide/`): node0033
(CMD_WRITE), node0034 (ADCMD_FINISH), node0035 (ADCMD_PERVOL). Secondary:
Richter (PDF, crude text extraction — no PDF tooling installed; quotations
checked against two independent extractions of the same passages), Åkesson
(Paulimba), paula-hdr README, Emu68 tree via GitHub API. Project artefacts:
`docs/adr/0029-audio-dma.md` (arc table, D4), `docs/adr/0045-paula-audio-output.md`
(D2/D3), `releases/R0437_Audio_Output_Representation/docs/gate2_review_attempt2.md`
(B-2), `src/machine/am_chipset.c` (`aud_pbufld1`, the marked `volcntrld` sites,
the AUDxVOL store).
