# ADR-0086 - The Disk Menu: F12 from the RP2040, an input filter ahead of the guest, an opaque panel on core 0, DF0's diskette chosen from the catalogue

- **Status:** **PROPOSED, revision 1 (2026-11-16). Not ratified.** No Gate 2 has run. Nothing under `src/`, `firmware/` or `reference/` has changed. This file is the draft; the main session copies it to `docs/adr/0086-disk-menu.md`.
- **Date:** 2026-11-16.
- **Release:** R0564 *The Disk Menu* (milestone *Disk Menu*, `DISK_MENU_MILESTONE_STATE.md`), the first release of the milestone Roadmap v2.2 adds. Branch `r0564-gate0`, at `e6a9e3b4` when this draft was written.
- **Model in force:** Opus 5.5 (`claude-opus-5-5`), a rule-14 deviation from the Sonnet default, recorded in the release document (`releases/R0564_Disk_Menu/R0564_Disk_Menu.md:7`). Gate 0 found new architecture at HAL boundaries (a new RP2040 packet type, a filter ahead of the guest, drawing on core 0), so the escalation is decided once: Gate 2 runs **blind** on Opus (`gate-architecture-review`) and Gate 3 on Opus (`gate-new-mechanism-implementation`).
- **His words, verbatim (each a premise, not reopened here):**
  - *"Vorrei avviare le attività per creare una interfaccia simil OSD per gestire il caricamento e la sostituzione dei floppy (sino a 4)."* (the request, 2026-11-16);
  - *"Q1:a; Q2:a, Q3:a, Q4:a"* (a new Roadmap milestone; DF0 only; F12 through a new RP2040 packet, never seen by the guest; the machine keeps running while the menu is open);
  - *"Roadmap v2.2: «approvo» ; Q5, il font: a, disegnato da noi"* (Roadmap v2.2 approved; the font drawn by the project);
  - *"1:a;2:a;"* (the milestone opens beside SIMD Paths, with its own state file).
- **Evidence** (paths relative to `releases/R0564_Disk_Menu/docs/gate0/` unless stated):
  - `gate0_findings.txt`, the Gate 0 record, items 1-7 (cited **G0 n**);
  - `citations.sh` / `citations_out.txt` (every file:line of the Gate 0 record, re-greppable);
  - `rp2040_build.txt` (the unmodified firmware build);
  - `filter_proto.c` / `filter_proto_out.txt` (the filter's rules over the real `am_input_port.c`, four properties, three mutants);
  - `panel_cost.py` / `panel_cost_out.txt` (core 0's cost, **computed, not measured**);
  - `font_compare.py` / `font_compare_out.txt` (the provenance comparison of `flip_cal.c`'s glyphs);
  - **new in this draft:** `old_bridge_host_probe.c` / `old_bridge_host_probe_out.txt` (what today's unmodified bridge does with a HOST packet, for every ARG value; Context 6);
  - the research records `docs/research/osd_hal/findings.md` (board side) and `docs/research/osd_drives/findings.md` (why DF1-DF3 are not here); the Eon research on branch `research-eon` (`docs/research/eon/findings.md`, not in this tree).
- **Amends and annotates:** the table near the end. One ADR, not several amendments: the clauses are one feature crossing six ADRs, and ADR-0071 is the precedent (one ADR with Amends rows into ADR-0068 A2, ADR-0059, ADR-0061 and ADR-0070). Split amendments (ADR-0034 A2, ADR-0068 A3, ADR-0058 A5, ADR-0071 A1) could be ratified apart and leave half a design in force (G0 7).
- **Manifest §6.3:** it changes a hardware abstraction boundary (the RP2040 packet contract, the input path ahead of the guest, what the framebuffer shows). It is his to ratify.

## Scope

**Touched (by Gate 3, after ratification):**
- the RP2040 firmware: `firmware/rp2040/src/am_hid_report.c` (a second, optional sink), `am_kbd_state.c` (one new emitter), a new host-function table beside the keymap; `am_packetizer.c` and `main.c`'s one call are not changed;
- the shared contract: `include/aminds/am_packet.h` and `docs/adr/packet_contract_rp2040_pi.md`;
- the Pi's common HAL: `src/hal/am_input_bridge.c` and its header (a fourth sink), `src/hal/am_input_port.c` and its header (one host-half function);
- the board: `src/hal/rpi4/kbd_input.c` (the filter's place), one new portable HAL unit for the menu (its name is Gate 1's), `src/hal/rpi4/am_disk_select.{c,h}` (the bound, the order, the refusal print), `src/hal/rpi4/am_fb_rpi4.{c,h}` (the panel's row), `src/hal/rpi4/main.c` (the request's take, the render, the prints, the status line), the CMake option;
- the font's drawing (a text file), the script that generates its table, the generated table;
- the tests and the structure checks named in §Acceptance obligations, each amended where it lives.

**Not touched:** `src/machine/` and the Oracle's view; `reference/` (including `reference/include/aminds/am_packet.h`, the Frozen Reference's own copy); the exporter (`tools/refexport/`); `am_disk_swap`, `am_disk_io`, `am_storage_*` (no new `f_*` call); the frozen releases' `specs/` copies of the packet contract (ADR-0034 A1.1's rule); the calibration image's `flip_cal.c` (Question 13).

## Context

Every file:line below was opened in this session against the tree at `e6a9e3b4`.

1. **Today the diskette is changed by cycling.** The gesture Ctrl + Left-Amiga + Left-Alt moves to the next catalogue entry (`src/hal/rpi4/am_disk_select.h:16-20`, "Owner: Francesco", `:20`); the catalogue is in the order the boot listing printed it (`:68-72`; `src/hal/rpi4/am_storage_rpi4.c:727-732`). It holds 16 entries of up to 63 characters (`am_disk_select.h:46-50`, `AM_DISK_SELECT_MAX 16u`); the comment gives a reason for the name length ("64 is that bound's own order", `:47-48`) and **none for 16**. A 17th diskette or a long name is refused (`am_disk_select.c:52-78`), and the refusal is silent: `ks_catalog_entry` discards the result (`main.c:1874`).

2. **F12 is lost on the RP2040 today.** `emit_usage` drops a usage whose keymap entry is `AM_KEY_NONE` (`firmware/rp2040/src/am_hid_report.c:52-66`, "silently not ours", `:63`); F11/F12 have no entry (`am_keymap.c:50`), and the firmware's own test asserts it (`firmware/rp2040/tests/test_am_keymap.c:174-175`). F12 is HID usage `0x45` in the SDK the firmware builds with (`HID_KEY_F12 0x45`, `/home/francesco/pico/pico-sdk/lib/tinyusb/src/class/hid/hid.h:435`). Both edge loops go through `emit_usage`: releases (`am_hid_report.c:148-155`) before presses (`:163-169`); during a rollover report no key is diffed, only the modifiers (`:140-146`).

3. **The chord precedent.** Ctrl + both Amiga keys is detected on the RP2040 and leaves as a distinct packet type, never as key data (`firmware/rp2040/src/am_kbd_state.c:52-66`, "detected KEYBOARD-SIDE and emits a distinct RESET event", `:57`; `emit(s, AM_PKT_RESET, 0x00u)`, `:65`); the qualifiers still go to the guest (`:67-69`). Caps Lock: the RP2040 owns the lock; each physical press sends one edge, MAKE = lock on, BREAK = lock off, the release is swallowed (`:72-88`).

4. **The frame.** Five bytes `{0xA1, SEQ, TYPE, ARG, CHK = xor}`, types `0x01..0x09`, validity `f[2] <= AM_PKT_DEV_STATUS` (`include/aminds/am_packet.h:30-34`, `:63-69`). ADR-0034 D4 fixes that the boundary is an event packet, that it carries a version field, and that ARG is a post-keymap Amiga value, "never a HID usage" (`docs/adr/0034-keyboard-serial-input-and-external-input-offload.md:275-285`, `:282`). D5 gives the RP2040 the keymap, the Caps Lock locking and the reset combo (`:289-298`). D8 limits the scope to the keyboard (`:473-476`), opened narrowly by A1 (`:478-484`). Amendment A1 added five types inside the v1 frame, edited the header in three places and the contract in three sections (A1.2 (2)-(4), `:653-700`), and did not spend the version: *"mixed-version pairs remain undetectable by construction, with `kbd_seq_gaps` beside `kbd_bad_frame` as the only indication. A §6.3 call, taken."* (A1.6 (5), `:975-978`). The contract document: §2 the byte table (`docs/adr/packet_contract_rp2040_pi.md:30-38`), §3 the semantics (`:42-68`), §4 recovery (`:72-81`), §5 what is not carried (`:85-91`), §6 the codec (`:95-119`).

5. **The Pi side today.** `am_input_bridge_byte` starts a frame only on `0xA1` (`src/hal/am_input_bridge.c:216-219`), validates with `am_pkt_valid`; a failed frame counts `bad_frame` and resyncs by dropping one byte and hunting for the next `0xA1` (`:226-248`; `resync`, `:166-186`). A SEQ gap releases every held key and clears the pointing words before the packet is applied (`:84-100`). The bridge has three sinks, `on_pointing` may be NULL (`:37-45`; `am_input_bridge_init`, `:189-202`); the status line prints `kbd_bad_frame` and `kbd_seq_gaps` (`src/hal/rpi4/main.c:2489-2492`).

6. **What an old Pi image does with a new packet type depends on its ARG (found by this draft).** `old_bridge_host_probe.c` feeds today's unmodified bridge a frame of type `0x0A`, for every ARG `0x00..0xFF` and every SEQ `0x00..0xFF`, followed by every possible next packet (type `0x01..0x09` x ARG `0x00..0xFF`) and a fixed MAKE/BREAK; 589,824 runs per ARG, 43 s in all. A **phantom** is an event that the same stream without the HOST packet does not contain, other than the gap's BREAKs and BTN 0 / SW 0. **For ARG `0x01` - Gate 0's proposed code for MENU (G0 1) - 2,302 runs carry a phantom**; the first is at SEQ `0xA1`: a MAKE of raw code `0x0B`. The mechanism, by hand: with SEQ = `0xA1` the frame is `A1 A1 0A 01 0B`; it fails (type `0x0A`), the resync keeps `A1 0A 01 0B`, and the next packet's first byte `A1` completes a frame that passes the checksum (`A1^0A^01^0B = A1`) with type `0x01` (MAKE) and ARG `0x0B`. **Phantoms occur for ARG `0x01..0x0A` and `0x0C..0x0F` (14 values); `0x0B` loses packets without a phantom; every ARG in `0x00` and `0x10..0xFF` gives no phantom and no loss over the probe's domain** (`old_bridge_host_probe_out.txt`). Gate 0's statement "nothing else changes" (G0 1) holds for those 241 values only.

7. **The input port already knows what the guest holds.** `down` holds the raw codes whose MAKE was accepted and whose BREAK was not; a refused MAKE's BREAK is dropped (`refused_make`); a refused BREAK leaves the key in `down` for the recovery (`src/hal/am_input_port.c:62-96`); an ATTACHED status clears `refused_make` (`:97-102`); the recovery releases `down` in ascending order (`:216-228`). Every member carries an owner tag (`include/aminds/am_input_port.h:105-115`; ADR-0068 A1.D1, `docs/adr/0068-hal-models-at-the-barrier.md:849-856`); the host group is a closed list (A1.D3, `:873`); A1's *What does not change* includes "no new public symbol" (`:886`).

8. **The observer rule is ADR-0068 D3 step 2, not D2.** D2 (`:165`) is "The line call in two phases"; D3 begins at `:195`; its step 2 (`:205-210`) reads: *"For a key event, an optional observer (the board's disk-select gesture, `am_disk_select_event`) is called after the model, so the guest still gets the event first (R0479)."* R0479's principle is in the code: *"THE GUEST GETS THE EVENT FIRST AND ALWAYS"* (`src/hal/rpi4/kbd_input.c:56-64`) and *"THE KEYS ARE NOT SWALLOWED"* (`am_disk_select.h:30-33`). A filter ahead of the queue leaves the boundary's order intact; what it reverses is "always". Six documents call the clause "D2 step 2" (`docs/research/osd_hal/findings.md:65`, `findings.txt:68`, `citations_out.txt:108`, `DISK_MENU_MILESTONE_STATE.md:22`, `releases/R0564_Disk_Menu/R0564_Disk_Menu.md:33`, `Aminds_Strategic_Roadmap_v2.2.md:335`) (G0, the citation correction).

9. **Where the decode runs, and what the sinks may do.** The decode is the host-facing half and runs anywhere on core 0, the wait hooks included (`hal_wait_cb` calls `kbd_input_poll`, `main.c:399-403`), so it can run inside a card stop. The three sinks only push into the port (`kbd_input.c:71-94`), a rule ADR-0068 D8 (2) states (`0068:517-518`) and `tests/check_input_boundary.sh` check (2) pins (`:117-129`). The record sink is called by the port inside its boundary, after each model call (`kbd_input.c:141-155`; ADR-0070 D3): an event never pushed is never recorded.

10. **The draw on core 0.** `fb_on_line` runs on core 0 (ADR-0084 D1.1, `docs/adr/0084-flip-core.md:101`; bracketed `C0P_DRAW` by the probe, `src/hal/rpi4/am_fb_rpi4.c:1042-1051`). Its first statement is the frame hash of the H and W images, before the ready and window returns (`:904-910`; ADR-0081 D8.4, `docs/adr/0081-denise-replay-on-core-1-board-instruments.md:144`). One test per line selects the row rule and the loop bodies (`:913-923`; ADR-0058 A2, `docs/adr/0058-display-fidelity-mapping.md:693-697`); `first`, `cols` and `n` are computed once a line (`:957-972`); the two store bodies follow (`:1006-1037`). Every row of the window is redrawn every field (LACE clear: two rows a line, lines 44..299; LACE set: one row of the pair a field). Core 0 draws into D; core 2 never writes a pixel (ADR-0084 D4.3, `:154`); the closing buffers are cleaned whole before the publication (D4.7, `:158`; `am_fb_rpi4_fc_publish_closing`, `am_fb_rpi4.c:1417-1449`), which is called at `main.c:1338`, `:1430` and `:2939`; the cut runs in `ks_cut` at the field marker (`main.c:2089-2100`). Core 0 never waits for core 2 (D15.1, `:315`). Inside the rectangle *"the platform layer adds nothing"* except A3's six black columns (ADR-0058 D3, `:189`, as amended by A3.D3, `:1185`).

11. **Core 0's margin on the shipped image.** On the F1 research boot (the shipped R0559 machine) rule L holds over 75 windows, worst -2,546 us at t = 315, i.e. 2,454 us above the -5,000 us floor (`docs/research/t10_spooky_b/sitting_2026-11-15/reading.md:21`); the S1 peak on R0559 is 93,234 cycles a line, 96.7 % of B = 96,450, at t = 40 (`releases/R0559_Lazy_Audio/tests/target/sitting_2026-11-15/reading.md:44`). The F1 lesson: GCC splitting one loop took `lead_min_us` to -33,025 us at t = 10 (`docs/research/t10_spooky_b/findings.md`, as G0 3 cites it).

12. **The font's constraints.** FatFs is built with code page 437, long names on, no Unicode API (`third_party/fatfs/ffconf.h:104`, `:140`, `:160`): a name byte at or above `0x80` is a CP437 code. `flip_cal.c` holds 16 glyphs (digits, A B E P S T), *"this file's own drawing (plain block letters; no font was copied)"* (`src/hal/rpi4/flip_cal.c:15`, `:39-50`); it is compiled only into the calibration image (`src/hal/rpi4/CMakeLists.txt:979-984`, `AMINDS_FLIP_CAL`), not the shipped one. The prototype comparison against the 13 installed 8x8 PSF console fonts (`/usr/share/consolefonts`, read only, no bits printed) finds **6 of the 16 pixel-identical to the same characters of one font, Hebrew-VGA8 (1 3 5 8 9 A)**, and `1` identical in 8 fonts; the rest differ by 2-11 pixels of 64 (`font_compare_out.txt`). With 2-pixel strokes in an 8x8 cell the design space is small, so a single identical glyph is expected convergence; six of sixteen against one font is a result the record must show. Gate 0 also recorded an unverified recollection that some of these bitmaps resemble the Commodore 64 character ROM's; no source was read and nothing here rests on it (G0 4).

13. **The catalogue's facts.** It is built once at boot from the listing walk (`main.c:2017-2019`); the walk prints every entry, diskette or not, whatever the bound (`am_storage_rpi4.c:707-733`), so the bound costs nothing at boot. One directory, `/aminds/disks` (`:44`); the only opens are `FA_READ` and `FA_OPEN_EXISTING | FA_WRITE` (`:590`, `:595`); every `f_*` call lives in one HAL file, called only at the stop point (ADR-0060 S3.4, `docs/adr/0060-platform-input-sources-and-third-party-code.md:280-288`; S3.7, `:302-312`). Francesco's card at the F1 sitting held 10 entries, 5 diskettes and 5 macOS `._` forks, in an order that is not alphabetical (`docs/research/t10_spooky_b/sitting_2026-11-15/t10b_f1_spooky.log:33-42`); `ks_catalog_entry` keeps only `.adf` names and skips `._` forks (`main.c:1851-1875`).

14. **The swap today.** `ks_disk_swap` (`main.c:2779-2874`): refused, not queued, while the countdown runs (`:2785-2798`, ADR-0071 D6); the eject; `ks_persist`; refused and re-inserted if sectors are outstanding (`:2828-2835`); the load, a stop of 0.71-0.82 s (`:2837-2852`; 758,151 us on the F1 boot load, `t10b_f1_spooky.log:44`); the countdown armed and `gov_prime` (`:2861-2874`). The insert is `ks_swap_boundary`'s, 100 fields later (ADR-0071 D4). The request is taken at the field boundary, after the port boundary, /KBRST and the countdown (`main.c:3010-3036`); the hash image prints its refusal there (`:3025-3031`; ADR-0070 D1, `docs/adr/0070-board-hash-against-host-run.md:49-51`). `am_disk_select_take` advances `current` at the take and D6's refusal restores it (`am_disk_select.c:152-170`; `main.c:2797`). ADR-0071 says "the gesture" in D3 (1), D6 and D11 (`docs/adr/0071-disk-swap-in-amiga-time.md:34`, `:48`, `:72`) and keeps "the gesture ... and the catalogue's cycling" unchanged (`:80`); ADR-0059 A2.3 (6) names R0479's gesture as the user-chosen stop point (`docs/adr/0059-sd-storage-path.md:1374-1377`).

15. **Eon is the title that needs disk B.** On the host, disk B is asked for through DSKCHANGE* on DF0, polled every two fields; with the swap the demo reaches its "EON" end title; the Oracle with the swap passes over 17,000 fields; "Do not swap before the icon" (`research-eon:docs/research/eon/findings.md:16-29`, `:46-48`). R0563's defects (the wolf head and the lower flock) do not stop disk B being asked for, so this release's acceptance does not wait on R0563 (G0 6).

16. **R-0070-SWAP's trigger fires.** The row's trigger is *"a title that needs a second disk, or R-0069-M2's release"* (`docs/adr/0070-board-hash-against-host-run.md:253-255`), restated by ADR-0071 (`0071:160`, "or the first sitting that wants a swap compared"); the row now lives in SIMD Paths' register (`SIMD_PATHS_MILESTONE_STATE.md:167`). Eon is such a title.

17. **The firmware build differs from the last recorded one.** The firmware builds here unmodified (arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.0, 0 warnings): `aminds_kbd.uf2` 65,536 B, sha256 `f65bab8c6a67f85920ff6c4bbd157ad83bbcab1613bf2964c0f2d6e1965ddec5` (`rp2040_build.txt`). The sources are unchanged since `f7781bd0` (R0472's C-PAD3, 2026-10-03 17:43), and the firmware recorded at R0472's sitting 3 that evening is `b7de1f53…` (`releases/R0472_Joystick_Delivery_Path/docs/gate4_sitting3.md:5`). The cause was not investigated (the SDK or toolchain since 2026-10-03 are candidates). No file with hash `b7de1f53…` was found under `/home/francesco/projects/Aminds/build-rp2040/` or `/home/francesco/aminds-build/*/` (this session's search).

18. **The Manifest's experience texts bind the design.** *"Aminds does not attempt to improve the Amiga. Aminds exists to preserve it."* (§1.8, `Aminds_Development_Manifest_v2.2.md:323`); *"The user experience should be closer to turning on a computer than launching an emulator application."* (§2.7, `:504`). The menu stands in for the hand that takes a diskette off the shelf: hidden unless F12 is pressed, showing nothing of the emulator but the catalogue and the drive (Roadmap v2.2 §9B *Disk Menu*).

The question this ADR settles: how F12 reaches the Pi without reaching the guest, how the guest is kept from the menu's keys without ever seeing a key it was not given, how a panel is drawn on core 0 without moving the frame hash, the Oracle or rule L, and how a diskette chosen from the catalogue goes through ADR-0071's swap unchanged.

## Decision

**Terms.** *Open / closed*: the menu's state. *The guest's keys*: the port's `down` (Context 7). *Owned*: a code whose later BREAK the guest must not get. *A presentation unit*: one cut (one per field, one per field pair under LACE) in images with the cut; one governor flip in images without it.

### D1 - F12 as a HOST packet, and the compatibility rule

1. **Detection, on the RP2040, in host-testable modules only.** `am_hid_report` gains a second, optional sink for host edges, consulted only where `emit_usage` today returns on `AM_KEY_NONE` (`am_hid_report.c:62-64`). A 256-entry host table beside the keymap maps usage `0x45` (F12) to the host function MENU and every other usage to none. The keymap is unchanged, so F12 stays unmapped as a key (`test_am_keymap.c:175` stands). The hook inherits the release-before-press order and the rollover rule (Context 2) by construction. `am_kbd_state` gains `am_kbd_mcu_host(s, fn, down)`, which emits the HOST type **on a press only**. `am_packetizer.c` and the firmware's `main.c` call are untouched (A1's property: the frame code does not change). The usage-to-meaning table is the RP2040's, as ADR-0034 D5 already places the keymap and the combo there.
2. **Encoding.** `AM_PKT_HOST = 0x0A`, inside the v1 frame; the bound becomes `f[2] <= AM_PKT_HOST`. ARG is a project-defined host function code: **MENU = `0x10`** (`AM_PKT_HOST_MENU`). **Codes `0x00..0x0F` are never assigned**: Context 6 shows that `0x01..0x0F` can make today's bridge deliver a phantom event or lose a packet. Codes `0x11..0x7F` are reserved for later functions; bit 7 is reserved so that a later release can add a release edge without a new type (`0x90..0xFF` also gave no phantom, Context 6). A reserved code is ignored on receipt and counted. *(Revision 1 changes Gate 0's `0x01` to `0x10` for the reason of Context 6.)*
3. **Press only, no release.** The Pi needs a toggle; HID boot reports do not repeat; a lost HOST packet strands nothing (the user presses again).
4. **The Pi parser.** `am_input_bridge` gains a fourth sink, `on_host(ctx, fn)`, which may be NULL (a NULL sink drops the event, as `on_pointing`'s does, `am_input_bridge.c:37-45`), and a counter `host` of accepted HOST packets (and one of reserved codes). The HOST case touches neither `held[]`, nor `present`, nor `release_all`. The gap rule stays family-independent (`:93-98`): a gap before a HOST packet still releases the keys. `kbd_input.c` binds `on_host` to the menu. The status line prints `host` beside `kbd_bad_frame` and `kbd_seq_gaps`.
5. **ADR-0034 D4's third invariant is amended for this type only:** *ARG is a post-keymap value - an Amiga raw code for MAKE/BREAK, a host function code for HOST - never a HID usage.*
6. **The compatibility rule. The version nibble is not spent** (A1.6 (5) stands; re-asking is his, and it is not proposed: the frame shape does not change).

   | firmware | Pi image | what happens |
   |---|---|---|
   | new | new | F12 opens and closes the menu; `host` counts each press |
   | old | new | F12 never arrives; the menu cannot open; keys, mouse, joystick and the gesture (if kept) are unchanged |
   | new | old | each F12 press is one `kbd_bad_frame` (two when a byte of the frame is `0xA1`: SEQ `0xA1`, or a checksum of `0xA1`, i.e. SEQ `0x1A` for MENU = `0x10`; computed) and one `kbd_seq_gaps` at the next packet, i.e. a release-all: every key the bridge holds gets a BREAK, mouse buttons and joystick read open. **With MENU = `0x10`, nothing else, over Context 6's domain.** The Pi image's rollback therefore needs no reflash, provided F12 is not pressed (and pressing it only releases what is held) |
   | old | old | today |

   The pair is shipped together; the sitting checks it by the counters (D8, §Acceptance).
7. **Documents amended** (A1's three places, plus one): `include/aminds/am_packet.h` (the enum, the bound, `AM_PKT_HOST_MENU` beside the existing ARG constants); the contract's §2 (the type and ARG rows), §3 (HOST goes to the menu, never to an Ordered Input Event of the guest), §5 (add: *a host key never reaches the guest*), §6 (the codec copy). `reference/include/aminds/am_packet.h` is not touched (the host Oracle decodes no packets). The frozen releases' `specs/` copies stay byte-identical.

### D2 - The input filter, ahead of the queue

1. **Place.** In `kbd_input.c`, inside `sink_event` and `sink_pointing`, before `am_input_port_push_*`. The menu's state machine is a portable HAL unit (no MMIO, host-testable), as `am_disk_select` is (`am_disk_select.h:8-14`). The port's boundary stays the only place the models are entered (ADR-0068 D3); the boundary's order (tick, hook, queue, recovery, /KBRST) is unchanged.
2. **State:** open; `owned[128]`; `caps_pending` (none, MAKE or BREAK); the last BTN and SW words seen on the wire.
3. **Closed.** Every event passes unchanged, except a BREAK whose code is owned, which is dropped (and the bit cleared). With the menu never opened `owned` is empty and the filter is the identity (P1, below).
4. **Open (F12 while closed).** For every code in the port's `down` except Caps Lock (`0x62`), in ascending order (the recovery's own order, `am_input_port.c:216-228`), a BREAK is pushed and the code becomes owned; if the last BTN or SW word is non-zero, BTN 0 and SW 0 are pushed (the bridge's `clear_pointing` pair). This is **one new host-half function of `am_input_port`** (it reads `down`, the port's own word), so the filter keeps no mirror that a refusal recovery could leave stale. Caps Lock is excluded because `down` holding `0x62` means locked, not pressed (Context 3).
5. **While open.** No key event reaches the queue. A MAKE makes its code owned and is given to the menu; a BREAK clears it; a Caps Lock edge only records `caps_pending` (the RP2040's lock moved). DX/DY are dropped; BTN/SW update the last-seen words and are dropped. DEV_STATUS (an attach, not the hand) passes; the keyboard's STATUS passes, and ATTACHED also clears `owned` (a fresh keyboard holds nothing, as the port clears `refused_make`, `am_input_port.c:97-102`). The pointing devices are withheld as well as the keyboard: the hand is on the menu, and a button pressed over the panel would act on the guest's hidden picture.
6. **Close (F12, Esc, or Return's insert).** If `caps_pending` differs from the guest's lock (`down` bit `0x62`), it is pushed, so the guest's lock agrees with the RP2040's. The last BTN and SW words are pushed if non-zero (states, not edges). Keys still physically held at the close stay owned; their BREAKs are dropped later. **Rule: a release of a key the guest never saw pressed is dropped.**
7. **RESET while open** (Ctrl + both Amiga keys, detected on the RP2040): it passes - it is the keyboard's reset line, not a key, and the user meant it - and it closes the menu (Question 3).
8. **Record, replay and the Oracle.** Withheld events are never pushed, so never recorded; the releases at open and the restores at close are pushed through the port and recorded as ordinary KEY_BREAK / KEY_MAKE / MOUSE_BTN / JOY records at their boundary (Context 9). The host run replays exactly what the guest received. The host Oracle has no menu and is untouched.
9. **The properties, already shown on the real port** (`filter_proto_out.txt`; 1,000 seeds x 20,000 random steps, boundaries interleaved): **P1** identity with the menu never opened (200 of 200 seeds identical, SEQ gaps included); **P2** with the menu used: no orphan BREAK, no stuck key, the guest's Caps Lock equal to the RP2040's, buttons released at quiescence (0 violations); **P3** the same with SEQ gaps (no stuck key; orphans are counted as today's gap behaviour: 632 with the filter against 1,138 on today's path for seed 7); **P4** no MAKE reaches the queue while the menu is open (0 sessions). Three mutants each fail (forward the owned BREAK; release Caps Lock at open; open without releasing). Gate 3 rebuilds them on the implemented units.
10. **The instrument** for the acceptance clause *"the guest receives no key it did not see pressed"*: the filter counts opens, withheld, released-at-open, dropped, and `orphan` (a BREAK it forwards for a code not in `down`; expected 0 with the menu used and no SEQ gap), printed on the status line.

### D3 - The menu: its states and keys

1. **States:** closed; open (the list); inserting (Return taken, D7.3). The menu's request to the driver is **one word** (catalogue index + 1), written by the menu and read and cleared by `ks_field` with no call in between, because the menu's keys can be decoded inside the load's stop, in the wait hooks (Context 9).
2. **Keys**, as the guest's post-keymap codes (`firmware/rp2040/src/am_keymap.c:32-33`, `:92-96`): Up `0x4C` and Down `0x4D` move the cursor; Left `0x4F` and Right `0x4E` page; Return `0x44` inserts; Esc `0x45` and F12 (HOST MENU) close. Every other key is ignored by the menu and still withheld from the guest (D2.5). At open the cursor is on the diskette in the drive (or the first entry).
3. **What the panel shows:** a title row; the drive row (`DF0: <name>`, or `DF0: empty - <name> is being inserted` during ADR-0071's interval, static text redrawn at the insert); the list, 11 rows a page, with a position `n/N`; a status row (the refusals of D7.2); a help row. Nothing else of the emulator.

### D4 - The panel on core 0

1. **Composition point: inside `fb_on_line`**, after the frame hash (which stays the first statement) and after `top`, `first`, `cols` and `n` are computed (`am_fb_rpi4.c:957-972`), before the store loops. One added per-line test - *is this row under the panel?*, false whenever the menu is closed - selects a third body: Denise's columns `[0, px0)`, the panel's row over `[px0, px1)`, Denise's columns `[px1, n)`, and the black tail as today. **Never a per-pixel predicate.** The panel's pixels are written into D like Denise's and are cleaned by the same whole-buffer clean before the publication: no new cache rule, no new cross-core protocol, core 2 writes no pixel (ADR-0084 D4.3 unchanged). Because every window row is redrawn every field (Context 10), the panel needs no erase pass.
2. **Why not at the publication**, over the closing buffer: a burst of 340-375 us per closing buffer per field on the field boundary's critical path (`docs/research/osd_hal/cost_estimate_out.txt`, computed), present only in flip images, and it would still need the span skip to be net zero. Inside the draw, the copy replaces the stores it skips, line by line, in every image.
3. **Visibility is latched once per presentation unit:** the "panel shown" word and the panel buffer index are taken at the unit's start (`ks_cut`'s cut, or the governor's flip in images without the cut; one per field pair under LACE), so a published frame never holds half a panel. Gate 1 states the exact point for each image kind.
4. **Geometry:** 640 x 256 framebuffer pixels, centred: rows 128..383 (machine lines 108..235); columns `(cols - 640)/2`, i.e. 16..655 at 672 wide and 0..639 at the 640 fallback (ADR-0058 A3.D3, A3.D5), so it fits both grants. Text cells are 8x8 glyphs drawn at 1 column x 2 rows a pixel (hires, non-interlaced proportions): **80 x 16 cells** (Question 4).
5. **Storage:** 8-bit colour indices, 640 x 128 (one byte a column, rows doubled as Denise's are) = 81,920 B, double-buffered (render into the back one, swap at the latch) = 163,840 B; a 16-entry palette turns an index into XRGB. That is Denise's own loop shape (one load, one table load, two stores), so the copy's per-column cost is Denise's by construction (computed). The 32-bit pre-rendered variant would be cheaper per column but is 327,680 B a buffer against a 1 MB L2 shared by four cores: rejected (G0 3).
6. **Cost, computed, not measured** (`panel_cost_out.txt`; the one measured input is the draw's rate, 3.11-3.43 cycles a stored pixel; the script assumes 1.5 GHz):
   - **menu closed:** one compare and branch per drawn line (256 a field). **Obligation, not a number:** the two store loops' generated code is unchanged against the shipped image (Context 11's F1 lesson), checked by an `objdump` diff of `fb_on_line` at Gate 3;
   - **menu open:** on the 128 covered lines the copy replaces Denise's 640-column span: net about 0 cycles a line (bounded by "no more than the span it replaces"; the load scaling is an assumption); the other 128 window lines are unchanged;
   - **the render**, only when the content changes, at `ks_field` on core 0, into the back panel: the whole panel 170-187 us at the draw's rate a store, 340-375 us with an assumed x2 for the bit test (7-15 % of the worst window's 2,454 us of rule-L margin, once, at open); one text row 11-23 us, so a cursor move (two rows) is 22-46 us. Whole render at open, rows only at a move.
   The board measures it (§Acceptance, boot 4).
7. **Memory:** panel 163,840 B; catalogue 16,384 B at 256 entries; font 768 B (against 6,881,280 B for the five flip-core buffers, ADR-0058 A3.D4).
8. **The panel's constants** (rectangle, cell size, rows) are spelled once, in `src/hal/rpi4/am_fb_rpi4.h`, as A3.D10 requires of the rectangle's.

### D5 - The font, and its provenance

1. **The glyph set:** ASCII `0x20..0x7E` (95 glyphs) plus one substitute glyph (a hollow box) for every byte outside that range, CP437 bytes at or above `0x80` included: 96 glyphs, 768 B. Display only: the catalogue keeps the bytes, so the file opened is the file named. Two names that differ only in non-ASCII bytes look alike on the panel and remain different entries. The frame and the cursor are filled rectangles and inverse colours, so no box-drawing glyph is needed.
2. **Colours:** a palette of four or five indices, his (Question 11). If Workbench 1.3's is chosen, its values are cited from the RKM at Gate 1, not from memory.
3. **The provenance procedure** (recorded here and in the font's source file):
   1. **Who:** Gate 3 drafts the glyphs (Claude); Francesco approves them on his screen at the sitting; his approval is the last step.
   2. **Rules first**, written before any glyph: cell 8x8; glyph in columns 0-6 and rows 0-6, column 7 and row 7 the gutters; descenders in row 7 only, for g j p q y; strokes 2 pixels vertical and 1 horizontal; cap height 7, x-height 5.
   3. **The drawing is the source:** each glyph as eight rows of `#` and `.` in one text file in the repository; the byte table is generated from it by a script (no hand-typed hex). One commit, its author and date, with the statement that no font file or font image was opened while drawing.
   4. **Comparison after drawing:** `font_compare.py` extended to the 96 glyphs and run against every 8x8 font installed on the build machine; the output (distances and font names only) is committed; per font, the identical glyphs are listed. Its limit is stated: it compares only with the fonts present (not Topaz, not the C64 ROM, not any font not installed).
   5. **His judgement** on the comparison: which glyphs, if any, are redrawn.
4. **Drawn fresh.** The menu's font is not seeded from `flip_cal.c`'s glyphs (Context 12: 6 of its 16 are identical to Hebrew-VGA8's). Whether those 16 are redrawn too is Question 13.
5. **Not done:** no third-party font, no ROM bytes, no Topaz (milestone constraint, `DISK_MENU_MILESTONE_STATE.md:52`). A comparison with Topaz would need the Kickstart ROM read by a host tool; it touches the ROM rule, so it is not proposed.

### D6 - The catalogue

1. **The bound, C-DM1 = 256 entries**, names up to 63 characters (unchanged), replacing `AM_DISK_SELECT_MAX 16u`, which had no reason. **The reason, stated:** (a) memory is not the limit (256 x 64 B = 16,384 B, against 6.9 MB of framebuffers); (b) the boot's cost does not depend on it (the walk lists every entry anyway, Context 13); (c) the screen does not bound it, because the panel pages: 11 list rows a page (16 text rows minus the title, the drive row, two separators and the help row), so 256 entries are 24 pages; (d) the card has no subdirectories, so the one directory holds the whole collection, and the bound is set an order of magnitude above the largest multi-disk titles (about 15 diskettes), so that a collection, not one title, fits. **The number itself is a convention** (Question 6): 64, 256 or 1,024 cost the same in kind.
2. **Every refusal prints** one line, `[R0564] not in the catalogue: <name> (full | name too long)`, instead of today's silent drop (Context 1). A name too long is still refused, never truncated (`am_disk_select.c:59-64`).
3. **No rescan.** No new FatFs call site; ADR-0060 S3.4 and S3.7 untouched. Nothing creates, renames or deletes a file while the image runs, and the card is not removed while the board runs from it.
4. **Order: sorted**, case-insensitive ASCII, once at boot (an insertion sort of 256 names is at most 32,640 comparisons, computed), with the sorted catalogue printed once (`[R0564] catalogue n: <name>`), so that the capture and the menu agree - R0479's reason for directory order (`am_disk_select.h:68-72`), kept by printing. If the gesture is kept, it cycles in the same sorted order (Question 5).
5. **Long names:** with 80-column cells every accepted name fits on one row with a two-cell cursor margin. (With 40-column cells a name wider than its row would be cut at display with a final substitute mark; the catalogue keeps the whole name.)

### D7 - The swap from the menu, and what the screen shows

1. **The path.** At Return the menu writes the request word (D3.1). `ks_field` takes it where it takes the gesture today (`main.c:3020-3036`), sets `current` to the index, and calls the **unchanged** `ks_disk_swap` with that name; in the hash image the existing refusal prints. One request word per requester, read at the same point, the gesture first (its order is unchanged).
2. **Refusals**, each shown in the panel's status row and printed:

   | case | what happens | the panel says |
   |---|---|---|
   | ADR-0071's countdown running | the menu does not post; the drive row shows the drive empty with the incoming name; a race of one field still meets D6's refusal, which stands | `DF0: empty - <name> is being inserted` |
   | sectors outstanding (ADR-0071 D3 (4)) | the diskette goes back in; the WARNING line prints | `kept: not saved to the card` |
   | the load fails | the drive is left empty, as today | `load failed: DF0 is empty` |
   | the hash image | ADR-0070 D1's refusal, unchanged | `this image keeps its diskette` |
   | Return on the diskette already in the drive | the menu closes without a swap (`am_disk_select_take`'s own rule: a swap to the diskette already in the drive "is a cost for no change", `am_disk_select.c:159-163`) (Question 8) | - |
   | an empty catalogue | Return does nothing | `no diskette in /aminds/disks` |

3. **The load's stop (0.71-0.82 s).** No field runs, so nothing can be drawn or published (a publication outside the cut would be a new path, ADR-0084 D4.3); the screen holds the last published frame. **Proposal:** on Return the status row is rendered `Inserting <name>` and the request is posted only once a frame carrying that row has been published (one word core 0's own publication sets; core 0 does not wait for core 2, ADR-0084 D15.1). The flip core keeps showing the newest publication through the stop, so the stop shows that frame. After the load the menu closes itself (Question 7).
4. **The 100-field interval.** The menu is closed. Opened again, its drive row reads `DF0: empty - <name> is being inserted`, static text (no countdown, so no render every field); the driver re-renders that row at the insert.
5. **ADR-0071's wording.** D3 (1), D6 and D11 say "the gesture"; they become "a request (the gesture or the menu)". The order and the outcomes are unchanged.

### D8 - The images and the build option

1. **`AMINDS_DISK_MENU`**, a CMake option. **ON by default in the shipped Kickstart image at the freeze** (Question 10). The precedent offers a separate default-flip release (R0542 then R0543); it is proposed not needed, because the menu is invisible until F12 is pressed.
2. **OFF reproduces the base image byte for byte** - the R0559 shipped image `kernel8-r0559-shipped.img`, provided nothing else merges to `main` before R0564's freeze (R0563 might); otherwise the image built from R0564's base commit. That is the rollback, judged by `cmp` at Gate 3. **Obligation:** the shared header's new bound and the bridge's HOST case must not reach the OFF image's code (`am_pkt_valid` is `static inline` in a header both codebases include, `am_packet.h:63-69`). Gate 1 states how (for example, the type and bound named under a macro that the firmware build and the Pi's ON build define); if no way short of changing the OFF image exists, the identity claim returns to him.
3. **The hash image carries the menu, with swaps refused** (Question 9): the filter then runs under the board Oracle (boot 3), and a Return prints ADR-0070 D1's refusal and shows it in the panel.
4. **The calibration image** (`AMINDS_FLIP_CAL`) has no menu.

### D9 - What does not change

- **The machine** (`src/machine/`), the Frozen Reference, the host Oracle and its ε = 0; the barrier hash; the frame hash (it stays `fb_on_line`'s first statement, ahead of every menu pixel).
- **ADR-0071's swap**: the eject, the persist-before-load, the refusal with sectors outstanding, the 100-field interval, the insert, D6's refusal in the interval; `am_disk_swap` and `am_disk_io`.
- **The storage path**: no new `f_*` call, no new stop point (ADR-0059 D3, `0059:172`; D6, `:413`).
- **The frame**: `am_packetizer.c`, the version nibble, the checksum, the SEQ machinery.
- **Presentation's protocol**: core 0 draws, core 2 writes no pixel, the clean precedes the publication, core 0 never waits for core 2 (ADR-0084 D1.1, D4.3, D4.7, D15.1); no consumer of the presentation log moves (D14.2, `0084:308`); the scaler scales the panel with the picture (ADR-0058 A4).
- **The audio path**: the machine keeps running (his Q4 a), so the pause-only clauses the research listed (ADR-0046 D4, ADR-0056 D8) do not apply.

## Amends / Annotates (dated notes at ratification; the code is Gate 3's)

Each row was checked against the text it cites in this session. Annotations are applied inline at ratification, in the project's form, `> **[Amended by ADR-0086 (R0564), RATIFIED by Francesco <date>.]** ...`.

| # | text | kind | change |
|---|---|---|---|
| 1 | ADR-0034 D4 (`0034:275-285`): "`type ∈ {MAKE, BREAK, RESET, STATUS}` ... `arg` is, for MAKE/BREAK, the Amiga raw key code ... never a HID usage"; "its payload is post-keymap Amiga codes" | amendment | a tenth type, HOST (`0x0A`); for it, ARG is a host function code (MENU = `0x10`; `0x00..0x0F` never assigned), never a HID usage (D1.2, D1.5) |
| 2 | ADR-0034 D5 (`0034:289-298`): the RP2040 owns the keymap, the Caps Lock locking and the reset combo | annotation | it also owns the usage-to-host-function table (D1.1) |
| 3 | ADR-0034 D8 (`0034:473-476`) and its R0471 annotation (`:478-484`) | amendment | the scope gains one host key, F12, never delivered to the guest |
| 4 | ADR-0034 A1.2 (3) (`0034:672-689`): the three edits to the header | annotation | a second extension of the same kind: the enum, the bound, the ARG constant (D1.7) |
| 5 | ADR-0034 A1.6 (5) (`0034:975-978`): the version not spent | unchanged | the version stays unspent; re-asking is his and is not proposed |
| 6 | `docs/adr/packet_contract_rp2040_pi.md` §2 (`:30-38`), §3 (`:42-68`), §5 (`:85-91`), §6 (`:95-119`) | amendment | the HOST row and its ARG; HOST goes to the menu, never to a guest event; "a host key never reaches the guest"; the codec copy (D1.7) |
| 7 | ADR-0068 **D3 step 2** (`0068:205-210`): "an optional observer ... is called after the model, so the guest still gets the event first (R0479)" | amendment | events the menu withholds never reach the queue; "the guest gets the event first" holds for every event that does; the boundary's order is unchanged (D2) |
| 8 | ADR-0068 D8 (2) (`0068:517-518`): "the bridge's sinks in `kbd_input.c` call only the port's push"; and A1.D3's last bullet (`:876`) | amendment | the sinks call the menu's filter (a host-half portable unit that calls no model and no machine function), then the push; `tests/check_input_boundary.sh` check (2) (`:117-129`) is amended where it lives |
| 9 | ADR-0068 A1.D3 (`0068:873`): the host group's closed list | amendment | gains the release-at-open function (D2.4) |
| 10 | ADR-0068 A1 *What does not change* (`0068:886`): "no new public symbol" | annotation | true of A1; ADR-0086 adds one public host-half function to `am_input_port` (D2.4); the observer and record-sink sequence (`:883`) stays true |
| 11 | ADR-0070 D1 (`0070:49-51`): the hash image refuses the disk-swap gesture | annotation | the menu's request is refused the same way, at the same point, with the same print (D7.2, D8.3) |
| 12 | ADR-0070 D3 (the record sink; `kbd_input.c:141-155`) | unchanged | the filter is ahead of the port: withheld events are not recorded, pushed ones are (D2.8) |
| 13 | ADR-0071 D3 (1), D6, D11 (`0071:34`, `:48`, `:72`) | amendment of wording | "the gesture" becomes "a request (the gesture or the menu)"; order and outcomes unchanged (D7.5) |
| 14 | ADR-0071 *What does not change* (`0071:80`): "the gesture (Ctrl + Left-Amiga + Left-Alt) and the catalogue's cycling" | annotation | if the gesture is kept (Question 2) it cycles the sorted catalogue (Question 5); if retired, this sentence is annotated as such |
| 15 | ADR-0071 D1, D2 (`0071:30-32`) | unchanged | the interval and its floor |
| 16 | R0479's selection unit (`am_disk_select.h:30-33`, `:46-50`, `:68-72`): not an ADR | superseded by declaration (in the file's comments at Gate 3) | "THE KEYS ARE NOT SWALLOWED" holds while the menu is closed; the bound gets its reason (D6.1); the order is sorted and printed (D6.4) |
| 17 | ADR-0058 D3 (`0058:189`, as amended by A3.D3, `:1185`): "Within the presented rectangle, the platform layer adds nothing ... except those six black columns" | amendment | and, while the menu is shown, the panel's rectangle, whose pixels are the panel's (D4) |
| 18 | ADR-0058 A2's placement sentence (`0058:693-697`): "ONE test per line, at the top of `fb_on_line` ... never a per-pixel predicate" | amendment | a second per-line test (the panel row), still never per pixel (D4.1) |
| 19 | ADR-0058 A3.D4 cost table (`0058:1187-1199`) | annotation | the panel's row: closed, one test a line; open, net no more than the span it replaces (D4.6) |
| 20 | ADR-0058 A3.D10 (`0058:1221`) | annotation | the panel's constants spelled once in `am_fb_rpi4.h` (D4.8) |
| 21 | ADR-0058 A4 (`0058:1272-1415`) | unchanged | the scaler scales the panel with the picture |
| 22 | ADR-0081 D8.4 (`0081:144`); D8.3 (`:143`) | annotation (D8.4); unchanged (D8.3) | the panel's stores follow the frame-hash tap |
| 23 | ADR-0084 D1.1, D4.3, D4.7, D14.2, D15.1 (`0084:101`, `:154`, `:158`, `:308`, `:315`) | unchanged | core 0 draws, core 2 writes no pixel, the clean precedes the publication, no consumer moves, core 0 never waits |
| 24 | ADR-0059 D3, D6 (`0059:172`, `:413`) | unchanged | no new stop point, no rescan, the directory as is |
| 25 | ADR-0059 A2.3 (6) (`0059:1374-1377`): "A THIRD STOP POINT EXISTS, at a moment the user chooses (R0479's disk change, Ctrl + Left-Amiga + Left-Alt)" | annotation | the menu is a second trigger of the same stop |
| 26 | ADR-0060 S3.4, S3.6, S3.7 (`0060:280-312`) | unchanged | no new `f_*` call; no third-party font |
| 27 | ADR-0044 D3, D5 (`0044:132`, `:189`) | unchanged (consulted) | the mailbox framebuffer and the colour mapping |
| 28 | ADR-0046 D4, ADR-0056 D8 | not applicable | no pause (his Q4 a) |
| 29 | SIMD Paths' register row R-0070-SWAP (`SIMD_PATHS_MILESTONE_STATE.md:167`; ADR-0070 `:253-255`; ADR-0071 `:160`) | disposition, his (Question 12) | its trigger fires with Eon (Context 16) |
| - | The six documents that cite "ADR-0068 D2 step 2" (Context 8) | annotated, not rewritten, by the main session; the Roadmap and the milestone file are its to fix | E-DM-CITE |
| - | Manifest, Roadmap | not edited | |

## Alternatives considered

- **The gesture alone, with an on-screen list but no filter** (the keys forwarded as R0479 does). Rejected: the Roadmap's premise is that the guest never sees the menu's keys (his Q3 a); with the machine running, every arrow and Return would reach the guest's program.
- **Pausing the machine while the menu is open.** Excluded by his Q4 a; it would also need the pause clauses of ADR-0046 D4 and ADR-0056 D8.
- **Spending the version nibble for the new type.** Not proposed: the frame shape does not change, and A1.6 (5) already decided the question once.
- **Gate 0's MENU code `0x01`.** Rejected by Context 6: on an old Pi image, 2,302 of 589,824 probed runs give the guest a phantom event (a MAKE of raw `0x0B` at SEQ `0xA1`).
- **Sending F12's release as well.** Not needed: the Pi toggles on the press; the release is reserved (bit 7) for a later release that needs it.
- **A filter that keeps its own mirror of the held keys.** Rejected: a refusal recovery can clear `down` while the mirror stays set; reading the port's own word avoids two truths (D2.4).
- **Withholding RESET while the menu is open.** Considered (Question 3): it would keep the menu from closing by surprise; but RESET is the keyboard's reset line, not a key.
- **Composing the panel at the publication**, over the closing buffer: a 340-375 us burst per closing buffer per field on the boundary's critical path, flip images only (D4.2).
- **Drawing on core 2** (ADR-0084 D4.3: core 2 never writes a pixel) or **rendering on core 3** (a new cross-core protocol; D1.1 keeps core 3 idle). Rejected.
- **A blended or dimmed panel.** Rejected: 4.1-9.4 k cycles a line by the research's estimate (computed), against 3,216 cycles a line of headroom at the S1 peak (Context 11).
- **A 32-bit pre-rendered panel.** Rejected: 327,680 B a buffer against a 1 MB L2 shared by four cores (D4.5).
- **40 x 16 lores cells.** Considered (Question 4): names are cut at about 36 characters.
- **Directory order** (no sort, no print). Considered (Question 5): it is today's order, which is not alphabetical on his card (Context 13).
- **A rescan of the directory at open.** Rejected: a new FatFs call site outside the stop point (ADR-0060 S3.4), for a directory that cannot change while the image runs.
- **Closing at Return and posting at once.** Considered (Question 7): smaller, but the stop then shows whatever was published last.
- **No menu in the hash image.** Considered (Question 9): simpler, but the filter would then never run under the board Oracle.
- **A separate default-flip release** (R0542 then R0543). Considered (Question 10).
- **Seeding the menu's font from `flip_cal.c`.** Rejected (Context 12).

## Consequences

- **The user** opens the menu with F12, chooses with the arrows, inserts with Return; the swap is ADR-0071's (a 0.71-0.82 s stop, then 100 fields with the drive empty, then the insert). The guest receives no key while the menu is open, and none it did not see pressed.
- **The firmware and the Pi image ship together.** Flashing the RP2040 is a step on his hardware, his. The new firmware with the old Pi image costs a release-all per F12 press and nothing else over Context 6's domain; the old firmware with the new Pi image only loses the menu.
- **Core 0**: no per-pixel cost; one test a drawn line when closed; with the menu open no more than the span it replaces on the covered lines; a one-off render of at most about 375 us at open (computed). The board measures it.
- **Memory**: about 181 KB more (panel 163,840 B, catalogue 16,384 B against today's 1,024 B, font 768 B).
- **The structure checks**: `tests/check_input_boundary.sh` check (2) and `tests/check_component_observation.sh`'s rows for `am_input_port` and `kbd_input.c` are amended where they live; `tools/check_rpi4_boot_image.sh` is run on every new image.
- **ADR annotations** at the rows of the Amends table.
- **One sitting is owed**, with a reflash first (§Acceptance).

## Acceptance obligations

**Host (Gate 3; each a test in R0564's own `tests/`, reusing older harnesses by inclusion):**
1. **T-PKT:** the codec round trip with HOST; every ARG; a reserved code ignored and counted; the bound.
2. **T-OLD:** `old_bridge_host_probe.c` against today's bridge, for the code chosen: 0 phantoms and 0 losses; a regression assertion that MENU is not in `0x00..0x0F`.
3. **T-FW:** the firmware's host tests: F12 gives one HOST packet on the press and none on the release; no MAKE or BREAK for F12; the rollover rule; `test_am_keymap.c:174-175` and the unmapped-usage test (`test_am_hid_report.c:207-220`) unchanged and passing.
4. **T-BRIDGE:** the new bridge: the fourth sink, NULL dropped, `host` counted, HOST touching neither `held[]` nor `present`; the gap rule before a HOST packet.
5. **T-FILTER:** `filter_proto`'s P1-P4 and its three mutants rebuilt on the implemented units.
6. **T-MENU:** the state machine: keys, paging at 256 entries, Return on the current diskette, the request word read and cleared once, RESET while open, the refusal rows of D7.2.
7. **T-CAT:** the bound 256 and the refusal prints; the sort and its print; names of 63 characters accepted and 64 refused.
8. **T-PANEL:** on the host mock framebuffer, with the menu closed every row's bytes equal today's `fb_on_line`'s; with it open, the panel exactly inside its rectangle at 672 and 640 wide, LACE clear and set; the latch never shows half a panel.
9. **T-HASH:** the H image's frame-hash stream unchanged with the menu open.
10. **T-ID:** the OFF image is byte-identical to the base image (`cmp`); the ON image's `fb_on_line` store loops are unchanged against the shipped image (`objdump` diff).
11. **T-SWAP:** the request path through the board's driver text extracted verbatim (as R0529's T-SEQ): the menu's request reaches the unchanged `ks_disk_swap`; the hash image refuses.
12. **The font's provenance file and its comparison output** committed (D5.3).

**The board sitting (Francesco's steps; the run sheet in Italian at Gate 3; every kernel from one commit):**

| # | kernel | log name | outcome to check |
|---|---|---|---|
| 0 | none: **Francesco reflashes the RP2040** (BOOTSEL, R0564's `aminds_kbd.uf2`), then boots `kernel8-r0559-shipped.img` | `r0564_s0_r0559_newfw.log` | keyboard, mouse and joystick work as before; each F12 press gives `kbd_bad_frame` +1 (rarely +2) and `kbd_seq_gaps` +1, held keys released, and nothing else (no stray character typed) |
| 1 | `kernel8-r0564-h.img` (hash image, menu present) on *Workbench 1.3* | `r0564_h_wb13.log` | menu never opened: `board_compare` PASS (`[BH]` and `[BF]`) |
| 2 | `kernel8-r0564-f.img` on *Spooky Town* | `r0564_f_spooky.log` | menu never opened: rule L in every window (`lead_min_us >= -5000`), `throttled` 0; compared with F1's worst, -2,546 us |
| 3 | `kernel8-r0564-h.img` on *Workbench 1.3* | `r0564_h_wb13_menu.log` | a Shell open; type; F12 with a letter held; type while open; Esc: `board_compare` PASS (the withheld keys and the releases replay); the filter's `orphan` = 0; his eye: no letter typed while open appears, no key stuck, Caps Lock agrees |
| 4 | `kernel8-r0564-p.img` (core-0 probe) on *Spooky Town* | `r0564_p_spooky_menu.log` | the menu opened at a stated time through the t = 30-45 windows, moved, closed: the draw bracket and rule L with the menu open; his eye: the panel readable, no tear of the panel |
| 5 | `kernel8-r0564-f.img` on *Eon* (disk A in the drive, disk B in the catalogue) | `r0564_f_eon.log` | at the disk-2 icon: F12, choose disk B, Return; `[R0479]`/`[R0529]` lines: eject, empty 100 fields, insert; *Eon* reaches its "EON" title on disk B |

**Rollback:** `kernel8-r0559-shipped.img` with either firmware (D1.6). The firmware's rollback is the image flashed now, not a rebuild (R-DM-FWHASH). Boots 1 and 3 could be one if "never opened, then opened" is accepted for a hash image; they are kept apart because the acceptance says "never opened". Each boot's capture is read against its row before the next.

## Register rows it opens

| row | what | owner | trigger |
|---|---|---|---|
| **C-DM1** (new) | the catalogue's bound, 256 entries, a convention with a stated reason (D6.1) | Francesco | a collection larger than the bound, or his word |
| **R-DM-FWHASH** (new) | the unmodified firmware rebuilt here is `f65bab8c…`; the one recorded at R0472's sitting 3 is `b7de1f53…`; the sources are identical since `f7781bd0`; the cause is not found (Context 17). **Consequence: the rollback firmware is the one flashed on his RP2040 now, not a rebuild**; no copy of the `b7de1f53…` file was found in the two build locations searched. Gate 3 records both hashes and searches for the file | the milestone | the cause found (a reproducible build), the file found, or a firmware rollback needed |
| **R-DM-OLDIMG** (new) | the old-image behaviour with HOST packets is shown over the probe's domain (one HOST press, every next packet, a fixed tail), not over every stream | the milestone | a phantom or a loss seen on an old image with the new firmware |
| **R-DM-COST** (new) | core 0's cost of the panel is computed, not measured (D4.6) | R0564's sitting (boot 4) | the board reading; a rule-L failure with the menu open returns the release to Gate 1 |
| **R-DM-STOPFRAME** (new) | the load's stop shows a frozen frame (the `Inserting` frame if Question 7 is a) | R0564's sitting (boot 5) | his eye judges the stop unacceptable |
| **R-DM-CP437** (new) | names with bytes outside `0x20..0x7E` show substitutes; two such names can look alike (D5.1) | the milestone | a name on his card that the panel does not let him tell apart |
| **R-DM-FONTCMP** (new) | the provenance comparison covers only the fonts installed on the build machine (no Topaz, no C64 ROM) (D5.3 (4)) | Francesco | his word to compare with another source |
| **R-DM-CALFONT** (new) | 6 of `flip_cal.c`'s 16 glyphs are identical to Hebrew-VGA8's (Context 12); they stay as they are by Question 13's recommended answer | the milestone | the next release that edits `flip_cal.c`, or its glyphs entering a shipped image |
| **E-DM-CITE** (new) | six documents cite "ADR-0068 D2 step 2"; the clause is D3 step 2 (Context 8) | the main session | the next edit of each document; the Roadmap and the milestone file at once |
| **R-0070-SWAP** (existing, SIMD Paths' register) | its trigger fires with *Eon* (Context 16); disposition by Question 12 | as Question 12 decides | as Question 12 decides |
| R-DM-DRIVES, R-DM-WPROT, R-DM-GAMES (existing) | unchanged (`DISK_MENU_MILESTONE_STATE.md:65-67`) | Francesco | as stated there |

## Questions for Francesco

Each question lists the recommended option first, with its reason. The Italian page follows Gate 2.

1. **Ratify ADR-0086 and its Amends rows**, after the blind Gate 2: D1-D9 as written, or strike a group. Two points are this draft's own, beyond Gate 0: MENU = `0x10` instead of `0x01` (Context 6), and the pointing devices withheld with the keys while the menu is open (D2.5).
2. **The gesture Ctrl + Left-Amiga + Left-Alt.**
   - (a) **Keep it.** It is the observer after the model, and with the menu open no key reaches the model, so the two cannot interfere. It is the only way to swap with an old firmware, and removing it is a change this release does not need (§6.5).
   - (b) Retire it. The Roadmap says the menu comes "instead", and its header names you as the owner (`am_disk_select.h:20`).
3. **RESET while the menu is open.**
   - (a) **It passes and closes the menu.** It is the keyboard's reset line, not a key, and the user meant it.
   - (b) It is withheld while the menu is open.
4. **The text cells.**
   - (a) **80 x 16, hires proportions.** Every accepted name (63 characters) fits on one row; the proportions are Workbench 1.3's own text.
   - (b) 40 x 16, lores. Larger letters; names cut at about 36 characters on screen.
5. **The catalogue's order.**
   - (a) **Sorted, case-insensitive, printed once at boot.** A user looks for a title by name; today's directory order is not alphabetical on your card; the print keeps the capture and the menu in agreement, which was R0479's reason for directory order.
   - (b) Directory order, as today (no sort, no print).
6. **The bound C-DM1.**
   - (a) **256 entries.** Memory and boot time do not limit it, the panel pages, and it holds a collection an order of magnitude above the largest multi-disk titles. It replaces `AM_DISK_SELECT_MAX 16`, which had no reason.
   - (b) Another value (64 or 1,024 cost the same in kind).
7. **During the load's stop.**
   - (a) **Show `Inserting <name>` before the stop.** The screen freezes for 0.71-0.82 s whatever is chosen; this way it freezes on a frame that says why.
   - (b) Close the menu at Return and post at once; the stop shows whatever was published last.
8. **Return on the diskette already in the drive.**
   - (a) **No swap; the menu closes.** It is `am_disk_select_take`'s own rule: a swap to the same diskette costs a write-back and a reload for no change.
   - (b) Re-insert it (a hand can take a diskette out and put it back).
9. **The hash image.**
   - (a) **It carries the menu, with swaps refused.** Boot 3 then proves the filter under the board Oracle; a Return prints ADR-0070 D1's refusal.
   - (b) No menu in the hash image.
10. **The build option `AMINDS_DISK_MENU`.**
    - (a) **ON by default in the shipped image at the freeze; OFF reproduces the base image (the R0559 shipped image) byte for byte.** The menu is invisible until F12 is pressed, so a separate default-flip release would test nothing more.
    - (b) OFF at the freeze, and a separate release flips the default (R0542 then R0543's form).
11. **The panel's colours, and the glyphs.**
    - (a) **Workbench 1.3's palette** (four colours, their values cited from the RKM at Gate 1), so the panel looks like the machine's own system; **and your approval of the drawn glyphs on your screen at the sitting**, as the last step of D5.3.
    - (b) Another palette you name (the glyph approval stays).
12. **R-0070-SWAP** (its trigger, "a title that needs a second disk", fires with *Eon*).
    - (a) **Re-home it to Disk Menu's register, OPEN, the trigger restated as "the first sitting that wants a swap compared".** This release's acceptance runs *Eon* on the F image and does not need the board comparison of a swap; comparing one needs the swap run in the hash image (a change of ADR-0070 D1), the board's field count related to the exporter's key, and R-IC-ADFSIZE and R-SW-EXP first: its own release (§6.5).
    - (b) Open that release now, so that *Eon*'s swap is compared on the board.
13. **`flip_cal.c`'s 16 glyphs** (6 of them pixel-identical to Hebrew-VGA8's).
    - (a) **Leave them as they are; record the comparison in the register (R-DM-CALFONT).** They are compiled only into the calibration image, never shipped; R0546's calibration readings were taken with them, and redrawing them would change a frozen instrument; with 2-pixel strokes in 8x8 single identical glyphs are expected convergence, and the menu's font is drawn fresh, so nothing shipped inherits them.
    - (b) Redraw them under D5.3's procedure, in this release or the next that edits the file.

*Not reopened:* the version nibble (ADR-0034 A1.6 (5)); a comparison with Topaz (the ROM rule).

## Revision log

- **Revision 1 (2026-11-16):** drafted from the Gate 0 record (`e6a9e3b4`). Beyond Gate 0: Context 6 and the probe `old_bridge_host_probe.c` (MENU = `0x10`, not `0x01`); Amends rows 8-10 (ADR-0068 D8 (2), A1.D3, A1's "no new public symbol") and row 14 (ADR-0071's "the catalogue's cycling"), which the Gate 0 table did not list; D8.2's obligation on the shared header for the OFF image's identity; R-DM-FWHASH's note that no `b7de1f53…` file was found.
