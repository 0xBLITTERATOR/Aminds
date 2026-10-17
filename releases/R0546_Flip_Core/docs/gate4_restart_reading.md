# R0546 Gate 4, restart sitting of 2026-10-17: reading (DRAFT: procedure fixed before any photograph is read)

Sonnet 5.5 (Q10, Gate 4). The board was not touched.

## Reading procedure, fixed before any photograph of `logs/r0546_r_foto/` was viewed

Exactly as `gate4_sitting_a.md` and ADR-0084 D9.6, D10, D11, SPEC 9.3: rho = 16 rows; a ruler tick read to the quarter (8 rows); two readings agree when the range of their rows is at most 2 rho = 32 rows; per photograph A, B, band (edges typed A-begins / B-begins by the letter beneath; an edge within rho of the top or bottom is not counted), or unreadable; per step the class of at least two of its three photographs, else mixed, fewer than two readable: unreadable. The session maps each photograph to a step by the `STEP nn` label in the frame, writes the CSV `photo,step,kind,rows`, runs both readers (`flip_cal_reading.py`, `flip_cal_reading_2.sh`; they must agree to the digit), and applies D10 (VA1-VA3, S1-S4) and D11 as written. A blended frame (letter showing both A and B) has no CSV kind `mixed`; it is recorded `unreadable`, as in sitting (a).
