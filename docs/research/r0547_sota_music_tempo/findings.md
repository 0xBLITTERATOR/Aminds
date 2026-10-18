# R0547 — Research: *State of the Art*, the music ends before the picture — findings

**Research record (Roadmap v2.1 §6): no Gates, no Freeze, may be discarded. No `src/` change, no ADR, no Manifest or Roadmap edit.** Opened 2026-10-18 on the register row **R-SOTA-MUSIC-END** (`COMPONENTS_ON_CORES_MILESTONE_STATE.md`). Host only; the board was not touched.

Model and effort as the settings show them: this ran on **Sonnet 5.5** (`claude-sonnet-5-5`); `.claude/settings.json` carries a `permissions` block only, so no effort level is configured by any file I read and I claim none. No fallback was observed.

## 1. The trigger, verbatim (Francesco)

- "ok io ho notato un altro preblema reale sulla demo, l'audio termina molto prima del video. Su un A500 reale o su Amiberry l'audio termina in contemporanea con la ballesiona si sfondo bianco."
- Which kernel: "Tutti gli ultimi kernel".
- "Amiberry: 4:10,15 / Aminds: 4:06,51". "Ho cronometrato per entrambi dal primo frame dopo la scharmata bianca: quando si intravede una mano muoversi." "non sono sicuro ma forse alla fine accelera…".
- **Clarification, received during this research:** "una precisazione su AMiberry la musica finisce contemporanemente a quando la ballerina su sfondo bianco scompare dalla scena e si vedono i titoli di coda su sfondo bianco."

So on Amiberry the music ends when the dancer on the white background leaves and the credits on white appear (not at the first white page, as the first sentence could be read). 250.15 s (Amiberry) and 246.51 s (Aminds); difference 3.64 s = 1.45 %.

## 2. Method

- Machine: the shipped scanline machine at `main` `c5cf1ee6` (`refexport_new`, serial schedule) **and** the Frozen Reference (`refexport`), both built fresh from the tree into scratch. *State of the Art*, 12,800 fields, ROM and ADF read in place (ROM sha256 `ee05862d…ca53`, ADF sha256 `6eb968f6…d703`). The two runs' F lines equal `golden/state_of_the_art/manifest.txt` and the raw audio files are `cmp`-identical, so **what follows is the Reference's behaviour at ε = 0, and the board's**.
- Instrument: a **scratch copy** of `tools/refexport/refexport.c` with a trace hook (diff in `evidence/refexport_trace.diff`; nothing of it enters `src/` or `tools/`). It logs, from the machine's own state: CIA timer latches and control bits, CIA ICR masks, INTENA, DMACON/ADKCON, AUDxPER/AUDxVOL changes with the 68000's PC and SR, INTREQ rises, B/A timer underflows, drive motor/cylinder/disk-DMA per field. Its run reproduced the golden total hash (`c386ee166e60c529`), so the hook does not disturb the machine.
- Frames: `--frames` PPM dumps (every 10 fields for the run, every field for 11,700–12,799); a pure-Python classifier of white and black pixel fractions. I cannot see images in this session; nothing below is a visual judgement, only pixel fractions.
- Audio: the raw s16 tap file cut per field by the manifest's sample counts; "music end" = the last field with any non-zero sample (the audio DMA bits stay on until the white page and prove nothing).
- Seconds: fields × 19,967 µs (`AM_KS_FIELD_US`, = 70,824 CCK / 3,546,895 Hz, `src/hal/rpi4/main.c`). The governor holds ratio 100, so machine time is wall time.

## 3. The numbers (machine fields; seconds at 19,967 µs)

| event | field | s | how |
|---|---|---|---|
| white page (full white, 0.996 of pixels) | 110–240 | 2.2–4.8 | frame dump |
| white page fades to the navy field | 240–310 | 4.8–6.2 | white fraction 0.99 → 0.48 → 0 |
| static navy field (the opening scene's first part) | ≈350–640 | | the picture hash does not change |
| first strong change of the opening scene (a hand?) | ≈640–650 | ≈12.9 | pixel statistics only |
| **start of his timing, implied** | **≈263–266** | **≈5.3** | from his 246.51 s and the music end below: 12,609 − 246.51 / 0.019967 = 263; i.e. inside the fade, not at the first strong change |
| first sound (looped sample, volume steps, level-3 code in the demo's own loader area `$C02xxx`) | 437 | 8.7 | audio per field |
| **music start** (the tune: CIA-B timer A runs continuous, first note writes) | **2381 (CIA), 2387–2390 (first loud)** | 47.5–47.7 | trace; audio |
| tempo ramp starts (latch 13,334 → …) | 11,797 | 235.5 | trace |
| dancer on the white background first appears | 11,775–11,780 | 235.1 | white fraction ≥ 0.2 with dark ≥ 0.4 |
| **music end** (last audible, max > 200) / last non-zero sample | **12,609 / 12,612** | **251.8** | audio per field; fades 12,600–12,612, silence from 12,613 |
| **dancer leaves; fully white page** | **12,769 (0.906) – 12,770 (0.996)** | **255.0** | white fraction |
| credits on white (0.648 white) | 12,777 | 255.1 | white fraction |
| text/credit area fully drawn | 12,790 | 255.4 | dark fraction 0.32 |

Between 11,776 and 12,768 the dancer scene shows a 4-field cycle: two fields with the figure on white (white ≈ 0.46, dark ≈ 0.43), two fields all black. That is in the machine's output on every run (the Reference too); whether the real machine flickers so is not decided here.

**Against his seconds.** On Aminds, 246.51 s = 12,346 fields from his start; that start is 263 only if his end is the music's last audible field. The picture's end (the dancer leaving, 12,770) is then 12,507 fields from the same start = **249.73 s**; at a display of exactly 20.000 ms a field that is 250.14 s. **His Amiberry figure, 250.15 s, equals the machine's picture interval to 0.4 s** (that 0.4 s is the 50.08 Hz against 50.00 Hz difference the coordinator computed, 12,507 × 0.033 ms). So: **the picture agrees between the two machines; the music does not.** On Aminds the music ends 158 fields (3.15 s) before the picture's end; on Amiberry he says they coincide. 3.64 s against 3.15 s: the 0.5 s is inside the hand-timing error (his own "non sono sicuro"; the start was read on a fade, and a stopwatch has ≈ 0.3–0.5 s of reaction).

## 4. What paces the music (Q3)

Read from the machine's register state in the run:

1. **The tune is paced by CIA-B timer A, interrupt level 6 (EXTER, INTREQ bit 13), not by the vertical blank.** From field 2381 CIA-B TA is in continuous mode (CRA `$01`; ICR mask `$01` on CIA-B). Every AUDxPER/AUDxVOL write of the tune (over 11,000 writes) is made by code at `$0012xx–$0019xx` with SR = `$2600`/`$2604`/`$2614`: supervisor, interrupt mask 6, i.e. inside the level-6 handler. B.TA underflows: 1,062–1,063 per 1,000 fields (= 14,164.8 E cycles a field / 13,335) and the INTREQ-13 rises equal the underflows per thousand fields (1,062 and 1,062; 10,983 underflows over 2,382–12,612).
2. **The latch is a ProTracker-style tempo.** `evidence/latch_timeline_base.txt`: latch `$376B` = 14,187 (709,379 / 14,188 = **49.999 Hz**, i.e. 1,773,447 / 14,187 = 125.0 "BPM") at 2381, `$3416` = 13,334 (**53.20 Hz**, 133 BPM) from 2387, then from field **11,797** a staircase down to `$2846` = 10,310 (**68.80 Hz**, 172 BPM) at 12,523 and a last write at 12,591. **So the tune does accelerate at the end, by +29 % (53.2 → 68.8 Hz), by the module's own tempo commands** — his "forse alla fine accelera" is right. [The BPM reading is an inference from the constant 1,773,447 = 2.5 × 709,379; it is not a citation.]
3. Before the tune (fields 437–≈1,600) a different, **level-3 (SR `$2300`), vertical-blank** code in the loader area `$C02xxx` varies volumes and one period of a looped sample: R0507 (`R0507_Blitter_Idle_Cycles.md`, "The mechanism") already recorded that the level-3 handler plays the music of the opening scene. It is not the tune of the end.
4. CIA-B TA before 2381 is the loader's/Kickstart's one-shot (CRA `$08/$09`, 3,402 toggles), unrelated.

**The tune's length is fixed by the E clock.** Start (CIA) 2381, last note 12,612: **10,231 fields = 204.3 s** (10,983 timer ticks). In the experiment of §6 it stays 10,211–10,213 fields while the start moves by ≈ 50 and 80 fields: the song's length does not depend on the 68000's or the blitter's speed; where it **starts** depends on the picture's script (it starts at the first dancer scene).

## 5. Expected tempo on real PAL hardware (Q4) — sources

[ATGT = the Amiga Hardware Reference Manual, Amiga Developer CD 2.1 HTML export read at `/home/francesco/ahrm_adcd21/`; sections named by their title and node file.]

- **E clock = 1/10 of the CPU clock, "0.709379 MHz for PAL"**: AHRM Appendix F, "Interface Signals / Clock input" (`node014D`); and the register list of Appendix F, "8520 Complex Interface Adapters" (`node012E`: "CIAB timer A low byte (.715909 Mhz NTSC; .709379 Mhz PAL)"). Both CIAs' timers are clocked by it ("Interval Timers (Timer A, B)", `node0133`; "Input Modes", `node0139`: the latch is reloaded on every underflow).
- **Colour clock "PAL — 3,546,895 Hz"**; PAL fields **312, then 313 lines** when interlaced: AHRM Chapter 2, "The WAIT Instruction / Vertical Beam Position" (`node004D`). **"In PAL, they [the lines] are all 227 [colour clocks] long"**: "The WAIT Instruction / Horizontal Beam Position" (`node004C`). (`node012B` and `node00A6` say "227.5" as the display's average; `node004C` itself reconciles the two.)
- Derived [computed]: E tick = 5 CCK. One non-interlaced PAL field = 312 × 227 = **70,824 CCK = 14,164.8 E = 19,967.9 µs = 50.080 Hz** (the machine's `AM_TIMING_CCK_PER_FRAME_PAL`). Timer period = (latch + 1) E cycles on this model (the manual says "the countdown value which must be counted before … underflow", `node0133`, and does not print "+ 1"; a ±1 E error is 0.007 % and does not matter below). **Expected tempo:** 49.999 Hz / 53.197 Hz / 68.798 Hz for the three latches above, in absolute seconds, on every PAL A500. The song's length: ≈ 204.3 s, independent of the picture.
- The picture, in contrast, runs in fields: its length in seconds depends on the field length (50.08 Hz for 312 lines; 49.92 Hz for 313; 49.97 Hz for 312 × 227.5) **and** on the 68000 and blitter speed (the script is counted in vertical blanks and in drawing steps; see R0506/R0507).
- Hypothesis-grade only (R0507's pinned commits, not re-read here): WinUAE `975a167c`, vAmiga `7ae95310`. Amiberry is WinUAE-derived and counts as the same class. No new reading of either was made.

## 6. Is 1.45 % explained? (Q5)

Candidate by candidate:

- **312 against 313 lines.** Cannot explain it, and goes the wrong way: every longer field (313, 227.5) makes the **picture** longer in seconds, and the music does not change. The Amiberry-versus-Aminds 0.4 s above is this effect and it separates them in the direction of a larger gap on Amiberry, not zero.
- **E clock / CIA rate.** Not on the host: the tune's length is 10,231 fields = 204.3 s = 10,983 ticks × the latch periods, exact to ≈ 0.01 % (the machine's CCK is the master and the CIA counts E = CCK/5). An Amiberry whose E clock is 1.5 % off would need a defect there; not shown, not excluded.
- **Disk-loading time inside the interval.** The drive's motor is on for 10,024 of 12,800 fields and disk DMA is active in 2,258 of them, **1,119 after the tune starts** (the demo streams while it plays). Loading is therefore inside the interval, and it takes the same machine time on every run of this model; whether Amiberry's floppy is faster (turbo) is not known. A faster drive would shorten the picture and **not** the tune; it would move the gap the right way, but it would also move the picture's end on Amiberry by the same seconds, and the picture's end agrees (249.7 against 250.15). Not excluded, not supported.
- **The 68000 / blitter speed (found, with an experiment).** R0507 left two experimental rules, closed at Gate 0 and never ratified: **rule 1** a blitter idle entry does not claim the slot (WinUAE `blitter.cpp:139`, vAmiga `SlowBlitter.cpp:1105`), **rule 2** fill, D without C, one more idle cycle. Applied in scratch to the shipped machine (`releases/R0507_Blitter_Idle_Cycles/docs/experiment_idle_and_fill_cycles.patch`, applied with offsets; nothing in the tree), the same run gives (`evidence/variants_summary.txt`):

| machine | tune starts | music end (last non-zero) | end page | page − music end | picture, tune start → page |
|---|---|---|---|---|---|
| shipped = Reference | 2381 | 12,612 | 12,770 | **+158 fields = 3.15 s** | 207.4 s |
| rule 1 | 2330 | 12,561 | 12,564 | **+3 fields = 0.06 s** | 204.3 s |
| rules 1 + 2 | 2299 | cut at 12,488 | 12,488 | 0 (the page comes first; the tune is cut, last latch write 12,476) | 203.4 s |

  The tune is 204.3 s in all three; the picture, from the tune's start to the end page, is 207.4 s on the shipped machine and 204.3 s with rule 1. **With rule 1 the music ends with the white page, as on Amiberry and (his words) on a real A500; with the shipped C-BL1/C-BL19 it ends 3.15 s before.** This is the first measurement that discriminates between the two blitter balances on a fact he can observe, and it favours rule 1 (WinUAE's rule).
- **Measurement error.** 3.64 s against 3.15 s: ≈ 0.5 s, inside a hand stopwatch plus a start taken on a fade (§3). Not a different effect.

**What this means for R0507.** R0507 closed "C-BL1/C-BL19 stand" because the experiment brought the end page "4–5.6 s early" against a premise "end page with the music's end, frame 12,770". That premise was a premise: the music's end was never measured; it is **12,612 on the Reference**, 158 fields before 12,770. The right comparison is the gap between the two ends, not the absolute frame of the page. By that measure the shipped balance is the one that disagrees with Amiberry and with his A500; the experiment does not. R0507's other argument stands: the experiment makes the whole demo shorter (the end page at 12,564 or 12,488, 205–282 fields = 4.1–5.6 s before the shipped 12,770), and what the real machine's total length is, is not known (§7).

**Confidence.** Measurements (§3, §4): **high**, reproduced by two machines and by the Reference. "The music is paced by CIA-B TA at level 6 and the picture does not wait for it": **high**. "The gap on the shipped machine is 3.15 s": **high**. "Rule 1 closes the gap": **high for the host** (the number is exact), **medium** as a statement about the hardware — it is the one blitter rule that does so, but the end page also moves 4.1 s and other balances of costs could close the gap too (CPU memory timing, line-mode cost, fill cost, R0507's own list). "The cause is the blitter/68000 balance and not the E clock": **medium-high**: the E-clock side is exact in the model; the Amiberry E clock was not measured.

## 7. Does the Frozen Reference share it? (Q6)

**Yes, exactly.** The Reference's manifest and raw audio equal the shipped machine's byte for byte (Oracle ε = 0, `cmp` on both), and the trace above was taken on the Reference's library (state read from `reference/`) with the same hash. So:

- It is not a regression of the scanline work, the cores, or the presentation; none of those can change it.
- If it is a fidelity defect, it is a **Reference** defect (a timing balance of the blitter and the 68000, C-BL1/C-BL19 of ADR-0036), belongs to the **Reference's residual register**, row **R-BL-IDLE** (`PLATFORM_INPUT_MILESTONE_STATE.md`, carried as Francesco's group F), whose own trigger was "a primary statement on the blitter's unused cycles … or a run on original hardware". Changing it needs a ratified correction by the base-plus-patch procedure (ADR-0023 A1, `reference/corrections/`) and a new Reference tag, then the Oracle re-baselined to it; not a `src/` release. It is Francesco's decision and is not proposed here.
- The two things R0507 asked of him (the ghost of hand outlines; the music-end-to-end-page gap in seconds) are now partly answered: the gap on Amiberry and on his real A500 is ≈ 0 by his words, the gap on the Reference is 3.15 s. (The video of 2026-10-01, ACA500+ accelerated, showed the music "a few moments before the end page": an accelerated 68000 shortens the picture's span only, so it is a weaker witness; recorded, not used.)

## 8. Suggested next steps (none taken)

1. **An Amiberry measurement with a frame counter** (the cheapest, decisive): start the stopwatch, or better a screen recording, in Amiberry in the same cycle-exact setting as before; note the exact moment the screen first goes fully white after the dancer (the end page) **and** the moment the last sound stops, in seconds from the first white page. A recording with a clock lets the gap be read to ±0.1 s instead of ±0.5 s. Also: the Amiberry setting for the floppy speed (100 % or turbo) and for the CPU/chipset timing (cycle-exact or not).
2. The same on his real A500 if he can (phone video with the audio track), for the one number: seconds from the dancer leaving to the last sound.
3. If the gap is ≈ 0 on those: open the **R-BL-IDLE question as a Reference correction** (his), with this record and R0507's patch as its evidence; the Oracle's ε = 0 baseline for all three acceptance titles would move with it and must be re-made by the correction procedure.
4. Independently, nothing is needed on the music side: the player, the CIA and the tempo ramp are exact in the model.

## 9. Limits and what is not claimed

- The "hand starts moving" frame was not located; I inferred his start from his own seconds (263–266) and note it falls in the white fade. Any start between ≈ 260 and 650 changes both of his intervals equally; it does not change the gap.
- I did not look at pictures (no viewer in this session); "dancer on white", "dancer leaves", "credits" are pixel statistics and the 4-field white/black cycle.
- The per-interval spacing of my B.TA underflow stamps was noisy (stamped at step granularity); I use only the counts per field and the totals, which are exact (1,062 a thousand fields).
- Measurements are of the host machine at `c5cf1ee6`. Nothing was run on the board.
