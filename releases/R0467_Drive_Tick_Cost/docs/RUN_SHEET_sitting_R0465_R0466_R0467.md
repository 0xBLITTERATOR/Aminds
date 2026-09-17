# Run sheet — one sitting, three releases (R0465, R0466, R0467)

**For Francesco. These boots are yours alone**, and no figure below may be
inferred from the host. **Written against the CODE as it stands on `main`**,
not against the specifications — every line quoted here was read out of the
source, with its file and line, because a run sheet written from the
specification is how R0454 lost a sitting.

**Tree:** `main`, commit `b4400f93` (R0466 Gate 3 + R0467 Gate 3, both pushed).

---

## 0. The one constraint that shapes this sitting: TWO image classes

This is the finding that decides the whole design, and it is not in any
specification — it is in the code:

```c
/* src/hal/rpi4/main.c:294 */
#if !defined(AM_ENGINE_PROFILE) && !defined(AMINDS_KICKSTART)
    /* the R-PO stage's own sinks; the stage is skipped in the research image */
```

**The R-PO measurement stage — the only thing that prints `busy+output`, which
IS RTF-3 — is compiled out of the Kickstart image.** And R0465's screen,
R0466's write-back and R0467's D8 counters all need the guest, i.e. the
Kickstart image.

**So RTF-3 and the Workbench screen can never come from the same boot.** Two
images, two boots. Your own pre-change capture already says this in its header
(`R0467/docs/evidence/uart_rtf3_before.txt`: *"standard image (no Kickstart
ROM: the R-PO stage is compiled out of the Kickstart image…)"*) — this sheet
just makes it the plan instead of a footnote.

### 0.1 Build both images

```sh
cd /home/francesco/projects/Aminds

# IMAGE A — standard, no Kickstart. Carries RTF-3.
cmake -B build-rpi4-std -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_IMAGE_NAME=r0467-rtf3-after
cmake --build build-rpi4-std -j4

# IMAGE B — Kickstart. Carries the screen, the write-back and the D8 counters.
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0467-ks-after
cmake --build build-rpi4-kickstart -j4
```

Each image announces its own name first, before anything else
(`main.c:1593`), so a capture can never be attributed to the wrong image:

```
=== Aminds IMAGE: r0467-rtf3-after [layout=… kickstart=no music=on] ===
=== Aminds IMAGE: r0467-ks-after   [layout=… kickstart=yes music=on] ===
```

**Check that line first in every capture.** If it says anything else, stop —
you are looking at the wrong image. `build-rpi4-kickstart/` is git-ignored: the
ROM's bytes live in the generated header, the ELF and `kernel8.img`, and must
never enter the tree.

### 0.2 The card

On the FAT boot partition, beside `kernel8.img`:

```
/aminds/disks/Wb13_1.adf
```

### 0.3 For Boot 2 only — a FRESHLY prepared working copy

```sh
cp ~/Amiga_Floppy/Wb13_1.adf /tmp/wb13_write.adf
python3 releases/R0462_Drive_And_Medium/tests/host/adf_startup_edit.py \
        /tmp/wb13_write.adf --write
python3 releases/R0462_Drive_And_Medium/tests/host/adf_startup_edit.py \
        /tmp/wb13_write.adf --report
```

Put **that copy** on the card as `/aminds/disks/Wb13_1.adf`, and note its
SHA-256 before you do.

> **Boot 2 is ONE-SHOT per prepared diskette.** The write-back only runs when
> the guest has actually written AND the medium is quiet at two consecutive
> statuses (`am_storage_rpi4.c:507-522`). Re-running it on a copy the model has
> already written back produces **no write-back at all** — correctly, because
> the guest finds `amindsdir` already there and writes nothing new. If Boot 2
> has to be repeated, start again from §0.3.

---

## 1. BOOT 1 — image A (`r0467-rtf3-after`): RTF-3

This is **R0467's primary criterion** and the shortest boot. No diskette is
needed; the card can carry either image file as long as the banner matches.

### The line that matters

```
[R-PO+pacing] busy+output=<n>  +pacing(capacity)=<n>  paced(throttle ON)=<n>
```
(`main.c:2549`), and just above it:
```
[R-PO] thermal control - none x4 (run order): <n> <n> <n> <n>
```
(`main.c:2429`).

### The checks, against figures already recorded

| # | figure | pre-change (2026-09-16, `uart_rtf3_before.txt`) | what discharges |
|---|---|---|---|
| 1 | **`busy+output`** | **104** | **≥ 115** (RTF-3's 1.15× criterion — your §4.5.1 decision, not the stale 1.25×) |
| 2 | `none x4` (bare machine) | **110** (and 138 / 137 / 133 before R0462 put a drive in the machine) | recovery toward the 133–138 band |
| 3 | `paced(throttle ON)` | 100 | stays 100 — the machine still holds Amiga speed exactly |
| 4 | `throttled=` / temperature | `0x0`, 30–39 °C | must stay flat, or ADR-0052 D4's validity condition fails and the reading is heat, not the model |

**Check 1 is the release's go/no-go.** Checks 2–4 say *how much* and *whether
the reading is honest*; only 1 decides.

---

## 2. BOOT 2 — image B (`r0467-ks-after`), with the prepared diskette

One boot carries all three remaining objectives. Capture from the first byte
and **hold the capture open until the `storage: written` line actually
appears** — past t = 65 s is necessary and *not* sufficient, and that
distinction is exactly what cost the 2026-09-16 sitting.

### 2.1 R0465 — the screen

Watch Workbench come up. **On the host, on this same tree, Workbench 1.3 is
drawn unsheared at frame 3,190 of a 6,000-frame budget and is still correct at
frame 6,000** (`R0465/docs/gate4/host_half.md`). On the board I need the same
thing with your own eyes on it:

- the CLI screen, then the Workbench screen: title bar *"Workbench release.
  … free memory"*, the two gadgets, and the **RAM DISK** and **Workbench1.3**
  icons with their labels;
- **no shear** — no per-line horizontal drift. The defect looked like every
  line sliding right by one hires word, 16 pixels, accumulating down the
  screen.

A photograph of the screen is the evidence here. Compare against
`R0465/docs/gate4/screen_workbench_f03190.png`.

### 2.2 R0466 — the write-back

```
[R0463] storage: written stop=<n>us bytes=901120 fsync=<n> sha256=<64 hex> generation=<n> runs=<n>
```
(`am_storage_rpi4.c:1085-1102`).

| # | field | bound | source |
|---|---|---|---|
| 1 | **`stop=`** | **≤ 5,000,000 µs** — the bound this release exists to meet. It read **5,781,233 µs** before | the release's own bar |
| 2 | **`runs=`** | **2** for a contiguous copy; **f + 1** if your working copy is fragmented in f pieces; **1,761 means the coalescing did not happen at all** and is the one value that fails the release outright | `am_storage_rpi4.c:1095-1100` |
| 3 | `fsync=` | **0** — anything else is FatFs reporting a failure | R0463's bar, unchanged |
| 4 | `generation=` | **non-zero** — the guest's write reached the medium | R0463's bar, unchanged |
| 5 | `sha256=` | must equal the card's own hash after the run (§3) | R0463's bar, unchanged |

**`stop=` and `runs=` together are the whole release.** They separate three
outcomes that have different consequences: coalescing happened and the card
streamed (`runs=2`, `stop` ≈ 0.4–1.3 s → **discharged**); coalescing happened
and the card did **not** stream (`runs=2`, `stop` still ≈ 5.8 s → **H-1 fires:
the gain was all-or-nothing and the fallbacks are ACMD23 pre-erase, then
alternative B**); coalescing did not happen (`runs=1761` → a defect in the
seam, not a finding about the card).

The load line from earlier in the same boot is worth keeping for the record:
```
[R0463] storage: loaded Wb13_1.adf bytes=901120 clusters=<n> sectors=<n> stop=<n>us sha256=<64 hex>
```
(`am_storage_rpi4.c:855-865`).

### 2.3 R0467 — the D8 counters

On the status lines (`main.c:786-794`):
```
 dma_hold_episodes=<n> dma_late_links=<n> min_fresh_segments=<n>
```

| window | pre-change | fork, declared BEFORE the sitting |
|---|---|---|
| inside D8's `[prime, t = 60 s]` | `14` (17 on another boot) / `35` / `0` | **restored to 0 / 0 / ≥ 4 → discharged.** **Not** restored → the residual is the Workbench-era workload's own real-time cost: **a new finding under §28.3, not an extension of this release** |

Read them at the **t = 5 s** and **t = 15 s** statuses too: pre-change they were
healthy at 5 s and collapsed at 15 s, when Workbench takes the screen.

### 2.4 What must NOT have changed — R0462's disk behaviour

Same capture, no extra work: `bad_sectors=0`, DSKBLK reaching **131**, and the
diskette still readable. On the host at 6,000 frames these are unchanged from
R0462's own Gate 4.

### 2.5 `max_drain_gap_us` — record it, do not judge it

It is a **cumulative maximum** (`am_audio_rpi4.c:479-481` and `:513-516`, both
sites taking `max_drain_gap` up and never down) and it is **never reset at the
write-back**: `am_audio_rpi4_reset_counters` has **four** call sites —
`main.c:1350` in `ks_on_start`, and `:2168` (R0447 LISTEN), `:2246` (R0459
MUSIC) and `:2538` (the R-PO paced reading stage) in `kernel_main` — and in the
Kickstart image the guest run resets only at `ks_on_start`, because the other
three belong to stages this image does not run. The write-back's own resume is
`gov_prime()` alone, which resets nothing, so the write-back's interval is read
as the **jump between the status before it and the status after** (420 →
14,125 µs on the 2026-09-16 boot). Its 144 µs bound is declared *"with the
polled fallback live"* while every board capture so far reads `path=dma`. Write
the value down; it is a check only if a capture ever reads `path=polled`.

*(This paragraph carried `main.c:1329` and the words "called only at" from
R0463's run sheet until 2026-09-17, when the anchor was checked rather than
inherited: `:1329` is a `return` on the no-diskette branch and carries nothing,
and the exclusivity was false as stated. The substance survives — the counter
genuinely is not reset at the write-back — but it survives on the four sites
above, read from the code.)*

---

## 3. After Boot 2 — the part only you can do

- Power-cycle the board.
- Read the card on your own computer and take the SHA-256 of
  `/aminds/disks/Wb13_1.adf`. **It must equal the `sha256=` printed by the
  `storage: written` line.** That is the proof that what the model wrote is
  what the card holds.
- Optionally a third boot on image B: the startup-sequence prints the file's
  content, so `AMINDS-R0462-WRITE-TEST-OK` can be read on screen.

---

## 4. What I need back

1. Boot 1's capture, whole.
2. Boot 2's capture, whole, **including the `storage: written` line**.
3. A photograph of the Workbench screen.
4. Your own hash of the card's file.

---

## 5. What is already true, so you are not checking it again

- **Host `verify`: rc=0, 29,365 `[PASS]`, 0 `[FAIL]`** on the merged tree, and
  **29,300 / 0** on the R0466-only commit, verified separately so each commit
  stands on its own.
- **R0465's host half is GO**, with the committed implementation reproducing
  the Gate 0 scratch-patch evidence byte-for-byte.
- **R0463's board half is proven**: the card's bytes were byte-identical to the
  host's reproduction and `unadf` read the guest's file out of them.
- **R0462's D4.6** — the erratum about *"inserted before the stage"* — is
  documentary and annotated at Gate 5; the reading D4.6 made its single go/no-go
  is RTF-3, which Boot 1 above supplies. Nothing else in R0462's owed list needs
  anything from you at the board.

## 6. Expect these, and do not report them as defects

- The Kickstart image prints no `busy+output` line at all — §0 explains why.
- Boot 2 on an already-written-back diskette produces no write-back — §0.3.
- The free-memory figure on the Workbench title bar changes once shortly after
  the screen opens (868,624 → 887,168 on the host). That is the guest, not us.
