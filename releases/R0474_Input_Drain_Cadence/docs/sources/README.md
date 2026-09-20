# R0474 — platform sources (fetched 2026-09-20)

- **BCM2711 ARM Peripherals** — https://datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf
  (1,329,416 bytes, sha256 `d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78`).
  **The hash matches the one R0440 recorded on 2026-09-06 byte for byte**, so
  this is the same document the project already cites, not a later revision.
  Not stored; the extract below was produced from it by FlateDecode stream
  decompression, text operators only — R0440's method, unchanged. Ligatures and
  apostrophes may appear as `Ã` or `Õ`.
  - `bcm2711_ch11_pl011_uart.txt` — chapter 11's register view, taken as a
    window around the DR register's bit table so that it **carries the claims
    made from it**: Table 173 (DR, including bit 11 OE), Table 174 (RSRECR),
    IFLS and the UARTOEINTR mask. *(The first extraction attempt anchored on
    the chapter title and landed on prose that contained none of them; it was
    discarded rather than committed, because a source file that does not carry
    its claim is the §6.4 defect itself.)*

## What it settles, and what it does not

**Settles:** the overrun bit's location and meaning, quoted in the Gate 0
record — `DR` bit 11, *"Overrun error. This bit is set to 1 if data is received
and the receive FIFO is already full."*

**Does NOT settle:** the receive FIFO's **depth**. Chapter 11 states a depth
only for the disabled case (*"the FIFOs are disabled (have a depth of one
location)"*) and nowhere for the enabled case. The number is therefore **not
sourced**, and the Gate 0 record neither asserts nor needs it.
