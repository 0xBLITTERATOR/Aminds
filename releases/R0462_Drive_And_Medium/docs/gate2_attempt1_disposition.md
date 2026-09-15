# R0462 — Gate 2 attempt 1 on ADR-0061: disposition of every finding

**The verdict.** Attempt 1 (`gate2_review_attempt1.md`, blind, Opus)
returned **FAIL** on ADR-0061 draft revision 2. Revision 3 carries the
repairs.

**What the session verified before accepting the findings:**

| finding | verified against |
|---|---|
| B-1 | M-6's ungated input path (`0031:147-152`) |
| B-3 | `am_chipset_reset` resetting every field (`am_chipset.c:396-406`, `:716-725`); its call on the RESET instruction (`am_machine.c:462-463`) |
| B-5 | the evidence lines `:296` and `:303` |

**Revision 3 rests on further verified facts:**
- `am_bus_reset` keeps its wiring pointers (`am_bus.c:362-402`), and
  `am_bus_init` zeroes the struct (`:355`).
- `am_memory.c` holds the bus (`am_memory.h:218`) and calls the sense-line
  refresh (`am_memory.c:591`).
- DRESB's three sources and the drive's response (`ahrm_disk_nodes.txt:580-589`).
- The ESYNC minimum of 5 CCK (`0024:86-92`).
- The keyboard model's A500 Hard Reset exclusion (`am_kbd_model.c:421`).
- The count of 14 `am_chipset_tick` test call sites in 6 files.

**Sequencing.** No R0462 file was edited while attempt 1 ran.

## Blocking

| id | disposition |
|---|---|
| **B-1** | **Moved to R0464, and answered there.** ADR-0031 Amendment A1 (proposed) decides admission, clearing, the length counter and slot sampling (`releases/R0464_Disk_Controller_FIFO/docs/research_gate0.md`, H-F1 to H-F4, C-F1). ADR-0061 revision 3 only calls the boundary A1 defines. |
| **B-2** | **Moved to R0464, and answered there.** The write serializer starts after the first fetch, fetches are capped, and DSKBLK comes at the last take (H-F5, C-F2). Revision 3's D4.1 records nothing when the output returns no word. |
| **B-3** | **Repaired by relocation.** Drive state moves to `am_drive_t` on `am_bus_t`, following the `external_ipl` precedent. D3.2 maps the entries: power-up; `am_machine_reset` restores power-up posture after decoding a dirty track; the RESET instruction turns only the motor off (DRESB, `:584-589`). The keyboard hard reset is a Register row, since the A500 is excluded in the model. The pointer survives `am_bus_reset` and is cleared by `am_bus_init` (D1.6). ADR-0023 D6 is **not** amended. Alternative (B) records the change. |
| **B-4** | **Repaired.** R0464 is opened for the FIFO and the ADR-0031 amendment. ADR-0061 depends on it, and R0464 is integrated first (Status, Consequences, alternative H). |
| **B-5** | **Subject moved.** The two anchors belonged to the G5 rows, which now live in R0464's record, where they are cited at `:296` and `:303` via `fifo_rules_emulators.txt`. |

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** D1.4 engages ADR-0016 B1: a removable medium is not machine memory, it survives reset and it is swapped; snapshot scope is machine + medium. |
| C-2 | **Applied.** D7.1(e) uses the existing helpers, which exclude wiring pointers (ADR-0015 D8), extended to `am_drive_t`, plus a separate media comparison. D2.1 zero-fills the PAL tail. |
| C-3 | **Applied.** D5.2 decodes at every end of a write, including aborts, RESET, machine reset, deselect, motor-off and eject. |
| C-4 | **Applied.** D2.1 adds the track identity; D5.3 applies only sectors wholly inside the written span and excludes straddling remnants from C-DM8's count. |
| C-5 | **Applied.** G1–G4, I-DM3 and I-DM4 stay open under Platform Input with hardware triggers; a GO does not discharge them. node015C's wording is I-DM3. |
| C-6 | **Applied.** D7.3 and D7.4 use ADR-0059 D8's startup-sequence method. |
| C-7 | **Moved to R0464.** A1.2 item 6 covers the ADR-0036 D6 consequence, and H-F7 covers `dsk_dat`'s update point. |
| C-8 | **Applied.** D3.3 disposes of ADR-0055 E2 (the per-CCK tick exists for rotation) and E3 (not taken, alternative G). A step pulse cannot fall inside one CCK: ESYNC is at least 5 CCK. C-DM11 covers SEL0\* and PB7 in one write. |
| C-9 | **Applied.** D2.2 synthesises only at a word boundary, with DF0 selected, the motor on and a medium present. D4.3 has Gate 4 measure the worst case per step. |
| C-10 | **Applied.** New Register rows cover PB2 non-inversion, the wrap clock bit (C-DM12), INDEX without a medium (I-DM4), the DIRB wording, the exclusive-writer rule (D6), C-DK2 with and without a medium, and node0132 pinned. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** "14 test call sites in 6 files" (D4.1, alternative F). |
| m-2 | **Applied.** It is the basis of alternative (B)'s correction. |
| m-3 | **Applied.** D1.5 argues against `am_machine_t` on its own grounds; the reset argument is D3.1's, against the chipset. |
| m-4 | **Subject moved to R0464** (C-F1). |
| m-5 | **Applied.** "set means CHNG\* low" (D3.1). |
| m-6 | **Applied.** D5.4 gives the full signature and return type. |
| m-7 | **Applied.** The D7.1(b) swap test serves as I-DM1's trigger. |
| m-8 | **Applied.** D4.1 places the drive tick inside the `CHIP` bucket, with the drive's share measured separately at Gate 4. |
| m-9 | **Applied.** The decisions list gains D3.1–D3.2's reset mapping, with its alternative and cost. The split to R0464 is Francesco's standing rule, recorded in Status. |

## Gate 3 model

**Opus**, for both R0462 and R0464.
