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

No new measurement: H argues from A–G's [D]/[M] properties. **Code lines
are cited against the tree at `4b296ab5` (= `b4145f57~1`, the last commit
before R0496 changed `blt_tick` and inserted `blt_released` at
`am_chipset.c:883`, rewrote `blt_tick` and grew its comments; its errata
moved lines again). **Re-check every code citation at the pinned tree,
never at HEAD** — measured on 2026-09-24 against that day's HEAD,
`am_chipset.c` cited lines had moved by +1 (the reset block, `:877` →
`:878`), +2 (`:2377` → `:2379`), +3 (the whole blitter band `:6690`–`:7299`
→ `:6693`–`:7302`) and +6 (`:7339` → `:7345`), and `am_chipset.h` by 0
(`:1365`), +3 (`:1716`–`:2473`), +15 (`:2486`–`:2530`) and +16 (from
`:2531`: the lifetime `:2852–2854` and the struct `:2861–2867` →
`:2868–2870`, `:2877–2883`); the bands drift with every later commit and
are not maintained here. R0496 changes nothing the proof relies on — `blt_released` and
`blt_deny_count` are slot-stream state the proof already assigns to
Core 0.** Sources cited by section: R0490 §3.5/§5, R0491 §0/§2/§3.1/§3.3/§3.8/§4.2–4.4,
R0493 §2.1/§2.2/§2.4/§4, R0492 §2.2–2.4/§3, R0487 §5.3, R0485 §3/§4,
R0486 P1–P4/S1–S4/§4, the execution document Sec. 6/6.1/7/10/13/18.2/21.1;
by line: R0493 §2.1/§2.4/§4, R0492 §2.2–2.4/§3, R0491 §3.1/§3.3/§3.8/§4.3,
R0490 `:243`, `:246`, `:348–352`, `:465–466`, `:503–508`, `:513–515`,
`:551–560`, `:574–695`, `:585`, `:600–616`, `:666–672`, `:686–688`,
`:588–589`, `:624`, `:630–634`, `:672–676`, `:704–708`, `:922–998`, `:1007–1015`, R0487 `:242`, `:274–283`, R0485 `:31–36`, `:43–55`, `:186`; R0486
`:96–120`, §4; ADR-0036 D2, ADR-0037 D5/C3 (`:491–498`), ADR-0046 D2,
ADR-0048 `:22–33`, ADR-0052 D1/D2/A1.1 (`:371–380`), ADR-0058 A2; the
execution document `:662`, `:713–720`, `:1217–1220`, Sec. 7, 10, 13, 18.2,
21.1; R0490 `:237–238`, `:561–562`, `:623–626`, `:713–715`; R0491 `:202`, `:211`;
`am_chipset.c:2377`, `:842–868`, `:877`, `:6690–6732`, `:6720–6731`,
`:6716`, `:6771`, `:6775–6796`, `:6780`, `:6786–6795`, `:6802`, `:6829–6858`,
`:6868–6877`, `:6920–6925`, `:6934–6938`, `:6946–6956`, `:7002–7010`, `:7016`, `:7023–7027`,
`:7043–7053`, `:7068–7086`, `:7097–7098`, `:7100–7107`, `:7116–7119`, `:7183–7184`, `:7193`,
`:7208`, `:7210–7234`, `:7218–7221`, `:7249–7256`, `:7268–7273`, `:7280–7281`, `:7289–7294`, `:7299`, `:7339–7349`, `:861–867`,
`:863`, `:865–883`; R0491 `:205–206`, `:683–687`; `main.c:1144`; R0493 `:90`, `:96–97`, `:157`, `:248`; `am_chipset.h:1365`, `:2852–2854`, `:2861–2867`; ADR-0037 `:491–498`; R0493 `:83`, `:89–90`, `:247–248`, `:266–272`; `am_chipset.c:7043–7053`, `:7185–7193`; `am_chipset.c:7196–7207`; ADR-0058 `:430–435`; R0467 `uart_rtf3_after.txt:211–226`; `am_fb_rpi4.c:566`;
`am_audio_rpi4.h:98`; ADR-0056 C-AD1; `am_machine.c:163`, `:504`;
`am_memory.c:886–903`; `boot.S:24–32`. Model in force: Fable, recorded.

## Gates 1–3 — the analysis

`docs/determinism_proof.md`, revision 11 (revisions 1–9 failed attempts
1–9; attempt 10 returned PASS WITH CONDITIONS on revision 10 and revision 11
applies its one condition and its two minors, `docs/gate2_blind_review.md`). Citation pass (DTP-3, DTP-6, DTP-9)
over revision 11: every line above re-read at `4b296ab5` on 2026-09-24 — and the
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
width also changes at reset; and its M-3 — §1's BZERO clause gains
"whether or not USED" — applied in revision 7 and, until revision 10,
missing from this prose); attempt 7 FAIL on revision 7 (1 B / 4 C / 6 M, all applied — the `blt_step_kind` clause attempt 6's C-4 had introduced
contradicted `:7256` (a sourced blit's word 0, not a source-less step);
the artifact's own header and the state file still said revision 6; two
citations attempt 7 held not to carry their claims (ADR-0058 `:437` for
312/313 — right; and `am_chipset.h:2861–2867` for the struct — WRONG, see
attempt 8: that citation was correct at the pinned tree, and the
"repair" revision 8 applied was HEAD's line numbers); the section-level citations added;
the pinned tree stated; B1's 6 points given their run; §2.2's queue scoped
to the window lines; 1.7 ms; I2's BZERO clause led with the datapath
instant; §4's item-1 cell given the 0.05-events-a-frame qualifier); attempt 8 FAIL on
revision 8 (2 B / 2 C / 4 M, all applied — the two header citations
restored to the pinned tree's lines (`:2852–2854` the lifetime, `:2861–2867`
the struct): attempt 7's C-2 had read HEAD, where R0496 shifted the header
+16, and the session applied it without re-checking at `4b296ab5`; the
section mirror swept, not enumerated (R0490 §3.5/§5, R0487 §5.3, exec
Sec. 6/6.1 added); the header's shift stated; §1's source-less clause
qualified with USED; two wording nits); attempt 9 FAIL on revision 9 (1 B /
3 C / 5 M, all applied — the pinned-tree paragraph had mapped
`am_chipset.c` as "+1 above 883" when the blitter band is +3 and the gate
comment +6: restated as measured bands with the rule "re-check at the
pinned tree"; the one-word figure sourced (R0493 `:83`); R0490's quotation
`:588–589`; the header's own bands; `blt_pt[0]`'s advance in I2's line
clause; the queue's bound is the 256 window lines; the cache-line constant
left to the SMP release; R0493's `:89–90`/`:247–248`); **attempt 10 PASS WITH
CONDITIONS on revision 10** — the first non-FAIL in ten attempts: C-1 the
Gate 0 list had not received R0491 `:202`, which revision 10 itself
introduced when it applied attempt 9's M-3 (DTP-9, a third time in a third
form), and the citation-pass date was a day stale; M-1 the attempt-7
narrative was short two of its eleven items; M-2 §2.1's "two registers the
run itself mutates" undercounts (the pointers and the data registers are
mutated too, and I1/I2 carry them). All three applied in revision 11, none
of which changes a claim, a number or a verdict.

## Status

Revision 11 written 2026-09-24 after attempt 10's PASS WITH CONDITIONS; the
conditions are applied and **Release H is FROZEN** (Gate 5) — the precedent
of E, F and G, each frozen by the session on a PASS WITH CONDITIONS with
its conditions applied.
