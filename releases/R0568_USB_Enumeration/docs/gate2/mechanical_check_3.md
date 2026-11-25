# R0568 Gate 2: the coordinating session's mechanical check of attempt 3's fixes (2026-11-23)

Attempt 3 (`blind_review_3.md`) found that its fixes were fully specified. It said that if they were applied as written, a mechanical check of exactly those lines would be enough. The fixes are in commit `a27d960f`, which produced revision 4. The session read the lines that `response_3.md` lists. A is `adr_0090_draft.md`; S is `specs/usb_host.md`.

| Finding | Lines read | Result |
|---|---|---|
| B3-1 | A:873-877, S:667, S:701-707, S:921, S:1050 | As specified. The table is closed over consequences: C2 counts only while st=run and uses C1's parts; T1 uses C1's parts plus its own; T2-T6 use T1's parts plus their own. The rule is stated. T-READ2 (e) uses N23's transcript, and K53 is present. |
| C3-1 | A:748-757, S:452-458 | As specified. The §9.2.6.1 reading is marked [INF], the worst case is disclosed, the [CONV] cap is the lower of the per-packet figure and 10 s, and the clock starts at the doorbell. |
| C3-2 | S:285, S:300-307, S:330 | As specified. U5 is exactly seven instructions, U2 counts across the whole file, the U6 assembly-wfe clause is present, and so is MU5d. |
| C3-3 | A:313, S:304, S:1038 | As specified. The literals are fixed in the check, and K45 uses 0x10000. |
| C3-4 | A:931, S:703, S:710 | Applied, with one correction by the session (see below). |
| C3-5 | A:511, S:506, S:583, S:949, S:1051 | As specified. A hub-port disable that fails escalates up to the root's PED; a PED read back still set gives DEAD "ped". The N13 variant and K54 are present. |
| C3-6 | A:793, S:596, S:619 | As specified. The marker sits after the link reads up, immediately before the Command write. |
| N3-1 to N3-6 | as listed | Present. |

**The one correction (S:710).** The author defined the part "H9a.w50-is-version" as standing when H9a reads CONFIRMED or INFO. That defeats the purpose of C3-4. An H9a INFO is R0567's reading "one boot cannot tell an older firmware from a word that is not the version". In that case it is not established that the TT-quirk selection fits this VL805, and C3-4 asked that a failure of T2, T3 or T5 resting on that P2 fact be made void. The session corrected the definition: the part stands only when H9a is CONFIRMED. The VOID line still prints P3's own failure detail, so a genuine fault in P3's full-speed path stays visible. This is a definition inside the reader's table that follows the review's intent. It does not change the design.

**Verdict: Gate 2 PASSED.** ADR-0090 revision 4 and ADR-0088 Addendum A1 go to Francesco for ratification.
