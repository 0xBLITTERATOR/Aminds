# R0565 Gate 4: Spooky Town t = 10, the rule-L failure investigated

**Who ran it:** subagent `gate-deep-investigation`, on Opus 5.5 (not Fable, as its frontmatter names; this is recorded as observed).
**Where it ran:** the host only. Scratch files are in `/home/francesco/aminds-build/r0565-t10-invest/`.
**Who recorded it:** the coordinating session, from the subagent's report.
**Sources:** the AHRM, the RKRM and the PRM say nothing on this, because the question is about the Cortex-A72's behaviour. Every claim about the A72 is a hypothesis.

## Conclusion

The likely cause is the text of correction D, not what D does. The new `$D8` clause in `bpl_ddf_window` makes GCC lay out the whole per-colour-clock function (`enter_one_cck.part.0`) differently. That moves the audio-arc code, which is hot only in Spooky Town's t = 10 stretch.

- **Established:** D causes the re-layout.
- **Inferred:** the re-layout costs the 7.4 ms.

## What the guest does at t = 5-10 (host, `work_count`, base `09482676` against `df21fe79`)

**Fields 313-392.** Audio DMA is on at period 1 on all four channels. There is no bitplane DMA and no blitter. The 68000 is mostly stopped, with bursts at 327-334, at 347-352 and at 375-392 (16-17 k instructions per field).

**The guest's work is comparable in both machines:** *(2026-11-22, blind Gate 2 of D-A3.1, attempt 1, N-1: this said "the same"; the counts below differ by 0.2 %. Fixed, not worked around.)*
- 1,755,726 68000 instructions in R0565, against 1,759,749 in the base.
- The disk LED turns off at colour clock 27,797,867, against 27,804,222.

**No correction adds emulated work at t = 10.** G gives a 313-line field one more line of time, because the deadline is counted in colour clocks (`main.c:1290-1299`).

## Which correction changes the per-colour-clock function (variant builds)

Base plus all seven corrections rebuilds the sat image byte for byte (`eb4cfcf4…`).

| Variant | Instructions in `enter_one_cck.part.0` | Instructions in changed regions |
|---|---|---|
| Base + **D only** | 2,796 → 2,768 | **1,813** (the sat image: 1,827) |
| R0565 minus D | 2,800 | 24 (the same as B alone, `img-pB`) |
| A | no change in the hot functions | — |
| B | — | 24 |

The other corrections leave this function alone:
- **C** changes the memory accessors and the step loop.
- **E and F** change the step loop (417 instructions).
- **G** changes the bus functions and `am_memory_write16`. Its per-colour-clock wrapper is about 4 instructions shorter.

D's clause never runs at t = 10, because there is no BPLEN. What D changes is the block order: `aud_arc` moves from +0x468 to +0x720, behind `cop_tick` (+0x480) and `spr_tick` (+0x510). The audio arcs run on every colour clock for every channel **only** at AUDxPER = 1 with audio DMA on. In Spooky Town that means fields 313-392, the t = 10 stretch alone: over all 18,500 fields, an enabled audio channel has a period under 100 at a field's end only in fields 313-391, its DMA switched off during 392 (`evidence_t7c/investigation/wc-t7c-18500.audio.txt`; field-end samples).

## Systematic cost, or a one-off?

**Established:**
- In the 56 windows with slack in both boots, R0565 equals or beats x1 (median +66.5 µs, better in 34).
- t = 120 is much better.
- t = 10 is the only window with an audio period under 100 (the whole title, field-end samples: above). *(2026-11-22, blind Gate 2 of D-A3.1, attempt 1, N-3: the source cited covered 1,000 fields only. Fixed, not worked around.)*

**Inferred:**
- A systematic cost from the re-layout is the more likely reading. It fits all of these:
  - the loss stays inside the period-1 stretch;
  - there are fewer late fields, each deeper;
  - R0563 found the same correlation between this function's layout and t = 10, across seven images.
- A one-off stall of 7.4 ms or more inside a 1.6 s stretch cannot be excluded from a single boot. Its likelihood is not quantified. *(2026-11-22, blind Gate 2 of D-A3.1, attempt 1, N-2: this said "a few percent", which had no derivation. Fixed, not worked around.)*

## The fix: `t7c`, an equivalent text of D's clause

```c
if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {
```

**Established:**
- **Identical behaviour, checked exhaustively.** `ddf_equiv.c` covers all 2,097,152 inputs: both registers from 0 to 1023, in both modes. It finds 0 mismatches. As a control, D itself changes 140,800 of those inputs.
- **Identical work.** R0565 with `t7c` gives a byte-identical `work_count` over 1,000 fields on the host.
- **x1's block order where it matters, not x1's tick:**
  - x1's block order is back: `aud_arc` at +0x468, `cop_tick` at +0x738, `spr_tick` at +0x7c8.
  - The audio path is x1's instruction for instruction, apart from register renames that R0565 minus D shows as well.
  - In the tick, 50 regions still differ from x1 (553 instructions), against 377 regions (1,827 instructions) for the sat image. They are mostly t7c's own reshape of the tick (`blt_step`, `blt_line_pixel`, `apply_clock_bits`, `word_boundary`, `memset`, `bpl_ddf_window`), not B's: B alone, and R0565 minus D, read 24.
- **The research image:** `8d83b210…`, 955,620 bytes, F configuration, Spooky Town.
- `check_cck_structure.sh` still reads DIFFERS: SC1 553, mostly t7c's own reshape (B's alone is 24), and C and G still change the SC2 functions. The Spooky Town row stays mandatory.
- Ten other texts of the clause, and one `noinline`, were built (`evidence_t7c/investigation/README.txt`). Three of the texts (t7, t7b, t7d) also give x1's block order back. **t7c was chosen as the text with the smallest structural distance from x1:** SC1 553, against 604 for t7b and 713 for t7 = t7d. The other texts read 1,280 to 1,828 and the `noinline` 2,589, so the others range from 604 to 2,589 (`variants_sc1_vs_x1.txt`, `block_order_vs_x1.txt`).

*(2026-11-22, blind Gate 2 of D-A3.1, attempt 1: B-1 (a): these lines said nine other texts and one noinline all still reshaped the tick from 553 instructions, implying t7c alone gave the block order back; B-1 (b): they attributed t7c's residual to B; C-1: the table said R0565 minus D reads "21 (B's only)", where the check reads 24, 21 being one side of the DWARF attribution count. The evidence is now committed in `docs/gate4/evidence_t7c/investigation/` with its SHA256SUMS. Fixed, not worked around.)*

### Why it needs a ratified text

The approved spec gives D's code word for word (`spec.md:182-186`), and ADR-0026 A3 names the condition (`0026-bitplane-dma.md:1213`). The rule itself (`:1172`) is unchanged.

The fix would be an addendum in D-A3.8's form:
- the new text in the machine only, while the Reference keeps the spec's text;
- one declared substitution in `check_r0565_twins.sh:58`;
- D-M1 to D-M3 re-anchored;
- the equivalence test committed;
- a comment giving the reason.

### Proof on the PC, before any boot

1. The exhaustive equivalence test.
2. The serial and cores Oracles at ε = 0, and the barrier stream equal to R0565's.
3. The recorded layout comparison against x1.
4. A cmp of the Gate 3 rebuild against the research image.

## What only the board can settle

**One boot, unavoidable:** the `t7c` F image on Spooky Town, with the menu closed.
- If every window has `lead_min_us >= -5000`, the fix is confirmed.
- If t = 10 dips again in the same way, the next suspects are the CPU-path reshapes (G's bus functions, C, the E and F step loop) or a one-off.

**Optional:** boot c1 again, to tell a one-off from a systematic cost. It is not needed to adopt `t7c`.

## Disk incident

The investigation's first scratch trees filled the disk to 100 % for a short time around 13:50. Only its own directories were deleted, by name. The disk is now at 91 %, with 5.1 GB free.
