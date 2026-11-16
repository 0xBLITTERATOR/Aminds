# R0562 A, Gate 5: the freeze, 2026-11-16

The session ran this freeze on Sonnet 5.5 (`claude-sonnet-5-5`), the Gate Model Policy default for Gate 5. Gate 0, Gate 2 and Gate 3 of A and of the instrument ran on Sonnet 5.5; B's Gate 2 attempt 1 (blind, text only) on Opus.

## 1. His words, verbatim

- *"ok parrallellizza al massimo"* (2026-11-15; R0562 opened, as recorded in the ledger).
- *"R0562: Q1 a; Q2 a; Q3 a"* (2026-11-15): A and B to Gate 1, C held as R-PRES-CORE3, the instrument first (one *Spooky Town* boot in the stacked visit), A's conditions with no extra board row.
- *"R0562 A: ratifico"* (2026-11-15): ADR-0066 Amendment A2.
- *"R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"* (2026-11-15, his message exactly; the first clause ratifies ADR-0085 Amendment A4, the second and the Q answers are R0561's).
- The stacked visit: *"Q1 a; Q2 b; Q3 b"* (`decisioni.md`): B parked as R-CLEAN-CORE2.
- The freeze, 2026-11-16, on a question put to him by the coordinator. **The question, verbatim:** "La pila R0559 + F1 + R0562 A è verificata sul PC (33.548 PASS, Oracolo esatto sui quattro titoli). Costruita con il nome della prova di ricerca, è byte per byte l'immagine che hai già provato ieri sera (872e33ac): regola L passata su 75 finestre, t=10 a −1.810 µs, «Non ho notato nessun rallentamento e nessun crepitio». Un altro avvio farebbe girare lo stesso codice. Cosa facciamo?" **His choice, the option's label, verbatim:** "a: congela senza avvio (Recommended)". **The option's full text, verbatim:** "Vale come seduta di accettazione quella di ieri sera: il codice è identico byte per byte. Congelo R0559 e R0562 A, li unisco a main e l'immagine F diventa quella di serie. R0561 resta fermo finché non decidi."

## 2. What the freeze rests on

- **ADR-0066 Amendment A2** (the record digests computed only while a line is attached; `bus_rec_close(bus, rec)` seals with `am_den_record_seal` otherwise): Gate 2 on Sonnet PASS at attempt 2. Gate 3 on Sonnet (`r0562-a-gate3` `f96acdc0`): the Oracle at epsilon = 0 on four titles, 11 of 11 mutants killed, the differential no line against a line on the R0541 harness and the old build against the new on *Spooky Town*, the suite's remaining commands 188 of 189 with R0536 T10/T11 failing as on the unchanged base under load; rebased onto the ratified instrument as `r0562-a-on-rev2` (nine conflicts resolved to revision 2's text; `R0541_CCO_PIN` recomputed).
- **ADR-0085 Amendment A4** (the core-0 probe `AMINDS_CORE0_PROBE`, HAL-only, default image byte-identical to `main`'s: `tests/target/r0562_images.txt`): Gate 2 on Sonnet PASS at attempt 2 after attempt 1 BLOCKED (the amendment's absence, the clean's nesting). The PROPOSED annotations in `tests/r0542_frozen_view.py`, `tests/check_cores_default.sh`, the spec and the reader now read RATIFIED; ADR-0057 D2.1 and ADR-0082 D1.6 carry the A4 annotations.
- **The stack** (`7e126b13`): VERIFY_EXIT=0, 33,548 PASS, the Oracle at epsilon = 0 on four titles, cores seeds 1 and 2; this freeze's verify: VERIFY_EXIT=0, 33,548 PASS on a clean clone of `9af6a64e` (`tests/host/verify_record_freeze.txt`). `check_r0562_instrument.sh` P3c and P3d fail on the A branch alone by design (they compare to the merge base); on merged `main` they pass.
- **Gate 4, board.** The stacked visit of 2026-11-15, row 2 (R0559 + A): rule L 1 of 77 windows (t = 10, the F1 case); row 4, the probe image `24e1ccc9`: calibration 49 cycles a bracket, the instrument cost 25-47 % of a window, null N6 voided every column but the clean in 81 of 83 windows, the clean-only fallback read **median 2,083 cycles a line** (p25 2,056, p75 2,090, min 1,861): the reader said B KEPT, his call; he parked it (*"Q2 b"*). **The acceptance reading of the shipped machine, A included, is the F1 research boot** (`872e33ac`, byte-identical to the stack built under its name; see R0559's `gate5_freeze.md`): rule L holds over 75 windows, *"Non ho notato nessun rallentamento e nessun crepitio"*. **A's own saving was not separately measured** by any boot: the stacked visit's S1 ran on R0559 alone.

## 3. What closes, what passes on

- **B** (the clean on core 2, an amendment of his ADR-0084 D4.7): PARKED, R-CLEAN-CORE2; revision 1 and its Gate 2 attempt 1 (BLOCKED, 10 findings) stay on `r0562-gate0` and in `docs/adr_0084_a_clean_core2_draft.md`, NOT RATIFIED. It ran ahead of the Release Document's order (Gate 2 before the reading): a recorded deviation.
- **C** (the presentation worker on core 3): held, new row **R-PRES-CORE3**. New row **R-STEP-GLUE** (the per-step glue, 1.7-4.3 k ESTIMATED, not sized by the probe).
- R-SPEED-SPOOKY: see R0559's record (open, closure his).

## 4. Merge and delivery

Merged to `main` with R0559 as the verified stack (`freeze-r0559-r0562a`, code merge `c25edc81`); no Reference correction, no tag. The shipped image is `kernel8-r0559-shipped.img` (sha256 `a0c8f9dcfecd45efef2f8897e772a7d813248c640c07b82bf42b71e52cb23907`), shared with R0559's freeze. The probe image `kernel8-r0562-probe.img` (`24e1ccc9`) is a research image and is not delivered.

## 5. Deviations

1. Frozen with R0559 as one stack (R0559's record, deviation 1), and accepted on the F1 research boot (its deviation 2).
2. B's Gate 2 ran ahead of order (above).
3. R0536 T10/T11 fail as on the unchanged base under load (A's Gate 3 notes).
4. The rebased instrument carried a stale `R0562_DECLARED` pin broken by the date correction (`b90ff6a9`), found by the rebase's verification and fixed.
5. His words for A4 are his whole message; the earlier ledger quoted only the first clause (corrected in this freeze).
