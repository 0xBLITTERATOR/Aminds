# R0463 — Gate 2 Architecture Review, attempt 2 (BLIND)

**Model and effort in force:** Opus 5 (`claude-opus-5`), the
`gate-architecture-review` subagent's frontmatter default. The Machine
Timing design-phase override does not apply (that phase closed
2026-08-24; R0463 belongs to Platform Input). The Gate Model Policy's
ordinary rules govern, so no Fable substitution was attempted or needed,
and no fallback was observed. Settings were read, not assumed:
`.claude/settings.json` carries a `permissions` block with no `model`,
`fallbackModel` or effort key. `~/.claude/settings.json` carries
`"model": "claude-fable-5-1[1m]"` (a session-level choice that does not
govern this subagent) and no `effortLevel` key.

**Reviewed:** `docs/adr/0059-sd-storage-path.md` (PROPOSED 2026-09-13,
revision 3, commit `d8aff061`),
`releases/R0463_SD_Storage_Path/R0463_SD_Storage_Path.md`,
`docs/research_gate0.md` (with its "Attempt-1 corrections"),
`docs/gate2_attempt1_disposition.md`, `docs/gate2_review_attempt1.md`,
and all seven files in `docs/sources/`.

**Method.** I did not accept any "Applied" in the disposition without
checking it against the text and the evidence.
- **BCM2711 text.** I regenerated it from the PDF with R0454's extractor:
  244/244 streams decoded, 4,241,926 characters written, 4,241,892 read
  back. I re-swept it with my own regular expressions, using a separate
  matcher and printer (A-iv-quinquies).
- **Pinned hashes.** I computed the sha256 of every scratchpad vendor
  file and of the PDF.
- **"Verbatim" blocks.** Every block in the new evidence files was
  checked programmatically, as an exact substring of its source.
- **FAT specification text.** Its recovered text was searched for
  identity, coverage and the agreement's clauses.
- **Code.** Every code citation was opened at the cited line in
  `src/hal/rpi4/`. Stage order and preprocessor guards were traced
  through `kernel_main`, and `.bss` was measured in three built ELFs
  with `aarch64-linux-gnu-nm`.
- **Limit of this review.** The two sha256 values in
  `rpi_devicetree_emmc2.txt` (bcm2711.dtsi, the iproc-sdhci binding) are
  still unverified: those files are not in the scratchpad. This is not a
  finding; it is stated so the limit is visible.

**Summary verdict up front: FAIL.** All five blocking findings from
attempt 1 are genuinely repaired, and I verified every repair against
the evidence (§2). The Gate 0 record is now, in most respects, the
standard the protocol asks for. However, three of the repairs introduced
new defects of the same class, and one was inherited from attempt 1's own
prose. The result is **four new blocking findings**:
- **B-1:** the C-7 repair rests on a line citation that points at the
  wrong stage.
- **B-2:** the stop-point drain cites a behaviour the named function does
  not have.
- **B-3:** the C-2 repair summarises the Microsoft agreement in a way the
  agreement does not support, inside the very decision Francesco is
  asked to take.
- **B-4:** the C-5 repair defines a HAL boundary that contradicts D3 on
  state ownership, contradicts its own stated purpose, and departs from
  ADR-0008's ratified reservation while the header says "Amends:
  nothing".

None of the four overturns the engineering direction. All four stop
ratification.

---

## 1. What is genuinely new

This is not re-litigated from Gate 0, only stated precisely:

1. **The first storage subsystem in the HAL** (§14.4 "storage
   interfaces"), and the **first new HAL interface since the audio sink**
   (D9).
2. **The first write path to the medium the machine boots from.** The
   card that holds `kernel8.img` is written at run time (D5). Revision 1
   did not have this, and it is the new highest-consequence surface.
3. **The first peripheral whose register interface comes from no admitted
   source**, and whose access rules come from a vendor driver comment
   (HYP-SD1).
4. **The first mechanism that suspends the reconstructed machine's time
   on purpose** (D3's stop point, C-SW1). No prior release pauses the
   governor mid-run for host work.
5. **A proposed extension of §4.3.1** (D1) and a new admitted secondary
   class (D1.4).
6. **No new CPU state and no new machine state.** `src/machine/` stays
   untouched by R0463. I confirm that is the right boundary. The machine
   does gain obligations, though: the medium's dirty/quiet signal and the
   swap command. Those land in R0462 and are not named (C-13).

---

## 2. Attempt-1 findings: claimed repair against the actual text

### Blocking

| id | claim | verified? |
|---|---|---|
| **B-1** | §1.2.4 cited, condition carried, MMU note | **REPAIRED.** `bcm2711_1.2.4_legacy_master_addresses.txt` carries *"visible to the ARM at 0x0_FEnn_nnnn if Low Peripheral mode is enabled"* verbatim. The §1.2.3 extract contains no `0x7e` (grep → 0). `mmu.h:47` is `#define MMU_DEVICE_BASE 0xFE000000u`, and `mmu.c:114-123` maps everything at or above it Device-nGnRnE, so the window needs no MMU change. The "validated observation" leg holds: `PERIPHERAL_BASE 0xFE000000u` at `am_fb_rpi4.c:31`, `am_audio_rpi4.c:42` and `am_pwm_dma_rpi4.c:616`, all board-validated. The second, vendor-document leg is weaker than written (C-3). |
| **B-2** | completeness withdrawn, second enumeration, (B) re-grounded | **REPAIRED.** `GET_THROTTLED`/`0x00030046` has 0 occurrences in the committed mailbox document, and `am_fb_rpi4.c:778` sends it. I parsed `enum rpi_firmware_property_tag` in `rpi-fw.h` (sha256 `4eef64f4…` **matches**) myself: **118** tag constants, `GET_THROTTLED` among them, no FILE/STORAGE/DISK/LOAD/READ/MMC tag, one `SET_SDHOST_CLOCK`. Alternative (B) is now argued on §6.4 rather than on completeness. That is correct. |
| **B-3** | alias re-sweep, every family dispositioned | **REPAIRED, reproduced exactly.** My counts on my own extraction are `SD_CARD_\w+` 5, `SD0_` 6, `SD1_` 16, bare `SDn` 26, `SDA\d?` 16, `\bSD\b` 1, `e.MMC` 1, `EMMC2?` 2, `SDHCI`/`SDIO`/`Arasan` 0, identical to `bcm2711_sd_alias_resweep.txt`. Case-insensitive `mmc` gives 7: e.MMC (1), EMMC & EMMC2 (2), and four hits inside binary image streams (offsets 2372395, 2717782, 3861238, 3863756: `MMMccc`/`mmmccc` pixel runs). The substantive finding survives. One weakness in a disposition's reasoning is noted under C-14. |
| **B-4** | vendor class put to Francesco | **REPAIRED.** D1.4 asks for it with an evaluation and terms. |
| **B-5** | boot-time loader examined and rejected | **REPAIRED.** Both "verbatim" blocks of `rpi_config_txt_boot_loading.txt` are exact substrings of `cfg_boot.adoc` (sha256 `983fb124…` **matches**) and `d_legacy_config_txt_boot.adoc` (`89f471a1…` **matches**). The rejection on persistence is sound whatever the bare-metal answer turns out to be. |

### Conditions and minors

- **C-1: applied** (the Context quotes both §4.3.1 sentences verbatim;
  Manifest `:700-702`). The gating it installed is incomplete (C-1 and
  C-2 below).
- **C-2: applied as to identity.** Title, version, date, the "Updated the
  Legal Agreement, March 30, 2011" history line and the sha256
  (`b17d66c7…` **matches** `fatgen103.doc`) are all verified. The coverage
  counts reproduce on `fatgen103.txt` (MBR 0, Master Boot Record 0,
  partition 6, BPB_BytsPerSec 18, BPB_RootClus 2, LDIR_Ord 8,
  checksum 12). **The licence summary it added is B-3.**
- **C-3: applied.**
- **C-4: applied.** The board-file quotes are exact substrings of
  `rpi4b.dts` (`e454d663…` **matches**). One evidence block is mislabelled
  (m-6).
- **C-5: applied, and produced B-4.**
- **C-6: applied** (m-2 on the locator).
- **C-7: applied on a false premise: B-1.**
- **C-8: applied.** The stop point is the right shape. Its audio and
  resume claims and its trigger are C-8 and C-9 below.
- **C-9: applied.** It exposes a FAT32 defect in D5 (C-6 below).
- **C-10: applied** (m-1 on the size figure).
- **C-11: applied.**
- **C-12: applied and verified.** The Figure 7 text layer carries "VC
  peripheral IRQs SPI IDs 96-159", Table 102 carries "62 EMMC & EMMC2",
  and 32+126 = 96+62 = 158.
- **C-13: applied.**
- **C-14: closed.** `PLATFORM_INPUT_MILESTONE_STATE.md:53` carries R0463.
- **C-15/C-15b: superseded.** I accept that. Revision 2's RAM overlay plus
  persistence is exactly the answer C-15b pointed at.
- **Minors m-4, m-6, m-7, m-8, m-9, m-10:** verified in the resweep file
  header (`:4-12`), in its `:122-123`, in `research_gate0.md:149`, in the
  §1.3 block and in the pattern line.

**The disposition's sequencing disclosure** (revision 2 was edited while
attempt 1 read revision 1) is honest, and I checked that nothing changed
during this review: the tree was clean at `d8aff061`.

---

## 3. Priority Order (§7.3)

- **Historical Fidelity.** Engaged twice, both times through D3's stop
  point.
  - **Real-time fidelity:** Francesco ruled on 2026-09-04 that holding
    real Amiga speed is a fidelity requirement, and C-SW1 departs from
    it on purpose.
  - **Guest-observable time:** actually unaffected today. The RTC window
    is a placeholder that reads $0000 (`include/aminds/am_memory.h:18-20`),
    so guest time is self-consistent across a stop.

  The ADR states the second as the risk and omits the first (C-9).
- **Architectural Correctness.** This is where revision 3 is still
  thinnest, but differently from revision 1. The surface now exists;
  what is wrong is its internal consistency: who owns the image bytes,
  where the interface lives, and what it is for (B-4).
- **Maintainability.** D2's "spelled once" derivation, D4's refusals and
  the register discipline are good.
- **Reproducibility.** D8's two-boot pair, with a power cycle and a hash,
  is a strong criterion. The write path has no host acceptance at all
  (C-7).
- **Performance.** The card is kept off the field path by construction.
  D7.5 measures PIO time against no pre-declared bound (C-9).
- **Development Convenience.** Never decisive. Good.

---

## 4. Boundaries touched, and how

| boundary | touched? | assessment |
|---|---|---|
| **§14.2 Layer Responsibility** | YES | Storage mailbox queries are exported from `am_fb_rpi4.c`, the third non-display user after health and DMA mask. The precedent holds and §6.5 argues against refactoring the transport now. Acceptable as stated. |
| **§14.3 No Leakage** | YES | D9 is right that no platform detail may reach `src/machine/`. But the ADR then says D9's host implementation "is what lets R0462's drive layer be tested", and R0462's drive layer is machine-side. Either the claim is wrong or the leak is real (B-4). |
| **§14.4 HAL Boundaries** | YES | One interface with a Pi 4 and a host implementation is the right shape. |
| **§15.6 State Ownership** | YES, **contradicted** | D3 puts the 901,120-byte image in "the Pi 4 storage driver's `.bss`" (`:246-247`). D9 makes the load target "a caller-owned buffer" (`:350`). D5 has R0462's decoder mutate it (`:268-270`). The diskette's content is medium state the machine mutates, and three decisions give it three different owners (B-4). |
| **§16.2 Component Isolation** | YES | D8's synthetic images make the FAT layer independently testable. The write-back is not (C-7). |
| **§16.3 No Hidden Coupling** | YES | Three couplings are unstated or misstated: (a) the audio wait hooks are already live when the load runs (B-1); (b) the machine-to-HAL "disk-write quiet" signal and the swap command have no named interface (C-13); (c) the elastic audio controller across a stop (C-8). |
| **ADR-0008** | YES, **departed from** | ADR-0008's Decision (`:62-67`) reserves **`include/aminds/hal/`** as "the future home for that interface header once a real consumer exists". D9 places the interface under `src/hal/` and says `include/aminds/` is wrong (`:347-348`), without amending or even naming ADR-0008 (B-4). |
| **ADR-0046 R1** | YES, **misstated** | The ratified underrun policy is to hold the last delivered sample (`0046:140-142`; `am_audio_rpi4.c:25`). D3 says the FIFO is fed "then with silence" (C-8). |

---

## 5. Citation audit (revision 3, every citation opened)

| # | ADR claim (line) | verdict |
|---|---|---|
| 1 | §4.3.1 "reliability is evaluated" (`:77-78`), "host-platform questions only" / "NO authority" (`:158-161`), the two adverse sentences (`:58-63`) | **ACCURATE**, verbatim (Manifest `:694`, `:698-702`). |
| 2 | §6.3 for D9 (`:355`) | **ACCURATE.** §6.3 names "hardware abstraction boundaries". |
| 3 | §6.5, §7.2, §34.5 | **ACCURATE.** |
| 4 | Datasheet §1.2.4 quote (`:172-174`) | **ACCURATE** (see §2 B-1). |
| 5 | Datasheet §1.3 barriers "as `am_fb_rpi4.c` and `am_audio_rpi4.c` already do" (`:192-194`) | **ACCURATE.** `dsb sy` at `am_fb_rpi4.c:101/105/154/165/700/704`, `am_audio_rpi4.c:477/495/679/737`. |
| 6 | `mmu.h:47` (`:181`) | **ACCURATE.** |
| 7 | "high mode is set *automatically if a suitable DTB is loaded*, while this project's `config.txt` loads none" (`:178-180`) | **QUOTE ACCURATE, INFERENCE UNSUPPORTED.** See C-3. |
| 8 | Mailbox clock `0x0000000c` EMMC2, power device `0x00000000` "SD Card", "Get clock rate measured" | **ACCURATE** (`firmware_mailbox_property_interface.md:168, :249, :363`). |
| 9 | "every `g_mbox` reference is in that file" (`:212`) | **ACCURATE.** grep: `am_fb_rpi4.c` only; `am_fb_rpi4.h:70` is a comment. |
| 10 | **`main.c:570-578` "already fixes the rule that no two mailbox transactions overlap"** (`:213-214`) | **CARRIES IT NARROWLY.** Lines 570-578 state it for the DMA-mask query ("never concurrently with another mailbox message (the framebuffer driver owns the one message buffer)"). The general statement is `am_fb_rpi4.c:807` ("THE ORDERING IS THE CALLER'S … g_mbox is this driver's ONE"). m-2. |
| 11 | **`main.c:1721` — the load runs "in the Kickstart stage, before the framebuffer and audio devices are initialised … so no audio FIFO is live"** (`:220-223`) | **FALSE: B-1.** |
| 12 | **"on the precedent of `am_fb_rpi4.c`'s mailbox wait (the hook every 1,024 polls)"** (`:232-233`) | **MISATTRIBUTED: B-2.** |
| 13 | `tools/check_rpi4_boot_image.sh:98-99` enforces the `0x10000000` bound (`:249`) | **ACCURATE.** Line 99: `-lt $(( 0x10000000 ))`. |
| 14 | ".bss about 1.52 MiB" (`:247-248`) | **UNIT WRONG** (m-1). |
| 15 | Vendor driver: 32-bit writes only, shadowed BLOCK_SIZE/COUNT/TRANSFER_MODE, four-clock pause at ≤ 400 kHz, 200 kHz minimum (`:185-189`) | **ACCURATE.** All four blocks are exact substrings of `sdhci-iproc.c` (`8a415189…` **matches**), `host->clock <= 400000` at the `writel` helper, `return 200000;` at `:181`, and the bcm2711 ops use these accessors (`:273-291`). |
| 16 | Board: card powered from the expander, both regulators boot-on, no card-detect (`:50-52`, `:197-202`) | **ACCURATE.** `rpi4b.dts:24-45, :189-192`; `gpio-line-names` "VDD_SD_IO_SEL" at 4 and "SD_PWR_ON" at 6 (`:62-69`). |
| 17 | GIC SPI 126 = INTID 158 = VC IRQ 62 (`:204-206`) | **ACCURATE.** |
| 18 | FAT spec identity (`:100-103`), "zero occurrences of MBR or Master Boot Record" (`:108-109`) | **ACCURATE** on the recovered text (m-5 on the method). |
| 19 | **"grants a royalty-free licence to reproduce the specification for creating compliant products and a covenant not to sue over compliant implementations, subject to limitations in its Sections 1(c)–(f), which are reproduced in the evidence file"** (`:116-121`) | **Sections reproduced: TRUE** (1(a)-(f) and 2-11 present, exact against `fatgen103.txt`). **Summary of the grant: NOT CARRIED: B-3.** |
| 20 | "It follows the pattern of the display and audio sinks and the input bridge (ADR-0044, ADR-0046, ADR-0034)" (`:353-354`) | **PARTLY FALSE.** All three are declared in `include/aminds/` (`am_display_sink.h:69`, `am_audio_sink.h:71`, `am_input_bridge.h:36`; ADR-0044 `:50`), the placement D9 explicitly rejects. Part of B-4. |
| 21 | D7.1 "edited its DMA ranges (the vendor device tree says so)" (`:314-315`) | **OVERREAD.** The dtsi comment says the firmware edits a device-tree **property** (`dma-ranges`). That is not controller state, and it conflicts with the ADR's own "loads no DTB". m-3. |
| 22 | ADR-0055 D2 unamended (`:14-15`, `:273-276`) | **ACCURATE** as to ADR-0055. **"Amends: nothing" is not accurate** as to ADR-0008 (B-4) and possibly the Manifest (C-5). |

---

## 6. Gate 0 Research Protocol audit

**Family A: completeness.**

- **A-i: MET for the datasheet; PARTIAL for the vendor corpus.** The alias
  sweep is complete and reproduces. For the vendor artifacts D2 is built
  on, the record shows five hand-picked files and no search. The board
  file the record itself quotes pulls in `bcm2711-rpi.dtsi`,
  `bcm270x.dtsi` and `bcm2711-rpi-ds.dtsi` (`rpi4b.dts:5-12, :263`).
  Those are on-topic nodes that may further modify `&emmc2` (bus width,
  signalling modes), and they are not dispositioned. C-14.
- **A-ii: MET for the datasheet** (`resweep:107-123`, every family).
  **NOT MET for the vendor corpus** (no disposition list).
- **A-iii: MET.** Both completeness claims are withdrawn in place, and the
  118-tag enumeration is explicitly "only a lower bound".
- **A-iv: MET** (164 pages, text-layer survey stated). **A-iv-quater:**
  Figure 7's GIC ranges were read from the figure's text layer, not the
  image. That is non-load-bearing because the driver polls (m-7).
- **A-iv-bis / A-iv-ter / A-iv-quinquies: MET by reproduction.** My
  separate matcher reproduces every count. The FAT "MBR = 0" absence
  runs over a strings-recovered binary `.doc`, which is an A2-type risk
  the record states. A second mechanism was available and is not cited:
  the document's own table of contents (recovered text) lists fifteen
  sections, none about partitions (m-5).
- **A-v: MET.** Absence statements carry adjacent content, for example
  what `BPB_HiddSec` does say about "the partition that contains this FAT
  volume".

**Family B: weighting.**

- **B-i: PARTIAL.**
  - *EMMC2 at 0x7E340000 is the card-slot controller:* a single vendor
    artifact family, cross-checked against the datasheet's interrupt row
    and the mailbox's EMMC2 clock. Consistent, not discriminating. It is
    also **not named as a hypothesis** (C-2).
  - *HYP-SD1's access rules:* one driver comment, with nothing
    independent against it. That is acceptable only because it is a
    hypothesis, and the ADR over-claims how it closes (C-1).
  - *Cross-commit drift:* the five vendor sources sit at five different
    commits (2021-06-15, 2024-03-05, 2024-10-22, 2024-12-03, 2025-01-10)
    and their mutual consistency is not evaluated (C-14).
- **B-ii: n/a.**
- **B-iii: MET.** "Two artifacts" is corrected in place.
- **B-iv: n/a.**

---

## 7. D1: is §4.3.1's reliability evaluation performed?

- **D1.1: performed.** The conditionality on HYP-SD1 and the
  "Simplified" abridgement are both named, with a return path if a
  section is missing. Missing: the document's **identity** (title and
  version). Attempt 1's C-2 standard, applied to the FAT document, was
  not applied here (C-5).
- **D1.2: performed, thinly.** "Every card this board will see claims to
  follow" is reputation. The failure mode (a card that deviates) and the
  refusal to retry around it are real evaluation. The identity is
  missing, as for D1.1.
- **D1.3: reliability performed; terms misrepresented (B-3).**
- **D1.4: performed.** Pinned commits, quoted not copied, never a code
  donor, hypothesis grade only. Cross-commit consistency is missing
  (C-14).
- **D1.5: the recommendation is not honest about what (ii) does not
  establish (C-4).**
- **What D1 asks for is ambiguous (C-5).** "Join §4.3.1's host-platform
  group" (`:423-424`) means an edit to the Manifest's normative list, as
  the 2026-08-25 precedent was. "Additional information sources … when
  their reliability is evaluated" is the route that needs no Manifest
  edit. The ADR evaluates reliability as if taking the second route while
  asking for the first, and it declares "Amends: nothing".

---

## 8. HYP-SD1 and HYP-SD2: marked, gated, or relied upon?

- **Marked:** yes, by name, at every use (`:65-70`, `:183`, `:254`,
  `:320-321`, `:409-410`).
- **Gated:** "neither becomes an architectural dependency until D8's first
  boot confirms it" (`:69-70`), plus "the release returns to this ADR"
  (`:395-397`). That is the right sentence. The architecture Francesco
  ratifies (D3, D5, D9) does not depend on SDHCI's layout, only the
  driver internals do. So the §4.3.1 dependency sentence is respected at
  the architectural level.
- **Relied on as if confirmable when it is not:**
  - **HYP-SD1's access constraints cannot be confirmed by D8.** A driver
    that shadows writes and pauses at low clock works whether or not the
    lost-write defect exists. Boot 1's success is an abstention on that
    half of the hypothesis, and B-iii's rule applies to observations as
    much as to sources. The register row nonetheless lists "D8 boot 1" as
    the trigger (`:409`), and D7.3 promises "the access constraints, as
    observed" (`:320`). C-1.
  - **HYP-SD2 is confirmed for one card's partition table.** It says
    nothing about which layouts are accepted or refused on the next card,
    and D1.5 calls the confirmation "decisive" (`:150`). C-4.
- **Unnamed hypotheses:** the vendor-only facts that EMMC2 is at legacy
  `0x7E340000` and is the card-slot controller, and the board's power and
  card-detect description, which D2 turns into decisions ("Power is not
  switched", "No card-detect"). Context item 4 grades their evidence as
  hypothesis-grade. §4.3.1's "explicitly marked as hypotheses" asks for
  more than an evidence grade in a context list. C-2.

---

## 9. D2/D3/D5 against the code

**The stop point (D3, C-SW1).**
- **Governor re-prime: CORRECT and supported.** `gov_prime`
  (`main.c:816-821`) clears `g_gov.primed`, and `gov_deadline`
  (`:825-834`) re-anchors `t0`/`cck0` at the next field. Deadlines
  restart from resume, with no catch-up. One side effect must be stated
  at Gate 1: `gov_prime` also resets `back_parity` (ADR-0052 A1.1).
- **Resume is more than the governor: NOT ADDRESSED.**
  `am_audio_rpi4_elastic_field` (`am_audio_rpi4.c:768-800`) will see a
  drained ring and clamp the resample step at its ±2 % limit, then slew
  back. `gov_prime` touches none of that. The ADR-0056 D8 instruments
  the Kickstart stage prints every 5 s (`ks_on_status`) will also count
  the stop's hold as starvation. C-8.
- **Audio during the stop: MISSTATED.** On the DMA path the chain holds
  the last delivered pair (`am_audio_rpi4.c:22-26`; ADR-0046 R1, which
  chose hold precisely because "a forced-silence gap" clicks). "Fed …
  then with silence" (`:234-235`) is either a new convention contradicting
  a ratified one, or a loose word for hold. C-8.
- **The drain precedent: MISATTRIBUTED (B-2).**
- **C-SW1's classification as a platform convention: CORRECT.** The guest
  cannot observe the stop: its time base is emulated CCK, and the RTC
  window reads $0000. That is exactly Francesco's 2026-09-05
  presentation-vs-machine classification rule. **Its stated reason and
  its trigger are wrong** ("software that measures insertion time would
  see the difference" cannot happen in this machine), **and the real
  departure goes unnamed**: real-time fidelity, and a visible and audible
  freeze of as-yet-unbounded length. C-9.

**PIO and the buffer.**
- PIO with no DMA and no ADMA makes the buffer CPU-only, so no
  cache-coherence treatment is needed. **CORRECT.**
- `.bss` measured on three images: `build-rpi4-merged` 1,514,784 bytes,
  `build-rpi4-a1-ON` 1,515,528 bytes, which is **1.445 MiB** (1.52 *MB*).
  `_stack_top` is 0x2741e0 to 0x279eb0. Adding 901,120 bytes keeps it
  near 0x358000, far inside `0x10000000`. The conclusion holds; the unit
  does not (m-1).

**Load timing (D3): FALSE ON THE CODE (B-1).**

**D5 write-back timing: no field-deadline contradiction survives.**
Every post-load card access is at a stop point with the governor
re-primed afterwards, and alternative (J) is consistent with that. The
Kickstart runner owns the loop in `src/hal/rpi4/guest.c`
(`guest_run_kickstart`, `:749`, with its `on_field`/`on_status`
callbacks), so a stop point can be inserted without touching
`src/machine/`. Gate 1 must say at which callback.

**D5's safety argument: one of its guards has no referent on the only
FAT type D4 accepts (C-6).**

---

## 10. D9 against §14.3, ADR-0008 and R0462

See B-4. In short:
- **Placement.** `src/hal/` satisfies "the machine must never see it", but
  it is not the location ADR-0008 ratified (`include/aminds/hal/`) and not
  the location of the three precedents it claims to follow.
- **Purpose.** R0462's drive layer is machine code, so it cannot consume
  D9. The host implementation actually serves the HAL-side integration
  (the stop point, the write-back guards, the FAT layer), not R0462.
- **Ownership.** The image bytes have three owners in three decisions.
- **Relation to R0462.** The R0463 release document itself already said
  R0462 tests against "an ADF supplied by a test harness"
  (`R0463_SD_Storage_Path.md:84-89`), which is the coherent version.

---

## 11. The register

Every row carries an owner and a trigger. Several are defective, and
rows are missing:

- **C-SW1:** the trigger cannot fire (C-9). The owner "R0463, with R0462"
  is two owners, which is none.
- **HYP-SD1:** its trigger is non-discriminating for half of it (C-1).
- **FAT32 only, write-back crash window, HYP-SD1/SD2:** the owner
  "R0463" becomes a frozen release at Gate 5, but the triggers ("a card
  whose boot partition is FAT12/16", "an image found damaged") fire
  after it. Name the owner that survives freeze (the Platform Input
  release flow).
- **MFM decoder, "scope, R0462, trigger this ADR's ratification":**
  redundant. R0462 already carries MFM encode **and decode** and the
  write path (`PLATFORM_INPUT_MILESTONE_STATE.md:52`; R0462 gaps 2 and 7).
  As worded, ratifying this ADR assigns scope to another release (the
  C-15 shape again, in miniature). Drop it or re-word it as a pointer.
- **Missing rows (C-10):**
  - 3.3 V signalling only (the ADR's own choice);
  - PIO only;
  - polled, no interrupt;
  - D1.4's terms;
  - "masters live elsewhere" (a convention placed on Francesco);
  - **changes lost if the card is unplugged before the write-back line**
    (distinct from the crash window);
  - D7.1 and D7.5 as VERIFY rows, D7.5 with a bound;
  - the signalling-voltage VERIFY (C-11);
  - the unnamed vendor-only hypotheses (C-2).
- **The live register:** at Gate 5 these rows go into
  `PLATFORM_INPUT_MILESTONE_STATE.md`'s register, not only the ADR (the
  standing owner-and-trigger rule). Today `:53` summarises R0463 in prose.

---

## 12. Findings

### BLOCKING

**B-1 — `main.c:1721` does not carry the claim, and the claim is false on
the code.** ADR `:220-223`: *"in the Kickstart stage, before the
framebuffer and audio devices are initialised
(`src/hal/rpi4/main.c:1721`), so no audio FIFO is live."*

**What line 1721 actually is.** It is the **R0447 LISTEN** stage's
`if (am_fb_rpi4_init(&g_fb) == 0 && am_audio_rpi4_init(&g_audio, g_dma_mask) == 0)`,
under the banner at `:1720`. The Kickstart stage's device initialisation
is at `:1864`.

**The stage order in the Kickstart image.** Tracing `kernel_main`'s
preprocessor guards shows that no `#if` excludes the bring-up stages from
the Kickstart build. The code's own comment at `:1855-1857` says it
outright: *"the bring-up stages and the R0447 scale above run first …
then Kickstart 1.3"*. So before the Kickstart stage is entered:
- the R0436 stage has initialised the framebuffer (`:1322`);
- the R0438 stage has initialised audio and **installed the audio drain
  as the mailbox and UART wait hooks** (`:1529`, `:1533`), with the
  comment *"The hook is installed once and stays … in every later
  stage"*;
- LISTEN (`:1721`) and MUSIC (`:1800`, unless `AMINDS_NO_MUSIC`) have
  re-initialised both and run paced audio.

**Why it matters.** "Before the framebuffer and audio devices are
initialised" is false for any placement inside the Kickstart stage. This
is the repair for attempt 1's C-7, so C-7 is not repaired. It is BLOCKING
under §6.4 and Francesco's 2026-09-06 ruling regardless of consequence,
and here the consequence is real: the load inherits live wait hooks and a
device that has already run.

**Repair.** Choose one, and cite the line that actually carries it:
- load before the R0436 stage (`:1318`), so that no device exists;
- or load inside the Kickstart stage with the drain hook stated as live,
  in which case the load loop needs the same drain discipline as a stop
  point.

**B-2 — "`am_fb_rpi4.c`'s mailbox wait (the hook every 1,024 polls)"
describes a behaviour that function does not have.** The mailbox wait,
`mbox_call` (`am_fb_rpi4.c:168-199`), calls `g_wait_hook` on **every**
iteration of both status polls. The 1,024 cadence belongs to a different
function, `fb_clean_lines` (`:141`, `:153-166`), the ADR-0052 A1 D-cache
clean, which calls the hook every 1,024 *cache lines*.

For the record, the error originates in attempt 1's own prose
(`gate2_review_attempt1.md:255-256`, "calls its wait hook every 1,024
status polls"), and revision 3 inherited it. That explains the defect; it
does not downgrade it. The ruling is explicit that precedent does not
downgrade a misattribution.

**Why it matters.** Gate 1 is told to derive the stop-point drain bound
"on the precedent" of a cadence the precedent does not have.

**Repair.** Cite `fb_clean_lines` for the 1,024-line cadence, or
`mbox_call` for per-poll, and say which the storage wait follows.

**B-3 — D1.3 tells Francesco the agreement grants what it does not grant
for this use.** ADR `:116-121`: the agreement *"grants a royalty-free
licence to reproduce the specification for creating compliant products and
a covenant not to sue over compliant implementations, subject to
limitations in its Sections 1(c)–(f)"*.

What the evidence file actually carries (`microsoft_fat32_spec_identity_and_agreement.txt:236`,
exact against `fatgen103.txt`):
- **1(a)** licenses reproducing *the Specification* "solely for the
  purposes of creating portions of products which comply with the
  Specification in unmodified form". It is a copyright licence to copy
  the document, not to implement it.
- **1(b)** is a covenant not to sue under "Necessary Claims" (patent
  claims filed on or before December 31, 2010), for "portions of products
  which comply with the Specification in unmodified form". It does not
  cover "compliant implementations" generally.
- **1(e)**, decisively: *"Each of the license and the covenant not to sue
  described above shall be conditioned on and limited to the sale,
  distribution, or other disposition of such compliant portions of
  products that are usable only by the firmware during the boot process
  and shall not extend to any purpose other than: (A) to create portions
  of an operating system … to directly interact with a firmware
  implementation of … EFI … and … UEFI …; (ii) … to emulate an
  implementation of the UEFI Specifications; and (B) to create firmware,
  applications, utilities and/or drivers that will be used and/or
  licensed for only the following purposes: (i) to install, repair and
  maintain hardware, firmware and portions of operating system software
  which are utilized in the boot process; …"*

**The consequence.** A bare-metal Amiga platform reading and writing ADF
images on a FAT32 partition at run time is, on the face of this text,
outside every purpose 1(e) lists. Accepting the agreement would therefore
bind the project to its obligations (for example 2(b), destroy all copies
on termination; 5, export) while granting it, on its own terms, **neither
the licence nor the covenant** for Aminds' purpose. The ADR's summary
says the opposite and defers the limitation to "must be read before
accepting". D1's question 1 asks Francesco to accept this agreement
(`:425-427`), so the decision is handed over with a materially inaccurate
explanation of the document it cites. A misattribution of what a cited
document says is blocking under the 2026-09-06 ruling. It also breaches
the standing rule that every ratification carries its own accurate
explanation.

**Repair.**
- State what 1(a), 1(b) and 1(e) actually grant and exclude, and what
  acceptance would and would not give the project.
- Separate "use the document as a reference for the on-disk format" from
  "hold a licence or covenant".
- Say plainly that the session's download may already be acceptance
  under the agreement's own sentence, and that the field-of-use limit is
  unaffected by that.

This review asserts nothing about the patent status of any FAT or
long-name claim, or about what law requires. It asserts only that the
ADR's summary is not what the text says. Whether an alternative source
for the on-disk format should be weighed is Francesco's call once the
summary is accurate. ECMA-107 covers FAT12/16 only, so it does not
answer FAT32 or LFN; if it is mentioned, say so.

**B-4 — D9, the new HAL boundary Francesco is asked to ratify, is not
coherent with D3, with its own purpose, or with ADR-0008.** Four defects,
each on the surface D9 exists to define:

1. **State ownership (§15.6).** D3 (`:246-247`): *"One static buffer …
   in the Pi 4 storage driver's `.bss`."* D9 (`:350`): *"load a whole
   file into a caller-owned buffer."* D5 (`:268-270`): R0462's decoder
   applies the guest's writes to that image. The diskette's bytes are
   the medium state the machine mutates. A HAL driver's private `.bss`
   cannot be both the caller-owned target of its own interface and the
   medium R0462's model writes into.
2. **Purpose (§14.3).** D9 places the interface under `src/hal/` because
   "the machine model must never see it" (`:348`). It then says the host
   implementation "is what lets R0462's drive layer be tested without a
   board" (`:352-353`). R0462's drive layer is machine-side, and by D9's
   own rule it can never call D9. Either the rationale is wrong or the
   placement is.
3. **ADR-0008.** Its Decision (`0008:62-67`) reserves
   **`include/aminds/hal/`** as "the future home for that interface
   header once a real consumer exists". D9 puts the first new HAL
   interface since ADR-0046 somewhere else, silently, while the ADR's
   header says "Amends: nothing" (`:14`).
4. **"Follows the pattern of … ADR-0044, ADR-0046, ADR-0034"** (`:353-354`).
   All three live in `include/aminds/` (§5 row 20). D9 rejects exactly
   that placement and claims their pattern.

**Repair (the decision is the author's, and then Francesco's).**
- **Ownership:** name one owner of the 901,120 bytes. The coherent
  reading is that the machine's medium container (R0462) owns them, that
  D9 loads into and writes back from a caller-supplied buffer, and that
  the HAL integration layer passes the medium's buffer through.
- **Location:** put the interface where ADR-0008 reserved it, or amend
  ADR-0008 explicitly with the reason. Visibility to `src/machine/` is
  enforced by include discipline and review, not by directory name
  alone, and the reason has to say which.
- **Host implementation:** restate what it serves (the stop-point
  integration, the FAT layer, the write-back guards) and drop the R0462
  claim.

### CONDITIONS

- **C-1. HYP-SD1 has two halves, and only one can be confirmed.**
  - **The layout half** ("registers mean what D1.1 says") is confirmed
    where D8 exercises it.
  - **The access half** (32-bit only, shadowing, low-clock pause) is a
    conservative workaround adopted from one vendor comment. A working
    boot neither confirms nor refutes it.

  Split the row. Carry the access half as a **convention with a
  trigger**: a D1.1 or board observation that contradicts it, or a
  measured performance cost that makes it worth testing. Reword D7.3,
  which currently promises the constraints "as observed".
- **C-2. Name the unnamed hypotheses.**
  - EMMC2 at legacy `0x7E340000` is the card-slot controller (vendor-only).
  - The board supplies are boot-on and not switched through the SoC.
  - There is no card-detect.

  Each is confirmable by D8 boot 1: the pre-touch register dump plus the
  hash confirms the address and the wiring. Record them so, rather than
  as unmarked D2 facts.
- **C-3. D2's second Low-Peripheral leg is unsupported.**
  - *Legacy status:* the `arm_peri_high` text is from the **Legacy
    config.txt options** page. The vendor's own
    `what_is_config_txt.adoc` says those options "are no longer
    officially supported". The evidence file names the path
    (`rpi_config_txt_boot_loading.txt:14-17`); the ADR does not say it.
  - *"Loads none":* `config.txt` not naming `device_tree` does not
    establish that no DTB is loaded, because the firmware loads a DTB
    from the boot partition by default. Nothing in the record shows the
    card's file set.

  The validated-observation leg carries the conclusion on its own. Keep
  that leg; drop or qualify the other.
- **C-4. D1.5 must say what (ii) does not establish.**
  - *No provenance for the constants:* under (ii), the MBR constants
    (entry offsets, the entry layout, partition type codes, the
    signature) enter the code with **no documentary source at all**.
    "Sixteen bytes of well-known layout" is reputation, which Gate 0's
    own record rejects as a basis (`research_gate0.md:90-93`).
  - *One card only:* the hash confirms one card's layout, not the
    accept/refuse rules for the next.
  - *(i) is understated:* "(i) adds … no additional certainty" is false.
    It supplies provenance and generality.
  - **Unweighed option (iii):** source HYP-SD2's content at hypothesis
    grade from the D1.4 class Francesco is already asked to admit (a
    pinned vendor partition parser, quoted, never copied). Add a
    **run-time consistency check D1.3 already carries**: `BPB_HiddSec`,
    *"Count of hidden sectors preceding the partition that contains this
    FAT volume"*, must equal the MBR entry's starting LBA. That turns a
    one-card observation into a sourced check on every card.

  Recommend with all three on the table.
- **C-5. Settle what D1 amends, and name D1.1/D1.2.** State whether D1.1,
  D1.2 and D1.3 enter §4.3.1's normative list, which is a Manifest text
  change with the 2026-08-25 precedent, or are "additional information
  sources" with evaluated reliability, which needs no Manifest edit. If
  the former, correct "Amends: nothing". Give D1.1 and D1.2 the same
  identity standard as D1.3: title, version, publisher, and a sha256
  pinned at receipt.
- **C-6. D5's guards on FAT32.** Guard 2, "outside the reserved sectors,
  both FATs and **the directory region**" (`:287-289`), describes a
  FAT12/16 layout. The FAT specification says *"on a FAT32 volume
  RootDirSectors is always 0"* and *"For FAT32, the root directory can be
  of variable size and is a cluster chain, just like any other directory
  is"* (`fatgen103.txt`). D4 accepts FAT32 only, so the "directory
  region" has no extent, and the guard protects neither directories nor
  `kernel8.img`'s clusters.
  - **Restate the guards:** each target cluster is a member of the chain
    captured at load; cluster numbers lie within the valid data range;
    each LBA lies at or above the data region's first sector and inside
    the partition's bounds.
  - **Qualify the claim:** "it cannot reach `kernel8.img`" (`:283-284`)
    holds only if the cluster-to-LBA mapping is correct, which D8 and
    C-7 must establish. Say so.
- **C-7. Pre-declare host acceptance for the write path.** D8's host list
  has no write-back test at all, yet the write path is the highest-
  consequence code in the release. Minimum:
  - write-back over a **fragmented** chain;
  - **every sector outside the chain byte-identical** before and after,
    across the whole synthetic card image, `kernel8.img`-equivalent
    included;
  - every guard's abort path exercised, including a directory-entry size
    mismatch and an out-of-chain LBA;
  - no write-back while a guest write is in flight.
- **C-8. Audio across a stop, stated against the ratified policy.**
  - Say that the device **holds** the last pair (ADR-0046 R1), or declare
    and justify a new convention.
  - Define resume for the elastic controller and ring (re-prime to target
    fill, or accept and bound the ±2 % clamp's slew).
  - Say how the ADR-0056 D8 counters in the Kickstart status line treat a
    stop.
- **C-9. C-SW1: correct the reason, name the real departure, fix the
  trigger.**
  - *Reason:* the guest cannot observe a stop in this machine (emulated
    CCK time base; RTC placeholder reads $0000, `am_memory.h:18-20`).
  - *Real departure:* from the 2026-09-04 real-time-fidelity ruling, as a
    host-visible freeze.
  - *Triggers:* concrete and able to fire:
    - (a) D7.5's measured stop duration exceeds a bound Gate 1
      pre-declares before boot 2;
    - (b) any RTC model or other host-wall-clock coupling enters the
      machine;
    - (c) Platform Input's keyboard or mouse ingest runs during the
      Kickstart loop. The run does not ingest input today: `guest.c`
      has no input path, and `main.c:1103-1116` ingests only in its own
      stage. Once it does, input arriving during a stop must be buffered
      or its loss declared.
  - *Owner:* one owner.
- **C-10. Complete the register** (§11's missing rows; owners that
  survive freeze; the MFM row reworded; rows into the live register at
  Gate 5).
- **C-11. Two VERIFY items.**
  - (a) **Signalling voltage as found**, before the first command:
    SDHCI Host Control 2's 1.8 V enable, with the expander line-4 state
    as a diagnostic. D2 permits neither 1.8 V operation nor a power
    cycle, so a card the firmware left in 1.8 V signalling would be
    unrecoverable by this driver. Declare its failure message.
  - (b) **Firmware revision** printed at boot 1 (the committed mailbox
    document's "Get firmware revision"), so the vendor artifacts'
    2021-2025 commits can be related to the firmware actually on the
    card.
- **C-12. The Release Document is stale against the ADR (send it back to
  Gate 0).** `R0463_SD_Storage_Path.md:62-67` still says *"The release
  opens read-only"*, and its Objective (`:97-104`) is list-and-read,
  *"That is all."* Revision 3 adds persistence, stop points and a new HAL
  interface. Under §11.1 the Release Document outranks the specifications
  Gate 1 will write. Amend its objective, scope, exclusions and
  validation expectations (§28.3) before Gate 1. (R0462's document
  carries the same stale "read-only" sentence at `:123-124`; that is
  R0462's to fix.)
- **C-13. Name the machine-side signals and their owners (§16.3).**
  - The write-back fires once "the guest's disk-write activity has been
    quiet" (`:292-293`), a signal only R0462's medium can provide.
  - A swap needs a user command path and a medium eject/insert interface.

  Neither interface is named, and neither owner is. State that R0463
  implements the stop mechanism and the write-back but **not** swap. Say
  which release defines the medium's dirty/quiet query and the swap
  command. Record that as a cross-release dependency, not a register
  row with a ratification trigger.
- **C-14. Vendor corpus: search, dispositions, drift.**
  - Show the search for `emmc2`/`bcm2711-emmc2` across the pinned vendor
    trees, with a disposition per file. At minimum it must cover the
    board file's own includes (`bcm2711-rpi.dtsi`, `bcm270x.dtsi`,
    `bcm2711-rpi-ds.dtsi`).
  - State the consistency of the five pinned commits, or re-pin them to
    one.
  - The resweep's reason "no GPIO pin-mux for it" (`resweep:115-116`)
    rests on the board file alone. Qualify it.

### Minor

- **m-1.** ".bss about 1.52 MiB" should read **1.445 MiB** (1,514,784 /
  1,515,528 bytes in two current images; that is 1.52 MB). The conclusion
  is unaffected. (`link.ld:88`'s "1.375 MiB" comment is stale too; it is
  not this release's to change.)
- **m-2.** Cite `am_fb_rpi4.c:807` beside `main.c:570-578` for the general
  mailbox ordering rule.
- **m-3.** D7.1's "edited its DMA ranges": the vendor text describes
  editing a device-tree property, not controller state, and it conflicts
  with D2's "loads no DTB". PIO also makes DMA ranges moot. Reword.
- **m-4.** "The table is sixteen bytes" (`:149`): each of the four entries
  is sixteen bytes.
- **m-5.** Cite the FAT document's own table of contents (fifteen
  sections, none about partitions) as the second mechanism behind "MBR =
  0" over a strings-recovered `.doc`.
- **m-6.** `rpi4b_board_dts_sd_supplies.txt` has a section headed
  "verbatim: the GPIO expander line names" that carries a repeated
  regulator fragment, not the names. The names are in `rpi4b.dts:62-69`
  ("VDD_SD_IO_SEL" at 4, "SD_PWR_ON" at 6); quote them.
- **m-7.** Figure 7's SPI ranges were read from its text layer
  (A-iv-quater). Non-load-bearing because the driver polls; say so.
- **m-8.** D2 "Clock through the mailbox": say whether the driver **sets**
  the EMMC2 base clock or only reads it back. Re-clocking a controller
  the firmware left running is part of D7.1's question.

---

## 13. Does this need an ADR, and does anything go backward?

**An ADR is required, unambiguously.** A new HAL boundary (§6.3,
§14.4), a proposed change to §4.3.1's source list, a new admitted
secondary class, and a deliberate suspension of machine time each trigger
§7.5 on their own. **Keeping the release separate from R0462 remains
right under §28.3.** The write-back belongs in R0463 (the same storage
subsystem, and persistence ships with it by Francesco's requirement). The
guest-write decode, the medium's dirty/quiet signal and swap belong in
R0462 (C-13).

**What goes backward:**
- **To Gate 0:** the Release Document (C-12), and the vendor-corpus
  search and dispositions (C-14).
- **To the ADR (this Gate):** B-1…B-4, C-1…C-11, C-13.
- **To Gate 1, later:** nothing yet. The drain bound, the quiet interval,
  the stop-duration bound (C-9a) and the resume procedure (C-8) are Gate
  1's to derive, and must not be derived before B-1 and B-2 are
  corrected, since both feed them.

---

## 14. Gate 3's model: decided

**Opus, under the Gate Model Policy's ordinary escalation** (rule 13:
decided once at Gate 0 and applied across Gates 2-4). This is confirmed
on the merits, not only inherited:
- the release writes to the card the machine boots from;
- it drives a peripheral whose access rules are hypothesis-grade;
- it inserts a deliberate stop into the governor and audio loop that
  every Kickstart run depends on.

Those are new-mechanism risks, not transcription, so Sonnet is not
sufficient. **Fable is not warranted for Gate 3 as a whole.**
`gate-deep-investigation` is reserved, per rule 13's second bullet and
rule 14's recording duty, for one specific finding, of which two are
foreseeable:
- D7.1's firmware hand-over state, if boot 1's pre-touch dump does not
  answer it;
- any boot observation that refutes HYP-SD1, HYP-SD2 or a C-2 hypothesis.

---

## 15. What is right, and should survive

- **The five attempt-1 repairs are real.** Every count, hash and
  verbatim block I could reach reproduces exactly. `bcm2711_sd_alias_resweep.txt`
  is now a model A-ii artifact.
- **The persistence design is sound in shape.** RAM overlay, in-place
  same-size write-back, no allocation, FAT and directory never modified,
  and the (H) temp-file-and-rename rejection correctly argued.
- **Every post-load card access at a stop point, with the governor
  re-primed rather than caught up**, is the right mechanism, and the
  code supports the re-prime exactly.
- **Classifying C-SW1 as a platform convention is correct.** Only its
  reason and trigger need fixing.
- **D8's two-boot pair with a power cycle** is the right acceptance, and
  printing the controller before touching it honours the one-sitting
  rule.
- **Refusing FAT12/16 and non-DD sizes with a printed message** rather
  than half-supporting them is the right application of §6.5.
- **The disclosures:** the session's download under the Microsoft
  agreement, and the UEFI 403 that was not circumvented. Honest, and in
  the right place. B-3 is about the summary next to the disclosure, not
  the disclosure itself.

---

## Gate 2 verdict: a recommendation for Francesco's approval

**FAIL.**

This is a recommendation, not a gate-pass. Final authority over
architecture, ADR ratification and release approval rests with Francesco
(Manifest, *Human and AI Collaboration*; Roadmap §3). I may propose and
analyse; I may not pass this gate.

**What must change before Gate 2 can be re-attempted:**

1. **B-1:** place the load where the cited line actually shows it, or
   state the live hooks, and cite a line that carries the claim.
2. **B-2:** correct the drain precedent (`mbox_call` per poll, or
   `fb_clean_lines` per 1,024 lines) and say which the storage wait
   follows.
3. **B-3:** restate the Microsoft agreement's grants with 1(a), 1(b) and
   1(e) as written, and what acceptance would and would not give the
   project, before D1 asks Francesco to accept it.
4. **B-4:** one owner for the image bytes; D9's location reconciled with
   ADR-0008 (followed or explicitly amended); the host implementation's
   purpose restated without R0462's drive layer.
5. **C-1…C-14:** applied, or each declined with a reason on the record.
   C-12 (the stale Release Document) must be amended before Gate 1.

On the evidence of this attempt, the repair path is short and entirely
textual or design-local. If B-1…B-4 are repaired, I expect a third
attempt to reach **PASS WITH CONDITIONS**: the direction of revision 3 is
right, and the record is now close to the standard the protocol asks for.
