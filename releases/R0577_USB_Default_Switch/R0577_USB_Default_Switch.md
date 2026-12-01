# R0577 - Native USB Input P6: the default switch and the acceptance (USB becomes the shipped input; two images)

**Status (2026-12-02): GATE 3 DONE on the host (Opus 5.5; `docs/gate3_record.txt`): tests first (failing on the base, `docs/gate3/base_fail/`), the code commit ece978b0 (src/hal/rpi4/CMakeLists.txt and main.c only), T-ID PASS (the RP2040 image `-DAMINDS_USB_HOST=OFF` named r0575-f cmp-identical to kernel8-r0575-shipped.img, 854bb47b...), 17 of 17 mutants killed, the two sitting images built twice identical in `/home/francesco/aminds-build/r0577-images/deliver/` (kernel8-r0577-f 9fb6c822..., kernel8-r0577-h 79b54324...), NOT delivered; the run sheet `docs/gate3/run_sheet.txt`, the reader `tests/target/read_s3.py`. Next: the coordinator's review and delivery, then the sitting S3 (Gate 4), his alone.** Before that: **Status (2026-12-01): RATIFIED 2026-12-01 (his "a: ratifico (Recommended)", `docs/gate2/risposte.md`; spec revision 2b, ADR-0090 A6, ADR-0091 A2, ADR-0086 A6, the sitting plan 2b); Gate 3 next (Opus 5.5).** Before that: **Gate 2 narrow re-review 3 PASS WITH CONDITIONS (C3-1..C3-6, `docs/gate2/blind_review_3.md`; no further blind round needed), answered by revision 2b, text fixes only (`docs/gate2/response_3.md`); re-review 2 (C2-1..C2-4) answered by revision 2a (`docs/gate2/response_2.md`); no question for him; next his ratification.** Before that: The blind Gate 2 (Opus 5.5, `docs/gate2/blind_review_1.md`) read FAIL on one blocker (B-1: the Oracle's quiet phase ended at the mount-time `[BI]` lines) and ten conditions; every finding was verified on a scratch copy and answered (`docs/gate2/response_1.md`, probes in `docs/gate2/response_1_probes/`): specification revision 2 (its change list at the head), ADR-0090 A6 draft 2, ADR-0091 A2 draft 2, ADR-0086 A6 draft 2, the sitting plan revision 2. NO question for him at Gate 2 (`docs/gate2/domande.md` not written). No `src/` change, nothing built for delivery, nothing on the board. Next: the narrow re-check of the changed clauses (Opus 5.5), his ratification, then Gate 3 (Opus 5.5).
Gate 1 (Sonnet 5.5, 2026-12-01) wrote the specification revision 1 `specs/usb_default_switch.md`, the ADR drafts `docs/adr_0090_a6_draft.txt` (the defaults; the hash image with the USB host; U1's wording), `docs/adr_0091_a2_draft.txt` (the drives' deny term and R0572-1) and `docs/adr_0086_a6_draft.txt` (A3.11/A4.5 discharged), the sitting plan `docs/gate1/sitting_plan.txt` (two boots, Italian), the host probe `docs/gate1/host_probe/` and `docs/gate1_record.md`.

**Milestone:** *Native USB Input* (`NATIVE_USB_INPUT_MILESTONE_STATE.md`, row P6). The release number is the next in the one sequence (R0577 was unused: `releases/`, the state files and `git log --all` checked).

## What it is
His "a" of 2026-11-28: the shipped image switches to USB and an RP2040-input image is built and delivered beside it at every freeze from P6 on (one input source per image). It carries the acceptance (Roadmap v2.4:439-446) and what R0573 deferred to it: his D2 a (the pair USB + drives DF1-DF3) and D3 a (the board Oracle with the USB keyboard). R-MMU-LOWPERI names P6 as owner.

## Findings that shape it (research sections)
- The shipped image F (854bb47b...) has no USB option; every USB image so far was drive-less because AMINDS_USB_HOST is a deny term of the drives' default and R0572-1 refuses the pair (1.3).
- [PROBE] the pair builds from unmodified sources with R0572-1 removed in a scratch copy; check_cck_structure strict PASS, the worker scan 23 PASS, the boot-image check 43 PASS; 1,132,404 bytes named r0577-probe-ud (3.1); 1,132,396 bytes named r0577-f in Gate 1's probe (the eight bytes are the name's).
- The board-hash image with the USB host and no flip core exists nowhere; configuring it stops at R0568-2; it needs an amendment of ADR-0090 D2.2 and U1 (3.3).
- Rule L on drive-less USB images: minimum before the menu -1,888 / -2,066 / -1,965 us (R0573 / R0574 / R0576), against -5,000; the shipped F -1,805 / -1,795; the pair is unread (5).
- The RP2040 image can be byte-identical to kernel8-r0575-shipped.img if P6 changes nothing common (2.3), which the choice on R-MMU-LOWPERI decides.

## Gates
| Gate | what | state |
|---|---|---|
| 0 | facts, host probe, questions | DONE 2026-12-01; his answers D1-D5 recorded (`docs/gate0/risposte.md`) |
| 1 | specification; ADR-0090 A6 (D2.2, U1, the hash image with the host), the drives' computed default (ADR-0091 A2), ADR-0086 A6 (R-XD-USBXD), the defaults and their checks; the sitting plan (the run sheet is Gate 3's) | DRAFTED 2026-12-01 (`specs/usb_default_switch.md` rev 1; no question for him) |
| 2 | blind review (Opus), his ratification | attempt 1 FAIL (B-1, C-1..C-10) answered by revision 2 (`docs/gate2/response_1.md`); narrow re-review 2 PASS WITH CONDITIONS (C2-1..C2-4) answered by revision 2a (`docs/gate2/response_2.md`); narrow re-review 3 PASS WITH CONDITIONS (C3-1..C3-6) answered by revision 2b (`docs/gate2/response_3.md`); his ratification next |
| 3 | tests then code, host (T-ID re-pinned; the pair; the hash image with USB; the two images) | DONE 2026-12-02 on the host (`docs/gate3_record.txt`) |
| 4 | the sitting, his alone: the shipped pair, the hash image with USB, (his choices) | not started |
| 5 | freeze, merge, delivery of the two images | not started |

## Model
**Decision (rule 10, once, at Gate 0): ESCALATE per rule 13 - Gates 2 and 3 on Opus 5.5; Gates 0, 1, 5 on Sonnet 5.5.** Why: the milestone's policy gives P6 to Sonnet "unless Gate 0 finds new architecture or state", and it finds it in one place: the board-hash image with the USB host and no flip core (research section 3.3; R0573 KB-3.4: "a configuration that exists nowhere"), which amends ADR-0090 D2.2 and U1 and needs a justification that a live core 3 does not perturb the hash. The rest reuses the pattern of R0573-R0576. Not Fable. Recorded deviation if Opus cannot be arranged, never a stop.

## Dependencies and regions
No unfrozen artifact is built on; a singleton release. Declared regions (expected): research section 9.

## Risks
P6-1 rule L on the pair (unread). P6-2 the hash image with a live core 3 (HK10, unread; the Oracle may FAIL). P6-3 a post-P6 default breaking every recipe that relied on "default = RP2040" (hash and research images; deny terms). P6-4 the identity pins and the frozen view (research 6). P6-5 R-MMU-LOWPERI's choice and the RP2040 image's identity.
