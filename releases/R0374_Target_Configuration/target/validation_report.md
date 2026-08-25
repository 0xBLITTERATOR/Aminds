# Bare-Metal Target Validation Report — R0374

# ✔ PASSED — 25/08/2026

**Performed by Francesco, on physical Raspberry Pi 4 hardware, alone.**
The capture in §6 is his, recorded at the terminal. Nothing in this
release simulated, predicted or stood in for it.

**This is the second Bare-Metal Target Validation in the project's
history.** The first was R0123's UART echo loop on 2026-08-18; the 250
releases between them all carry `target/NOT_APPLICABLE.md`. It is the
first time `aminds_machine` has executed on the reference platform at
all.
Nothing in this release simulates, predicts or stands in for this step.

Everything below — every command, and every line of expected output —
was written **before** the run. If a step cannot be executed as written,
that is a defect in this release, not in the person running it: record
it and hand it back.

---

## 0. What this release is proving

That `aminds_machine` — 55,096 lines, a timed bus, a historical memory
map — **compiles, links, boots and runs on the reference platform**, in
the final execution environment, with the MMU and both caches enabled.

It has never done any of that. R0123 validated a UART echo loop on
2026-08-18 and the **250 releases since carry `target/NOT_APPLICABLE.md`**.

---

## 1. Build `kernel8.img`

From the repository root:

```sh
cmake -B build-rpi4 -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
cmake --build build-rpi4
cmake --build build-rpi4 --target verify
```

The third command is the static safety net. **Every line must read
`[PASS]`.** Expected, verbatim:

```
  [PASS] ELF entry point is 0x80000 (Pi 4 kernel8.img load address)
  [PASS] no floating-point/SIMD instructions in disassembly
  [PASS] kernel8.img is 386219 bytes (sane range for this Release's own minimal scope)
  __bss_start=0x00000000000de4b0  __bss_end=0x00000000002412c8  size=1453592 bytes
  [PASS] .bss is 1453592 bytes - the machine instance and the dispatch index are linked
  [PASS] both __bss_start and __bss_end are 8-byte aligned - bss_clear_loop can neither overrun nor under-clear
  _stack_top=0x00000000002452d0
  [PASS] _stack_top is above __bss_end and inside RAM
  [PASS] the linked image has no undefined symbols at all
  [PASS] memset resolves to a local definition in src/hal/rpi4
  [PASS] memcpy resolves to a local definition in src/hal/rpi4
  [PASS] snprintf resolves to a local definition in src/hal/rpi4
  [PASS] memset does not call itself
  [PASS] memcpy does not call itself
```

**One linker warning is expected and is not a failure:**

```
ld: warning: aminds_rpi4_boot.elf has a LOAD segment with RWX permissions
```

`link.ld` places `.text`, `.rodata` and `.data` in one flat segment,
which is what a bare-metal image with no loader wants. Separating them
would need a linker-script change that the port does not require, so it
is **recorded and not done** (campaign brief §8).

---

## 2. Prepare the SD card

Exactly as R0123. Onto the **FAT32 boot partition**, alongside the
Raspberry Pi firmware files (`start4.elf`, `fixup4.dat`, `bootcode.bin`
if present):

```sh
cp build-rpi4/kernel8.img   /media/<boot-partition>/
cp src/hal/rpi4/config.txt  /media/<boot-partition>/
sync
```

`config.txt` is unchanged from R0123 — same `arm_64bit=1`,
`enable_uart=1`, `init_uart_clock=48000000`. The firmware needs to know
nothing new.

**Unmount cleanly before removing the card.** `sync` alone is not
enough on some desktops.

---

## 3. Connect the UART adapter

Unchanged from R0123. USB-serial adapter at **115200 8N1, no flow
control**:

| Pi 4 pin | signal | adapter |
|---|---|---|
| 6 (or any GND) | GND | GND |
| 8 (GPIO14) | Pi TXD0 | adapter **RX** |
| 10 (GPIO15) | Pi RXD0 | adapter **TX** |

**Do not connect the adapter's 5 V or 3.3 V line.** Power the Pi from
its own supply.

**Open the terminal and CAPTURE IT TO A FILE.** R0375 will need the
capture, and having it for R0374 costs nothing and makes anything
unexpected reportable rather than remembered:

```sh
picocom --baud 115200 --logfile r0374-session.log /dev/ttyUSB0
```

or, equivalently:

```sh
minicom -D /dev/ttyUSB0 -b 115200 -C r0374-session.log
screen -L -Logfile r0374-session.log /dev/ttyUSB0 115200
tio --log --log-file r0374-session.log --baudrate 115200 /dev/ttyUSB0
```

Use whichever matches your setup; the `--logfile` part is the part that
matters.

---

## 4. Power on and observe

Insert the card, power the Pi, watch the terminal.

### The expected output, in full

```
=== Aminds R0374 - Target Configuration ===
[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1
[BOOT] 3 building translation tables, enabling MMU + D-cache + I-cache
[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping
[BOOT] 5 C environment live, machine model linked
[BOOT] 6 am_machine_init -> AM_OK
[BOOT] 7 am_memory_load_rom -> AM_OK
[BOOT] 8 am_machine_reset -> AM_OK

--- CPU state after reset ---
D0=00000000 D1=00000000 D2=00000000 D3=00000000 D4=00000000 D5=00000000 D6=00000000 D7=00000000
A0=00000000 A1=00000000 A2=00000000 A3=00000000 A4=00000000 A5=00000000 A6=00000000
USP=00000000 SSP=00071234 PC=00FC5678 SR=2700

--- Timing after reset ---
cck=20  hpos=20  vpos=0  frame=0

--- Expected ---
SSP=00071234  PC=00FC5678  cck=20  hpos=20  vpos=0  frame=0

*** R0374 PASS: the reset ran through the bus, the overlay
    and the ROM window, on the target, with MMU and caches on.

[BOOT] done. Halting.
```

### Why those numbers, stated before the run

- **`EL=2`** is the expected firmware entry level, but it is a *fact to
  establish, not to assume*. If it reads `EL=1`, that is a legitimate
  observation and not a failure — `boot.S` handles both, and the
  "running at EL1" half is what matters. **Record whichever it prints.**
- **`SSP=00071234`, `PC=00FC5678`** are the synthetic reset vectors this
  release loads into the ROM window on purpose. They could ONLY have
  arrived in those registers by the CPU performing its two reset vector
  fetches as real timed bus cycles, through the overlay, through the ROM
  window. **They are the reason the release loads a synthetic ROM at
  all**: without it every register would read `00000000`, and a machine
  that did nothing whatsoever would print almost the same thing.
- **`cck=20`** is `am_machine_reset`'s documented deterministic end
  state — Table 8-14's RESET row, 40(6/0): four granted word cycles
  (8 CCK) plus a 12-CCK remainder, leaving the beam on slot 20 of line 0
  of frame 0.
- **`SR=2700`** is supervisor, trace off, interrupt mask 7.

---

## 5. Diagnosis — where the output stops IS the diagnosis

This table is the reason the boot trace exists. Find the **last line you
saw** and take the first action beside it.

| Last line seen | What it means | First action |
|---|---|---|
| *nothing at all* | Firmware, SD card, or UART clock — the machine never reached our code, or the UART is not talking. Identical to R0123's own failure mode. | Confirm `config.txt` and `kernel8.img` are both on the **boot** partition; confirm the green ACT LED blinks; check TX/RX are not swapped; confirm the terminal is at **115200 8N1**. |
| `=== Aminds R0374 ===` then nothing | We are executing, the UART works, and the MMU enable sequence did not return. | The translation tables or `TCR_EL1`/`MAIR_EL1` are wrong. Report it — do not adjust anything yourself. |
| `[BOOT] 3` but **not** `[BOOT] 4` | **The most likely subtle failure in this release.** The MMU came on and either execution died or the PL011 window is no longer reachable. | Almost certainly the peripheral window at `0xFE000000` was mapped Normal instead of Device-nGnRnE. **A UART mapped cacheable does not work.** Report the exact last line. |
| `[BOOT] 4` but not `[BOOT] 5` | MMU and caches are on and output survived them; something failed between there and the machine calls. | Report it; this one has no obvious single cause and needs the capture. |
| `am_machine_init -> AM_ERROR_ALREADY_INITIALIZED` | **The `.bss` clear did not work.** `am_machine_init` cannot tell "genuinely already initialized" from "storage never zeroed", so a defective `bss_clear_loop` presents *here* — not as a crash, not as garbage. The program says so itself when this happens. | Report it with the `__bss_start`/`__bss_end` values step 1 printed. |
| `am_memory_load_rom -> ...` anything but `AM_OK` | The ROM window rejected an 8-byte image. | Report the status name verbatim. |
| `am_machine_reset -> ...` anything but `AM_OK` | The reset cascade failed. | Report the status name verbatim. |
| `*** R0374 MISMATCH ***` | Everything ran, but a printed value is not the expected one. | **Send the capture.** Do not interpret it. Which field differs is the whole diagnosis, and it is not a judgement to make at the terminal. |
| `*** R0374 PASS ***` | Done. | Go to §6. |

---

## 6. Result

- [PASS] All fourteen `[PASS]` lines in step 1
- [PASS] Boot trace reached `[BOOT] 8`
- [PASS] `SSP=00071234` and `PC=00FC5678`
- [PASS] `cck=20  hpos=20  vpos=0  frame=0`
- [PASS] `*** R0374 PASS ***` printed
- [PASS] Firmware entry EL recorded as: `EL=2`
- [PASS] Session capture saved as `r0374-session.log`

**Observed output (paste the capture here):**
[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1
[BOOT] 3 building translation tables, enabling MMU + D-cache + I-cache
[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping
[BOOT] 5 C environment live, machine model linked
[BOOT] 6 am_machine_init -> AM_OK
[BOOT] 7 am_memory_load_rom -> AM_OK
[BOOT] 8 am_machine_reset -> AM_OK

--- CPU state after reset ---
D0=00000000 D1=00000000 D2=00000000 D3=00000000 D4=00000000 D5=00000000 D6=00000000 D7=00000000
A0=00000000 A1=00000000 A2=00000000 A3=00000000 A4=00000000 A5=00000000 A6=00000000
USP=00000000 SSP=00071234 PC=00FC5678 SR=2700

--- Timing after reset ---
cck=20  hpos=20  vpos=0  frame=0

--- Expected ---
SSP=00071234  PC=00FC5678  cck=20  hpos=20  vpos=0  frame=0

*** R0374 PASS: the reset ran through the bus, the overlay
    and the ROM window, on the target, with MMU and caches on.

[BOOT] done. Halting.

**Anything unexpected, however small:**

```
```

**Validated by:** Francesco  **Date:** 25/08/2026
