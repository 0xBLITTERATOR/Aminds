# R0409 acceptance suites — what covers what

Written at Gate 3, **before** the implementation existed (Manifest
§5.1/§5.5). Host-Side Automated Validation only; the Bare-Metal Target
Validation this release will eventually need is *named* in
`../host/validation_report.md` §8 and was neither performed nor
simulated.

The tests themselves live in the repository's own tree
(`/home/francesco/projects/Aminds/tests/machine/`), where every suite in
this project lives; this file is the map from them to the binding
specification `../specs/agnus_skeleton_implementation.md`.

## The new suite

`tests/machine/test_agnus_skeleton.c` — **111 checks**, six groups.
Registered in `CMakeLists.txt` as target `test_agnus_skeleton`, as CTest
`agnus_skeleton`, and in the `verify` command list and its `DEPENDS`.

| group | function | checks | asserts | spec / ADR |
|---|---|---|---|---|
| 1 | `test_the_beam_registers` | 25 | VHPOSR = V7-V0 : H8-H1 composed at the transfer's own CCK; VPOSR $0000 (PAL) / $1000 (NTSC) below vpos 256 and $0001 at vpos 261 (V8); node018A's $10500 worked example; the long word as two cycles with hpos advancing between them; **the even-hpos observable over 24 walking reads**; the NTSC long line's slot 227 through `am_chipset_beam_read` with the length derived from `am_timing_line_length()`; the bench/live contrast | S-2; ADR-0025 D2, I-6, I-8; F-AG3, F-AG7, F-AG10, F-AG11, F-AG16 |
| 2 | `test_dmacon_protocol` | 23 | SET and CLR in both directions with 0-bits untouched; stored mask exactly $07FF; BBUSY(14), BZERO(13), bits 12-11 and bit 15 all read 0; direction mismatches both ways; the byte lane rule on DMACONR *and* on the beam; byte writes ignored (CC-7); reset to 0 (CC-13); bench posture; **and that DMAEN gates nothing** | S-1; ADR-0025 D3, I-7, CC-13; F-AG5, F-AG17, F-AG18, node0166 |
| 3 | `test_vertb_chain` | 25 | the §24.3 first-frame gap; the latch instant pinned one CCK either side of the wrap; latching with INTENA = 0 **and** with DMACON = 0 **and** with DMACON = $07FF; a SOFT-style set as a capability; the whole chain frame wrap → INTREQ 5 → level 3 → autovector $06C with the 6-byte frame; the latch surviving entry; INTENA-gated presentation with the latch still arriving | S-4; ADR-0025 D5; F-AG8, F-II1, F-II5 |
| 4 | `test_vposw_and_vhposw_are_not_claimed` | 8 | writes to $DFF02A/$DFF02C accepted by the window and moving **neither** counter; both reading the placeholder; the beam still composing from untouched counters afterwards | ADR-0025 D4; ADR-0013 D1 |
| 5 | `test_determinism_and_wiring` | 8 | the wiring predicate including `memory.timing == &timing` and `memory.timing == bus.timing`; 40 rounds of beam reads, DMACON writes and elapses byte-identical; identical across a full frame wrap with VERTB latched in both; a negative control proving the comparison is not vacuous | design §5.5; ADR-0025 Consequences, Alternative B |
| 6 | `test_the_claimed_set_and_the_new_api` | 22 | R0407's four unchanged; H-M2's no-mirrors stance at $DFF180 and $DFF008; **the mixed wiring state** ($002 live, $004/$006 placeholder) and the predicate rejecting it — including rejecting a *different but valid* clock, which is what makes the clause an identity; `am_memory_attach_timing`'s three rejections, its attach, and its survival of reset; `am_chipset_beam_read`'s argument contract in both routing directions | S-3, S-5; ADR-0025 D1/D2 Consequences |

Group 1's long-line case and group 6's mixed-state case are the two
that could not be written the obvious way. Slot 227 is **odd**, so an
ARBITRATED grant can never land on it and the case has to bypass the bus;
and the mixed wiring state has no hardware analogue, so it is reached by
a deliberate, labelled perturbation of a composed machine and undone
immediately — `am_machine_init` stays the only wiring site in production
code.

**A sequencing rule the file obeys throughout**, and it is not pedantry:
a beam read and the counters its expectation is built from never appear
as the two operands of one expression. C leaves their evaluation order
unspecified and the access itself moves the counters. Five checks were
written that way and rewritten before this file was finished; one of
them would have failed under the opposite order. See
`../host/validation_report.md` §6, item 6(a).

## The pinned/reworded suites (S-5, S-6)

`tests/machine/test_machine_interrupts.c` — **two documentary
casualties**, values untouched. The `REG_UNCLAIMED_R` macro (which named
$DFF002 as a register that "really does not exist here yet") and the
assertion that called $DFF002 "an UNCLAIMED window address … four
registers were claimed" both went stale when ADR-0025 claimed it and
took the claimed set to eight. $DFF002 still reads $0000 — because
`dmacon` resets to 0 (CC-13), not because nothing answers there, and
distinguishing those two is exactly why the words had to change.
`[PASS]` count unchanged.

`tests/machine/test_memory_map.c` — **one documentary casualty**, values
untouched, including both 3-CCK ARBITRATED figures. The odd-slot probe
at $DFF002 was a placeholder read when it was written and is DMACONR
now; its H-M7 claim is unchanged in substance and stronger in fact.
`[PASS]` count unchanged.

**All seven** existing files defining `machine_wiring_is_sound` learn
`m->memory.timing == &m->timing` — pointer IDENTITY, not non-NULL,
because the hazard is a *divergent* clock rather than an absent one.
Their stale helper-count comments ("all four helpers", "all five of
these helpers", "ADR-0023's fifth helper") are corrected; see
`../host/validation_report.md` §6, item 4 for why they are corrected to
the obligation rather than to a new number.

## Suites deliberately NOT touched

- `tests/machine/test_cia_core.c`, `include/aminds/am_cia.h`,
  `src/machine/am_cia.c` — the frozen R0405 chip core. Zero diff;
  standalone **88/88**.
- `tests/machine/test_machine_cia.c` — assertions byte-unchanged and
  `[PASS]` count unchanged, as ADR-0025 predicted: its full-frame elapse
  now latches INTREQ bit 5, but it asserts only TOD and never enables an
  interrupt. Its wiring helper and a stale count comment changed;
  nothing else.
- `tests/machine/test_memory_map.c:155` and `:333` — named by ADR-0025
  as touching a claimed address, and **verified at Gate 3 to be bench
  memories** (no chipset attached), so their words are still true and
  rewriting them would have made them false.

## Running them

```
cmake --build build --target verify      # whole corpus: 26,151 [PASS] / 0 [FAIL]
build/test_agnus_skeleton                # this release's own suite: 111 / 0
build/test_cia_core                      # the frozen core: 88 / 0
ctest --test-dir build -R agnus_skeleton
```

`verify` prints an oracle-coverage note at the end, unconditionally.
**No oracle covers any of this release**: SingleStepTests and MCL68 are
CPU-only and never touch $DFF000, and nothing in either corpus knows
what a beam counter is. The evidence here is purpose-built assertions
against the quoted AHRM nodes of `../docs/research_agnus_ground_truth.md`
(F-AG1…F-AG20), plus five mutation checks recorded in
`../host/validation_report.md` §3.1 — four of which turn the suite red
and one of which, disclosed, does not.
