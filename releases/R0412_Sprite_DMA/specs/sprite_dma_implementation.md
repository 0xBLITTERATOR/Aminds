# R0412 — Sprite DMA Implementation Specification (binding)

Authority (§11.1): ADR-0028 (Accepted subject to ratification,
rev 3 + notes pass) + the design rev 3
(`../docs/sprite_dma_design.md`). Where this names a decision, do
not re-decide it. The three review reports in `../docs/` are the
record; every condition and note is already applied to the
authority documents.

## S-1 Chipset state
Design §1 verbatim: seven fields × 8 channels in `am_chipset_t`
(`spr_pt` u32, `spr_pos`/`spr_ctl`/`spr_data`/`spr_datb` u16,
`spr_armed` u8, `spr_state` u8), every reset line explicit
(memset-compatible: FETCH_CONTROL pinned = 0 — CC-19, state the
pin at the enum). States: FETCH_CONTROL/WAIT_VSTART/ACTIVE.
Derived-not-stored: VSTART/VSTOP/HSTART per design §1. The TEN
`machine_state_equal` memcmps need no edit — verify, don't assume.

## S-2 Registers — 48 rows in the ONE decode table
$120-$13E: SPRxPTH/PTL composing pairs (BPLxPT's exact shape,
`AM_CHIPSET_BPL_PT_MASK`). $140+8x/$142+8x/$144+8x/$146+8x:
SPRxPOS/SPRxCTL/SPRxDATA/SPRxDATB direct-register stores with side
effects IN THE WRITE PATH: CTL write → `spr_armed := 0`; DATA
write → `spr_armed := 1` — identical for CPU, Copper, and the
channel's own DMA writes (one dispatch, three writers). All
W-only: reads → window placeholder. NO memory-router edit (the
D4a dividend — verified structural by both reviews).

## S-3 The engine (`spr_tick`, AFTER `bpl_tick`; `cop_tick`'s
relative position free — both facts stated in the tick's comment
per §16.4)
Design §4 verbatim, including:
- Gate `(DMAEN|SPREN)` evaluated AT EACH SLOT; shut gate = channel
  FROZEN entirely (no fetch, no advance, no positional
  sequencing) — DISTINCT from denial (node00BE cited in the
  comment).
- Slot map ONE spelling: `slot A = $19 + 4*n`, `slot B = $1B +
  4*n`, n = 0..7.
- BEAM-DRIVEN sequencing (CC-20 rev 2): transitions bind to slot
  POSITIONS passing; a denied slot (`bpl_claimed`) or NULL storage
  fetches nothing, advances no pointer, sequencing proceeds.
- FETCH_CONTROL: slot A fetch→POS-write, slot B fetch→CTL-write
  (disarm), `spr_pt += 2` masked per successful fetch, → WAIT_VSTART
  after slot B's position.
- WAIT_VSTART: evaluated at slot A ONLY (`vpos == VSTART`, 9-bit);
  match → ACTIVE acting THIS line.
- ACTIVE: slot A evaluates `vpos == VSTOP` FIRST — true (incl.
  zero-height, same line): control pair (POS/CTL writes) →
  WAIT_VSTART; false: DATA-write (arm) / DATB-write.
- CC-21, TWO clauses: (1) all channels → FETCH_CONTROL at the
  vpos 0→1 boundary; (2) NO engine fetch on line 0 regardless of
  state. Pointers never hardware-reloaded.

## S-4 No arbiter, trace, bus or memory-router change
Structural (odd slots): `am_bus.c` untouched, `steal_wait`
untouched, `check_bus_discipline.sh` third check must pass (the
sprite fetch path uses `am_memory_storage_read16` ONLY).

## S-5 Acceptance tests — new `tests/machine/test_sprite_dma.c`
Design §6's nine groups verbatim, including: group 2's sixteen
slot-position assertions against `am_chipset_slot_class`; group
3's spaceship 2+10+2=14 with low-then-high pair order; group 4's
two-usage reuse (13 pairs, lines 128-140) and zero-height; group
5's gate semantics (mid-line SPREN clear freezes; manual mode with
SPREN off); group 6's CC-21/node02D2 cross-engine test (Copper
rewrites 16 pointer halves on line 0, 18th MOVE at hpos $46, all
eight channels fetch fresh at line 1); group 7's full steal table
(cumulative) PLUS the flagship half-theft shear row (8 of 14
words, leaves ACTIVE) PLUS the N-1 corner row (window open from
line 0-1 denies the control fetch; stale-word streaming bounded by
CC-21 clause 1); group 8's restart/null-sprite quiet field; group
9's determinism + the two live agnus_skeleton DMACON sites
(expected: state churn, not a hang — repair in the R0411 park
style if churn breaks determinism suites, and REPORT what was
done; the $FFFF@764 bench write cannot arm). Register the
executable in CMakeLists under `verify` per the existing pattern.

## S-6 Regression discipline
`cmake --build build --target verify`: 26,425/0 before; after —
every prior suite unchanged EXCEPT any agnus_skeleton repair from
S-5's sweep (justified, minimal, count-preserving, reported), plus
the new suite fully passing. Smallest Correct Change: no
refactoring beyond the declared deltas. C dialect/style: match the
existing files (C99, /* */ comments with node/F-SP citations,
am_status_t, no dynamic allocation).
