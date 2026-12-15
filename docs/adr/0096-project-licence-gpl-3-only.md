# ADR-0096 - The project licence: GNU GPL version 3 only

Status: **DECIDED 2026-12-15** by Francesco (Manifest 1.9.1 reserves the licence to the maintainer).
Number: 0096 is the next free (docs/adr ended at 0095 on main f8a5776c).
Record: docs/decisions/2026-12-15_licenza/ (domanda_draft.txt, domanda_check.txt, domanda_corretta.txt, risposte.txt).

## Decision

Aminds' own source code and documentation are distributed under the GNU General Public License, version 3 only (SPDX `GPL-3.0-only`), Copyright (C) 2026 0xBLITTERATOR.

His words, verbatim: "Aminds è rilasciato in GPL ultima versione disponibile"; then "virsion 3 only"; then, to the questions put: "a: nella v2.2 (Recommended)" (recorded in place in Manifest v2.2, 1.9.1), "a: no, solo LICENSE (Recommended)" (no per-file headers), "c: 0xBLITTERATOR" (the copyright holder's name).

## What it consists of

- `LICENSE`: the GPL version 3 text, verbatim (Debian's /usr/share/common-licenses/GPL-3, sha256 3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986).
- `NOTICE`: the copyright line, the "version 3 only" notice, the third-party exceptions, the Kickstart boundary.
- `README.md` License section, Manifest v2.2 1.9.1, `docs/aminds_1_0.md`, `STANDING_REGISTER_STATE.md`, `CLAUDE.md` item 1 updated.
- No source file is touched (no SPDX headers, his "a"): the Frozen Reference (`reference/`, pinned by MANIFEST.sha256) and the frozen release trees stay byte-equal.

## Consequences

- "Only": a future GPL version applies to Aminds only by a new decision of his.
- Third-party code keeps its own licence, both compatible with GPL-3.0: FatFs (ChaN, 1-clause BSD-style, `third_party/fatfs/`) and the MCL68 suite (Ted Fried, MIT, `tests/mcl68/`). TinyUSB and the Pico SDK are not in the repository. Code from Musashi, WinUAE, vAmiga, Emu68, Circle and Linux is cited, never copied (domanda_check.txt P3); the reference policies stand unchanged.
- The legal boundary (Manifest 1.9) is unchanged: Kickstart ROMs and diskettes are the user's own; a built image containing a Kickstart ROM is never handed out.
- The GitHub repository is private (the remote answers git; the public API answers 404). The licence binds whoever receives the code; publishing is a separate step, his. Before publishing, the material in the repository that is not ours would want a check (domanda_check.txt P5: 23 copied manual pages under releases/R0529_Disk_Swap_Amiga_Time/docs/gate0_scratch/nodes/, docs/A500_R6 Glossary 1989.pdf, about 156 image files some of which are frames of third-party titles, the git history); not started.
