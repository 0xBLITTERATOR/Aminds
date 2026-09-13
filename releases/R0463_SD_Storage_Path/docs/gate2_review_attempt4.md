# R0463 — Gate 2 Architecture Review, attempt 4 (blind), ADR-0059 revision 5

- **Recorded as received.** The review came from the `gate-architecture-review`
  subagent (Opus 5) on 2026-09-13 and was reproduced by the session. Its
  findings, citations and verdict are kept in full.
- **Reviewer's scratch material** (not in the repository):
  - a behaviour harness running the pinned, patched `ff.c` with
    `FF_USE_FASTSEEK 1` on a 64 MB FAT32 RAM disk (512-byte clusters, a
    fragmented 901,120-byte file, a logging `disk_*` seam);
  - `f_mkfs`, used only to build its own experiment images.

**Model and settings:**

- Opus 5, the subagent's default. The Machine Timing override does not apply.
- `.claude/settings.json`: a `permissions` block only.
- `~/.claude/settings.json`: `model: claude-fable-5-1[1m]`. There is no
  effort or fallback key, and this setting does not govern the subagent.

**What was reviewed:** `docs/adr/0059-sd-storage-path.md` at `ecbb6b1e`,
read with `git show`.

**How:**

- Every file:line was opened at `ecbb6b1e`.
- The vendor files were re-fetched at `bba53a11`, and their hashes match.
- FatFs was re-fetched and re-patched; `ff.c` hashes to `3c30280f…`, which
  matches ADR-0060.

## Verdict: FAIL

Two blocking findings. Both fixes are local, and every attempt-3 blocker is
genuinely repaired. With B-1, B-2 and the conditions applied, the reviewer
expects PASS WITH CONDITIONS.

## 1. Attempt-3 findings: claimed repair against the actual text

- **B-1 (SDHOST): repaired.** `dts:416-418` is exact, and the hash matches.
- **B-2 (`BPB_HiddSec`): repaired.** The subject is gone; HYP-SD2 is restated.
- **B-3 (ADR-0008): repaired.**
  - `0008:65-68` is quoted accurately.
  - `:93-115` records the discharge.
  - Both sink headers live in `include/aminds/`.
- **B-4: repaired.** D1 points to ADR-0060.
- **C-1: applied exactly.** `guest.c:768`, `:776`, `:778` and `:818` are
  right, and `:783-817` only prints, samples the LED and attaches the sinks.
- **C-2: applied.** `main.c:816-821` and `:820` are right, and A2.2(1) is at
  `0056:1080-1086`. The ring-recovery choice, however, is C-9 below.
- **C-3: partly applied.** The hooks, the callback and the check clause are
  applied. The bound on N is **B-1**.
- **C-4, C-7, C-8, C-10: applied.**
- **C-5: applied in form, defective in substance.** See B-2 and C-1 to C-4
  below.
- **C-6: applied.** Boot 2's remaining gaps are C-10 below.
- **C-9: applied.** The schematics disposition is at
  `vendor_sdhost_and_bcm270x_rpi.txt:70-84`. The per-hit dispositions were
  not re-derived.
- **C-11: applied, with one gap** (m-2).
- **C-12: still incomplete** (C-11 below).
- **Minors:** m-1, m-3 and m-4 are exact; m-5 and m-8 are applied.

**Every other citation is exact:** `mmu.h:47`; `am_fb_rpi4.c:148-166`,
`:168-199` and `:807`; `am_audio_rpi4.c:576-599` and `:780`;
`guest.c:904` and `:912`; `main.c:945`; `CMakeLists.txt:1140-1150`; the
datasheet's §1.2.4 sentence; the mailbox's EMMC2 clock (`:249`) and
"SD Card" (`:168`); `ff.c:1560`, `:3592`, `:4211` and `:4587`; `get_fat`'s
mask and range check (`:1189`, `:1212`); ADR-0056 D3, D8 and A2.2(1).

## 2. BLOCKING

### B-1 — D3's polled-fallback bound misstates ADR-0046 D5

**The text.** ADR `:190-191`: *"ADR-0046 D5, as amended by ADR-0056, keeps
the polled fallback's conservative ≈ 577 µs"*. The disposition's C-3 row
repeats it.

**What the sources say:**

- **ADR-0046 D5's amendment (`0046:176-182`)** keeps the 144 µs rule for
  the polled fallback, *"as a **conservative** rule: the FIFO is 64 words,
  so the true figure is ≈ 577 µs (… R-AD3, pending its direct VERIFY,
  ADR-0056 D8.10)"*. So 577 µs is the true figure, still pending its
  VERIFY, and the conservative rule is 144 µs.
- **ADR-0056 D7 (`0056:435-436`):** *"… ADR-0046 D5's conservative 144 µs
  rule."*
- **The live register** (`PLATFORM_INPUT_MILESTONE_STATE.md:77`) says the
  same.

**Why it matters.** "The stricter of the two" would allow hook gaps four
times longer than the rule on the polled path. The FIFO would then empty,
and the PWM gaps, breaking rule 1's "a stop holds the last sample". A
citation that does not carry its claim is blocking under §6.4.

**Fix.**

- State 144 µs as the polled rule, with 577 µs as R-AD3's pending true
  figure.
- Bind N to 144 µs whenever the polled path is live.
- Correct the disposition's C-3 row.

### B-2 — "Chain sanity is FatFs's" fails for a cyclic chain

**The text.** ADR `:315-321` says FatFs masks and range-checks entries.
D8 `:386-387` pre-declares that a cyclic chain, a bad-cluster mark and a
short chain are each refused before any write.

**What the pinned `ff.c` does:**

- **`CREATE_LINKMAP` (`:4592-4604`)** loops `while (cl < fs->n_fatent)`
  with no bound on its iterations. A table that is too small only sets
  `FR_NOT_ENOUGH_CORE` after the loop (`:4606-4611`). Any cycle contains a
  link that is not `pcl + 1`, so the outer loop never ends.
- **`f_read` (`:4029-4043`)** follows the chain by file size. On a cycle it
  re-reads clusters and returns `FR_OK`.

**What the harness showed:**

| corrupt chain | `f_read` | `CREATE_LINKMAP` |
|---|---|---|
| cyclic: the last cluster points back to the 4th | r=0, br=901120, with duplicated data | had not returned when the 3 s timeout fired |
| bad-cluster mark | `FR_INT_ERR` at 2,048 bytes (`clst2sect` gives 0, `:4045-4046`) | `FR_OK` with a one-fragment map, silently short |

**Consequences:**

- A card with a cyclic FAT hangs the board inside a stop.
- The load silently takes in duplicated bytes.
- The pre-declared host test would hang.
- Aminds cannot patch FatFs, because ADR-0060 S3.2 makes `ffconf.h` the only
  file the project owns.

**Fix:**

- **(a) At load,** detect a cycle at Aminds' own seam: a data LBA read twice
  refuses the load. The check is bounded by the file size.
- **(b) At write-back,** replace `CREATE_LINKMAP` with a walk bounded by the
  file size. For example, a read-only open with an ordinary cluster-by-cluster
  `f_lseek` (`:4647-4653`) that records `fp->clust`, or a re-read that
  records LBAs. Compare the result with the load-time sequence.
- If `CREATE_LINKMAP` is kept, use it only on a chain already proven
  acyclic.
- Restate guard 3 as partly Aminds' own, and state which layer refuses which
  corrupt chain, and when.

## 3. CONDITIONS

**C-1 — Define how the whitelist is filled.**

- **The problem.** Without `cltbl`, `f_read` made 16 FAT-sector reads into
  `fs.win`, interleaved with the 1,760 data reads; with `cltbl` set it made
  0. Mount and `f_open` also read the boot sector, FSInfo and the directory.
  As worded, the FAT could enter the whitelist.
- **Fix:**
  - record only reads whose buffer is not `fs->win`, or derive the set from
    the bounded walk;
  - state the order of map-building and reading;
  - take the directory sector from `fp->dir_sect`;
  - check every LBA of a multi-sector call.

**C-2 — `CREATE_LINKMAP` preconditions.**

- **The problem.** It is a fast seek only if the caller has set
  `fp->cltbl`. On an `FA_WRITE` file with `cltbl = NULL` it becomes a normal
  seek to 4 GiB − 1 and extends the file; the harness logged FAT writes from
  LBA 110.
- **Fix:**
  - build any map on a read-only open, with the table set;
  - enforce that in the `f_*` check;
  - name the exception in D4.

**C-3 — Guard 2 must also compare `fp->dir_sect` (and the entry offset)
before writing.**

- **The problem.** The directory-sector write comes last (`f_sync`,
  `:4275-4285`). A relocated entry would be refused only after all 1,760
  data sectors had been written.
- **Fix:** build the complete allowed set before `f_write`.

**C-4 — Check the returns.**

- **The problem.** With `cltbl` set, `f_write` uses `clmt_clust`
  (`:4138-4139`). Past the end of the map it returns 0, and `f_write` stops
  with `FR_OK` and a short `bw` (`:4146`).
- **Fix:**
  - require `bw` = 901,120 and `f_sync` = `FR_OK` before the completion
    line;
  - state whether `cltbl` stays set, which would close ADR-0060's
    short-chain-allocates residual.
- **Confirmed by the harness:** exactly 1,760 data sectors plus one
  directory sector (LBA 1121) are written, and no FAT, FSInfo or boot
  sector.

**C-5 — Write back only when the medium has changed.**

- **The problem.** Otherwise every eligible status rewrites 901,120 bytes
  and `DIR_ModTime`.
- **Fix:** add a changed-since flag or generation to D10's list from R0462.
  R0462's list (`:149-151`) has none.

**C-6 — `FF_USE_FASTSEEK 1` was not in ADR-0060's evaluation build.**

- **The problem.** Upstream `ffconf.h:37` is 0, and the evaluation changed
  only LFN, the code page and NORTC.
- **Fix:** record S3.2's reason comment, re-run the build at Gate 3 with the
  shipped configuration, and add a Register row.

**C-7 — The host tests must run the shipped orchestration, not a replica.**

- **The problem.** The storage file (seam, load, write-back) must be free of
  MMIO, with its block device injected, so it compiles hosted unchanged.
  This is the R-PO replica lesson (`PLATFORM_INPUT_MILESTONE_STATE.md:69`).

**C-8 — Vendor evidence used beyond ADR-0060 S4's scope.**

- **The problem.** S4 admits vendor evidence for the controller's address,
  supplies and quirks only. Context item 2 uses the 118-tag enumeration, and
  Alternative (C) uses `&sdhost`'s status.
- **Fix:** mark both as corroboration that decides nothing, or ask Francesco
  to widen S4. Both alternatives stand on their other reasons: (C) on
  EMMC2's mailbox clock (`firmware_mailbox_property_interface.md:249`), and
  (B) on §6.4.

**C-9 — Decide the ring's resume here.**

- **The problem.** A re-prime to target fill on the DMA path is not a
  ratified procedure. It is either D7's re-initialisation or something new,
  and choosing it at Gate 1 would change ADR-0056 without an ADR.
- **Fix:** leave the ring to the controller's clamped slew as ratified,
  re-initialise it per D7 with the costs stated, or declare an ADR-0056
  annotation.
- **Also state two ordering facts** (`guest.c:875`, `:901-906`, `:913-914`):
  - `on_status` runs after `now` is sampled, so a stop is charged to the
    next 5 s window;
  - it runs before the status line's `"\n"`, so the write-back line splits
    the status line.
- **What is sound:** the governor re-anchors, the `back_parity` recompute is
  a no-op in steady state, and neither stall rule trips.

**C-10 — Boot 2 is under-specified.**

- **The problem.** Who writes the known pattern?
  - If the guest writes it, name R0462's decoder path.
  - If stage code writes it, that is test-only code in a boot image, which
    must be disclosed and justified under the intermediate-configuration
    rule.
- **Fix:**
  - declare boot 2's printed lines, including the SHA-256;
  - make the "changed FAT" host test's change by raw edit or with the
    independent tool, never through FatFs (B-iii).

**C-11 — Register and ratification list.**

- **Add Register rows for:**
  - B-2's cycle handling;
  - C-3's directory-sector check;
  - C-5's dependency;
  - C-6's option;
  - the swap command path (owner: the unopened input release);
  - D10's insert between reset and the first step, which R0462's list does
    not yet carry.
- **D10:** "see its ADR" should read "to be decided in R0462's ADR".
- **Ratification list:** add CONV-SD1, FAT32-only and DD-only, each with a
  one-line reason and cost.

## 4. MINOR

- **m-1.** D5: the directory-entry sector also holds other entries.
- **m-2.** D9's static state omits guard 2's second map or walk buffer.
- **m-3.** `check_no_dynamic_allocation.sh:21` scans only `src/machine/` and
  `src/hal/`. Name the check that keeps FatFs allocation-free
  (`FF_USE_LFN` ≠ 3, no `ffsystem.c`).
- **m-4.** On the DMA path the ring is empty during a stop, so the chain
  reaches its R1 hold whatever N is. N binds only on the polled path.
- **m-5.** ADR-0008's own Consequences (`0008:73-76`) already put "storage"
  under `src/hal/rpi4/`. That is the positive citation D9 lacks.
- **m-6.** List the exact `f_*` symbols once.
- **m-7.** `PLATFORM_INPUT_MILESTONE_STATE.md:53` is stale ("a HAL storage
  interface"; "ON HOLD … next: revision 5").

## 5. What is right and should survive

- **The attempt-3 blockers** are all repaired, and every other citation
  holds.
- **D3's load placement** is exactly right: after init, ROM load and reset,
  and before `gov_prime` and the first step.
- **Write-back after t = 60 s** stays outside the ADR-0056 D8 window as
  ratified.
- **Resume by `gov_prime()` alone** is sound, and Alternative (N) is right.
- **D5's description of FatFs's write** matches the code and the harness: no
  allocation, only the data sectors plus the directory sector.
- **Corrupt chains:** out-of-range entries, bad-cluster marks and short
  chains are refused at load by `f_read`, before any write.
- **`:3592`** enforces 512-byte sectors.
- **Classification.** The CONV and HYP classifications are right. So are the
  two-boot pair, with a host OS reading the card and a power cycle, and the
  serialisation after R0462's Gate 3.
- **Placement.** D9's placement is right, and ADR-0008 is represented
  accurately.
- **ADR-0060.** ADR-0059 is consistent with it, apart from C-6 and C-8.

**What goes backward:** B-1, B-2 and C-1 to C-11 to this Gate; nothing to
Gate 0; C-10's boot 2 to the Release Document.

## 6. Gate 3's model

**Opus.** The reasons: write access to the boot card, register access
resting on hypotheses, a deliberate stop inside the governor and audio loop,
and guard code that depends on FatFs internals, as B-2 shows.
`gate-deep-investigation` is reserved for D7.1 or a refuted hypothesis.
