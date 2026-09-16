# R0463 Gate 4 — the board half, 2026-09-16

**Run by Francesco on the physical Raspberry Pi 4.** Nothing here was performed,
attempted or simulated by the session: the board steps are his alone (Manifest,
and this project's one named exception). What the session did is verify the
figures he captured, and reproduce on the host the one line the capture missed.

---

## Verdict

- **Boot 1 (the load) — DISCHARGED in full**, all three checks read off the
  capture and re-verified mechanically.
- **Boot 2 (the write-back) — the WRITE IS PROVEN, its PRINTED FIGURES ARE NOT.**
  The board wrote the guest's diskette back to a real SD card and the result is a
  valid Amiga disk that an independent tool reads. But **the `storage: written`
  line was never captured**, so `fsync=`, `stop=`, `generation=` and the
  write-back's `max_drain_gap_us` are **unread**. This is stated as a gap, not
  rounded up to a pass.

---

## Boot 1 — the load (ADR-0059 D7 items 1–5, D8 boot 1)

Capture: `uart_boot1_load.txt`. Image banner `r0463-boot1`, so the capture cannot
be misattributed (R0460's rule).

| check | required | read | verdict |
|---|---|---|---|
| `sha256=` | `921ccb7e…ad6dc4c5` | `921ccb7e662e0c281c3533a0a8e194eaa162abc8a4f35b79abb57249ad6dc4c5` | **PASS** — the session re-computed the host hash of `~/Amiga_Floppy/Wb13_1.adf` (read in place, never copied) and compared mechanically |
| `stop=` | ≤ 5,000,000 µs | **811,242 µs** (0.81 s) | **PASS**, 6.2× inside the bound |
| `bytes=` | 901,120 | 901,120, `clusters=1760 sectors=1760` | **PASS** — 901,120 ÷ 512 = 1,760, consistent |

Also read, and all as the specification asks (§5.1, §6, ADR-0059 D7.1–D7.4):

- the mailbox read-backs printed before any card access;
- the **as-found** EMMC2 dump, printed **before the first write to the
  controller** — the reason the run sheet insists on capturing from the first
  byte;
- `sd: signaling 1v8=0` — the card is not in 1.8 V signalling, so the refusal
  path was not taken;
- `sd: init ok … us=4595` — the card identified in 4.6 ms;
- the directory listing, then the load, then `sd: inserted df0 generation=0`.

**This is the first time the shipped code has read a real SD card.** Every prior
proof was against a fake block device on the host.

### Two observations, neither a defect

1. **`emmc2=0Hz` beside `measured=99997560Hz`.** `ks_put_query` (`main.c:1130`)
   prints the literal word `failed` when a mailbox query fails and the number
   when it succeeds. It printed `0`, so **the firmware answered, and answered
   zero**, for the declared EMMC2 clock rate, while the measured-rate query
   returned ~100 MHz. It changes nothing: the next line reads `mbox=0`, which is
   `base_clock_from_mailbox` — the base clock came from the controller's own
   Capabilities register (100 MHz), and the mailbox value was only the fallback
   (`am_sd_rpi4.c:594-600`). **Registered as an observed firmware quirk**, with
   its trigger below.
2. **`storage: entry ._Wb13_1.adf 4096`.** A macOS AppleDouble metadata file
   written beside the image when the card was prepared from a Mac. Harmless —
   the load is by exact name — and it incidentally exercises the listing.

---

## Boot 2 — the write-back (ADR-0059 D8 boot 2)

Two attempts, and together they tell the whole story.

### Attempt 1 — the run that wrote (`uart_boot2_attempt1_truncated.txt`)

Loaded the edited working copy, `sha256=f5f33e98…3eca6b`. Francesco stopped
capturing at **t = 15 s**; the write-back cannot run before the **t = 65 s**
status, so the run continued past the end of the capture and **its own proof line
was never recorded**.

### Attempt 2 — the run that correctly did *not* write (`uart_boot2_attempt2_noop.txt`)

Ran 165 seconds with no write-back, and loaded `sha256=cf24d764…63637` — a
*different* file from the one attempt 1 loaded. Francesco confirmed he built the
working copy **once**, from the original, with the run sheet's own steps.

Both facts have one explanation, and the code states it: `CONV-SD8`'s guard 3
(`g.cur.generation == g.mark`, `am_storage_rpi4.c:518`, with `g.mark` fixed at
load time at `:708`) refuses the stop unless the guest's write counter has
**moved**. The card already held the written disk, the guest produced no new
write, and the guard did exactly what it exists for. **165 seconds of no
write-back is the guard working.**

So the card changed from `f5f33e98…` to `cf24d764…` between the two attempts, and
the only thing that writes to that card is our write-back.

### The chain that proves it — every link verified by the session

An inference is not evidence, so the session reproduced it:

| link | result |
|---|---|
| Is `cf24d764…` a zeroed image? (the worst case) | **No.** 901,120 zero bytes hash `df62f37d…`. Excluded. |
| Could the edit script have produced it, applied twice? | **No.** The script is **idempotent** — once or twice, always `f5f33e98…`. Excluded. |
| Is the pristine original intact? | **Yes.** `Wb13_1_def.adf` on the card reads `921ccb7e…`, the right value. |
| **Reproduce the guest's write on the host**: same ROM, input `f5f33e98…`, 3,000 PAL frames, `ks_disk_run` built from the current tree | medium out = **`cf24d764…63637`** — **identical to the card, bit for bit** (`host_reproduction_3000.log`) |
| The reproduction's disk health | `bad_sectors=0`, `generation=8`, 8 write transfers, `quiet=1` |
| **Independent read-back**, `unadf` 0.7.11a-7+b2, hash **re-read immediately before use** (`e5e67cc9…41b3ff5d`) | lists `amindsdir/` and `aminds.txt` (27 bytes) — `unadf_board_readback.log` |
| Content of `aminds.txt`, extracted by that tool | **`AMINDS-R0462-WRITE-TEST-OK`** — exactly the expected string |

**What this establishes:** the bytes on Francesco's SD card are, byte for byte,
what the model produces when the guest writes; and those bytes form a valid Amiga
OFS volume that a program sharing no code with this project mounts, lists and
extracts correctly. That is the substance ADR-0059 D8 boot 2 asks for, obtained
without spending another sitting.

**What this does NOT establish**, stated plainly:

- `fsync=` — **unread**. The write-back's own FatFs result was never printed to a
  capture.
- `stop=` for the write-back — **unread**, so the ≤ 5 s bound is untested on the
  board for the write path (it is tested for the load: 0.81 s).
- `generation=` at the write-back — **unread** (the host reproduction shows 8).
- `max_drain_gap_us` after the write-back, D7.6's ≤ 144 µs reading — **unread**,
  and it was already registered as unreadable for the *load* stop.

### A warning that is not ours

`Warning <adfReadBootBlock : incorrect checksum>` appears on every `unadf` run.
The session checked it against the **untouched original** and against the working
copy **before any run**: it is present in both, and it is already in R0462's own
committed `unadf_readback.log`. It is a property of the Workbench 1.3 diskette,
not an effect of our write.

---

## Two defects in the run sheet, the session's own

Both cost Francesco a sitting, and both are repaired in
`docs/RUN_SHEET_board.md`:

1. **`max_drain_gap_us ≤ 144` was stated as a check to apply "on the status lines
   around the write-back".** It is a *cumulative maximum* (`am_audio_rpi4.c:479`,
   `:514`) — it had already reached 206 µs at t = 10 s with nothing wrong, and it
   is only meaningful on the status that follows the write-back, because
   `am_audio_rpi4_reset_counters` zeroes it there (`:590`). As written, the check
   would fail on every healthy run.
2. **The sheet never said to keep the capture open until the `written` line
   appears.** It said "let it run past t = 65 s", which is necessary and not
   sufficient — and it is exactly why the line that proves boot 2 was never
   recorded. The repaired sheet says to keep capturing until the line appears,
   and warns that on an already-written diskette it correctly never will.

---

## Register rows this session adds

| item | class | owner | trigger |
|---|---|---|---|
| **The write-back's four printed figures (`fsync`, `stop`, `generation`, `max_drain_gap_us`) are unread on the board.** The write itself is proven by the hash chain and the independent read-back above | **gap, disclosed** | Platform Input | a board sitting in which boot 2 runs on a *freshly prepared* working copy with the capture held open until `storage: written` appears |
| **Firmware quirk: the mailbox `get clock rate` for EMMC2 returns 0** while `get measured clock rate` returns ~100 MHz | observation | Platform Input | the Capabilities base clock also reading 0, which would make `mbox=1` and the base clock come from a query that answers zero |
| **CONV-SD8's guard 3 makes boot 2 a one-shot per prepared diskette**: re-running it on an already-written image produces no write-back, correctly | clarification of validated behaviour | Platform Input | a boot 2 that writes back twice on the same unchanged medium |
