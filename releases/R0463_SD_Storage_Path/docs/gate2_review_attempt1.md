# R0463 — Gate 2 Architecture Review, attempt 1 (BLIND)

**Model and effort in force:** Opus 5 (`claude-opus-5`), the
`gate-architecture-review` subagent's frontmatter default. The Machine
Timing design-phase override does not apply (that phase closed
2026-08-24; this is a Platform-Output-era release), so the Gate Model
Policy's ordinary rules govern and no Fable substitution was attempted
or required. No fallback was observed. Settings read, not assumed:
`.claude/settings.json` carries a `permissions` block and no model pin;
`~/.claude/settings.json` carries no `effortLevel` key.

**Reviewed:** `docs/adr/0059-sd-storage-path.md` (PROPOSED 2026-09-12,
revision 1), `releases/R0463_SD_Storage_Path/R0463_SD_Storage_Path.md`,
`releases/R0463_SD_Storage_Path/docs/research_gate0.md` and both files in
its `docs/sources/`.

**Method.** Every citation was opened. The BCM2711 text was regenerated
independently from the PDF with
`releases/R0454_Audio_DMA_Delivery/docs/sources/extract_pdf_text.py`
(PDF sha256 `d6e16ea0…dcdc78`, matching the evidence file's header) and
re-swept with my own patterns rather than the record's. The mailbox
document was re-counted token by token. The governor, the audio drain,
the mailbox transport, the MMU map and the linker layout were read in
`src/hal/rpi4/`. Nothing below is taken from the record's prose.

**Summary verdict up front: FAIL.** The engineering judgement in this
ADR is, in my reading, substantially right — D3 (read once, in full,
before the machine runs) is the correct decision and it is correctly
argued; D4's scope discipline is right; D5 identifies a real fidelity
point nobody had noticed. What fails is the record: **five blocking
defects**, four of them of the exact class that failed three of the last
four ADRs at their first Gate 2 — a citation that does not carry the
claim, and a completeness claim that the repository itself disproves.
One of the five (B-5) is not documentary at all: an alternative that, if
it works, deletes this release and the §4.3.1 act it asks Francesco for.

---

## 1. What is genuinely new

Gate 0's escalation finding is not re-litigated. Stated precisely, the
new surface is:

1. **The first storage path in the HAL.** `src/hal/rpi4/` has display,
   audio, UART, keyboard, MMU and boot; a repository-wide sweep for
   `emmc|sdhci|sd_card|sdhost` across `src/`, `include/` and `docs/adr/`
   returns nothing outside ADR-0059 itself — verified, the release
   document's claim holds. §14.4 lists "storage interfaces" among HAL
   responsibilities and no release has ever built one.
2. **The first peripheral this project will drive whose register map is
   not in an admitted source.** Every previous driver (PL011, PWM,
   DMA-Lite, mailbox framebuffer) came out of the BCM2711 datasheet.
   This one cannot: confirmed independently below.
3. **The first proposed extension of §4.3.1's source list since
   2026-08-25** — a governance act, not an engineering one.
4. **No new CPU state and no new machine state.** `src/machine/` is
   untouched; I confirm that as the correct boundary. The one machine-side
   consequence (D5's `WPRO*`) is correctly identified as R0462's, and
   incorrectly packaged (C-15).

---

## 2. Priority Order (§7.3) — where this release sits

- **Historical Fidelity.** Not engaged by D2/D3/D4 at all: the SD card is
  not part of the reconstructed machine, and nothing about it may reach
  `src/machine/` (§14.3). It *is* engaged by D5, and D5's instinct —
  refusing to let guest writes vanish silently — is the right reading of
  the priority order. Its chosen answer is not the only faithful one
  (C-15).
- **Architectural Correctness.** This is where the ADR is thinnest. It
  names no HAL interface, no buffer owner, no transfer mode, no mailbox
  ownership rule (C-5, C-6, C-10). For a Gate 2 whose subject is a new
  architectural surface, the surface is the part that is missing.
- **Maintainability.** D2's "spelled once, with the derivation attached"
  and D4's absent-rather-than-stubbed discipline are exactly right.
- **Reproducibility.** D8's hash equality is a genuinely good acceptance
  criterion: one comparison covers the partition walk, the chain walk and
  every byte. Keep it.
- **Performance.** D3 removes the card from the frame loop, which is the
  whole performance question — with one hole (C-7).
- **Development Convenience.** Correctly never the deciding factor;
  alternative (A) is rejected on Francesco's instruction and on the
  standing no-intermediate-configurations rule, which is right.

---

## 3. Boundaries touched, and how

| boundary | touched? | assessment |
|---|---|---|
| **§14.2 Layer Responsibility** | YES | The mailbox transport is owned by `src/hal/rpi4/am_fb_rpi4.c`; non-display users are already grafted onto it as `am_fb_rpi4_query_health` and `am_fb_rpi4_query_dma_mask`. D2 makes storage the third such user and says nothing about it (C-6). |
| **§14.3 No Leakage** | YES, and CLEAN | No platform detail reaches the model. `src/machine/` untouched. The one candidate leak — the medium's read-only-ness — is deliberately routed through a *machine* line (`WPRO*`) owned by a machine release, which is the correct direction. |
| **§14.4 HAL Boundaries / §13.6 portability** | YES | §14.4 names storage a HAL responsibility and makes the HAL the portability mechanism. The precedent for a new HAL service is ADR-0044/ADR-0046: abstract header + host mock + Pi 4 implementation. ADR-0059 proposes a Pi-4-specific driver with no interface and does not say why none is needed (C-5). |
| **§15.6 State Ownership** | YES | Who owns the ~880 KiB image buffer, and where it lives, is unstated (C-10). `.bss` is already 1.375 MiB (`src/hal/rpi4/link.ld`, the `__bss_end` comment); this roughly doubles it, on a no-heap target (ADR-0016 C10). |
| **§16.2 Component Isolation** | YES | D8's host test implies the FAT layer is independently testable; the ADR never says where the code lives so that it can be (precedent exists: `CMakeLists.txt:1120-1158` compiles `src/hal/rpi4` TUs into host test targets). |
| **§16.3 No Hidden Coupling** | YES | Two implicit couplings unstated: the mailbox's single message buffer (C-6) and the audio drain's dependence on every long wait carrying the hook (C-7). Both are *recorded project history*, not speculation. |
| **ADR-0008 boundary** | YES, correctly | `src/hal/rpi4/` as the confined home is exactly ADR-0008's decision, whose Consequences name storage explicitly. The ADR's "behind the ADR-0008 boundary" is accurate. |

---

## 4. Citation audit

Every citation in the ADR, opened.

| # | ADR claim | verdict |
|---|---|---|
| 1 | §4.3.1 *"additional information sources may be considered only when their reliability is evaluated"* (`:58-59`) | **ACCURATE** verbatim (Manifest `:698`). "requires that" slightly overstates a permission, but the text is right. |
| 2 | §4.3.1's boundary sentence (`:67-70`) | **ACCURATE** with honest ellipsis (Manifest `:694`). The ADR generalises "An Arm or Broadcom source" to "a host-platform source"; harmless. |
| 3 | §4.3.1's adverse sentences | **OMITTED** — see C-1. `:700-702` carry *"Behavioral assumptions not supported by primary documentation … must be explicitly marked as hypotheses"* and *"Unvalidated assumptions cannot become architectural dependencies until confirmed."* Neither is quoted, and they are the two sentences D1's conditional premise must answer. |
| 4 | §6.3 reserves the §4.3.1 act (`:4`) | **WEAK** — §6.3 enumerates core architecture, repository structure, development philosophy and HAL boundaries; it does not name the Authorized Technical Ground Truth. m-2. |
| 5 | §6.5 for D4's scope (`:121`) | **ACCURATE**. |
| 6 | §7.2 for the chain walk and for (E) (`:134`, `:215`) | **ACCURATE** and well applied. |
| 7 | §1.5 for "lies to the software running on it" (`:146`) | **MIS-ANCHORED** — §1.5 is *ARM64 Bare-Metal Target Platform*; its preservation sentence is about the platform integration layer's interaction experience. m-1. |
| 8 | §34.5 for the VERIFY items (`:172`) | **ACCURATE**. |
| 9 | ADR-0008 boundary (`:222`) | **ACCURATE**. |
| 10 | ADR-0055 D2 ships `PA3 WPRO*` at 1 (`:149`) | **ACCURATE** — the D2 table's DF0 row reads `PA3 WPRO* = 1`, standing "PA2, PA3 SOURCED (node01AA, node0110)". |
| 11 | node01AA: *"A selected drive pulls this signal low whenever it has a write-protected diskette installed."* (`:151-153`) | **ACCURATE** verbatim against ADR-0055's ground-truth block. |
| 12 | **"the same 0x7e→0xfe mapping R0440's committed extract of §1.2.3 already establishes"** (`:98-101`; `research_gate0.md:212-213`) | **FALSE — B-1.** |
| 13 | Mailbox power device `0x00000000` "SD Card", clock `0x0000000c` EMMC2, `Get clock rate measured`, the "device does not exist" bit | **ACCURATE**, all four verified in the committed document. |
| 14 | "its **complete tag list**" / "the document's **complete service list**, every heading in it" | **FALSE — B-2.** |
| 15 | "The token `SD` occurs **once** in the whole document" (`:28`) | **FALSE as written — B-3.** |
| 16 | `e.MMC` once; `EMMC`/`EMMC2` twice; `SDHCI`/`SDIO`/`Secure Digital`/`Arasan`/`filesystem`/`FAT` zero | **REPRODUCED EXACTLY** on my own extraction (see §5). m-7 on presentation. |
| 17 | "Thirteen chapters … none a mass-media chapter" | **REPRODUCED EXACTLY** — 13 chapters, no appendices, 164 numbered pages. |
| 18 | The device-tree quotations (`rpi_devicetree_emmc2.txt`) | Internally consistent and plausibly verbatim; **I could not fetch the pinned commits** in this environment, so the two sha256 values are unverified by me. Not a finding — the record pins them properly — but stated so the limit of this review is visible. |
| 19 | "the class the WinUAE/vAmiga policy defines" (`:46-47`) | **MIS-SCOPED — B-4.** That ruling admits emulator source code as a secondary cross-check *on custom-chip behaviour*. |
| 20 | "901,120 bytes … 11 × 2 × 80 × 512" | **ARITHMETIC CORRECT.** |

---

## 5. The Gate 0 evidence, re-derived

Independently regenerated: PDF sha256
`d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78` —
**matches** the evidence file's header and R0440's README. Extractor
output: 244 streams found, 244 decoded, 0 failed, 4,241,926 characters
written; the file as read back is **4,241,892 characters**, which is
exactly the record's figure (the 34-character difference is `\r`
translation on read — m-6, worth one sentence in the record so the number
is reproducible by the next reviewer without this detour).

Token counts on my own extraction: `\bSD\b` **1**; `SDHCI` **0**; `SDIO`
**0**; `Secure Digital` **0**; `Arasan` **0**; `filesystem` **0**;
`\bFAT\b` **0**; `e.MMC` **1**; `EMMC`+`EMMC2` **2** (both inside the
single string `62 EMMC & EMMC2` at offsets 2082529 and 2082536 — one
table row, printed by the record as two context blocks that read like two
sites: m-7). Chapter enumeration matches the record exactly. The
substantive finding — *the datasheet names these peripherals and
documents the register interface of none of them* — **holds**, and I
confirm it independently.

The Colophon quotation the record leans on is real:
*"BCM2711 ARM Peripherals, based in large part on the earlier BCM2835 ARM
Peripherals documentation."* (one occurrence, offset 0).

What the record's sweep **missed** is in B-3.

Mailbox document (`…/R0440_Display_DMA_Line_Copy/docs/sources/firmware_mailbox_property_interface.md`,
1,115 lines, sha256 `1197d7f5…60dd8b`): `file`, `filesystem`, `FAT`,
`directory`, `storage`, `disk`, `sector`, `partition`, `block device`
**0 each** — confirmed. `\bSD\b` **1** — confirmed. `EMMC` (any case)
**3**, not 2 (m-8) — and the third is the very sentence the record quotes
two paragraphs later. The service list and the completeness claim are
B-2.

---

## 6. Gate 0 Research Protocol audit (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

**Family A — completeness.**

- **A-i — NOT MET.** Two ways. (a) The datasheet sweep used word-bounded
  `SD` without the documented *aliases* — `SD_CARD_*`, `SD0`, `SD1_*` —
  and they exist (B-3). (b) For the mechanism the release actually
  decides on — *"EMMC2 is an SDHCI-conformant controller"* — the search
  over the vendor corpus is not shown at all: two hand-picked files, no
  sweep, no file list.
- **A-ii — NOT MET.** No disposition list for the vendor corpus. The most
  discriminating artifact in the same repository at the same evidence
  class — the `sdhci-iproc` driver's own platform data and quirks for
  `brcm,bcm2711-emmc2` — is neither consulted nor dispositioned (m-5). A
  driver that needs quirks is evidence *about* conformance; its absence
  from the record is A3 ("reading selection") wearing a binding schema's
  clothes.
- **A-iii — NOT MET, materially.** Two completeness claims are asserted
  rather than shown, and one of them is disproved by this repository's own
  shipped code (B-2).
- **A-iv — NOT SHOWN (substance holds).** The chapter list is a text-layer
  survey; the record never states the page count or that the text layer
  covers it. I checked: 164 numbered pages, footers present throughout, no
  appendix. Say so (m-4).
- **A-v — MET, and well.** The absence statements name the document, the
  hash, the tokens, the counts and the contexts. This part of the record
  is exemplary and should survive the rewrite unchanged.

**Family B — weighting.**

- **B-i — PARTIALLY MET.** The conformance claim rests on one repository's
  artifacts; the independent evidence that was available (the vendor
  driver; the datasheet's own GIC mapping, see C-12) was not brought
  against it.
- **B-ii — n/a** (no source conflict).
- **B-iii — NOT MET.** *"three independent vendor-published facts now
  point the same way"* (`research_gate0.md:231-233`) counts the binding's
  **title** and the binding's **enumeration** as two facts — they are one
  file — and adds the 256-byte window, which the same paragraph correctly
  calls *"Consistent, not conclusive"*. A non-discriminating observation
  is an abstention, and abstentions are not votes: this is SRC-1's exact
  defect, in a record written after the protocol that names it. (m-3.)
- **B-iv — n/a.**

---

## 7. D1 — is the reliability evaluation actually performed, and is the conditionality honest?

**Performed, per source: partly.**

- *SD Host Controller Simplified Specification* — genuinely evaluated,
  with its chief weakness named. Two gaps: it never says what
  **"Simplified"** means (the SDA's simplified specifications are an
  abridged publication of the full standard, so "the register map *is*
  that standard" is true only of the part that was published — C-3), and
  the conformance premise itself is weighed as in B-iii above.
- *SD Physical Layer Simplified Specification* — **not evaluated**.
  "Unconditional within its scope" is an assertion, not an evaluation: no
  failure mode named, no "Simplified" caveat, nothing about which card
  classes the target card may be.
- *the FAT specification* — **not evaluable as written**: no title, no
  version, no publisher document identifier, in a project that pins every
  other source by sha256 or commit. And its stated scope includes **the
  MBR partition table**, which the obvious candidate document (Microsoft's
  *EFI FAT32 File System Specification* v1.03) does not specify. C-2.

**Conditionality: stated honestly, then contradicted twice.** D1's table
states it plainly and the Consequences repeat it — good. But (a) the ADR's
final line, *"Everything else here follows from Gate 0 and is ordinary
release engineering"* (`:257`), is false: D2's base address, D4's whole
implementation and D8's acceptance all stand on the unconfirmed premise;
and (b) §4.3.1's own sentence *"Unvalidated assumptions cannot become
architectural dependencies until confirmed"* is the governing text for
exactly this situation, and it is the one sentence of §4.3.1 the ADR does
not quote. C-1. The honest framing is available and cheap: mark the
premise a **hypothesis** in §4.3.1's own word, and say that what is being
admitted is *a source for a premise the first boot tests*, not a settled
fact.

---

## 8. D3 / D4 / D5 against the code

**D3 — the whole-image-into-RAM argument is SOUND, and I verified each
leg.** `gov_field_paced` (`src/hal/rpi4/main.c:887-920`) spins to a
generic-timer deadline derived from model CCK and calls
`am_audio_rpi4_drain(&g_audio)` inside the wait (`:917`); the framebuffer
driver calls its wait hook every 1,024 status polls and around the reply
wait (`src/hal/rpi4/am_fb_rpi4.c:152-190`). A card access of unpredictable
length inside that loop would indeed fight both. D3 is the right decision
and the right reason.

**Three holes in D3, all specific:**

- **C-7 — the single long read against a live audio device.** Once a stage
  initialises audio, the drain hooks are installed *and stay installed for
  every later stage* (`main.c:1529`, `:1533`, with the recorded cost of
  not doing so: R0447 boot 10 B, "7 empty-FIFO drains in 9 s, heard as
  crackles"). D3 proves the card never blocks a *frame*; it does not say
  what happens during the one blocking read of ~880 KiB while the PWM FIFO
  (64 words, ~577 µs) is being fed by nothing. Either the read precedes
  audio init, and the ADR says so, or the read loop carries the same wait
  hook, and the ADR says that.
- **C-8 — D3 contradicts the ADR's own claimed gain.** Consequences (`:232-234`)
  say disk **swapping** becomes reachable and puts the faithful `CHNG*`
  latch within reach. A swap during a run is a card access inside real
  time, which D3 forbids. Reconcile it: pre-load every image in the
  directory at start-up (the sizes permit it), or define a stop-the-world
  swap point with the governor and drain policy stated. As written, R0462
  inherits a contradiction.
- **C-10 — the buffer.** ~880 KiB, on a target with no heap (ADR-0016 C10),
  where `.bss` is already 1.375 MiB (`src/hal/rpi4/link.ld`). Owner,
  placement, and whether the HAL allocates it or the caller passes it are
  §15.6 questions and are unstated — as are the transfer mode (polled PIO
  vs ADMA2) and, if DMA, the cache maintenance. The transfer mode is also
  what decides D7 item 3's answer, so it cannot be left to Gate 3 silently.

**D4 — sound, with one gap.** The chain walk over the contiguity
assumption is correct and correctly reasoned under §7.2; including LFN is
the right call for the reason given. **C-9:** the ADR never names the FAT
type. Gate 0 said "FAT12/FAT16 unless the card demands it"; the ADR drops
the question entirely, and FAT16 and FAT32 differ in FAT entry width and
in root-directory handling. D8's synthetic image must pre-declare which
type(s) are in scope.

**D5 — the `WPRO*` claim is CORRECT, its assignment to R0462 is CORRECT,
its packaging is not.**

- Correct: ADR-0055 D2's DF0 row does ship `PA3 WPRO* = 1`, sourced to
  node01AA, and node01AA's sentence is quoted verbatim and accurately.
- Correct: `WPRO*` is a machine-model line and ADR-0055 D2 is the ratified
  text; R0462 owns it. Note for R0462 (not a finding against this ADR):
  node01AA conditions the assertion on a diskette being **installed**, so
  the amendment is a new *medium* dimension of D2's table — the same
  dimension `CHNG*`'s latch needs — not a flipped constant.
- **C-15, the packaging.** The Register (`:241-242`) gives this row
  "Trigger: this ADR's ratification", so ratifying ADR-0059 obliges a
  change to another ratified ADR — while the ADR's closing section tells
  Francesco that D1 is the only decision that is his and everything else
  is "ordinary release engineering". Those two statements cannot both be
  true. Either drop D5 to a *recorded finding handed to R0462* with no
  ratification trigger, or say plainly on the face of the ADR that
  ratifying it also ratifies the change to ADR-0055 D2's row.
- **C-15b, the alternative D5 never considers.** The image is already
  **wholly in RAM** (D3). Guest writes could therefore be taken into the
  RAM copy — truthful for the duration of the run, lost at power-off —
  instead of refused. That is a competing fidelity answer ("the machine
  accepts the write and honours it until you switch off", against "the
  machine tells you the tab is closed"), and it is not obviously the worse
  one; it also costs nothing this release is not already paying. It must
  be named and weighed, and the choice is R0462's.

---

## 9. Findings

### BLOCKING

**B-1 — A citation to a document that does not carry the claim.**
`docs/adr/0059-sd-storage-path.md:98-101` and
`releases/R0463_SD_Storage_Path/docs/research_gate0.md:212-213` attribute
the 0x7e→0xfe peripheral mapping to *"R0440's committed extract of
§1.2.3"*. The committed §1.2.3 extract
(`releases/R0440_Display_DMA_Line_Copy/docs/sources/bcm2711_1.2.3_arm_physical_addresses.txt`)
is about **RAM**: physical addresses from `0x0_0000_0000`, the VideoCore
section mapped from `0x0_4000_0000` downwards, the uncached bus range for
RAM, and a note on 32-bit LPAE and Low Peripheral mode ranges. It contains
no `0x7e`. The sentence the ADR needs is in the **§1.2.4** extract, which
R0440 also committed: *"So a peripheral described in this document as
being at legacy address 0x7Enn_nnnn is available in the 35-bit address
space at 0x4_7Enn_nnnn, and visible to the ARM at 0x0_FEnn_nnnn **if Low
Peripheral mode is enabled**."* R0440's own research record attributes it
correctly (`research_gate0.md:126`), so the right locator was already in
the repository. Two consequences: fix the locator, and carry the
**conditional** — `0xFE340000` is the ARM view only in Low Peripheral
mode. (The project has strong empirical grounds that it is in force —
`src/hal/rpi4/mmu.h:47` maps `MMU_DEVICE_BASE 0xFE000000` and the PL011
works — and that is worth one sentence rather than silence. I confirm, as
a positive: `0xFE340000 ≥ 0xFE000000`, so the existing table already maps
the window Device-nGnRnE and D2 needs no MMU change; say that too.)

**B-2 — A completeness claim this repository's own code disproves.**
The ADR (`:34-35`) says the mailbox's *"complete tag list is enumerated in
the Gate 0 record"*; the record (`research_gate0.md:131-136`) says *"The
document's **complete service list**, every heading in it"*; alternative
(B) (`:204-205`) is *"Rejected on evidence: the mailbox's complete tag
list contains no storage or file service."* Three problems, escalating:
(a) the list is a list of **headings**, not of tags; (b) it **omits the
onboard-LED family** — Get/Test/Set onboard LED status, three services at
`firmware_mailbox_property_interface.md:312-357` — so "every heading in
it" is false on its face; (c) decisively, **the committed document is not
a complete enumeration of the firmware property interface at all**: tag
`0x00030046` GET_THROTTLED does not appear in it (`grep -c` → 0), and this
project's own shipped code calls that tag
(`src/hal/rpi4/am_fb_rpi4.c:778`, with `:756-758` calling it *"the
primary-source answer"*). An argument from silence over a document proved
incomplete by the caller's own source tree does not reject alternative
(B). The conclusion may well survive — I have no reason to think a
file-read tag exists — but it must be re-established against a corpus
whose completeness is *shown* (A-iii): the firmware's own published
interface, or a second independent enumeration, with the wiki page's
status as a secondary, admittedly partial artifact stated in writing.
While correcting: the EMMC token count in the same table is 2 and should
be 3 (m-8).

**B-3 — The datasheet sweep is not complete, and the ADR states it
wrongly.** The ADR (`:28`) says *"The token `SD` occurs **once** in the
whole document"*; the evidence file
(`docs/sources/bcm2711_sd_emmc_absence.txt:35-38`) carries the
word-bounded qualifier under the heading *"EVERY OCCURRENCE OF EVERY
RELEVANT TOKEN (A-ii, nothing elided)"*. Both are wrong, the ADR flatly
and the evidence file by its own standard. On my extraction the GPIO
alt-function table carries, among others: `SD_CARD_PRES` (offset 2044604),
`SD_CARD_WRPROT` (2044665), `SD_CARD_LED` (2044735), `SD_CARD_VOLT`
(2045438), `SD_CARD_PWR0` (2045500), and the whole `SD0_*`/`SD1_*`
alt-function set on GPIO22–27 and GPIO34–43 (`SD1_CLK`, `SD1_CMD`,
`SD1_DAT0..7`, offsets 2043984–2045365). This does **not** overturn the
finding — there is still no base address, no register map, no command
interface, no initialisation sequence and no clock control anywhere in the
document, which I verified independently — but two of the elided names sit
directly against decisions this ADR makes: `SD_CARD_PWR0`/`SD_CARD_VOLT`
against D2's claim that power reaches this controller only through the
mailbox, and `SD_CARD_WRPROT` against D5's subject. Under Family A that is
exactly a register-level source swallowed by a pattern-level convenience.
Re-sweep with aliases, list every hit with a disposition, and restate the
ADR's sentence with its qualifier.

**B-4 — A source class self-admitted, under a ruling that does not cover
it.** The single constant the driver will spell (`0xFE340000`), its window
size, its interrupt and the entire SDHCI premise come from **vendor Linux
device-tree and binding artifacts**. The ADR classifies them as *"secondary
and hypothesis-grade, the class the WinUAE/vAmiga policy defines"*
(`:46-47`). That ruling (`GATE0_RESEARCH_PROTOCOL.md:200-223`) admits *"the
published source code of WinUAE and vAmiga … as a SECONDARY cross-check on
custom-chip behaviour"* — Amiga chipset behaviour, not host-platform
description; Emu68's is for CPU work. Neither covers a Linux fork's
device tree describing a Broadcom peripheral. So the ADR asks Francesco's
permission for three specifications while admitting a fourth class on its
own authority — and it is the fourth class, not the three, that supplies
the number the driver cannot be written without. Also inconsistent with
D1's own "What is NOT admitted" paragraph (`:81-85`), which concedes the
class in the act of excluding it. Resolve it one way or the other: either
put the vendor-artifact class into D1's question with its own reliability
evaluation (the cleanest fix — the evidence file already writes that
evaluation, it simply is not in the ADR's ask), or justify in writing why
§4.3.1's "additional information sources … when their reliability is
evaluated" lets the session admit this one but not the SDA's.

**B-5 — The alternative that could delete this release was never
examined.** Alternative (B), *"Ask the firmware to load the file"*, is
rejected against the **runtime mailbox property interface**. But the
Raspberry Pi firmware also loads arbitrary files into RAM at **boot time**,
from `config.txt` — the `initramfs` / `ramfsfile`+`ramfsaddr` family. That
is the same mechanism class this project already depends on and already
sources: `src/hal/rpi4/config.txt` carries `arm_64bit`, `kernel`,
`enable_uart`, `init_uart_clock`, `hdmi_force_hotplug` and `force_turbo`,
and R0123's `specs/boot_sequence.md:8` cites *"Raspberry Pi's own
`config.txt` documentation"* as a source. Nothing in the Gate 0 record
asks the question. It matters more than any other finding here: if the
firmware will place an ADF in RAM at a known address, this release's
entire SD driver, its FAT layer, its three-specification §4.3.1 act and
its most expensive hardware VERIFY all disappear, and what remains is a
convention about where files live. I assert **nothing** about whether it
works for a `kernel8.img` bare-metal boot with no device tree — that is
precisely what Gate 0 must establish, on evidence, either way. What I
assert is that Francesco must not be asked to admit three specification
families before this question has been answered on the record. If it
fails, the rejection is one paragraph and the ADR is stronger for it; note
in advance that it would not by itself deliver the *swapping* R0462 wants
(config.txt is edited between boots), which is a legitimate reason it may
lose — but it is a reason to be written down, not assumed.

### CONDITIONS

- **C-1** Quote and answer §4.3.1's two adverse sentences (`Manifest:700-702`),
  and delete or qualify *"Everything else here follows from Gate 0 and is
  ordinary release engineering"* (`:257`), which contradicts D1's own
  conditionality. Mark the SDHCI premise a **hypothesis** in the Manifest's
  word.
- **C-2** Name the FAT document: title, version, publisher. State a source
  for the **MBR partition table**, which the likely candidate does not
  cover, or drop MBR from D1's row and say where that format comes from.
- **C-3** Evaluate what *"Simplified"* costs: the SDA publishes an abridged
  form of each standard. Say what happens when the driver needs a part
  that is not in the published subset.
- **C-4** Resolve the **power** device ID the way the record resolved the
  clock ID. `research_gate0.md:241` leaves power *"as found"* while D2
  (`:92-93`) asserts device `0x00000000` governs EMMC2. There is exactly
  one "SD Card" power ID for a board with two controllers; mark it a
  hypothesis with a VERIFY or settle it.
- **C-5** State the HAL **interface** decision. §14.4 makes storage a HAL
  responsibility and the HAL the portability mechanism (§13.6); ADR-0044
  and ADR-0046 are the project's pattern for a new HAL service, and
  ADR-0008's trigger language is the right frame for deferring one. Either
  define the boundary or record the deferral in ADR-0008's own terms —
  noting that R0462 *is* the real consumer, which is what made ADR-0008
  defer last time.
- **C-6** State who owns the **mailbox** now that a third subsystem needs
  it, and the ordering rule. One message buffer, owned by
  `am_fb_rpi4.c`; `main.c:570-576` already records "never concurrently
  with another mailbox message". §14.2, §16.3.
- **C-7** State the audio policy for the one long read (see §8).
- **C-8** Reconcile D3 with the swapping consequence (see §8).
- **C-9** Name the FAT type(s) in scope, in D4 and in D8's synthetic image.
- **C-10** State the buffer's owner, placement and size constant; state PIO
  vs DMA and, if DMA, the cache maintenance (§15.6, ADR-0016 C10,
  `link.ld`).
- **C-11** Make the acceptance boot answer the VERIFY it calls most likely
  to cost a sitting. D7.1 asks what state the firmware leaves EMMC2 in;
  D8 prints entries, bytes, elapsed and hash — nothing about the
  controller **as found**. Under the standing one-sitting rule, print the
  controller's pre-takeover state and the mailbox power/clock read-backs
  (D7.2) *before* touching it, so a failed boot still answers the
  question. Also: the image must announce its own name on the UART
  (standing instruction).
- **C-12** Reconcile the interrupt number. The device tree's `GIC_SPI 126`
  is an SPI **index**: INTID = 32 + 126 = **158**, which is exactly the
  datasheet's VC IRQ 62 inside *"VC peripheral IRQs SPI IDs 96-159"*
  (extracted text, Figure 7 region, offset ≈ 2085955) — i.e. the two
  sources agree, and the record neither noticed nor said so. Record the
  reconciliation, and do not let `126` enter the driver as an INTID. Also
  state whether the driver uses the interrupt at all or polls.
- **C-13** Give `/aminds/disks/` a reopening **trigger** (standing rule:
  every residual carries an owner *and* a trigger), and re-examine
  "Owner: Platform Output" for the write path — see C-14.
- **C-14** State which **milestone** owns R0463. The active state file's
  objective is Roadmap v1.4's *"Make the reconstructed machine seen and
  heard"*, and its scope section says nothing is scheduled; a storage path
  is neither seen nor heard. R0462's document did this work for itself
  (Roadmap §12 scope, §14 completion criterion); R0463's does not, and
  R0463 does not appear in the milestone ledger.
- **C-15** Re-package D5 (see §8), and name the RAM-backed-writes
  alternative (C-15b) so R0462 inherits a choice rather than a conclusion.

### Minor

- **m-1** §1.5 is the wrong anchor for "lies to the software running on
  it"; §7.3's Historical Fidelity is the load-bearing one. (ADR-0058 cites
  §1.5 correctly, for presentation — the contrast is instructive.)
- **m-2** §6.3 does not enumerate §4.3.1's source list; the strongest
  support for "D1 is Francesco's" is §4.3.1's own 2026-08-25 precedent plus
  the Preface's final authority — which the Gate 0 record cites and the
  ADR does not.
- **m-3** "Three independent vendor-published facts" is two artifacts plus
  a non-discriminating size (B-iii).
- **m-4** State the page count and text-layer coverage for the datasheet
  survey (A-iv). Verified here: 13 chapters, 164 numbered pages, no
  appendix, footers throughout.
- **m-5** Disposition the vendor `sdhci-iproc` driver's quirks for
  `brcm,bcm2711-emmc2`: at the same evidence class, it is the most
  discriminating artifact available on the conformance question.
- **m-6** Note how the 4,241,892 figure is obtained (file as read back;
  the extractor prints 4,241,926 pre-write).
- **m-7** The two EMMC context blocks are one table row; print one.
- **m-8** Mailbox EMMC count is 3, not 2.
- **m-9** The datasheet's §1.3 (peripheral access precautions, the
  read/write barrier rule) is directly relevant to a new peripheral driver
  and is not referenced anywhere in the record.
- **m-10** The ADR drops the word-bounded qualifier its own evidence file
  carries (see B-3).

---

## 10. Does this need an ADR, and is this the right one?

**Yes, unambiguously, and the "no new ADR" option is not available here.**
Three independent triggers under §7.5/§28.3: a new HAL subsystem (§14.4's
storage interface, never built); a proposed extension of the Authorized
Technical Ground Truth (§4.3.1, an act with exactly one precedent, on
Francesco's approval); and a consequence that amends ratified text
(ADR-0055 D2). The release is also correctly **separate** from R0462 under
§28.3 — bundling a bare-metal driver into a chipset release would hide it,
and R0462's own document already says so.

**The ADR's shape is right and its scope is right.** What it needs is not
restructuring but repair: the citations fixed, the completeness claims
re-established, the fourth source class either asked for or justified, the
missing alternative closed, and the architectural surface it exists to
define actually defined (C-5, C-6, C-10).

**Should this go backward?** Two items send work back rather than forward:

- **To Gate 0:** B-5 (the boot-time firmware load), B-2's re-establishment
  of the mailbox absence against a corpus whose completeness is shown, and
  B-3's re-sweep with aliases. B-5 first — it may make the rest moot.
- **To Gate 1:** nothing yet; there is no specification to send back. But
  C-5, C-6, C-9 and C-10 are the specification's content, and the Gate 1
  document should not be written until they are decided here.

**On Gate 3's model** (which CLAUDE.md asks each escalated release's Gate 2
to decide explicitly rather than inherit): this Gate 2 cannot responsibly
decide it yet, because the implementation's shape is undecided (C-5, C-10,
C-12). My provisional recommendation, to be confirmed at the re-attempt:
**Opus at Gate 3 under the Gate Model Policy's ordinary escalation** is
sufficient — the driver is mechanical work against a register map once the
premise holds — with `gate-deep-investigation` reserved for the single
question that is not mechanical, D7.1's firmware hand-over state, if the
first boot does not answer it.

---

## 11. What is right, and should survive the rewrite

Recorded deliberately, because a FAIL verdict should not send good work
back with the bad:

- **D3 is correct and correctly argued.** It is the decision that makes
  this release safe, and I verified its premises in the code rather than
  taking them on trust.
- **A-v is exemplary.** The absence statements name the document, the hash,
  the tokens, the counts and the contexts — the standard the protocol
  asks for, met.
- **D4's scope discipline** — chain walk over contiguity, LFN included,
  write path absent rather than stubbed — is right on §7.2 and §6.5.
- **D8's hash equality** is the correct acceptance criterion.
- **D5 found something real** that nobody had noticed, and assigned it to
  the right release.
- **The Gate 0 record removed work twice** (mailbox power and clock; the
  whole-image read). That is what Gate 0 is for.

---

## Gate 2 verdict — a recommendation for Francesco's approval

**FAIL.**

Presented as a recommendation, not a gate-pass: final authority over
architecture, ADR ratification and release approval is Francesco's
(Manifest, *Human and AI Collaboration*; Roadmap §3). I may propose and
analyse; I may not pass this gate.

**What must change before Gate 2 can be re-attempted:**

1. **B-5** answered at Gate 0, on evidence: can the Pi 4 firmware place a
   file in RAM at boot from `config.txt`? If yes, this release and D1's
   question probably do not exist in their current form.
2. **B-1** corrected: §1.2.4, not §1.2.3, with the Low-Peripheral-mode
   condition carried, and the positive note that the existing MMU table
   already maps `0xFE340000` Device-nGnRnE.
3. **B-2** re-established: the mailbox absence argued against a corpus
   whose completeness is shown, with the committed wiki page's partial
   status stated in writing (`0x00030046` is the proof).
4. **B-3** re-swept with aliases, every hit dispositioned, and the ADR's
   sentence restated.
5. **B-4** resolved: the vendor device-tree class either enters D1's
   question with its own reliability evaluation, or its self-admission is
   justified in writing.
6. Conditions **C-1 … C-15** applied, or each one explicitly declined with
   a reason on the record.

If B-5 closes in this release's favour and the five blocking repairs are
made, I expect the re-attempt to reach PASS WITH CONDITIONS on the
C-series alone: the decisions in this ADR are, in my judgement, the right
decisions — they are not yet supported by a record this project's own
standard would accept.
