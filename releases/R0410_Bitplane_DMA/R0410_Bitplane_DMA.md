# R0410 — Bitplane DMA

**Status:** FROZEN — **Date:** 2026-08-28/29 — **New ADR:**
ADR-0026 (bitplane DMA: the fetch engine and the threaded storage
path).

Agnus's first real piece of work (Roadmap): the fetch engine,
pointers/modulos/DDF/DIW-vertical, and the slot theft — the first
real perturbation of the arbiter (H-2/H-3's first stress), with no
Denise: the observables are the arbiter, the registers and the
latches, not pixels. Single release; Gate 3 on Opus per rule 13.

## Gate history

- **Gate 0 (2026-08-28):** research record F-BP1…F-BP7 — whose
  "sweep executed and shown" claim was FALSE (counts published,
  nodes unread): the sixth completeness erratum, repaired at the
  rev-2 condition pass (F-BP8…F-BP13, the sweep genuinely run).
- **Gate 1 (2026-08-28):** ADR-0026 + design. The architectural
  centre: the **threaded storage path** — the per-CCK fetch reads
  chip storage through a call-argument view (no stored pointers, no
  cycles; ADR-0015 Decision 3 / Alternative A3's DMA sextet finally consumed by a real DMA
  participant), and the bus API grows the argument in one pass.
- **Gate 2, first attempt (2026-08-28): FAIL.** Six blockers: the
  SIXTH completeness erratum (sweep counts published, nodes unread —
  node0092's hardware mask, node0085's hardware clamp); the DDF rule
  failing its own hires anchor (39≠40 — the hires formula's "-2"
  means one block past DDFSTOP, resolved by the 8-CCK-block reading
  both figures print); `am_bus_settle`/`am_bus_instruction_boundary`
  unthreaded (the fetch dark through every boundary remainder — a
  program-content-correlated fidelity hole); the unmasked 18-bit
  pointer (UNMAPPED walk-off / silent ROM fetch under negative
  modulo); CC-15's fabricated silence hiding an unbounded denial
  loop; the unlabelled phase anchor whose one cross-check (F-BP6)
  fails by one sprite — now RUN and recorded as **DS-5** (the model
  follows the figures+grid, 2-to-1). Nine further conditions. All
  fifteen applied as revision 2; report archived.
- **Gate 2, re-attempt (2026-08-28): FAIL.** Three blockers, each
  inside a rev-2 repair: the 8-CCK block rule (adopted from attempt
  1's own recommendation) under-fetches every hires span ≡ 4 mod 8
  — replaced by the 4-CCK hires unit with the seven-case table
  (including the AHRM's hires scroll = 41) and the $D8 suppression
  now MECHANICAL; the caller enumeration missed the stopped-CPU
  `am_bus_elapse` site (eight, not seven); DS-5's "2-to-1" was a
  false majority over a structural constraint — inverted into
  **SRC-1** (node0089 CONSTRAINS the sprite release's region
  derivation; renumbered out of the DS-n namespace). Ten further
  conditions applied: the single-spelled claim scalar
  (`bpl_claimed` — the arbiter consults a recorded fact, never a
  prediction), the per-CCK modulo boundary with wrap backstop and
  the planes≤BPU gate, `steal_wait` consuming the whole reserved
  half (declared in Amends), the direct-register class named
  accurately, the even-anchor property stated, §7's ten groups in
  full, the eight-helper count fixed everywhere, the third header
  sentence and the I-6 code-comment correction scheduled. Both
  reports archived.
- **Gate 2, third attempt (2026-08-29): FAIL — but the physics is
  CLOSED.** The reviewer's own words: the DDF rule "is now correct…
  algebraically identical to F-BP2's own printed relations" (it
  re-derived all seven cases and two slot-count cross-checks); "the
  architecture (D1-D7) has not moved across three attempts and I
  found nothing wrong with it. A fourth attempt should be short."
  The three blockers were ARTIFACT CONSISTENCY: the research record
  un-revised (still carrying the retracted "2-to-1"/DS-5 — now
  inverted in place, SRC-1); the single-spelling repair absent from
  the ADR (now carried into D3 with the recompute-cost sentence
  deleted); the modulo gate's `plane <= bpu` wrong for hires (now
  mode-aware, with **CC-16** covering hires BPU=5/6). Ten further
  conditions applied, the weightiest: **DS-2's transferred trigger
  disposed** (fired at R0410 — the first DMA participant exists;
  resolved as no-lock-by-platform-doctrine on the triple TAS
  source); the `check_bus_discipline.sh` **third check** guarding
  the "terminates" downgrade; the `am_memory.h:127` amendment
  narrowed (its type-level half stays true; `am_chipset.h` forward-
  declares and never includes); the boundary's two edges settled
  (enable-independent; may fire twice per line under mid-line
  rewrites; the backstop named defensive-and-unreachable with the
  clamp as proof); BPU=3's half-theft in the suite; the homonym
  noted. All three reports archived.
- **Gate 2, fourth attempt (2026-08-29): PASS WITH CONDITIONS.**
  All three blocker repairs verified at their sources ("the physics
  did not move, the architecture did not move… I found nothing
  wrong with D1-D7"). Ten conditions — registration, coverage,
  wording — applied as revision 4: CC-16 registered with verbatim
  row; the backstop's proof corrected to both modes ($DB hires /
  $DF lores, both short of the line); the third check re-worded
  implementable (participant TUs, comment text excluded); the check
  and the forward-declaration property carried into the design;
  CC-16's suite coverage (group 4 both ways, group 8); DS-2's row
  text verbatim with the closed-history file protected; the
  light-pen latch disposed like I-6 (scope-event trigger, owner
  Francesco, verbatim row); design §6's D5(iii)/E3 discharge
  reproduced in place; attempt names disambiguated everywhere;
  the ADR bumped to revision 4 with the third FAIL recorded;
  SRC-n defined at its coinage. All four reports archived.
  ADR-0026: **Accepted subject to ratification**.
- **Gate 3 (2026-08-29, Opus, rule 13):** green — verify 26,151 →
  **26,299 / 0** (+148: the 146-check suite + the third structural
  check); sixteen mutations all caught; the casualty sweep
  attributed to THIS implementation; four rule-14 disclosures (the
  second `reserved` assertion the ADR missed; the const threading
  the accessors' own signatures forced; the mutation-found hole in
  the suite's own first draft; the mid-line BPU=7 edge, pinned and
  flagged for a one-line CC-14 clarification at ratification).
- **Gate 4 (2026-08-29):** independent confirmation; key sites read;
  all items accepted.
- **Gate 5:** this freeze. ADR-0026: **Accepted subject to
  ratification** — Francesco's, with the four-attempt delta
  explained at hand-over.
