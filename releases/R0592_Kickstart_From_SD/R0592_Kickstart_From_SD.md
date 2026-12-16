# R0592 - Kickstart From SD (the ROM is on the card, not in the image; ADR-0097)

**Status (2026-12-16): FROZEN 2026-12-16 (his "a: congela (Recommended)"; Gate 0 his A "a: una release (Recommended)", B "a: elenco di ROM note (Recommended)", C "a: decido dopo (Recommended)"; Gate 2 ADR-0097 RATIFIED 2026-12-15, "a: ratifico (Recommended)", OI-10 "a: ritirali (Recommended)", language "a: inglese (Recommended)"; Gate 3 in `src/`, the consumers and the declared-patch layer; Gate 4 the four sitting rows PASS, his eye "1: SI; 2: Si"; Gate 5 record `docs/gate5_freeze.txt`).** Branch `r0592-gate0`, worktree `/home/francesco/aminds-build/r0592-gate0-wt`.

**Milestone.** None: no milestone is open (`STANDING_REGISTER_STATE.md`). A release on his order of 2026-12-15 (his A "a: una release"), no Roadmap revision; it opens nine register rows (R-KS-*) and closes R-BAR-GUESTSYNTAX.

## Model

**Sonnet 5.5** (`claude-sonnet-5-5`) for every Gate; escalation decided once at Gate 0 (rule 13): none.

## What it does

No image embeds the Kickstart ROM any more. At power-on, before the machine exists, core 0 reads `/aminds/ROM/Kickstart_A500.ROM` from the SD card (262,144 bytes, one `f_read` through the shared read helper), checks its SHA-256 against a list of known ROMs (today one entry, Kickstart 1.3 rev 34.5, `ee05862d...`), and hands the bytes to the machine. Five refusals (card, absent, size, unknown, read) show the Aminds logo and an English message on the screen, the same on the UART as `[KSROM] REFUSED ...` and `[KSROM] STOPPED: ...`, and the board halts. `AMINDS_KICKSTART_ROM` is now a boolean (a path value is refused at configure). The PC side (the Frozen Reference, the exporters, the Oracle, `board_compare`) still reads the ROM from a path; the machine's behaviour, determinism and epsilon = 0 are untouched.

## Documents

| file | contents |
|---|---|
| `specs/kickstart_from_sd.txt` | the specification (revision 2), KS-1..KS-14, AT-1..AT-16, the register rows |
| `docs/adr/0097-kickstart-rom-from-sd-card.md` | the ratified ADR |
| `docs/gate0_research.txt`, `docs/gate0/` | research and his answers |
| `docs/gate1/`, `docs/gate2/` | the Gate 1 record, the Gate 2 review, the applied changes, his ratification |
| `docs/gate3/` | the Gate 3 record, the verify record and attempts, the inventory, the layout record, the run sheet |
| `docs/gate4/` | the sitting's reading, the board compare, his eye, the freeze question and his answer |
| `docs/gate5_freeze.txt` | the freeze record |
| `tests/host/`, `tests/target/` | AT-1..AT-16, the images' build script, the sitting's reader and its injections |

## What ships

`kernel8-r0592-shipped.img` (sha256 `339a3fcf47b47655160bacda084a8199dfe4ec1e1d17c9e3e81dbc873392ebe4`), which needs `/aminds/ROM/Kickstart_A500.ROM` on the card. Aminds 1.0 (tag `aminds-1.0`) stays `kernel8-r0591-shipped.img` and is the first rollback.

## Open items

R-KS-CARD, R-KS-LIST, R-KS-DELIVERY, R-KS-HANDOUT, R-KS-TIME, R-KS-LOOK, R-KS-LAYOUT, R-KS-FATFS, R-KS-OPTNAME (`STANDING_REGISTER_STATE.md`). CLAUDE.md item 1 and the delivery of the shipped image are the coordinator's.
