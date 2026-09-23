# The next target session — the two benchmarks

**2026-09-21, evening (updated 2026-09-22 with R0484; 2026-09-23 with R0489 — the sitting of 2026-09-22 ran rows 1–4: benchmark 2 done, benchmark 1 read 98, the audio gaps at ratio=100 remain and are now instrumented).** Francesco set them: ***"il 100% fisso sulla demo e il
100% fisso dopo la scrittura su disco."*** Two releases answer them, both
verified on the host, **neither yet run on the board**. One image, one short
session.

| | release | what changed | the number that decides |
|---|---|---|---|
| **1** | **R0481** | Paula's countdown fast path — about a quarter of the machine's cost on a four-channel demo, removed with every bit of audio state proved identical | **`ratio=100` through the demo's frames 9250–10250**, where it read **87** |
| **2** | **R0482** | a disk commit is one block write by LBA; no line per commit; the periodic write-back retired | **DONE on the board 2026-09-22**: `ratio=100` through 16 commits, `wt_failures=0`. **One thing left:** the FIRST commit cost 333 ms — the line now prints `wt_first_stop_us`, `wt_last_stop_us`, `wt_long_stops` to separate one slow first write from every write slow |
| **3** | **R0483** | **the console no longer stops the machine to print**: a 378-byte status line was 32.8 ms of frozen machine every 5 s, draining 79 % of a 41 ms audio queue — **the gap you heard at `ratio=100`** | **no more five-second gap at `ratio=100`**, `tx_stalls=0`, and `lead_min5_us` on the D8 block no longer around −28,000 |
| **6** | **R0488** | **interlace presentation** — a laced picture is woven into the 512 rows, one row per field line, and presented once per field pair (ADR-0058 A2, ratified 2026-09-23, option (b)) | **the demo's opening pictures stand still** (they "danced"); the rest of the demo and the status line unchanged; heaviest-phase `ratio` re-read (98). **A second boot** of the R-PO stage image: capacity ≥ 115 and busy+output ≥ 1.15×, expected unchanged within ±1 |
| **5** | **R0489** | **the audio status window** — each 5 s status line now says what the fields INSIDE it did: `aw: fields= fill_min= rs_step=a..b lead_min_us= late=` | **where you hear a gap at `ratio=100`**: `late > 0` = fields ran late inside the window (the catch-up); an `rs_step` range wider than 65,508–65,561 = the rate controller; `fill_min` near 0 = the ring |
| **4** | **R0484** | **Denise's serializer step rewritten** — a third of Denise's time was the six-plane push loop; same state after every colour clock, proved by oracle, by 231 k forced cases and by a per-step hash of Denise over the demo and Workbench | **`ratio=100` at t=185–205s**: R0481 alone read **95** there; the host projects **~100, with no margin** — the number is the finding either way |

**ADR-0059 Amendment A3 (R0482) is PROPOSED and not ratified.** Running it does
not commit you to ratifying it. R0481 moves no ADR.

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
      -DAMINDS_IMAGE_NAME=r0490-bench \
      -DAMINDS_DISK_IMAGE=Wb13_1.adf
cmake --build build-rpi4-kickstart -j4
```

Copy `build-rpi4-kickstart/kernel8.img` to the card's FAT boot partition. The
card keeps both diskettes in `/aminds/disks/` as it has them now.

**The banner must read** `=== Aminds IMAGE: r0490-bench [... disk=Wb13_1.adf] ===`.

Bench, power, grounds: unchanged. Keyboard in the Pico. **Do not reflash the
RP2040.**

---

## 3. The session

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
