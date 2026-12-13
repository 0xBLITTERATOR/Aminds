# R0586 — The 68000's prefetch queue, level 2 (King's Quest I, RoboCop 3; ADR-0035 Decision 7)

**Status (2026-12-13): Gate 3 DONE at the host layer (Opus, `docs/gate3_record.txt` section 28); awaiting the two-row sitting (Gate 4, Francesco's alone; `docs/gate3/run_sheet_it.txt`). Not frozen.** Gates 0-2 as recorded (Gate 2 on Opus PASS WITH CHANGES, applied and confirmed); RATIFIED 2026-12-12 (his eight "a", `docs/gate1/risposte_ratifica.txt`); Gate 3's two STOPs answered (JSR "a: passo a WinUAE (Recommended)"; "Guardia" and "Vettori", record section 14). Gate 3 figures: verify rc 0 (39,491 PASS, 0 FAIL); Oracle at epsilon = 0 serial 21/21 and cores 21/21; 37 titles Oracle PASS, only King's Quest I and RoboCop 3 change against the base and both errors are gone; goldens unchanged; host bench +2.57 / +2.92 / +2.47 % (under +3 %); check_cck_structure SC1 DIFFERS (3644 -> 3288), SC2 two DIFFERS; images `kernel8-r0586-f-spooky` 9d656d98..., `kernel8-r0586-h-kq1` 648c5494... (row 2 at least 1304 fields, no input), `kernel8-r0586-shipped` d8fb8fb0...; the foreseen failures injected, PASS. *(This line said "Nothing is ratified" until 2026-12-13, stale since the ratification of 2026-12-12. Fixed, not worked around.)*

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), row R-DM-GAMES, where R0556, R0557, R0563, R0565, R0580, R0584 and R0585 (Reference corrections) also sit. His form decisions, as received (`docs/research/games_campaign/risposta.txt` on branch `research-games-campaign`): Q2 **"a: piccole, poi prefetch (Recommended)"** (the small corrections first; the prefetch after, with a Gate 0 that looks for the source, starting only if it finds one) and **"a: prima la fonte (Recommended)"**.

## Model

- **The model actually in force: Sonnet 5.5** (the session's id `claude-sonnet-5-5`); Gate 1 was written on Sonnet 5.5.
- **Escalation, decided once (rule 13): see `docs/gate0/t4_dependency_cost.txt` section 4.** Gate 0 finds genuinely new CPU state IF the scope is the stored queue; the decision depends on his Q2.

## What opens it

The games campaign (2026-12-09/10): *King's Quest I* (Sierra's decryptor) and *RoboCop 3* (Fairlight's self-mutating chain) execute words that a real 68000 already holds in its queue; the model reads memory as it is when it consumes the word and ends in an Address Error / line-F Guru. Both trials (scratch, outside the repo) removed the Guru. ADR-0035 Decision 7 deferred "level 2" until a source is in hand.

## What Gate 0 found

- **The source** (`t1_source.txt`): the MC68000 UM and the M68000 PRM are silent on the plain 68000's queue (only the 68010's); the AHRM-family sentence (`node000C`) says the 68000 prefetches and that self-modifying code "just ahead of the program counter" may not match; the rest is hypothesis grade (vAmiga/Moira and WinUAE agree on a two-word IRD+IRC chain).
- **The current model** (`t2_current_model.txt`): level 1, a placement model without stored state; the opcode is read fresh, the extension words inline.
- **The titles** (`t3_titles.txt`).
- **Dependencies, cost, scope, escalation** (`t4_dependency_cost.txt`).

## Scope (proposed shape; Gate 1 writes the specification after his answers)

Decided by his Gate 0 answers (`docs/gate0/risposta.txt`, `risposte_seguito.txt`): **"b: parte con la deroga 6.4"**, **"b: tutte le forme come negli emulatori"**, **"a: niente piu' errore (Recommended)"**, **"a: Spooky + King's Quest I (Recommended)"**. Out, named: the cycle-exact per-instruction pipe, the handler-prefetch pair after an interrupt entry (X-P16), the faulting-refill composition (X-P5/X-P6, R-AE-PREFETCH, R-AE-FETCHPC), the 68010's loop mode.

## Authority

Manifest v2.2 → this document → the ratified ADR text → the specifications → the acceptance tests → the existing implementation (Manifest §11.1). The Frozen Reference is corrected by base plus patch (ADR-0023 A1); this would be the **twelfth** correction. §6.3 (core architecture) and §6.4 (No Fabricated Knowledge) both touch the scope: see `t4` section 5.

## Dependencies

- **Base:** `main` at `9ebca7a5` (R0585 frozen, merged).
- No other release is open besides R0585's freeze closing out.

## Gate 1 (2026-12-12, Sonnet 5.5): what is written

| document | content |
|---|---|
| `specs/spec.md` | the rule (two held words), the state in `am_cpu_t`, every event that fills, consumes or discards the queue, how the 774 inline extension reads take their value (one of them: extension word 1), bus placement unchanged (ADR-0035 level 1), the overlay case, the test plan with mutants and fail-first, the sitting plan, determinism, Smallest Correct Change |
| `specs/order_table.md` | the per-form order of refill and write, with file:line at both pins (vAmiga 7ae95310, WinUAE 975a167c); where the emulators disagree (JSR, the SR family); where the result differs from today; the SingleStepTests vectors (not used); what the table predicts on the titles in hand |
| `specs/reference_correction_plan.md` | the twelfth correction, tag `frozen-reference-r0586`, one patch on both trees (ADR-0023 A1), the 2.3.1 reading as a question |
| `specs/goldens_plan.md` | goldens expected unchanged; a changed line stops the Gate |
| `docs/gate1/adr_amendments.txt` | ADR-0035 A1 (CC-51, declared convention under 6.4) and five annotations (ADR-0013 D5, ADR-0015 D13(i), ADR-0035 D1, ADR-0065 scope line, REFERENCE_SCOPE row 0035): PROPOSED, not placed (6.3) |
| `docs/gate1/register_row.txt` | CC-51, R-PQ-DISAGREE, R-PQ-DMA; what stays open, named |
| `docs/gate1/citation_check.txt` | what was re-read, how, and what was not |
| `docs/gate1/ratification_questions.txt` | eight questions, Italian, Recommended first |

**Findings against the option text he was given at Gate 0** (`docs/gate0/risposte_seguito.txt`, Q1 option b: OUR wording, not his; put to him as Q3): (1) the word right after any memory-writing instruction is held, not only after read-modify-write forms, because it was read before the write; Gate 0's probe found ZERO writes to the next opcode in all 35 titles and the acceptance set, RoboCop 3 alone has one (`docs/gate0/evidence/pf_exposure.tsv`, column `next_opcode_word`); (2) "MOVE to (xxx).L from memory" is as today under the emulators' order.

**Escalation (decided once at Gate 0):** Gate 2 on Opus (`gate-architecture-review`, blind), Gate 3 on Opus (`gate-new-mechanism-implementation`) after Gate 2 passes; Gates 4, 5 on Sonnet. Not re-decided here.
