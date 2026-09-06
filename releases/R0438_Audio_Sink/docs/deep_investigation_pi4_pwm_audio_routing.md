# R0438 D5 deep investigation — Pi 4 PWM → 3.5 mm jack routing

**Gate:** Gate 4 (D5 bring-up VERIFY), R0438 Audio Sink (ADR-0046).
**Agent:** `gate-deep-investigation`. **Model actually in force:** Fable 5.1
(`claude-fable-5-1`). **Effort:** as configured — neither
`.claude/settings.json` (permissions only) nor `~/.claude/settings.json`
(`"model": "opus"`, no `effortLevel` key) sets an effort level, so no
"Max" claim is made (No Magic, §7.2). No fallback occurred.
**Date:** 2026-09-06. **Investigator's authority:** recommend only; no
source file was edited.

## The question

Boot evidence: `am_audio_rpi4.c` programs CM_PWMCTL/CM_PWMDIV, routes
GPIO 40/41 to ALT0, drives **PWM0 (0xFE20C000)**; `PWM_STA.STA1` sets and
the FIFO drains at ~26 kHz, but the jack is silent. PhilE (Raspberry Pi
engineer, forums) stated GPIO 40/41 are **PWM1**'s channels at
**0xFE20C800**. Confirm the fix precisely: alt code, register base and
layout, clock, left/right, firmware preconditions.

## Sources consulted (with weighting)

The Manifest §4.3.1 ground truth is Amiga-side; for the Pi 4 HAL the
equivalent primary is the SoC vendor documentation, as ADR-0046's
ground-truth line already says. Ranked as used:

- **P1 — BCM2711 ARM Peripherals datasheet** (Raspberry Pi document
  RP-008248, PDF fetched 2026-09-06 from `pip-assets.raspberrypi.com`,
  text-extracted locally and quoted below). *Primary.*
- **P2 — Raspberry Pi 4 Model B reduced schematics** (RP-008345, same
  source). *Primary for the board wiring.* Caveat below: read by text +
  geometry extraction, not by eye — no PDF rasteriser on this host.
- **S1 — Linux kernel (raspberrypi/linux, rpi-6.6.y):** `bcm2711.dtsi`,
  `bcm283x.dtsi`, `bcm2711-rpi-4-b.dts`, `drivers/clk/bcm/clk-bcm2835.c`,
  `Documentation/devicetree/bindings/pinctrl/brcm,bcm2835-gpio.txt`.
  *Secondary, high reliability* (vendor-maintained, ships on every Pi 4).
- **S2 — Circle (rsta2/circle, master):** `lib/sound/pwmsoundbasedevice.cpp`,
  `lib/sound/soundbasedevice.cpp`, `lib/machineinfo.cpp`,
  `include/circle/bcm2835.h`, `include/circle/gpioclock.h`,
  `boot/config64.txt`. *Secondary, known-working bare-metal Pi 4
  analogue audio.* Cited for what it does; nothing copied.
- **S3 — Raspberry Pi forums** (t=295059 PhilE; t=342458 PhilE;
  t=252037 MikeDB hearsay). *Tertiary; used only where it agrees with
  P1/S1/S2.*

## Answers

### 1. GPIO 40/41 alt function for PWM1 — ALT0, GPFSEL code `100b` (P1)

P1 §5.3 "Alternative Function Assignments" (table, p. 78–79 of the PDF):
row **GPIO40**: pull Low, **ALT0 = PWM1_0**, ALT3 = SD1_DAT4,
ALT4 = SPI0_MISO, ALT5 = TXD1; row **GPIO41**: pull Low,
**ALT0 = PWM1_1**, ALT3 = SD1_DAT5, ALT4 = SPI0_MOSI, ALT5 = RXD1.
P1 Chapter 8 §8.5 "Quick Reference" (p. 128) repeats the assignment:
"GPIO40 PWM1_0, GPIO41 PWM1_1" under ALT0 (and GPIO12/13 PWM0_0/PWM0_1,
GPIO18/19 PWM0_0/PWM0_1 on ALT5, GPIO45 PWM0_1).

P1 §5.2 GPFSELn field encoding (quoted for FSEL9, identical for all
fields): `000` input, `001` output, **`100` = alternate function 0**,
`101` ALT1, `110` ALT2, `111` ALT3, `011` ALT4, `010` ALT5.

Cross-check S1: `bcm2711-rpi-4-b.dts` `audio_pins { brcm,pins = <40 41>;
brcm,function = <4>; }` and the pinctrl binding "4: alt0";
`bcm2711.dtsi` groups `pwm1_0_gpio40` / `pwm1_1_gpio41` = "alt0".
S2: Circle sets both audio pins `GPIOModeAlternateFunction0`.
S3: PhilE (t=342458) "GPIO 40 and 41 use alt0 (fsel=4) for PWM1_0 and
PWM1_1".

**Verdict:** the code's `GPIO_ALT0 = 0x4` in GPFSEL4 bits 2:0 / 5:3 is
**correct and unchanged**. It selects **PWM1**, not PWM0 — which is the
bug: the alt function and the register base disagree with each other.

### 2. PWM1 base and layout — 0xFE20C800, identical map (P1)

P1 §8.2 (p. 127): "The BCM2711 device has two instances of this block,
named PWM0 and PWM1 (each with two output channels)." P1 §8.6 (p. 129):
"The PWM0 register base address is 0x7e20c000 and the PWM1 register base
address is 0x7e20c800." One register map (Table 152) serves both:
CTL 0x00, STA 0x04, DMAC 0x08, RNG1 0x10, DAT1 0x14, FIF1 0x18, RNG2
0x20, DAT2 0x24. Legacy-bus 0x7Exxxxxx maps to ARM 0xFExxxxxx in
low-peripheral mode (P1 §1.2.4, the same mapping `am_fb_rpi4.c`/`uart0.c`
already rely on) → **PWM1 = 0xFE20C800**. PhilE (t=295059) states the
same ARM address and notes both controllers share one 4 KB page, so the
existing MMU device mapping of 0xFE20C000 already covers it.

One BCM2711 difference, relevant to the future DMA-paced release, not to
this polled bring-up: P1 §8.5 "PWM0 DMA is mapped to DMA channel 5. PWM1
DMA is mapped to DMA channel 1 (muxed with DSI0)" — PWM1 has its own DREQ
(Circle: `DREQSourcePWM1`).

### 3. The clock — one shared clk_pwm, CM +0xA0/+0xA4 (P1 partial; S1/S2)

P1 is explicit that the clock is external to the block and names a
single clock for the peripheral: §8.1 "Both modes clocked by clk_pwm
which is nominally 100MHz, but can be varied by the clock manager";
§8.5 "PWM clock source and frequency is controlled in CPRMAN". P1 §5.4
documents the CM base 0x7e101000, the `5a` password, ENAB/BUSY/SRC
semantics and only the GP0/GP1/GP2 register pairs — **it does not
publish the PWM clock's register offset**. That offset is secondary
knowledge:

- S1 `clk-bcm2835.c`: `#define CM_PWMCTL 0x0a0`, `#define CM_PWMDIV
  0x0a4`, a single `BCM2835_CLOCK_PWM` (int_bits 12, frac_bits 12, MASH);
  **no second PWM clock exists in the driver**. S1 device tree: both
  `pwm@7e20c000` (bcm283x.dtsi) and `pwm@7e20c800` (bcm2711.dtsi)
  declare `clocks = <&clocks BCM2835_CLOCK_PWM>` — the same clock.
- S2 Circle: `GPIOClockPWM = 20` → `ARM_CM_BASE + 20*8 = +0xA0`, and on
  Pi 4 it starts that one clock and drives **PWM1** from it (known
  working). Circle's Pi 4 source rates: oscillator **54 MHz**, PLLD
  750 MHz (P1 does not state the crystal frequency).
- Our own boot is consistent: 54 MHz / DIV 2 / RNG 1024 = **26.37 kHz**,
  exactly the ~26 kHz drain observed on PWM0 — which both confirms the
  54 MHz oscillator and proves CM +0xA0 is the live clock.

**Verdict:** PWM1 uses the **same** CM_PWMCTL/CM_PWMDIV
(0xFE1010A0/0xFE1010A4) already programmed. No clock change is needed
for the fix. The 0xA0 offset stays a documented secondary-source fact
(S1+S2+our measurement), not a datasheet citation — record it as such.

### 4. Left/right — channel 2 (GPIO 41, PWM1_1) is LEFT, channel 1 (GPIO 40, PWM1_0) is RIGHT

P2 (Pi 4 reduced schematic, audio sheet): the two jack channels are
buffered by U5 (dual buffer on the 3V3_AUD LDO rail) and RC-filtered
(220R / 100n / 100R / 47u / 1K8) into nets `AUDIO_L` and `AUDIO_R`. The
inputs are the boot-EEPROM-shared nets **`PWM1_MOSI` → U5 1A/1Y → AUDIO_L**
and **`PWM0_MISO` → U5 2A/2Y → AUDIO_R**. P1 §5.3 ties the net names to
pins: ALT4 SPI0_MISO is **GPIO 40**, ALT4 SPI0_MOSI is **GPIO 41** (the
"PWM0/PWM1" prefixes are Pi-3-era channel names, not BCM2711 block
names). Hence **GPIO 41 = PWM1 channel 2 = LEFT**, **GPIO 40 = PWM1
channel 1 = RIGHT**.

Honest caveat on P2: this host has no PDF rasteriser, so the wiring was
recovered from the schematic's text coordinates plus a union of its
drawn line segments (U5 pin 1/6 net rises to the AUDIO_L row, pin 3/4
net drops to the AUDIO_R row) — a mechanical reading, not an eyeball
one. It is corroborated independently by S2: Circle
`GetGPIOPin(GPIOPinAudioLeft) = 41`, `GPIOPinAudioRight = 40` for
Pi 3 and later, and `ArePWMChannelsSwapped() = true` on Pi 4, which makes
`CSoundBaseDevice::Write` emit the **right** sample first (→ FIFO word A
→ channel 1) and the left second (→ word B → channel 2). Two
independent readings agree; the residual risk is a swapped stereo image,
which Francesco's D5 listening test settles in seconds.

FIFO feeding is the same as PWM0 — P1 §8.6 FIF1 (p. 132): "if the word
series A B C D … is written to the FIFO and both channels are active and
configured to use FIFO, then channel 1 will transmit words A C E … and
channel 2 will transmit words B D F"; sharing channels must use the same
range and RPTL = 0, and the FIFO should be cleared after changing the
sharing set — all of which the current init already does. **Current
code writes left first → left lands on channel 1 = RIGHT jack channel.
Swap the write order** (right word, then left word) so Paula's stereo
image (channels 0/3 left, 1/2 right) reaches the correct ear.

### 5. Firmware / config.txt preconditions — none for bare metal

- `dtparam=audio=on`: per S1 `bcm2711-rpi-4-b.dts` `__overrides__`, its
  entire effect is appending `snd_bcm2835.enable_headphones=1
  snd_bcm2835.enable_hdmi=1` to the **Linux** bootargs. Linux-only.
- `audio_pwm_mode`, `pwm_sample_bits`, `disable/enable_audio_dither`
  (Raspberry Pi config.txt documentation): parameters of the firmware's
  VCHIQ audio service that the Linux `snd_bcm2835` driver uses. They do
  not touch a direct register/GPIO path. Linux/firmware-audio only.
- `dtoverlay=vc4-kms-v3d`: Linux display stack; absent from our
  `src/hal/rpi4/config.txt`; irrelevant.
- Positive evidence: S2 Circle's shipped `boot/config64.txt` contains
  none of these (only `arm_64bit`, kernel selection, `max_framebuffers`)
  and its PWM sound reaches the Pi 4 jack from bare metal. P2 shows no
  enable/mute net on the audio sheet: U5 is powered from the always-on
  3V3_AUD LDO. The only physical sharing is the boot EEPROM on GPIO 40/41
  ALT4 — the bootloader is finished with them before `kernel8.img` runs,
  and our GPFSEL4 write re-claims them as ALT0.

**Verdict:** a pure register/GPIO setup is sufficient. No config.txt
change.

## The fix (for the release's Gate 3/4 owner)

1. `PWM_BASE` → `PERIPHERAL_BASE + 0x20C800` (PWM1). Register offsets,
   CTL/STA bit definitions and the init sequence stay as they are.
2. GPFSEL4: keep ALT0 (`100b`) on GPIO 40 and 41 — already correct.
3. Clock: keep CM_PWMCTL/CM_PWMDIV at +0xA0/+0xA4, source oscillator —
   already correct; annotate the offset as secondary-source (Linux clk
   driver + Circle + measured 26.37 kHz), the oscillator as 54 MHz
   (confirmed by that measurement), and retire the "54 or 19.2 MHz"
   VERIFY comment.
4. Drain: write the **right** sample to FIF1 first, then the **left**
   (channel 1 = GPIO 40 = right; channel 2 = GPIO 41 = left).
5. config.txt: no change.
6. Update the source comments that currently say "GPIO 40 and 41 are the
   two PWM0 channels" — they are PWM1's (P1 §5.3, §8.5).

## Residuals to carry (owner: R0438 Gate 4 / D5)

- **L/R assignment** — two agreeing independent readings, neither a
  visual read of the schematic; D5 listening test is the closure
  trigger. If swapped on the board, invert item 4 and record it.
- **Sample rate / range / divisor** (the pre-existing D5 VERIFY): the
  observed 26.37 kHz is 54 MHz/2/1024, i.e. the placeholder DIV 2; it is
  not a fidelity choice. Out of this finding's scope; Circle's Pi 4
  choice (125 MHz from PLLD, range = clock/sample-rate, ~11.5 bit at
  44.1 kHz) is a data point, not a prescription.
- **PWM1 DREQ = DMA channel 1 (muxed with DSI0)** — for the DMA-paced
  elastic release, not this one.
- Not architecturally significant: a register-base/channel-order
  correction inside ADR-0046 D5's own VERIFY envelope; no Gate 2 return.
