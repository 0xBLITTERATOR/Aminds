# R0463 — Gate 4, the host half: §8.1 discharged item by item

**Date:** 2026-09-16. **Scope:** the host half only. **No Bare-Metal Target
Validation was performed, attempted or simulated** — ADR-0059 D7 and D8's two
boots are Francesco's alone, and everything this document says about the board
is about *where a figure will be read*, never about a figure.

**Method.** Every claim below was checked against the test source, not against
the Gate 3 summary that asserted it. "Discharged" means a named check in a
named file whose failure would fail `verify`. Two items were **not** what the
specification says, and both are repaired here (§8.1 item 7's `short-write`
branch; items 9 and 13's "shown to bite"). The specification was amended for
both, and for I-SD15, before this document was written.

---

## 1. The runs

| run | result |
|---|---|
| host `cmake --build build_gate4_r0463 --target verify` | **rc=0**, **29,293 `[PASS]` / 0 `[FAIL]`** |
| `test_sd_rpi4` | `=== 540 checks, 0 failures ===` → `[PASS] R0463 am_sd_rpi4: all 540 checks` |
| `test_sha256` | `=== 157 checks, 0 failures ===` → `[PASS] R0463 SHA-256: all 157 checks` |
| `test_storage_rpi4` | `=== 141 checks, 0 failures ===` → `[PASS] R0463 am_storage_rpi4: all 141 checks` (132 before; +9 is guard 5's short write) |
| Pi 4 `cmake --build build-rpi4-gate4 --target verify` | **rc=0**, **40 `[PASS]` / 0 `[FAIL]`** |
| `kernel8.img` | `0a442e9baca88221b39eb8cb90f4c6d1a58693989b22410aea082bc8e16cd10e`, **615,100 bytes** |

**The image is byte-identical to the baseline this Gate started from**
(`0a442e9b…`, 615,100 bytes — R0462's own Gate 4 host half). That is the
expected and required outcome: Gate 4 added tests and documents, and changed no
shipped source file. A changed hash here would have been a defect.

**The `[PASS]` count did not move** (29,293 before and after) although the
storage suite gained nine checks: the three R0463 suites print **one** `[PASS]`
line each, and their check counts live in the summary lines quoted above.

Repository checks inside those two runs, all rc=0: FatFs vendoring, storage
confinement, FatFs call sites, the R0463 line spelling, the freestanding driver
syntax check (including its **second** `main.c` pass with `AMINDS_KICKSTART`
defined), and `tools/check_rpi4_boot_image.sh`.

---

## 2. §8.1, item by item

| # | criterion | disposition | where |
|---|---|---|---|
| 1 | the identification state machine (§3.7) | **discharged** | `test_sd_rpi4.c` `test_identify_sdhc` (1a) and `test_identify_refusals` (1b–1h): SDHC accepted (1a); SDSC CCS=0 refused, CMD2 never sent (1b); no CMD8 answer refused, not retried (1c); ACMD41 busy 1.1 s refused at ≥1 s and <1.05 s, with a 0.9 s card accepted as the counter-case (1d); a bad CMD8 echo retried once then refused, and a good second echo accepted (1e); RCA 0 makes CMD3 repeat once, a second zero refused `rca-zero` (1f). Beyond the list: the controller-side refusals (1g) and a stalled hook breaking the ACMD41 interval by name (1h) |
| 2 | the divider | **discharged** | `test_divider` 2a: both modes × 24 base clocks (0 included) × both targets, against a **brute-force oracle written in the test**, plus A2 §2.2.15's own two worked examples; 2b: identification in 200–400 kHz or a named refusal, over the same table, asserting no command was sent when refused |
| 3 | the error path, the response check, the line resets, CMD13 | **discharged** | `test_error_path` 3a–3j. The E-bit mask is **re-typed from PL Table 4-42 in the test** and compared with the header's (`test_sd_rpi4.c:1153-1172`), so the header is not its own oracle; S-type-only statuses succeed on all five commands (`:1213-1227`); the resets follow the bits, including a Data Timeout Error in CMD7's busy wait resetting both lines and a D07 bit resetting both (3i); CMD13 once after a clean read and a clean write with the RCA in [31:16], `CARD_ECC_FAILED`/`ERROR` in its response refusing the call unretried, and `CARD_ECC_FAILED` in a **later block's R1** refusing at that block **with no CMD13** (3j) |
| 4 | the wait hook, per poll and per block | **discharged** | `test_wait_hook` 4a (events on the 4th read: >100 not-ready reads, zero violations of the fake's own hook rule) and 4b (exactly one hook call per block over 8 blocks, then hook calls ≥ not-ready reads + 8) |
| 5 | SHA-256 | **discharged** | `test_sha256.c`: NIST's two published examples whole **and in every chunk size 1–64**; FIPS 180-4 §5.1.1's padding boundaries against `sha256sum` run during the test; a 901,120-byte vector against both a pinned digest and a live `sha256sum`, fed whole, as sectors, as clusters and in uneven pieces |
| 6 | CONV-SD8 | **discharged** | `case_conv_sd8`: one quiet status is not enough; a direct write-back then refused `not-due` **with no write to the card**; two quiet statuses with a changed indicator release it; never with the window closed; a write in flight at either sample holds it off; an indicator that moves between samples is not a quiet pair |
| 7 | the storage unit, over D8's two host lists | **discharged, after one repair** | thirteen cases in `test_storage_rpi4.c`. **The repair:** guard 5's `short-write` branch had no case behind it — see §3 below. Everything else held: the load's SHA-256 against `sha256sum`; every §5.1 refusal; every §5.2 guard; the seam refusing an out-of-whitelist LBA **while armed**, probed from inside the block device; the image byte-for-byte unchanged after every refusal; a completed write-back read back with `mcopy` and `fsck.fat -n` clean; the test's own FAT parser (`:550-734`) reading the BPB, the chain and the directory entry independently of FatFs |
| 8 | the wait hook's default (I-SD14) | **discharged** | 4c/4d/4e: a hooked reference run, then the same run with no hook — equal not-ready reads, data-port reads, CMD17s **and generic-timer reads** — with the fake's violation counter proving the hook was really absent; `NULL` uninstalls and no call arrives after |
| 9 | the spelling check registered, its clauses shown to bite | **discharged, after one repair** | registered in `CMakeLists.txt:3380`. "Shown to bite" was prose from Gate 3; it is now `tests/host/check_r0463_clauses_bite.sh` — **8 mutations, 8 distinct failures**, with the unmutated copy asserted to pass first |
| 10 | the image carries the storage path (I-SD13) | **discharged, re-measured** | the cross `verify` PASSes all eleven symbols. Re-measured at Gate 4 rather than inherited: built from a scratch copy with the `-Wl,--undefined=` block deleted, the image defines **none** of the eleven and falls **615,100 → 566,616 bytes**. The retention is still load-bearing |
| 11 | the medium adapter over the ratified `am_disk_medium_t` (I-SD10) | **discharged** | `case_medium_adapter` (a)–(d): the same load through a view over a real `am_disk_medium_t` yields byte-identical bytes **and an identical printed line**; `generation` untouched by the load and by a refusal; a refused load zeroes the medium's own bytes; a completed write-back through the adapter reaches the card, `mcopy`-verified and `fsck`-clean |
| 12 | the status window as the stage drives it (I-SD17) | **discharged** | `case_status_window`: statuses at t = 55, 60, 65, 70 s with `window_open = (seconds >= 65u)` — `ks_on_status`'s own expression — nothing due at 55 or 60 even with two quiet samples and a changed indicator, and due at the first status from 65 s |
| 13 | the stage's structure | **discharged, after the same repair as item 9** | the cross `verify`'s five clauses PASS. Bitten at Gate 4 by the same harness: **6 mutations, 6 distinct failures** (the load deleted; the load moved after `gov_prime()`; the window lowered to 55 s; the wait-hook install removed; the audio path making a storage call; a print inside the block device) |
| 14 | the stage's code is compiled (I-SD19) | **discharged** | `tools/check_rpi4_driver_syntax.sh` runs `main.c` twice, the second time with `AMINDS_KICKSTART=1`; both passes appear in the host `verify` output |

**Not host-dischargeable, and not claimed:** HYP-SD1 to HYP-SD4, every D7
VERIFY item, and the three §8.3 figures. They are the board's, below.

---

## 3. The one gap found, and what was done about it

**Guard 5's `short-write` branch was code with no case behind it.** ADR-0059
D8's write path pre-declares *"guard 5 printing the error line on a short
write"*; the Gate 3 suite's two guard-5 cases make the **card** fail, which is
`write` and `sync`. `AM_STORAGE_ERR_SHORT_WRITE` was never returned by any
test.

It is now `case_guard5_short_write`, and it is reached the way a card reaches
it, on FatFs's own text rather than through a test-only seam:

- FatFs stops short in exactly one place — *"Could not allocate a new cluster
  (disk full)"*, `ff.c:4146` — so the case needs **no free cluster** (the mount
  reads FSInfo's free count, `ff.c:3659`, `FF_FS_NOFSINFO` is 0, and
  `create_chain` returns 0 at once when it is zero, `ff.c:1563`) **and** a
  chain that ends before the file's size.
- The chain break **cannot** be made before the write-back: guard 1 walks the
  chain and refuses a break it can see. That is guard 1 working, and it is why
  the break is made **mid-write, from inside the block device**, at a cluster
  far enough down that its FAT sector is not the one FatFs holds in its single
  window at that moment.
- Both edits are raw bytes, never through FatFs (ADR-0059 D8).

It asserts D5 item 5: `short-write` returned, the refusal line printed, **no**
completion line, and every sector the abandoned write touched still inside the
whitelist — which is ADR-0059's registered crash window, observed rather than
argued.

**Ordering, disclosed.** The case was written before §8.1 item 7 was amended.
The *criterion* was not invented here — it is ADR-0059 D8's and §8.1 item 7's
already — but the record of how it is reached (I-SD20) reached the
specification after the code. A minor §11.1 deviation, recorded rather than
tidied away.

---

## 4. Test-authoring bugs found and fixed

This project records these rather than silently correcting them. Both are in
the **new** harness; the 132 pre-existing checks held unchanged.

1. **The bite harness computed the repository root one level short**
   (`../../..` from `releases/R0463_SD_Storage_Path/tests/host/` lands in
   `releases/R0463_SD_Storage_Path`). Every mutation then "failed" on a missing
   file and would have been scored as a clause biting. It was caught by the
   harness's own guard — *the unmutated copy must pass first* — which is the
   reason that guard exists. Fixed to `../../../..`.
2. **The harness ran `tools/check_rpi4_boot_image.sh` without the cross
   binutils**, and that script falls back to bare names on `PATH`: the
   eleven-symbol retention clause reported a FAIL that looked like an image
   defect. This is the instrument defect already registered in
   `PLATFORM_INPUT_MILESTONE_STATE.md` (the script does not verify its own
   tools exist). The harness now resolves `RPI4_OBJDUMP`/`RPI4_NM`/
   `RPI4_READELF` and **skips the boot-image half loudly** if they are absent,
   rather than reporting false bites. **The underlying script is not repaired
   here** — §6.5, and its owner is Platform Output.

---

## 5. What remains for the board — Francesco's alone

**Nothing below was done, and nothing below may be inferred from the host.**

ADR-0059 **D7** items 1–6 and **D8**'s two boots, serialised after R0462's
Gate 3. The three §8.3 figures, and where each is read in the capture:

| §8.3 figure | read from | the instrument prints it |
|---|---|---|
| the load stop, identification included, **≤ 5 s** | `[R0463] storage: loaded Wb13_1.adf bytes=901120 clusters=<n> sectors=<n> stop=<n>us sha256=<64 hex>` | **yes** — `am_storage_rpi4.c:712-725`. The `stop_start_us` it measures from is sampled in `ks_storage_load` **before any mailbox or card access** (`main.c:1215`), so the figure includes the read-backs, the as-found dump and the identification. The identification's own share is separately visible as `us=<n>` on the `sd: init ok …` line |
| a write-back stop, **≤ 5 s** | `[R0463] storage: written stop=<n>us bytes=901120 fsync=<fr> sha256=<64 hex> generation=<n>` | **yes** — `am_storage_rpi4.c:923-934`, from a start sampled in `ks_on_status` (`main.c:1415`) |
| the longest interval between hook calls, **≤ 144 µs** | `max_drain_gap_us=<n>` on the 5 s status line | **for the write-back stop only.** The drain is the storage driver's wait hook, and `max_drain_gap` is exactly the gap between drain calls (`am_audio_rpi4.c:479`, `:514`), so the status **after** a write-back carries it. **For the load stop it is not readable:** `ks_on_start` calls `am_audio_rpi4_reset_counters` immediately after the load (`main.c:1326-1329`) and R0447's re-arm zeroes it again ~1 s in, so the load stop's gaps are erased before any line prints them |

That last row is a **Gate 4 finding, not a repair**: moving or splitting a
ratified instrument's arming is not this Gate's change to make (§6.5). It is
registered in §9 with an owner and a trigger. If Francesco wants the load
stop's hook interval measured against D7.6's bound, it needs its own change.

One more reading note, from the code: **a refused load prints no duration** —
the refusal line is `storage: load refused <code> fr=<n> dev=<n> lba=<n>`, with
no `stop=` field. A boot that refuses therefore gives no load-stop figure at
all, by design, and the refusal is what the capture shows instead.
