# R0577 - Native USB Input P6: the default switch and the acceptance (USB becomes the shipped input; two images)

**Status (2026-12-01): Gate 0 DONE on the host, questions to him pending.** Branch `r0577-gate0` from `main` 68bfb0a5 (R0576 FROZEN 2026-12-01). Research `docs/gate0_research.md`; the host probe of the pair `docs/gate0/pair_probe/`; round-1 questions `docs/gate0/domande.md` (five, in Italian, positive form) with the author's check `docs/gate0/question_check_gate0.txt` (a fresh-session check is owed). No `src/` change, nothing built for delivery, nothing on the board.

**Milestone:** *Native USB Input* (`NATIVE_USB_INPUT_MILESTONE_STATE.md`, row P6). The release number is the next in the one sequence (R0577 was unused: `releases/`, the state files and `git log --all` checked).

## What it is
His "a" of 2026-11-28: the shipped image switches to USB and an RP2040-input image is built and delivered beside it at every freeze from P6 on (one input source per image). It carries the acceptance (Roadmap v2.4:439-446) and what R0573 deferred to it: his D2 a (the pair USB + drives DF1-DF3) and D3 a (the board Oracle with the USB keyboard). R-MMU-LOWPERI names P6 as owner.

## Findings that shape it (research sections)
- The shipped image F (854bb47b...) has no USB option; every USB image so far was drive-less because AMINDS_USB_HOST is a deny term of the drives' default and R0572-1 refuses the pair (1.3).
- [PROBE] the pair builds from unmodified sources with R0572-1 removed in a scratch copy; check_cck_structure strict PASS, the worker scan 23 PASS, the boot-image check 43 PASS; 1,132,404 bytes (3.1).
- The board-hash image with the USB host and no flip core exists nowhere; configuring it stops at R0568-2; it needs an amendment of ADR-0090 D2.2 and U1 (3.3).
- Rule L on drive-less USB images: minimum before the menu -1,888 / -2,066 / -1,965 us (R0573 / R0574 / R0576), against -5,000; the shipped F -1,805 / -1,795; the pair is unread (5).
- The RP2040 image can be byte-identical to kernel8-r0575-shipped.img if P6 changes nothing common (2.3), which the choice on R-MMU-LOWPERI decides.

## Gates
| Gate | what | state |
|---|---|---|
| 0 | facts, host probe, questions | DONE 2026-12-01; his answers pending |
| 1 | specification; ADR-0090 A6 (D2.2, U1, the hash image with the host), the drives' computed default (ADR-0091), ADR-0086's R-XD-USBXD, the defaults and their checks; the sitting plan and run sheet | not started |
| 2 | blind review (Opus), his ratification | not started |
| 3 | tests then code, host (T-ID re-pinned; the pair; the hash image with USB; the two images) | not started |
| 4 | the sitting, his alone: the shipped pair, the hash image with USB, (his choices) | not started |
| 5 | freeze, merge, delivery of the two images | not started |

## Model
**Decision (rule 10, once, at Gate 0): ESCALATE per rule 13 - Gates 2 and 3 on Opus 5.5; Gates 0, 1, 5 on Sonnet 5.5.** Why: the milestone's policy gives P6 to Sonnet "unless Gate 0 finds new architecture or state", and it finds it in one place: the board-hash image with the USB host and no flip core (research section 3.3; R0573 KB-3.4: "a configuration that exists nowhere"), which amends ADR-0090 D2.2 and U1 and needs a justification that a live core 3 does not perturb the hash. The rest reuses the pattern of R0573-R0576. Not Fable. Recorded deviation if Opus cannot be arranged, never a stop.

## Dependencies and regions
No unfrozen artifact is built on; a singleton release. Declared regions (expected): research section 9.

## Risks
P6-1 rule L on the pair (unread). P6-2 the hash image with a live core 3 (HK10, unread; the Oracle may FAIL). P6-3 a post-P6 default breaking every recipe that relied on "default = RP2040" (hash and research images; deny terms). P6-4 the identity pins and the frozen view (research 6). P6-5 R-MMU-LOWPERI's choice and the RP2040 image's identity.
