# R0463 — Gate 2 attempt 5: disposition of every finding

**The verdict.** Attempt 5 (`gate2_review_attempt5.md`) returned **PASS WITH
CONDITIONS**, with no blocking finding.
- It ran blind on Fable, a rule-14 deviation.
- ADR-0059 revision 7 applies every condition and minor. None changes a
  decision Francesco is asked to ratify.

**Verified by the session before acceptance:**
- **C-1.** The keyboard has never been exercised on hardware
  (`PLATFORM_INPUT_MILESTONE_STATE.md:35-40`).
- **C-3.** No SHA-256 code exists in the image. Only
  `src/hal/rpi4/CMakeLists.txt` computes a sha256, at configure time.
- **C-4.**
  - A starvation hold counts one `dma_hold_episodes` per episode
    (`am_pwm_dma_rpi4.c:454-464`).
  - ADR-0056 D7's re-initialisation is ratified (`0056:444-454`).
  - `am_audio_rpi4_init` resets `rs` and `d8.valid` (`am_audio_rpi4.c:310-311`).
  - The D8 block's own post-window hold is at `0056:1087-1092`.
- **C-5.** `FATFS.csize` and `FATFS.database` are public (`ff.h:159`,
  `:179`).
- **C-6.** Part A2, received after revision 6 was committed, contains *Host
  Control 2 Register (Cat.C Offset 03Eh)* and *1.8V Signaling Enable*.

**Sequencing.** No file of R0463 was edited while attempt 5 ran.

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied, option (a).** Boot 2's write comes from the working copy's `s/startup-sequence`, edited on the host with the pinned independent ADF tool. The further boot shows the file's content on the Workbench console. No input device and no test code are needed. A Register row covers the tool. |
| C-2 | **Applied.** Gate 1 decides the clocking from the Physical Layer's identification and default-speed rules and Part A2's Clock Control register; boot 1 only confirms. N is 1, safe by construction, and D7.6 measures. |
| C-3 | **Applied.** D9 declares the on-board SHA-256: written by Aminds from FIPS 180-4, host-tested against its published vectors, a permanent diagnostic, and not third-party code. A Register row covers it. |
| C-4 | **Applied.** (i) The stop's starvation hold is named as a designed post-window hold, of the same class as the D8 block's (`0056:1087-1092`). Its Register trigger now discriminates: an episode inside [prime, t = 60 s], or more than one per stop. (ii) The ring's recovery is **C-SW2**, a declared Platform Output convention: about 2 s at the controller's reach, pitch low by up to 2 %, 27.7 ms protection not in force until refilled. The figures are derived and measured at D7.6. (iii) Alternative (Q) now names ADR-0056 D7's ratified re-initialisation and gives its costs. |
| C-5 | **Applied.** The data-sector list is refused if it intersects the cluster holding the directory sector, computed from `database` and `csize`. The cross-linked chain into another file is a registered residual. Ratification item 2 is narrowed to "the sectors the FAT maps to that file". |
| C-6 | **Resolved by receipt.** D7.2 now cites Part A2's Host Control 2 register, received 2026-09-13. D1 records both documents as received. |
| C-7 | **Applied.** The walk seeks to `min(k × cluster bytes, size)`, so it never passes EOF. |
| C-8 | **Applied.** The Release Document's status is updated. Its Objective (two boots, load hash and persistence across a power cycle) agrees with D8. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** The attempt-3 disposition's C-3 row is corrected to 144 µs. |
| m-2 | **Applied.** The attempt-4 disposition says R0462's ADR draft is in the scratchpad, not the repository. |
| m-3 | **Applied.** The whitelist's directory sector is taken from the `FA_WRITE` object and must equal the `FA_READ` object's. |
| m-4 | **Applied.** Write-back runs from the t = 65 s status onward, never inside the t = 60 s callback. The Register row is aligned. |
| m-5 | **Applied.** Boot 1 prints its diagnostics "before its first write to the controller". |
| m-6 | **Applied.** The walk's k−1 relation is stated. |
| m-7 | **Applied.** The R0462 dependency row lists all six items. |
| m-8 | **Applied.** D5 states that the allocation residual is closed. ADR-0060's stale pointers are a Gate 5 errata row. |
| m-9 | **Applied.** Guard 5's error line covers `f_sync` and `f_close` failures. |

## Gate 3's model

**Opus**, per rule 13. If the quota gap still binds, the substitution is
recorded under rule 14.
