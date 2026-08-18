# PL011 UART0 Driver — R0123

## Register addresses

BCM2711 low-peripheral-mode physical base addresses, cross-checked
against the official "BCM2711 ARM Peripherals" datasheet (Raspberry Pi
Ltd) and independently corroborated by the Linux kernel's own boot log
for this exact device (`ttyAMA0 at MMIO 0xfe201000`):

| Peripheral | Base |
|---|---|
| GPIO controller | `0xFE200000` |
| UART0 (PL011) | `0xFE201000` |

These are genuinely re-verified for the BCM2711/Pi 4, not assumed from
an earlier Broadcom SoC: the *offsets* from peripheral base happen to
match Pi 1-3 (BCM2835/2837), but the *peripheral base itself* and the
GPIO pull-control mechanism (below) do not.

## GPIO14/GPIO15 → ALT0

`GPFSEL1` (GPIO base `+0x04`) packs 3-bit function-select fields for
GPIO10-19. GPIO14 occupies bits 12-14, GPIO15 occupies bits 15-17.
Value `0b100` (ALT0) selects PL011 UART0's TXD0/RXD0 function on both
pins — confirmed via the `rpi4-osdev` tutorial series' own Part 3 GPIO
configuration code, which uses the identical ALT0 selection for PL011
(distinct from the Mini UART/UART1, which uses ALT5 on the same two
physical pins).

## GPIO pull-up/down: the BCM2711-specific mechanism

Earlier Broadcom SoCs (BCM2835/2836/2837, i.e. every Pi before the Pi
4) disable a pin's internal pull resistor via a clocked two-register
sequence (`GPPUD` + `GPPUDCLK0`). **BCM2711 replaces this with a direct
2-bit-per-pin control register**, confirmed via the Linux kernel's own
`pinctrl-bcm2835` driver source (patch series adding BCM2711 pull-up
support): `GPIO_PUP_PDN_CNTRL_REG0` (GPIO base `+0xE4`) covers pins
0-15, 2 bits per pin (`reg_offset = pin / 16` selects which of four
`REG0`-`REG3` registers; `shift = (pin % 16) * 2` selects the field
within it). GPIO14 occupies bits 28-29, GPIO15 occupies bits 30-31.
Values: `0b00` = no pull (used here), `0b01` = pull up, `0b10` = pull
down. Using the old GPPUD/GPPUDCLK0 sequence on a BCM2711 would silently
do nothing — this was independently re-verified for this Release rather
than reused from any generic "Raspberry Pi bare-metal" tutorial that
predates the Pi 4.

## PL011 register map

Standard ARM PrimeCell PL011 register offsets from the UART0 base —
this IP block is licensed, unmodified ARM silicon, identical across
every Broadcom SoC used by any Raspberry Pi generation:

| Register | Offset | Purpose |
|---|---|---|
| `DR` | `0x00` | Data (read = RX, write = TX) |
| `FR` | `0x18` | Flags (bit 5 TXFF, bit 4 RXFE) |
| `IBRD` | `0x24` | Integer baud rate divisor |
| `FBRD` | `0x28` | Fractional baud rate divisor |
| `LCRH` | `0x2C` | Line control (word length, FIFO enable) |
| `CR` | `0x30` | Control (UART/TX/RX enable) |
| `IMSC` | `0x38` | Interrupt mask |
| `ICR` | `0x44` | Interrupt clear |

## Initialization sequence

1. `CR = 0` — disable UART0 before reconfiguring anything under it.
2. `GPFSEL1` — GPIO14/GPIO15 → ALT0.
3. `GPIO_PUP_PDN_CNTRL_REG0` — no pull on GPIO14/GPIO15.
4. `ICR = 0x7FF` — clear any interrupt status left over from firmware.
5. `IBRD`/`FBRD` — baud rate divisor (below).
6. `LCRH` — 8 data bits, FIFOs enabled. **Must be written after
   `IBRD`/`FBRD`**: per ARM's own PL011 Technical Reference Manual, a
   new baud-rate divisor is only latched into the hardware on a write
   to `LCRH`, not immediately on the `IBRD`/`FBRD` write itself —
   writing them in the other order would silently keep whatever baud
   rate was previously latched.
7. `IMSC = 0` — mask all interrupts; this Release is polled-only.
8. `CR = UARTEN | TXE | RXE` — enable.

## Baud rate derivation

115200 baud against a 48 MHz `UARTCLK`. The Pi 4 firmware's own default
UART reference clock is undocumented and has been reported inconsistent
across firmware versions on the Raspberry Pi forums, so `config.txt`
pins it explicitly via `init_uart_clock=48000000` rather than relying
on an unstated default (Manifest Sec 4.6, "No Magic").

```
divisor = UARTCLK / (16 * baud) = 48,000,000 / (16 * 115200) = 26.041666...
IBRD = 26                                    (integer part)
FBRD = round(0.041666... * 64) = round(2.6666...) = 3
```

## Polling

`FR` bit 5 (TXFF, transmit FIFO full) gates `uart0_putc`; `FR` bit 4
(RXFE, receive FIFO empty) gates `uart0_getc`. No interrupts, no DMA —
appropriate for this Release's own minimal bring-up scope. `DR`'s own
upper bits (framing/parity/break/overrun error flags on a read) are not
inspected — a deliberate, named simplification for a bring-up driver,
not a silent gap; a future Release that needs robust error handling
should revisit this.
