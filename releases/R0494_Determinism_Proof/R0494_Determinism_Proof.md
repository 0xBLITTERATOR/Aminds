# R0494 — DTP Research Release H: the determinism and synchronisation proof

**OPENED 2026-09-23** under the Deterministic Temporal Parallelism research
track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §4, letter H), after
R0493 froze. Research only: no `src/` change, no ADR touched, no board
step. Owner: the DTP track.

## Objective (brief §12, §13, §17 H)

Challenge G's two supported Class D candidates — the blitter's per-slot
work across cores under compute-or-adopt, and the platform's presentation
worker — with the brief's adversarial cases; define the serial model as
the reference semantics and show, item by item through §12's list, how
each candidate preserves it; quantify each candidate's synchronisation
requirement; name what cannot be bounded without a second core and what
can be measured on the host.

## Gate 0

No new measurement: H argues from A–G's [D]/[M] properties. Sources cited
by line: R0493 §2.1/§2.4/§4, R0492 §2.2–2.4/§3, R0491 §3.1/§3.3/§3.8/§4.3,
R0490 `:243`, `:246`, `:348–352`, `:465–466`, `:503–508`, `:513–515`,
`:551–560`, `:574–695`, `:585`, `:600–616`, `:666–672`, `:686–688`,
`:588`, `:624`, `:630–634`, `:672–676`, `:704–708`, `:922–998`, `:1007–1015`, R0487 `:242`, `:274–283`, R0485 `:31–36`, `:43–55`, `:186`; R0486
`:96–120`, §4; ADR-0036 D2, ADR-0037 D5/C3 (`:491–498`), ADR-0046 D2,
ADR-0048 `:22–33`, ADR-0052 D1/D2/A1.1 (`:371–380`), ADR-0058 A2; the
execution document `:662`, `:713–720`, `:1217–1220`, Sec. 7, 10, 13, 18.2,
21.1; R0490 `:237–238`, `:561–562`, `:623–626`, `:713–715`; R0491 `:211`;
`am_chipset.c:2377`, `:842–868`, `:877`, `:6690–6732`, `:6720–6731`,
`:6716`, `:6771`, `:6775–6796`, `:6780`, `:6786–6795`, `:6802`, `:6829–6858`,
`:6868–6877`, `:6920–6925`, `:6934–6938`, `:6946–6956`, `:7002–7010`, `:7016`, `:7023–7027`,
`:7043–7053`, `:7068–7086`, `:7097–7098`, `:7100–7107`, `:7116–7119`, `:7183–7184`, `:7193`,
`:7208`, `:7210–7234`, `:7218–7221`, `:7249–7256`, `:7268–7273`, `:7280–7281`, `:7289–7294`, `:7299`, `:7339–7349`, `:861–867`,
`:863`, `:865–883`; R0491 `:205–206`, `:683–687`; `main.c:1144`; R0493 `:90`, `:96–97`, `:157`, `:248`; `am_chipset.h:2861–2867`; ADR-0058 `:437`; `am_fb_rpi4.c:566`;
`am_audio_rpi4.h:98`; ADR-0056 C-AD1; `am_machine.c:163`, `:504`;
`am_memory.c:886–903`; `boot.S:24–32`. Model in force: Fable, recorded.

## Gates 1–3 — the analysis

`docs/determinism_proof.md`, revision 7 (revisions 1–6 failed attempts
1–6, `docs/gate2_blind_review.md`). Citation pass (DTP-3, DTP-6, DTP-9)
over revision 7: every line above re-read at HEAD on 2026-09-23 — and the
list itself checked against the log's "applied" rows, after attempt 6
found attempt 5's C-3 recorded as applied to this list while the list did
not carry it (DTP-9's exact failure).

## Gate 2 — blind review

`docs/gate2_blind_review.md`: attempt 1 FAIL on revision 1 (6 B / 10 C /
8 M, all applied — I1 had put the run's own D writes in the snapshot,
which line mode's C fetch through the same pointer breaks; I2 was stated
over chip-RAM words when BZERO clears at the latch; a hand-off estimate
doubled; §13 has sixteen cases); attempt 2 FAIL on revision 2 (7 B / 6 C / 5 M, all applied — a mid-run
re-snapshot must carry the run's per-word state (`blt_a_old` re-derived
every word); item 5 split into restart and continuation; a reset zeroes
the pointers; the D-range read's criterion is a pending run; 192 words a
mean, 65,536 the maximum; §13's sort stated once); attempt 3 FAIL on revision 3 (4 B / 5 C / 6 M, all applied — the carried
state gained the line-dot flag, SIGN (which the run itself rewrites) and
the in-flight sequence; at a restart `blt_start` zeroes most of it; item
7's citation corrected; three presentation clauses; audio's candidate
declined with owner and trigger); attempt 4 FAIL on revision 4 (2 B / 6 C / 7 M, all applied — the
continuation rule's "new register value at the next rebuild" was wrong
for every register but USEx/LINE, read live at the cycle's last slot;
I2's BZERO clause was false for line mode and source-less blits; the A72
coherency premise made conditional on Sec. 13's open precondition; the
restart list completed with R0490's three); attempt 5 FAIL on revision 5 (4 B / 3 C / 4 M, all applied — `blt_zero`
added to the carried state (set by `blt_start`, cleared sticky by the
run); USEx/LINE are read live at every slot, only the slot sequence
waits; the worker's per-step record made the same enumeration as I1/I2;
the last word's one-slot flush; B3′'s drain moves with B4/B8); attempt 6 FAIL on revision 6 (3 B / 4 C / 3 M, all applied — §0's BZERO clause scoped per
shape and the carried per-word state named whole; the flip is posted by
Core 0, Core 1 only marks the half; this document's citation list had not
received attempt 5's C-3 (recorded as applied — DTP-9); the RAW row
qualified as §0 is; the cost row's worst case restated as flush tests plus
hand-offs against the B form as baseline; `blt_step_kind` placed outside
the observation set; the self-modifying-code exclusion re-reasoned; the
width also changes at reset); attempt 7 pending on revision 7.

## Status

Revision 7 written 2026-09-23 after attempt 6; attempt 7 pending.
