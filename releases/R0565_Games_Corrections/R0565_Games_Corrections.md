# R0565 — The games: seven model corrections found by the survey of "Aminds game"

**Status (2026-11-22): Gate 1 DONE.** This document is RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit <TBD>.
- **His words, as received:** *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"* (`docs/gate0/risposte.md`, "Advance ratification", with its bounds). They ratify the amendment texts, ADR-0087, this document and the specs, within his Q1-Q11.
- **Five points lie outside those bounds** and wait for his answer: `docs/gate1/ratifica.txt`, "DA DECIDERE". They are E-1, CC-45, G4, C-IL6's line-312 case and CC-48 (1). Gate 3 implements each one's recommended reading, named as pending.
- **Next:** the blind Gate 2 (Opus), then Gate 3 (Opus) on a `main` that carries R0563.
- No `src/` or `reference/` file has changed on any branch.

*(2026-11-22: this line said "Gate 0 DONE, PROPOSED — awaiting Francesco's answers", true only until his answers of 2026-11-22. Fixed, not worked around.)*

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), row R-DM-GAMES, where the Reference corrections R0556, R0557 and R0563 also sit.

**Model.** Opus 5.5, the session in force. This is a rule-14 deviation: the default is Sonnet. The release has a new CPU mechanism (F, the trace exception), so the escalation is decided once for the release (rule 13): **Gate 2 blind on Opus, Gate 3 on Opus** (his Q10 a). Gates 4-5 follow the ordinary rules. Gate 0 also named E as new CPU state. Gate 1's design keeps the executing opcode (one field) instead of a counter; either way, Q10 a stands.

## What opens it

- His survey request: *"prova ad avviare tutti i giochi che ci sono nella cartella Aminds game"*, then *"devi capire qual e' il motivo e proporre una soluzione"* (branch `research-games-survey`).
- His decision, as received: **"ok vorrei che facessi un'unica release che corregge tutti i giochi."** (2026-11-21; R-DM-GAMES).
- His answers to Gate 0, as received (2026-11-22, `docs/gate0/risposte.md`):
  - Q3: *"a: accetto (Recommended)"*;
  - Q2: *"a: accetto (Recommended)"*;
  - Q4: *"a: la formula, 44 (Recommended)"*;
  - Q1 and Q5-Q11 together: *"a: tutte raccomandate (Recommended)"*.

## Scope

**In:** the seven model corrections A-G, in the Frozen Reference (one base-plus-patch after R0563's, his Q1 a; ADR-0023 A1) and in the new machine. Each is under its own text in `docs/gate1/`:

| | title | correction | text | convention or row |
|---|---|---|---|---|
| A | *Pang* | the DSKLEN write that starts the transfer closes the WORDSYNC gate | ADR-0031 Amendment A3 (`adr_0031_a3.txt`) | CC-42 |
| B | *Double Dragon*, *Shinobi* with keys | SDR output mode: 16 Timer A underflows, then SP | ADR-0022 Amendment A2 (`adr_0022_a2.txt`; A1 is R0561's, held) | CC-43, CC-44, CC-45 |
| C | *Toki* | chip RAM repeated through $1FFFFF, address AND $7FFFF; H-M2 re-decided for that range | ADR-0016 Amendment A1 (`adr_0016_a1.txt`) | CC-46 |
| D | *Lionheart* | in hires, at a clamped DDFSTOP of $D8, the unit after the stop is fetched: node0072's formula, 44/50 | ADR-0026 Amendment A3 (`adr_0026_a3.txt`) | node0085 as dissent, R-DDF-D8 |
| E | *Shinobi* | a data-access Address Error stacks the address of the first instruction word not yet consumed | ADR-0011 Amendment A1 (`adr_0011_a1.txt`) | CC-47; R-AE-PREFETCH, R-AE-IR, R-AE-DOUBLE |
| F | *Last Ninja 3* | the MC68000 trace exception | ADR-0087, new (`adr_0087.txt`) | CC-48 |
| G | *Shinobi* | VPOSW bit 15 writes LOF; a non-interlaced wrap keeps it; the field ends at the line wrap | ADR-0040 Amendment A1 with ADR-0025 Amendment A1, one text (`adr_0040_a1_0025_a1.txt`) | C-IL3 re-decided, C-IL6; R-LOF-POWERON, R-KS-FIELD-US |

**Out, named:**
- *Double Dragon II*'s ADF (another dump of the disk is needed);
- the 68000's double-fault HALT (UM 6.3.10), his Q8 a, as register row R-AE-DOUBLE;
- input scripts (*Arkanoid*'s pause key, *Fire and Ice*'s load time), which are not model work;
- the 8520 datasheet as a source: not admitted, not used;
- the HAL: no code change is needed for G (`specs/pacing_313.txt`).

## What Gate 1 corrected in Gate 0's drafts

1. **D's scope.** Gate 0's "always fetch the unit after the stop" would have changed 480 further hires windows: those whose stop A1 rounds up to $D8. One of them is the AHRM's own hires scroll, $38/$D4, which would go from 41 to 42 words, against node0072. Gate 0's "$38/$D4 = 41 (unchanged)" was false for its own patch. The ratified text is Q4's literal scope (`adr_0026_a3.txt` A3.0; `specs/tools/ddf_sweep_output.txt`).
2. **G's runaway.** With the wrap tested as `vpos == count` on every colour clock, a VPOSW write clearing LOF during line 312 would let the vertical counter run on. C-IL6 moves the test under the line wrap as `>=`. That is identical on every sequence without a mid-field write.
3. **E's state.** Instead of a words-consumed counter at about 900 hot-path sites, Gate 1 keeps one field, `cur_opcode`, and a decoder on the fault path. The premise that `pc` is unmoved at the fault was checked over 633 functions (`specs/tools/ae_pc_scan_output.txt`).
4. **"WinUAE's rule" was described incompletely.** WinUAE also adjusts MOVE writes and five other instructions (`gencpu.cpp:3256-3264`, `exception_pc_offset_extra_000`). That point is DA DECIDERE 1.
5. **Citations.** These are listed in `docs/gate1/citation_check.txt`:
   - UM 6.2.4 is 6.2.5;
   - SP's bit number is node0143/0144, not node0142;
   - node0197 is quoted exactly;
   - the Copper's exclusion of $02A is node0052's "$00 to $3E", not CDANG;
   - the trace frame's return to the TRAP handler is UM 6.2.3, not 6.3.8;
   - line A/F and the STOP rule are labelled (inference, and the PRM's family text);
   - node004D's "312 PAL possible vertical positions" is now weighed in G.
6. **ADR-0026's "$DB" bound** lives in the code comment (`am_chipset.c:4073` Ref, `:4097` new), not in the ADR's text. **ADR-0009's "entry table"** is `am_cpu.c:1731`'s comment.
7. **The goldens' stage rule.** R0549's first rule (the old S hash found again) cannot fire under G, so a code-region rule is specified (`specs/goldens_plan.txt` section 3).

## Dependencies

- **R0563** (frozen 2026-11-21, on `main`) corrects the Reference first. R0565's patch is cut after it, and Gate 3 starts on that `main` (his Q11 a).
- **R0561** (the lazy CIA, held, not merged): if it lands after R0565, its catch-up must count B's Timer A underflows, in order. This is named in its register row.

## Specifications

| file | contents |
|---|---|
| `specs/spec.txt` | rules, state, changes in both trees, tests with expected values, mutants, older assertions to amend, the new machine's obligations, the Oracle, the games, performance, the board, the order of work |
| `specs/goldens_plan.txt` | regenerate and compare, with the decomposition that explains every changed line, and the new stage rule |
| `specs/reference_correction_plan.txt` | one patch, `R0565_games_corrections.patch`, thirteen files, cut after R0563's; the tag `frozen-reference-r0565` |
| `specs/pacing_313.txt` | what 313-line fields do to the board |
| `specs/tools/` | the D sweep and the E premise scan, with outputs |

## Acceptance (Gate 3 runs; Gate 4 reads)

- **On the host, per correction:** the title it frees reaches gameplay, the machine against the corrected Reference at epsilon = 0, and host tests pin each rule (spec sections A-G). Every mutant is killed.
- **The acceptance set**, *State of the Art*, *Capricorn One* and *Workbench 1.3*, plus *Spooky Town* and *Eon*: the Oracle at epsilon = 0, serial and cores. The goldens are regenerated, and every difference is explained by decomposition: the corrected Reference without G and C reproduces the old goldens exactly, and without G it differs only in C's field 57.
- **The games**, on the real patch, with the Oracle PASS:
  - Gate 0's nine runs: *Pang*, *Double Dragon* and *Shinobi* with keys, *Toki*, *Lionheart*, *Last Ninja 3*, *Arkanoid*, *Xenon*, *Turrican*;
  - the regression list Gate 0 did not run: *Bomb Jack*, *Bubble Bobble*, *Altered Beast*, *Giana Sisters*, *Samurai*, *Double Dragon* (joystick), *Fire and Ice*.
- **Performance on the host** (R0563 C-10's benchmark), with a +3 % stop threshold before the board images are built.

## Board sitting (Gate 4; his alone; his Q9 a; `spec.txt` section M)

His standing rule applies: *"dobbiamo ridurre al minimo e all'essenziale i run sulla board"*. The sitting has three rows:

1. ***Spooky Town*, rule L.** Mandatory under D-A3.8: `check_cck_structure.sh` is expected to read DIFFERS (D in `enter_one_cck`; C and G in `am_memory_read16`/`write16`). The pacing analysis predicts no change of margin from the 313-line field itself.
2. ***Workbench 1.3*, the board Oracle.** It covers the whole corrected machine on the board. After t = 5 s, `aw: fields=` reads 249/250: the board's own evidence of 313-line fields, at 49.92 Hz.
3. ***Shinobi* with the real keyboard and joystick.** This exercises B through the RP2040 and the joystick, which has never been tried (R-DM-JOY). E and G are covered on the way.

A note on the sitting is recorded in `ratifica.txt`: under G every title's output changes, and R0563 kept rows for that reason. His Q9 a stands.
