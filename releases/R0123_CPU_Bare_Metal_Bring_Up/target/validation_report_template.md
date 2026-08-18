# Bare-Metal Target Validation Report — R0123

**Platform:** Raspberry Pi 4 Model B Rev. 1.5, 1GB RAM
**Performed by:** Francesco (per Roadmap Sec 6 — Bare-Metal Target
Validation is necessarily performed by the human directly)
**Date:** 18/08/2026

This is the **first Release in the project's history** where this
section is not `NOT_APPLICABLE.md`. Please follow the steps below in
order and record the result of each. This does not require prior
embedded-systems experience (Roadmap Sec 6/14.4) — every step is
spelled out.

---

## 1. Build `kernel8.img`

From the repository root:

```
cmake -B build-rpi4 -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
cmake --build build-rpi4 --target verify
```

Expect `[100%] Built target verify` with three `[PASS]` lines (entry
point, no floating-point/SIMD instructions, image size). This produces
`build-rpi4/kernel8.img`.

- [PASS] Build succeeded, all three checks PASS.

## 2. Prepare the SD card

The simplest reliable way to get a correctly-prepared boot partition
(all of the Pi 4's own required firmware files, which this Release does
not ship) is:

1. Use Raspberry Pi Imager to flash **any** standard Raspberry Pi OS
   image (Lite is smallest) onto the SD card once, as normal.
2. Boot the Pi once with that image to confirm the card itself is good
   (optional but recommended), then power off.
3. Re-insert the SD card into your computer. Open the small FAT32 boot
   partition (it shows up as a normal drive, usually named `bootfs` or
   `boot`).
4. **Replace** `kernel8.img` on that partition with the one just built
   (`build-rpi4/kernel8.img`).
5. **Edit** `config.txt` on that same partition: append the contents of
   `src/hal/rpi4/config.txt` from this repository (or replace the whole
   file with it — either is fine, the important lines are `arm_64bit=1`,
   `kernel=kernel8.img`, `enable_uart=1`, `init_uart_clock=48000000`).
6. Eject the SD card safely.

- [PASS] SD card prepared with this Release's own `kernel8.img` and
      `config.txt`.

## 3. Connect the UART adapter

You mentioned your USB-to-TTL 3.3V adapter and terminal program are
already set up — please double check the wiring against this exact
mapping before powering on, since a crossed TX/RX pair is the single
most common mistake here:

| Pi 4 GPIO header (40-pin) | Signal | Connect to adapter's... |
|---|---|---|
| Pin 8 (GPIO14) | UART0 **TXD** (Pi transmits) | adapter's **RXD** |
| Pin 10 (GPIO15) | UART0 **RXD** (Pi receives) | adapter's **TXD** |
| Pin 6 (any GND pin) | Ground | adapter's **GND** |

**Do not connect the adapter's 5V or 3.3V power pin to the Pi at all**
— the Pi 4 is already powered separately via its own USB-C port;
connecting a second power source through the adapter risks damaging
one or both boards. Only TXD/RXD/GND are connected.

Terminal settings: **115200 baud, 8 data bits, no parity, 1 stop bit
(8N1), no flow control.**

- [PASS] Adapter connected per the table above (TXD↔RXD crossed, GND↔GND,
      no power pin connected).
- [PASS] Terminal program open at 115200 8N1, connected to the adapter's
      serial device, before powering on the Pi.

## 4. Power on and observe

Insert the prepared SD card and power on the Pi 4.

**Expected output**, within a second or two of power-on:

```

Aminds R0123 - Raspberry Pi 4 Bare-Metal Bring-Up
PL011 UART0 (GPIO14/15, 115200 8N1) is alive.
Type a character to see it echoed back:
```

- [PASS] Banner text appeared on the terminal, matching the above.

## 5. Echo test

Type a few characters (letters, digits) into the terminal. Each one
should appear once, immediately, as you type it — proving the receive
direction (GPIO15/RXD) works, not just transmit.

- [PASS] Typed characters echo back correctly, one for one.

## 6. Result

- [PASS ] **PASS** — all boxes above checked, banner and echo both
      confirmed.
- [] **FAIL** — describe what happened instead (no output at all,
      garbled/wrong-baud-looking text, banner but no echo, etc.) so it
      can be diagnosed.

Notes / anything unexpected observed:

```
_______________________________________________________________
_______________________________________________________________
_______________________________________________________________
```

---

This Release cannot reach Gate 5 (Release Freeze) until this report is
filled in above and shows PASS.
