# CPU register-access counts on the Frozen Reference, full golden runs (2026-10-02)

Instrument: `ctrace.c` (scratch, kept here as evidence; not repository
code), linked against `build_release/libaminds_reference.a`, the bus trace
of `am_bus_trace_attach` scanned after every `am_machine_step`, no record
dropped. ROM and ADFs read in place; no content bytes recorded. Fields:
12,800 / 12,000 / 6,000 as in `golden/*/manifest.txt`; no input script
(the golden runs used none).

| per field | State of the Art | Capricorn One | Workbench 1.3 |
|---|---|---|---|
| CPU bus cycles that are chip or slow RAM | 93 % | 90 % | 39 % |
| `CLXDAT` reads | **0** | **0** | **0** |
| `DSKBYTR` / `SERDATR` reads | 0 / 0 | 0 / 0 | 0 / 0 |
| `VPOSR` + `VHPOSR` reads | 0.8 | **664** | 1.2 |
| `INTREQR` reads | 386 | 539 | 1.6 |
| `DMACONR` reads | 38 | 294 | 7.3 |
| `BLTSIZE` writes | 20.8 | 10.3 | 0.27 |
| `COPxLC` writes (`COPJMP` writes, title total) | 0.011 (0) | 0.33 (1) | 0.98 (0) |
| `DMACON` writes | 0.62 | 0.47 | 0.004 |
| `BPLCON0` / `DDF*` / `DIW*` writes (title totals) | 5 / 4 / 4 | 13 / 22 / 24 | 5 / 4 / 4 |
| `COLORxx` writes | 0.0003 | 2.7 | 0.001 |
| `BPLxPT` writes | 0 | 0.98 | 0 |
| audio register writes | 9.4 | 8.2 | 0.001 |
| `DSKLEN` writes (title total) | 641 | 481 | 529 |
| `INTENA` writes | 0.09 | 0.12 | 19.3 |

What it says for the error model: the acceptance set never reads
`CLXDAT`, `DSKBYTR` or `SERDATR`; Capricorn One's CPU polls the beam 664
times a field and writes colours and plane pointers every field, so any
displacement of its program time shows on screen; State of the Art and
Capricorn One are 90 % chip-bound (their progress rate is the open-slot
rate); all three run a disk loader throughout (`DSKLEN` 481–641 writes).
Raw outputs: `sota.txt`, `cap.txt`, `wb.txt`.
