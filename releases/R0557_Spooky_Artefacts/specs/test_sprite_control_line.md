# Specification — R0557's new test: the field's first sprite control fetch is on line 25 (PAL)

**File (Gate 3):** `releases/R0557_Spooky_Artefacts/tests/host/test_sprite_ctrl_line.c`, built against both the machine and the Reference (`aminds_machine`, `aminds_reference`), as R0556's `test_spooky_pictures.c`. Written **before** the change; it must fail on the unchanged tree and pass after (ADR-0028 A1, D-A1.1-D-A1.4). Harness: the helpers of `tests/machine/test_sprite_dma.c` (`compose`, `put`, `set_pointer`, `enable_sprites`, `drive_to`, `SLOT_A`/`SLOT_B`); included, not copied (a new release's tests are its own; reuse by including).

**The scenario is the demo's, reduced** (no ADF byte; the words are made up, with the demo's *structure*):

- Field F, before it: channel 5's pointer is a **stale** word list S (`spr_pt[5] = S`), where S holds a *display pair* (`$FFFF`, `$0000`), and channel 7's S holds `POS = $FFE0`, `CTL = $001F` (SV8 set).
- A Copper list (real Copper, DMACON on, SPREN on) with `WAIT line 24` then MOVEs `SPR5PTH/L` = fresh list H5 and `SPR7PTH/L` = fresh list H7 (`h` 4-64 as in the demo, so channel 7's write is complete **after** its slot A at `$31` on line 24):
  - H5 = `POS $2C48`, `CTL $2C03` (VSTART 44, VSTOP 300, SH0), then a display pair `$FFFF`, `$0000`, ...;
  - H7 = `POS $2C58`, `CTL $0000` (VSTART 44), then a display pair.
- The Copper then writes `SPR7POS` with `VSTART` = the line, from line 43 on (as the demo does).

**Assertions (each with the reason in its message, the style of the sprite tests):**

| # | at | assertion | unchanged tree | changed tree |
|---|---|---|---|---|
| T1 | line 24, after slot B of channel 7 | no sprite word has been fetched on lines 1-24: `spr_pt[5]` and `spr_pt[7]` equal what the Copper wrote or S, never advanced past it by DMA; `spr_state` of every channel `FETCH_CONTROL` | FAILS (line 1 read S) | passes |
| T2 | line 25, after slot B of channel 5 and of channel 7 | `spr_pos[5] == $2C48`, `spr_ctl[5] == $2C03`, `spr_pos[7] == $2C58`, `spr_ctl[7] == $0000`, `spr_pt[5] == H5 + 4`, `spr_pt[7] == H7 + 4`, both `WAIT_VSTART` | FAILS | passes |
| T3 | line 44, slot A of channel 7 (Copper has rewritten POS to `VSTART 44`) | channel 7 is `ACTIVE` and its first fetch is the display pair at `H7 + 4` (not H7's header, not S): so sprite 7 displays | FAILS (SV8 `VSTART` = 300, never) | passes |
| T4 | line 44, slot A of channel 5 | the first fetched word is `H5 + 4`, the display pair, not the header | FAILS (header read as data) | passes |
| T5 | lines 1-24 | `dma_slot_taken` is never set by `spr_tick` (the slots stay open to the blitter's rule, ADR-0036 A2): a blit running through lines 1-24 sees sprite slots open | FAILS (line 1 takes 16) | passes |
| T6 | line 25 | the same slots **are** taken | n/a (line 1 took them) | passes |
| T7 | line 0 | no fetch on line 0 (CC-21 clause 2, kept) | passes | passes |
| T8 | the C-16 case: a channel ACTIVE at the wrap (VSTART 300, VSTOP 400), through lines 0-25 | no data fetch on lines 0-24; its control pair is read on line 25; then `WAIT_VSTART` | FAILS (pair at 1) | passes |
| T9 | interlace: the same scenario in a short field then a long field (`am_timing_set_interlace`) | identical results at line 25 in both | FAILS | passes |
| T10 | DMACON (D-A1.3, **per his S2**): SPREN off on lines 1-25, on at line 30 | (a, proposed) the channel fetches its pair at the first slot ≥ line 30; (b) it fetches nothing this field | per S2 | per S2 |
| T11 | NTSC (`AM_TIMING_STANDARD_NTSC`) | the control pair is still read on line 1 (D-A1.6) | passes | passes |

**Mutants (each must be killed):** the constant 24; the constant 26; the early return deleted; the PAL test removed (NTSC then moves too, T11 fails); the early return placed before the slot-owner test; `can_fetch`'s line-0 test removed; state reset moved from line 1 to line 25 (T8/T10 distinguish where the spec says they must).

**The Spooky Town frames** are a separate Gate 4 evidence, host: fields 7000, 7001, 7100 and 15000-17000 every 50 show the wall and the credits' background complete; ADF-derived pixels stay outside the repository.
