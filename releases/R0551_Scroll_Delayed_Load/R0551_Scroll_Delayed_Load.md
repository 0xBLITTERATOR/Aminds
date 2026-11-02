# R0551 - Scroll Delayed Load: BPLCON1's scroll as a delayed load, the dash right of the ribbon removed (R-CAPRI-LINE, ADR-0037 D3)

**Status: Gate 0 answered 2026-11-02. Francesco verbatim: "R0551: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 a".** As put to him (`docs/q_domande.md`):
- Q1 (a): proceed; the final model is fixed at Gate 1 on the photographs.
- Q2 (a): vAmigaTS's real-A500 photographs (`Denise/Registers/BPLCON1/timing1..5`) are admitted as hypothesis-grade evidence and the test instrument. They are never a source and never copied.
- Q3 (a): Gate 1 decides the mid-line *decrease* case from the five photographs, and reproduces it if they show the gap.
- Q4 (a): C-DN1's BPLCON1 test and `test_denise_hoists` are rewritten where they live, and C-DN1 is annotated in ADR-0037.
- Q5 (a): Gates 0, 1, 4 and 5 run on Sonnet; Gate 2 (a blind review, before Gate 3) and Gate 3 run on Opus.
- Q6 (a): the sitting has three F images and two H images, as R0549's.
- Q7 (a): one visit with two image sets, the Denise correction alone first and then the image integrated with R0550.
- Q8 (a): no write test at this sitting; R-WRITETEST-R0549 stays open.

**Gate 1 written 2026-11-02** (Sonnet 5.5; `docs/adr_0037_a1.md` revision 1, `specs/scroll_delayed_load.md`, `docs/gate1_photographs.md`, `docs/domande_ratifica.md`, `docs/sources/verify_quotes_gate1.sh`, `docs/gate1_evidence/`, `docs/gate1_scratch/`). **The model:** each word loads into the serializer 6 + 2*d periods after its landing (d as the register stands then), the pixel appearing as it loads; a delay change moves pending loads and never a pixel shown; a word whose load point has passed waits a whole word and is lost if the next loads first; three words wait at most. **The five photographs show the decrease gap** (16 - N pixels when the load was missed, none after it) **and the final model reproduces it**; the increase and the decrease are matched on all five tests except the residuals declared in `docs/gate1_photographs.md` section 5 (timing1 N = 6, the hires left-gap start, odd/even untested). **The three titles, every field, machine and Reference:** *State of the Art* 0 of 12,800, *Workbench 1.3* 0 of 6,000, *Capricorn One* 804 of 12,000 (the same 804 as the prototype), END `15b04598f6018151` becomes `26f31b66fe4dd40a`. **Awaiting:** his answers to `docs/domande_ratifica.md` (D1-D3 and the ratification), then the blind Gate 2 on Opus, before Gate 3.

**Gate 2 blind review 1 (Opus), 2026-11-02: FAIL with bounded remediation** (`docs/gate2_blind_review_1.md`, C1-C11; C1-C4 blocking). **Q2's admission extended, Francesco verbatim 2026-11-02: "a"** (see "His decisions"). **Next: the Gate 1 revision (Sonnet)**: read the 24 further photographed tests, discharge C1-C11, re-present D1.

*(Before: Status: DRAFT, Gate 0 written (2026-11-01); NOT OPENED as a release until Francesco answers `docs/q_domande.md`.)*

**The orchestrating session's check (Opus 5.5, 2026-11-01).** The prototype's numbers were recounted from the scratch outputs (`/home/francesco/aminds-build/r0551-gate0/out/`, `dash_base.txt`, `dash_proto.txt`), not taken from the report:
- *Capricorn One*: 804 of 12,000 `F` lines differ, all in fields 3,673..4,689, and only in the frame-hash column. Audio hash, samples, lines and the last column are equal on all 12,000.
- *State of the Art*: 0 of 12,800 differ. *Workbench 1.3*: 0 of 6,000.
- Fields with a run starting at column 776: 726 before, 0 after.

**Model in force for this step: Sonnet 5.5** (`claude-sonnet-5-5`), the Gate Model Policy default for Gate 0; no deviation. The model decision for the release (Gates 2 and 3 escalated to Opus, decided once) is in `docs/gate0_research.md` section 7.

**Kind:** a **Reference-correcting release** (Manifest sections 28.5, 31.4) by base plus patch (`reference/README.md`, ADR-0023 Amendment A1). Its precedents are R0530, R0531 and R0549 (`releases/R0549_Blitter_Idle_Correction/`). It amends ratified ADR-0037 (D3, convention C-DN1's BPLCON1 clause, a new convention C-DN11), so it needs **Francesco's ratification** before Gate 3 (section 6.3).

**Branch:** `r0551-gate0` (worktree `/home/francesco/projects/r0551-wt`), from `main` `da528858`.

## Why now

R-CAPRI-LINE (`docs/research/r_capri_line/findings.md`): in *Capricorn One*, fields about 3,673-4,689, the Copper writes the next line's BPLCON1 at colour clock 194 while the current line is still inside the display window. On a line where the scroll jumps 0 -> 15, Denise's history-register tap (ADR-0037 D3, `src/machine/am_denise.c:1222-1227`; the Reference's `reference/src/machine/am_chipset.c:8932-8935`) reads 15 pixels further back and re-shows the ribbon's last pixels 15 lores pixels to the right: a dash of 2-24 pixels that climbs one line per field. The Reference renders the same dash (Oracle at epsilon = 0).

His decision, 2026-11-01, verbatim: **"ordine: a con aggiunta della rimozione della linea su caprocorn on"** (R0550 first, then R0551, then the Components on Cores closure audit; the dash's removal added).

His instruction for this Gate 0, 2026-11-01, verbatim (relayed by the coordinating session): **"R0551 deve: provare la modifica su una copia di prova, per vedere se la lineetta sparisce davvero e se cambia qualcos'altro nei tre titoli."** Done: `docs/gate0_research.md` section 4.

## Gate 0 in one paragraph

No primary source decides the mechanism (the AHRM is silent on a BPLCON1 change in mid-line). **One original-hardware photograph was found, hypothesis-grade:** vAmigaTS's `Denise/Registers/BPLCON1/timing1..5` tests change BPLCON1 mid-line and ship photographs of a real A500; `timing1`'s shows black gaps at a mid-line increase (and at the decrease), where our machine shows none. WinUAE `975a167c` and vAmiga `7ae95310` model a delayed load. A **scratch prototype** (delayed load modelled on the tap) removes the dash in all 804 affected *Capricorn One* fields, changes **no other pixel** of the three titles (0 fields of *State of the Art* and *Workbench 1.3*, 804 of 12,000 of *Capricorn One*, one line each, 16,416 pixels, all inside the dash's line), changes **no audio or timing hash**, keeps the Reference equal to the machine, and breaks exactly one Denise suite assertion (C-DN1's BPLCON1 clause) plus the preserved reference of `test_denise_hoists`. The prototype is a candidate, not the model: the decrease is open.

## Scope (proposed, to be settled at Gate 1)

- **ADR-0037 Amendment A1:** D3 step 3 (the scroll as a delayed load of the serializer; the 6-period latency stays), C-DN1's BPLCON1 clause, new **C-DN11**, the "history tap" rationale and the rejected-alternative text annotated, ADR-0053's and ADR-0042's cross-annotations.
- **The change in both trees:** `src/machine/am_denise.c` (+ `include/aminds/am_denise.h`) and, by `reference/corrections/R0551_scroll_delayed_load.patch`, `reference/src/machine/am_chipset.c` (+ `include/aminds/am_chipset.h`), and the new tag `frozen-reference-r0551`.
- **Suites re-derived where they live**, new cases in this release's `tests/host/`, **`golden/`** regenerated-and-compared (only *Capricorn One* moves, measured), **the Oracle at epsilon = 0 on the three titles**, **the pins re-cut** (B12, CS7, RB4/RB5, R0531's and R0549's guards, the two mutant baselines), a blast-radius sweep.
- **The board images and baselines rebuilt**, and a board sitting by Francesco (F images on the three titles, H images for the board Oracle), possibly combined with R0550's.

## Out of scope

- **R-CAPRI-LEFTCOL** (the orange screen cut at the left), R0550's presented area, every HAL file, `tools/`, `third_party/`.
- Anything in the fetch, the Copper, the window, sprites, colour selection: unchanged.
- **HIRES with a delay above 7 lores pixels** beyond what the model needs; **AGA/ECS** scroll bits (Roadmap scope).

## Dependencies and order

- **R0550** (Presented Area, Platform Output) is prepared in parallel. The two share no source file (R0550: presentation and board; R0551: Denise and the Reference). Integration is serialised. A combined board sitting is possible (`docs/q_domande.md` Q7).
- **R0548** is not opened. **The closure audit** comes after, and should state that the acceptance (R0546 sitting (b2)) was read on `frozen-reference-r0531` and moved by R0549 and R0551.

## Gates (planned)

| Gate | model | state |
|---|---|---|
| 0 | Sonnet | **DONE 2026-11-01** (`docs/gate0_research.md`, `docs/q_domande.md`) |
| 1 | Sonnet | **DONE 2026-11-02** (`docs/adr_0037_a1.md`, `specs/scroll_delayed_load.md`, `docs/gate1_photographs.md`, `docs/domande_ratifica.md`); awaits his answers |
| 2 | **Opus** (`gate-architecture-review`, blind, **before** Gate 3) | **blind review 1 DONE 2026-11-02: FAIL with bounded remediation, C1-C11** (`docs/gate2_blind_review_1.md`); C1's evidence extension answered "a" (Q2 estesa); **Gate 1 revision next (Sonnet)**, then a second blind review if the revision moves the model. Originally: new Denise state, two code bases, hypothesis-grade evidence; the brief should ask about `den_hist`'s retirement, the load offset and the hires residual |
| 3 | **Opus** (`gate-new-mechanism-implementation`) | the patch, the suites, `golden/`, the pins |
| 4 | Sonnet | host: `verify` on a clean clone, Oracle epsilon = 0, tripwire and speedup read on the host; board sitting is Francesco's alone |
| 5 | Sonnet | freeze, tag `frozen-reference-r0551`, merge to `main`, registers, `CLAUDE.md`, delivery directory |

## His decisions

- 2026-11-01, verbatim: "ordine: a con aggiunta della rimozione della linea su caprocorn on".
- 2026-11-01, verbatim: "R0551 deve: provare la modifica su una copia di prova, per vedere se la lineetta sparisce davvero e se cambia qualcos'altro nei tre titoli."
- 2026-11-02, verbatim: "R0551: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 a" (Gate 0's questions).
- 2026-11-02, verbatim: "a", answering the session's question after Gate 2's B1 (`docs/q_domande.md`, "Q2 estesa"): **Q2's admission is extended, on the same terms, to every photographed vAmigaTS test the blind review named** (BPLCON1 overscan1-6 and overscan1b-6b, simple0-14, bpl0dat1-4; Agnus/Copper copbpl1-3, copbpl1h, copbpl2h; BPLCON0 hilo): hypothesis-grade evidence, never a source, never copied into the tree; the OCS photographs weigh above the ECS ones.
- Awaiting: the Gate 1 revision (Sonnet) that reads them and discharges C1-C11, then `docs/domande_ratifica.md` re-presented (D1 re-framed per C2) and the ratification line "R0551 A1: sì".
