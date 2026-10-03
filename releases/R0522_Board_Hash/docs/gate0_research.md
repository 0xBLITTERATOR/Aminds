# R0522 — Gate 0 research (2026-10-03)

Read-only research by a general-purpose subagent against `main` at `e7c1dd78`. Recorded verbatim.

---

# R0522 Gate 0: the board's barrier hash against a host replay

**Verdict:** R0522 is buildable on R0521's machinery, but it needs an ADR. The per-line stream cannot leave the board. A per-field fold on the console UART fits, and it is what Manifest §17.8 actually prescribes. The existing exporter grammar can replay key, pointing and reset events. Disk swaps are the hard part: R-0069-M2, the order of the disk change against /KBRST, and where the host gets each inserted medium's bytes.

Two scope notes:
- **Not in the milestone's acceptance.** Roadmap v2.1 §9B accepts the Skeleton on Workbench ε = 0 plus a repeated host run identical at every barrier (`Roadmap_v2.1.md:292`). The board comparison comes from ADR-0063 D5's board clause (`0063:154-155`) and Manifest §17.8 (`Manifest_v2.1.md:2060,2062`), not from that acceptance.
- **What §17.8 prescribes:** "against the scanline machine's own host run — the same build … through a per-field hash stream over the UART, at a stated cost". Input is "recorded at that same grain", meaning applied at the first step boundary at or after the named line's start. A per-field fold reconciles R0521's open note (`R0521_Exporter_Record.md:35-43`). The "stated cost" is an obligation R0522 has to meet.

## 1. The board loop and what attaching a line takes

**The step pattern already matches the host schedule.** The board steps with `am_machine_step` and a watch: callbacks on LINE, rebase afterwards (`guest.c:877-897`). `am_machine_line_advance` on the host schedule is just "step until the serial changes", returning before any deferred work (`am_machine.c:1268-1276`). So the board needs no advance call. It needs:
- **Attach before the reset.** `am_line_attach` must sit between `am_memory_load_rom` and `am_machine_reset` (`guest.c:785-788`), as the exporter does (`refexport.c:372-377`, ADR-0068 D6). Otherwise the reset-only record of the reset is lost. The attach sets the process-wide taps and `den_retain = 1` (`am_machine.c:972-985`); the board has one machine, so this is fine.
- **A barriers call after every callback.** With `den_retain` set, every closed record is pushed to the 4,096-entry FIFO (`am_bus.c:1253`, `am_machine.h:138`). Without a barriers call per boundary the push overflows after about 4,095 lines and the step fails (`am_bus.c:1168-1175`; the step failing is [inferred] from the R-DN1 comment). The call has to come after `ks_field`'s disk change and write-through (`main.c:2512-2530`). That means a call in `guest.c` after `on_field`/`on_boundary` and before `am_line_watch_rebase`, with the driver's terms set inside `main.c`.
- **`model_hash`.** Set it from `am_pointing_model_hash(ptr, am_kbd_model_hash(kbd, INIT))` after `am_input_port_boundary` returns. That is after /KBRST, because step 4 of `am_input_port.c:253-259` resets the model. This matches ADR-0069 D5's order.
- **`pub_digest`/`pub_count`.** The port discards the models' return values (`(void)am_kbd_post_event`, `am_input_port.c:156`; `:170`). ADR-0069 D5's record needs those values for every pop, recovery-synthesised events included (`:222-247`). So the port needs a fold sink, which changes ADR-0068 D3/D4's ratified unit.
- **Shared kind codes.** The exporter folds its private `RX_EV_*` codes (`refexport.h:28-30`, `refexport.c:271-293`). "Folded the same way" (ADR-0069 D5) therefore needs those codes in a shared header.
- **The disk change.** `ks_disk_swap` (`main.c:2378-2450`) would fold an eject entry, then an insert by `medium_id`. A refused swap re-inserts the old buffer (`:2413`); a failed load leaves the drive empty (`:2430`). All of this runs after /KBRST. In the exporter, disk events are script events that come before /KBRST (`refexport.c:407-436`). ADR-0069 D5 hands this difference to R0522.
- **Per-line cost.** The board pays no hash today. On the host, R0517's loop was +2.3 % and the complete hash +4.0 % over R0520 (R0521 Gate 4). At roughly 1 KB of FNV-1a per line × 15,625 lines/s, I estimate +5–7 %, which would take the board from ratio 93–95 to roughly 87–90 [inferred]. Determinism does not depend on speed, so the comparison stays valid. But it hurts R-DN6, so the hashed image should be a diagnostic variant, and its sitting is not a speed measurement.

## 2. Getting data off the board

- **One PL011.** TX on GPIO14 is the console, RX on GPIO15 is the RP2040 link, both at 115200 8N1 (`uart0.c:142-149`; `R0422 validation_report.md:49`). Capacity is 11,520 B/s each way.
- **TX ring.** 4 KiB. When full, a print drains synchronously and counts a stall, so nothing is lost; the cost is machine time (`uart0.c:103-116`). The ring drains about 28,000 times a second from `ks_drain` (`main.c:2213-2224`). It does **not** drain inside SD waits (`hal_wait_cb`, `main.c:343-347`), but no records are produced while the machine is stopped either.
- **Budget:**

| Stream | Rate | Share of link |
|---|---|---|
| Per-line barrier stream (24 B × 15,625 lines/s) | 375 KB/s | 32.6× the link; with groups, 1.375 MB/s |
| Per-field fold, text line (stamp, first serial, barrier count, 16 hex) | ≈ 40 B × 50.08 ≈ 2.0 KB/s | ≈ 17 % |
| Per-field fold, binary | ≈ 16 B/field ≈ 0.8 KB/s | ≈ 7 % |
| Eight group folds per field, hex | about +6.4 KB/s | does not fit beside input |
| Status line | ≈ 76 B/s | — |

- **SD card instead:** not viable for a per-line stream. R0466's write-back is about 1.66 MB/s (0.53 s for 880 KB), so 375 KB/s would stop the machine about 23 % of the time. For a per-field fold it is possible, but every write stops the polled machine: about 3.3 ms per block warm, 333 ms on the first write after idle (`R0482_Write_Through_Cost.md:52,59`). It would also need a new file write path under ADR-0060 and a card-removal gesture. The UART costs microseconds per copy and adds no gesture.
- **Fold partition:** fold consecutive barriers whose record stamp `frame` is equal. `on_barrier` receives `(frame, vpos, serial, hash)` (`am_machine.c:1240-1241`). Both sides can compute the same partition without `fields_closed`, because the stamp changes even when a reset rewinds it [inferred].

## 3. Recording the board's input

- **Record the pops, not the RP2040 packets.** Pops include the recovery's BREAKs, BTN 0, SW 0, DEV_STATUS and RESET. Refused pushes are never processed, so they are not recorded (`am_input_port.c:196-247`). Add one entry per disk change (eject, then insert `medium_id`, refused or empty).
- **/KBRST** follows from model state, so the host reproduces it. Record it only as a check.
- **Key:** (`fields_closed`, `timing.vpos`) at the boundary, or the serial (`am_line_watch_t.serial`, `am_machine.h:553-556`; reading it through the watch respects §14.2).
- **Volume:** packets are 5 B and a saturated link carries 2,304/s (ADR-0068 fact 7). A moving mouse produces about 375 events/s (R0474). As compact text that is about 3–4.5 KB/s, so typical total TX with the fold and status line is about 5–7 KB/s, 45–60 % of the link.
- **Worst case:** fits only if each event record is at most 5 B binary, because TX capacity equals RX capacity. Text does not fit a saturated burst; it stalls, nothing is lost, and it costs real time. A DETACH burst (up to 128 BREAKs) is a short spike.
- **Media:** write-through means the card file is not the pristine ADF (`main.c:2252-2330`). The host needs the bytes as they were at each insert. For the power-on disk that is a pre-sitting copy, checked against a `medium_id` the board would print at insert (`main.c:1813-1825` prints only `generation` today). For a swap back to a disk written during the sitting, the host would need its own per-name medium store. ADR-0069's Consequences make the 2–3 ms insert-time `medium_id` on the Pi an R0522 sitting measurement.

## 4. The host replay driver

- **The grammar fits key and pointing events.** Every pop kind maps to a script event (`refexport.c:192-222`). Exporter boundaries coincide one-to-one with the board's: one `line_advance` per serial change, events checked at the loop top (`:407`). The predicate `line <= timing.vpos` reproduces a boundary key exactly, because vpos is monotonic within a field. /KBRST is taken at a field-closing boundary, where vpos is already 0. Field-closing pops correspond to `F+1:0`, and the order tick → hook → events → /KBRST matches the port's (`:456`, `:479-485`; `am_input_port.c:185-259`).

Blockers in `refexport` as it stands:
- **Silent truncation.** `RX_MAX_EVENTS` is 4,096 and extra lines are ignored without notice (`refexport.c:330`). That is about 11 s of mouse movement.
- **Event field key.** `s->field` counts `on_frame`, not `fields_closed`; they differ in case (a) only.
- **Disk events.** They come before /KBRST; no event re-inserts the current medium (the board's refused-swap path); and two inserts trigger **R-0069-M2**: `medium2` is loaded before the eject (`:239-250`). The power-on disk via `--adf` plus one swap is safe; two swaps are not.
- **No port.** ADR-0068 D6 keeps `am_input_port` out of the exporter, so the port's own code is never exercised on the host.

The alternative is a new host driver that pushes the recorded pops through `am_input_port`, keyed by serial.

**Initial-state alignment holds.** Both sides run init → ROM → reset → insert → model init/bind before the first step (`guest.c:777-830`, `main.c:1813,1916-1935`; `refexport.c:372-381`). Both use field period 19967 µs (`refexport.c:17`, `main.c:1455`). The keyboard model init zeroes everything (`am_kbd_model.c:270-286`).

**The ROM is identifiable after all.** The board banner prints a 16-hex sha256 prefix of the ROM (`guest.c:797-803`). That partly answers the register's "ROM identity absent".

**Same results on board and host.** No floating point in the hashed state: Paula's digest covers integer fields (`am_paula.c:110,471-490`). Both machines are LP64 little-endian, so field-by-field FNV gives the same bytes [inferred].

## 5. The comparison and the sitting

- **What is compared:** the board's per-field folds against folds computed on the host from the replay's barriers, either live or from AMBAR2.
- **First divergence:** the field.
- **Inside the field:** only if more is sent. Options are eight per-field group folds (too costly at full rate), a board RAM ring of per-barrier 88-B records dumped by a gesture, or a second sitting.
- **Bisection inside the field** is host-side only once the field is known. The k-line fold (ADR-0069 D7) already coarsens attribution.
- **One sitting.** Gestures: copy the card's ADF to the host first, unless the board's `medium_id` shows it unchanged afterwards; boot the hash image; play one title with keyboard and mouse/joystick; one Ctrl-Amiga-Amiga; one swap at most, if in scope; hand over the capture. The same capture gives the stated cost (ratio, TX stalls) and the insert-time measurement.

## 6. Register rows that interact with R0522

- **R-DN6** (fired): the hash raises board cost. Keep the hash image separate from the `r0472-ref` attribution image.
- **R-0069-M2:** fires with two board swaps replayed by the exporter. Fix it in its own release first (§28.3) if swaps are in scope.
- **C-0069-FLD:** the board's field hook and the exporter's tick agree in case (a), but event keys built on `s->field` do not. Key on `fields_closed` or the serial.
- **R-0069-STAMP:** affects Oracle rows only, not barriers [inferred].
- **A-0068-AUDIT:** emitting from `on_barrier` and keying at the boundary adds no new out-of-boundary read.

## 7. The ADR, and the questions only it can settle

Yes, an ADR is needed. It changes a ratified HAL unit (ADR-0068 D3/D4), adds a board-side attach and a transport convention, and adds a replay path. In order of how much they shape the design:

1. **Scope of the first comparison:** keys, pointing and /KBRST only, with swaps detected and refused for the sitting? Or swaps included, which needs a per-name medium store on the host, R-0069-M2 fixed first, and an answer to question 6?
2. **Replay vehicle:** extend `refexport`? That means lifting or streaming the 4,096-event cap and keying on `fields_closed`. Or build a new tool that replays pops through `am_input_port` keyed by serial, which also tests the port?
3. **What the board emits and in what form:** the fold definition, whether group folds are added for localisation, the record key, text or ≤5 B binary, the tag that separates it from status lines, and the declared stall behaviour.
4. **Hash in the bench image or a diagnostic variant?** The cost is about +6 % on a board where R-DN6 has already fired.
5. **The board-side publication fold:** a sink in `am_input_port` that captures return values, plus a shared kind-code header (amends ADR-0068 D3/D4 and ADR-0069 D5).
6. **Disk change against /KBRST at the same boundary:** the exporter gains a post-reset slot, or the coincidence is declared and detected.
7. **Medium and ROM provenance:** a pre-sitting copy checked against a board-printed `medium_id`, and the ROM checked against the banner's sha256 prefix.
8. **Localising a divergence:** group folds, a RAM ring with a dump, or a second sitting.

No files were written or changed in the repository.
