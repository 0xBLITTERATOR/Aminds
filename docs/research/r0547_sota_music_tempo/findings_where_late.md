# R0547 — where the picture's 158 fields accumulate (2026-10-31)

Research record (Roadmap §6): no Gates, no `src/` change, `reference/` untouched. Measured by a delegated agent of the session (Opus 5.5) on scratch clones of `main` `dd00ce87` under `/home/francesco/aminds-build/research-sota-end/`, running the Reference build (`refexport`) with a read-only trace hook (`evidence/where_late_instrumentation.patch`). The hook does not change the machine: the traced run's total hash `c386ee166e60c529` is the golden one. Traces are in `logs/r0547_wl_*.txt`, outside git. The load bursts are in `evidence/where_late_loads.txt`.

## Variants

- **base**: the Reference.
- **r1**: R0507's rule 1, applied in the clone only.
- **drv101**: a drive about 10 % faster (`AM_DRIVE_WORD_CCK` 112 → 101).
- **drv110**: a drive about 1.8 % faster (`AM_DRIVE_WORD_CCK` 112 → 110).

| variant | music end (field) | end page (field) | gap |
|---|---|---|---|
| base | 12,612 | 12,770 | 158 |
| drv101 | 12,503 | 12,661 | 158 |
| drv110 | 12,602 | 12,760 | 158 |
| r1 | 12,562 | 12,564 | 2 |

## 1. The drive is not the cause

- **A faster drive moves the music and the picture together.** It shifts the whole demo, but the whole shift happens before the tune starts (field 2,381). From that point on, every load starts 109–113 fields earlier and the end page moves by 109. After the music starts, the script never waits for the disk.
- **This covers every drive timing, not just a turbo setting.** Step, settle, sync or index phase and motor-ready time all act only through how long a load takes. So drive timing at nominal speed is excluded as well as turbo, which Francesco's answer had already excluded ("no era 100%").
- **What the demo reads.** 160 tracks of 8,000 words (DSKLEN `$9F40`, WORDSYNC on, sync `$4489`), one track at a time. Each track takes 12.65 fields plus a short sync wait (median 338 words, maximum 877).
- **Our bit cell against the manual.** The AHRM gives "two microseconds per bit cell" (node0194). Ours is 7 CCK = 1.974 µs, a value drv110 brackets.
- **Hypothesis-grade comparison with WinUAE** (`975a167c` `disk.cpp`):
  - It agrees with us on the track length (`FLOPPY_WRITE_LEN_PAL 12668`, lines 74–81) and on the 7-CCK bit cell (`NORMAL_FLOPPY_SPEED`, line 83).
  - It differs in a random start position on the track (lines 1,432 and 1,739) and an 18-field motor-ready delay (line 116). Both act only on load durations.

## 2. Where rule 1 gains

- **Only the time after the tune starts counts**, because the tune has a fixed length (204.3 s, paced by CIA-B). The hands scene and its comb come before that point. So Amiberry showing the comb and also a zero gap is not a contradiction.
- **Rule 1 gains 155 fields after the tune starts.** Rule 1 runs 51 fields ahead at the tune's start and 206 fields ahead at the end page.

  | marker | base | r1 | offset |
  |---|---|---|---|
  | text "FUNNY NICE CODE" appears | 2,862 | 2,811 | 51 |
  | text "VERY KRAZY MUSIC" appears | 4,520 | 4,361 | 159 |
  | `$04C000` part starts | 7,759 | 7,598 | 161 |
  | load at cylinder 73 starts | 8,857 | 8,638 | 219 |
  | final part starts | 11,054 | 10,848 | 206 |

- **108 of the 155 fields fall between the two text screens.** Most of them, 103 fields (2.1 s), come from one scene with no disk activity: a black dancer silhouette with coloured trailing shadows on a tiled yellow-cyan background. It runs fields 3,586–4,156 on base (571 fields) and 468 fields on r1.
- **Most of the remaining 47 fields fall in the `$04C000` part** (+57).
- This shows where rule 1 gains. It does not show that Amiberry or the video gain in the same places.

## 3. The reading that would decide

Times are counted from the white break, field 240, which is 0:00–0:01 in the video `89wq5EoXy-0`.

| reading | Reference | rule 1 |
|---|---|---|
| "FUNNY NICE CODE" appears | 52.4 s | 51.3 s |
| "VERY KRAZY MUSIC" appears | 85.5 s | 82.3 s |
| interval between the two | **33.1 s** | **31.0 s** |

- **About 31 s** in the video (or on Amiberry): it gains where rule 1 gains.
- **About 33 s**: its earlier end comes from elsewhere.

## Limits

- **Coverage.** Host only, one ADF (`6eb968f6…`).
- **Drive variants.** The tune's start is taken as load 4's start minus one field, as measured on base and r1. The music ends were measured directly.
- **Markers and scene description.** Text onsets come from a pixel classifier. The scene description comes from viewing frames sampled every 50 fields.
- **Blitter count not used.** The per-field blitter count reads zero on base, because the CPU's step absorbs the blit.
