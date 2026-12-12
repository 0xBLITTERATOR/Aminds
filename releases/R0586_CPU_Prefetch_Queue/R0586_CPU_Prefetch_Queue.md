# R0586 — The 68000's prefetch queue, level 2 (King's Quest I, RoboCop 3; ADR-0035 Decision 7)

**Status (2026-12-12): Gate 0 OPEN, research record written, questions to Francesco pending (`docs/gate0/domande.txt`). Nothing is ratified.** No code under `src/` or `reference/` is changed by Gate 0.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), row R-DM-GAMES, where R0556, R0557, R0563, R0565, R0580, R0584 and R0585 (Reference corrections) also sit. His form decisions, as received (`docs/research/games_campaign/risposta.txt` on branch `research-games-campaign`): Q2 **"a: piccole, poi prefetch (Recommended)"** (the small corrections first; the prefetch after, with a Gate 0 that looks for the source, starting only if it finds one) and **"a: prima la fonte (Recommended)"**.

## Model

- **The model actually in force: Sonnet 5.5** (the session's id `claude-sonnet-5-5`).
- **Escalation, decided once (rule 13): see `docs/gate0/t4_dependency_cost.txt` section 4.** Gate 0 finds genuinely new CPU state IF the scope is the stored queue; the decision depends on his Q2.

## What opens it

The games campaign (2026-12-09/10): *King's Quest I* (Sierra's decryptor) and *RoboCop 3* (Fairlight's self-mutating chain) execute words that a real 68000 already holds in its queue; the model reads memory as it is when it consumes the word and ends in an Address Error / line-F Guru. Both trials (scratch, outside the repo) removed the Guru. ADR-0035 Decision 7 deferred "level 2" until a source is in hand.

## What Gate 0 found

- **The source** (`t1_source.txt`): the MC68000 UM and the M68000 PRM are silent on the plain 68000's queue (only the 68010's); the AHRM-family sentence (`node000C`) says the 68000 prefetches and that self-modifying code "just ahead of the program counter" may not match; the rest is hypothesis grade (vAmiga/Moira and WinUAE agree on a two-word IRD+IRC chain).
- **The current model** (`t2_current_model.txt`): level 1, a placement model without stored state; the opcode is read fresh, the extension words inline.
- **The titles** (`t3_titles.txt`).
- **Dependencies, cost, scope, escalation** (`t4_dependency_cost.txt`).

## Scope (proposed shape; Gate 1 writes the specification after his answers)

Decided by his Q1/Q2 in `domande.txt`. Out, named: the cycle-exact per-instruction pipe, the handler-prefetch pair after an interrupt entry (X-P16), the faulting-refill composition (X-P5/X-P6, R-AE-PREFETCH, R-AE-FETCHPC), the 68010's loop mode.

## Authority

Manifest v2.2 → this document → the ratified ADR text → the specifications → the acceptance tests → the existing implementation (Manifest §11.1). The Frozen Reference is corrected by base plus patch (ADR-0023 A1); this would be the **twelfth** correction. §6.3 (core architecture) and §6.4 (No Fabricated Knowledge) both touch the scope: see `t4` section 5.

## Dependencies

- **Base:** `main` at `9ebca7a5` (R0585 frozen, merged).
- No other release is open besides R0585's freeze closing out.
