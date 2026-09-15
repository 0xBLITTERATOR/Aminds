# R0462 — Gate 2 attempt 4 on ADR-0061: disposition of every finding

**The verdict.** Attempt 4 (`gate2_review_attempt4.md`, blind, Opus) returned
**FAIL** on revision 5: two blockers, four conditions, seven minors. Every
attempt-3 blocker was confirmed repaired. Revision 6 carries the repairs.

**Pattern recorded.** Both blockers are in text revision 5 itself added (an
emulator characterisation broader than the code, and a criterion naming an
instrument that cannot run it). Revision 6 therefore states emulator
behaviour per case with anchors, and ties the criterion to an instrument that
exists in the Kickstart image.

**What the session verified before accepting the findings:**

| finding | verified against |
|---|---|
| A4-B1 | WinUAE `disk.cpp:4209-4217` (`disk_doupdate_read_reallynothing`, `word |= (state ? 1 : 0)`, then `doreaddma`), `:4299`, `:4310-4314` (`if (!isempty)`), `:1028`; vAmiga `FloppyDrive.cpp:799` (`if (!disk) return 0xFF`), `:811-812` (rotate only `if (motor)`), sha256 `e30a593b…` |
| A4-B2 | `src/hal/rpi4/CMakeLists.txt:199-200`, `:236-241` (Kickstart image refuses `AMINDS_ENGINE_PROFILE`); `main.c:895-907` (`am_audio_rpi4_field_lead`); `am_audio_rs_window.h:66` (`lead_min5_us`) |
| A4-C1 | A1 revision 5's own rules (the re-arm clears `dsk_wstarted`); A1's attempt 5 found the same (its C-1) |
| A4-C4 | `am_chipset.c:3273` (`sel0 ? 0x3Cu : 0x38u`); `tests/machine/test_disk_sense.c:384` expects `$38` |
| m-3 | `tests/check_disk_sense_structure.sh` clause (2) checks `am_cia_port_a_input_bits`; clause (3) counts references |
| m-4 | `ahrm_disk_nodes.txt:469`, node0110 *"External Disk Interface Specification"* |

## Blocking

| id | disposition |
|---|---|
| **A4-B1** | **Repaired.** D4.3 gives a per-case table (deselected / motor off / empty) with anchors for both emulators, states that for a deselected DF0 both give zero words and complete a non-sync read, names the admission (ADR-0027 A1.6(2), Paula-side behaviour; ADR-0060 S6 does not cover drive mechanics), and rests I-DM5 on §6.5 and the absence of a source, not on non-determinism. Alternatives K and M, the hypothesis row, the Register row and Decision 4 are rewritten to match. |
| **A4-B2** | **Repaired.** The worst-case criterion is now the smallest paced field lead ≥ 0 (`am_audio_rpi4_field_lead`, `lead_min5_us`) over every paced field of the board boot and write workloads (D7.4), in the same session as RTF-3; why `AMINDS_ENGINE_PROFILE` cannot serve is stated; Gate 1 confirms the window covers the disk workload. Register and Decision 6 follow. |

## Conditions

| id | disposition |
|---|---|
| A4-C1 | **Applied.** D5.2 bullet 1 lists a re-arm's pre-start gap as a run end; bullet 2 says a write re-armed as a write ends a run only through that gap. D7.1(d) expects both outcomes. New Register row for positions passed over while nothing is presented. A1 revision 6 says the same (its C-1). |
| A4-C2 | **Applied.** D5.1 records `wspan_last`; the seam is the edge after it, whatever ended the run. |
| A4-C3 | **Applied.** The fallback constraints now require each event's pin levels in order (not a flag), a named chipset query, no chipset→drive call, and leave what replaces the per-CCK call to the amendment. |
| A4-C4 | **Applied.** With no drive, `am_bus_drive_sense_bits` returns `$38` (ADR-0055 D2's DF0 row, today's value); ADR-0055 D5's cases are re-derived with each changed assertion listed (`$28` at cylinder 0). |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** A1 labels corrected; D4.2 also cites the rev 5 re-arm result. |
| m-2 | **Applied.** D3.1 no longer says "through `bus->drive`". |
| m-3 | **Applied.** Consequences name clause (2)'s changed value argument; clause (3) is unaffected. |
| m-4 | **Applied.** C-DM14 notes node0110 is itself the external-drive specification. |
| m-5 | **Applied.** D5.4 says `generation` = 0 carries no meaning; R0463 reads the ejected medium's own field (`0059:567`: no swap today). |
| m-6 | **Applied.** Decision 2's cost lists the bus entries and the `enter_one_cck` call. |
| m-7 | **Applied.** Alternative M's cost is extending A1's clock to reads. |

## Gate 3 model

**Opus**, for both R0462 and R0464.
