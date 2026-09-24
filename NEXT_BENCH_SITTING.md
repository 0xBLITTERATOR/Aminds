# The next target session — the demo's crackle (R0498)

**2026-09-24 (updated: R0496 READ on the board — the gaps are gone; R0497 added on Francesco's instruction to cut the boot time).** Francesco heard the demo's audio gaps at t = 75–95 s
and t = 150–185 s with every delivery counter clean (R-AUD1, Step 2 of the
2026-09-23 sitting). The host reproduced them (R0495) and traced them to
ADR-0036 D7: against a nasty-off blit the 68000 got one access per 8 colour
clocks, twice the count node012B states, so the demo's replayer could not set
its four channels up before its CIA timer fired. **ADR-0036 A2 ratified
2026-09-23; R0496 implements it.** On the host the two windows now show 0
holds (77 and 42 before). One image, one boot, one question.

| | release | what changed | the number that decides |
|---|---|---|---|
| **0** | **R0498** | the A500's audio output low-pass filter (node00ED/node00EE), five poles at 5 kHz, always in circuit — the reference machine is an early A500, so there is no bypass bit | **gli scoppiettii: spariti o no.** Sull'host la demo passa da 11.272 salti >4.000 a **0**. Tutto il resto invariato (immagini ferme, `ratio`, blocco `aw:`) |
| **0b** | **R0497** | the bench image boots from the banner straight to Kickstart — no timed guest, no bands, no tone, no scale, no Valkyries (built out; `stages=off` in the banner) | **the boot reaches Workbench with nothing between the banner and the `[R0449 KS]` lines, and `fifo_empty_drains=0` stays** (the wait hooks are installed on the short path) — the ≈ 55 s per boot are gone |
| **1** | **R0496** | the blitter's nasty-off yield counts colour clocks and releases the next open slot at either parity (ADR-0036 A2) | **the demo's music at t = 75–95 s and t = 150–185 s: gaps or none.** Everything else — the pictures standing still (R0488), `ratio`, the `aw:` block — expected unchanged |
| **2** | **R-PO stage (`r0498-stage`)** | the audio output filter is unconditional per-tap work on the machine path — five poles on every 64th colour clock, sink attached or not | **OWED by ADR-0045 A1.5**: the ladder read once against **busy+output ≥ 1,15×** (ADR-0052). Build it with the same command minus `-DAMINDS_KICKSTART_ROM`/`-DAMINDS_DISK_IMAGE` and `-DAMINDS_IMAGE_NAME=r0498-stage`, boot once, paste the `[R-PO+pacing]` line |

The previous sheet's rows (R0481–R0484, R0488, R0489) were all read on
2026-09-23 and are recorded in `PLATFORM_INPUT_MILESTONE_STATE.md`; the
outcome table at the end keeps them.

**Still PROPOSED and not ratified: ADR-0059 A3 (R0482), ADR-0052 A2.**
Running this image commits you to neither.

---

## 1. WORK ON COPIES

Unchanged and still the one warning that matters: write-through writes to the
card whenever the guest writes. **R0482 also changes HOW** — straight to the
sectors' LBAs, no longer through the filesystem layer — so a defect here damages
an image rather than merely failing. Copies on the card; originals elsewhere.

---

## 2. Build and copy

```sh
cd /home/francesco/projects/Aminds
git pull
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0498-bench \
      -DAMINDS_DISK_IMAGE=Wb13_1.adf
cmake --build build-rpi4-kickstart -j4
```

Copy `build-rpi4-kickstart/kernel8.img` to the card's FAT boot partition. The
card keeps both diskettes in `/aminds/disks/` as it has them now.

**The banner must read** `=== Aminds IMAGE: r0498-bench [... stages=off disk=Wb13_1.adf] ===` — and then NOTHING until the Kickstart lines: the bring-up stages (timed guest, bands, tone, scale, music) are built out since R0497 (your instruction of 2026-09-24). `-DAMINDS_BRINGUP_STAGES=ON` brings them back when a sitting needs them.

Bench, power, grounds: unchanged. Keyboard in the Pico. **Do not reflash the
RP2040.**

---

## 3. The session

### The one step that decides — the demo, listened to on `r0498-bench`

**Boot `r0498-bench`** (not `r0496-bench` — that image was 2026-09-23's and
its question is already answered: the gaps are gone and you confirmed it).
Boot to Workbench, swap in the demo diskette as on 2026-09-23, start the
demo, and **listen**. Two readings, in this order:

1. **The crackle — the question R0498 exists for.** Listen through the whole
   demo, not one window: the residual *scoppiettii* were everywhere, not at a
   particular moment. On the host the same run falls from **11,272** steps
   greater than 4,000 to **0**. Your ear decides: gone, reduced, or unchanged.
2. **The gaps stay gone** — t = 75–95 s and t = 150–185 s, the R0496 control.
   If they came back, R0498 did something R0496 did not intend and that is
   the finding, not the crackle.

Paste the UART log if convenient (the `aw:` block and `ratio` are the control
that nothing else moved). Then the second boot, Step 2 of the table above:
**`r0498-stage`**, one boot, paste the `[R-PO+pacing]` line — that one is
**owed by ADR-0045 A1.5** and the freeze of R0498 waits on it.

Steps 1–3 below are the 2026-09-23 sitting's, kept for reference and already
read.

### And one thing that is not a boot at all — 30 seconds at the keyboard

**Copy the Capricorn One demo ADF from the SD card back onto this machine**,
anywhere under `~/Amiga_Floppy/`. It is not here any more, and without it I
cannot run the host profile that discharges **R0499-OQ1** — the three
`ratio` points the demo's heavy phase lost between `r0484-bench` (98) and
`r0496-bench` (95), which nobody has attributed and on which a frozen
release's "2 % remaining margin" rests. With the file present the whole test
runs on the host, unattended, and costs you no sitting at all.


### Step 1 — the write benchmark (R0482)

Boot to Workbench, open a Shell, and write a few times:

```
makedir df0:bench1
makedir df0:bench2
echo >df0:bench.txt "test"
```

| # | look for | meaning |
|---|---|---|
| **W1** | **NO `[R0480] write-through` line and NO `storage: written` line** | correct — they are gone on purpose; a line per commit was a third of the cost |
| **W2** | on the next status line, **`wt_commits` and `wt_sectors` above 0** | the guest's writes reached the card |
| **W3** | **`wt_failures=0`** | **if this is not 0, stop and tell me** — it means guest data is in RAM and not on the card |
| **W4** | **`wt_max_stop_us`** | **the benchmark's own number.** Projected ~3,300; it was 35,000. Anything under ~19,967 (one field) is absorbed |
| **W5** | **`ratio=100`** on the status lines during and after the writes | **this is benchmark 2** |
| **W6** | power off at once, power on, `dir df0:` — the three entries are there | persistence must not have been traded for speed |

### Step 2 — the demo benchmark (R0481)

**Ctrl + Left-Amiga + Left-Alt** to change to the demo, then
**Ctrl + Left-Amiga + Right-Amiga** to boot it. Let it run **at least 210
seconds** — the heavy phase is at `t=185–205s`.

| # | look for | meaning |
|---|---|---|
| **D1** | the swap prints `[R0479] inserted:` with **no `refused not-due`** | the swap now uses the write-through path |
| **D2** | **`ratio=100` at `t=185s` … `t=205s`** (frames 9250–10250) | **this is benchmark 1.** It read 87 before R0481 and **95 with R0481**; with R0484 the host projects **~100** — write down every value, 95–100 is a real reading and not a failure of the instrument |
| **D3** | `ratio=100` at `t=315s` onward (the raster-wait phase) | it read 96–97; projected ~1.16× |
| **D4** | **no `ratio` above 100 anywhere** | the sprint to 114 was the machine repaying a deficit; with no deficit there is nothing to repay |
| **D5** | does it LOOK and SOUND smooth? | yours alone to judge |
| **D6** | **at `ratio=100` stretches (t=225s onward): is the five-second gap GONE?** | **this is R0483.** If a gap remains and lands every 5 s, note `tx_stalls` on the line; if it does not land on the 5-second clock, it is R-TX3 (pacing), not the console |
| **D7** | on the D8 block at `t=60s`: `lead_min5_us` | **DONE 2026-09-22: −331 µs** |
| **D9** | **the opening pictures of the demo (the first ~60 s), which danced on 2026-09-22: do they stand still?** (R0488) | **this is R-VID1.** Still = A2 works on the board. If they still move, say whether by one line at 50 Hz (as before) or differently. Also: does anything else in the demo look different from the last sitting? |
| **D8** | **every status line's `aw:` block** (R0489). When you hear a gap or a crackle, note the `t=` of the next line and its `aw:` values | **this is R-AUD1.** `late > 0` in a window whose `ratio` says 100 = fields ran late inside it (the governor's catch-up, ADR-0052 A2); `rs_step` wider than 65,508–65,561 with `late = 0` = the rate controller's step; `fill_min` near 0 = the ring itself ran dry. Also note a window where you heard NOTHING wrong, as the control |

**If D2 still reads below 100**, the number it reads is the finding: the
projection rests on a host proxy (factor ~5.2, range 5.0–5.4). After R0484
Denise is 28 % of the host's time and its remaining cost is spread thin over
the per-period tail (`releases/R0484_Denise_Serializer_Step/docs/gate0_profile.md`
§4) — the next step would be structural, not arithmetic, and it is not started.

---

### Step 3 — the second boot: the R-PO stage image (R0488's Gate 4, D4's bars)

R0488 changed the shipped display sink, and the R-PO stage draws through it
for its capacity and busy+output readings, so ADR-0058 D4's two bars are
re-owed in form. Build the stage image from the same tree and boot it once:

```sh
cmake -B build-rpi4 -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_IMAGE_NAME=r0490-stage
cmake --build build-rpi4 -j4
```

Copy `build-rpi4/kernel8.img` to the card in place of the Kickstart image,
boot, let the stage run to its end (a few minutes), and paste the UART log.

| # | look for | meaning |
|---|---|---|
| **S1** | the line `[R-PO+pacing] busy+output=… +pacing(capacity)=… paced(throttle ON)=…` | **capacity ≥ 115 and busy+output ≥ 1.15×** — expected **unchanged within ±1** from the last stage reading; a drop is R0488's to attribute before it freezes |
| **S2** | `flip_resp` / `flip_yoff` on the stage's lines | unchanged (the stage's guests never set LACE, so the woven path is never taken there) |

Then put the Kickstart image back on the card.

## 4. Outcome record

| case | outcome | notes |
|---|---|---|
| W1 no per-commit lines | DONE 2026-09-23 | none in the capture |
| W2 `wt_commits` / `wt_sectors` > 0 | DONE | 14 / 15 |
| **W3 `wt_failures=0`** | DONE | 0 |
| **W4 `wt_max_stop_us` =** | 181,042 | first commit; `wt_long_stops=4` (181 ms … 50.7 ms), later commits 2.7 ms |
| **W5 `ratio=100` through the writes** | 96 / 93 during, 100 after | the long commits (t=125–130 s) |
| W6 the entries survive power-off | | |
| D1 swap without `refused` | DONE 2026-09-23 | `[R0479] inserted:` with no `refused` |
| **D2 `ratio` at t=185–205s =** | not received | the log truncated at the demo's t=140 s; t=5–140 s all 100 |
| D3 `ratio` at t=315s+ = | | |
| D4 no `ratio` above 100 | t=5–140 s: none | |
| D5 smooth to eye and ear | eye YES, ear NO | gaps at t=75–95 s and t=150–185 s (Francesco) |
| **D8 `aw:` reading** | two readings 2026-09-23 | Workbench: idle gaps = late fields (−0.3 … −2 ms) in drive-seek and keyboard windows; write gaps = the stop itself. **The demo at t=75–95 s: every counter clean while the gaps are audible — the samples themselves, a model question** |
| **D9 pictures still (R0488)** | DONE 2026-09-23 | "il video non balla più" |
| **S1 stage image** | DONE 2026-09-23 | busy+output=135, capacity=132, paced=100; none 146 (was 135) |

**Capture the whole UART session to a file.**

---

## 5. Known and NOT faults

- `uart_rx_overruns=2`, flat — **R-RS6**, only when a device is attached at boot.
- Workbench's *"key 880 checksum error"* on the swap — correct: the demo
  diskette has no AmigaDOS root block.
- A `D8 CONTAMINATED:` line if you change disks in the first minute.
