# R0498 — Gate 0: the residual crackle is the unfiltered staircase, and the A500's own low-pass is missing

**Model in force this session: Opus 5 (1M context); the Machine Timing
design-phase pin is closed and does not apply (rule 14, recorded).**
Instruments: `releases/R0495_Demo_Audio_Gaps/tools/run_audiotap.c` (the
machine's own sample stream, no HAL), and two scratch analysers kept
outside the repository (a step/plateau scanner and a filter renderer).
Corpus: the AHRM in the admitted ADCD 2.1 rendering, mirrored locally on
2026-09-23 and swept again for this record.

## 1. What Francesco heard, and what the instrument had already excluded

Board, 2026-09-24 (`releases/R0496_Blitter_Nasty_Unit/docs/board_sitting_2026-09-24/`):
the 80–320 ms gaps are gone (R0496), and *"sento comunque ancora piccoli
scoppiettii audio, specialmente nella parte iniziale"*. He then listened to
the host rendering of the same 72 s (`run_audiotap`, which taps the machine
BEFORE any HAL) and **the same crackle is there** — and he compared the
demo on Amiberry, where the crackle exists but is *"significantly less
intrusive"*.

Excluded before this record, each by a measurement rather than an argument:

- **Not the ring, not the governor:** in the part he names the queue never
  falls below 1,823 of 4,096 pairs, `late=0`, `fifo_empty_drains=0`,
  `ratio=100` (his capture). Enlarging `ring_cap` cannot address it.
- **Not the HAL at all** — the crackle survives in a stream that never
  reaches the HAL. That also excludes, by his own evidence, the two HAL
  suspects his brief lists: the resampler's `rs_frac` phase at channel
  start and the elastic `rs_step` transitions. Both live in
  `am_audio_rpi4.c`, downstream of the tap.
- **Not clipping or wraparound:** over the 72 s the stream spans
  L −14,400…+15,680 and R −14,592…+16,256, and no step exceeds 30,000
  (a wrap would show as one).

## 2. What the stream actually is

Scanned over the tap (55,420.2 pairs/s, ADR-0046 D2's 64-colour-clock
cadence):

| quantity, t = 20–72 s | right channel | left channel |
|---|---|---|
| runs of identical consecutive pairs (the plateau) | most common **3**, then 1, 2, 4, 5 | most common **2**, then 1, 4, 3, 5 |
| steps > 4,000 | 11,272 | 2,965 |
| spacing between large steps (taps) | 4, 5, 6, then 10, 11, 12, 16, 18 | 4, 2, then 10, 6, 8, 16, 18 |
| largest step | **11,652** (−4,539 → +7,113) | 10,944 |

A plateau of 2–6 taps at 55.4 kHz is a source rate of 9–28 kHz; the
demo's channels in that window run `per` 285–570, i.e. 6.2–12.4 kHz
(the `.evt` log). The large steps are spaced at whole multiples of the
plateau — they are the **successive bytes of the instrument**, held until
the next period elapses. **None of the 66 largest right-channel steps
coincides with a DMACON, `AUDxVOL` or `AUDxPER` change** (checked against
the `.evt` log's per-change records within 60 taps before each).

So the stream is a zero-order-hold staircase of the demo's own 8-bit
sample data, which is exactly what Paula's DAC emits, and the steps are
the data's own. The model's side of it is the AHRM's own state machine:
byte selection `penhi` high-then-low (ADR-0045 D1, node00DA), volume read
LIVE and clamped by node0017's bit-6 decode (D2/D3), the sides 0,3 → left
and 1,2 → right (D4), the channel's entry arcs transcribed from the
manual's figure (ADR-0029 D2/D5, `aud_pbufld1`/`aud_dat_write_event`).
**Nothing in the activation or the volume application introduces a step
that the sample data does not contain**, which answers the brief's
suspects (A) and (B) at the source.

## 3. What is missing — and it is in the Authorized Ground Truth

**node00ED**, *Aliasing Distortion*, describing **Figure 5-5**, verbatim:

> "Aliasing distortion is eliminated when the sampling rate exceeds the
> output frequency by at least 7 KHz. This puts the beat frequency outside
> the range of the **low-pass filter**, cutting off the undesirable
> frequencies. Figure 5-5 shows a frequency domain plot of the
> **anti-aliasing low-pass filter used in the system**."

and the figure itself, transcribed from the mirror:

```
   0db |________ filter
       |        \ response
       |         \
       |          \      filter passes all frequences below about 5kHz.
 -30db |_____________\_____
                 |         |         |
                5kHz     10kHz     15kHz
```

**node00EE**, *Low-Pass Filter*:

> "The system includes a low-pass filter that eliminates aliasing
> distortion … This filter becomes active around 4 KHz and gradually
> begins to attenuate (cut off) the signal. Generally, you cannot clearly
> hear frequencies higher than 7 KHz."
> "In A2000's with 2 layer motherboards and later A500 models there is a
> control bit that allows the audio output to bypass the low pass filter.
> This control bit is the same output bit of the 8520 CIA that controls
> the brightness of the red 'power' LED (CIA A $BFE001 - Bit 1: /LED)."

**node014A** gives the bit's sense but not the bypass's: `PA1..LED*  led
light (0=bright)`.

Corpus sweep for the filter (all 745 nodes, flattened): `node00E8`
(the chapter's own index of "Limitations of the low pass filter"),
`node00ED`, `node00EE`, `node01AD` (the figure list), `node024A` (index).
Nothing else describes it; **nothing in the corpus states which polarity
of /LED bypasses**, and nothing describes a second, always-on stage.

**The model has no filter at all.** ADR-0045 deferred it in as many words
(*"(D) Apply the low-pass filter / saturation now. Rejected: the filter
(node00EE) is a later concern"*, and the Future-implications line *"The
low-pass 'LED' filter (node00EE) … remain later concerns"*). The trigger
for that deferral has now fired: a user of the machine hears the
difference, the difference is the filter's own subject (aliasing
distortion), and the corpus specifies the filter's response.

## 4. What the filter does to this stream — measured

Rendered offline over the same 72 s tap, at the tap rate, per channel:

| rendering | steps > 4,000 (R, t ≥ 20 s) | largest step |
|---|---|---|
| **as shipped, no filter** | **11,272** | **11,652** |
| one pole at 4.4 kHz | 68 | 4,631 |
| **five poles (Butterworth) at 5 kHz — Figure 5-5's own curve** | **0** | **2,748** |

Five poles is what the figure's slope states: flat to ≈ 5 kHz and −30 dB
by ≈ 10 kHz is ≈ 30 dB per octave, and one pole is 6 dB per octave. The
one-pole rendering is offered as the alternative because a first-order RC
is the cheapest shape and is what a bypassed-filter A500 is commonly said
to retain — a claim the corpus does NOT carry, which is why it is an
alternative and not a decision.

**Both renderings are in `/home/francesco/Aminds_listen/` beside the
unfiltered one** (`demo_intro_host_r0496.wav`, `demo_intro_rc4400.wav`,
`demo_intro_bw5000.wav`), outside the repository; the listening choice is
Francesco's and is the ADR's open question.

## 5. The cross-check, and what it is worth

Amiberry is an observation of another emulator — hypothesis-grade under
the 2026-09-11 admission, and admitted here only for what Francesco
heard: the same demo is *less* crackly there. That is consistent with an
output filter and with nothing else the record can name; it decides
nothing, and no Amiberry/WinUAE source is cited for a filter shape in this
record. Under §6.4 the shape comes from Figure 5-5 or it is not asserted.

## 6. Disposition

- **Not a defect in Paula's model**: §2 answers the brief's suspects (A)
  and (B) at the source; suspects (B) and (C) are HAL and excluded by the
  host evidence; suspect (D) — the missing filter — is confirmed.
- **New architecture** (Manifest §6.3): a stage that did not exist, with
  state of its own, in the machine's audio output path. **ADR-0045
  Amendment A1, PROPOSED**, with its blind Gate 2; Francesco ratifies.
- **Where it belongs is itself an architectural question** and the
  amendment argues it rather than assuming it: the filter is a property
  of the *Amiga 500*, present whatever the machine is plugged into, and
  the instrument that reproduces the crackle taps the machine — so the
  amendment puts it at the machine's audio output stage, not in Platform
  Output. Francesco's brief asked for the opposite placement; the
  amendment's Alternatives states both and says why, and the choice is
  his.
