# R0463 — Gate 2 Architecture Review, attempt 5 (blind), ADR-0059 revision 6

- **Recorded as received.** This is the `gate-architecture-review` subagent's
  review of 2026-09-13, reproduced faithfully. Every finding, citation and
  verdict is kept.
- **Model: a rule-14 deviation, recorded.** The review ran on **Fable 5.1**,
  not on the policy's Opus, because the Opus subagent quota was exhausted
  until 2026-09-15. The substitution is to a more capable model.
- **Settings in force, as read:**
  - `.claude/settings.json`: `permissions` only;
  - `~/.claude/settings.json`: `model: claude-fable-5-1[1m]`, with no
    effort or fallback key.

**What was reviewed:** `docs/adr/0059-sd-storage-path.md` at `5758c4c2`, via
`git show`. Nothing in the repository was edited.

**How:**

- Every file:line was opened at that commit.
- FatFs was re-fetched, and all three hashes match ADR-0060 S2. Patches 1 and
  2 were applied after CRLF normalisation, and the resulting `ff.c` matches
  its pin, `3c30280f…`.
- The six vendor dts files were re-fetched at `bba53a11`; all are
  byte-identical to the corpus.
- The Physical Layer Simplified Specification 9.10 was read locally, for
  D7.2 only.

## Verdict: PASS WITH CONDITIONS

Recommended to Francesco; not a gate-pass.

- **Blockers:** both attempt-4 blockers are genuinely repaired, and no
  citation fails to carry its claim.
- **Conditions:** eight. C-1 and C-2 are defects in the ADR's own
  pre-declared evidence and must be applied in revision 7, before
  ratification. None changes a decision Francesco is asked to ratify.
- **Nothing goes back** to Gate 0 or to ADR-0060.

## 1. Attempt-4 findings: claimed repair against the actual text

- **B-1: repaired.**
  - D3 `:189-198`.
  - `0046:176-182` is exactly the amended paragraph, and `0056:435-436`
    reads "ADR-0046 D5's conservative 144 µs rule".
  - D7.6 checks against 144 µs.
  - One part is not applied: the attempt-3 disposition's C-3 row still says
    "≈ 577 µs" (m-1).
- **B-2: repaired and verified against the code** (section 3).
  - `ff.c:4045-4046`, `:4049-4053`, `:4642` and `:4685-4686`, and
    `ff.h:223` and `:226`, are all exact.
  - `FF_USE_FASTSEEK` is 0 upstream (`ffconf.h:37`).
- **C-1: applied.** No read of this file passes through `fp->buf`.
- **C-2 and C-6: applied** (the subject was removed).
- **C-3: applied.** One ambiguity remains (m-3).
- **C-4: applied.** ADR-0060's short-chain residual is closed in substance,
  but the ADR does not say so (m-8).
- **C-5: applied.** The disposition's claim that R0462's draft ADR carries a
  `generation` counter cannot be verified in the repository (m-2).
- **C-7 and C-8: applied.** `dts:416-418` is exact.
- **C-9: applied in form, incomplete in substance** (C-4 below). `guest.c:875`,
  `:906` and `:914`, and `main.c:1012`, are exact. "Not split" is correct.
- **C-10: applied in text, not executable as declared** (C-1 below).
- **C-11: applied.** One row is under-scoped (m-9).
- **m-1 to m-7: applied.**

**Every other citation is exact:**

- `mmu.h:47`, with `mmu.c:113-121` mapping everything at or above it as
  Device;
- `am_fb_rpi4.c:118`, `:148-166`, `:168-199` and `:807`;
- `uart0.c:100`;
- `main.c:816-821`, `:820`, `:945-955`, `:1529` and `:1533`;
- `am_audio_rpi4.c:25-26`, `:576-599` and `:780`;
- `guest.c:768`, `:776`, `:778`, `:783-817`, `:818` and `:904`;
- `am_memory.c:113` and `:134`;
- `ff.c:3592`, `:1560` and `:4211`;
- `bcm2711-rpi-4-b.dts:24-36` and `:189-192`, and `bcm2711-rpi-ds.dtsi:353-355`;
- `0008:65-68`;
- `check_rpi4_boot_image.sh:170-199` and `CMakeLists.txt:1140-1150`;
- CONV-SD1's four elements, verbatim in
  `sources/vendor_firmware_tags_and_emmc2_driver.txt:153-205`.

## 2. BLOCKING

None.

## 3. What was checked adversarially on B-2, and holds

- **Whole-cluster direct reads.**
  - With `btr` set to one cluster, `f_read` reads the whole cluster in one
    direct `disk_read` into `rbuff` (`:4048-4053`).
  - 901,120 bytes is sector-aligned, so the partial-sector path (`fp->buf`,
    `:4067-4089`) is never entered.
  - The dirty-copy branch (`:4061`) needs `FA_DIRTY`, which a file opened
    `FA_READ` never has.
  - A partial last cluster, which occurs only at 32 KB and 64 KB clusters,
    is still a single direct read, because `btr` is clipped to what remains
    (`:4024`).
- **The recorded sequence.**
  - After each `f_read`, `fp->clust` is the cluster just read (`:4043`).
  - The duplicate check is bounded, and complete for this purpose: a cycle
    beyond the file's length is never followed.
- **Where short chains and bad-cluster marks are refused.** `get_fat` returns
  a value at or above `n_fatent`, `clst2sect` returns 0, and `f_read` then
  fails with `FR_INT_ERR` at `:4045-4046`, as the ADR cites.
- **Guard 1's walk.**
  - Each seek is clipped at `:4642`, and sequential seeks follow one link
    each (`:4650-4653`), range-checked at `:4684-4685`.
  - No data sector is read (`:4703`).
  - A seek to `k × bcs` leaves `fp->clust` on cluster **k−1**, so walking
    k = 1..n gives the load's sequence (m-6).
  - A cycle shows up as a difference; an early end-of-chain aborts.
  - Re-mount and the `FA_READ` open and close write nothing.
- **The whitelist is complete.**
  - `f_write` makes only direct data `disk_write` calls (`:4160`).
  - `f_sync` writes the one directory sector (`:4275-4285`, `:1060-1076`).
  - FSInfo is written only when `fsi_flag == 1` (`:1122`), which only
    allocation sets.
  - The second-FAT mirror is written only for a FAT-region window (`:1070`).
  - No FAT write happens: `create_chain` returns at `:1560` for every link
    guard 1 has proven.

## 4. CONDITIONS

**C-1. Boot 2 cannot be executed as pre-declared.**

- **The problem.** Saving a file from the Shell needs a keyboard and a mouse
  on the target.
  - The keyboard has never been exercised on hardware
    (`PLATFORM_INPUT_MILESTONE_STATE.md:35-40`: `present=false`,
    `events=0`).
  - The mouse HAL path is not open.
  - D10 declares neither dependency.
- **Fix (a), the smaller correct change.** The guest write comes from the
  working copy's own `s/startup-sequence`, edited on the host with the
  pinned independent ADF tool that Gate 1 chooses.
- **Fix (b).** Add the keyboard and mouse releases as dependencies of boot 2.
- **Also:** the Release Document's Objective and D8 must agree.

**C-2. Two sequencing circularities.**

- **The problem.** D2 has Gate 1 decide re-clocking "from boot 1's as-found
  dump", and D3 has "Gate 1 set N from the measured time per block". Boot 1
  comes after Gate 3.
- **Fix:**
  - Gate 1 decides the clock from the specifications' identification and
    default-speed rules, and D7.1 confirms it.
  - N is safe by construction before any measurement: the hook runs inside
    every status poll, including the buffer-ready poll, with N = 1 until
    D7.6 measures.
  - A diagnostic boot before Gate 1 would be an intermediate configuration,
    which must be disclosed.

**C-3. An on-board SHA-256 enters the image undisclosed.**

- **The problem.** No SHA-256 exists in the target image today.
  `guest.c:757` prints a configure-time string (`CMakeLists.txt:320`).
- **Fix:** D9 names the SHA-256 code:
  - written by Aminds from FIPS 180-4, recorded as an additional source;
  - host-tested against the published test vectors;
  - a permanent diagnostic;
  - **not** a second third-party admission.

**C-4. The DMA-path audio resume is under-stated.**

- **(i) The Register trigger fires by construction.**
  - Every stop produces at least one counted `dma_hold_episodes`
    (`am_pwm_dma_rpi4.c:454-464`), so the Register row's trigger fires on
    every write-back.
  - Fix: state that a stop's hold is a designed post-window hold, of the
    same class as A2.2(1)'s D8-block hold (`0056:1088-1092`). Give the row a
    trigger that discriminates.
- **(ii) Recovery from an empty queue is the ramp ADR-0056 D3 rejected at
  stage start.**
  - ADR-0056 D3 says: *"Without it, the queue can grow only at the
    controller's reach (±2 %) … f = 3 in the first 2 s and f = 5 up to
    ≈ 4 s"*.
  - At that rate the queue takes about 2 s to reach `TARGET_FILL`, and the
    27.7 ms protection is not in force meanwhile.
  - The pitch goes **down** 2 %.
  - Fix: classify this as a Platform Output convention, with the figures,
    the direction, and an owner reconciled with the Platform Output rows.
- **(iii) Alternative (Q) is wrongly described.** It calls re-priming "not a
  ratified procedure", but D7's re-initialisation is ratified
  (`0056:444-454`).
  - Fix: name D7's re-initialisation as the alternative rejected, with the
    reason: it resets the `rs` window and `d8.valid`
    (`am_audio_rpi4.c:310-311`), holds a mid-level output for ≈ 42 ms, and
    reruns the self-tests.

**C-5. The cross-linked chain is an undeclared residual.**

- **The problem.** A FAT chain cross-linked into another file's or a
  directory's clusters passes every guard, and the write-back would
  overwrite them.
- **Fix:**
  - add a Register row;
  - narrow ratification item 2 to "except the sectors the FAT maps to the
    file";
  - refuse a whitelist that intersects the cluster holding `fp->dir_sect`,
    computable from `FATFS`'s public `csize` and `database` (`ff.h:159`,
    `:179`).

**C-6. D7.2 cites the Host Controller Simplified Specification before it was
received.**

- **The problem.** Part A2 was not received at `5758c4c2`, and the received
  Physical Layer specification has no "Signaling Enable" or "Host
  Control 2".
- **Fix:** mark D7.2 as pending Part A2's receipt, to be decided at Gate 1.

**C-7. Guard 1 contradicts D4 and S3.7 at 32 KB and 64 KB clusters.**

- **The problem.** The last seek, to `n × bcs`, goes past EOF and relies on
  the clip.
- **Fix:** the last seek target is `min(k × bcs, size)`.

**C-8. The Active Release Document is stale.**

- **The problem.** `R0463_SD_Storage_Path.md:48-49` still says "revision 5 …
  Gate 2 attempt 4 is next".
- **Fix:** amend it before ratification, together with C-1.

## 5. MINOR

- **m-1.** `gate2_attempt3_disposition.md:33` still reads "≈ 577 µs".
- **m-2.** The attempt-4 disposition cites R0462's draft ADR, which is not in
  the repository.
- **m-3.** Take the whitelist's directory sector from the `FA_WRITE` object,
  or compare both objects'.
- **m-4.** For the write-back, say whether it runs inside the t = 60 s
  callback after the D8 print, or from t = 65 s.
- **m-5.** Boot 1 should print its diagnostics "before the first write", not
  "before touching the controller".
- **m-6.** State the walk's k−1 relation.
- **m-7.** The Register row for R0462's dependencies omits writes-quiet,
  eject/insert and the decoder.
- **m-8.** Say that guard 1 plus `f_read`'s refusal close ADR-0060's
  "allocate" residual. ADR-0060's pointers to "ADR-0059 revision 5" are
  stale, for the Gate 5 errata.
- **m-9.** Guard 5's error line also covers `f_sync` and `f_close` failures.

## 6. Architecture assessment

- **What is genuinely new:**
  - the first HAL storage path;
  - the first write to the medium the image boots from;
  - the first third-party code in the image, decided by ADR-0060;
  - the first deliberate stop of machine time.
- **Priority order (§7.3):**
  - *Historical fidelity:* the guest cannot observe a stop, and the
    departure from the real-speed ruling is disclosed, bounded and given a
    trigger.
  - *Architectural correctness:* storage is a HAL responsibility (§14.4),
    `src/machine/` is untouched, the medium owns the bytes (§15.6), and the
    storage code is hosted-testable (§16.2). The couplings to audio and to
    the governor are explicit (§16.3).
  - *Maintainability:* FatFs is pinned behind an Aminds-owned seam.
  - *Reproducibility:* FatFs is deterministic, and write-back happens only
    on change.
  - *Performance:* PIO is acceptable inside a stop.
- **ADR required:** yes. No amendment to ADR-0008, ADR-0046, ADR-0055 or
  ADR-0056 is needed, provided C-4 is stated as a convention.
- **What goes backward:** C-1 and C-8 go to the Release Document.

## 7. What is right and should survive

**Blockers repaired on the code.** Both blockers are repaired on the code,
not only on the text. The load-as-guard design, the bounded walk and the
whitelist match `ff.c` line for line.

**The rest of the design holds:**

- the load placement;
- the D8 window kept clean;
- resume by `gov_prime()` alone, and alternative (N)'s reasons;
- D9's placement, on `0008:73-75`;
- CONV-SD1's derivation;
- the HYP/CONV classification;
- the two-boot pair, with a host-OS read and a power cycle;
- the serialisation after R0462's Gate 3.

**Consistency with ADR-0060.** The ADR is consistent with ratified ADR-0060
apart from m-8 and C-7.

## 8. Gate 3 model

**Opus**, per rule 13. `gate-deep-investigation` (Fable) is reserved for
D7.1 or a refuted hypothesis. If the Opus quota gap binds, record the
substitution under rule 14.
