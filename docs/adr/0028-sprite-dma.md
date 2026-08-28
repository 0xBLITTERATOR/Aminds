# ADR-0028 — Sprite DMA: the eight fixed-slot channels

- **Status:** **Proposed** (2026-08-28). R0412, Gate 1.
- **Ground truth:** R0412's research record F-SP1…F-SP13 (the first
  under `GATE0_RESEARCH_PROTOCOL.md` — sweep shown, 110 dispositions,
  SRC-1 dissolved by derivation), R0395's frozen grid, R0410's frozen
  fetch patterns, R0411's decode table and tick ordering.

## Context

The Copper (R0411) completed the EVEN-class competitors. The sprites
are the first FIXED-grid DMA client: eight channels, two ODD slots
each in $18-$37 — slots the CPU and Copper never had. This release
models the Agnus side only: the state machine, the 48 registers, the
bitplane precedence. Serial output, colors, priority and collision
are Denise's, on the named deferral list (F-SP11).

## Decisions

1. **State (per channel ×8, in `am_chipset_t`):** `spr_pt` u32
   (18-bit pointer, BPLxPT's exact composing shape — F-SP7),
   `spr_pos` u16, `spr_ctl` u16, `spr_data` u16, `spr_datb` u16,
   `spr_armed` u8, `spr_state` u8. State enum: **FETCH_CONTROL
   (pinned = 0 — CC-19, the CC-17 pattern: memset and reset agree),**
   WAIT_VSTART, ACTIVE. All reset lines explicit; reset = all zero
   (registers W-only, node0060; no reset-value source contradicts 0 —
   the CIA $FFFF precedent checked for: none here).
2. **The engine (`spr_tick`, in `am_chipset_tick` AFTER `cop_tick`):**
   gate `(DMAEN|SPREN)` both set (F-SP6). At the channel's own two
   slots (I-9: sprite n owns the odd pair $19+8n? — precisely:
   slots 2n and 2n+1 of the sixteen odd positions $19…$37, sprite 0
   lowest, sprite 7 = $35/$37 — corroborated by node0089, F-SP13),
   **if the bitplane engine has claimed that CCK (`bpl_claimed`,
   current by tick order), the channel does NOTHING that cycle —
   no fetch, no pointer advance, no state change** (F-BP12
   precedence; the stall reading is **CC-20**, a convention: sources
   say "blocked out", not the micro-consequence; deterministic,
   register row at freeze). Otherwise, per state:
   - FETCH_CONTROL: first free own-slot fetches word→`spr_pos`
     (via the write path — one spelling), second fetches
     word→`spr_ctl` (DISARMS, F-SP4/F-SP9); pointer +2 masked each;
     then WAIT_VSTART.
   - WAIT_VSTART: no slot use (open slot, node012B). When
     `vpos == VSTART` (9-bit SV8:SV7-0): → ACTIVE. **Edge:
     VSTOP == VSTART → the next line's pair is fetched as CONTROL
     (no data line — F-SP4's "no sprite output occurs").**
   - ACTIVE: two words per line in the own slots — first→`spr_data`
     (ARMS — F-SP9/node0040), second→`spr_datb`. When
     `vpos == VSTOP` (the line AFTER the last row, F-SP5), that
     line's pair goes to POS/CTL INSTEAD — reuse and termination in
     one mechanism (F-SP4): → WAIT_VSTART (a VSTART already below
     the beam never matches again this field — node00BD's
     termination, no special case needed).
   - **Frame wrap:** every channel `spr_state := FETCH_CONTROL`
     (the field-based restart node00BE/00C0 describes; the Copper's
     VB-reload precedent). Pointers are NOT reloaded by hardware —
     software rewrites them (F-SP7); a stale pointer re-reads
     whatever it points at, faithfully.
   - NULL storage: no fetch, channel frozen (bench posture,
     bpl/cop precedent).
3. **Registers:** the 48 selects join R0411's ONE chipset-owned
   decode table (D4a pays its dividend: memory's router needs no
   edit beyond the table rows). PTH/PTL composing pairs; POS, CTL,
   DATA, DATB direct-register stores WITH their side effects (CTL
   write disarms, DATA write arms) applied identically for CPU,
   Copper and the channel's own DMA writes — one dispatch, three
   writers (F-SP9: manual mode works with SPREN off, which is
   exactly "the write path carries the semantics").
4. **No arbiter change, no trace change:** sprite slots are odd —
   never CPU-eligible, never Copper-eligible. Sprites deny nobody;
   only the bitplane engine denies THEM. `steal_wait` is untouched.
5. **SRC-1 DISCHARGED by derivation (F-SP12):** at DDFSTRT $30
   (lores) the fetch unit's odd cells are $31=P4, $33=P2, $35=P3,
   $37=P1 (R0410's frozen `k_bpl_cell_plane_lores`, one spelling) —
   plane 1's cell $37 hits sprite 7 at EVERY depth (node0089's
   sentence, true unqualified); BPU≥2 adds $33 → sprite 6
   (node012B's "one or more of the highest-numbered sprites").
   The sources converge; the register row closes with this
   derivation and hardware evidence as its residual trigger.
   Corollary, stated: the hardware clamp $18 (R0410) is exactly the
   sprite region's start — refresh, disk and audio slots are
   STRUCTURALLY untouchable by any DDF program.
6. **Deferred, named (the F-SP11 list):** serial output and all
   video semantics (Denise release); the DMA-off vertical bar; the
   blitter's use of open odd slots (blitter release); collision and
   priority registers (CLXCON/CLXDAT/BPLCON2's sprite fields —
   Denise/collision release).

## Alternatives rejected

- **(A) Per-CCK 227-entry sprite slot table** — rejected: derived
  data; I-9's pair arithmetic is the source-shaped statement
  (R0410's Alternative E precedent).
- **(B) Skip reading for a denied slot** (fetch skipped but state
  advances) — rejected as CC-20's rival: it invents data loss the
  sources do not state; the stall keeps the pointer/word stream
  intact and is the minimal deterministic reading. Recorded in the
  row; hardware evidence discriminates.
- **(C) Hardware pointer reload at VB** — rejected: F-SP7's sources
  say the processor/Copper must rewrite pointers each VB; a
  hardware reload would be fabricated convenience (§6.4).
- **(D) Modelling arm/disarm only for CPU writes** — rejected: the
  DMA channel's own writes go "into SPRxPOS and SPRxCTL"
  (node00C8) — one write path, one semantics, or the two-spelling
  defect returns.

## Consequences

- Blast radius: `am_chipset_t` (7 scalars ×8), the decode table's 48
  rows, `spr_tick` + its call, the state-machine constants. NO bus,
  arbiter, memory-router or trace change (Decision 4 — and unlike
  R0411, this time the claim is structural: odd slots).
- The nine `machine_state_equal` memcmps cover the new state
  automatically; test_copper/test_bitplane_dma numerically
  untouched (no COPEN/SPREN interaction; regression shown at
  Gate 4).
- Rows at freeze: I-9 (slot order), CC-19 (FETCH_CONTROL = 0),
  CC-20 (denied slot = stall), SRC-1 closure.
- Gate 2: independent review before freeze (R0398). Gate 3: Opus
  per rule 13 (genuinely new engine + 48-register decode growth).
