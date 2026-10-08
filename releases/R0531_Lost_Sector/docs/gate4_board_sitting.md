# R0531 - Gate 4: the board repeat (2026-10-08)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`, the session's model). Performed by Francesco on the physical Raspberry Pi 4, Part B of the batched sitting (`NEXT_BENCH_SITTING.md` section 000000000), as `specs/lost_sector.md` section 7 specifies. Kernel `r0531-bench`, 892,172 bytes, sha256 `43f04101d7f5678a...`. It was built at `e5b3c7bd` (cumulative: R0532's window and tiered `memcpy` included) and both boots show it in their banners (`r0531-bench ... disk=wbtest.adf`). The card's `wbtest.adf` was a copy of `~/Amiga_Floppy/r0531_test.adf` (sha256 `a450c571...`, unchanged after the sitting). The capture was saved as `logs/r0532_B.log` rather than the sheet's `r0531_B.log`; it holds both boots.

| check (spec section 7) | reading | verdict |
|---|---|---|
| (a) sha256 of the card's file after the first boot (`card_r0531_1.adf`) | `e59b19eb1723f7853421ffb463f003e62ad7b5a536cb7d4183c72ef76d9b74b4` | recorded |
| (b) OFS walker (`tests/host/adf_tools.py walk`) | `dirs=33 errors=0 unref=0 bmx=0`; T1 ... T10 present at blocks 1584-1593 (1584 is the block lost on 2026-10-07). There are 33 directories (23 + 10), not the spec's 35: this is the arithmetic slip Gate 3 recorded, and the original's walk reads `dirs=23` | **PASS** |
| (c) final counters of the first boot | `t=255s gen=26 wt_commits=26 wt_sectors=26 wt_failures=0 wt_long_stops=0 pres_inline=0` | **PASS** |
| (d) `gen` against the host's 26 | 26 = 26 | **equal** (the strongest check) |
| (e) second boot | the Workbench reached its desktop (Francesco: "il workbench è ripartito correttamente"); `gen=0` and `wt_commits=0` on all 26 status lines (t = 5 ... 130 s) | **PASS** |
| (6) post-sitting hash | `card_r0531_2.adf` sha256 equals (a) | **PASS** |
| originals | `Wb13_1.adf` `921ccb7e...` unchanged; `r0531_test.adf` `a450c571...` unchanged | intact |

No ROM or diskette bytes are quoted here, only hashes, block numbers and names.

**Result: the board repeat passes.** R-0061-BOARD closes on every clause of its closing text (`docs/adr/0061-*.md` Register). The kernel carried R0532's `memcpy` and window, so this sitting also exercises the storage path (FatFs sector copies, `am_storage_writeback`) through the tiered `memcpy` on the board: 26 track writes, no failure, and the card's file is consistent. That is evidence for R0532 (spec section 9, Part 4's purpose), recorded there.
