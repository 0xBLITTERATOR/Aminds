# R0565 — The games: seven model corrections found by the survey of "Aminds game"

**Status (2026-11-21): Gate 0 DONE, PROPOSED — awaiting Francesco's answers (`docs/gate0/domande.md`).** Nothing is ratified; no `src/` or `reference/` file has changed on any branch.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), row R-DM-GAMES, where the Reference corrections R0556, R0557 and R0563 also sit.

**Model.** Opus 5.5, the session in force (a rule-14 deviation: the default is Sonnet). Gate 0 found genuinely new CPU state and a new CPU mechanism (E, F below), so the escalation is decided once for the release (rule 13): **Gate 2 blind on Opus, Gate 3 on Opus**; Gates 4-5 by the ordinary rules.

## What opens it

- His survey request: *"prova ad avviare tutti i giochi che ci sono nella cartella Aminds game"*, then *"devi capire qual e' il motivo e proporre una soluzione"* (branch `research-games-survey`).
- His decision, as received: **"ok vorrei che facessi un'unica release che corregge tutti i giochi."** (2026-11-21; R-DM-GAMES).

## What Gate 0 established (host only)

Per title (`docs/gate0/t1_titles.md`):

| title | what stops it | class | fix |
|---|---|---|---|
| *Pang* | WORDSYNC gate opened by a sync seen while disk DMA is off | model | A |
| *Double Dragon*, *Shinobi* with keys | CIA serial output not modelled: SP never comes | model | B |
| *Toki* | chip RAM not decoded at $080000-$1FFFFF (trainer at $0F0000) | model | C |
| *Lionheart* (trainer text) | hires fetch at DDFSTOP $D8 one word short (43, not 44) | model | D |
| *Shinobi* (1st protection) | address-error frame stacks the instruction's own PC | model | E |
| *Last Ninja 3* (after disk 2) | 68000 trace exception not modelled | model | F |
| *Shinobi* (2nd protection) | VPOSW's long-frame bit ignored; non-interlaced field forced short | model | G |
| *Arkanoid* | the script's SPACE is the game's pause key | script | — |
| *Fire and Ice* | the level loads for about four minutes, then plays | script/time | — |
| *Last Ninja 3*, slow load | the program's own motor-off/decrunch/spin-up pace | program | — |
| *Double Dragon II* | bad ADF ("z" is 0 bytes) | ADF | — |

Each model fix was proved by a scratch change compiled into **both** the machine and the Frozen Reference: the title then reaches its gameplay, and the Perceptual Oracle passes at epsilon = 0 (`t1`). The combined scratch variant (all seven) also passes on *Arkanoid* and *Fire and Ice*.

## Scope (proposed)

**In:** the seven model corrections A-G, in the Frozen Reference (base plus patch, ADR-0023 A1) and in the new machine, each under its own ADR text (`docs/gate0/t4_adr_drafts.md`):
- A — ADR-0031 Amendment A3 (the starting DSKLEN write closes the WORDSYNC gate);
- B — ADR-0022 Amendment A2 (SDR output mode: 16 Timer A underflows, then SP);
- C — ADR-0016 Amendment A1 (chip RAM repeats through $1FFFFF; H-M2 re-decided for that range);
- D — ADR-0026 Amendment A3 (the hires last fetch unit is whole at $D8: node0072's formula);
- E — ADR-0011 Amendment A1 (the address-error frame's PC is advanced past the words consumed);
- F — ADR-0087, new (the MC68000 trace exception);
- G — ADR-0040 Amendment A1 with an ADR-0025 D4 amendment (VPOSW bit 15 writes LOF; a non-interlaced wrap keeps it).

**Out, named:**
- *Double Dragon II*'s ADF (another dump of the disk is needed);
- the 68000's double-fault HALT (UM 6.3.10): recommended out, as a register row (question Q8);
- input scripts (Arkanoid's pause key, Fire and Ice's load time): not model work;
- the 8520 datasheet as a source: not admitted, not used.

## Dependencies

- **R0563** (being frozen now) corrects the Reference first; R0565's patch is cut after it, and its Gate 3 starts on the `main` that carries R0563.
- **R0561** (the lazy CIA, held, not merged): if it lands after R0565, its catch-up must count B's Timer A underflows. That is named in its row.
- **G changes every field after Kickstart's boot** (313 lines instead of 312, 49.92 Hz instead of 50.08 Hz). The goldens of the acceptance set are regenerated. The HAL's field pacing and presentation are checked at Gate 1 (`t3`).

## Acceptance (Gate 3 defines, Gate 4 runs)

- On the host, per fix: the title it frees reaches gameplay, with the machine against the corrected Reference at epsilon = 0. Host tests pin each rule.
- The acceptance set's goldens are regenerated and compared. Every difference is explained (`t3`): *State of the Art*, *Capricorn One*, *Workbench 1.3*, plus *Spooky Town* and *Eon*, old Reference against new.
- Rule L on *Spooky Town* on the board: the F image's per-colour-clock function will not keep the base's structure (`t3`; check_cck_structure.sh reads DIFFERS). D-A3.8 then makes a Spooky Town rule-L row mandatory.

## Board sitting (minimal; `docs/gate0/sitting_plan.md`)

His standing rule applies: *"dobbiamo ridurre al minimo e all'essenziale i run sulla board"*. Only rows the PC cannot decide:

1. **Spooky Town, rule L.** Mandatory: the per-colour-clock function changes shape (D), and so do am_memory_read16 and write16 (C, G).
2. **Workbench 1.3, board Oracle.** It covers the whole corrected machine on the board, including G's 313-line field and its 49.92 Hz field rate.
3. **Shinobi, played with the real keyboard and the real joystick.** Only the board has the real input path:
   - B through the USB keyboard and the RP2040;
   - the joystick, never tested (R-DM-JOY);
   - E and G are covered on the way.

Pang, Toki, Lionheart and Last Ninja 3 are not rows. Once row 2 passes, their behaviour on the board is the PC's (Oracle equivalence), and none of them adds an input or display path the board has not shown.
