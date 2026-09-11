# R0454 sources (Gate 0; stored 2026-09-11 per the Gate 0 record's residual R-AD1)

Text-layer extracts of the BCM2711 ARM Peripherals datasheet, produced by
`extract_pdf_text.py` (the Gate 0 agent's pure-Python extractor, copied
here) from the PDF at the session scratchpad (`bcm2711.pdf`, 1329416 bytes,
sha256 `d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78`). One extractor output line is one PDF page, and each
file keeps the line numbers of `full_text.txt`. The page footer of each
line gives the section and the printed page.

| file | pages | content |
|---|---|---|
| `bcm2711_ch8_pwm_pp127-132.txt` | 127–132 | Chapter 8, Pulse Width Modulator: overview (the FIFO sentence), modes, register map, CTL/STA/DMAC/RNG/DAT/FIF1 |
| `bcm2711_4.2_dreq_table_pp61-62.txt` | 61–62 | §4.2.1.3's Peripheral DREQ Signals table and its footnote (the DSI0/PWM1 mux, PACTL_CS) |
| `bcm2711_5.3_alt_functions_pp79-80.txt` | 79–80 | §5.3's alternative-function assignments (GPIO40/41 ALT0 = PWM1) and the peripheral-function table |
| `bcm2711_4.3-4.6_bursts_lite_dma4_pp63-64.txt` | 63–64 | p. 63: §4.3 AXI Bursts, §4.4 Error Handling, **§4.5 DMA LITE Engines** (the four differences; "intended for low bandwidth peripheral servicing"); p. 64: §4.6 DMA4 Engines. *Added 2026-09-11 (Gate 2 attempt 1, B-3c): R0440's chapter-4 extract ends inside §4.4.* |
| `bcm2711_fig14_pwm_block.png` | 127 | Figure 14, PWM block diagram, decoded from the PDF's image XObject: "64x32 bit fifo" |

Chapter 4 up to §4.4 and the address-map sections are already stored
with R0440 (`releases/R0440_Display_DMA_Line_Copy/docs/sources/`) and
are cited from there. That extract ends inside §4.4; §4.5–§4.6 are stored here. The PDF itself is not committed: it is a vendor
document, and anyone holding it can re-derive these files from the same
sha256 with the stored extractor.
