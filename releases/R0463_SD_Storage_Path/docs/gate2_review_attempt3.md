# R0463 — Gate 2 Architecture Review, attempt 3 (BLIND)

**Model and effort in force:** Opus 5 (`claude-opus-5`), the
`gate-architecture-review` subagent's frontmatter default. The Machine
Timing design-phase override does not apply: that phase closed on
2026-08-24, and R0463 belongs to Platform Input. So no Fable substitution
was attempted and no fallback was observed.

Settings were read, not assumed:
- `.claude/settings.json` has a `permissions` block and no `model`,
  `fallbackModel` or effort key.
- `~/.claude/settings.json` has `"model": "claude-fable-5-1[1m]"` (a
  session-level choice that does not govern this subagent), and no
  `effortLevel` or `fallbackModel` key.

**Reviewed:** `docs/adr/0059-sd-storage-path.md`, PROPOSED revision 4,
commit `e9e58976`, with the tree clean. Also reviewed:
- `R0463_SD_Storage_Path.md`;
- `docs/research_gate0.md`, including its attempt-1 and attempt-2
  corrections;
- both disposition files and both earlier reviews;
- all eight files in `docs/sources/`.

**Method. No "Applied" or "Repaired" was accepted on its word.**
- **Hashes.** I computed the sha256 of all 16 vendor files in the
  scratchpad `ev2/`, of the `ev/` fetches, of `fatgen103.doc` and of the
  BCM2711 PDF, and compared each with its pin.
- **Verbatim blocks.** Every "verbatim" block in
  `vendor_corpus_single_commit.txt` was checked programmatically as an
  exact substring of its source file. Every quotation in D1.3 and D5 was
  checked against `fatgen103.txt`, with newlines flattened per A-iv-ter.
- **Code and ADR citations.** Every one was opened at the cited line.
- **One extra fetch.** I fetched the one include the record left
  unsearched, `bcm270x-rpi.dtsi`, at `bba53a11` into the scratchpad only
  (sha256 `9982ce55fb90fc9a…`). It is not committed.
- **Nothing else was modified.**

**Verdict up front: FAIL.**
- **The four attempt-2 blockers.** Three are genuinely repaired in what
  they were about. The fourth (B-4) is repaired as to ownership, but its
  placement argument now rests on a misreading of ADR-0008.
- **Revision 4's own repairs introduced defects of the classes the
  project treats as blocking.** Four are new:
  - **B-1:** Alternative (C) rejects SDHOST with a quotation about a
    different controller.
  - **B-2:** D1.5 (iii)'s "sourced check on every card" cuts the
    BPB_HiddSec quotation just before the sentence that undoes the check.
    That check was attempt 2's own suggestion, and this review says so.
  - **B-3:** D9 cites ADR-0008 as reserving `include/aminds/hal/` "for
    exactly this". ADR-0008's own in-place annotations record that
    reservation's interface as fully discharged, for a different kind of
    consumer.
  - **B-4:** D1.3's recommended option (b) is described as "not
    depending on a legal determination". Meanwhile D4, D5 and D1.5 (iii)
    still rest on the Microsoft document, and that description is itself
    a characterisation the ADR says it does not make.

The engineering direction is still right. Every repair is textual or
local to the design.

---

## 1. What is genuinely new (not re-litigated)

1. **The HAL's first storage subsystem**, one of the "storage
   interfaces" named in Manifest §14.4, and its first header meant for
   HAL-stage consumers only (D9).
2. **The first run-time write to the medium the board boots from**
   (D5).
3. **The first peripheral whose register interface comes from no source
   in §4.3.1's normative list.** HYP-SD1 and CONV-SD1 cover it.
4. **The first deliberate suspension of machine time for host work**
   (D3, C-SW1). The resume procedure touches the governor and the
   ADR-0056 instruments.
5. **Four evidence decisions for Francesco:** D1.0 route, D1.1–1.2,
   D1.3, D1.5.
6. **No new CPU state and no new machine state.** `src/machine/` is
   untouched. New obligations land on R0462 (D10).

---

## 2. Attempt-2 findings: claimed repair against the actual text

### Blocking

| id | verdict |
|---|---|
| **B-1** (stage order) | **REPAIRED.** Every line checked on the code, all accurate:<br>• `main.c:1322` is R0436's `am_fb_rpi4_init`.<br>• `:1529` is `am_fb_rpi4_set_wait_hook(audio_drain_cb…)` and `:1533` is `uart0_set_wait_hook`, inside the R0438 stage (banner `:1500`).<br>• `:1721` is the LISTEN init, and `:1800` is the MUSIC init under `#ifndef AMINDS_NO_MUSIC` (`:1798`).<br>• `:1852` is `#ifdef AMINDS_KICKSTART` and `:1864` is the stage's device init.<br>• The guards (`:1697`…`:2164`) exclude none of these stages from the Kickstart image.<br>The load is now a stop point, and Alternative (L) records the other option. **But** the new placement has an unstated coupling (C-1). |
| **B-2** (drain cadence) | **REPAIRED.** `mbox_call` (`am_fb_rpi4.c:168-199`) calls the hook inside both status polls (`:177-181`, `:186-190`). `fb_clean_lines` (`:148-166`) calls it every 1,024 lines (`:157-163`); its comment is at `:140-141`. |
| **B-3** (agreement) | **REPAIRED as to the quotations.** 1(a), 1(b), the lead sentence of 1(e), 2(b) and 5 are exact against `microsoft_fat32_spec_identity_and_agreement.txt:59` and `fatgen103.txt` (`b17d66c7…` **matches**). 1(b)'s ellipsis is fair. The consequence is correctly drawn, and the disclosure is repeated. The recommendation that replaced the old summary is **B-4**. The 1(e) paraphrase has a small inaccuracy (m-2). |
| **B-4** (D9) | **Ownership: REPAIRED.** One owner, the medium (R0462), and the driver owns no image bytes; but see C-11. **Host implementation purpose: REPAIRED.** **Precedent statement: REPAIRED** (the sinks are in `include/aminds/`). **Placement: new defect, B-3.** |

### Conditions and minors

- **C-1: applied.** CONV-SD1 is split out, and "abstention" is named
  correctly. The same defect survives in HYP-SD5 and half of HYP-SD4
  (C-7).
- **C-2: applied.** HYP-SD3/4/5 are tabled.
- **C-3: applied.** The withdrawal is stated. The `what_is_config_txt`
  sentence is exact (`e42b112f…` **matches**).
- **C-4: applied.** Its option (iii) is **B-2**. This review's
  predecessor proposed that check without reading the rest of the
  field's definition, and the ADR adopted it the same way.
- **C-5: applied** (D1.0). The consequence of declining D1.1/D1.2 is
  missing (C-10).
- **C-6: applied** (FAT32 guards). Both FAT quotes are exact
  (`fatgen103.txt`: *"on a FAT32 volume RootDirSectors is always 0"*;
  *"For FAT32, the root directory can be of variable size and is a
  cluster chain, just like any other directory is"*). The guards are
  still incomplete (C-5).
- **C-7: applied.** The write-path host acceptance is pre-declared. Its
  independence is not (C-6).
- **C-8: applied.** Hold is stated per ADR-0046 R1. The resume procedure
  now over-commits (C-2).
- **C-9: applied.** The reason, the departure and three triggers that
  can fire. `kbd_ingest_loop` is called only at `main.c:2428`, in the
  R0422 stage (`:2417`).
- **C-10: applied in part** (C-12).
- **C-11: applied.**
- **C-12: applied.** A duplicated heading was introduced (m-5).
- **C-13: applied** (D10). One consequence is unstated: R0463's own
  acceptance needs R0462 (C-4).
- **C-14: applied.**
  - Hashes: all 16 pins in `vendor_corpus_single_commit.txt:11-26`
    **match** the scratchpad files.
  - Earlier pins: the two earlier pins attempt 2 could not verify
    (`rpi_devicetree_emmc2.txt:14-22`: `d4794cf5…`, `8c142f97…`) equal
    the files at `bba53a11`. That closes attempt 2's stated limit.
  - Dispositions: every per-file line list reproduces.
  - Verbatim blocks: all six are exact substrings (`msdos_partition.h`,
    twelve `msdos.c` lines, `bcm283x-rpi-wifi-bt.dtsi` in full,
    `&expgpio`, `&emmc2 { mmc-ddr-3_3v; }`, the `what_is` sentence).
  - The "not searched" include is carried into Gate 2 (C-9).
- **m-1 … m-8: applied.**
  - m-1: the `.bss` figure no longer appears; the buffer is gone.
  - m-2: `am_fb_rpi4.c:807` carries *"THE ORDERING IS THE CALLER'S"*.
  - m-3, m-7, m-8: as stated.
  - m-4: "sixteen-byte entry".
  - m-5: the table of contents lists fifteen sections, none about
    partitions.
  - m-6: `&expgpio` is quoted exactly.
- **Datasheet.** The PDF's sha256 `d6e16ea0…` matches
  `bcm2711_sd_emmc_absence.txt:6`. The datasheet evidence files have not
  changed since attempt 2 reproduced them.

---

## 3. Priority Order (§7.3)

- **Historical Fidelity.** Guest-observable time is unaffected: the RTC
  is absent (`am_memory.c:134`) and the time base is emulated CCK.
  C-SW1's departure from the 2026-09-04 real-time ruling is disclosed
  and bounded by trigger (a). Correct.
- **Architectural Correctness.** This is where the remaining defects
  sit:
  - D9's placement argument (B-3);
  - an ordering coupling between the load and `am_machine_init` (C-1);
  - a resume procedure that silently redefines a ratified instrument's
    window (C-2);
  - state held between load and write-back that has no named owner
    (C-11).
- **Maintainability.** Good. D4's refusals, "spelled once" and the
  register discipline hold.
- **Reproducibility.** The two-boot pair is strong. Host tests must be
  independent of the code under test, or they confirm nothing (C-6).
- **Performance.** The card stays off the field path. The stop bound is
  Gate 1's, and it is registered.
- **Development Convenience.** Never decisive.

---

## 4. Boundaries touched

| boundary | touched | assessment |
|---|---|---|
| **§14.2 Layer Responsibility** | yes | Storage mailbox queries are exported from `am_fb_rpi4.c`, the third non-display user. Acceptable on §6.5 grounds. |
| **§14.3 No Leakage** | yes | `src/machine/` stays clean. The confinement check is the right tool, but its scope ("anything under `aminds/hal/`") repurposes a directory ADR-0008 described differently (B-3). |
| **§14.4 HAL Boundaries** | yes | One interface with a Pi 4 and a host implementation is the right shape. |
| **§15.6 State Ownership** | yes | The image bytes now have one owner. The captured cluster chain, the directory-entry location and the BPB geometry live from load to write-back (D5 guard 1) with no stated owner, and D9 says the driver's "only private storage is a sector-sized working buffer" (C-11). |
| **§16.2 Component Isolation** | yes | The FAT layer and the write-back can be tested on the host. The tests must use independently produced images (C-6). |
| **§16.3 No Hidden Coupling** | yes | Four couplings are unstated:<br>(a) the load before `guest_run_kickstart`, which calls `am_machine_init` and `am_machine_reset` (`guest.c:767`, `:777`), against R0462's medium init (C-1);<br>(b) resume through `ks_on_start` and `am_audio_rpi4_reset_counters` against ADR-0056 D8/A2 (C-2);<br>(c) the storage driver's wait hook and the boot-image re-entrancy check (C-3);<br>(d) R0463's acceptance against R0462's medium and its writes-quiet query (C-4). |
| **ADR-0008** | yes | **Misrepresented (B-3).** |
| **ADR-0046 R1 / D5** | yes | R1 is stated correctly. N is derived from "ADR-0046 D5's wait rule", which on the DMA path is replaced by ADR-0056 D3's protected interval (ADR-0046 D5's own 2026-09-11 amendment) (C-3). |
| **ADR-0055 D2** | yes | **Accurate.** With DF0 selected, `WPRO*` = 1 (`0055:117-119`). |
| **ADR-0056 D8 / A2** | yes | **Not declared.** Resetting counters on resume restarts the ratified `[prime, run end]` window (`0056:457-466`) (C-2). |
| **ADR-0016 C10** | yes | **Loosely cited** (m-3). |

---

## 5. Citation audit (revision 4)

| # | claim (ADR line) | verdict |
|---|---|---|
| 1 | §4.3.1's two adverse sentences (`:62-67`) and "Additional information sources…" (`:102-103`) | **ACCURATE** (Manifest `:698-702`). The Manifest's verb is "considered", not "admits" (m-7). |
| 2 | §6.3, §6.5, §7.2, §34.5, §14.4 "storage interfaces" | **ACCURATE.** |
| 3 | Datasheet §1.2.4 (`:245-247`); `mmu.h:47` | **ACCURATE.** |
| 4 | `am_fb_rpi4.c:807`; `main.c:570-578` (`:278-280`) | **ACCURATE.** |
| 5 | `main.c:1852`, `:1322`, `:1529`, `:1533`, `:1721`, `:1800`, `:1864` (`:287-294`) | **ACCURATE** (§2). |
| 6 | `am_audio_rpi4.c:22-27`, quoted as *"holds the last delivered pair…"* (`:303-304`) | **CARRIED.** One word inside the quotation marks is altered: the source says "holding" (`:24-25`) (m-1). |
| 7 | `am_fb_rpi4.c:168-199` per poll; `:141`, `:148-166` every 1,024 lines | **ACCURATE.** |
| 8 | `ks_on_start`: `gov_prime()` and `am_audio_rpi4_reset_counters()` (`:315-316`) | **ACCURATE but incomplete.** `main.c:945-956` also clears `g_gapo_armed` and the PWM flags, and prints (C-2). |
| 9 | `am_audio_rpi4.c:780-792`, the ±2 % clamp | **ACCURATE.** |
| 10 | `am_memory.h:18-21`, *"read as $0000 and ignore writes"* | **CARRIED** (`:20`). The same comment still calls the CIA pages and the custom-chip block placeholders, which is stale. `am_memory.c:134` is the better citation (m-4). |
| 11 | `main.c:1103-1116`, ingest only in its own stage | **CARRIED** with the call site `:2428`. |
| 12 | **ADR-0008 reserves `include/aminds/hal/` for "exactly this", "D9 is that consumer"** (`:16-18`, `:454-455`, `:528`) | **NOT CARRIED: B-3.** |
| 13 | ADR-0046 R1 (`:19-20`, `:302-305`) | **ACCURATE** (`0046:6-7`, `:138-145`). |
| 14 | ADR-0046 D5's "wait rule" for N (`:311-312`) | **SUPERSEDED on the DMA path** by ADR-0056 D3 (C-3). |
| 15 | ADR-0055 D2 `WPRO*` (`:360-361`) | **ACCURATE.** |
| 16 | ADR-0056 D8 window (`:321`) | **ACCURATE** (`0056:457-466`). |
| 17 | **"ADR-0016 C10's size assertions on `am_machine_t`"** (`:480-481`) | **LOOSE.** ADR-0016 `:59` states C10 as *"a design constraint, not a Gate check"*. The assertions are at `main.c:150-156`: the exact-size one is ADR-0054 D5's obligation, and the `> 16 KiB` one is C10's arithmetic (m-3). |
| 18 | Microsoft agreement 1(a), 1(b), 1(e), 2(b), 5 (`:143-158`) | **Quotations exact.** The paraphrase of 1(e)'s purposes is slightly off (m-2). |
| 19 | FAT32 `RootDirSectors` and root-directory chain (`:378-381`) | **EXACT.** |
| 20 | **`BPB_HiddSec` — "Count of hidden sectors preceding the partition that contains this FAT volume" → "a sourced check on every card"** (`:225-231`) | **QUOTATION TRUNCATED, CLAIM NOT CARRIED: B-2.** |
| 21 | `msdos_partition.h` entry; `msdos.c` `0x1be` and `data + 510` with `0x55`, `0xAA` (`:222-225`) | **ACCURATE** (exact against `bba53a11`). |
| 22 | **Alternative (C): SDHOST rejected because "the `&sdhci` controller is described as 'used to control the SDIO for wireless'"** (`:510-513`) | **MISATTRIBUTED: B-1.** |
| 23 | `mmc-ddr-3_3v` "consistent with" 3.3 V only (`:270-271`) | **QUOTE ACCURATE, WEIGHING INCOMPLETE** (C-8). |
| 24 | The mailbox has "Get firmware revision" (D7.3) | **ACCURATE** (`firmware_mailbox_property_interface.md:52`). |
| 25 | GIC SPI 126 = INTID 158 = VC IRQ 62 | **ACCURATE** (attempt 2, unchanged). |

---

## 6. Gate 0 Research Protocol

**Family A (completeness).**
- **Datasheet: MET, unchanged.** The alias re-sweep reproduced at
  attempt 2 still stands.
- **Vendor corpus.**
  - **A-i: MET** for the board file and its ten includes, with
    `emmc2`/`mmc` as the patterns.
  - **A-ii: NOT MET for one node.** `bcm270x-rpi.dtsi` is recorded as
    "not searched". The protocol says a "not read" disposition on an
    on-topic node *"is a finding the record must resolve before Gate 2,
    not a status it may carry into it."*
  - **The node is on-topic.** This review fetched it at `bba53a11`:
    - aliases `sdhost = &sdhost; mmc = &mmc; mmc1 = &mmc; mmc0 = &sdhost;`
      (`:16-19`), later overridden by `bcm2711-rpi-ds.dtsi:54-56`;
    - SD overrides `sd_overclock`, `sd_force_pio`, `sd_pio_limit`,
      `sd_debug`, all pointing at `&sdhost` (`:90-93`);
    - a second pin-mux, `&sdhci { pinctrl-0 = <&emmc_gpio48>; }`
      (`:157-161`).

    So the disposition sentence "the only pin-mux reference
    (`emmc_gpio34`)" (`gate2_attempt2_disposition.md:47`) is true only of
    the searched set. The EMMC2 conclusion is unaffected, because both
    pin-muxes sit under `&sdhci` (C-9).
  - **The A-i patterns miss the SDHOST node**, which is why Alternative
    (C) has no evidence of its own (B-1).
- **FAT document.**
  - **A-v: NOT MET for `BPB_HiddSec`.** The record quotes the field's
    first sentence and omits the three that follow in the same entry
    (B-2).
  - The evidence file (`microsoft_fat32…txt:32`) paraphrases rather than
    quotes the field.

**Family B (weighting).**
- **B-i.**
  - *BPB_HiddSec as a witness of the partition start:* it rests on a
    source that, read in full, says the value is "operating system
    specific" (B-2).
  - *3.3 V signalling:* the ADR cites a property name, with no binding
    document in the record, and omits the board's switchable 1.8–3.3 V
    `vqmmc` regulator in the same file (C-8).
- **B-iii.**
  - *HYP-SD5:* "confirmed by boot 1 not depending on one" is an
    abstention.
  - *HYP-SD4's "not switched through the SoC" half:* likewise an
    abstention.
  - *HYP-SD6 "confirmed by D8's host tests":* an abstention unless the
    test images come from an independent implementation (C-6, C-7).
- **B-ii, B-iv:** n/a.

---

## 7. D1: the evidence decisions

- **D1.0: honest.**
  - (R1) versus (R2) is correctly described.
  - "Admits" should be "considered" (m-7).
- **D1.1/D1.2: identity deferred to receipt, honestly.**
  - Missing: what happens if Francesco declines the click-through. No
    source for the register map or the card protocol is then offered.
  - Missing: the sequencing fact that Gate 1 cannot start before receipt
    (C-10).
- **D1.3: the agreement is now represented accurately.**
  - The quotations are exact.
  - The consequence is drawn "on the face of 1(e)", without a legal or
    patent assertion.
  - The download disclosure is honest.
- **D1.3 option (b): not honest about what it leaves (B-4).**
  - It does say "not yet obtained".
  - It does not say that D4's FAT-type rule, D5's FAT32 guards and D1.5
    (iii)'s check are all currently sourced from the document (b) avoids.
  - Its defining property, "does not depend on a legal determination",
    is itself a legal characterisation.
- **D1.4: honest.** One commit, byte-identical earlier pins, the terms
  stated. One node is open (C-9).
- **D1.5 (i)/(ii): honest.**
- **D1.5 (iii): B-2.**

---

## 8. Hypotheses and CONV-SD1

- **Marked:** HYP-SD1–5 are tabled in the Context (`:71-77`). HYP-SD6
  appears only in D1.3 (b) and the register (m-6).
- **Gated:** yes. The sentence "None of the five hypotheses becomes an
  architectural dependency before D8's first boot confirms it" (`:88-90`)
  holds at the architectural level. D3, D5 and D9 do not depend on SDHCI
  layout, the MBR layout or the address.
- **Confirmation column.**
  - **HYP-SD1:** discriminating for the registers exercised. Correct.
  - **HYP-SD2:** boot 1's hash is discriminating for one card. The
    "every card" leg is B-2.
  - **HYP-SD3:** the pre-touch dump plus the hash is discriminating.
    Correct.
  - **HYP-SD4:** "supplies on" is confirmed by reading the card. "Not
    switched through the SoC" is not tested by anything.
  - **HYP-SD5:** "boot 1 not depending on one" confirms nothing. A
    driver that ignores card-detect works whether or not the board has
    one. This is exactly the defect attempt 2's C-1 found in HYP-SD1, and
    it matters here: with no observed card-detect, a card removed or
    swapped between load and write-back goes unseen by the write-back
    guards (C-5, C-7).
- **CONV-SD1:** correctly classified as an abstention-carrying
  convention.
  - Its trigger "a measured cost that makes testing it worthwhile" is a
    judgement, not a threshold (C-12).
- **Nothing is relied upon as confirmed**, except B-2's check, which is
  presented as "sourced".

---

## 9. D3 against the code and the ratified ADRs

- **The stop point's audio: CORRECT.**
  - On the DMA path, the starvation hold is self-linked. ADR-0056 A1.2's
    stall rule 1 judges only a hold "whose in-memory link is not self"
    (`0056:813-816`), so a long stop does not trip the sticky fallback.
    I checked this because a multi-second hold was the obvious risk.
  - On the polled fallback, the drain holds `last` (`am_audio_rpi4.c:714`;
    ADR-0056 D7 step 5).
- **Load placement (C-1).**
  - "Before its device re-initialisation at `:1864`" is before
    `guest_run_kickstart`.
  - That function then calls `am_machine_init(m)` (`guest.c:767`) and
    `am_machine_reset(m)` (`:777`).
  - D9 leaves R0462 free to keep the medium's bytes inside
    `am_machine_t`. In that case the loaded bytes, or the medium's
    pointer, pass through R0462's init and reset after the load. Whether
    they survive is unstated on both sides.
- **Resume (C-2).** D3 says resume runs "the same re-prime its own start
  runs". On the code that means all of the following:
  - `gov_prime()`, which also resets `g_fb.back_parity`
    (`main.c:816-821`, ADR-0052 A1.1);
  - `am_audio_rpi4_reset_counters()`, which zeroes every D8 counter, the
    `rs` window and `d8.valid`, and resets the chain's counters
    (`am_audio_rpi4.c:576-599`);
  - `g_gapo_armed = 0` and `am_audio_rpi4_pwm_flags_clear()`, which
    clears the sticky PWM flags that are ADR-0056 D8 evidence;
  - a delivery print (`main.c:945-956`).

  So D3 has already chosen "the window restarts at resume", while `:319-322`
  tells Gate 1 to choose between that and exclusion. Restarting a ratified
  instrument's `[prime, run end]` window mid-run is also a change to
  ADR-0056 D8 as ratified, and the header says "Amends: nothing".
- **Wait hooks (C-3).**
  - `mbox_call`'s hook is `am_fb_rpi4.c`'s private `g_wait_hook`. A new
    driver has no "installed hook" until it gets its own setter,
    installed beside `main.c:1529/1533`.
  - The boot-image check (`tools/check_rpi4_boot_image.sh:172-196`)
    enforces that the drain path makes no mailbox call. It must also
    enforce no storage call, or the drain can recurse into the driver it
    runs inside.
- **Mid-run stop location (C-3).** Attempt 2 said "Gate 1 must say at
  which callback". The register's Gate-1-owed row (`:564`) does not list
  it.
  - The candidates are `on_field` (`guest.c:851-853`) and `on_status`
    (`:901-905`).
  - The status window's comment (`guest.c:908-913`, *"whose governor
    catches it up"*) describes catch-up, which a re-primed stop does not
    do. The ratio printed for a window containing a stop needs a stated
    reading.
- **C-SW1: CORRECT** in reason, departure and triggers.

---

## 10. D5 against the FAT specification

- **The guards now have FAT32 referents. Still missing** (C-5):
  1. **Detecting a changed card or FAT.** Guard 1 as worded compares the
     target clusters with the chain captured at load. The targets are
     derived from that capture, so the comparison cannot fail.
     - What detects a changed volume is re-walking the chain at
       write-back from the directory entry's first cluster and comparing
       that with the capture, plus a volume identity check (`BPB_VolID`)
       and the first-cluster field.
     - Without it, a card swapped for another with the same name and
       size passes guards 1-4, and nothing observes the swap (HYP-SD5).
       Its captured LBAs may belong to anything on the new card,
       `kernel8.img` included.
  2. **FAT32 entry semantics from the spec:**
     - *"… & 0x0FFFFFFF"* (the high 4 bits ignored);
     - EOC at *">= 0x0FFFFFF8"*;
     - bad cluster `0x0FFFFFF7` (`fatgen103.txt`, the FAT Data Structure
       section).

     A chain containing a bad or reserved value must be refused.
  3. **A walk bound:** chain length == ceil(`DIR_FileSize` / cluster
     bytes). This catches a short chain and a cyclic one.
  4. **`BPB_BytsPerSec` == 512**, or an explicit mapping to the card's
     512-byte block address. Otherwise guard 3's LBA arithmetic is
     unsound.
  5. **The `kernel8.img` claim (`:383-386`)** holds only if the mapping
     is correct **and the volume is the one loaded**.
- **What the spec supports, for B-2's repair:** *"This field
  [BPB_TotSec32] … includes the count of all sectors in all four regions
  of the volume"*. So `BPB_TotSec32` ≤ the MBR entry's `nr_sects` is a
  bound the source actually carries.
- **Residual not registered:** the directory entry is never modified, so
  the file's write date never changes. Host tools that copy by date will
  not see the guest's changes (C-12).

---

## 11. Findings

### BLOCKING

**B-1 — Alternative (C) rejects the legacy SDHOST controller with a
quotation about a different controller.**

ADR `:510-513`: *"(C) The legacy SDHOST controller. Rejected: … the
`&sdhci` controller is described as 'used to control the SDIO for
wireless'."*

What the evidence shows:
- **`&sdhci` is not SDHOST.** It is `sdhci: mmc: mmc@7e300000`,
  `compatible = "brcm,bcm2835-mmc", "brcm,bcm2835-sdhci"`, clock
  `BCM2835_CLOCK_EMMC` (`vendor_corpus_single_commit.txt:58-61`, from
  `bcm270x.dtsi:38-42`). The wireless comment sits above `&sdhci` in
  `bcm283x-rpi-wifi-bt.dtsi` (`vendor_corpus…:109-110`).
- **SDHOST is a separate node, `&sdhost`.**
  - `mmc2 = &sdhost` (`bcm2711-rpi-ds.dtsi:56`);
  - GIC SPI 120 (`bcm2711.dtsi:1128-1130`);
  - its own mailbox tag, `SET_SDHOST_CLOCK`, which the Gate 0 record
    itself says "names the legacy SDHOST controller"
    (`research_gate0.md:430-431`);
  - disabled on this board: `&sdhost { status = "disabled"; }`
    (`bcm2711-rpi-4-b.dts:416-418`, sha256 `e454d663…`). That line is not
    in the committed evidence.

A citation attributed to the wrong subject is blocking under §6.4 and
Francesco's 2026-09-06 ruling, even though the other two reasons may
suffice.

**Repair:**
- quote `bcm2711-rpi-4-b.dts:416-418` into the evidence and cite it; or
- drop the third reason.

Say what the wireless comment is actually about.

**B-2 — D1.5 (iii)'s "sourced check on every card" rests on a quotation
cut before the sentences that contradict its use.**

ADR `:225-231` quotes `BPB_HiddSec` as *"Count of hidden sectors
preceding the partition that contains this FAT volume"*. It concludes
that a card whose `BPB_HiddSec` ≠ `start_sect` "is refused", and that
this "turns a one-card observation into a sourced check on every card".

The same entry in the document continues, contiguously (`fatgen103.txt`,
flattened):

> *"This field is generally only relevant for media visible on interrupt
> 0x13. This field should always be zero on media that are not
> partitioned. Exactly what value is appropriate is operating system
> specific."*

The document does not say the field must equal the partition's starting
sector. It says the appropriate value is operating-system specific.
- **The check's validity is not carried by its source.**
- **The omitted sentences are contrary evidence from the same source**
  (A-v, B-i).
- **The consequence is real:**
  - a correctly partitioned card whose formatter wrote a different value
    is refused;
  - HYP-SD2's "every card" confirmation (`:74`), its register trigger
    (`:550`) and a D8 host test (`:426-427`) all rest on the check.

The committed evidence file carries only a paraphrase of this field
(`microsoft_fat32…txt:32`).

For the record: attempt 2 proposed this check (`gate2_review_attempt2.md:621-627`)
from the same first sentence. Precedent does not downgrade it, and a
reviewer's suggestion is not a source.

**Repair:**
- Quote the entry in full.
- Demote the equality to a printed diagnostic, or carry "the formatter
  wrote `BPB_HiddSec` = `start_sect`" as a named hypothesis that does not
  refuse cards.
- If a refusing check is wanted, use one the source carries, for example
  `BPB_TotSec32` ≤ `nr_sects` (§10). That is subject to D1.3's outcome
  (B-4).
- Restate HYP-SD2's confirmation column and the D8 host test accordingly.

**B-3 — D9 cites ADR-0008 as reserving `include/aminds/hal/` "for
exactly this", with D9 as "that consumer". ADR-0008, read with its own
in-place annotations, does not carry that.**

- ADR `:16-18`: *"ADR-0008, whose Decision reserves `include/aminds/hal/`
  … as the future home for that interface header once a real consumer
  exists — D9 is that consumer."*
- ADR `:454-455`: *"the directory ADR-0008 reserved for exactly this"*.
- ADR `:527-529`, Alternative (M): `src/hal/` rejected because it
  "departs from ADR-0008's reservation".

What ADR-0008 says:
- **Its interface has a named kind of consumer.** Context
  (`0008:26-29`): *"no component of the emulation core has any reason to
  call such an interface: no device model yet submits a video frame, an
  audio buffer, an input event, or a hardware tick."* Its revisit clause
  names *"a real emulation-core component (most likely Paula's audio
  output …) an actual reason to call a platform service."*
- **It rules out D9's kind of consumer.** Its Decision says stage code
  calling the platform directly needs no interface: *"main.c calls
  `uart0_init()` … directly, since it has no caller of its own to
  abstract away from."*
- **That interface is recorded as discharged, in ADR-0008 itself.**
  - `0008:93-95`: *"Trigger FIRED and the interface DISCHARGED for video
    by ADR-0044."*
  - `0008:106-109`: *"… this ADR's deferred abstract HAL interface is now
    fully discharged."*
  - ADR-0044 `:12-16` and ADR-0046 `:23-27`, `:251` say the same.
  - Those interfaces were placed in `include/aminds/`.

D9's consumer is HAL stage code. D9 forbids `src/machine/` from
including anything under `aminds/hal/`, which is the opposite of the
consumer ADR-0008 reserved the directory for. The reservation D9
"follows" is for an interface ADR-0008 records as discharged, and D9
cites the Decision without its annotations.

Choosing `include/aminds/hal/` may still be right. But:
- "exactly this" and "D9 is that consumer" misstate a ratified document;
- "Follows, and does not amend: ADR-0008" is unsupported, since D9 gives
  a never-created, discharged reservation a new and narrower meaning;
- Alternative (M) is rejected on the same misreading;
- decision 6 hands this to Francesco on that explanation.

**Repair:**
- State ADR-0008's reserved purpose and its discharged status accurately.
- Decide the location on its merits.
  - If `include/aminds/hal/` is kept as the home for HAL-stage-facing
    interfaces the machine never includes, that is a new meaning for the
    directory. Record it as an annotation or amendment of ADR-0008 and
    list it under "Amends".
  - Otherwise re-weigh (M).
- Put either to Francesco under decision 6 with that explanation.

**B-4 — D1.3 option (b), recommended "as the engineering path that does
not depend on a legal determination", is not what the rest of the ADR
does, and the description is itself the kind of statement D1.3 says it
does not make.**

ADR `:184-189` and decision 3 (`:578-581`). Three defects in the
explanation of a decision handed to Francesco:
1. **The recommended architecture already rests on the Microsoft
   document.**
   - D5's FAT32 guard rationale quotes it (`:378-381`, exact against
     `fatgen103.txt`).
   - D1.5 (iii)'s check quotes `BPB_HiddSec` from it (`:226-227`).
   - D4's "the type determined by the on-disk format's own rule"
     (`:343-344`) is its section 5, "FAT Type Determination".

   Under (b), all three lose their source. (b) does not say so, and its
   "Gate 0 item" is not stated to cover them. Francesco would be choosing
   (b) without knowing that D4, D5 and the recommended D1.5 must be
   re-sourced.
2. **The property claimed for (b) is a legal characterisation.** Whether
   reading the layout from a different description takes the project
   outside whatever the agreement, or any claim it refers to, governs is
   itself a legal question. `:168-171` says the ADR asserts nothing about
   patent status or what the law requires. "Does not depend on a legal
   determination" implies an answer.
3. **(b)'s workability is unknown.** The vendor FAT sources are "not yet
   obtained". So the recommended option's HYP-SD6 has no content yet,
   and no evaluation of whether those sources cover the BPB, the type
   rule, long names and the checksum.

This is the class of attempt 2's B-3: a ratification handed over with an
explanation the record does not support.

**Repair:**
- Describe (b) as what it is: it avoids relying on the Microsoft document
  and its agreement in the project's record, and it asserts nothing about
  any other question.
- List what in D4, D5 and D1.5 must be re-sourced under (b).
- Make the Gate 0 item concrete: files, commit, coverage.
- Either recommend without the legal-sounding property, or hand the three
  options over with no recommendation.

### CONDITIONS

- **C-1. The load's ordering against `am_machine_init` and
  `am_machine_reset`.**
  - State that a load before `guest_run_kickstart` precedes
    `guest.c:767` and `:777`.
  - Then either require R0462's medium init and reset to preserve loaded
    bytes and their binding (a D10 dependency), or move the load to after
    init and before `on_start`.
  - Record the chosen point.
- **C-2. Resume must not silently redefine ADR-0056 D8.**
  - Either define resume as `gov_prime()` plus the ring's re-prime, and
    leave counters and flags to Gate 1's stated choice;
  - or declare that resume runs all of `ks_on_start` (counters, `rs`
    window, `d8.valid`, PWM flags, `g_gapo_armed`, the print). In that
    case state the effect on ADR-0056 D8 and A2 and list it as an
    amendment.
  - Name `gov_prime`'s `back_parity` reset (ADR-0052 A1.1).
- **C-3. Name the Gate-1-owed items precisely** and add them to the
  `:564` row:
  - the callback that hosts a mid-run stop (`on_field` or `on_status`);
  - the reading of the 5 s status ratio for a window that contains a
    stop;
  - the storage driver's own wait-hook setter and where it is installed;
  - an extension of `tools/check_rpi4_boot_image.sh` so the drain path
    makes no storage call.

  Derive N from ADR-0056 D3's protected interval on the DMA path and from
  ADR-0046 D5's rule on the polled fallback, and cite both.
- **C-4. R0463's own acceptance needs R0462.**
  - Boot 1 loads "into the medium's buffer" (D9).
  - Boot 2 writes "a known sector of the medium" and depends on guard 5's
    writes-quiet signal.
  - R0462 is itself blocked on its G1 decision
    (`PLATFORM_INPUT_MILESTONE_STATE.md:52`).

  State one of two things in D8 and the Release Document:
  - a disclosed HAL-stage stand-in buffer for R0463's own boots, with
    guard 5 exercised on the host only; or
  - that R0463's Gate 4 is serialised after R0462's Gate 3.
- **C-5. D5 guards (§10).**
  - Re-walk the chain at write-back and compare it with the capture.
  - Check volume identity and the first cluster.
  - Mask entries to 28 bits and refuse EOC, bad or reserved values.
  - Bound the chain length by the file size.
  - Require `BPB_BytsPerSec` == 512 or an explicit mapping.
  - Extend the `kernel8.img` claim's condition to "the same volume".
  - Add host tests: a swapped card, a cyclic chain, a chain carrying the
    bad-cluster mark.
- **C-6. Test independence.**
  - D8's synthetic FAT32 and FAT16 images must be produced by an
    independent tool on the host, not by the code under test. Otherwise
    the host tests are abstentions on HYP-SD6 and on the FAT layout
    (B-iii).
  - Boot 2's "for the host to confirm" must mean the host reads the card
    through its own OS.
- **C-7. HYP-SD5, and HYP-SD4's second half, are not confirmed by
  boot 1.**
  - Either reclassify them as conventions ("the driver uses no
    card-detect"; "the driver never switches card power") with triggers;
  - or name a discriminating observation, for example the host
    controller's card-present and card-detect status as found, once D1.1
    is obtained.
- **C-8. Signalling-voltage evidence, weighed.**
  - The board file declares `vqmmc-supply = <&sd_io_1v8_reg>`, a
    `regulator-gpio` of 1.8–3.3 V with `states = <1800000 0x1>,
    <3300000 0x0>` on `expgpio 4` (`bcm2711-rpi-4-b.dts:24-36`, `:190`).
    That is a switchable signalling supply, not in Context item 4.
  - "Consistent with … `mmc-ddr-3_3v`" reads a property whose binding
    definition is not in the record. Either source it or drop the phrase.
  - 3.3 V-only with refusal remains a sound decision of the ADR's own.
  - The states give D7.2 the line's polarity. Its mailbox numbering is
    still unsourced.
- **C-9. Resolve `bcm270x-rpi.dtsi` (A-ii).**
  - Commit it at `bba53a11` with a disposition. This review's fetch is
    sha256 `9982ce55fb90fc9abd7058f3bb621110f16ee1d5b380a7762c26b9b853275e39`;
    re-fetch rather than trust it.
  - It is on-topic: SDHOST aliases and overrides, and a second `&sdhci`
    pin-mux, `emmc_gpio48`.
  - Correct the "only pin-mux" sentence to cover the searched set only.
  - Add `sdhost` to the A-i patterns.
- **C-10. D1.1/D1.2: the consequence of "no", and the sequencing.**
  - Say what the release does if Francesco declines the click-through.
    Today there is no register-map or card-protocol source left.
  - State in the ADR and the Release Document that Gate 1 cannot begin
    until D1.1 and D1.2 are received and pinned, and D1.3's route and its
    Gate 0 item are complete.
- **C-11. State that lives from load to write-back needs an owner
  (§15.6).**
  - The captured cluster chain (up to about 1,760 entries at 512-byte
    clusters), the directory entry's location and the BPB geometry all
    persist from load to write-back.
  - Say who owns them and how they are rebound on a swap.
  - Correct "its only private storage is a sector-sized working buffer"
    (`:471-473`).
- **C-12. Register.**
  - Add rows:
    - the post-B-2 `BPB_HiddSec` disposition;
    - write dates never updated (residual);
    - unobserved card removal or swap between load and write-back;
    - the D9 confinement check (a Gate 3 obligation).
  - Give "Masters live elsewhere" a trigger that can fire, for example an
    image found damaged or stale.
  - Give CONV-SD1's cost trigger a threshold, for example D7.6 over its
    bound with write spacing identified as the dominant term.
  - `PLATFORM_INPUT_MILESTONE_STATE.md:52` says R0462 "Owes R0463
    (ADR-0059 D10)". D10 is proposed, and says it states dependencies,
    not assignments. Reword it as "R0463 depends on … (ADR-0059 D10,
    proposed)".

### Minor

- **m-1.** D3's quotation says "holds". The source says "holding"
  (`am_audio_rpi4.c:24`). Fix the text inside the quotation marks.
- **m-2.** The 1(e) paraphrase (`:155-156`):
  - it attaches "boot-process" to diagnosis, identification, inventory
    and manufacture, whereas (B)(iii)–(vi) are not boot-limited in their
    own words (the lead sentence limits them);
  - it omits (B)(ii), UEFI runtime services.

  Quote (A) and (B) verbatim.
- **m-3.** "ADR-0016 C10's size assertions": cite `main.c:150-156`. The
  exact-size assertion is ADR-0054 D5's; the `> 16 KiB` bound is C10's,
  and ADR-0016 itself calls C10 "a design constraint, not a Gate check".
- **m-4.** For "RTC reads $0000", cite `am_memory.c:134`, not a header
  comment whose neighbouring statements are stale.
- **m-5.** `R0463_SD_Storage_Path.md:89` repeats its heading on one line.
- **m-6.** HYP-SD6 is missing from the Context's hypothesis table,
  although the table says hypotheses are "named once here and at each
  use".
- **m-7.** D1.0 (R1): §4.3.1's verb is "considered", not "admits".
- **m-8.** The inline revision history (`:165-166`, `:250-253`,
  `:295-296`, `:312-313`, `:378-381`, `:463-467`, `:486`) is acceptable
  while the ADR is Proposed. It is owed to `docs/adr_history.md` at
  Gate 5; the Status line already says so.

---

## 12. ADR need and scope (§7.5, §28.3)

- **An ADR is required.** There is a new HAL boundary, four evidence
  decisions and a deliberate suspension of machine time.
- **Keeping R0463 separate from R0462 remains right.**
- **Nothing in revision 4 belongs to R0462 that is not already routed
  there by D10.**
- **The two dependency directions are unbalanced in the text.**
  - R0462's host work does not need R0463.
  - R0463's Gate 4 does need R0462 (C-4).

**What goes backward:**
- **To this Gate:** B-1 to B-4, C-1 to C-3, C-5 to C-8, C-10 to C-12.
- **To Gate 0:**
  - C-9 (one include);
  - B-2's full quotation into the evidence file;
  - B-1's `&sdhost` evidence;
  - B-4's concrete Gate 0 item for option (b), if kept.
- **To the Release Document:** C-4, C-10, m-5.
- **Gate 1:** nothing may be derived before B-2 and B-4 settle D4, D5 and
  D1.5's sources, and before C-2 settles resume.

## 13. Gate 3's model: confirmed

**Opus, under ordinary escalation**, as attempts 1 and 2 decided on the
merits:
- the write path to the boot card;
- hypothesis-grade register access;
- a deliberate stop inserted into the governor and audio loop.

Sonnet is not sufficient, and Fable is not warranted for Gate 3 as a
whole. `gate-deep-investigation` stays reserved for:
- D7.1, if the pre-touch dump does not answer it;
- any refuted HYP-SD1 to HYP-SD5.

## 14. What is right and should survive

- **Attempt 2's B-1 and B-2 repairs are exact on the code.** B-3's
  quotations are exact, and B-4's single owner is right.
- **The corpus is one commit with byte-identical earlier pins**, and
  every hash and verbatim block reproduces.
- **The stop point is sound:**
  - hold, not silence, per ADR-0046 R1;
  - no stall-watchdog trip, per ADR-0056 A1.2;
  - re-prime rather than catch-up.
- **C-SW1 is classified correctly**, with triggers that can fire.
- **The in-place, allocation-free write-back** keeps the FAT and the
  directory untouched, and Alternative (H) is rejected correctly.
- **D8's two-boot pair with a power cycle**, and the pre-touch dump that
  honours the one-sitting rule.
- **D1.3's disclosure of the session's own download.**

---

## Gate 2 verdict — a recommendation for Francesco's approval

**FAIL.**

This is a recommendation, not a gate-pass. Final authority over
architecture, ADR ratification and release approval rests with Francesco
(Manifest, *Human and AI Collaboration*; Roadmap §3).

**What must change before Gate 2 can be re-attempted:**
1. **B-1:** reject SDHOST with evidence about SDHOST
   (`bcm2711-rpi-4-b.dts:416-418`), or drop the wireless quotation.
2. **B-2:** quote `BPB_HiddSec` in full, and withdraw "a sourced check on
   every card" or replace it with a check the source carries.
3. **B-3:** represent ADR-0008 with its discharge annotations, decide
   D9's location on its merits, and declare any new meaning for
   `include/aminds/hal/` as an ADR-0008 annotation or amendment.
4. **B-4:** describe D1.3 (b) without a legal characterisation, and list
   what in D4, D5 and D1.5 it would leave unsourced.
5. **C-1 to C-12:** apply each, or decline it with a reason on the
   record. C-2, C-4 and C-10 must be settled before Gate 1.

On this evidence the repairs are again short. Two of the four blockers
are single citations (B-1, B-2), and two are explanations of decisions
(B-3, B-4). After them, I would expect **PASS WITH CONDITIONS**.
