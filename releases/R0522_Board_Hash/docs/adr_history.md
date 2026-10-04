# ADR-0070 — Gate 2 history

Kept here, not in the ratified ADR. Each review is recorded verbatim with its
dispositions in `gate2_blind_review_N.md`.

| attempt | revision | verdict | what changed in response |
|---|---|---|---|
| 1 | 1 (`d1c38ff4`) | FAIL — 2 blocking, 14 conditions | the sink scoped to the three event entry points (the tick and /KBRST are not records); a false case-(a) difference between `on_frame` and `fields_closed` removed; the sink prints nothing (a RAM buffer); a shared record unit; n + 2 replay; `[BK]`; cost at an identical workload; the build check |
| 2 | 2 (`d5a39aba`) | FAIL — 1 blocking, 9 conditions | an unsupported claim that frozen tests pin the fold removed, T7 added; the buffer bounded; whole-line draining; `[BH]`'s fields defined; `[BK]` on any rewind; build identity at build time |
| 3 | 3 (`3191617c`) | FAIL — 1 blocking, 6 conditions | a step crossing two field wraps: `[BK]` on forward jumps; the drain wait feeds audio and the governor; a defined full-buffer behaviour; the vouched script |
| 4 | 4 (`87f30bd8`) | FAIL — 1 blocking, 6 conditions | the script rule made to deliver its vouching (lines before `[BH]` n−1); `[BK]` counted; a reserve for `[BH]`/`[BK]`; the cost with R0460's 6.3 % variance; R-0070-MOUSE |
| 5 | 5 (`dc822d2d`) | **PASS WITH CONDITIONS** — 3 conditions | D1's title (no mouse); the reserve's bound; the §14.2 reading as a decision |

Ratified by Francesco on 2026-10-04 ("ratifico ADR-0070"), revision 6.

As with ADR-0069, attempts 2–4 each found a blocking defect introduced by the
previous disposition; every new claim was checked against its source from
revision 3 on.
