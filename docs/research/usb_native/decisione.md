# Native USB research — Francesco's decision

**Date:** 2026-11-21.

**His words, as received**, in answer to the session's summary of `domande.md` (Q1-Q10, each with a recommended answer): **"tutte raccomandate"**.

Read against `domande.md`, the recommended answers are:

| Q | decided |
|---|---|
| Q1 | (a) Roadmap v2.3 with a new milestone beside SIMD Paths, its own state file, as Disk Menu. The Roadmap text itself is still to be drafted and approved by him. |
| Q2 | (a) ADR-0034 Amendment A2, a variant D (the Pi decodes HID on core 3 and emits the same event stream over a memory link); the packet contract stays binding. Its text is ratified at the first release's Gate 2. |
| Q3 | 3a yes: xHCI 1.2c, USB 2.0, HID 1.11 and HID Usage Tables 1.7 primary for the host-platform USB questions. 3b yes: Linux v6.12 and rpi-6.12.y, U-Boot v2026.10, Circle Step51.1.1 hypothesis-grade, only for the BCM2711 PCIe registers, tag `0x00030058` and the VL805 quirks; read and cited at a pinned commit, never copied, every fact confirmed on the board; counted as one witness on the PCIe. 3c yes: the Raspberry Pi documentation and rpi-eeprom vendor secondary (ADR-0060 S4 extended). 3d yes: the PCI configuration header a hypothesis confirmed on the board. |
| Q4 | (a) no Manifest amendment; the sources enter by ADR-0073 S0. |
| Q5 | (a) RP2040 or USB chosen at build time; the RP2040 the default until the acceptance release, then a rollback for one milestone, then removed by a release. |
| Q6 | (a) the same devices as today (HID devices read from their descriptor, plus the Competition Pro with its saved descriptor). |
| Q7 | (a) core 3 to the USB stack; R-PRES-CORE3 stays held and, if it fires, looks elsewhere. |
| Q8 | (a) the Caps Lock LED lit by SET_REPORT. |
| Q9 | (a) the shared modules moved to a common HAL folder, a small release of its own (a repository-structure change, his under §6.3, decided here). |
| Q10 | (a) six releases: P1 sources, design and the move (host only); P2 the board probe; P3 enumeration with the hub on core 3; P4 keyboard; P5 mouse and joystick (may merge into P4); P6 the default switch and acceptance. Opus at Gates 2-3 of P1-P3, Sonnet after. |

**When.** The session proposed it after *Eon* and the video-games decision (his order of 2026-11-15); he did not contradict it. The Roadmap v2.3 draft goes to him then. Register row: `R-USB-NATIVE` in `SIMD_PATHS_MILESTONE_STATE.md`.
