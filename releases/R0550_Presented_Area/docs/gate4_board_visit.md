# R0550 Gate 4, board part: the joint visit (set 2, "Parte P"), 2026-11-06 to 2026-11-07

Written by the session (Opus 5.5, `claude-opus-5-5`). Francesco ran the board alone; the session read only what he brought back.

- **Reading rule:** `specs/presented_area.md` section 8, declared before any capture. It is applied by both readers, `tests/target/presented_area_reading.py` and `presented_area_reading_2.sh`.
- **Amendments:** two were made during the visit, each recorded in the specification:
  - **K1** (8.K1), written before the repeated P4 and before P5;
  - **B1** (8.B1), Francesco's decision R0550 Q-BORDO, taken after the captures and recorded as such.
- **Images:** the integrated image (R0550 with R0551, `r0551-bench-i`, spec 9.1 (iii)) for P1-P4; the control image `r0549-bench-f` for P5.
- **Run sheet:** `releases/R0551_Scroll_Delayed_Load/tests/target/run_sheet_visita_unica.md`.
- **Evidence** (`gate4_visit_evidence/`): the capture hashes, both readers' outputs, the statement file and his words verbatim.

## Result: PASS (row 8); both readers print the same canonical line

```
canonical: row=8 outcome=PASS exit=0 kbd=none-seen invalid=- hard=-
```

**PASS closes R-CAPRI-LEFTCOL's horizontal half and D6.2 horizontally, and records R-KBD-SOTA's reading.** That reading: no loss seen in one boot each with the mouse moved. It does not say the loss is "proved absent".

## The boots, with the three that were repeated

| boot | capture | read |
|---|---|---|
| P1 | `int_p1_sota.log` | **Invalid**: last status line t=250, stop t=260. The session first read t=250 as complete; the reader caught it on 2026-11-07. Repeated |
| P1 bis | `int_p1b_sota.log`, last t=270 | Valid. `[R0550] presented area: 672 x 512`, `flip: on n=5`; no `FATAL`/`WARNING`; `throttled` 0 and `ratio=100` throughout; the last line's `fstall fmis mix` 0 |
| P2 | `int_p2_capricorn.log`, last t=275 | Valid; the same checks |
| P3 | `int_p3_wb13.log`, last t=385 | Valid; the same checks |
| P4 | `int_p4_kbd_sota.log` | **Invalid**, under the original rule (`kbd_present=false`) and under K1 (4 movement windows; the floor is 8). Repeated |
| P4 bis | `int_p4b_kbd_sota.log`, last t=195, mouse alone | Valid: 24 movement windows. Loss from t=20 to t=170: all 0. At boot: all 0 |
| P5 | `int_p5_kbd_sota_ref.log` | **Invalid**: the run sheet named `kernel8-r0549-shipped.img`, whose diskette is baked in as Workbench 1.3 (banner `r0549-shipped ... disk=Wb13_1.adf`). Francesco found it ("il kernel8-r0549-shipped.img avvia il workbench non sota"). Repeated on `kernel8-r0549-p5-f-sota.img`, R0549's own C1 image (sha256 `6e72a8e0...`, checked against `r0549_images.txt`) |
| P5 bis | `int_p5b_kbd_sota_ref.log`, last t=190, `r0549-bench-f`, State of the Art, mouse alone | Valid: 23 movement windows. Loss from t=20 to t=170: all 0. At boot: all 0 |

Each repeat was the one the rule allows (`--repeated P1,P4,P5`). None was invalid twice.

## His statement (block B) and the keys

His words, verbatim, are in `gate4_visit_evidence/statement_words_verbatim.txt`.

- **Capricorn One's "p" whole:** "sì". **P2's dash:** "sparita".
- **More border on State of the Art:** "no", and then, asked to compare against P5, "non si distingue". That answer is not one of the key's words, so it went to his decision. **Q-BORDO a** became Amendment B1, under which `sota_more_border: indistinct` is valid with `wb13_border_bands: yes`.
- **Workbench centred:** "sì".
  - Then: "Mi correggo: sul workbench la barra bianca in alto non copre tutta la lunghezza".
  - Asked about both sides, whether they were equal and their colour, he said "1. SI; 2. SI; 3: blu". That gives `wb13_border_bands: yes`: the border seen.
- **The strip on the right:** "nessuna".
- **Tearing:** first "come prima per tutti e tre". That phrase is a run-sheet word that would have been a STOP, and he may have meant "as in block A", so the session asked again. His answer, "1. NO", means no tearing was seen. The session read it as `gone` on all three (*); the reading was shown to him and he did not object.
- **Picture and sound as usual:** "Si". **Stutter:** "NO". **Lag:** "NO". **The 6 October firmware:** "Si".

## Deviations, all the session's

1. **P1:** the stop t=260 was not checked on 2026-11-06.
2. **P4 and P5:** the original row 6 required `kbd_present=true`, which a mouse alone never sets. It also read the loss on the last line. Both are corrected by K1, written before the captures they apply to.
3. **P5:** the run sheet named the wrong control image.
4. **State of the Art's border:** the question asked that title for a proof it cannot give, because its border is black.

**Model:** Gate 4 ran on Opus 5.5, not Sonnet (rule 14: the session in force).
