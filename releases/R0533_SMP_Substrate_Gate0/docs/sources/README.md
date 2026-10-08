# R0533's sources

**The documents themselves are not committed** — they are Arm's, Broadcom's
and Raspberry Pi's. As R0440 and R0460 did, this directory holds only the
**excerpts** the Gate 0 record cites, each with its section and the PDF page
it comes from, and the scripts that check every quotation against them.
Each excerpt was cut by anchor from a `pdfminer` text extraction (one file
per page range; `[PDF page N]` is the file's page index). The extractions,
the PDFs and the stub live outside the repository (the session's
scratchpad), treated as untrusted data.

| id | document | pin | fetched from (2026-10-08) |
|---|---|---|---|
| S1 | Arm Cortex-A72 MPCore Processor TRM, **r0p3**, **ARM 100095_0003_06_en** (issue 0003-06, 01 Dec 2016) | PDF sha256 `47f52c93806507962c2cd0b77991d7aebacfaae5734ac617fc45a5babdff738f`, 575 pages | `https://www.scs.stanford.edu/~zyedidia/docs/arm/cortex_a72.pdf` (R0460's public copy) |
| S2a | Arm CoreLink GIC-400 Generic Interrupt Controller TRM, **r0p1**, **ARM DDI 0471B (ID081812)** | PDF sha256 `15463e9ac6c82114378b4dc7cee1fb4eaa545f4b5073af4bf8a57d22b9403c52`, 59 pages | `https://documentation-service.arm.com/static/5e8f15e27100066a414f7424` |
| S2b | Arm Generic Interrupt Controller Architecture Specification, version 2.0, **ARM IHI 0048B.b (ID072613)** | PDF sha256 `ab1874e354b3ca1c522ea0f53f8cb6174b6caeff1e4d055dcdf18bca5bc20ce1`, 214 pages | `https://documentation-service.arm.com/static/5f8ff196f86e16515cdbf969` |
| S3 | Raspberry Pi firmware stub, `raspberrypi/tools` `armstubs/armstub8.S` (+ `armstubs/Makefile`) | commit `439b6198a9b340de5998dd14a26a0d9d38a6bcac`; `armstub8.S` sha256 `a8b323ec705e12d4dbfe8140cc935e30c6028f927a732c7d32928a9a57ccc09a` (blob `30eb238e…`); `Makefile` sha256 `d81b2c964dbec67df084d32065059e3a108d8587184f4f3afbfac7835e6ae945` (blob `e6035719…`) | `raw.githubusercontent.com` at the commit. **Not stored here: cited at the pin, never copied (ADR-0073 S3).** `verify_stub_pin.sh` checks a reader's local copy |
| S4 | BCM2711 ARM Peripherals, release 4 (18 Jan 2022), build `cfcff44-clean` | PDF sha256 `d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78` (the file R0440 pinned), 166 pages | `https://datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf` |
| S5 | Arm Architecture Reference Manual for A-profile, DDI 0487 | **not obtained** (403 to the session) — hand-off H1 | — |
| S7 | Raspberry Pi documentation, `config.txt` (**not admitted**; context only, Q1) | `raspberrypi/documentation` commit `48c5036e9dee0d5edda9c4bca253e70cb8243764`; `config_txt/boot.adoc` sha256 `d0348cc8…55ce`; `legacy_config_txt/boot.adoc` sha256 `89f471a1…d5b5` | `raw.githubusercontent.com` at the commit. Not stored here |

Checks:

- `./verify_quotes.sh` — every quotation of S1, S2a, S2b, S4 against these
  excerpts, and the record's quotations of this repository's own files
  (flattened matching, `#` header lines excluded).
- `./verify_stub_pin.sh <armstub8.S> <Makefile> [<boot.adoc> <legacy_boot.adoc>]`
  — the stub's (and optionally S7's) hashes and every fragment quoted from them;
  the files are fetched by the reader (the commands are in the script's header).
