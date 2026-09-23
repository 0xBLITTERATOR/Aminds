# R0488 — Interlaced fields woven into the 512 rows (ADR-0058 Amendment A2)

**OPENED 2026-09-22** under Manifest §28.3 (a validated machine behaviour's
*presentation* changes; a Platform Output convention is amended) on
Francesco's report the same day: the demo's opening pictures *"ballano"* on
Aminds and stand still on Amiberry. Owner: Platform Output. Register:
**R-VID1**.

## Gate 0 — what was found

Reproduced on the host before any explanation was written: with the display
sink attached and every published line hashed (`tools/run_frames.c`),
Capricorn One at frames 2236–2247 (`bplcon0=$C004`, LACE set) shows **every
field identical to the field two back and 122 lines different from the
field one back** — an interlaced picture, correctly produced. The board's
sink draws every field at rows `2·(vpos−44)` and `+1` (`fb_on_line`,
progressive by D3), so the two fields overwrite each other at 50 Hz.
**ADR-0058 D6.3's trigger — "interlaced software in scope" — has fired.**

## Gate 1 — the decision

`docs/adr/0058-display-fidelity-mapping.md`, **Amendment A2**: under LACE a
line goes to one row, `2·(vpos−44) + parity`, parity 0 for the long field
(`lof = 1`, the odd field, the picture's line 1 — AHRM node0074/005C/0069 +
node02CD/018A, F-IP1 — the host figure is a model↔demo self-consistency
check only, not a corroboration, A2.2) and 1 for the short; the
parity reaches the sink once per field from the timing's flop read after
the wrap; **the double buffer under LACE is Francesco's choice between (a)
both halves written, flip per field (amends ADR-0052 A1.1, an invariant) and
(b) flip once per field pair (amends ADR-0052 D2/A1's per-field flip and
clean cadence under LACE; A1.1 intact; 25 Hz for laced content) — (b)
recommended**;
LACE clear keeps today's doubling. **RATIFIED 2026-09-23 ("ratifico R0488"), revision 21; option (b) as
recommended, the message naming none — recorded in the ADR.**

## Gate 2 — blind review

`docs/gate2_blind_review.md`.

## Gates 3–5 — after ratification

`am_fb_rpi4.c`: `am_fb_rpi4_set_field`, `am_fb_rpi4_init`'s explicit `lace = 0` /
parity 0, the per-line test at the top of `fb_on_line` selecting one of two
loop bodies (A2.D2, Amends), and the parity row under LACE — plus,
under option (a), the second store into the front half, or, under the
recommended option (b), nothing more in the sink; `main.c`: the per-field
read of `timing.lace/lof` at the governor boundary and, under (b), the split
of `gov_present_and_track` so that the flip and the parity toggle are gated
by A2.D3's three cases while the elastic audio controller runs every field;
the R0461 test's square-pixel assertion amended in place; a comment at the
two R-PO replicas and the in-place annotations the Amends list names
(ADR-0052 D2 and A1.6, ADR-0044 D1/D5, `am_fb_rpi4.h:35/:45–49`,
`am_display_sink.h:60–64`, `main.c:336`, ADR-0056 C-AD1/A3.1, ADR-0052 M1, the latency ANNEX `:62`). Host, per A2.D5's two clauses:
(i) a CTest-registered test in this release's `tests/host/` — the row
mapping over both LACE states and both parities, the transitions, the flip
gating of (b) and the short-grant guard, no ROM and no disk; (ii) an
instrument in the same `tests/host/`, ROM and ADF as `argv`, run by the
session at Gate 4 with its output committed to `docs/` — the frame dumper
through the sink's mapping, field-to-field stability and the weave-energy
criterion; not part of `ctest`. Board: Francesco's sitting — one boot of the
Kickstart image (the pictures stand still; the demo's heaviest-phase ratio
read again, 98 expected) and one boot of the R-PO stage image (capacity and
busy+output, D4's bars, expected unchanged within ±1).

## Gate 3 — DONE 2026-09-23 (option (b))

- `src/hal/rpi4/am_fb_rpi4.{h,c}`: `lace` and `field_parity` in the sink's
  state, set to 0 by `am_fb_rpi4_init`; `am_fb_rpi4_set_field(fb, lace,
  lof)` (parity 0 for the long field); `fb_on_line` tests the field state
  once per line and takes one of two loop bodies — woven (one row,
  `2·(vpos−44) + parity`, the short-grant guard `top < height`, the short
  line's black fill on that row) or doubled (unchanged). Comments at the
  Amends' sites re-derived.
- `src/hal/rpi4/main.c`: `gov_present_and_track` split into
  `gov_present_gated(m)` — `set_field` from the timing's flop after the
  wrap, then the flip and toggle every field with LACE clear and, under
  LACE, only when the new field is the long one (A2.D3 (b)'s three cases) —
  and the ungated elastic controller call; both governor variants pass the
  machine; `gov_prime`'s idempotence comment re-derived on the invariant;
  the three R-PO replicas' headers say why they keep the progressive
  mapping.
- In-place annotations, as the Amends list: ADR-0044 D1/D5/Future
  implications, ADR-0049 `:63`, ADR-0052 D2/`:73`/A1/A1.1/A1.3(ii)/M1/A1.6,
  ADR-0056 C-AD1/A3.1, `am_display_sink.h`, `am_fb_rpi4.h` (`:35–36`,
  `:45–49`, `:91–94`, `:142–143`), `am_fb_rpi4.c:142`, `am_audio_rs_window.h`,
  the latency ANNEX (`:62`, the sums, §5) and the reactivity ANNEX. ADR-0058's
  own body: to be annotated at Gate 5 with the amendment's history move
  (the Amends list is the index).
- `releases/R0461_Display_Fidelity_Mapping/tests/host/test_display_window.c`
  amended in place (the header, the two-row comment, the row-511 and the
  square-pixel assertions now say "with LACE clear") — CLAUDE.md's one
  permitted case.
- **A2.D5 (i)** `tests/host/test_interlace_presentation.c` (CTest
  `interlace_presentation`, the hosted-include pattern of R0442): 23 checks,
  0 failures — both LACE states, both parities, the window's edges, the
  short-grant guard both ways, the short line, the back half, the two
  transitions, option (b)'s gating truth table, the init state. **Bites:**
  three mutations (parity inverted / guard unamended / weave disabled)
  caught with 15 / 5 / 10 failing lines. `tests/check_interlace_gating.sh`
  binds the gate's one spelling in `main.c` to the test's truth table and
  the sink's one per-line test (8 checks).
- **A2.D5 (ii)** `tests/host/interlace_capture.c` (ROM and ADF as argv, not
  in ctest): the real sink driven by the real machine over frames
  2236–2247 with `set_field` at each boundary as the governor does —
  `docs/host_interlace_capture_frames_2236_2247.txt`: the mapped 512 × 640
  buffer's hash is **UNCHANGED from field to field** for all twelve fields
  where the reference machine alternates every field, and its weave energy
  is **1,302,948 raw = 76,644 in 12-bit units** — F-IP1's weave exactly,
  not the inverse's 1,988,184 / 116,952.
- The machine is untouched: `git diff --stat -- src/machine` is empty for
  this release (the one `include/` change is the comment annotation at
  `am_display_sink.h:60–64` the Amends name), so the per-step hash is
  identical by construction.
- Host `verify` (fresh Release build): **rc=0, 29,599 `[PASS]`, 0 `[FAIL]`**
  (+31 over R0489: the test's 23 and the check's 8). Cross: Kickstart image
  `kernel8.img` **896,900 bytes** (+224 over R0489), R-PO stage image
  **623,892 bytes**; `tools/check_rpi4_boot_image.sh` 40 PASS / 0 FAIL on
  both.

## Gate 4 — the board (Francesco), one sitting, two boots

Per A2.D5 and the Amends: (1) the Kickstart image with the demo — the
opening pictures stand still; the rest of the demo unchanged; the status
line's fields unchanged; the heaviest phase's `ratio` re-read (98 at
R0484); (2) the R-PO stage image — capacity ≥ 115 and busy+output ≥ 1.15×,
expected unchanged within ±1 (the per-line `lace` test runs on that
workload too). `NEXT_BENCH_SITTING.md` row 6.

## Gate 4 — DONE 2026-09-23 (Francesco's sitting)

Boot 1, `r0490-bench`: "il video non balla più" — the opening pictures
stand still (A2.D5's board clause); the demo's status lines unchanged in
form; `ratio=100` on every received line (the log truncated at the demo's
t=140 s, so the heaviest phase's re-read is not in hand — the D2 figure
belongs to R0481's row, not to this release's bars). Boot 2,
`r0490-stage`: `busy+output=135 +pacing(capacity)=132 paced(throttle
ON)=100`, `flip readback: resp=0x80000000 yoff=0` — D4's bars (capacity
≥ 115, busy+output ≥ 1.15×) met with margin; the ladder's `none` moved from
135 to 146 between R0467's capture and this one (R0481, R0484), so the
"unchanged within ±1" expectation is read against this sitting's own
`none`. Captures:
`releases/R0489_Audio_Status_Window/docs/board_sitting_2026-09-23/step2_demo.txt`,
`step3_stage.txt`.

## Gate 5 — FROZEN 2026-09-23

D6.3 closed in ADR-0058 (the trigger fired, the woven presentation shipped
and seen still); ADR-0052 D6's C4 closed (the hand-off is A2); the
amendment's attempt-history block replaced by a pointer to
`docs/adr_history.md`; ADR-0058's status line reads target-validated.
Host: 23/0 checks, `check_interlace_gating`, verify PASS (Gate 3's row).
R-VID1 answered.

## Status

**FROZEN 2026-09-23.**
