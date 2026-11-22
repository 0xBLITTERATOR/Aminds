# R0565 — The games: seven model corrections found by the survey of "Aminds game"

**Status: FROZEN 2026-11-22** (`docs/gate5_freeze.txt`), by his choice, as received, *"a: congela e unisci (Recommended)"* (without a further boot): the seven corrections A-G in both trees (Gate 3, code commit `df21fe79`; `docs/gate3_record.md`), D's clause in its equivalent text t7c by ADR-0026 A3's addendum D-A3.1 (A3.2) (RATIFIED 2026-11-22, "a: ratifico (Recommended)"; code commit `db70243a`; `docs/gate4/t7c_record.md`); the sitting's three rows PASS (`docs/gate4/sitting_notes.md`): *Spooky Town* rule L in all 79 windows on the c3 image `8d83b210...` (boot 3, t = 10 +186 us), the board Oracle on *Workbench 1.3* over 10,720 fields (boot 2, standing for t7c by his "a: vale, un solo avvio (Recommended)"), *Shinobi* with the real keyboard and joystick (boot 1, "tutto ok"); the c3 recipe rebuilds the sat image byte for byte from the freeze commit and from the merge commit on `main`; tag `frozen-reference-r0565` (the Reference's eighth correction, `reference/corrections/R0565_games_corrections.patch`); merged to `main`; shipped image `kernel8-r0565-shipped.img`. *(2026-11-22: the status below said Gate 3 was next, true only until Gates 3 and 4 and the freeze; it was not brought up to date through them. Fixed, not worked around.)*

**Earlier status:** **Status (2026-11-22): Gate 2 PASSED WITH CONDITIONS at attempt 2 (targeted, blind, Opus; `docs/gate2/blind_review_2.md`); C-1..C-7 and N-1..N-4 applied (`docs/gate2/response_2.md`); no rule changed; no further blind attempt (the review's own words). Next: Gate 3 (Opus), on a `main` that carries R0563.** This document is RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (the Gate 2 rework; first ratified text eb8c6adf).
- **His words, as received:** *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"* (`docs/gate0/risposte.md`, "Advance ratification", with its bounds). They ratify the amendment texts, ADR-0087, this document and the specs, within his Q1-Q11.
- **The five points outside those bounds are decided** by his answers, as received (`docs/gate0/risposte.md`, 2026-11-22): E-1 *"a: solo questa istruzione (Recommended)"*; G4 *"a: solo l'accensione (Recommended)"*; CC-45, C-IL7's line-312 case and CC-48 (1) *"a: tutte raccomandate (Recommended)"*. The sitting is decided too: *"a: tre righe (Recommended)"*.
- **Gate 2, attempt 1** (blind, Opus; `docs/gate2/blind_review_1.md`): BLOCKED on findings 1 and 2, with conditions 3-12 and notes N1-N6. Every item is applied in the texts and specs; none changes a rule A-G (`docs/gate2/response_1.md`). Finding 2's evidence was measured on the host: two VPOSW writes, both $8001 from $FCAF90 (`docs/gate2/evidence/vposw_values.txt`).
- **Gate 2, attempt 2** (targeted, blind, Opus): PASS WITH CONDITIONS C-1..C-7. C-1 names A1's surviving grounds after A3 and adds a DA SAPERE line to `ratifica.md`. C-2..C-7 are test fixes (T-F6, T-F3, E-M3, T-E-PREMISE, B-M4's killer, ADR-0087's T-F2). N-1..N-4 are labels and statements. All are applied, and none changes a rule.
- **Next:** Gate 3 (Opus) on a `main` that carries R0563.

*(2026-11-22: this said a targeted blind re-review was next, true only until attempt 2. Fixed, not worked around.)*

*(2026-11-22: this said "Gate 1 DONE", that five points waited for his answer, and that the blind Gate 2 was next, true only until his answers and Gate 2's attempt 1. Fixed, not worked around.)*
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
| A | *Pang* | the DSKLEN write that starts the transfer closes the WORDSYNC gate | ADR-0031 Amendment A3 (`adr_0031_a3.md`) | CC-42 |
| B | *Double Dragon*, *Shinobi* with keys | SDR output mode: 16 Timer A underflows, then SP | ADR-0022 Amendment A2 (`adr_0022_a2.md`; A1 is R0561's, held) | CC-43, CC-44, CC-45 |
| C | *Toki* | chip RAM repeated through $1FFFFF, address AND $7FFFF; H-M2 re-decided for that range | ADR-0016 Amendment A1 (`adr_0016_a1.md`) | CC-46; R-CHIP-OVL |
| D | *Lionheart* | in hires, at a clamped DDFSTOP of $D8, the unit after the stop is fetched: node0072's formula, 44/50 | ADR-0026 Amendment A3 (`adr_0026_a3.md`) | node0085 as dissent, R-DDF-D8 |
| E | *Shinobi* | a data-access Address Error stacks the address of the first instruction word not yet consumed | ADR-0011 Amendment A1 (`adr_0011_a1.md`) | CC-47; R-AE-PREFETCH, R-AE-FETCHPC, R-AE-IR, R-AE-DOUBLE |
| F | *Last Ninja 3* | the MC68000 trace exception | ADR-0087, new (`adr_0087.md`) | CC-48 |
| G | *Shinobi* | VPOSW bit 15 writes LOF; a non-interlaced wrap keeps it; the field ends at the line wrap | ADR-0040 Amendment A1 with ADR-0025 Amendment A1, one text (`adr_0040_a1_0025_a1.md`) | C-IL3 re-decided, C-IL7 (spelled C-IL6 until the Gate 2 rework, finding 12); R-LOF-POWERON, R-KS-FIELD-US |

**Out, named:**
- *Double Dragon II*'s ADF (another dump of the disk is needed);
- the 68000's double-fault HALT (UM 6.3.10), his Q8 a, as register row R-AE-DOUBLE;
- input scripts (*Arkanoid*'s pause key, *Fire and Ice*'s load time), which are not model work;
- the 8520 datasheet as a source: not admitted, not used;
- the HAL: no code change is needed for G (`specs/pacing_313.md`).

## What Gate 1 corrected in Gate 0's drafts

1. **D's scope.** Gate 0's "always fetch the unit after the stop" would have changed 480 further hires windows: those whose stop A1 rounds up to $D8. One of them is the AHRM's own hires scroll, $38/$D4, which would go from 41 to 42 words, against node0072. Gate 0's "$38/$D4 = 41 (unchanged)" was false for its own patch. The ratified text is Q4's literal scope (`adr_0026_a3.md` A3.0; `specs/tools/ddf_sweep_output.txt`).
2. **G's runaway.** With the wrap tested as `vpos == count` on every colour clock, a VPOSW write clearing LOF during line 312 would let the vertical counter run on. C-IL7 (Gate 1 spelled it C-IL6) moves the test under the line wrap as `>=`. That is identical on every sequence without a mid-field write.
3. **E's state.** Instead of a words-consumed counter at about 900 hot-path sites, Gate 1 keeps one field, `cur_opcode`, and a decoder on the fault path. The premise that `pc` is unmoved at the fault was checked over 633 functions (`specs/tools/ae_pc_scan_output.txt`).
4. **"WinUAE's rule" was described incompletely.** WinUAE also adjusts MOVE writes and five other instructions (`gencpu.cpp:3256-3264`, `exception_pc_offset_extra_000`). That point was put to him as E-1, and he chose (a): this instruction's own words only (R-AE-PREFETCH).
5. **Citations.** These are listed in `docs/gate1/citation_check.md`:
   - UM 6.2.4 is 6.2.5;
   - SP's bit number is node0143/0144, not node0142;
   - node0197 is quoted exactly;
   - the Copper's exclusion of $02A is node0052's "$00 to $3E", not CDANG;
   - the trace frame's return to the TRAP handler is UM 6.2.3, not 6.3.8;
   - line A/F and the STOP rule are labelled (inference, and the PRM's family text);
   - node004D's "312 PAL possible vertical positions" is now weighed in G.
6. **ADR-0009's "entry table"** is `am_cpu.c:1731`'s comment. *(Gate 1 also said here that ADR-0026's "$DB" bound lived only in a code comment. That was false: it is ADR-0026 Decision 2's own text, `docs/adr/0026-bitplane-dma.md:167-169`, and A1 relies on it. Gate 2 condition 3; fixed, not worked around. The bound and A1's dependent sections are annotated, `adr_0026_a3.md` A3.5.)*
7. **The goldens' stage rule.** R0549's first rule (the old S hash found again) cannot fire under G, so a code-region rule is specified (`specs/goldens_plan.md` section 3).

## What the Gate 2 rework (attempt 1) changed

All the items are in `docs/gate2/response_1.md`, with file:line. None changes a rule A-G. In brief:
- **E (finding 1).** The instruction-fetch stacked PC is kept, out of scope. It is disclosed as a divergence from UM 6.3.9.1 and rowed as R-AE-FETCHPC.
- **E (conditions 5 and 6).**
  - The decoder table is completed: the CCR/SR immediates, the line-E register shifts, MOVE's size in bytes.
  - T-E-LEN is scoped to opcodes that can raise a data Address Error, and a dynamic premise test is added.
  - T-E6 uses `CMP.W (d16,PC),D0`.
  - The stack cases run in user mode.
- **G (finding 2).** Two VPOSW writes, not one, measured with value and writer; goldens check (2) is rewritten.
- **G (condition 11).** The interlace phase after Kickstart's write is stated (the first interlaced field is short).
- **G (condition 12).** C-IL6 is renamed C-IL7.
- **G (N2).** node0171 is weighed for G4.
- **D (condition 3).** The annotation list is completed: ADR-0026 D2's bound, A1's dependent sections, the comments, the test oracle and checks. The two A1 dissents are counted under A3.
- **C (condition 4).** WinUAE's ROM overlay through $1FFFFF is recorded as dissent (R-CHIP-OVL), with vAmiga and node0171.
- **F (conditions 7, 8 and 9).**
  - `trace_pending` is cleared on a failed execution (ADR-0015 D6's retry).
  - The clause's exact place is after `cpu_word_cycles = 0`, in the new machine's static `machine_step`.
  - T-F6 raises its own request, the setup is fixed, and CHK and TRAPV cases are added.
- **B (condition 10, N3, N4 and N5).**
  - The tick's redundant SPMODE test is dropped, and the invariant is asserted.
  - R0561's row is made exact.
  - Kickstart's handshake offsets are cited.
  - The write-against-underflow order is stated.

## Dependencies

- **R0563** (frozen 2026-11-21, on `main`) corrects the Reference first. R0565's patch is cut after it, and Gate 3 starts on that `main` (his Q11 a).
- **R0561** (the lazy CIA, held, not merged): if it lands after R0565, its catch-up must count B's Timer A underflows, in order. This is named in its register row.

## Specifications

| file | contents |
|---|---|
| `specs/spec.md` | rules, state, changes in both trees, tests with expected values, mutants, older assertions to amend, the new machine's obligations, the Oracle, the games, performance, the board, the order of work |
| `specs/goldens_plan.md` | regenerate and compare, with the decomposition that explains every changed line, and the new stage rule |
| `specs/reference_correction_plan.md` | one patch, `R0565_games_corrections.patch`, thirteen files, cut after R0563's; the tag `frozen-reference-r0565` |
| `specs/pacing_313.md` | what 313-line fields do to the board |
| `specs/tools/` | the D sweep and the E premise scan, with outputs |

## Acceptance (Gate 3 runs; Gate 4 reads)

- **On the host, per correction:** the title it frees reaches gameplay, the machine against the corrected Reference at epsilon = 0, and host tests pin each rule (spec sections A-G). Every mutant is killed.
- **The acceptance set**, *State of the Art*, *Capricorn One* and *Workbench 1.3*, plus *Spooky Town* and *Eon*: the Oracle at epsilon = 0, serial and cores. The goldens are regenerated, and every difference is explained by decomposition: the corrected Reference without G and C reproduces the old goldens exactly, and without G it differs only in C's field 57.
- **The games**, on the real patch, with the Oracle PASS:
  - Gate 0's nine runs: *Pang*, *Double Dragon* and *Shinobi* with keys, *Toki*, *Lionheart*, *Last Ninja 3*, *Arkanoid*, *Xenon*, *Turrican*;
  - the regression list Gate 0 did not run: *Bomb Jack*, *Bubble Bobble*, *Altered Beast*, *Giana Sisters*, *Samurai*, *Double Dragon* (joystick), *Fire and Ice*.
- **Performance on the host** (R0563 C-10's benchmark), with a +3 % stop threshold before the board images are built.

## Board sitting (Gate 4; his alone; his Q9 a; `spec.md` section M)

His standing rule applies: *"dobbiamo ridurre al minimo e all'essenziale i run sulla board"*. The sitting has three rows:

1. ***Spooky Town*, rule L.** Mandatory under D-A3.8: `check_cck_structure.sh` is expected to read DIFFERS (D in `enter_one_cck`; C and G in `am_memory_read16`/`write16`). The pacing analysis predicts no change of margin from the 313-line field itself.
2. ***Workbench 1.3*, the board Oracle.** It covers the whole corrected machine on the board. After t = 5 s, `aw: fields=` reads 249/250: the board's own evidence of 313-line fields, at 49.92 Hz.
3. ***Shinobi* with the real keyboard and joystick.** This exercises B through the RP2040 and the joystick, which has never been tried (R-DM-JOY). E and G are covered on the way.

A note on the sitting was put to him: under G every title's output changes, and R0563 had kept rows for that reason. His answer, as received: *"a: tre righe (Recommended)"*. The three rows stand.
