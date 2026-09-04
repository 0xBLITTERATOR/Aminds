# R0432 (Audio quiescence gate) — Gate 0 research record

**Status:** COMPLETE 2026-09-04. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Real-Time
Fidelity Recovery, RTF-3 (entry gates and decode) — its first release,
opened before the RTF-1 target session by Francesco's decision of
2026-09-04 ("Confermo": host-side design work that spends no reserve
does not wait for a measurement session; only the order and the exit
figure do). **Model in force, read from the settings files:** the
project's `.claude/settings.json` carries a `permissions` block and
nothing else; `~/.claude/settings.json` carries `"model": "opus"` and
no `fallbackModel` or `effortLevel` key — Gates 0 and 1 are therefore
configured on Opus, a Gate Model Policy rule-13 deviation recorded
under rule 14, not corrected by a re-run.

## Scope researched

What the audio state machine does while a channel is idle: the arcs
out of and within state 000, what they consume and produce, which
register writes can move a channel out of 000, and therefore under
what exact condition a channel's per-colour-clock evaluation can be
skipped with no observable difference at any instant — the
observable-equivalence argument Francesco's Prompt 3 §3.1 requires
where the absence of a gate was documented as deliberate.

## Two families of source, kept apart

- **Historical (the machine):** the AHRM — node00F2 (the state machine,
  Figure 5-8's glossary and arcs), node00E1 (stopping DMA), node0013
  (AUDxDAT), node0170 (DMACON) — and ADR-0029's Decision 2, the ratified
  binding arc table (the normative spelling of Figure 5-8 in this
  project).
- **Model (the code):** `src/machine/am_chipset.c` — `aud_tick`,
  `aud_arc`, `aud_service`, `aud_dat_write_event`, the AUDx/DMACON
  write cases; `tests/machine/test_audio_dma.c` (R0413's 230 checks).
- **Measurement (the reason):** `research/RealTime_Fidelity_Recovery/`
  — the host proxy's `NO_AUDIO` variant saves 7.00 ns/CCK of 62.77
  (11.2%) with every channel idle; R0413's release step cost +6.61
  ns/CCK. No target figure yet (RTF-1's session).

## The sweep (A-i)

Corpus: the 745-node AHRM mirror (`corpus_flat.txt`). Body-text sweep,
case-insensitive:
`AUDxON|AUDxEN|AUDxDAT|idle \(000\)|idle state|state machine|percntrld|clocked at the clock constant rate|Figure 5-8`.
**13 of 745 nodes** have hits; every one dispositioned. A-iv-quater:
Figure 5-8 is the state diagram, image-only (node02DB-family per R0413's
record, transcribed arc by arc at up to 16× there); this release relies
on ADR-0029 D2's ratified transcription and re-opens no image. A-iv-bis:
Python `re` on the flattened corpus. A-iv-ter: the absences in F-AQ5
re-checked on the flattened text.

| node | title (hits) | disposition |
|---|---|---|
| node0011 | A Register Summary Alphabetical Order (1) | CONSULTED — index |
| node0013 | A / AUDxDAT (2) | **USED** — F-AQ3 ("The processor can also write directly to this register"; "words outputted=length") — *the first form of this row quoted words not in the corpus; Gate 2 attempt 1, B-2* |
| node00D5 | 5 Audio Hardware (1) | CONSULTED — chapter contents |
| node00E0 | 5 / Playing the Waveform (1) | CONSULTED — AUDxEN starts DMA; software-side |
| node00E1 | 5 / Stopping the Audio Dma (1) | **USED** — F-AQ4 ("you can stop the channel by writing a 0 into the AUDxEN bit at any time"; a channel disabled briefly "may stay on" — the main loop's own exit arcs) |
| node00E2 | 5 / Audio Summary (1) | CONSULTED — summary |
| node00F2 | 5 / The Audio State Machine (12) | **USED** — F-AQ1, F-AQ2 |
| node0170 | 7 / DMA Control (1) | CONSULTED — AUDxEN bits 0-3 of DMACON with DMAEN (F-AG5's table, R0409) |
| node01AD | List of Figures (1) | CONSULTED — Figure 5-8 located |
| node01CE | Glossary / clock (1) | FALSE POSITIVE — "clocking state machines on Zorro II cards" (*Gate 2 attempt 1, C-7*; the same family as node0291) |
| node0245 | A Index (1) | CONSULTED — index |
| node024A | Audio Index (1) | CONSULTED — index |
| node0291 | K / Zorro II Compatibility (1) | CONSULTED — false positive ("state machine" of the bus) |

## Findings

### F-AQ1 — The machine is clocked every colour clock, and 000 is its idle state (node00F2, verbatim)

"There is one audio state machine for each channel. The machine has
eight states and is clocked at the clock constant rate (3.58 MHz NTSC).
Three of the states are basically unused and just transfer back to the
idle (000) state. One of the paths out of the idle state is designed for
interrupt-driven operation (processor provides the data), and the other
path is designed for DMA-driven operation (the "Agnus" special chip
provides the data)."

The model honours "clocked at the clock constant rate" by evaluating
every channel's arc every colour clock (`aud_tick`, whose comment
records the absence of a gate as deliberate: "AUDxON is a PER-CHANNEL
condition on the arcs themselves … not a freeze switch like SPREN. A
channel whose DMA is turned off in mid-output stays in the main loop
until its own exit arc fires"). A gate must keep that true of every
channel NOT in 000; this release touches only channels IN 000.

### F-AQ2 — What state 000 does per clock, and its two exits (ADR-0029 D2's binding table, ratified)

| arc | cause | actions |
|---|---|---|
| 000 self | — | [percntrld] |
| 000→001 | (AUDxON) | [lencntrld, AUDxDR, dmasen, percntrld] |
| 000→010 | (AUDxDAT-write · /AUDxON · /AUDxIP) | [volcntrld, percntrld, pbufld1, AUDxIR] |

So while a channel sits in 000: (i) the ONLY per-clock action is
`percntrld` — `aud_percnt := aud_per`; (ii) the only two causes that
leave 000 are AUDxON becoming true (a DMACON write — `aud_on` is
`DMAEN & AUDxEN`, node0170) and a write to AUDxDAT with DMA off and no
interrupt pending. Both are register writes; neither is a function of
time. The model matches: `aud_arc`'s IDLE case does exactly
`aud_percnt = aud_per` when `!on` and takes 000→001 when `on`;
`aud_dat_write_event` takes 000→010 inside the AUDxDAT write itself,
before any tick, and otherwise sets `aud_datpend`.

### F-AQ3 — Direct mode is write-driven (node0013 and node00F2, verbatim — re-sourced at Gate 2 attempt 1, B-2)

*The first form of this finding quoted node0013 with words that are not
in the corpus ("starts the state machine", "7 bits plus sign",
"modulate the audio", "DMA data register") — a §6.4 failure, found by
the blind reviewer's string match; the blast radius was this heading
and one sentence of the dependency analysis, both replaced. The
quotations below are string-matched against the flattened corpus.*

node0013: "This register is the audio channel x (x=0,1,2,3) DMA data
buffer. It contains 2 bytes of data that are each 2's complement and
are outputted sequentially (with digital-to-analog conversion) to the
audio output pins. (LSB = 3 MV) The DMA controller automatically
transfers data to this register from RAM. The processor can also write
directly to this register."

node00F2: "In interrupt-driven operation, transfer to the main loop
(states 010 and 011) occurs immediately after data is written by the
processor."

So the interrupt-driven path's entry is the processor's write. In the
model it is the write handler's `aud_dat_write_event`, which is why a
gate over the TICK cannot miss it.

### F-AQ4 — DMA off is honoured by the main loop's own arcs (node00E1, verbatim)

"You can stop the channel by writing a 0 into the AUDxEN bit at any
time. However, you cannot resume the output at the same point in the
waveform by just writing a 1 in the bit again. … If the channel is
disabled for a very short time (less than two sampling periods) it may
stay on and thus continue from where it left off." — the reason
`aud_tick` has no freeze switch, and the reason a gate keyed on "state
== 000" (not on DMAEN) preserves it: a channel in 010/011 with DMA
off is not idle and keeps running its arcs to its own exit.

### F-AQ5 — What the corpus does NOT say (A-v)

(a) Nothing about the cost or the "reality" of the idle self-arc's
reload — `percntrld` in 000 is the figure's own annotation; the model
performs it every clock. (b) Whether ADKCON writes (attach bits) affect
a channel in 000: the arcs say no — AUDxAP/AUDxAV appear only on the
main-loop arcs and in the attach delivery; the model reads `aud_ap` /
`aud_av` at four sites, all outside a channel's own IDLE arc, and the
CONSEQUENCE of an attach bit for a quiescent channel is a write to its
PER/VOL latch that arrives through `am_chipset_custom_write` (*Gate 2
attempt 1, C-6*: node00F2's glossary — percntrld "can also be written
by attach mode").
(c) Whether INTREQ writes affect a channel in 000: AUDxIP appears only
as a gate on the direct-mode entry (write-triggered) and on the
main-loop exits; the model reads `aud_ip` only there. Re-checked on the
flattened corpus: no other cause on any arc out of 000.

### F-AQ6 — The observable-equivalence argument, from the above

Define a channel **quiescent** iff `aud_state[x] == IDLE`, `!aud_on(x)`
**and `aud_percnt[x] == aud_per[x]`** (the third term added at Gate 2
attempt 1, B-1: the exit arcs into 000 carry no actions, so a channel
enters 000 with a stale period counter — 1 at perfin — and the idle
self-arc's reload on the next clock is not a no-op). For a quiescent channel, one colour clock of the ungated
model does: `aud_service` → returns at once (`aud_dr == 0 || !aud_on`;
the second holds); `aud_arc` → the IDLE case with `!on` → `aud_percnt =
aud_per`. It sets no `changed`, touches no other field, makes no bus
cycle. Therefore skipping a quiescent channel's evaluation changes
machine state only if `aud_percnt` and `aud_per` could differ — and
they can differ only after a write to AUDxPER (the reload happens at
the NEXT tick in the ungated model). The exact rule: **a channel's
quiescence is invalidated by any write to DMACON or to any of its six
AUDx registers; the next colour clock's arc runs once and re-derives it
(the IDLE case performs the `percntrld` it would have performed
anyway).** Between writes, `aud_percnt == aud_per` holds in both
models; at the instant after a write, both models carry the stale value
until the next tick; at that tick both reload. Equivalence holds at
every instant, and no new convention is needed (*Gate 2 attempt 1,
C-8* removed a comparison with C-CX3; *B-1* added the term the argument
was missing — the equality `aud_percnt == aud_per` is part of the
predicate, because the exit arcs into 000 leave it false for one
clock).

## Family B

One source family speaks (the state diagram, via ADR-0029's ratified
transcription); the code is its model; the measurement is the reason.
No conflict.

## Conventions

None proposed. The gate is an equivalence, argued in F-AQ6 and to be
proven at Gate 3/4 by the audio-state golden (below), not a convention
over a silence.

## Dependency analysis — model policy

The change is inside one engine's per-CCK evaluation and amends
ADR-0029's recorded "no enable gate" reasoning in place; it introduces
no CPU state and no new bus participant. It is, however, the first
release under the fidelity-recovery Roadmap whose whole content is an
observable-equivalence claim about a ratified engine — the class
Francesco's Prompt 3 §3.1 made a Gate 2 obligation. **Opus for Gates 2
and 3**, decided once here.

## What the ADR must decide

D1 the quiescence mask (`aud_quiet` u8, bit x per channel — a derived
cache inside `am_chipset_t`, always equal to its definition; reset
0x0F); D2 the invalidation sites (DMACON write; the six AUDx registers'
writes; every arc's exit re-derives its own bit; reset); D3 the tick
(`if (aud_quiet == 0x0F) return;` then per-channel skip); D4 the proof
instrument — **the audio-state golden**: per-colour-clock snapshots of
the fourteen audio fields × 4 plus `intreq`'s audio bits and DMACON,
generated by a test from the PRE-R0432 build (main at b27d9f4) over the
R0413 suite's scenarios and node02D9's sinewave listing, committed, and
reproduced byte-identically by the post-R0432 build; plus the R0396
per-cycle trace over one PAL frame with one channel playing, at two
offsets; plus the R0413 suite unchanged and green; D5 bounds and
obligations (incl. the invariant check `aud_quiet_x == (state == IDLE
&& !on)` asserted at every colour clock of the new suite's scenarios,
the host `timed68k` figure before/after, and the target measurement
handed to RTF-3's shared campaign).
