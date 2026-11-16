#!/bin/sh
# R0564 Gate 0: every file:line the findings rest on, re-greppable from the worktree root.
# Usage: sh releases/R0564_Disk_Menu/docs/gate0/citations.sh > releases/R0564_Disk_Menu/docs/gate0/citations_out.txt
c() { t="$1"; shift; f=$(eval echo \${$#}); echo "## $t"; LC_ALL=C /bin/grep -a -n "$@" | sed 's/^/   /'; echo; }
c "1 RP2040 drops a key with no Amiga position" -e 'silently not ours' firmware/rp2040/src/am_hid_report.c
c "1 releases before presses, the emit loops" -e 'emit_usage(keymap, r->keys\[i\], false' -e 'emit_usage(keymap, now_keys\[i\], true' firmware/rp2040/src/am_hid_report.c
c "1 F11/F12 unmapped in the keymap" -e 'F11/F12 unmapped' firmware/rp2040/src/am_keymap.c
c "1 the chord precedent: RESET detected MCU-side, a distinct type" -e 'emit(s, AM_PKT_RESET' -e 'detected KEYBOARD-SIDE' firmware/rp2040/src/am_kbd_state.c
c "1 the packet types and the validity bound" -e 'AM_PKT_DEV_STATUS = 0x09' -e 'f\[2\] <= AM_PKT_DEV_STATUS' include/aminds/am_packet.h
c "1 ADR-0034 D4, never a HID usage" -e 'never a HID usage' docs/adr/0034-keyboard-serial-input-and-external-input-offload.md
c "1 ADR-0034 A1.6(5) the version not spent" -e 'NOT SPENT' docs/adr/0034-keyboard-serial-input-and-external-input-offload.md
c "1 ADR-0034 D8 scope" -e 'D8 — Scope' docs/adr/0034-keyboard-serial-input-and-external-input-offload.md
c "1 contract doc: the type row, the gap rule, what is not carried" -e 'R0471 adds' -e 'SEQ. gap' -e 'deliberately does NOT carry' docs/adr/packet_contract_rp2040_pi.md
c "1 Pi bridge: SEQ gap releases all, an invalid frame resyncs" -e 'seq != (uint8_t)(b->last_seq + 1u)' -e 'b->bad_frame++' -e 'release_all(b);' src/hal/am_input_bridge.c
c "1 status line prints the two counters" -e 'kbd_bad_frame=' -e 'kbd_seq_gaps=' src/hal/rpi4/main.c
c "2 the sinks push to the port; the observer after the model" -e 'THE GUEST GETS THE EVENT FIRST AND ALWAYS' -e 'am_input_port_push_key(&g_port, ev)' -e 'g_port.observer = observe_key' src/hal/rpi4/kbd_input.c
c "2 ADR-0068 D3 step 2 (not D2): the observer after the model" -e 'is called after the model, so the guest still gets' -e '### D3 — The board' -e '### D2 — The line call' docs/adr/0068-hal-models-at-the-barrier.md
c "2 the port's down / refused_make rules" -e 'bit_set(port->down, code)' -e 'its BREAK will be dropped' -e 'the recovery releases it' src/hal/am_input_port.c
c "2 the decode runs inside the wait hooks" -e 'kbd_input_poll();       /\* R0474: and drain' src/hal/rpi4/main.c
c "2 Caps Lock: one edge a press, the lock is the RP2040's" -e 'the release is swallowed' firmware/rp2040/src/am_kbd_state.c
c "2 the record sink, called by the port inside its boundary" -e 'record_sink(void \*ctx' src/hal/rpi4/kbd_input.c
c "3 the frame hash is the first statement of fb_on_line" -e 'the FIRST statement - before the ready' src/hal/rpi4/am_fb_rpi4.c
c "3 one test per line, never per pixel (A2)" -e 'ONE test per' src/hal/rpi4/am_fb_rpi4.c
c "3 the presented rectangle helpers and the two store loops" -e 'first = am_fb_rpi4_pres_first(fb)' -e 'R0488 (ADR-0058 A2.D1): the woven body' -e 'D3: x2 (LACE clear)' src/hal/rpi4/am_fb_rpi4.c
c "3 the closing buffers' clean, then the publication" -e 'void am_fb_rpi4_fc_publish_closing' -e 'fc0_publish(&fb->fc, P, stamp)' src/hal/rpi4/am_fb_rpi4.c
c "3 ADR-0058 A2's placement sentence; D3 the rule in full" -e 'ONE test per line, at the top of' -e '### D3 — The geometry' docs/adr/0058-display-fidelity-mapping.md
c "3 ADR-0084 D1.1 and D4.3: core 0 keeps the draw; core 2 never writes a pixel" -e 'Core 0 keeps the drain, the draw' -e 'core 2 never writes a pixel' docs/adr/0084-flip-core.md
c "3 ADR-0081 D8.4: the frame hash as the first statement" -e 'first statement of `fb_on_line`' docs/adr/0081-denise-replay-on-core-1-board-instruments.md
c "3 the cut at the marker; the boundary publication" -e '^static void ks_cut' -e 'am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub);' src/hal/rpi4/main.c
c "3 F1 reading: rule L worst window" -e 'RULE L HOLDS' docs/research/t10_spooky_b/sitting_2026-11-15/reading.md
c "3 S1 peak on R0559" -e '96.7 %' releases/R0559_Lazy_Audio/tests/target/sitting_2026-11-15/reading.md
c "4 the existing glyphs and their provenance sentence" -e 'k_glyph_digit\[10\]\[8\]' -e 'no font was copied' src/hal/rpi4/flip_cal.c
c "4 FatFs code page and LFN" -e '^#define FF_CODE_PAGE' -e '^#define FF_USE_LFN' -e '^#define FF_LFN_UNICODE' third_party/fatfs/ffconf.h
c "5 the catalogue bound, no reason recorded" -e 'AM_DISK_SELECT_MAX     16u' -e 'AM_DISK_SELECT_NAME    64u' src/hal/rpi4/am_disk_select.h
c "5 refused, never truncated" -e 'REFUSED, NEVER TRUNCATED' src/hal/rpi4/am_disk_select.c
c "5 the catalogue add's result is discarded (a silent drop)" -e '(void)am_disk_select_add(sel, name)' src/hal/rpi4/main.c
c "5 the listing prints every entry, whatever the bound" -e 'ln_str("storage: entry ")' -e 'entry(ctx, g.fno.fname' src/hal/rpi4/am_storage_rpi4.c
c "5 one directory; FatFs f_* only in the storage file; only read and write-existing opens" -e '^#define AM_STORAGE_DIR' -e 'FA_READ);' -e 'FA_OPEN_EXISTING | FA_WRITE' src/hal/rpi4/am_storage_rpi4.c
c "5 ADR-0060 S3.4 and S3.7" -e '4. \*\*Confined to the HAL' -e '7. \*\*Caller obligations' docs/adr/0060-platform-input-sources-and-third-party-code.md
c "6 the swap: refusal in the interval, eject, persist, refusal, load, arm" -e 'if (am_disk_swap_busy(&g_swap))' -e 'am_disk_io_eject(&g_disk_io, m)' -e 'am_disk_io_retry_pending(&g_disk_io)' -e 'am_disk_io_load(&g_disk_io, name' -e 'am_disk_swap_begin(&g_swap, name)' src/hal/rpi4/main.c
c "6 the take at the field boundary; the hash image refuses" -e 'am_disk_select_take(kbd_input_disk_select(), &want)' -e 'disk change NOT taken - the hash image' src/hal/rpi4/main.c
c "6 ADR-0071 D3, D6, D11" -e '^\*\*D3 — ' -e '^\*\*D6 — ' -e '^\*\*D11 — ' docs/adr/0071-disk-swap-in-amiga-time.md
c "6 ADR-0070 D1" -e '### D1 — The first comparison' docs/adr/0070-board-hash-against-host-run.md
c "6 ADR-0059 A2.3 (6): the user-chosen stop point names the gesture" -e 'A THIRD STOP POINT EXISTS' docs/adr/0059-sd-storage-path.md
c "6 the load's stop on the F1 sitting" -e 'storage: loaded' docs/research/t10_spooky_b/sitting_2026-11-15/t10b_f1_spooky.log
echo "## 7 the ADR numbers in use from 0084 (the next free is the one after the last)"; ls docs/adr | LC_ALL=C /bin/grep -a -E "^008[4-9]" | sed "s/^/   /"
