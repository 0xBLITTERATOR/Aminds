# Roadmap v2.2: covering note

**Status:** proposed and **APPROVED by Francesco 2026-11-16**. His words, as received: "Roadmap v2.2: «approvo» ; Q5, il font: a, disegnato da noi".

## What happened

On 2026-11-16 Francesco asked: "Vorrei avviare le attività per creare una interfaccia simil OSD per gestire il caricamento e la sostituzione dei floppy (sino a 4)."

Two research records were made the same day (Roadmap §6; no Gate, no `src/` change):
- `docs/research/osd_hal/findings.md` (branch `research-osd-hal`), the board side;
- `docs/research/osd_drives/findings.md` (branch `research-osd-drives`), external drives DF1–DF3.

Five questions were put to him. His answer, as received: **"Q1:a; Q2:a, Q3:a, Q4:a"**.

| question | his answer | meaning |
|---|---|---|
| Q1, where the work sits | a | a new milestone in a Roadmap revision (this document) |
| Q2, the four drives | a | the menu for DF0 alone first; external drives decided later, separately |
| Q3, the key | a | F12, sent by the RP2040 as a new packet type; the guest never sees it |
| Q4, the machine while the menu is open | a | it keeps running |
| Q5, the font | a ("a, disegnato da noi") | drawn by the project, its drawing recorded as provenance; no third-party font |

## Why a milestone, and why DF0 only

- **No milestone of v2.1 covers a menu.** Platform Input explicitly excluded external drives (v2.1 `:650-656`). SIMD Paths' objective is NEON.
- **Four drives would change what the Oracle compares.** On the host model, Kickstart 1.3 mounts a standard external drive. The new machine then fails the Oracle against today's Reference on all three titles. The Reference changes only "to correct a behaviour shown wrong" (Manifest v2.2 §2.3.1), and an added drive is not a correction. So the menu goes first, on the one drive the machine has, and the drives stay a separate decision. With Eon's two diskettes the menu is already enough.

## What v2.2 changes, and what it does not

- **Changes:** the banner and version lines, the revision entry, §7's diagram (one branch), §8's table (one row), §9B (one milestone description), and §12 (one clause: no device added).
- **Unchanged:** every other milestone, the Reference's rule and §14's completion criteria.
- **Not included:** video games. Francesco said they come after Eon; whether they need a milestone is a separate decision.

## Open questions for Francesco

1. ~~Approval of v2.2~~: approved 2026-11-16.
2. ~~Q5, the font~~: a.
3. **The active state file** (not yet answered). SIMD Paths stays open: R0561 is held, and R-SPEED-SPOOKY's closure is his. The proposal is that Disk Menu opens beside it with its own state file, `DISK_MENU_MILESTONE_STATE.md`. Release numbers continue in one sequence across both milestones. CLAUDE.md item 1 would then name two active files.
4. **The catalogue's 16-image limit** (`src/hal/rpi4/am_disk_select.h:49`, `AM_DISK_SELECT_MAX 16u`). No document gives a reason for it: neither the header nor R0479's release documents. It is a No Magic gap (§7.2). The menu's Gate 0 will state the bound from what the board's memory and the screen allow, and record the reason.
