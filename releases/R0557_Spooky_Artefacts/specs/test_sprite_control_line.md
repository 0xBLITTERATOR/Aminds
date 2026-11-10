# Specification — R0557's new test: the field's first sprite control fetch is on line 25 (PAL) — revision 2 (Gate 2 attempt 1: C2, C3, C5, C7, C8)

**File (Gate 3):** `releases/R0557_Spooky_Artefacts/tests/host/test_sprite_ctrl_line.c`, built against both the machine and the Reference (`aminds_machine`, `aminds_reference`), as R0556's `test_spooky_pictures.c`. Written **before** the change; it must fail on the unchanged tree and pass after (ADR-0028 A1, D-A1.1-D-A1.6).

**Harness** [C8]: `tests/machine/test_sprite_dma.c` defines `main` (`:2076`) and its helpers are `static` in that translation unit, so a plain `#include` would duplicate `main`. The new test uses `#define main sprite_dma_main` before the `#include` (the included `main` becomes an unused function with that name), or copies the helpers it needs (`compose`, `put`, `set_pointer`, `enable_sprites`, `drive_to`, `SLOT_A`/`SLOT_B`) with a comment of origin; Gate 3 picks one and says which.

**The scenario is the demo's, reduced** (no ADF byte; the words are made up with the demo's *structure*; the header values below are the ones read from the demo's lists, text numbers only):

- Field F, before it: channel 5's pointer is a **stale** word list S (`spr_pt[5] = S`), where S holds a display pair (`$FFFF`, `$0000`); channel 7's S holds `POS = $FFE0`, `CTL = $001F` (SV8 set).
- A Copper list (real Copper, DMACON on, SPREN on): `WAIT line 24`, then MOVEs `SPR5PTH/L` = H5 and `SPR7PTH/L` = H7 (`h` 4-64 as in the demo, so channel 7's write completes **after** its slot A, `$31`, on line 24):
  - H5 = `POS $2C48`, `CTL $2C03` (VSTART 44, VSTOP 300, SH0), then display pairs;
  - H7 = `POS $2C58`, `CTL $2C03`, then display pairs.
- From line 43 the Copper writes `SPR7POS` with `VSTART` = the line, as the demo does.

**Assertions** (each with the reason in its message). "CPU access" means a 68000 bus cycle at the slot's colour clock, not only a blit.

| # | at | assertion | unchanged | changed |
|---|---|---|---|---|
| T1 | line 24, after channel 7's slot B | no sprite word fetched on lines 1-24: `spr_pt[5]`, `spr_pt[7]` are what the Copper wrote or S, never advanced by DMA; `spr_state` of every channel `FETCH_CONTROL` (**the scenario starts a channel in a non-`FETCH_CONTROL` state at the wrap**, so the assertion also pins that the reset at 0 → 1 still happens) | FAILS | passes |
| T2 | line 25, after slot B of channels 5 and 7 | `spr_pos[5] == $2C48`, `spr_ctl[5] == $2C03`, `spr_pos[7] == $2C58`, `spr_ctl[7] == $2C03`, `spr_pt[5] == H5 + 4`, `spr_pt[7] == H7 + 4`, both `WAIT_VSTART` | FAILS | passes |
| T3 | line 44, slot A of channel 7 (the Copper has written `VSTART` 44 into `SPR7POS`) | channel 7 is `ACTIVE`, its first fetch is the display pair at `H7 + 4`, so sprite 7 displays. **Gloss** [C8]: on the unchanged tree channel 7 holds the stale `CTL $001F`, whose SV8 makes `VSTART` = 256 + 44 = 300 after the Copper's POS write; 300 is a line the beam reaches in a 312-line field, but the Copper rewrites `SPR7POS` ahead of the beam every line, so 256 + line never equals the beam and the channel never matches | FAILS | passes |
| T4 | line 44, slot A of channel 5 | the first fetched word is `H5 + 4`, the display pair, not the header | FAILS | passes |
| T5 | lines 1-24 | `spr_tick` never sets `dma_slot_taken`: **(a) a blit running through lines 1-24 sees the sprite slots open; (b) a 68000 access at a sprite slot of line 1 is granted** (`am_bus.c:367-397`: a taken fixed slot denies it) | FAILS | passes |
| T6 | line 25 | the same slots are taken: (a) the blit's odd-slot rule does not use them, (b) the 68000 is denied | n/a (line 1 took them) | passes |
| T7 | line 0 | no fetch on line 0 (CC-21 clause 2, kept) | passes | passes |
| T8 | the C-16 case: a channel ACTIVE at the wrap (VSTART 300, VSTOP 400), through lines 0-25 | no data fetch on lines 0-24; the control pair is read on line 25; then `WAIT_VSTART` | FAILS | passes |
| T9 | interlace: the scenario in a short then a long field (`am_timing_set_interlace`) | identical results at line 25 in both | FAILS | passes |
| T10 | DMACON, per his S2: SPREN off on lines 1-25, on at line 30 | (a) the channel fetches its pair at the first slot ≥ line 30; (b) it fetches nothing this field. **T10 (a) is characterisation only** [C5]: it passes on the unchanged tree too (gate shut at line 1, opened at 30, the same fetch). T10 (b) would discriminate | (a) passes | (a) passes |
| T11 | NTSC (`AM_TIMING_STANDARD_NTSC`) | the control pair is read on line 1 (D-A1.6) **and no fetch happens on line 0** (the line-0 rule, so `can_fetch`'s line-0 term stays covered). Not a regression guard: there is no existing NTSC sprite test | passes | passes |
| T12 | VSTART in 2-24 and the corner [C1]: a header read with `VSTART` 10, and one with `VSTART` 25 | on the unchanged tree a channel whose pair (read at line 1) has `VSTART` 10 matches at line 10 and goes `ACTIVE`, taking data slots; after A1 neither displays this field (the header is read at line 25, `VSTART` ≤ 25 cannot match: the disclosed edge). Pins the observable | FAILS | passes |
| T13 | armed-at-wrap probe [C3]: a channel armed (DATA written) at the field's end | `spr_armed` stays 1 on lines 2-24 and **Denise can set `CLXDAT` sprite bits** there (characterisation of the new observable); disarmed by the CTL write at line 25 | different | per A1 (characterised, then judged at Gate 3) |

**Mutants** (each must be killed, in both trees) [C2]: the constant 24; the constant 26; `vpos <= 25`; the return placed before the vpos 0 → 1 reset block (T8); the return placed after `dma_slot_taken = 1u` (T5); the return placed before the DMACON gate (T10 (b)); the PAL test removed (T11); `can_fetch`'s line-0 test removed (T11's NTSC line-0 case). **Dropped as equivalent in revision 1:** "the early return before the slot-owner test" (both orders only return) and "the state reset moved from line 1 to line 25" (only T1's non-`FETCH_CONTROL`-at-the-wrap start distinguishes it; it is kept as T1's design, not as a mutant).

**The *Spooky Town* frames** are separate Gate 4 host evidence: fields 7000, 7001, 7100 and 15000-17000 every 50 show the wall and the credits' background complete, plus a host Oracle on the title (new machine against patched Reference). ADF-derived pixels stay outside the repository.
