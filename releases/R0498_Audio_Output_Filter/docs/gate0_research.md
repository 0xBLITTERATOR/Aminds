# R0498 — Gate 0: the residual crackle is the unfiltered staircase, and the A500's own low-pass is missing

**Model in force this session: Opus 5 (1M context); the Machine Timing
design-phase pin is closed and does not apply (rule 14, recorded).**
Instruments: `releases/R0495_Demo_Audio_Gaps/tools/run_audiotap.c` — which
attaches an `am_audio_sink_t` and therefore captures **the machine's
representation as mixed and point-sampled by ADR-0046 D2's tap**: the
post-mix stereo pair every 64 colour clocks, with no Raspberry Pi code in
the path (no PWM, no DMA, no ring, no resampler) — and two scratch
analysers kept outside the repository (a step/plateau scanner and a filter
renderer). *[Blind Gate 2 attempt 1, C-7: the draft said "the machine's own
sample stream, no HAL", which understates what the tap contract
contributes and overstates the independence.]*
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
| runs of identical consecutive pairs (the plateau) | most common **3**, then 2, 1, 4, 5, 6 | most common **2**, then 4, 1, 3, 5 |
| steps > 4,000 | 11,272 | 2,965 |
| spacing between large steps (taps) | 4, 5, 6, then 10, 11, 12, 16, 18 | 4, 2, then 10, 6, 8, 16, 18 |
| largest step | **11,652** (−4,539 → +7,113) | 10,944 |

A plateau of 2–6 taps at 55.4 kHz is a change rate of 9–28 kHz, and the
demo's channels in that window run `per` 285–570, i.e. 6.2–12.4 kHz each
(the `.evt` log): **the tap carries the SUM of the two channels on each
side**, so the mixed value changes about twice as often as either
channel's own period, which is the two figures' reconciliation *[Gate 2
C-7]*. The large steps are spaced at whole multiples of the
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

the figure itself, transcribed whole from the mirror (the row count is
what §3b argues from, so it is not abridged here):

```
      /|\
       |
   0db |________ filter
       |        \ response
       |         \
       |          \
       |           \      filter passes all frequences below about 5kHz.
       |            \
 -30db |_____________\_____ ___________________________________________\
                 |         |         |         |         |         |   /
                5kHz     10kHz     15kHz     20kHz     25kHz     30kHz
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

**node0117** is the corpus's own statement that this bit IS the control —
and the record's first draft missed it, citing node014A, which does not
mention the filter at all *[Gate 2 attempt 1, B-3]*:

> `PA1..LED*       led light (0=bright)/audio filter control (A500 & A2000)`

It gives the LED's sense and not the bypass's. node014A repeats only the
first half. **node00EE's own closing sentence**, which the first draft
quoted around, bears on whether anything is left in the path when the
filter is bypassed:

> "Bypassing the filter allows for improved sound in some applications,
> but **an external filter with an appropriate cutoff frequency may be
> required**."

That is the corpus arguing AGAINST a second, always-on stage: if bypassing
left one in circuit, an external filter would not be "required".

### 3a. The corpus sweep, redone (Gate 2 attempt 1, B-3)

The first draft swept only `low-pass`/`low pass`/`lowpass` and reported
five nodes. A sweep on **`filter`** over all 745 flattened nodes returns
**nine**, and three of the four it had missed bear on the decision:

| node | what it carries | disposition |
|---|---|---|
| node00ED | Figure 5-5 and the aliasing paragraph | the response; §3b re-reads the figure |
| node00EE | the filter's description and the bypass bit | the decision's main source |
| **node0117** | **`PA1..LED*  led light (0=bright)/audio filter control (A500 & A2000)`** | **C-AU1's real primary node**; the draft cited node014A, which does not mention the filter |
| **node00F0** | *"makes the most effective use of the Amiga's **7 KHz cut-off filter**"* | a textual cutoff figure, and it says 7 kHz, not 5 |
| **node00F2** | *"If the filter on the Amiga is **bypassed** and the volume is set to the maximum ($40), this feature can be used to make modulated carriers up to 1.79 MHz"* | bypass leaves the path essentially open — evidence against a second, always-on stage |
| node00E8 | the chapter index ("Limitations of the low pass filter") | index |
| node019D, node01AD, node024A | the figure list and two indexes | index |

**Still true after the redone sweep: nothing states which polarity of
/LED bypasses**, and nothing describes a second, always-on stage — and
node00EE's closing sentence and node00F2 both argue there is none.

### 3b. Figure 5-5, re-read on its own axis (Gate 2 attempt 1, B-2 — the
draft's reading was wrong)

The first draft read the figure as "flat to ≈ 5 kHz, −30 dB by ≈ 10 kHz"
and derived five poles from the implied 30 dB/octave. Calibrated from the
figure's own columns in the mirror, that is not what it shows. The tick
row's marks sit at columns 17, 27, 37 … labelled 5, 10, 15 kHz, so the
axis is **2 columns per kHz with 0 Hz at column 7** — which is exactly
where the y-axis bar sits, and the calibration is confirmed independently
by Figure 5-6's own "4kHz" marker. On that axis:

- the 0 dB flat top ends at column 15 → the response **departs 0 dB at
  ≈ 4 kHz** (node00EE: "becomes active around 4 KHz");
- the diagonal reaches the −30 dB row at column 21 → **≈ 7 kHz**, not
  10 kHz.

And the deeper point, which is the blocking one: the diagonal's run is six
columns because there are six text rows between `0db` and `-30db`. **The
slope is a typographic artifact of the ASCII grid, and −30 dB is the
plot's floor — the baseline all three of the chapter's figures sit on —
not a marked crossing.** The figure cannot bear an order or a dB/octave
figure at all.

**What the corpus therefore bears about the response**, and nothing more:
the knee is at 4–5 kHz (node00EE's "around 4 KHz"; the figure's "passes
all frequences below about 5kHz"), and it is effectively gone by 7 kHz
(node00EE's "cannot clearly hear frequencies higher than 7 KHz";
node00F0's "the Amiga's 7 KHz cut-off filter"; the figure's floor at
≈ 7 kHz). **The ORDER is not stated anywhere.**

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
| **five poles (Butterworth) at 5 kHz** | **0** | **2,748** |

These three renderings are OFFLINE and in floating point — they are the
listening material and the motivation, not the decision's arithmetic; the
shipped fixed-point filter measures 2,716 and 3,236 (the release
document). **Five poles is NOT what the figure states** — §3b — it is
Francesco's ear's choice from these three, recorded as convention C-AU2. The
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
record. Under §6.4 the shape is not asserted from a source at all: the corpus
bears a knee and a cut-off (§3b) and states no order, so the order is
convention **C-AU2**, chosen by ear.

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
