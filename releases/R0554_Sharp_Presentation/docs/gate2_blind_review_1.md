# R0554 — Gate 2, blind review 1 (Sonnet, 2026-11-08) of `docs/adr_0058_a4.md` revision 1

**Verdict: PASS WITH CONDITIONS.** Nothing in the change breaks the machine, the Oracle or the board hash. Before ratification the reviewer required:
- one citation fixed (BLOCKING under §6.4);
- the gaps in A4.5 and A4.7 closed.

The reviewer's findings, condensed (the full text was returned to the session; the numbering is the reviewer's):
1. **BLOCKING.** "row (12)" of `check_component_observation.sh` is the disk machine half, not the hash. The hash is at `am_fb_rpi4.c:901-907` (ADR-0081 D8.4), in the H and W images only. Cite that, and say the shipped kernel is byte-identical.
2. The arithmetic checks out. 1417.5 is rounded to 1418: say so.
3. NOTE: the TV's 1.5 scale is an inference; keep it tagged.
4. The other citations hold.
5. CONDITION: "[read]" is relayed by a subagent. Label it, or re-fetch at Gate 3.
6. CONDITION: "the firmware ignores an unknown option" and "a wrong option costs sharpness, never the picture" are unsourced. Tag them as observed once.
7. NOTE: D2-A4's title claims a mechanism. Soften it to "requested".
8-9. The machine, the Oracle and the hash are untouched. The only pins on `config.txt` are B12 and R0539's frozen `untouched_set.sh`.
10. CONDITION: B12's plan understates the code. `unflip` hard-codes R0539's directory, so R0554's reverse-apply is a second step on `unflip`'s output. Amend the pass text at `:1048` and the comment at `:970`.
11. CONDITION: R-PROBE-FWREV fires ("a changed `start4.elf` or `config.txt`", ADR-0074 `:191`, `:259`). Put it to Francesco.
12. CONDITION: A4.7 misses:
    - `config.txt`'s header, "Unchanged since R0123";
    - the register edits;
    - D6.6's first sentence;
    - ADR-0058's Amends line;
    - ADR-0084 `:330`;
    - ADR-0074.
13. NOTE: the active time at 1080p50 equals 720p50's (19.2 ms); say so.
14. CONDITION: the columns are uneven too (7 of 64 three wide). Declare it.
15. CONDITION: nothing was measured at 1080p50 (the flip anchor, `late`, `fdrop`). Make the serial log a residual.
16. NOTE: the framebuffer request is unchanged; the grant at 1080p is unread.
17. NOTE: the TV's overscan mode is a precondition of his reading.
18. NOTE: read the model line, don't assume it.

Discharged by revision 2 (Release Document, discharge table).
