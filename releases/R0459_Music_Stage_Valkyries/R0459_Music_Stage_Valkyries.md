# R0459 — The music stage: 30 seconds of Wagner's "Walkürenritt" in stereo, on all four Paula voices

**Status:** **FROZEN 2026-09-11 (Gate 5).** Merged to `main` as `cac3c98b`.
- **Target-validated by Francesco.** By ear: the theme recognisable, in
  tune and in time; the bright theme and the whirl on the left, the low
  theme and the bass on the right; no clicks or gaps.
- **The counters** (`tests/target/01-R0459_boot1_ks_target.log`):
  `fifo_empty_drains=0`, paced 100, `underruns=0`. The target produced
  exactly the host's 1,660,015 samples.

*Earlier status:* OPENED 2026-09-11 by Francesco's instruction. Gates
0–4 (host) complete on `release/r0459-music-stage`.
- **Model:** Opus 5, the main session. This is a proven pattern (a new
  embedded audio guest like R0447's scale), with no new architecture and
  no ADR. The Gate Model Policy's default is Sonnet, and this is recorded
  under rule 14.

## Why this release exists (§28.3)

**Francesco (2026-09-11):** "nel kernel di test dopo la scala, devi
riprodurre i primi 30 secondi della sigla di Star Wars in stereo con
tutte le voci disponibili da Paula" (in the test kernel, after the scale,
play the first 30 seconds of the Star Wars theme in stereo with every
voice Paula has).
- **The Star Wars theme is protected by copyright** (John Williams, 1977),
  and a 30-second, all-voice transcription committed to the repository
  would reproduce a substantial part of it. The session declined that
  piece and offered public-domain alternatives.
- **Francesco chose Wagner's "Walkürenritt"** (*Die Walküre*, Act 3
  prelude, fully orchestrated by March 1856; public domain).
- **§28.3 applies:** a new observable capability (four-voice stereo music
  from the model), and a new acceptance test. It is its own release,
  independent of R0454.

## Gate 0 — sources and facts

- **The model already has every mechanism the guest uses:**
  - Paula's four audio DMA channels (AUDxLC, AUDxLEN, AUDxPER and AUDxVOL;
    DMACON AUD0–3), R0413;
  - the mixed stereo tap, R0438/ADR-0046, with fixed sides: channels 0 and
    3 LEFT, 1 and 2 RIGHT (`am_chipset.c`, "0 and 3 LEFT, 1 and 2 RIGHT").
    This follows AHRM node00D9 ("Channels 0 and 3 are connected to the
    left-side stereo output jack. Channels 1 and 2 are connected to the
    right-side output jack"). Francesco confirmed the side on the target:
    R0438's AUD0 tone plays on the LEFT;
  - the beam counters VPOSR and VHPOSR, R0409.
- **The piece.** The notes of Wagner's theme were taken from a rendition
  of the public-domain melody (flutetunes.com, "Ride of the Valkyries",
  B minor, 9/8, a dotted-quarter beat of 100). Only the melody's pitches
  and rhythms were used; no file of theirs is committed.
  - The four-voice reduction is this project's own. The theme on AUD0;
    the theme an octave down on AUD1; a bass (root–fifth–root on the three
    beats) on AUD2; the strings' whirl (sixteenths on the chord tones) on
    AUD3.
  - The harmony is one chord per bar: Bm, Bm, Bm, D ×7, F♯m, F♯ ×4, Em
    ×2, derived from the theme's own notes.
  - IMSLP's Schott full score (c. 1877) exists, but its download is behind
    an anti-bot redirect, which the session did not circumvent.
- **Pitch.** Each period is round(3,546,895 / (samples per cycle × f)),
  with A4 = 440 Hz. Every period is at or above Paula's floor of 124: the
  highest note, C♯6 on a 16-sample wave, is 200.
- **Time.** One eighth is 10 PAL frames (0.2 s). The guest counts frames
  by the beam, so 1,500 frames are 30.0 s of Amiga time, whatever the
  CPU's speed or the DMA contention. The last 25 frames fade out.

## Gate 1 — the specification

1. **`tools/valkyries_score.py`** generates
   `tests/execution/valkyries_score.h`: 898 events of (frame,
   channel | volume, period). A note releases one frame before the next
   on its channel, so repeated notes are re-articulated.
2. **`tests/execution/valkyries.c`**, the guest:
   - it copies four waveforms to $30000 (sawtooth 16, pulse 16, triangle
     32, triangle 16), points AUD0–3 at them and enables audio DMA;
   - then it plays the table frame by frame, fades, turns audio DMA off,
     and returns (crt0's STOP).
3. **`CMakeLists.txt`:** a `valkyries68k_bin` target, like `scale68k_bin`.
4. **`tools/embed_guest.py`:** an optional named mode
   (`guest_image_<name>.h`); the default output is unchanged.
   **`src/hal/rpi4/guest_image_valkyries.h`:** 6,640 bytes, sha256
   `a0cb31e3…`.
5. **`src/hal/rpi4/guest.c/.h`:** the listening run becomes
   `guest_play_image(image, size, tag, …)`. `guest_play_scale` calls it
   with the same behaviour and the same printed lines. `guest_play_music`
   is new.
6. **`src/hal/rpi4/main.c`:** the "R0459 MUSIC" stage right after the
   scale, in every image. It is paced by the governor through the same
   delivery path, with a 32 s budget, and it prints the same counters as
   the scale.

## Acceptance

1. **Host** (Gate 4, below):
   - `verify` green;
   - the guest, run on the host model, drives Paula exactly as the score
     says, frame by frame;
   - the pitches are right on both sides.
2. **Target, by ear (Francesco):**
   - the Valkyrie theme is recognisable, in tune and in time for 30 s;
   - the theme is heard on both sides, the whirl on the left and the bass
     on the right;
   - no clicks or gaps.
3. **Target counters:** `fifo_empty_drains=0` on the music stage, paced
   ratio 100, `throttled=0x0`.

## Gates 2–4 (host)

- **`verify`** on the branch: exit 0, 0 `[FAIL]`; the guest rebuilt from the branch is byte-identical to the embedded one (sha256 `a0cb31e3…`).
- **Gate 2** (the main session): no boundary changes and no model change.
  The HAL change is the listening run parameterised; the scale's path is
  unchanged (it calls the same code with the same image and tag). PASS.
- **Gate 4, host.**
  - **Frame by frame:** the guest, run on the host model
    (`tests/host/valk_host_check.c`), gave **5,900 checks and 0
    mismatches**. At a mid-field sample point of each of the 1,475
    pre-fade frames, the model's `aud_per[x]` and `aud_vol[x]` equal the
    score's.
  - **Timing:** 29.95 s from audio DMA on to the guest's STOP.
  - **Pitch** (`tests/host/goertzel_pitch_check.py`, Goertzel at the
    expected note ±2 semitones on the model's own stereo tap): the peak is
    at the expected pitch every time.
    - Left: D5 at 2.5 s, A5 at 6.3 s, A♯5 at 21–24.5 s.
    - Right: D4 and B2 at 2 s, A♯4 at 21–24.5 s, E3 at 27.3 s.
  - **Balance:** RMS left / right 3,312 / 3,460.
  - **The scale's guest rebuilds byte-identical** (sha256 `70c0f61a…`),
    so the toolchain reproduces the embedded binaries.
  - **Cross builds:** default 538,364 B, Kickstart 795,620 B. Only the
    four known warnings; the boot-image check gives 16 PASS and 0 FAIL on
    both.
