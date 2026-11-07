# R0551 Gate 4, board part: the joint visit (set 1), 2026-11-05 to 2026-11-07

This record was written by the session (Opus 5.5, `claude-opus-5-5`). Francesco ran the board alone; the session only read what he brought back. The reading rule is `specs/scroll_delayed_load.md` 8.2. It was declared before any capture and applied by both readers (`tests/target/scroll_sitting_reading.py` and `scroll_sitting_reading_2.sh`). The run sheet is `tests/target/run_sheet_visita_unica.md`. The evidence is in `gate4_visit_evidence/`: capture hashes, the board Oracle and grammar outputs, both readers' outputs, the statement file, and his words verbatim. The captures stay in `logs/` and are not committed.

## Result: PASS (row 7), and both readers print the same canonical line

```
canonical: row=7 outcome=PASS exit=0 oracle=R4:PASS,R5:PASS invalid=- hard=-
```

**PASS closes R-CAPRI-LINE on the board.**

## The boots

| boot | image | capture | read |
|---|---|---|---|
| R1 | `kernel8-r0551-r1-f-sota.img` (`r0551-bench-f`) | `r0551_r1_sota.log`, last t=260 (stop 260) | Correct banner and disk; no `FATAL` or `WARNING`; `throttled` 0 and `ratio=100` on all 52 status lines; last flip counters 0 |
| R2 | `kernel8-r0551-r2-f-capricorn.img` | `r0551_r2_capricorn.log`, last t=330 (stop 250) | The same checks on 66 status lines |
| R3 | `kernel8-r0551-r3-f-wb13.img` | `r0551_r3_wb13.log`, last t=410 (stop 200) | The same checks on 82 status lines |
| R4 | `kernel8-r0551-r4-h-capricorn.img` (`r0551-bench-h`, id `a55163eb`) | `r0551_r4_h_capricorn.log`, 11,029 `[BH]` lines | **Board Oracle PASS over 11,028 fields** (`EXIT 0`). One cut tail was not compared, and 11,028 is at least 4,690, so it covers Capricorn One's 804 corrected fields (3,673..4,689). Cores grammar PASS |
| R5 | `kernel8-r0551-r5-h-wb13.img` | `r0551_r5_h_wb13.log`, 11,186 `[BH]` lines | **Board Oracle PASS over 11,185 fields** (`EXIT 0`). Cores grammar PASS |

- **How the Oracle ran:** `tools/board_compare_exit.sh` with `ORACLE` and `REFEXPORT_NEW` from `/home/francesco/aminds-build/r0551-gate3/images/build-r0551-cmp/`, as the run sheet says. A first attempt left `REFEXPORT_NEW` unset and was refused (`REFUSED: no exporter`, exit 2) before it compared anything. It was re-run with the variable set.
- **No boot was repeated in set 1.**

## His statement (block A), and how it maps onto the keys

His words are verbatim in `gate4_visit_evidence/statement_words_verbatim.txt`.

- **The block itself:** "il blocco A delle risposte;r1: nessun tearing tutto ok; r2: non lineetta; T1: no tearing tuttok;"
- **His answers to the session's three questions:** "1. si; 2: sparito; 3: si; no; no;si".
  - "T1" is R3.
  - R2's tearing is "sparito".
  - Picture and sound as usual: yes. Stutter or flashing: no. Lag: no. The 6 October firmware: yes.
- **The missing half of question 2:** "Si :Capricorn One (R2), a parte la lineetta, era come al solito".
- **From block B:** "P2: la lineetta? sparita". This gives `capricorn_dash_p2: gone`, which is the integration's neutrality check.

**Four values are the session's reading of his words.** They are marked (*) in `statement_r.txt` and were shown to him for correction; he did not object.

| his words | key |
|---|---|
| R1, "nessun tearing tutto ok" | `sota_tearing: gone`, `sota_as_usual: yes` |
| R3, "no tearing tuttok" | `wb13_tearing: gone`, `wb13_as_usual: yes` |

## The interpretations in `gate4_host.md` section 5

None of the interpretations (a) to (k) decided this reading. The branches they settle did not occur:

- no `lag_noticed: yes`;
- no "as usual: no";
- no FAIL beside a NOT READ;
- R4's range was 11,028 fields, at least 4,690;
- no repeated boot;
- `capricorn_dash_p2` was `gone`.

## Deviations

- **Board Oracle attempt.** The first comparison attempt had a variable missing. It was refused, not misread.
- **The model.** Gate 4 ran on Opus 5.5, not Sonnet (rule 14: the session in force).
