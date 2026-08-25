# Bare-Metal Target Validation Report — R0375

# ✔ PASSED — 25/08/2026 — **diff IDENTICAL**

**Performed by Francesco, on physical Raspberry Pi 4 hardware, alone.**
The capture and the diff in §7 are his.

**All twenty colour-clock readings and all twenty intervals are
byte-identical to the host golden.** The model's clock is
host-independent by construction; that is now demonstrated on hardware
rather than argued from the design.

Measured on the board: **5.095 s of wall clock for 38.000 s of Amiga
time — 7.45× real Amiga speed**, generic timer at 54 MHz, built `-O2`
freestanding AArch64 with the MMU and both caches enabled.

Every command and every expected line below was written **before** the
run. A step that cannot be executed as written is a defect in this
release, not in the person running it.

---

## 0. What this proves

That **R0362's frozen 68000 guest binary — the same 547 bytes, byte for
byte — produces the same output on the Pi 4 as on the development
host**, including the machine's own clock readings.

Same binary, same machine, different platform. **Any divergence is a
porting defect, because nothing else changed.**

---

## 1. Build and check

```sh
cmake -B build-rpi4 -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
cmake --build build-rpi4
cmake --build build-rpi4 --target verify
```

**All sixteen lines must read `[PASS]`** — R0374's fourteen plus two new
ones:

```
  [PASS] guest_image.h carries the frozen binary's hash (b9137c749f846e73a03ef6f0b3f6f4a2d95e941c4fd8876722dcf8edf03b8ea5)
  [PASS] the frozen binary still matches its recorded hash
```

Those two are what make "the same binary" a fact rather than a claim.

The `LOAD segment with RWX permissions` linker warning is expected and
is not a failure — see R0374 §8.

---

## 2. SD card and terminal

Exactly as R0374 §2 and §3: copy `build-rpi4/kernel8.img` and
`src/hal/rpi4/config.txt` to the FAT32 **boot** partition, unmount
cleanly, connect the adapter at **115200 8N1**.

**Capture the session to a file. This time it is not optional** — the
success criterion is a `diff`, and twenty lines checked by eye is an
invitation to miss a digit:

```sh
picocom --baud 115200 --logfile r0375-session.log /dev/ttyUSB0
```

(or `minicom -D /dev/ttyUSB0 -b 115200 -C r0375-session.log`, or
`screen -L -Logfile r0375-session.log /dev/ttyUSB0 115200`, or
`tio --log --log-file r0375-session.log --baudrate 115200 /dev/ttyUSB0`.)

---

## 3. How long it should take, and how to tell hung from slow

**Without this, a slow run and a dead machine look identical at the
terminal.**

R0374's block appears first and is immediate. Then:

- **The first guest line is the proof of life.** It arrives at
  `cck 625` — essentially instantly. **If no guest line appears within
  30 seconds, something is wrong.**
- The remaining nineteen arrive about two seconds of *Amiga* time apart.
  How long that is in wall clock is exactly what this release measures.

**A deliberately generous bound: expect all twenty lines within 60
seconds.** Derived from the host figure — 0.770 s at `-O3` on an M1
Pro — scaled conservatively: even if a Cortex-A72 at 1.5 GHz were
**20× slower per core**, the run would finish in about 15 s. The bound
is generous on purpose, and it is stated as generous rather than
presented as a prediction.

**The interval between lines is the pace.** Once two lines have
appeared, you can see whether it is progressing.

---

## 4. Expected output

R0374's block first, unchanged and still valid — markers 1 to 8,
`SSP=00071234 PC=00FC5678`, `cck=20`, `*** R0374 PASS ***`. Then:

```
=== Aminds R0375 - R0362's timed guest, on this board ===
Same binary, same machine, different platform: any divergence
below is a porting defect, because nothing else changed.

R0362: two seconds of Amiga time is 7093790 colour clocks (tolerance +/- 709)
The first line proves life; the rest arrive about two seconds
of Amiga time apart. If nothing appears for minutes, it is hung.

  line  1 at cck        625 (first line: no interval yet)
  line  2 at cck    7094413  interval 7093788 cck  (-2 from two seconds)
  line  3 at cck   14188202  interval 7093789 cck  (-1 from two seconds)
  line  4 at cck   21281988  interval 7093786 cck  (-4 from two seconds)
  line  5 at cck   28375770  interval 7093782 cck  (-8 from two seconds)
  line  6 at cck   35469556  interval 7093786 cck  (-4 from two seconds)
  line  7 at cck   42563342  interval 7093786 cck  (-4 from two seconds)
  line  8 at cck   49657128  interval 7093786 cck  (-4 from two seconds)
  line  9 at cck   56750914  interval 7093786 cck  (-4 from two seconds)
  line 10 at cck   63844699  interval 7093785 cck  (-5 from two seconds)
  line 11 at cck   70938485  interval 7093786 cck  (-4 from two seconds)
  line 12 at cck   78032271  interval 7093786 cck  (-4 from two seconds)
  line 13 at cck   85126057  interval 7093786 cck  (-4 from two seconds)
  line 14 at cck   92219843  interval 7093786 cck  (-4 from two seconds)
  line 15 at cck   99313627  interval 7093784 cck  (-6 from two seconds)
  line 16 at cck  106407414  interval 7093787 cck  (-3 from two seconds)
  line 17 at cck  113501198  interval 7093784 cck  (-6 from two seconds)
  line 18 at cck  120594988  interval 7093790 cck  (+0 from two seconds)
  line 19 at cck  127688776  interval 7093788 cck  (-2 from two seconds)
  line 20 at cck  134782562  interval 7093786 cck  (-4 from two seconds)

20 lines, 26916013 steps, 134782605 colour clocks = 38.000 s of Amiga time
host wall clock <VARIES> s (generic timer at <VARIES> Hz) -> this machine runs at <VARIES>x real Amiga speed on a Raspberry Pi 4,
built -O2, freestanding AArch64, MMU and both caches enabled.
=== RESULT: ALL CHECKS PASSED ===

*** R0375 PASS ***
```

**Every number above is EQUAL, not approximately equal.** The model's
clock is host-independent by construction: the same instructions retire
in the same order and are charged the same colour clocks whatever CPU is
interpreting them. Anything else is a defect.

**Only the `host wall clock` line legitimately differs.** It is a
property of the Pi 4 and is what this release measures.

---

## 5. The actual check — run the diff

Do not compare by eye.

```sh
sed -n '/^  line  1 /,/of Amiga time$/p' r0375-session.log \
  | sed 's/\r$//' > r0375-observed.txt

diff tests/execution/frozen/rulez68k.golden r0375-observed.txt && echo "IDENTICAL"
```

**The success criterion is one line you can read without interpreting
it: the diff is empty, or it is not.**

The `sed 's/\r$//'` strips the carriage returns the UART driver emits
before each newline; without it every line differs and the diff is
useless.

---

## 6. Diagnosis

| What you see | What it means | First action |
|---|---|---|
| R0374's block, then nothing | The guest never started, or `am_machine_init` failed after the shutdown. | Report the last line. |
| `[FAIL] guest load failed` | The embedded image could not be written into chip RAM. | Report it; the hash checks passed at build time, so this is a memory-map problem, not a wrong binary. |
| First line appears, then a long pause | Progressing, just slower than expected. | Wait for the bound in §3. Time between two lines and report it. |
| No guest line within 30 s | Hung. | Power-cycle, re-run once, report. |
| `[FAIL] interval ... out of tolerance` | The machine's own clock diverged. **This would be a real finding.** | Send the capture. Do not interpret. |
| `[FAIL] line text differs` | The guest produced different characters. | Send the capture. |
| diff non-empty | Any divergence at all. | **Send the capture and the diff.** Which field differs is the whole diagnosis. |
| diff empty and `*** R0375 PASS ***` | Done. | §7. |

---

## 7. Result

- [PASS] Sixteen `[PASS]` lines at build time
- [PASS] `*** R0375 PASS ***` printed
- [PASS] **`diff` against the golden is empty**
- [PASS] Wall clock recorded: `5.095s`
- [PASS] Ratio recorded: `7,45 x real Amiga speed`
- [PASS] Generic timer frequency recorded: `54000000 Hz`
- [PASS] Session capture saved as `r0375-session.log`

**Observed output (paste the capture here):**
=== Aminds R0375 - R0362's timed guest, on this board ===
Same binary, same machine, different platform: any divergence
below is a porting defect, because nothing else changed.

R0362: two seconds of Amiga time is 7093790 colour clocks (tolerance +/- 709)
The first line proves life; the rest arrive about two seconds
of Amiga time apart. If nothing appears for minutes, it is hung.

  line  1 at cck        625 (first line: no interval yet)
  line  2 at cck    7094413  interval 7093788 cck  (-2 from two seconds)
  line  3 at cck   14188202  interval 7093789 cck  (-1 from two seconds)
  line  4 at cck   21281988  interval 7093786 cck  (-4 from two seconds)
  line  5 at cck   28375770  interval 7093782 cck  (-8 from two seconds)
  line  6 at cck   35469556  interval 7093786 cck  (-4 from two seconds)
  line  7 at cck   42563342  interval 7093786 cck  (-4 from two seconds)
  line  8 at cck   49657128  interval 7093786 cck  (-4 from two seconds)
  line  9 at cck   56750914  interval 7093786 cck  (-4 from two seconds)
  line 10 at cck   63844699  interval 7093785 cck  (-5 from two seconds)
  line 11 at cck   70938485  interval 7093786 cck  (-4 from two seconds)
  line 12 at cck   78032271  interval 7093786 cck  (-4 from two seconds)
  line 13 at cck   85126057  interval 7093786 cck  (-4 from two seconds)
  line 14 at cck   92219843  interval 7093786 cck  (-4 from two seconds)
  line 15 at cck   99313627  interval 7093784 cck  (-6 from two seconds)
  line 16 at cck  106407414  interval 7093787 cck  (-3 from two seconds)
  line 17 at cck  113501198  interval 7093784 cck  (-6 from two seconds)
  line 18 at cck  120594988  interval 7093790 cck  (+0 from two seconds)
  line 19 at cck  127688776  interval 7093788 cck  (-2 from two seconds)
  line 20 at cck  134782562  interval 7093786 cck  (-4 from two seconds)

20 lines, 26916013 steps, 134782605 colour clocks = 38.000 s of Amiga time
host wall clock 5.095 s (generic timer at 54000000 Hz) -> this machine runs at 7.45x real Amiga speed on a Raspberry Pi 4,
built -O2, freestanding AArch64, MMU and both caches enabled.
=== RESULT: ALL CHECKS PASSED ===

*** R0375 PASS ***

[BOOT] done. Halting.
```
```

**The diff output (paste it even if empty):**

francesco@MacBook-Pro-di-Francesco relase % diff rulez68k.golden r0375-observerd.txt && echo "IDENTICAL"
IDENTICAL

**Anything unexpected, however small:**

```
```

**Validated by:** Francesco  **Date:** 25/08/2026
