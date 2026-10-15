# R0546 Gate 0 research - reopening R0510-B: the picture flip at the display's vertical blank, from a free core

**Model and effort, stated as the settings show them** (CLAUDE.md, No Magic): this Gate was written on **Sonnet 5.5** (`claude-sonnet-5-5`), the Gate 0 default, as the invoking session set it. `.claude/settings.json` carries a `permissions` block and no `model`, `fallbackModel` or `effortLevel` key; `~/.claude/settings.json` carries `modelSettings` for `claude-opus-5-5` only (`effortLevel: high`) and none for Sonnet. The effort in force is therefore **not configured by any file I can read** and I do not claim one. No fallback was observed.

**Date** 2026-10-15. **Base** `main` at `d5be7717` (the HEAD named by the task); repository facts below are read from that commit with `git show` (the script pins them), except R0544's ADR-0083 draft, which exists from `d45232f4` and is pinned there. **What this document is:** research only. No `src/`, `include/`, `tests/`, `tools/`, `CMakeLists.txt`, `reference/`, `docs/adr/`, Manifest or Roadmap change; R0544's files untouched; nothing committed, pushed or tagged; **the board was not touched**. Two things were fetched from the network, both the files the project already pins: the BCM2711 datasheet (sha256 `d6e16ea0...dc78`, the file R0440 pinned) and the firmware wiki page (sha256 `1197d7f5...dd8b`, byte-identical to R0440's committed copy). The DDI 0487 text layer was extracted once from Francesco's copy (sha256 `80d589a4...3d5`, recomputed). All scratch lived in `/home/francesco/projects/r0546-g0-scratch/` and was deleted.

Grades: **[read]** a passage quoted and grepped (`docs/sources/verify_quotes.sh`); **[measured]** a figure from a committed board capture or record, not re-taken; **[computed]** arithmetic on [read]/[measured] figures, shown; **[inferred]** my conclusion; **[unverified]** stated as such and carried to the questions or the Gate 1 list. "G0 n" is a section of this file.

## 0. The short version

1. **Why the board tears today is partly known and partly inferred, and the two tear classes must be told apart.** The flip is issued by core 0 at the end of the machine step in which a field closed (`gov_present_gated`, `ks_field`), so its instant is the instant the machine finished computing the field: unrelated to the display's vertical blank [read, G0 2.1]. Two *different* mechanisms put a seam in the picture. **T1**: the flip lands mid-scan (R0510's diagnosis). **T2**: the presented frame holds rows of two fields because the drain draws the new field's top rows into the buffer before the flip (C-PRES-MIX, measured on the host: 1,029 of *State of the Art*'s 12,800 flips, none on the other two titles, always in the upper half) [read, G0 2.4]. A flip core cures T1 only. T2 is a host artefact of where the buffer switch sits and needs a different (small) change. Nothing recorded separates them on the board: **a recommendation that ignores T2 may leave Francesco's tearing in place** (G0 2.4).
2. **Core 0 cannot hit the vertical blank because of the machine's own step, not because of the poll.** One step lasted up to 14.4 ms in R0510-B (`max_step_cck` 51,000) and still lasts up to 12.7 ms (45,210 cck) in the shipped cores image on *State of the Art*; the blanking interval the project quotes is 800 us; the flip itself blocked core 0 for up to 1,846 us once [read, computed, G0 2.3]. R0510-B's attempt to align it on core 0 was measured negative: 4,678 of 12,527 flips more than 500 us late, the worst 19,996 us, `ratio` 98, `lead_min_us` -767,145 [read, G0 2.2].
3. **The vblank moment, without the GIC, rests on exactly two sourced things and one measured one.** The system counter every core reads [read, DDI 0487 D12] is sourced; the firmware's vsync tag `0x0004800E` is **hypothesis-grade** (named in the Raspberry Pi kernel tree, absent from the firmware wiki) and **measured on the board** to block until the next vertical sync with period 19.992-19.996 us per call and 19,999-20,000 us over 255 s [read, G0 3]. **Every register of the display hardware is unsourced and BLOCKING (Manifest 6.4):** the BCM2711 datasheet names the HVS and the Pixel Valves **only as interrupt names**; the sweep is reproducible (`docs/sources/display_sweep.sh`) [read, G0 3.2]. I recommend **not** asking for a source now: the sourced mechanisms are enough to try, and the first sitting measures whether they are enough.
4. **Recommended design (a recommendation, not a decision):** a **flip worker on core 2** (idle today, ADR-0079 D1.3). Core 0 keeps the drain and the draw, cleans the finished buffer (as today), and **publishes** it in a single-writer cell; core 2 predicts the vblank from the counter, anchored by the tag, and posts the "set virtual offset" there. It **owns the property mailbox** from then on. **Three (or four) frame buffers**, because a deferred flip needs a buffer that is neither on the screen nor waiting nor being drawn into; with two, R0510-B drew into the buffer on the screen. Optionally (Q2) **the buffer switch moves to the field marker** (`fb_on_frame`, the Form C of ADR-0072 Alternatives 13 reduced to its cut), which cures T2 and is a change of a picture convention he decided on 2026-10-06 (G0 4).
5. **The measurable end is two-layered and the first layer cannot close the question.** An instrument on core 2 reports when each flip was issued against its target, the mailbox round trip, the tag's latency, the anchor error, and the drops and repeats; **a rule on it (declared before the capture, Gate 1 fixes the numbers) proves the flipper met its schedule, not that the schedule lands in the blanking.** That needs the display itself: **a calibration image and a short sitting** where Francesco photographs a seam against a swept flip phase (G0 5). His statement then decides, as R0543's did.
6. **Scope (recommendation): one release, Gate 3 in two parts, two sittings, ADR-0084, nothing in `src/machine` or `include/`** (the Oracle's host side is untouched by construction; the board side by the hash image built without the option). Part A: the protocol (host-testable), the worker, the instrument and the **calibration image**; sitting (a) is measurement, nothing judged. Part B: the integration and the product image; sitting (b) is judged. A **stop rule**: if sitting (a) shows the flip's landing spread exceeds the blanking, the release stops and returns to him (G0 6).
7. **Escalation decision, once (rule 13): Gates 2-3 on Opus; Gates 0, 1, 4, 5 on Sonnet; Fable only for a named finding** (G0 6.4). Reason: genuinely new architecture, as R0542's was: a second secondary-core worker whose rules are the *inverse* of W3/W5/W9 (it must touch a peripheral), and a transfer of the property mailbox's ownership between cores.
8. **Interactions (G0 7):** R0544 can freeze first; its closure audit waits, as its draft ADR-0083 D5 already says, and R0546's product sitting doubles as the closing reading of the shipped image. **E-PRES-FULL is not fired by the recommended scope** (the drain stays on core 0); ADR-0083's draft sentence "R0546 is the release expected to fire it" is true only of option C. **G-GIC stays trigger-only** (nothing here needs an interrupt). R-CORES-STALEDIR gets a third witness.

## 1. Protocol applied (GATE0_RESEARCH_PROTOCOL: completeness; source weighting)

**Family A - completeness.** The searches run, and what each returned:

| search | where | result |
|---|---|---|
| the names HVS, Pixel Valve, PixelValve, vsync, vertical, blanking, scan-out, scanout, framebuffer, frame buffer, HDMI, display, PV_, line counter | the whole BCM2711 datasheet text layer (166 extracted pages; the file's page count is not claimed to equal the text layer's, A-iv: the sweep covers what the text layer surrenders; the datasheet has no scanned pages I know of, but I did not render it, **[unverified]**) | HVS 1, Pixel Valve 4, vsync 2, vertical 1, HDMI 7, display 5, the rest 0; every hit listed with its disposition in G0 3.2 and `docs/sources/display_sweep.out` |
| vsync, vblank, vertical sync, `0x0004800e`, `4800e`, pan, "Set virtual offset" | the firmware wiki "Mailbox-property-interface" (the R0440 copy; a fresh download is byte-identical) | no vsync tag, no vblank text, no statement of *when* a virtual offset takes effect; the "Set virtual offset" section is read in full (G0 3.3) |
| the register rows R0510, R0510-B, E-PRES-FULL, R-PRES-FULL, R-PRES-CORES, C-PRES-MIX, R-IP1, G-GIC, R-SMP-ASYNC, R-CORES-STALEDIR | `COMPONENTS_ON_CORES_MILESTONE_STATE.md` (read in full for these rows and the ledger rows R0540-R0544) | G0 2, 7 |
| the whole R0510 record: the Release Document (all of it), `docs/board_sitting_2026-10-02/reading.md` (all of it), `NEXT_BENCH_SITTING.md` section 2 | read | G0 2.2 |
| the flip's code path and the dormant R0510-B code | `src/hal/rpi4/main.c` (`gov_present_gated`, `vs_*`, `ks_field`, `install_wait_hooks`, the status line), `am_fb_rpi4.c` (`am_fb_rpi4_flip`, `fb_post_virt_offset`, `mbox_call`, `fb_clean_lines`, `am_fb_rpi4_init`), `config.txt`, `CMakeLists.txt` (the two options and the default's condition), `smp_entry.S` (`smp_idle`), `smp_den_worker.S`, `smp_layout.h`, `mmu.c` | G0 2.1, 4 |
| every caller of the property mailbox | `grep -n "mbox\|am_fb_rpi4_"` over `main.c`, `guest.c`, the audio, PWM, PMU and core files | G0 4.5 |
| ADR-0072 (Context 12, D1, D2, D3, D5, D6, D8, Alternatives 3 and 13, Q4, Q7, the C-PRES-MIX and R-IP1 rows), ADR-0079 (D1, D3, D8), ADR-0080 (D3.1), ADR-0081 (via the W-rules as annotated in ADR-0079 D3), ADR-0082 (D1, D2, D3) | read at these sections | G0 2, 4, 6, 7 |
| R0544's Gate 0 (presentation and the write side), its draft ADR-0083 D3, D4, D5 | read (the draft at `d45232f4`) | G0 7 |
| Manifest v2.1 17.3, 13.5, 6.3-6.5, 7.3, 4.4, 17.8; GATE0 protocol; rules 13 and 14 of the Concurrent Release Protocol | read | G0 4, 6 |
| DDI 0487 M.d: DC CVAC and the cache maintenance by VA to the PoC (D7.5.9.5, Table D7-3); the system counter and CNTPCT_EL0 (D12.1.1, D12.2.1) | extracted once from Francesco's copy (the whole text layer, 17,162 pages, swept for "DC CVAC", "Point of Coherency", "system counter", "CNTPCT_EL0", "Event streams") | used: two short excerpts (G0 3.1, 4.4); the event stream was found (D12.2) and **consulted and not used** (a power measure; G0 4.7) |

**Not read, with reason:** ADR-0081 in full (its W-rules reach me through ADR-0079 D3's annotations; the ELF-check machinery is reused by name, its details are Gate 1's); R0537/R0538's own documents (their numbers come through R0540 and R0544 Gate 0); the Cortex-A72 TRM (this Gate states no A72-specific behaviour; the one cache fact it uses is the architecture's); R0528's release documents (ADR-0072 carries the C-PRES-MIX measurements); the Linux kernel's `vc4` and `bcm2708_fb` sources (**not admitted**: ADR-0073 S5 "each needs asking"; they are what would document the display registers and the vsync tag, G0 3.4); the board (not touched).

**Family B - weighting.** The *authoritative* sources here are DDI 0487 (architecture), the BCM2711 datasheet (SoC), and the firmware wiki (the mailbox interface). Weighed on their own terms: the datasheet is **silent** on the display hardware's registers and I do not read silence as absence of the registers (A-v: it states, adjacent, that the HVS, the Pixel Valves and HDMI exist as interrupt sources). The firmware wiki is silent on timing; I do not infer from it that the offset takes effect at vsync, nor that it does not. The vsync tag is **hypothesis-grade** by origin (the kernel tree names it; that is a vendor's *implementation*, not documentation) and **measured** on this board and this firmware (the probe, 2026-10-02): the measurement is a validated observation for the behaviour it observed (the call blocks about one period) and for nothing else (its latency against the *physical* vertical sync is an inference, G0 2.2). Project measurements (R0510, R0544) are weighed as measurements of this board with the firmware Francesco stated ("start4.elf del 18/06/2026" as received at R0540 and R0543), never as architecture. Two readings of the same R0510 numbers are given where both fit (G0 2.2, 2.5); I do not pick one by counting.

## 2. The tearing today

### 2.1 How and when the board flips

The shipped image (cores ON by default since R0543, `AMINDS_VSYNC_ALIGN` OFF) flips **immediately** [read]:

- The machine runs in steps on core 0. At the end of a step the drain (`am_bus_present`) calls the display sink for every logged row, then `ks_field` runs the governor's field work **once, after the drain, for the last marker's parity** (`ks_field` -> `gov_field_at`) [read, `main.c:2555-2565`].
- `gov_field_at` -> `gov_present_and_track` -> `gov_present_gated` [read, `main.c:1279-1297`]: sets the field parity, and, when `!lace || lof`, calls `am_fb_rpi4_flip(&g_fb, p)` and toggles `g_fb.back_parity`. With `g_vs.calibrated` = 0 (the shipped image: `vs: off` on every status line) this is the immediate form [read, `main.c:1286-1294`; captures: `vs: off`].
- `am_fb_rpi4_flip` [read, `am_fb_rpi4.c:820-847`]: **first** `dc cvac` over the presented half (`height x pitch` = 512 x 2,560 = 1,310,720 bytes = 20,480 lines of 64 bytes [computed], taking the pitch as 640 x 4 bytes; the firmware reports the real pitch and the stride is read from CTR_EL0) with the audio wait hook called every 1,024 lines (`fb_clean_lines`, `:166-184`), **then**, when double-buffered, one "set virtual offset" mailbox request (tag `0x00048009`, y = parity x height) and a read-back (`fb_post_virt_offset`, `:326-343`). `mbox_call` spins on the mailbox status registers, again calling the audio wait hook [read, `:186-217`].
- The framebuffer is 640 x 512 x 32 bit, two stacked buffers in a 640 x 1,024 virtual surface; the display mode is `hdmi_group=1`, `hdmi_mode=19` (1280 x 720 at 50 Hz, R0510-A) [read, `config.txt`, `am_fb_rpi4.h:58-60`].

So the flip's instant is **the end of the step in which the field closed**. Under the governor the machine finishes a field's compute some time after the previous field's deadline and then waits (throttle) for the next; with the machine holding 100 `ratio`, the flip lands at a position within the 20 ms slot that depends on how long that field took to compute [inferred]. That is why the seam stood still within a scene (R0510-A, "stationary band", t = 155-190) and why it moves with a scene's compute time, including when the machine gets faster with the cores (R0543: "tearing uguale a prima") [inferred, consistent with both records].

### 2.2 The measurements R0510 took (not re-taken)

| fact | value | source | grade |
|---|---|---|---|
| the vsync tag blocks until the next vertical sync | ten calls: 19,445 (partial), 19,992, 19,995, 19,994, 19,996, 19,995, 19,993, 19,996, 19,994, 19,996 us; response `0x80000000`, value 0 | `reading.md` (probe) | [measured] |
| the scan-out period in counter units | `period_us` 19,999-20,000 in the third sitting's status lines | `reading.md` | [measured] |
| the tag returns late | `resyncs` 218 / `long_waits` 218: **every** re-anchor call, made at most 1.5 ms before the predicted return, waited a whole period | `reading.md` | [measured] |
| ...which means the return comes at least about 1.5 ms after the vertical sync | the session's reading (2026-10-02) | `reading.md`, `R0510` Release Document | **[inferred]** (the two assumptions are that the tag returns at one fixed offset after the vsync and that the prediction was right; the alternative, that the tag needs time to *accept* the request and a call that arrives within that time misses the sync, gives the same counts and a different physics, G0 3.3) |
| flips late over 500 us | 4,678 of 12,527; `max_late_us` 19,996 | `reading.md` | [measured] |
| why | `max_step_cck` 32,000-51,000 (9-14 ms): a step spans the predicted instant and the poll cannot run | `reading.md` | [measured] cause [inferred, and structurally sound: the poll is in the loop the step blocks] |
| fields replaced (never shown) | 243 | `reading.md` | [measured] |
| `ratio` / audio lead | 98-99, 118 once; `lead_min_us` -767,145 (0.77 s behind) | `reading.md` | [measured] |
| blocking in the flip | "the flip's round-trip blocked the core for up to 1,846 us against the FIFO's ~577 us" | `main.c:806-810` (R0447 boot 10) | [measured], clean and mailbox together, once |
| blanking interval | "800 us" | `R0510_Present_At_Vblank.md` | project's own figure; the CEA mode's blanking is not from an authorised source here **[unverified]** |

### 2.3 Why core 0 cannot hit the vertical blank

Three independent reasons, each measured:

1. **The step.** The poll sits in the machine's loop; one step (a blit holding the CPU's bus cycle, C-BL1) can last 12.7-14.4 ms. In the shipped cores image `max_step_cck` reaches 45,210 on *State of the Art* (= 12.75 ms [computed: 45,210 / 3,546,895 Hz]; `max_drain_gap_us` up to 13,587), and at most 178 and 182 colour clocks (under one line of 227) on *Capricorn One* and *Workbench 1.3* [measured, R0543 F captures]. The blanking window is 0.8 ms. On the two short-step titles a poll *could* hit it; on the acceptance title that blits, it cannot. A design must work on the worst title.
2. **The flip's own duration.** The clean of 1.3 MB plus the mailbox round trip once blocked the core up to 1,846 us (2.3 x the blanking). An instant chosen on core 0 is the instant the flip *starts*.
3. **The firmware tag's late return** (G0 2.2): anchoring on it put the flip 1.5 ms or more past the vertical sync.

R0510-B's own conclusion stands ("the flip has to be issued asynchronously"). The cores milestone has since made that possible without an interrupt: core 2 has no step.

### 2.4 Two tear classes, and what separates them

**T1 - the flip lands mid-scan.** The seam is where the scan-out was when the firmware applied the new offset: above it the old frame, below it the new one. This is R0510's whole diagnosis.

**T2 - the presented frame is not one field (C-PRES-MIX).** ADR-0072 Context 12 [read]: on *State of the Art* "1,074 of ... 12,800 field wraps (8.4 %) fall in a step that goes on to deliver window rows of the new field ... up to 128 in one step", `Capricorn One` and `Workbench 1.3` "have none". Those rows are drawn into the back buffer **before** the governor flips, "so the presented frame there holds the new field's top rows over the old field's, and the buffer presented next keeps, in those rows, what it showed two flips earlier". The census: of the 1,029 frames that differ from the coherent form, 1,011 show a top band two fields stale and 18 carry the new field's rows over the old; "always in the upper half". ADR-0072 Q7 chose to keep it (Form H) because that release "moves where presentation runs, not what the board shows" (§6.5); "nobody has seen it (no board run)" [read]. That was true on 2026-10-06; **R0510-A's sitting of 2026-10-02 had already seen "unsynchronised video in the first lines at the top" on that same title, t = 155-190**.

What the records can and cannot separate [inferred]:

- *For T1:* the finale reading ("the band above the tear is one field behind, so it shows the opposite phase of the strobe") fits a flip tear (above = the old frame, one field behind) better than T2's dominant case (two fields stale: the same phase on an alternating strobe), though T2's 18 "new rows over old" cases are one field ahead.
- *For T2:* the place (the upper half, the top lines), the title (*State of the Art* only), the scenes (blit-heavy: long steps) and the stationary look all fit; T1 alone does not say why the band sits at the top for 35 s.
- *Against reading any of it as settled:* no board record counts T2 frames, and no record gives the flip's landing position. **Both may contribute, in different scenes.** The release must therefore carry an instrument that counts T2 on the board (`mix`: the number of presented frames in which the drain delivered rows after a marker in the same step; core 0 knows it at the marker) so that his statement can be attributed.

*Capricorn One* and *Workbench 1.3* have no T2 (their steps are under a line), so **any tearing he sees there is T1 alone**: the short-step titles are the clean test of a flip core, and *State of the Art* is the test of the whole.

### 2.5 Phase (an observation worth keeping)

`period_us` read 19,999-20,000 over 255 s and the governor holds the machine's field cadence to the counter, so the machine's fields and the display's vertical syncs have a ratio that is constant to better than 1e-4 over a sitting (and R0510 estimated one field in about 600 falling on the wrong side). The display clock and the counter appear to share a crystal, but that is **[unverified]**: the datasheet quoted here is silent on the display clock. Consequence for the design: once phased, a flip schedule stays phased for tens of seconds, so **re-anchoring can be rare** and its error is measurable (G0 5.1).

## 3. How core 2 learns the vertical blank without the GIC

### 3.1 The sourced mechanism: the counter

A polling core needs a time base that is the same on every core: "the system counter ... provides a uniform view of system time", and each PE has "a physical counter, which gives access to the count value of the system counter" [read, DDI 0487 M.d D12.1.1]; `CNTPCT_EL0` "holds the current physical counter value"; "Reads of CNTPCT_EL0 can occur speculatively and out of order relative to other instructions executed on the same PE" [read, D12.2.1], so a read that must not move before a preceding action is preceded by an `ISB` (a few counter ticks of 18.5 ns do not matter here: 1 tick = 1/54,000,000 s [computed]; the blanking is 43,200 ticks [computed]). The project already reads it on every core (`bc_cntpct`; ADR-0079 W9 rule 1 permits `cntpct_el0`). No interrupt, no GIC.

### 3.2 The BCM2711 sweep (the honest answer to "register of the VC/HVS")

[read, `docs/sources/display_sweep.out`, `bcm2711_display_names_only.txt`]: the datasheet's text layer contains **HVS once** (a name in the VideoCore interrupt table, 6.2.4), **Pixel Valve four times** (Pixel Valve 0, 1 & 4, 2, 3: the same table), HDMI 7 (the interrupt table; the BSC masters "dedicated for use by the HDMI interfaces and should not be accessed by user programs"; the DMA DREQ list), vsync 2 (`LCD_VSYNC`: the GPIO alternate-function name of the DPI parallel-display pins, not HDMI), "vertical" 1 (the word "vertically-aligned" in a figure caption), framebuffer, scan-out, blanking, line counter, `PV_`: **0**. R0456's earlier sweep reached the same ("HVS appears once, as an IRQ name") [read]. **There is no authorised source for any register that reads the display's line position, its vertical-blank status or its interrupt enable.** Under Manifest 6.4 and ADR-0073 S5 those registers are **BLOCKING**: I do not use them, I do not quote them from memory, and the design does not need them. (What exists on the Pi 4 for them, I believe, is the Linux `vc4` driver; that is a recollection, **[unverified]**, and that driver is not an admitted source.)

### 3.3 The measured mechanism: the firmware's vsync tag

`0x0004800E`, a one-word value, blocks until the next vertical sync [measured]. Provenance: **hypothesis-grade** (`main.c`'s comment: "named in the Raspberry Pi kernel tree ... undocumented in the property-interface wiki"; I re-checked the wiki: 0 lines match vsync, vblank or the tag number) [read]. What the tag gives core 2: a **periodic reference** (return instants r_k, one per period) that core 2 can obtain without any machine step in the way, and, with a binary search of the *call* instant, the threshold at which a call stops returning in the current period and waits for the next (R0510's own proposal, "a binary search over the call instant: <= 10 calls, <= 200 ms") [read]. **What it does not give, and what no sourced thing gives, is the phase of the physical vertical sync against r_k.** Two physics are consistent with 218/218 long waits (G0 2.2): the tag returns a fixed latency L after the sync; or the tag cannot accept a call within some time before the sync. The search finds a threshold either way; whether the threshold *is* the vertical sync is not established. A related coincidence worth testing (not assuming): if the same mailbox path delays both the tag and a "set virtual offset", the tag's own threshold may also be where a flip posted *at* it lands just after the sync [inferred, unverified]. **The way out is empirical and cheap: a seam you can see** (G0 5.2).

### 3.4 The candidates, with their source status

| mechanism | source | status |
|---|---|---|
| poll the counter against a schedule on a free core, anchored by the tag's return instants (M1) | DDI 0487 D12 (counter); tag measured, hypothesis-grade | **usable**; its phase to the physical blanking is empirical |
| block in the tag, flip on return (M2) | tag measured | **rejected as the sole method**: R0510-B measured it 1.5 ms or more late |
| read a Pixel Valve / HVS line or status register (M3) | none (G0 3.2) | **BLOCKING** |
| a Pixel Valve vertical-sync interrupt through the GIC (M4) | the interrupt *name* only (datasheet 6.2.4); enabling it needs registers (M3) and the GIC (G-GIC) | **BLOCKING** |
| a timer interrupt on core 0 (R0510-B's other option) | sourced (ARM_LOCAL, GIC) | works in principle, still shares a core with a 12.7 ms step in the sense that its handler cannot interrupt a mailbox transaction; unneeded once a core is free; **not recommended** |
| WFE with the generic timer's event stream instead of a busy poll | DDI 0487 D12.2 "Event streams" (sourced, not extracted) | only a power measure; **not needed now** (G0 4.7) |

If Francesco ever wants M3, it is his to admit (ADR-0073 S5), as a new source ruling with its grade and pins; I do not recommend it before sitting (a) shows the sourced mechanisms are not enough.

## 4. Design options

### 4.1 What moves (three options)

| | moves to core 2 | fixes | changes | ends E-PRES-FULL |
|---|---|---|---|---|
| **A: the flip alone** | the "set virtual offset" post and the vblank schedule (with the mailbox); core 0 still draws, cleans and publishes | T1 | the flip's timing; adds buffers | no |
| **B: A plus the cut at the marker** | as A; plus the buffer switch and the publication move from `ks_field`'s per-step governor work to the sink's `on_frame` (the field marker, in log order) | T1 and T2 | as A; and **the picture on 1,029 of 12,800 *State of the Art* flips** (a convention he decided at ADR-0072 Q7) | no |
| **C: presentation (the drain, the draw, the audio sink) on core 2** | `am_bus_present` and the sinks | T1, T2, C-PRES-MIX by construction | ADR-0072 R16-R19, the audio sink and the governor's coupling, the log's drain flag across cores; **E-PRES-FULL must be replaced** | **yes** |

**Recommendation: B, with the cut behind its own switch (so A is what you get if Q2 says no).** Reasons: the flip is the mechanism Francesco asked for; the cut is *free once the flip is decoupled* (the marker is where the field ends, the sink already receives `on_frame` immediately after the marker's `on_line`, `fb_on_frame` is a no-op today) and removes the one software tear the host numbers show; C is what Roadmap v2.1 §9B lists as a candidate but moves a coupled audio sink and 5 % of the line for no tearing benefit that B does not give. **The point against B**, stated: it reopens a convention he ratified (C-PRES-PICT), and the glitch it removes may not be the one he sees; the `mix` counter and the product sitting answer the second. Smallest Correct Change (§6.5) says do A; "correct" says do not leave a known software tear at the very place he looks. That tension is Q2.

C's cost, for the record: R0544 Gate 0 put presentation at 3.9-4.3 k cycles a line (4,126 / 3,943 / 4,348) [read]; per field about 0.86-0.90 ms at 1.5 GHz [computed: 4,126 x 312 / 1.5e9]. How that splits between the draw, the clean and the mailbox flip is **not measured** [unverified]; the flip's blocking was measured at up to 1,846 us once. Option A/B take the mailbox round trip off core 0 and leave the draw and the clean; whether that gives core 0 margin back is a Gate 3 measurement, not a promise.

### 4.2 Which core

Core 2. Cores 2 and 3 "stay in R0535's idle loop: no worker, no record, no cell" [read, ADR-0079 D1.3]; the entry is a branch from `smp_idle` on the core number (`cmp x21, #1; b.eq smp_den_worker` for core 1, [read, `smp_entry.S:241-247`]). Core 3 stays free for the HAL halves' placement if that ever happens. No difference in L2 or bus between cores 2 and 3 is known.

### 4.3 The frame data across cores: a single-writer cell and N buffers

Today there are **two** buffers (halves) and `back_parity`; the flip is immediate, so "the buffer on the screen" and "the buffer last drawn" coincide at every step boundary. A deferred flip separates four roles: **S** on the screen, **I** being flipped to (taken, request posted, not confirmed), **P** published and waiting, **D** being drawn. R0510-B kept two buffers and drew the next field into the other half **whether or not** the pending one had been flipped [read, `main.c:1285-1296`; `back_parity = p ^ 1u` is stored whether or not the pending flip has happened]: when two fields completed before a vblank, the drawing went into the buffer on the screen. That is a tear of its own, and the reason a deferred flip needs more than two.

The rules (Gate 1 specifies, Gate 2 reviews; these are the requirements):

1. **One writer per word**, with the project's existing ordering: core 0 stores `pending` (buffer index and a sequence number) with `release`; core 2 takes it with an atomic exchange (`acquire`) and publishes `shown` (and `taking`) with `release` after the reply. No lock; no wait on either side (G0 4.6).
2. **Core 0 never writes S, I or P.** It draws into D, which is the buffer that is none of S, I, P. If a field completes and there is no free buffer to become the next D, core 0 **does not publish and does not wait**: it reuses D (the finished field is dropped, counted `fdrop`). With three buffers this happens only if a field completes while a flip is in flight (the round trip, unmeasured; the probability is about round trip / 20 ms per field if completions are uniform, 5 % for 1 ms [computed]); with four buffers never. **Three or four is therefore decided by sitting (a)'s round-trip figure**, not by argument. Memory: 3 x 1,310,720 = 3,932,160 bytes, 4 x = 5,242,880 [computed], at boot zeroed by the existing byte loop and cleaned; the firmware's granted virtual height is read back already (`granted_virt_h`, `am_fb_rpi4_init`), so a refusal falls back to today's immediate flip and says so on the UART (R0510-B's own pattern, `[R0510B] ... tag refused`).
3. **Newest wins.** At a vblank core 2 flips to the newest published buffer; an older unshown one is dropped (`fdrop`); no new buffer means a repeat (`frep`). R0510 estimated the PAL field and the 50.0 Hz scan-out "beat about once in 600 fields"; the measured `period_us` 19,999-20,000 suggests a rarer beat (G0 2.5), and the instrument counts it. A fixed-lag smoothing queue (stamp each buffer with its field deadline, show it a fixed lag later) is the next step *if* drops and repeats are visible; it is not needed to remove tearing and is not recommended now.
4. **The clean stays on core 0, before the publication** (the A1 contract of ADR-0052: nothing the display reads is dirty in a cache). One option is recorded, not recommended: core 2 can do the `dc cvac` instead, because the project maps RAM Normal, Inner Shareable (`mmu.c:86-87`, `DESC_SH_INNER`) and "cache maintenance instructions that operate by VA to the PoC affect the caches of other PEs in the shareability domain described by the shareability attributes of the VA" [read, DDI 0487 D7.5.9.5, Table D7-3: Inner Shareable -> "All PEs in the same Inner Shareable shareability domain"]. That would take 20,480 `dc cvac` per field off core 0. It also moves the clean's ordering against core 0's last pixel store onto a release/acquire pair and makes the flipper's duty cycle longer; it is a later optimisation with its own measurement.
5. **Lace.** The gating rule of `gov_present_gated` (publish only when `!lace || lof`, one publication per field pair with LACE set, ADR-0058 A2.D3 (b)) is kept exactly; the flipper sees only publications.

### 4.4 Cache and ordering facts used

- Core 0's cleaned data is at the PoC before it stores `pending` with `release` (`dsb sy` after the cleans is already `fb_clean_lines`'s last instruction). Core 2 posts the mailbox request after it has acquired `pending`; the mailbox store is Device memory (`mmu.c:94`), and `mbox_call`'s leading `dsb sy` orders it [read, R0456's Gate 2 review].
- The scan-out reads RAM at or beyond the PoC: "the one assumption that is not an ARM fact" (R0456's review) [read] and the datasheet has no word on it [read]. Unchanged by this release.

### 4.5 The mailbox has one owner afterwards

`mbox_call` posts to the single ARM-to-VideoCore property channel and spins until a reply **on its channel** arrives, using one static message buffer `g_mbox` [read]. Two cores calling it concurrently would steal each other's replies and share the buffer. Today's runtime callers are the flip (`am_fb_rpi4_flip`), the health query (`am_fb_rpi4_query_health`, from `ks_on_status` every 5 s, `main.c:2184`, and from the bring-up stages' helpers, `:645`, `:721`), and boot-time queries (clock, power, firmware revision, DMA mask: before the run) [read, grep]. **Therefore:** after the handover core 2 is the only caller. The health reading moves to core 2 as a periodic query between flips whose result core 0 reads from a cell (the status line then prints a reading with an age; an instrument, not machine state; R-PRES-INSTR-CORES' class (I)). A closed-world check ("every call of `mbox_call`-reaching function on core 0's side precedes `flip_core_start`, or is in a named list") and a runtime guard (a core-0 call after the handover is a printed `FATAL`, not an interleaving) are Gate 1's to specify. Also: a blocking vsync-tag call holds the property channel for up to a period, so core 2 never makes it while a flip is due, and never at the same time as the health query.

### 4.6 The worker's rule set and the W-rules (core 1 and the others)

ADR-0079 D3 is the Denise worker's rule set: W1 "One worker. The amendment names Denise's replay only"; W3 a closed call graph with "not the framebuffer, audio or storage drivers"; W9 rule 5 "no literal load of a UART, mailbox, PMU or interrupt-controller MMIO base" [read]. **A flip worker is the inverse: it must touch the mailbox.** So it cannot be Denise's W-rules amended; it is a second worker with its own rule set (call it F1-F9), reached from `smp_idle` by a branch on the core number, assembly entry with one `bl` to one C function, a checker on the linked ELF with mutants (the W9 pattern), a stack proof (W5), no interrupt unmasked (W7), `-mgeneral-regs-only` (W8). What differs: the C unit may include one tiny mailbox driver **of its own** (not `am_fb_rpi4.c`'s: that one has the audio wait hook, the shared `g_mbox` and the clean loop, all core 0's), may read `cntpct_el0` and `cntfrq_el0` only, may execute `dc cvac` only if the clean option above is taken, and may not call anything else. ADR-0084 amends ADR-0079 D3 W1 by annotation ("one worker per secondary core") and defines F1-F9. **This is the new architecture that sends Gates 2-3 to Opus** (G0 6.4).

Core 1 is untouched: separate cells on their own 128-byte lines (ADR-0080 D3.1's placement rule: "own cell, 128 B, 128-aligned"), no shared word with Denise's cells, no change to the queue, the barrier or `smp_den_worker`. A busy-polling core 2 reads a counter register (no memory traffic) except near a vblank, when it loads the `pending` line; core 0's store to that line costs one coherence miss per field [computed from the cadence, not measured]. The one shared resource is the cluster's thermal and power budget: three cores busy instead of two. The tripwire's discipline (`throttled` 0, `T <= 96,450`) is the check; the status line already prints `throttled` and `temp_mC` (43-55 C in the records) [read, captures].

### 4.7 Liveness, teardown, and epsilon = 0

- **Core 0 never waits for core 2.** Publication is a store; a drop is a counter. If core 2 stops consuming (a hung mailbox), core 0 counts `fstall` (publications unconsumed over N fields) and prints a WARNING on the status line; the machine, the Oracle and the audio are unaffected; the picture freezes. That is the right failure for an output-only process (Manifest 17.3: presentation "run[s] beside them from published state"; "Paula's output publishes nothing back" is the same rule).
- **Teardown.** A `stop` word core 0 sets at run end and a bounded wait for core 2's acknowledgement, outside any line, before the existing `am_machine_cores_stop` ordering; a timeout prints and proceeds. Gate 1 places it.
- **Boot order.** Framebuffer init and audio init (core 0, mailbox) -> `flip_core_start` (handover) -> cores released as today. The calibration sweep and the tag search run on core 2 before the machine starts, where nothing contends.
- **Epsilon = 0.** The flipper reads a buffer pointer and a counter and writes a display offset; it reads nothing the machine computes and writes nothing the machine reads. The hash image (H) has no presentation window and is built with the option OFF, so R0544's board Oracle boots are the same images; the host build is untouched because **nothing in `src/machine` or `include/` changes** (a diff check, as R0543 did). The cut (option B) lives in the HAL sink callback and the HAL governor, outside the machine; ADR-0072's R16-R19 (closed-world checks on the sink calls and the governor's call sites) are amended where they live, as ADR-0081 A-Q2 (a) did, by declaration. Gate 4's proofs: the H hash boots (equal), the frozen suite (233/233 on the ON machine), `check_*` rows, and two cores runs identical at the barrier where the hash covers (unchanged).
- **A/V skew.** A deferred flip adds on average half a vblank period, at most one (20 ms), to the picture's latency against the audio. That is a Platform Output convention (ADR-0052's); I ask (Q5) rather than assume. The elastic audio controller's `lead` is read at the governor, not at the flip, so its tracking is unchanged.

### 4.8 The firmware's virtual-offset flip versus page flipping

The only page-flip interface with an authorised description is the one in use: the firmware wiki's "Set virtual offset" (tag `0x00048009`, X and Y in pixels; "The response may not be the same as the request so it must be checked. May be the previous offset or 0 for unsupported") [read]. It says nothing about *when* the new offset takes effect relative to the display's scan. Other page-flip routes (the display list of the HVS, a second allocation, a different surface) are display-hardware or firmware interfaces with **no authorised source** here (G0 3.2). The release therefore keeps the virtual offset. That the offset takes effect mid-scan on this firmware is the natural reading of the stationary band [inferred]; it is the first thing sitting (a) measures.

### 4.9 R0510-B's dormant code

`vs_calibrate`, `vs_poll`, `vs_flip_now`, the `g_vs` state, the `AMINDS_VSYNC_ALIGN` and `AMINDS_VSYNC_LEAD_US` options, and the `vs:` status fields stay in the tree "for the redesign" [read, R0510 Release Document]. This release *is* that redesign: the code is replaced by the flip worker, and the options leave the deny-list of ADR-0082 D1 (and rule CD7's exemption list names `AMINDS_VSYNC_LEAD_US`) in one edit. The in-loop poll (`vs_poll` at `main.c:1382, 2314`) goes: it is the mechanism the measurement refuted. `AMINDS_VSYNC_PROBE` stays (a probe).

## 5. What "tearing gone" means, measurably

### 5.1 The board instrument (core 2 measures, core 0 prints)

Per 5-second status window, in the existing status line style, from cells core 2 writes and core 0 reads:

| field | meaning |
|---|---|
| `fl` | flips issued |
| `fp` | publications received (core 0 counts what it stored) |
| `fdrop` | published buffers never shown (replaced), and fields core 0 could not publish (no free buffer) |
| `frep` | vblanks with no new publication (a repeat) |
| `fskew` (median / p99 / max, microseconds) | issue instant minus the target instant (predicted vblank plus the phase offset) |
| `frt` (max) | the mailbox round trip of the "set virtual offset" (post to reply) |
| `fL` | the tag's latency estimate (the threshold of the binary search against the return instants) |
| `fanc` (max) | the anchor error at each re-anchor: the predicted return minus the observed one |
| `fsync`, `fstall` | re-anchors; publications unconsumed over N fields |
| `mix` (core 0) | presented frames in which rows of a later field were drawn into the buffer before its publication (T2; zero when the cut is on) |
| `temp`, `throttled` | as today, now read through core 2 |

### 5.2 The calibration image and sitting (a): the only way to see where the schedule lands

The instrument shows when core 2 *asked*. Where the firmware *applied* it, against the physical scan, is invisible to every sourced register. It is visible to a person: **flip between two buffers that differ strongly (all white and all black, each with a numbered ruler) at a fixed phase offset; the line where white meets black on the screen is the landing**, and a photograph with the exposure of at least one frame period freezes it. Sweep the phase offset in steps (provisionally 1 ms, a few seconds each, with a printed schedule on the UART: "phase +3.0 ms from t=40 to t=48"), and the table "phase -> line of the seam" gives the landing latency, its constancy, and the offset where the seam is at the top or the bottom edge (no visible tear). It also answers, on the real display and the real firmware, whether the offset is latched at the vertical sync (the seam would then not move with the phase) or applied at once (the seam moves linearly). One boot, about fifteen minutes, photographs or his description, **nothing judged**.

### 5.3 The pass rule, declared before any capture (the structure; Gate 1 fixes the numbers after sitting (a), and before sitting (b)'s capture)

Provisional numbers are marked (p). Sitting (a) is a measurement: no rule, no verdict (R0540's way). Sitting (b) is the product image on the three titles, six benchmark boots and a short picture check, judged:

- **F1 alive.** In every window after the warm-up: `fl >= 0.97 x vblanks` (p), `fstall` = 0.
- **F2 timely.** `fskew` p99 and max within the half-width of the landing window sitting (a) measured, and `late` (issued after target + 150 us, p) = 0, `early` = 0, in every window.
- **F3 anchored.** `fanc` max <= 100 us (p).
- **F4 cadence.** `fdrop + frep` <= 2 % of vblanks per window (p); the expected beat is rarer.
- **F5 the machine unchanged.** R0543's V1-V4 and V6-V8 hold: `ratio_F` 100, the tripwire `T <= 96,450` with `throttled` 0, no new `FATAL`/`WARNING`, `max_step_cck` as before; the H boots' `[BF]` equal (epsilon = 0).
- **F6 both tear classes counted.** `mix` = 0 when the cut is on; reported, not judged, when it is off.
- **F7 his statement (decides).** In his words, the tearing on the named scenes: *State of the Art* t = 155-190 and the dancers' finale, the words at the start; *Capricorn One* and *Workbench 1.3* at the desktop and in motion. "As before" is a STOP with a finding (never a tier); "gone" passes; "less" is a partial, the finding says which scene remains and the `mix`/`fskew` numbers there. Picture and sound otherwise as usual (R0543's rule: an adverse statement is a STOP).
- **Stop rule (returns to Francesco), declared now.** If sitting (a) shows the landing's spread (the seam's line varying by more than the blanking's 30 lines) or the round trip's max exceeding the blanking, so that no offset can land every flip in it, the release stops after Part A: the finding is the product, and the options are M3 (a new source ruling) or disclosing the band as R0510-A did.

## 6. Scope, the ADR, the model

### 6.1 One release, two parts, two sittings (recommendation)

R0541/R0542 split because a mechanism in `src/machine` had host proofs (pthreads, the Oracle, mutants) that a board half then reused. **Here nothing in `src/machine` changes**, so the split is not by host and board; it is by **risk**: a measurement must precede a design number.

- **Gate 1** ADR-0084 (PROPOSED): D1 the flip worker and core 2; D2 the cell, the buffer roles, the drop rules, N (3 or 4: fixed by annotation after sitting (a)); D3 the mailbox's owner and the handover; D4 the F-rules and the checker; D5 the instrument; D6 the calibration image and sitting (a); D7 the pass rule skeleton (numbers by annotation); D8 the cut (if Q2 yes); D9 the option, the default and the witnesses; D10 the amendments (ADR-0079 D3 W1, ADR-0072 R16-R19 and C-PRES-PICT if Q2 yes, ADR-0082 D1's deny-list); D11 what does not move. A-Q1 asks him to ratify all.
- **Gate 2** blind, Opus.
- **Gate 3 Part A (Opus):** the cell and the buffer protocol as a header-only unit with host threads and an exhaustive interleaving check and mutants (host-testable: the one place a host half has value); the worker (assembly entry, C unit, mailbox driver), the F-rule checker with `--selftest`; the instrument; the calibration image. **Sitting (a)** (Francesco's alone).
- **Gate 3 Part B (Opus):** annotate the ADR with sitting (a)'s numbers; the integration into the Kickstart image (publication, the mailbox handover, the cut, the status fields); delete R0510-B's dormant code; the product image; run sheet. **Sitting (b)** (Francesco's alone).
- **Gate 4** (Sonnet): the rule script with a second reader and `--selftest`, as R0543; the H hash boots; the frozen suite; the `mutate_*` runners; **the F boots of sitting (b) are the shipped image's closing reading for R0544's rule** (G0 7.1).
- **Gate 5** (Sonnet): freeze; the default flipped and merged to `main` at the freeze only on a pass (ADR-0082 D3's rule).

The alternative (two releases: R0546 the calibration, R0547 the machine) is cleaner on paper and costs a second ADR cycle for a decision whose parameters are numbers; I recommend one release with the numbers fixed by annotation.

### 6.2 Files it would touch (estimate, for the size of the thing)

`src/hal/rpi4/`: `main.c` (publication, handover, status), `am_fb_rpi4.c/.h` (N buffers, the mailbox split), `smp_entry.S`, a new `smp_flip_worker.S` and C unit, a new neutral header for the cell; `CMakeLists.txt` (one option, its condition term, the refusals); `tests/`: the F-rule checker, the protocol's host test, `check_*` rows amended, the CD7 list; no `src/machine`, no `include/`, no `reference/`.

### 6.3 The option and the default

A new option (provisional name `AMINDS_FLIP_CORE`) in the shipped configuration's computed condition (ADR-0082 D1), with the same cache trap (D2) and a third witness: the configure line and the banner token, next to `R0542 cores: ON` and ` smp-cores=on` (R-CORES-STALEDIR stands; the fresh-directory rule applies). H, W and K images build with it OFF unless a Gate 1 reason says otherwise. Default ON at the freeze only if sitting (b) passes and he says picture and sound were as usual (Q8).

### 6.4 The escalation decision, once (rule 13)

**Gates 2-3 on Opus; Gates 0, 1, 4, 5 on Sonnet; Fable only for a named Gate 3/4 finding with the reason recorded.** Gate 0's own dependency analysis finds genuinely new architecture, the same finding that escalated R0542: (1) a second worker on a second secondary core, whose permitted instructions are the opposite of ADR-0079 W3/W9 (it touches the mailbox's MMIO); (2) a transfer of the property mailbox's ownership between cores, which no document has done and which a wrong closed-world check would turn into silent reply-stealing; (3) a lock-free ownership protocol over N buffers with drop rules and a proof; (4) a change of the sink/governor call structure (option B) inside ADR-0072's closed-world rules. Counter-view, stated: R0543 and R0544 ran on Sonnet because they placed nothing; this one places a process. A candidate for `gate-deep-investigation` (Fable): if sitting (a) is inconclusive about the firmware's flip latency, the question is a primary-source one with no authorised source, which is a decision for Francesco (M3), not a model.

## 7. Interactions

### 7.1 R0544 (Cores Acceptance), now at Gate 2

R0544 freezes the acceptance reading of **image C as R0543 left it**; its draft ADR-0083 D1.9 already says "If R0546 changes the shipped machine, the closing reading is repeated on the new image by the same rule ... R0546's Gate 4 supplies the final one", and D5 puts the closure audit after R0546 [read, `d45232f4`]. So: R0544 proceeds (its hash boots use H images, built without this option, so they stay valid); its closure audit is written as outline plus draft and **brought up to date at R0546's Gate 5**; R0546's sitting (b) is designed to be that final reading (its F boots on the three titles against R0540's R captures, by the same rule script with the F banner as a parameter). R0546 does not touch R0544's files; two sentences of R0544's draft want a correction by R0544's own owner (Q9): D3's "R0546 is the release expected to fire it" (E-PRES-FULL) and D4's "Q7 superseded by R0546" are right in *scope* and need a scope word.

### 7.2 E-PRES-FULL

R0544's corrected expiry (Q6 a, ratified in his answers): *E-PRES-FULL stands while presentation runs on the bus core; a placement of presentation off core 0 replaces it first.* **The recommended scope (A or B) does not place presentation**: the log, the drain and the draw stay on core 0, the inline drain on a full log is still core 0 calling its own sinks, `pres_inline` is 0 on every capture (peak 199-200 of 512 rows) [read]. The exception therefore **stays, unfired**, and its text is true as written. It fires only under option C. For that case this Gate states the replacement, since R0544's draft asks it of me: ADR-0072 Q4's own alternatives are a wait or a terminal log; a terminal log was rejected (Alternatives 3: it overflowed R0522's frozen 585-line test and "would stop the machine on a long blit that HEAD runs"); the wait was already accepted for Denise's queue as "a second synchronisation point, not a barrier ... flow control between two lines ... a deadline in per-progress form and a proof" (ADR-0079 D2.5 as annotated into ADR-0072 Q4). **The replacement for C would be that same form on the log's ring**: core 0 waits at a line start for the presentation core to free rows, with a per-progress deadline, a `FATAL` line and the proof obligation, not expected to run on the three titles (peak 199 of 512). Because output-only presentation could instead *skip* rather than wait, one more alternative exists (drop video rows, keep the audio samples): it changes what the log promises ("never dropped", D5) and is not recommended.

### 7.3 G-GIC

Still not needed. Polling needs no interrupt (ADR-0079 D8.3: R0510-B "can flip by polling `CNTPCT_EL0` without a GIC" [read], and this Gate agrees on evidence: G0 3.1, 4). R-SMP-ASYNC's trigger ("the first release that unmasks an interrupt on any core") does not fire (W7: `DAIF` all 1 on the flip worker too). G-GIC stays OPEN, trigger-only. What would fire it: an M3/M4 route (a Pixel Valve interrupt), which is blocked at the source first.

### 7.4 R-CORES-STALEDIR and the default image

A new option enlarges the stale-directory hazard (an ON directory later configured OFF keeps its cached value). The remedy is ADR-0082 D2's: fresh named directories and the witnesses, extended by one. The rule CD7 forces the new option into the default's condition or its exemption list; the `AMINDS_VSYNC_ALIGN` term and the `AMINDS_VSYNC_LEAD_US` exemption go with the dormant code (G0 4.9). `config.txt` is unchanged (the 50 Hz mode stays).

### 7.5 The rest of the register

C-PRES-MIX closes under option B (and stays open under A, with `mix` measuring it); R-IP1 (the wrap-spanning step's parity) is narrowed by B (rows are drawn with the field's own parity after the cut) and left as written under A; R-PRES-CORES and R-PRES-INSTR-CORES gain the cell and the status reads as instances; R0510 / R0510-B close at the freeze or return to him by the stop rule; R-C-OUTPUT is the reason sitting (b) carries his statement.

## 8. What is unsourced or unverified (the list)

1. **Every display-hardware register** (HVS, Pixel Valve, HDMI): unsourced, BLOCKING, unused (G0 3.2).
2. **The vsync tag** is hypothesis-grade; its phase against the physical vertical sync is an inference (two physics fit the data, G0 3.3).
3. **When the firmware applies "set virtual offset"** against the scan: not documented; inferred "at once" from the stationary band; sitting (a) measures it.
4. **The 800 us blanking** is the project's own figure; the CEA-861 timing of mode 19 is not from an authorised source here.
5. **The display clock sharing the counter's crystal** (G0 2.5): inferred from `period_us`.
6. **The flip round trip alone** (without the clean) has never been measured; the 1,846 us is clean plus mailbox.
7. **The split of presentation's 3.9-4.3 k cycles a line** between draw, clean and flip: not measured.
8. **Whether the firmware grants a 3x or 4x virtual height**: read back at init, never tried.
9. **That T2 is visible, or that T1 or T2 dominates** on the board: no record counts either (G0 2.4).
10. **The datasheet's page count against the text layer** (A-iv): not rendered.
11. **The Linux `vc4` and `bcm2708_fb` sources**: not admitted, not read; my recollection of what they contain is not used anywhere.

## 9. Questions

Summarised here; the Release Document and `q_domande.md` carry the text. Q1 the mechanism (a flip core, or the whole presentation, or nothing); Q2 the cut at the marker (T2) and C-PRES-PICT; Q3 the sources (counter plus tag only, or admit a display source); Q4 the sequence (one release, probe first; stop rule); Q5 the picture's extra latency convention; Q6 the calibration sitting and the pass rule's structure; Q7 the buffer count by measurement; Q8 the default and the merge; Q9 R0544 and E-PRES-FULL, G-GIC; Q10 scope, ADR-0084, the model.
