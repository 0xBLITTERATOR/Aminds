# R0472 — Gate 4 diagnostic sitting 1 (2026-10-03, evening)

Pico only, diagnostic firmware `build-rp2040-diag/aminds_kbd.uf2` (sha256
`b5181aa3…`, CMake `AMINDS_TUSB_LOG=ON`: TinyUSB's log at level 2 on UART1,
GP4). The Speedlink Competition Pro cold-plugged, powered as on the bench.
Capture: `gate4/uart_diag1_pico_competition_pro.txt` (verbatim, except the
30 identical "Aborted transfer" lines after SET_CONFIGURATION, condensed to
one line).

## What the log shows, step by step

1. **Enumeration succeeds.** Attach at full speed; the first 8 bytes of the
   device descriptor (`bcdUSB 1.00`, `bMaxPacketSize0 64`); SET_ADDRESS 1;
   the full device descriptor (`0079:181c`, iManufacturer 1, iProduct 2, no
   serial); the 41-byte configuration descriptor (one interface, class 3,
   subclass 0, protocol 0; report descriptor `0x7B` = 123 bytes; interrupt
   OUT `0x02` and IN `0x81`, 64 bytes, 8 ms; `bMaxPower 0x32` = 100 mA, bus
   powered); SET_CONFIGURATION 1. All match the PC's reading in sitting 1.
2. **The HID driver opens the interface and its two endpoints, and SET_IDLE
   succeeds.**
3. **GET_DESCRIPTOR (Report, 123 bytes): the SETUP stage completes, and when
   TinyUSB starts the data stage the RP2040's controller reports no device on
   the line.** `hcd_edpt_xfer` calls `need_pre`, which calls
   `hcd_port_speed_get` (`pico-sdk lib/tinyusb/src/portable/raspberrypi/rp2040/hcd_rp2040.c:84-89, 572`);
   that reads the SIE status speed bits, finds 0 (no full- or low-speed
   device attached) and has no case for it: `panic("Invalid speed")`
   (`:443-457`, marked `// TODO`). The Pico halts there, which is why the
   rest of the sitting (unplug, replug, keyboard) printed nothing.

## What it means

The joystick **dropped off the bus** between the SETUP of its report
descriptor request and the data stage: the line went to the no-device state.
The panic is TinyUSB's missing case, not the cause; with it handled, the
host would see a detach, not a joystick.

Two explanations fit, and one test separates them:

- **H1 — power.** Once configured, a bus-powered device may switch on what
  it powers (LEDs, its electronics); the joystick declares 100 mA. If the
  Pico's USB port cannot hold VBUS under that step, the joystick browns out
  and resets. Keyboard and mouse may draw less. [hypothesis; nothing on the
  bench has measured VBUS]
- **H2 — the device's own firmware re-enumerates.** Inexpensive DragonRise
  controllers that enumerate as "Game Controller for Android" are reported to
  switch modes and reconnect depending on the host's request sequence
  [hypothesis, not sourced to a primary document]. Linux, where it worked,
  also reads the string descriptors before configuring; TinyUSB does not.

**The test:** a USB hub **with its own power supply** between the Pico and
the joystick (TinyUSB is built with hub support, `CFG_TUH_HUB 1`). Under H1
the joystick, now powered by the hub, mounts. Under H2 the hub reports a
port disconnect and a reconnect, which TinyUSB handles without the root-port
panic, and the log shows what the joystick comes back as.

No firmware change is made yet: patching the SDK's panic would not make the
joystick work, and the Pico SDK is not Aminds code.
