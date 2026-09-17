# R0463 — Run sheet: the two board boots (ADR-0059 D7 and D8)

**For Francesco. These two boots are yours alone**: nobody else may run them,
and no figure below may be inferred from the host. Written against the
**code** as it stands on main, not against the specification — every line
quoted here was read out of the source, because a run sheet written from the
specification is how R0454 lost a sitting.

**What is already true, so you are not checking it again:** the host half is
complete — 838 checks across three suites, `verify` green, and at R0462's
Gate 4 the guest wrote a file to a diskette and Debian's `unadf` read it back
independently. What no one has ever seen is **a real SD card on the Pi 4**.

---

## 0. Before the session, on the host

### 0.1 Build the Kickstart image

```
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0463-boot1
cmake --build build-rpi4-kickstart -j4
```

`build-rpi4-kickstart/` is git-ignored: the ROM's bytes live in the generated
header, the ELF and `kernel8.img`, and must never enter the tree.

For **boot 2** build a second image the same way with
`-DAMINDS_IMAGE_NAME=r0463-boot2`, so the two captures can never be confused.

### 0.2 Prepare the card

On the card's **FAT boot partition** (the same one that carries
`kernel8.img`), create:

```
/aminds/disks/Wb13_1.adf
```

Copy `~/Amiga_Floppy/Wb13_1.adf` there. Its host hash — the figure boot 1 must
reproduce:

```
921ccb7e662e0c281c3533a0a8e194eaa162abc8a4f35b79abb57249ad6dc4c5
```

### 0.3 For boot 2 only: the working copy that writes

Make a **scratch copy** of the diskette (never edit the original), and append
the write commands to its startup-sequence:

```
cp ~/Amiga_Floppy/Wb13_1.adf /tmp/wb13_write.adf
python3 releases/R0462_Drive_And_Medium/tests/host/adf_startup_edit.py \
        /tmp/wb13_write.adf --write
python3 releases/R0462_Drive_And_Medium/tests/host/adf_startup_edit.py \
        /tmp/wb13_write.adf --report
```

The script rewrites the file's content **in place**, keeping the same data
blocks, and appends:

```
MakeDir DF0:amindsdir
Echo >DF0:aminds.txt "AMINDS-R0462-WRITE-TEST-OK"
Echo "wrote DF0:aminds.txt"
```

Then put **that copy** on the card as `/aminds/disks/Wb13_1.adf` for boot 2.
*(This script, rather than the pinned tool, is a recorded deviation: `unadf`
can only read. The independence that matters — the read-back after the run —
stays `unadf`'s alone.)*

---

## 1. Boot 1 — the load (ADR-0059 D7 items 1–5, D8 boot 1)

Power on with the card in. **Capture the whole UART from the first byte**: the
registers-as-found must be read before the first controller write, so a
capture started late loses them permanently.

### What you should see, in this order

| # | line | what it tells you |
|---|---|---|
| 1 | `=== Aminds IMAGE: r0463-boot1 [...] ===` | **check this first.** If it says anything else, you are looking at the wrong image |
| 2 | `[R0463] sd: fw=<n> emmc2=<n>Hz measured=<n>Hz power0=<n>` | D7 items 3 and 4: firmware revision and the three mailbox read-backs |
| 3 | `[R0463] sd: asfound <8 register values>` | D7 item 1: EMMC2 as the firmware left it, **before** our first write |
| 4 | `[R0463] sd: signaling 1v8=<0\|1>` | D7 item 2. **`1` means the card is in 1.8 V signalling and is refused** — that is correct behaviour, not a failure of the run |
| 5 | `[R0463] sd: init ok base=<n>Hz mbox=<n> id=<n>Hz data=<n>Hz ver=<n> ocr=<n> rca=<n> us=<n>` | the card came up |
| 6 | `[R0463] storage: entry <name>` ×N, then the count | the directory listing |
| 7 | `[R0463] storage: loaded Wb13_1.adf bytes=901120 clusters=<n> sectors=<n> stop=<n>us sha256=<64 hex>` | **the line that matters** |
| 8 | `[R0463] sd: inserted df0 generation=<n>` | the diskette is in DF0 |

### The three things to check

1. **`sha256=` must equal `921ccb7e…ad6dc4c5`.** Different hash → the bytes
   that reached the medium are not the file on the card.
2. **`stop=<n>us` must be ≤ 5,000,000** (the ≤ 5 s bound, identification
   included).
3. **`bytes=901120`**, and `clusters`/`sectors` plausible for the image.

### If the load is refused

You get `[R0463] storage: load refused <code> fr=<n> dev=<n> lba=<n>` and
**no `stop=` field at all** — by design. Send me that line: the code names
which guard or step refused, and `fr=` is FatFs's own result.

### Also worth capturing

The 5 s status lines carry `max_drain_gap_us=<n>`, the longest interval
between wait-hook calls. **Known limitation, already registered:** for the
**load** stop this figure is unreadable, because the counters are zeroed
right after the load. It is readable for the write-back stop at boot 2.

**Do not read it as a check anywhere in boot 1.** It is a cumulative maximum of
the audio drain gap and rises over the run on its own (206 µs at t = 10 s,
404 µs from t = 15 s, on the 2026-09-16 boots, with `fifo_empty_drains=0` and
`underruns=0` — healthy). See boot 2's check 4 for the one line where it means
something.

---

## 2. Boot 2 — the write-back (D8 boot 2)

Card prepared as in §0.3, image `r0463-boot2`. Let it run **past t = 65 s**:
the write-back never runs before that status, and it only runs when the guest
has been quiet at **two consecutive** statuses.

> **KEEP CAPTURING UNTIL THE `storage: written` LINE ACTUALLY APPEARS.** Past
> t = 65 s is necessary and **not sufficient**, and this sheet's earlier wording
> said only the former — which is how the 2026-09-16 session lost the line that
> proves boot 2. Two further conditions must hold, both in the code
> (`am_storage_rpi4.c:507-522`):
>
> - the guest must have **actually written** to the diskette, so the write
>   counter moves off its load-time mark; and
> - the medium must be **quiet at two consecutive statuses**.
>
> **Therefore boot 2 is a ONE-SHOT per prepared diskette.** Re-running it on a
> working copy the model has already written back produces **no write-back at
> all**, correctly — the guest finds `amindsdir` already there and writes
> nothing new. If you need to repeat boot 2, **start from a freshly prepared
> working copy** (§0.3 again), not from the image left on the card.

### What you should see

1. Workbench boots and the startup-sequence runs, printing `wrote DF0:aminds.txt`.
2. From the t = 65 s status onward:

```
[R0463] storage: written stop=<n>us bytes=901120 fsync=<n> sha256=<64 hex> generation=<n>
```

### The checks

1. **`fsync=0`** — anything else is FatFs reporting a failure.
2. **`stop=<n>us` ≤ 5,000,000.**
3. **`generation=` non-zero** — the guest's write reached the medium.
4. **`max_drain_gap_us` — NOT A CHECK on this image. Record it, do not judge it.**

> **Corrected twice, 2026-09-16, and both errors were the session's.**
>
> The sheet first gave check 4 as "≤ 144 µs on the status lines around the
> write-back". Then it said the field is zeroed at the stop. **Both are wrong.**
>
> - It is a **cumulative maximum** (`am_audio_rpi4.c:479-481` and `:513-516`,
>   both sites taking `max_drain_gap` up and never down) and it is **never reset
>   at the write-back**. *(Corrected a third time, 2026-09-17, and again the
>   session's own: this line read "`am_audio_rpi4_reset_counters` is called only
>   in `ks_on_start` (`main.c:1329`)". **`main.c:1329` is a `return` on the
>   no-diskette branch and carries nothing**, and the exclusivity was false:
>   there are **four** call sites — `main.c:1350` in `ks_on_start`, and `:2168`
>   (R0447 LISTEN), `:2246` (R0459 MUSIC) and `:2538` (the R-PO paced stage) in
>   `kernel_main`. The claim survives on better ground: in the **Kickstart**
>   image the guest run resets only at `ks_on_start`, because the other three
>   belong to stages this image does not run.)* The stop's resume is
>   `gov_prime()` alone, which resets nothing. The write-back's own interval is
>   therefore read as the **jump between the status before and the status
>   after** (on the 2026-09-16 boot: 420 → 14,125 µs).
> - **And the 144 µs bound does not apply to this image at all.** The
>   specification states it *"with the polled fallback live"* (§D7.6), and
>   ADR-0059 `:197-200` says that on the **DMA path** the bound *"does not bind
>   N"*. Every board capture so far reads `path=dma … fallback=none`.
>
> So: write the value down for the record, and judge it only if a capture ever
> reads `path=polled`.

### Then, the part only you can do

- **Power-cycle the board.**
- **Read the card on your own computer** and take the SHA-256 of
  `/aminds/disks/Wb13_1.adf`. **It must equal the `sha256=` printed above.**
  That is the proof that what the model wrote is what the card holds.
- **A third boot** (image `r0463-boot1` is fine) loads the image again; the
  startup-sequence prints the file's content, so you can read
  `AMINDS-R0462-WRITE-TEST-OK` on screen with no input device.

---

## 3. What I need back

The two captures, whole, and your own hash of the card's file.

> **Session of 2026-09-16 — what actually came back, and what is still owed.**
> Boot 1 discharged all three checks. Boot 2's write **is proven** — the card's
> bytes are byte-identical to the host's reproduction of the same guest write,
> and `unadf` reads `aminds.txt` = `AMINDS-R0462-WRITE-TEST-OK` out of them —
> but the `storage: written` line itself was never captured, so **`fsync=`,
> `stop=`, `generation=` and the write-back's `max_drain_gap_us` are unread**.
> Full account: `docs/gate4_board/board_session.md`. If those four figures are
> wanted, boot 2 must be repeated **from a freshly prepared working copy**, with
> the capture held open until the line appears.

**Expect one thing to look wrong and be known:** the guest-drawn screen
shears — that is **R0465**, opened for it, and it does not affect anything in
this sheet. The disk lines and the hashes are unaffected by it.
