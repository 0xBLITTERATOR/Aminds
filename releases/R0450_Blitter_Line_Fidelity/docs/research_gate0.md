# R0450 — Gate 0 record (2026-09-10): the AHRM re-read for the two LINE facts

Protocol: `docs/guides/GATE0_RESEARCH_PROTOCOL.md`. Corpus: the AHRM node
cache (746 nodes). Sweep `LINE|line mode|BLTADAT|BLTDMOD|immediate|start
bit|SING|texture` (content, `LC_ALL=C /bin/grep -a`): node001A (register
summary BLTCON0/1 — LINE DRAW columns), node0020 (BLTxPT — the
accumulator), node0128/node0129 (line mode, register summary for line
mode), node011F (shifts and masks — the immediate-data warning),
node012D (key points — "shifts are done on immediate data as soon as it
is loaded"), node02DF (simpleline.asm), node02E0 (rotatebits.asm),
node0126/node0127 (line mode text and Figure 6-8 / Table 6-3 octants),
node011C–node011E (area fill, not this release), node001C (BLTDDAT
dummy). Dispositions: 001A/0020/0128/0129/011F/012D/02DF/02E0 read in
full; 0126/0127 read (octants — unchanged by this release); the rest
index hits.

## F-BLK1 — What the AHRM says about the LINE start bit (SOURCED)

node001A, BLTCON0 LINE DRAW column: bits 15-12 = "START, Starting point
of line (0 thru 15 hex)"; "The A bit is automatically moved across the
word by the hardware." node0129: "BLTADAT = $8000"; "BLTCON0 bits 15-12
= x1 modulo 15" (sic — 15, the manual's typo for 16; ADR-0036 D4 derived
START = x1 & 15 from simpleline.asm). Neither node says WHEN the shift
of ADAT by START is taken. node012D (key point): "Shifts are done on
immediate data as soon as it is loaded." node011F (warning): "Be sure to
load the blitter immediate data registers only after setting the shift
count in BLTCON0/BLTCON1, as loading the data registers first will lead
to unpredictable results" — with a B-texture example. The two listings
(node02DF simpleline.asm, node02E0 rotatebits.asm) both write BLTCON0
before BLTADAT — consistent with both readings.

## F-BLK2 — What the AHRM says about the D pointer in LINE mode (SOURCED)

node0129: "BLTCMOD = width of the bitplane in bytes; BLTDMOD = width of
the bitplane in bytes"; "BLTCPT = BLTDPT = address of word containing
first pixel". node0020 (BLTxPT): LINE DRAW — BLTAPTL is the accumulator;
nothing about D's stepping. No node describes D's address as an
independent pointer in LINE mode; the setup prescriptions make C and D
identical throughout.

## F-BLK3 — The evidence that decides (ROM program on the model; hardware outcome inferred)

`../R0449_Kickstart_Cold_Start/docs/gate0_hand_investigation.md` §1–§2
and `tests/host/gate0_hand/baseline_blit_programs_and_pixel_diffs.log`:
the ROM writes BLTADAT before BLTCON0 (offsets `$56FA` then `$5766`) and
never writes BLTDMOD; on the model as ratified the lines start at the
previous blit's START and collapse vertically; with the two corrections
they draw exactly and the ROM completes the hand and enables the
display. The hardware outcome (the hand on a real A500) is not in the
AHRM; it is the ROM's known behaviour in its own machine — the amendment
states this standing explicitly and gives both conventions hardware
triggers.

## F-BLK4 — Source weighting (Family B), stated

node011F's sentence is advice with an unpredictability claim, not a
result; node012D's key point is general and exemplified on B; a specific
program with a known hardware result outweighs an unspecific warning for
the case the warning does not describe (LINE-mode A). Trusted isolation
(B2) would be the opposite error: taking "as soon as it is loaded" as a
universal law over a program that contradicts it in the field. Neither
sentence is deleted from C-BL13; its scope is narrowed to AREA mode
where nothing contradicts it.

## F-BLK5 — Scale of the accumulator (SOURCED, no change)

node0020 loads "2Y − X"; node0129 loads 4dy − 2dx; the ROM loads 2dy − dx
(BLTAPTL values in the recorded programs). The model follows the sign
and the programmed modulos, so any consistent scale draws the same
line; C-BL4's text is corrected to cite both scales rather than asserting
one.

## Dependency analysis

No new state; two local datapath changes; one convention narrowed, two
added, all under ADR-0036 → an in-place amendment, Gate 2 by
`gate-architecture-review` (Opus), ratification Francesco's; Gates 3–4
main session.
