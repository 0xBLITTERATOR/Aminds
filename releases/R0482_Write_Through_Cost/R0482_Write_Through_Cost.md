# R0482 — A disk commit is one block write

**OPENED and IMPLEMENTED 2026-09-21** under Manifest §28.3, against Francesco's
second benchmark: *"il 100% fisso dopo la scrittura su disco."* Owner:
performance / the storage path. **The design and its reasons are ADR-0059
Amendment A3, which is PROPOSED and is his to ratify** — this document does not
restate it.

## In one paragraph

R0480's write-through worked on the board and cost **35 ms per 512-byte commit**,
`ratio` 93–98. The cost was accounted for to the millisecond — 25 block reads
and 2 writes per commit (counted on the host), a ~15 ms UART line printed with
the machine stopped, and a SHA-256 over the whole image — and every part of it
was ours rather than the card's. Write-through now writes the changed sectors
**straight to the LBAs the load recorded**: one device write per contiguous run,
nothing else. The periodic backstop (measured at 355 ms of pure waste) is
retired; a stop shorter than one field no longer discards its time; and the disk
swap uses the same path, which also removes the `refused not-due` it printed on
the board.

## What changed

| file | change |
|---|---|
| `am_storage_rpi4.{h,c}` | `am_storage_write_sectors` — by LBA, through the recorded sector map |
| `main.c` | `ks_write_through` uses it, prints nothing, times itself, retries failures once a second, re-anchors only a stop ≥ one field; the swap calls it after the eject and **refuses the swap if data is outstanding**; the periodic write-back is gone; four counters join the status line |
| R0463's host test | the direct write on a contiguous and a **fragmented** image, block operations counted |
| `tools/check_rpi4_boot_image.sh` | exactly one route to the card |

## Two defects of my own, found here

**The swap still carried this morning's defect.** R0480's fix separated the two
policies on the *span* path, but `ks_disk_swap` called the whole-image
write-back, which keeps the periodic guards — so a swap after a guest write
would still have printed `refused not-due`. Found while wiring this release, not
on the board.

**My first test of the run-splitting could not fail.** Its "fragmented" case
wrote a track that sat inside one fragment, and asserted `writes >= 1`. Two
mutations of the run logic both passed it. It now writes the whole image across
every fragment boundary, and both mutations fail.

## Evidence

Host storage test **171 checks, 0 failures** (150 before); host `verify` rc=0,
29,533 `[PASS]`; cross build rc=0; cross `verify` rc=0, 40 `[PASS]`; the guard
bites on a re-added write-back and on a second write route.

## What only the board can say

`wt_max_stop_us` on the status line — projected ~3.3 ms — and `ratio=100`
through a guest write. Both are on `NEXT_BENCH_SITTING.md`.

---

## Gate 5 — FROZEN 2026-09-29 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

§32.1 functional: a disk commit is one block write; commit `d63377a9` (2026-09-21). §32.3 validation: host storage test 171 checks, 0 failures; host `verify` `rc=0`, 29,533 `[PASS]`; cross `rc=0`; bare-metal 2026-09-22 (commit `9f6b22f7`): **benchmark 2 — `ratio` 100 through a guest write — met from the second commit on**; the first commit's 333 ms was excluded from our side by count on the host (0 block reads, 1 block write on the first commit as on the second; commit `4024991a`) and attributed to the card's first program cycle after idle. §32.4: the residual rows above carried. Frozen on this evidence by R0502.
