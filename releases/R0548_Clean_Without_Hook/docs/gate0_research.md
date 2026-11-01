# R0548 Gate 0 research - level 2 of the B1-HANG fix: no audio wait hook inside any framebuffer cache clean

**Model and effort, stated as the settings show them** (CLAUDE.md, No Magic): this Gate was written on **Sonnet 5.5** (`claude-sonnet-5-5`), the Gate 0 default (Concurrent Release Protocol rule 11), as the invoking session set it. `.claude/settings.json` carries a `permissions` block and no `model`, `fallbackModel` or `effortLevel` key (CLAUDE.md says so; I did not re-read the file). No fallback was observed.

**Date** 2026-11-01. **Base** `main` at `ec02089b`. **What this document is:** research only. No `src/`, `tests/`, `tools/`, `docs/adr/` or `reference/` change; no commit; the board was not touched and no sitting was simulated. No ROM, ADF or firmware byte appears here. Nothing was built or run; every number is read from a file or computed from numbers read, and says which.

**Grades:** **[read]** quoted from a file in the tree; **[measured]** a figure in a committed record or in a capture under `logs/` (read, not re-taken); **[computed]** arithmetic on those, shown; **[inferred]** my conclusion; **[UNSOURCED]** no admitted source and no record in the repo. The quotations were taken by reading; this Gate wrote no `verify_quotes.sh`. Gate 1 should add one (R0546's `docs/sources/verify_quotes.sh` is the shape).

## 0. The short version

1. **In the shipped image, level 2 changes almost nothing at run time.** After the flip core's handover (`fc_start`, `main.c:2264`, `g_fb_mbox_closed = 1` at `main.c:2090`) core 0 runs no framebuffer clean with a hook and no mailbox spin: the publication's clean already has no hook (level 1), the flip's clean is not reached (the started mode returns before it, `main.c:1394-1400`), and `mbox_call` returns at its guard. **The one hook-carrying clean left in the shipped image is `am_fb_rpi4_init`'s whole-allocation clear, once at boot, before the Kickstart machine runs**: 100 hook calls of 64 KiB each [computed, 1.4]. So the shipped image's run-time behaviour barely changes; the change in its binary is real (the hook call leaves `fb_clean_lines`), its change in what the board does while music plays is nil.
2. **The real change lands in the images that are not shipped:** the flip-off images (R0543's S image, the H hash images, the bench variants) clean the presented buffer with the hook on every present, 20 hook calls per present; the flip-core-without-cut images (G, M) clean each closing buffer with the hook in the publication. These are the images in which a hook-free clean is a new fact for the audio and the keyboard. None of them is the image Francesco listens to.
3. **"Framebuffer cache clean" covers `fb_clean_lines` and its three callers; it does not cover the mailbox spins or the board-hash loop** (2.). That boundary is his, Q1.
4. **Why the hook was there:** R0447 and R0453 cured polled-FIFO starvation (a 577 us FIFO against 1,846 us waits); R0456 put the hook in the clean on the same rule; R0474 added the UART receive drain to the same hook. **Since R0454 the audio is DMA-delivered with a queue of tens of milliseconds** (3.2), and the shipped boots show producer gaps of 9.7 to 14.0 ms with `fifo_empty_drains` 0. The audio margin of a hook-free clean on the DMA path is therefore large [computed, measured]. **The keyboard side cannot be said to have a margin**: the receive FIFO is 16 bytes, the mouse-motion traffic measured at R0474 fills it in about 8.6 ms [computed], and the shipped image already goes without a drain for up to 11.7 to 14.0 ms in *State of the Art* [measured] - and **the captures that carried input traffic were taken on titles with short gaps** (R0546 `c6`, S on *Workbench 1.3*: 106 packets, `max_drain_gap_us` 326, no loss; R0543's *MonkIsla*: 19,102 packets, gap 1,089 us, no loss [measured]); **none carried traffic on *State of the Art***, the title with the 11.7-14.0 ms gaps. (`kbd_present` reads `false` in all of them; `kbd_packets` is the traffic witness.)
5. **ADR route (recommendation):** a new, short **ADR-0085** that supersedes the hook rule for framebuffer cleans, with in-place annotations in ADR-0056 D7, ADR-0052 A1.1 and ADR-0084's note. He ratifies it before Gate 3 (Manifest 6.3).
6. **The sitting:** the shipped image, the three titles, with an A/B against the current shipped image (`kernel8-r0549-shipped.img`) on the keyboard side; pass rule drafted in 5.4, declared before capture. A keyboard-loss measurement needs the RP2040 link attached and traffic made: **whether he can is Q5**.
7. **Residual:** level 2 does not name the access that never completes (E3). It removes the hook from every clean; it does not show the hook safe elsewhere (7).
8. **Escalation, once:** Sonnet for every Gate. Not new architecture, not new CPU state; the edit deletes a call. Fable only for a named finding (8).

## 1. Inventory (question 1)

### 1.1 Every call site of a wait hook

The hook is one function, `hal_wait_cb` = `audio_drain_cb` then `kbd_input_poll` [read, `main.c:383-387`], installed in four places by `install_wait_hooks` [read, `main.c:823-828`: `am_fb_rpi4_set_wait_hook`, `uart0_set_wait_hook`, `am_sd_rpi4_set_wait_hook`, and the run-end hook, which is not a wait] and, for the hash image, by `bh_set_hooks(hal_wait_cb, ...)` [read, `main.c:2326`].

| # | site | file:line | what it waits for | kind |
|---|---|---|---|---|
| H1 | `fb_clean_lines`: every 1,024 lines | `am_fb_rpi4.c:186-191` | nothing; a cache clean's own length | **a framebuffer clean** |
| H2 | `mbox_call`, wait for room | `am_fb_rpi4.c:242-245` | the firmware mailbox's FULL flag | a mailbox spin |
| H3 | `mbox_call`, wait for reply | `am_fb_rpi4.c:250-255` | the firmware mailbox's EMPTY flag | a mailbox spin |
| H4 | `uart0_putc`, TX ring full | `uart0.c:194-199` | the PL011 transmit FIFO | a long device wait |
| H5 | `uart0_tx_flush` | `uart0.c:216-221` | the ring's emptying | a long device wait |
| H6 | `sd_hook` (four loops: poll, timed wait, block transfer) | `am_sd_rpi4.c:43-46, 69, 154, 196, 1010` | the SD host controller | a long device wait |
| H7 | `bh_wait` | `board_hash.c:135-153` (call at 147) | the hash image's buffer, "while the fill exceeds capacity minus W" | a buffer wait (H images only, `AMINDS_BOARD_HASH`) |

The audio producer and the input drain are also called **without** the hook, as ordinary scheduled work: `ks_drain` (`main.c:2646-2652`, every `DRAIN_EVERY` = 32 steps, "about 28,300 times a second" [read, `main.c`'s R0474 comment]), `ks_field`, the governor's wait, and the bring-up stages. Those are not wait hooks and level 2 does not touch them.

`fb_clean_lines` has **three** callers [read]:
- `am_fb_rpi4_init`'s clear, `am_fb_rpi4.c:638`;
- `am_fb_rpi4_flip`'s clean, `am_fb_rpi4.c:972`;
- `am_fb_rpi4_fc_publish_closing`, `am_fb_rpi4.c:1226`, in the images without the cut only; with the cut it calls `fb_clean_lines_nohook` instead (`:1222`, under `AM_CORES_FLIP_CUT`).

Level 1's own comment says what is left: "every other clean (am_fb_rpi4_init's clear, am_fb_rpi4_flip's clean) and every other wait (mbox_call) keeps the hook" [read, `am_fb_rpi4.c:195-200`], and "removing the hook from every framebuffer clean, in every image, is a later release's (level 2), with an audio sitting" [read, `:203-204`].

### 1.2 Which sites are compiled in, and reached at run time, per image family

Image families from `releases/R0546_Flip_Core/tests/target/bench_images_r0546.txt` [read] and `CMakeLists.txt:274-313` [read]: F (the shipped image: cores, flip core, cut), G (flip core, no cut), S (R0543's image: cores, flip off, = `-DAMINDS_FLIP_CORE=OFF`), H (cores hash image, flip off, refused with the flip core, refusal (16) at `CMakeLists.txt:687`), cal (the calibration image, no machine), and the bench variants (no-music, bring-up, vsync probe, W, K).

| family | H1 clean sites reached | when, how often | H2/H3 mailbox spins | H4-H6 | H7 |
|---|---|---|---|---|---|
| **F** shipped | **init's clear only** (`:638`); `:972` is compiled but not reached once started; the publication's clean is hook-free | init clear: twice at boot (below); nothing per field | init (boot) and the pre-handover queries; **none after `fc_start`** (guard, `am_fb_rpi4.c:227`, and core 2 owns the mailbox) | UART at every status line (hook runs only if the ring is full: `tx_stalls=0` in the F captures), SD at the load stop and the persist stop | not compiled |
| **F, grant refused** (`fc_nbuf < 5`, `fc_start` returns at `main.c:2060-2066`) | init's clear and `am_fb_rpi4_flip` every present (20 calls each) | the R0543 path | `fb_post_virt_offset` spin every present | as F | not compiled |
| **G, M** (flip core, no cut) | init's clear; the publication's clean **with** the hook (`:1226`) | per publication, 20 calls per closing buffer | none after the handover | as F | not compiled |
| **S, bench variants, plain, off-ks** (flip core off) | init's clear; `am_fb_rpi4_flip` every present (`main.c:1414`; or `vs_flip_now` under `AMINDS_VSYNC_ALIGN`, `main.c:1181-1184`) | per present: every field, or per pair under LACE; 20 hook calls per 1,310,720-byte buffer [computed, 1.4] | the flip's mailbox post spins with the hook every present | as F | not compiled |
| **H** (hash, flip off, cores) | as S | as S | as S | as F | **yes**, `bh_wait` from `ks_drain` (`main.c:2658`), runs `hal_wait_cb` in a loop while the buffer is over capacity |
| **cal** (no machine, `AM_CORES_FLIP_CAL`) | init's clear; no field loop | once | the flip core's own mailbox use | no SD | not compiled |
| **bring-up** (`AMINDS_BRINGUP_STAGES`, default OFF `src/hal/rpi4/CMakeLists.txt:333-336`) | every stage re-inits the framebuffer (`main.c:3368, 3822, 3901, 3966, 3999, 4160`) with the hook installed (`main.c:3575`) | per stage | per stage | as F | not compiled |

**Boot order in the shipped image** (the short path, `AMINDS_BRINGUP_STAGES` off, `main.c:3730-3752`) [read]: `am_fb_rpi4_init` (3730) with **no hook installed yet**; `query_dma_mask` (3735); `am_audio_rpi4_init` (3742); `install_wait_hooks` (3748); then the Kickstart stage's second `am_fb_rpi4_init` (3966) **with the hook installed**, then `am_audio_rpi4_init` again. So of the two init clears, the first runs hook-free already, and the second calls the hook 100 times (1.4) while the audio device, initialised once and silent, is waiting for the machine. [inferred from the order; whether the hook does anything while `ready` is the device's state at that moment: ADR-0056 D7 says "The producer returns immediately while `!ready`" (`ADR-0056`, re-initialisation paragraph); the first `am_audio_rpi4_init` has completed, so `ready` is likely 1 and the producer runs a no-op feed. **Not established**; Gate 2 reads `am_audio_rpi4.c`.]

### 1.3 What level 2 changes at run time, said plainly

- **Shipped image F:** the hook leaves `fb_clean_lines`. Reached during the music: never (the publication's clean is hook-free already). Reached during the boot: init's second clear, 100 calls, with the Amiga not yet running. **Audio continuity and keyboard drain during play are unchanged by construction.**
- **Flip-core-without-cut (G, M) and flip-off images (S, H, bench):** each present or publication loses 20 producer-and-drain calls per buffer. **These are the images where the audio and keyboard margins of Section 3 matter.**
- **Binary:** every image that links `am_fb_rpi4.c` changes (the function body changes), the flip-off ones included. **No flip-off image stays byte-identical** to R0549's if the edit is in `fb_clean_lines`. `src/machine`, `include/` and `reference/` are untouched, so the Oracle's host side cannot move; the board's H images change only in HAL code outside what the board hash covers (to be shown, not assumed - R-ORACLE-MINUTE's question).

### 1.4 The clean's size [computed]

`AM_CHIPSET_PAL_STD_WINDOW_PERIODS` = 640 and `..._LINES` = 256 [read, `include/aminds/am_chipset.h:1404, 1406`]; `AM_FB_RPI4_REQ_HEIGHT` = LINES x 2 = 512 [read, `am_fb_rpi4.h:62`]; a row is 640 x 4 = 2,560 bytes (32-bit depth, `am_fb_rpi4.h:63`).
- One buffer: 512 x 2,560 = **1,310,720 bytes** = 20,480 lines of 64 B = **20 hook intervals** of 1,024 lines. This matches "20 hook calls" in the finding [read, `gate4_finding_b1_hang.md` Addendum 5 E1] and the host test "20 times (1,310,720 / 64 / 1,024)" [read, `gate3_part_c.md` row 4.2].
- Init's clear with five buffers (`fc_nbuf` 5; `[R0546] flip core: grant ok (virt_h=2560)` [measured, `logs/r0549_c1_f_sota.log`]): 5 x 1,310,720 = 6,553,600 bytes = **100 hook intervals**. The stride is `4 << DminLine` (`am_fb_rpi4.c:622-625` region), 64 on the A72 [read, ADR-0052 A1.1: "1,024 lines (64 KiB...)"].
- ADR-0052 A1.1's "18 calls per field" is the pre-ADR-0058 figure ("1,141,824 bytes, 17,841 lines"); ADR-0052 amended it in place to 1,310,720 bytes and 20,480 lines ("the half is 1,310,720 bytes, 20,480 cache lines") [read, `ADR-0052:388-392`], but kept "18 calls" in the *Audio during the clean* bullet [read, `:405-406`]. A stale number in a ratified text; the new ADR should state 20.

## 2. Is a mailbox spin a "framebuffer clean"? (question 2) - laid out, not decided

His words (2026-10-31, verbatim): "R0546: correzione D9; poi release per il livello 2". As put to him and received: level 2 = "no audio hook inside any framebuffer clean in every image including the shipped one, with an audio measurement sitting" [read, `gate4_finding_b1_hang.md` Addendum 5, "His decisions"]. The state-file ledger adds: "the hook stays in the long device waits (SD, UART)" [read, `COMPONENTS_ON_CORES_MILESTONE_STATE.md:132`] - that clause is the ledger's, it is not in his quoted words.

- **Covered by the words, literally:** H1, `fb_clean_lines` (init's clear, the flip's clean, and in the no-cut images the publication's clean).
- **Named as staying:** the SD and UART waits (H4-H6), by the ledger row.
- **Not covered, not named:** H2 and H3 (the mailbox spins in `mbox_call`), H7 (`bh_wait`). A mailbox spin is a poll of a status register, not a cache operation. But H2/H3 have the same property that matters for B1-HANG: the hook is called while core 0 is inside a framebuffer-driver operation. And the hook was introduced there first: R0447 boot 10 put the drain into the mailbox wait, because "The flip's round-trip blocked the core for up to 1,846 us against the FIFO's 144 us" [read, `main.c` comment near `:3562`; `R0447` record: "7 empty-FIFO drains, worst gap 1,846 us"].
- **What the evidence says about the mailbox spin:** nothing against it. The stop was located "inside the wait hook called from that clean" [read, ADR-0056 annotation]; D9, which removed the hook from the clean and left the mailbox spin's hook, ran to t = 255 s; the lottery's X arm likewise (eight placements to t = 100 s) [read, ADR-0056 annotation]. In the shipped image the mailbox spin is not reached after the handover.

The two readings, for Q1: (a) **cleans only** (his words literally; the mailbox spin keeps R0447's feed); (b) **the framebuffer driver carries no hook at all**, so the driver's hook setter goes (`am_fb_rpi4_set_wait_hook`, `am_fb_rpi4.h:258`) and the mailbox spins poll bare. (b) is a larger change than his words say and would drop R0447's cure (1,846 us waits) for the images that flip with a mailbox call on core 0, which are the flip-off ones.

## 3. Why the hook exists, and the numbers that bound a hook-free clean (question 3)

### 3.1 History [read]

- **R0447 (boot 10), C-AO-R1:** the flip's mailbox round trip starved the polled PWM FIFO: "7 empty-FIFO drains... worst gap 1,846 us" without the hook, "0 and a 29 us worst gap" with it (`main.c` comment near the Kickstart install; `R0447` record).
- **R0453:** the UART transmit spin got the same hook: "the status line ... ~3 ms per line (R0447 boot 6, heard as crackles)" [read, `uart0.h:60-65`; `R0453 gate4_result.md`: "The control is R0447 boot 6 (the same kind of line without the hook: crackles)"].
- **R0456 / ADR-0052 A1.1:** the per-present clean was added and given the hook every 1,024 lines "so a stage with audio already running ... keeps its FIFO fed during the clean instead of starving across it" [read, `am_fb_rpi4.c:165-172`]. The reasoning: "ADR-0046 D5's 144 us rule is designed to hold. That one 64 KiB clean of dirty lines takes under 144 us is read on the target by A1.3's audio reading, not assumed" [read, `ADR-0052:408-411`].
- **R0474:** the receive drain joined the hook: the status line "is 305 characters on a POLLED UART - 26.5 ms of spinning at 86.8 us/char ... 16.5 bytes arrive in that window, against a receive FIFO of 16" [read, `main.c` R0474 comment; `R0474 gate4_sitting1.md`: "16.5 against 16 predicts exactly one overrun per line, and one per line is what the capture shows"].
- **R0454 then moved the audio to a DMA chain**; the polled path remained as "the disclosed, self-testing fallback" [read, ADR-0056 D7]. ADR-0056 D7: "On the DMA path every call site calls the producer: the wait hooks (mailbox, UART), the throttle wait, `DRAIN_EVERY`, and the R0438 loop. R0456's clean inside the flip calls the same hook, which on the DMA path is the producer" [read, `ADR-0056:441-446`]. That is the rule level 2 changes for cleans.

### 3.2 The audio side [measured, computed]

- **Queue depth:** target fill 2,304 samples = 41.6 ms [read, `am_audio_rpi4.h` comment]; that is 55.4 samples per ms [computed]. The DMA chain "holds six to seven segments" of `AM_PWM_DMA_SEG_PAIRS` = 256 pairs [read, `am_audio_rpi4.h`; `am_pwm_dma_rpi4.h:64`]; one segment = 256 / 55.4 = 4.6 ms [computed]. **Measured on the shipped F image, *State of the Art*:** `min_fresh_segments=5`, `max_producer_gap_us=9748`, `dma_hold_episodes=0`, `dma_late_links=0` [measured, `logs/r0549_c1_f_sota.log`, the `[R0454 KS] D8` line]. Five fresh segments = 5 x 4.6 = 23 ms of chain at worst [computed]; the longest producer gap seen was 9.7 ms.
- **Measured producer gaps, shipped F family, no-hook publication clean already in place:** `max_drain_gap_us` 11,730 (R0549 *State of the Art*), 14,034 (R0546 sitting b2, *State of the Art*), 575 (*Capricorn One*), 513 (*Workbench 1.3*); `fifo_empty_drains=0` and `fill_min` 1,820 / 1,998 / 1,858 [measured, `logs/r0549_c1..c3_*.log`, `logs/r0546_c1_f_sota.log`, every status line]. `max_drain_gap_us` is the longest time between two calls of `am_audio_rpi4_drain` [read, `am_audio_rpi4.c:479-482, 514-517`], so on Capricorn One and Workbench the F image's publication clean, which runs between drain calls with no hook, is **bounded above by 575 / 513 us per interval on those titles** [inferred: assumes every clean sits between two measured drain calls; Gate 2 should confirm that the governor path calls the drain around the publication].
- **The clean's own cost per chunk** [measured, R0456, scale stage, no drawing]: "`max_drain_gap_us` 82 against 22-23 without the clean: about 60 us added to the longest core wait", qualified "82 us is a FLOOR of the clean's core cost, not its cost on a drawing stage" [read, `R0456 research_gate0.md:34-38`]. A later image read 39 us [read, `R0456 gate4_target_boot1.md:31-34`]. So 60 to 82 us per 64 KiB chunk on a non-drawing stage, **20 chunks per buffer: about 1.2 to 1.6 ms per buffer** [computed, a floor on a stage that draws nothing]; **the cost on a drawing stage has never been measured per chunk** (ADR-0052 A1.3 read only the overhead ratio: "(ii) Overhead <= 0.03x ... about 150 us per field" [read, `ADR-0052:465-467`], a different quantity).
- **Margin, audio, DMA path:** a hook-free buffer clean of about 1.2 to 1.6 ms [computed floor] added to the longest producer gap seen (14.0 ms) is about 15.6 ms, against 23 ms of chain at `min_fresh_segments` 5 [computed]. **The margin is positive and the chain, not the FIFO, is what the hook-free interval is measured against.** Caveats: the sample rate 55.4 per ms is derived from one comment (41.6 ms for 2,304); the clean's cost on a drawing stage is unmeasured; the figures are the *State of the Art* worst case with the two long events (a 14 ms guest step and a clean) assumed to add - they need not coincide.
- **Margin, audio, polled fallback (ADR-0056 D7):** the PWM FIFO is "64 words ≈ 577 us" [read, ADR-0052 A1.1] and the 144 us rule applies. **A hook-free buffer clean of 1.2 to 1.6 ms exceeds 577 us.** On the polled fallback, level 2 would starve the FIFO during each clean. The fallback is entered when the DMA self-test fails or the mask is 0 (`dma_fallbacks`; "fallback=none" in all F captures [measured, `[R0454 KS] audio delivery: DMA ... fallback=none`]). **This is a real cost level 2 imposes on the fallback path and the ADR must say so** (4.2).

### 3.3 The keyboard side [measured, computed, UNSOURCED depth]

- **Link:** RP2040 to Pi, unidirectional, 115,200 baud, 5-byte packets, no flow control: "at most 2,304 packets a second ... without RTSEn or CTSEn ... so the Pi cannot hold the RP2040 back" [read, `ADR-0068:61-65`].
- **Traffic, measured at R0474:** the firmware's floor, 125 packets/s x 5 B = **625 B/s**; the mouse moving, **359-373 packets/s** (about "3x the floor") [read, `R0474 gate4_sitting3.md:19-20`; `gate4_sitting1.md:61`].
- **FIFO depth 16: carried by R0474, not sourced from the datasheet.** `docs/sources/README.md` of R0474: "Does NOT settle: the receive FIFO's depth. Chapter 11 states a depth only for the disabled case ... The number is therefore not sourced" [read]. The PL011 TRM it points to is not stored. **The depth is [UNSOURCED] in the repo; it is [measured] only indirectly**: 16.5 bytes per status line against 16 predicted exactly one overrun per line and one per line was seen [read, `gate4_sitting1.md`].
- **Overrun semantics, sourced:** BCM2711 ARM Peripherals Table 173, DR bit 11 OE: "Overrun error. This bit is set to 1 if data is received and the receive FIFO is already full" [read, `uart0.h:50-52`; `R0474 docs/sources/bcm2711_ch11_pl011_uart.txt`]. `uart0_getc_nb` counts it per read (`uart0.c:248-254`): "overrun EVENTS, not bytes lost... It is a floor" [read, `uart0.h:50-55`].
- **Longest gap before loss, if the FIFO is 16 deep** [computed]: 16 / 625 B/s = **25.6 ms** (floor traffic; matches R0474's 25.6 ms); 16 / (370 x 5 = 1,850 B/s) = **8.6 ms** (mouse in motion); 16 / 11,520 B/s (the line rate, 115,200 / 10 bits) = **1.39 ms** (a full-rate burst, not seen).
- **The hook-free buffer clean is 1.2 to 1.6 ms** [computed floor]: well inside 25.6 ms; inside 8.6 ms by a factor of 5; **longer than the 1.39 ms line-rate bound**, which is not a traffic that occurs.
- **The shipped image already exceeds the mouse-motion bound without level 2:** `max_drain_gap_us` 11,730 and 14,034 on *State of the Art* [measured]; `ks_drain` calls `kbd_input_poll` (`main.c:2652`) so a gap in the audio drain is a gap in the input drain. 11.7 to 14.0 ms > 8.6 ms. Whether it loses mouse bytes on *State of the Art* **is not on record**: the F, S and H captures of R0546 and R0549 on that title carry `kbd_packets=0`; the two captures with traffic I found (`logs/r0546_c6_s_wb13.log`, 106 packets; `logs/r0543_10_o_monkisla.log`, 19,102 packets) show `uart_rx_overruns=0`, `kbd_seq_gaps=0`, `kbd_bad_sync=0` but on titles whose `max_drain_gap_us` is 326 and 1,089 us, far below 8.6 ms [measured; I read `logs/r0546_c1..c9`, `r0549_c1..c5`, those two and a grep over `logs/*.log` for `kbd_present=true`, which found only older releases' captures]. This is a pre-existing exposure, not level 2's, and the sitting must be built so that it can see it (5).

**Margin summary:** audio on the DMA path: positive, about 15.6 ms used of at least 23 ms [computed, with caveats]. Keyboard: a hook-free clean (1.2-1.6 ms) is small against the gaps the machine already makes (up to 14 ms), so level 2 adds little to an exposure that exists and has not been measured with traffic. **A margin for the keyboard cannot be computed to a pass or a fail from what is in the repo**: depth [UNSOURCED], drawing-stage clean cost [unmeasured], and no capture with traffic on the long-gap title.

## 4. ADR consequence (question 4)

### 4.1 What changes in the ratified text

- **ADR-0056 D7** (`:441-446`): "On the DMA path every call site calls the producer: the wait hooks (mailbox, UART)... R0456's clean inside the flip calls the same hook". ADR-0084 already annotated it for one call site [read, `ADR-0056:448-455` area: "One call site leaves this rule: the publication's clean ... Scope: this one call site, and only with the cut ... This annotation does not decide it."]. Level 2 takes the whole clause: no framebuffer clean calls a hook.
- **ADR-0052 A1.1, "Audio during the clean"** (`:405-411`): the bullet that sets the hook every 1,024 lines and the "144 us ... is read on the target" clause. Both go; "18 calls per field" is already stale (1.4).
- **ADR-0084's note of 2026-10-31** and A-2: "the later release his words name" - closed by level 2.
- **ADR-0056 D7's polled fallback** (`DRAIN_EVERY` = 32, the 144 us rule): the rule that makes the hook necessary there is not removed; the ADR must state what the fallback now does across a clean (4.2).

### 4.2 Amendment or annotation

Both ADR-0056 D7 and ADR-0052 A1.1 are rules Francesco ratified (R0447/R0454 and R0456, "ratifico R0456"); level 2 reverses part of each. ADR-0084 put level 1 in an annotation of D7 plus its own note, by his words approving the annotation. **Recommendation, not a decision:** a new **ADR-0085** ("Framebuffer cleans carry no wait hook"; the next free number: `docs/adr/` ends at 0084, and `packet_contract_rp2040_pi.md` is not numbered), short, with (i) the rule, (ii) the in-place annotations in ADR-0056 D7, ADR-0052 A1.1 and ADR-0084's note, (iii) the fallback decision below, (iv) the sitting's pass rule. The alternative, an annotation of ADR-0056 D7 only, is what level 1 did; it is lighter, and leaves ADR-0052 A1.1's bullet contradicting the code. Q3.

**What he must ratify (Manifest 6.3; the rule is a ratified one):** the boundary of Q1; that the polled fallback is handled as one of (a) the hook-free clean in every path, the fallback's FIFO starving across a clean (accepted: the fallback is disclosed as degraded), (b) the clean calls a hook only when the delivery path is the polled fallback (a run-time test, which keeps the hook in the code and does not remove it from every image, against his words), (c) the polled fallback is removed or refused when a clean is due (a larger change). **I recommend (a) and the disclosure:** the fallback has not been entered in any F capture, it is described as degraded, and (b) puts back what his words take out. This is a further question: Q2's second half.

## 5. The measurement sitting (question 5)

### 5.1 What the shipped image already prints [read; measured values from `logs/r0549_c1_f_sota.log`]

On the status line (`main.c:2338-2520` region): `ratio`, `max_step_cck`, `fifo_empty_drains`, `max_drain_gap_us`, the `flip:` fields (`fsync`, `fstall`, `late`, `mix`, `frt`), `aw: fields fill_min rs_step lead_min_us late`, `kbd_present kbd_bad_sync kbd_bad_frame kbd_seq_gaps uart_rx_overruns in_refused kbd_packets`, `tx_stalls tx_max_fill`, `throttled`, `temp_mC`. At the start of the stage: `[R0454 KS] audio delivery: DMA ... fallback=none` and the D8 line with `dma_hold_episodes`, `dma_late_links`, `min_fresh_segments`, `max_producer_gap_us`.

- **Audio continuity:** `fifo_empty_drains` (starved drains), `dma_hold_episodes` and `dma_late_links` (the chain ran dry or a link was late), `min_fresh_segments`, `fill_min`, `aw late`, `max_drain_gap_us`, and the ear. All exist.
- **Keyboard loss:** `uart_rx_overruns` (floor of events, 3.3), `kbd_bad_sync` / `kbd_bad_frame` (decoder rejects), `kbd_seq_gaps` (the packets' sequence numbers: a lost packet is a gap regardless of the OE flag; ADR-0068 D: "a SEQ gap gives up to 131 events"), `in_refused`, `kbd_packets` (traffic proof). All exist.
- **Missing:** (1) **traffic.** In the R0546 and R0549 captures `kbd_packets` is 0 except `r0546_c6` (106 packets): the RP2040 was not driven during the sittings. Without packets the loss counters measure nothing. (An RP2040 is therefore on his bench at least sometimes - R0543's MonkIsla run carried 19,102 packets - so Q5 asks only whether he can drive it in this sitting.) (2) **A time-resolved view.** The counters are cumulative; there is no counter of the longest interval between two `kbd_input_poll` calls, so a loss cannot be tied to a gap. `max_drain_gap_us` is the audio drain's, and `kbd_input_poll` is called with it in the hook and in `ks_drain` but also from `ks_field`; the equality is by construction, not measured. (3) **The clean's own duration**: no counter times the hook-free clean (see Q7).

### 5.2 What is needed, minimally

- **No new instrument for the audio** (the existing counters carry it).
- **For the keyboard: traffic, not code.** The RP2040 link attached, keyboard typing and the mouse moved for a declared time, the same script on the control and on the new image. R0474 did this (case B: "the mouse moving, for 30 s", case B2: still) [read, `gate4_sitting3.md`].
- **An optional instrument** (a field, not recommended for the shipped image): the longest gap between two input polls, `max_kbd_gap_us`, in the same style as `max_drain_gap_us`. It would change the status-line grammar, which `tests/check_cores_log_grammar.sh` and `tests/check_flip_log_grammar.sh` pin, for a quantity only the sitting wants. **It belongs, if at all, in a bench image, not in the shipped one** (Q7).

### 5.3 Titles and boots

The three titles the closing readings used: *State of the Art* (260 s in the captures), *Capricorn One* (285 s), *Workbench 1.3* (200 s) [measured, last status lines of `logs/r0549_c1..c3`]. *State of the Art* carries the 14 ms steps and the music, so it is the audio and the keyboard-gap worst case.
- **New image, three boots**, F' (shipped configuration with level 2).
- **Control, one boot, the same title and the same input script:** the current shipped image `kernel8-r0549-shipped.img` on *State of the Art*, so the keyboard comparison has a baseline with traffic (the existing logs have none).
- Total **four boots** (Q4); the write test is not part of it (R-WRITETEST-R0549 is a separate row and he declined it at R0549).

### 5.4 Draft pass rule, declared before any capture

Every threshold below is from a number in 3 or a rule R0546/R0549 already used; nothing is invented. **Draft; his decision, Q6.**

- **P1 (no stop):** the status lines run to the title's end (SOTA t = 260, Capricorn t = 285, WB t = 200 as in the controls), no `FATAL`, no `WARNING`, `ratio=100`, `throttled=0x00000000`, `temp_mC` reported. A stop is a finding (a hang reopens B1-HANG; R0546's D12.4 row 1 is the precedent).
- **P2 (audio, hard):** `fifo_empty_drains=0` on every line; `dma_hold_episodes=0`; `dma_late_links=0`; `aw late=0`; `fallback=none`; `min_fresh_segments >= 5` (the control's value). His ear: "picture and sound as usual" was R0546's and R0549's statement form.
- **P3 (audio, reported):** `max_drain_gap_us`, `max_producer_gap_us`, `fill_min` are compared with the control's and recorded; they are not thresholds because boot-to-boot variation is itself unmeasured (11,730 vs 14,034 on the same title and different images).
- **P4 (keyboard, relative):** with the same input script, `uart_rx_overruns`, `kbd_bad_sync`, `kbd_bad_frame`, `kbd_seq_gaps` on the new image do not exceed the control's, and `kbd_packets` shows the traffic was sent (nonzero, comparable). Also absolute, reported: if all are zero, the keyboard side shows no loss.
- **P5 (picture):** unchanged from R0546's reading: `mix=0`, `fstall=0`, `fmis=0`, his tearing statement. Level 2 should not touch it.
- **Invalid:** a wrong-disk or unattached-RP2040 boot is repeated (the R0543 precedent: "a wrong-disk invalid boot pair was repeated"), `kbd_packets=0` makes P4 void and says so.
- **Reading by two readers** (the Python and Perl pair the R0546 rules used) is the established form; Gate 1 writes the rule file the same way, declared and committed before the capture.

## 6. Identity and tests (question 6)

### 6.1 Images [inferred from 1.3]

- **Change (bytes):** every image that links `am_fb_rpi4.c`: F, G, M, S, H, W, K, the bench variants, the calibration image, the plain and research images. The edit is in `fb_clean_lines` or its call sites, which are compiled in every view (`check_publish_clean.sh` P3: "fb_clean_lines exists once and calls g_wait_hook exactly once" in every view [read]).
- **Stay byte-identical:** none, if `fb_clean_lines` loses its hook in every image. An image-identity row for level 2 would read the other way: **only the intended hunk differs** (diff of the `.text` of `fb_clean_lines` and the two functions that inlined it, not of the machine). `src/machine`, `include/`, `reference/`, `uart0.c`, `am_sd_rpi4.c`, `board_hash.c` and `main.c` should not need an edit if Q1 is (a) [inferred]; Gate 1's spec states the set.
- **Layout consequence, remembered:** the hang is placement-sensitive - "every change on the hook path hides it" [read, `gate4_lottery.md:21`]. The L2 image is a new placement. **A clean run of it is not evidence that the access is safe.** (7)

### 6.2 Frozen checks that pin the touched code and must be amended where they live [read; none run]

- `releases/R0546_Flip_Core/tests/host/check_publish_clean.sh` (`--selftest`; registered in `verify`, `CMakeLists.txt:3951, 4651`): **P1** (publication calls `fb_clean_lines_nohook` and never `fb_clean_lines`), **P2** (the no-hook clean names no hook), **P3** ("`fb_clean_lines` ... calls `g_wait_hook` exactly once" - false after level 2), **P4** (callers), **P5** (no-cut views: "calls `fb_clean_lines` - the hook kept" - false), **P6** ("`g_wait_hook` is called at exactly three sites, `fb_clean_lines` (one) and `mbox_call` (two)" - becomes two under Q1 (a), zero under (b)). Its eight mutants are anchored on the text that changes. **It is rewritten by the new release, in the new release's own `tests/`**, as the CLAUDE.md rule says (new tests go in the new release's folder; amending an older release's assertion because a ratified rule changed "is the one thing that still belongs where the assertion lives" - the old file is amended in place, its previous assertion recorded).
- `releases/R0546_Flip_Core/tests/host/run_publish_nohook_test.sh` + `test_publish_nohook.c`: "with the cut the publication ... calls the wait hook 0 times; without it, 20 times" [read, `gate3_part_c.md` row 4.2]: after level 2 the second count is 0.
- `tests/check_flip_mbox.sh` (M1-M8; reads `mbox_call` and the callers): unaffected under Q1 (a); affected if the mailbox spins change (b).
- `tests/check_smp_barrier.sh` B12 / `tests/check_smp_release.sh` R8: they pin `uart0.c`, `uart0.h`, `boot.S`, `mmu.*`, `link.ld` to the base (B12: `("boot.S", "mmu.c", "mmu.h", "link.ld", "uart0.c", "uart0.h", ...)`, `check_smp_barrier.sh:970`). **`uart0.c` must not be edited** (the hook stays there: consistent with Q1 (a) and the ledger). `am_fb_rpi4.c` is not in that list [read].
- `tests/r0542_frozen_view.py` and `declared/src__hal__rpi4__CMakeLists.txt.patch`: the pins cover `src/hal/rpi4/CMakeLists.txt` and `tests/check_smp_release.sh`; **an edit of `am_fb_rpi4.c` alone does not re-cut them** [read: the `DECLARED` and `R0543_DECLARED` tables name those files]. A CMake edit would. Level 2 needs none.
- `tests/check_cores_structure.sh` CS7 (`off_preprocessed_identity.sh`): the preprocessed identity of the machine; unaffected by a HAL-only edit.
- `tests/check_board_hash.sh` and `tests/check_component_observation.sh`, `tests/check_interlace_gating.sh`, `tests/check_display_window_spelling.sh`: scan `am_fb_rpi4.c` (`check_board_hash.sh:272, 334`); **the scans of text outside the board hash's `#ifdef` and the sink's window spelling must be run** at Gate 3; I did not read them to the line.
- `tools/check_rpi4_boot_image.sh`: names `am_fb_rpi4`; its clauses are a Gate 3 read.
- The OFF-identity method (`off_identity.sh`): its meaning changes - there is no byte-identical row; the useful row is "the image differs from the base only in the hunk" (6.1).
- The Oracle at epsilon = 0 and `verify` are run as usual; the machine does not change.

## 7. Residual honesty (question 7)

**What level 2 closes:**
- every framebuffer clean in every image is hook-free; the static check (rewritten) and a host test pin it;
- the condition "the hook is called from inside a cache clean" no longer occurs anywhere in the tree, so the failure that was located (core 0 inside `hal_wait_cb` called from `am_fb_rpi4_fc_publish_closing`) cannot occur through any clean.

**What it does not close:**
- **The failing access is not named** [read, E3]: "The failing access is not named. No software defect on the hook path was found ... What remains is a memory or MMIO access, or a cache operation, that does not complete when the producer runs inside that clean." Level 2 removes that precondition; it does not remove the access.
- **The hook still runs in the mailbox spins (Q1 a), the UART waits, the SD waits and the hash image's buffer wait.** E3 states the risk: "If the access can hang in a producer state reached elsewhere, a future change of layout or timing could expose another call site." Level 2 does not retire that sentence; it narrows its surface.
- **A clean run of the L2 image is weak evidence**, because the stop depends on placement. D9 ran to t = 255 s; the lottery's X arm ran 8 of 8 to t = 100 s and the unfixed kernel stopped 10 of 10 at t = 75 s [read, ADR-0056 annotation; Addendum 5 E1]; that is the evidence for level 1's mechanism. Level 2's sitting cannot add to it for the shipped image, whose hook-with-clean was already removed.
- **The flip-off images' hook-in-clean has never been seen to hang** (M to t = 260, D3 to t = 265, S through its sittings [read, Addendum 4 D5]); so for them level 2 is precautionary, with a cost to the polled fallback (3.2) and an unmeasured keyboard cost.
- A register row stays open for the unnamed access (a new row, owner: the closure audit or a future finding, trigger: any stop of the same kind).

## 8. Escalation decision, once (question 8)

**Sonnet for every Gate (0, 1, 2, 3, 4, 5).** Rule 13's test: "genuinely new architecture or new CPU state" [read, `CONCURRENT_RELEASE_PROTOCOL.md:136-141`].
- It adds no mechanism, no cell, no worker, no core state, no protocol. The edit deletes a call and a counter from one function and rewrites its checks.
- The pattern is proven: R0546 part C did it for one call site (the publication) on Opus, as a Gate 3 under R0546's own Q10 escalation, *not* because the edit was hard but because the release it belonged to was escalated [read, `gate3_part_c.md` header: "assigned by the orchestrating session under Q10"].
- The subtle part - the unnamed access - is not this release's work; it is its residue. If Gate 3 or 4 meets a stop, that is a finding: rule 13's second bullet allows Fable "for that finding only", with the reason recorded.
- **Deviation note:** the invoking orchestrator may run later Gates on Opus as it did for R0546 part C and R0549; if so, that is a recorded deviation under rule 14, not this decision.
- The Gate 2 review could use `gate-architecture-review`; I do not recommend it: there is no new architecture to review. A blind Sonnet review of the ADR's wording against 3 is enough.

## 9. Interactions (question 9)

- **R0550** (the presented area widened, ADR-0058 amendment; reserved, Gate 0 after R0548's freeze, `COMPONENTS_ON_CORES_MILESTONE_STATE.md:135`): same file (`am_fb_rpi4.c`: width, height, pitch, `zero_len`, the clean ranges, `AM_FB_RPI4_REQ_*`). R0548 first, as he ordered ("LEFTCOL: a dopo R0548"). **R0550 must re-derive 1.4 and 3.2**: a wider window grows each buffer's clean. The hook-free clean is then longer and the margins of 3.2 and 3.3 shrink with it. R0548's pass rule values (5.4) are for the 640 x 512 window.
- **The Components on Cores closure audit** (his order after R0548, R0549 D4): R0548 is the last release before it. The audit places the rows below. It also owns **R-FLIP-DECL** (declared-hunk pins).
- **Open register rows R0548 touches** [read, state file]: R0546 row (`:131`: "B1-HANG ... level 2 reserved"), the R0548 row (`:132`), R-FLIP-FIRMWARE / R-FLIP-POWER (the shipped image's boots are the evidence base; firmware `start4.elf` of 06 October is the delivery directory's `fw-2026-10-06`), R-WRITETEST-R0549 (not part of this sitting), R-ACC-REPEAT (ADR-0083 D1.9: "the closing reading repeats on the final image" - the shipped image changes again here, so the audit should say which image its acceptance reading was taken on). **New rows proposed:** (1) R-B1-ACCESS-UNNAMED (the access, E3); (2) R-KBD-LOSS-BASELINE (no capture with input traffic on `State of the Art`; it already exceeds the mouse-burst bound, 3.3); (3) R-POLLED-FALLBACK-CLEAN (the hook-free clean starves the polled fallback by construction, 3.2).
- **R-ORACLE-MINUTE / board hash:** the H images change only in HAL code outside the hash's coverage; Gate 1 must say it and Gate 3 must show it by the existing H-image recipe, since the Oracle's board half would otherwise be an unproved identity.

## 10. What I could not establish

- Whether the audio producer does anything during the two boot-time init clears (device `ready` state): Gate 2 reads `am_audio_rpi4.c`.
- The hook-free clean's duration on a drawing stage, per chunk or per buffer. Only a non-drawing floor (60 to 82 us per chunk) is on record; and the inference that Capricorn/WB's 575/513 us gaps bound the publication clean.
- The receive FIFO depth from a source. The PL011 TRM is not stored in the repo.
- Whether an RP2040 link is attached on his bench and can be driven (Q5).
- Whether `check_board_hash.sh`, `check_interlace_gating.sh`, `check_display_window_spelling.sh` and `check_rpi4_boot_image.sh` pin text that level 2's edit touches: they scan `am_fb_rpi4.c`; I did not read their rows to the end.
- What the hang's access is (7).
