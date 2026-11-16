#!/bin/sh
# OSD-HAL research (2026-11-16): the repository lines the findings rest on,
# re-greppable. Usage: sh citations.sh <repo-root> > citations_out.txt
R="$1"; cd "$R" || exit 1
c() { printf '\n## %s\n' "$1"; shift; grep -n -H "$@" | cut -c1-400; }
c "1 PICTURE: the draw is core 0's, core 2 never writes a pixel, core 3 idle" -e 'never writes a pixel' -e 'core 3 stays idle' -e 'the clean stays on core 0' -i docs/adr/0084-flip-core.md
c "1 PICTURE: flip worker rules (no memset, reads only pub/ctl)" -e 'WHAT IT NEVER DOES' src/hal/rpi4/smp_flip_worker_main.c
c "1 PICTURE: the [BF] frame hash is the first statement of fb_on_line, before the crop" -e 'bh_frame_row' src/hal/rpi4/am_fb_rpi4.c
c "1 PICTURE: ADR-0081 D8.3/D8.4 the compared quantity does not depend on the presented rectangle" -e 'does not depend on the presented rectangle' -e 'first statement of `fb_on_line`' docs/adr/0081-denise-replay-on-core-1-board-instruments.md
c "1 PICTURE: the clean covers each closing buffer whole, before publication" -e 'fb_clean_lines_nohook((uintptr_t)fb->base' -e 'fc0_publish(&fb->fc' src/hal/rpi4/am_fb_rpi4.c
c "1 PICTURE: no per-pixel predicate inside a store loop" -e "per-pixel predicate" src/hal/rpi4/am_fb_rpi4.c
c "1 PICTURE: 1080p50 and nearest-neighbour scaler" -e 'hdmi_mode=31' -e 'scaling_kernel=8' src/hal/rpi4/config.txt
c "1 PICTURE: 672 x 512 becomes about 1418 x 1080 (aspect-preserving, unsourced)" -e '1417.5' -e 'keeps the framebuffer' docs/adr/0058-display-fidelity-mapping.md
c "1 PICTURE: HVS / Pixel Valve registers unsourced, BLOCKING" -e 'BLOCKING' releases/R0546_Flip_Core/docs/gate0_research.md
c "1 PICTURE: R0546 Q3 (a) no display-hardware register" -e 'no display-hardware register' docs/adr/0084-flip-core.md
c "2 FONT: the project's own 8x8 glyphs already exist (calibration image)" -e 'own drawing' -e 'k_glyph_' src/hal/rpi4/flip_cal.c
c "2 FONT: FatFs names are code page 437, no Unicode" -e '^#define FF_CODE_PAGE' -e '^#define FF_LFN_UNICODE' -e '^#define FF_MAX_LFN' third_party/fatfs/ffconf.h
c "2 FONT: third-party code in the kernel image: FatFs alone, not a precedent" -e 'Not a precedent' -e 'Any further third-party code' docs/adr/0060-platform-input-sources-and-third-party-code.md
c "2 FONT: licence undecided" -e 'Project Licensing' -e 'governance decision reserved' Aminds_Development_Manifest_v2.2.md
c "3 INPUT: keys with no Amiga position are dropped by the RP2040" -e 'silently not ours' firmware/rp2040/src/am_hid_report.c
c "3 INPUT: F11/F12 unmapped; ISO build" -e 'F11/F12 unmapped' firmware/rp2040/src/am_keymap.c
c "3 INPUT: ISO build" -e 'KBD_FORM_FACTOR' firmware/rp2040/src/main.c
c "3 INPUT: the firmware-side combo precedent (RESET packet)" -e 'detected KEYBOARD-SIDE' -e 'AM_PKT_RESET' firmware/rp2040/src/am_kbd_state.c
c "3 INPUT: packet types and the validity range" -e 'AM_PKT_MAKE = 0x01' -e 'f\[2\] <= AM_PKT_DEV_STATUS' include/aminds/am_packet.h
c "3 INPUT: unknown type -> bad_frame + resync; SEQ gap -> release_all" -e 'b->bad_frame++' -e 'release_all(b);' src/hal/am_input_bridge.c
c "3 INPUT: ADR-0034 D4 arg is the Amiga raw key code, never a HID usage" -e 'never a HID usage' docs/adr/0034-keyboard-serial-input-and-external-input-offload.md
c "3 INPUT: the guest first and always (R0479)" -e 'THE GUEST GETS THE EVENT FIRST' -e 'swallows nothing' src/hal/rpi4/kbd_input.c
c "3 INPUT: the keys are not swallowed (R0479)" -e 'NOT SWALLOWED' src/hal/rpi4/am_disk_select.h
c "3 INPUT: ADR-0068 D2 step 2, observer after the model" -e 'guest still gets' docs/adr/0068-hal-models-at-the-barrier.md
c "3 INPUT: the port calls the observer after the model" -e 'the guest first, R0479' src/hal/am_input_port.c
c "4 TIME: audio underrun = hold the last sample" -e 'REPEATS THE LAST' src/hal/rpi4/am_audio_rpi4.h
c "4 TIME: the governor re-anchors after a stop" -e '^static void gov_prime' -e 'gov_prime();' src/hal/rpi4/main.c
c "4 TIME: the D8 reading declares a stop inside its window" -e 'D8 CONTAMINATED' -e 'THE READING DECLARES ITSELF' src/hal/rpi4/main.c
c "4 TIME: port queue saturation in 1.78 s" -e '1.78 s' docs/adr/0068-hal-models-at-the-barrier.md
c "4 TIME: ADR-0071 N counted in boundaries, never host time; refusal during the interval" -e 'never in host time' -e 'A gesture during the interval is refused' docs/adr/0071-disk-swap-in-amiga-time.md
c "4 TIME: core 0 never waits for core 2" -e 'Core 0 never waits for core 2' docs/adr/0084-flip-core.md
c "5 DISKS: the catalogue's bounds" -e 'AM_DISK_SELECT_MAX' -e 'AM_DISK_SELECT_NAME ' src/hal/rpi4/am_disk_select.h
c "5 DISKS: the filter (.adf, not ._, not a directory) and the one boot walk" -e 'THE CATALOGUE FILTER' -e 'am_storage_list_each(&g_ks_bd' src/hal/rpi4/main.c
c "5 DISKS: one directory, no separators, f_* only at a stop" -e 'define AM_STORAGE_DIR' -e 'st_has_separator(name)' -e 'THE ONE FILE THAT CALLS FatFs' src/hal/rpi4/am_storage_rpi4.c
c "5 DISKS: one load record serves the write-by-LBA" -e 'g.n_sectors' -e 'g.sectors\[run_first\]' src/hal/rpi4/am_storage_rpi4.c
c "5 DISKS: the load stop" -e '0.71 s' docs/adr/0071-disk-swap-in-amiga-time.md
c "5 DISKS: the load stop (A2)" -e '0.82 s' docs/adr/0068-hal-models-at-the-barrier.md
c "5 DISKS: WPRO* always high" -e 'WPRO\* always high' include/aminds/am_drive.h
c "5 DISKS: eject before the write-back" -e 'SO EJECT COMES BEFORE THE WRITE-BACK' src/hal/rpi4/main.c
c "5 DISKS: hash image refuses the swap" -e 'refuses the disk-swap gesture' docs/adr/0070-board-hash-against-host-run.md
c "5 DISKS: one medium and one mirror per disk_io" -e 'mirror\[AM_DISK_MEDIUM_BYTES\]' include/aminds/am_disk_io.h
c "7 SCOPE: Platform Input excluded external drives" -e 'external drives and their device' Aminds_Strategic_Roadmap_v2.1.md
c "7 SCOPE: GPU Presentation research; third-party policy admits FatFs alone" -e 'admits FatFs alone' Aminds_Strategic_Roadmap_v2.1.md
c "7 SCOPE: the experience text" -e 'forget that Aminds is an emulator' -e 'closer to turning on a computer' -e 'does not attempt to improve the Amiga' Aminds_Development_Manifest_v2.2.md
c "7 SCOPE: ADR-0055 D1 no external drives" -e 'no external drives' docs/adr/0055-disk-sense-lines-no-drive.md
