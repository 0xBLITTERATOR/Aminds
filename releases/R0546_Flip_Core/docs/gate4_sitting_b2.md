# R0546 Gate 4 — sitting (b), repeated (b2), 2026-10-31: the reading

Read by the session (Opus 5.5, `claude-opus-5-5`; Gate 4 runs on Sonnet by default and on Opus here, a recorded deviation under rule 14: the session in force). Board work was Francesco's alone; the session read the captures.

## What was booted

Run sheet `run_sheet_b2.md` (its note of 2026-10-31: the nine kernels copied with unchanged bytes to `/home/francesco/aminds-target-images/`). Boots 1–8 were run; the optional boot 9 (G) was not, because his *State of the Art* word was "sparito". Capture hashes: `gate4_sitting_b2_evidence/captures_2026-10-31_b2.sha256`.

- Boot 3's capture was saved under boot 6's name (`r0546_c6_s_wb13.log`). Its banner is `r0546-bench-f`, the disk is `Wb13_1.adf` and the line is `started … phi=-6112`. The session renamed it `r0546_c3_f_wb13.log` before boot 6 and did not touch its content.
- The captures ran past their stop times: Capricorn F to t=280, Workbench S to t=220. They did not stop short, so they are not invalid.

## His statement

All his words are quoted in `statement_words_verbatim.txt`, in the order received. The keys in `statement.txt` are taken from those words one for one. Three points needed a question, and the session asked each time and never mapped his words itself.

1. **State of the Art.** He first wrote "il tearing è trascurabile, si oresetna solo in altro tra t=55s e T=65s." The session told him the rule reads only four words. His word was "sparito".
2. **Capricorn One.** He first wrote "come prima". He then reported dashes beside the ribbon, which he said had been present in every sitting so far. The session showed on the host that the machine itself draws those dashes (R-CAPRI-LINE): in the session's view they are not tearing in the run sheet's sense, the horizontal line where the picture above and below do not match. Asked what his "come prima" referred to, he wrote "il \"come prima\" si riferisce alle lineette accanto al nastro."
   - He then wrote "il tearing era peggio". The session asked whether he meant before or now. He answered that the tearing on `…c5-s-capricorn` was worse than on `…c2-f-capricorn`.
   - Asked whether F showed any cut line at all, dashes aside, he wrote "sparito".
3. **Workbench 1.3.** He wrote "non ha mai presentato tearing, com eprima". The session told him that "come prima" reads as a STOP in the rule and that writing "sparito" for him would be the session choosing. His word was "workbench il tearing è sparito".

**Other statements:**
- On boot 3 he wrote "l'immagine sembra leggermente più sfocata rispetto a prima". After boot 6 (S) he wrote "la nitidezza tra F ed S è identica". `picture_sound_usual_apart_from_tearing` therefore stands at his earlier "sì".
- Stutter "no", lag "no", firmware "sì" (the 6 October `start4.elf`).

## The reading

Both readers were run on the same inputs: `flip_sitting_rule.py` with `--speedup` and his firmware words, and `flip_sitting_rule_2.sh` (Perl). They print the same final line:

```
canonical: row=10 outcome=PASS exit=0 tier=1 undetermined=0 instrument=0 hage_und=0 hard=0 invalid=0 oracle=PASS
```

- **Outcome: row 10, PASS.** `lag_noticed: no`, so the outcome is not "Q5 reopened".
- **F boots:**
  - No `FATAL`, no `WARNING`, `throttled=0x00000000` on every status line.
  - `fmis`, `late`, `early`, `mix`, `fskip`, `fancbad` and `fstall` are all 0.
  - `wk` grows.
  - F5 is tier 1 on all three titles: n(H) 28, 12 and 35.
- **F4 (recorded, not judged; A-Q4 (b)).** The figure counts cdrop + fdrop + frep against all cuts.

  | title | whole run | finale (t=220–255) |
  |---|---|---|
  | *State of the Art* | 8.47 % | 9.98 % |
  | *Capricorn One* | 13.17 % | 7.02 % |
  | *Workbench 1.3* | 4.61 % | not covered |

  *Capricorn One*'s whole-run figure includes its interlaced span, about t=45–72, where one picture is posted per field pair by design. The run sheet had estimated 7.5 % from D9.
- **Board Oracle (H, R0544's tool), PASS.**
  - *Capricorn One*: 10,343 fields equal, 1 not compared.
  - *Workbench 1.3*: 9,041 fields equal.
  - The grammar check passed on both.
- **Speedup reading (the milestone's acceptance reading, beside the outcome): UNAMBIGUOUS.**
  - The F image runs at ratio 100 in every window, held at its cap by the governor.
  - On *Capricorn One*'s heavy phase (t=185–200) the floor is 1.044 against the Reference: R 95.75, C 100.
  - On *State of the Art* and *Workbench 1.3* R is paced in most windows, so no speedup is printed.
  - The S–P day-to-day check holds on all three titles.
  - It is not judged; the limits are printed in `speedup_reading.out`.

## Findings recorded beside, not part of the outcome

- **R-CAPRI-LINE** (the main state file's register). The host machine draws the dash: `refexport_new` of R0544's comparison build, fields 3,716–4,689, column 776, moving up one line per field. Presentation is therefore excluded. It is pre-existing by his account and absent on Amiberry, which is hypothesis-grade evidence only.
- **His *State of the Art* note** "si presenta solo in alto tra t=55s e T=65s" is kept verbatim. The capture shows nothing distinct in that window: no `mix`, no `late`, and the repeat rate is like the rest of the run.

## Next

D12.5 and D8.5 apply: PASS with his statement leads to Gate 5, which freezes R0546 with `AMINDS_FLIP_CORE` and `AMINDS_FLIP_CUT` ON by default in the shipped image, removes the diagnostic options and merges to `main`. After that come the Components on Cores closure audit proposal and R0548 (level 2).
