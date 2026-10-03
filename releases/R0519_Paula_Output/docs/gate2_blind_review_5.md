# ADR-0067 revision 5 — blind Gate 2, attempt 5

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, frontmatter
default; effort not read; no fallback observed), blind, 2026-10-03, against
revision 5, its release document and spec, attempts 1–4 and their
dispositions, register rows R-DN1, R-DN4, R-DN7, R-DN8, R-PA1, R-PA3, the
Manifest, the Roadmap, ADR-0029/0041/0045/0046/0054/0056/0063/0066, R0518's
spec and its frozen test, and the code. Every finding is recorded below with
its evidence and fix, followed by the dispositions.

---

**Verdict: FAIL.** One citation does not carry its claim (BLOCKING under §6.4 and the 2026-09-06 ruling), a one-line fix. The design holds: every sample bit-identical and delivered within the same step boundary on every path asked about, on the host and deferred schedules. Fix finding 1 and apply conditions 2–6, and the review expects PASS WITH CONDITIONS. Nothing sends the release back to Gate 0; two Gate 1 spec edits are needed (findings 5, 14).

**What is genuinely new:** a second consumer of the per-line record that the machine never reads back; the open record's prefix processed at the barrier (the first line-granular consumer of entries of a line that has not ended); the sink call moved to ring delivery; the filter state's owner changed. A new ADR is required (§7.5, §6.3, §14.4).

**Dispositions of attempts 1–4:** applied; attempt 4 disposition 1 was applied with different wording than "as worded" (the claim is carried; note 16).

**Answers.** (1) Yes on every path, host and deferred: inputs (`am_chipset.h:1867`, `:1825`; clamp `am_chipset.c:7740–7745`; filter `:7662–7710`; state `am_chipset.h:2881–2882` zeroed only by `am_chipset_reset`, `am_chipset.c:683–697`, called by the machine only at `am_machine.c:179`, `:521`, each preceded by the reset append `:173`, `:520`); TAP at `am_bus.c:240` after the tick (`:107`), drive (`:154–160`), row delivery (`:192`); at an hpos-0 cadence clock the TAP falls in record N+1 (`:104–105`); wrap step (`refexport.c:145`, `:313–336`; `am_machine.c:908`); k-line step; machine reset (clocks 1–20 hold no tap, `am_machine.c:219–232`); RESET instruction (entry after that clock's TAP); attach/detach (`am_bus.c:259`); no sink (A1.D1); deferred. Exception: the board's `am_machine_step` driver receives samples up to one line late (finding 2). (2) Record bound 9 against 16; check sites new code; `den_record_overflow` (`am_chipset.h:2755`; set `am_chipset.c:37,46`, `am_bus.c:1142,1213`) has no reset line; ring split correct; depth 8 proven for host and deferred by alternation, on cores only by depth (finding 3); the persistent list corrects `am_machine.c:886`, `:942`. (3) Order and digest bytes deterministic; gaps: who writes the digest, byte order, the ring index outside the hash (note 11). (4) Every quoted clause matches its source; missing: ADR-0063 D2 (c)'s parenthetical (finding 6), ADR-0056 A3.5's premise (finding 2), ADR-0063 D5's read-assertion obligation for Paula (note 7). (5) One blocking citation; R-PA1's trigger misses the board (finding 2); R-DN7's owner depends on Decision (2) (note 15); §17.3/§13.5 met by the cores restriction, with the pre-run gap (finding 4) and the cores production model unclear (finding 3); §17.6 consistent; §28.3 handled by Decision (2); §36.2: R0518's frozen test broken by the spec's new signature (finding 5); ownership correct.

## Findings

**1. BLOCKING (§6.4):** ADR-0067:4 cites ADR-0056 among the channel state machines' ADRs; ADR-0056 is *"Audio DMA delivery: the PWM FIFO fed by a DREQ-paced DMA-Lite channel"* — the Raspberry Pi 4's Platform Output delivery (`0056:1`, `:27–40`, `:133–588`), nothing on `aud_tick`, the arcs or `AUDxDAT`. Inherited from ratified ADR-0063 D1 (2), "the audio DMA request engine (ADR-0029, its delivery ADR-0056)" (`0063:51–52`), itself a misattribution. Fix: drop ADR-0056; correct ADR-0063 D1 (2)'s citation in §Amends (declared as a citation correction) or register an erratum row with owner and trigger.

**2. CONDITION (§6.3, §11.1, §7.3 HF):** D3 calls the board's line delay immaterial because its path "has no field partition" (ADR:150–153). The board's elastic controller samples the queue once per field (`main.c:1252`; `am_audio_rpi4.c:768–777`) in `ks_field`, after the wrap step (`guest.c:850–853`); ADR-0056 A3.5's bound (39 pairs, 46 on Kickstart) rests on "the deadline is computed from `m->timing.cck` itself, the same count the tap has produced to, so a long step moves production and the deadline together and cancels in q_dl" (`0056:1808–1812`). Under revision 5 the wrap step's tail taps (up to 4 pairs) are still undelivered at that sample, so the ratified bound can be exceeded on a correct run. R-PA1's trigger never fires for the board. Alternative not considered (§7.5): on the host schedule, process the open prefix and deliver at the end of every `am_machine_step` — one cursor compare per step, the bus stopped — giving every step-driven driver (the board, `valk_host_check.c`, `run_audiotap.c`) the Reference's partition at every step boundary; (ii) and host (iii) become special cases; the deferred schedule keeps the barrier rule. Fix: adopt it (recommended: Historical Fidelity first, Performance measured at Gate 4), or keep D3, amend ADR-0056 A3.1/A3.5 with re-derived bounds (43/50 pairs) and give R-PA1 a board trigger; record the alternative either way.

**3. CONDITION (§17.3, §13.5):** with (i) host-only, only (ii)–(iv) remain on cores, all at the barrier, yet D5 says the barrier waits for Paula "to finish" (ADR:187–188) and the cores depth 4 × (queue + 1) (ADR:142–143) presumes asynchronous production; barrier-only processing would give Paula no parallelism. Fix: on cores Paula may process any closed record at any time, the four points being where processing is forced; Paula reads the open record only at a barrier's step boundary, the bus process stopped (reading it during the line would read unpublished state, §13.5:1544); on cores overflow is unreachable by depth, as ADR-0066 D3's theorem, not by alternation.

**4. CONDITION (§17.3):** "accepted only at a barrier's step boundary" (ADR:123–127) excludes the point before the first line, where the exporter resets (`refexport.c:267`) and attaches the sink (`:273`). Fix: "at a step boundary at which Paula has no unprocessed entry — a barrier's, or before the first step after `am_machine_init`"; say what happens otherwise (refused with a status); pass it to Components on Cores in the register.

**5. CONDITION (§36.2, R-DN2):** the spec's four-argument `am_bus_den_defer` breaks R0518's frozen `tests/host/test_denise_process.c` (`:144` calls the three-argument form, `:256` calls `am_bus_den_wait`; linked to `aminds_machine`, `CMakeLists.txt:2147–2148`); the Reference has no deferred schedule, so R-DN2's retargeting is impossible; R-PA2 does not list it; its 35 checks are ADR-0066's evidence. Fix: keep the three-argument signature (Paula's pool moving with the same call, or a separate test-only entry), or list the file as replaced by R0519 tests carrying all its assertions.

**6. CONDITION (§6.3):** ADR-0063 D2 (c) (`0063:99`), "`am_chipset_reset` zeroes the filter state, on machine reset and on the `RESET` instruction", becomes false; not in §Amends. Fix: amend it ("the bus process appends a RESET entry where the machine calls `am_chipset_reset`; Paula's processing of it zeroes the filter").

**7. NOTE (ADR-0063 D5):** "a debug build asserts no other read" (`0063:132–133`) met structurally for Denise only; state that `am_paula_process` takes only `am_paula_t` and a const record, or defer to Independent Components' audit (Roadmap:296).

**8. NOTE (§17.3 (a)):** argue the admissibility of reading the open prefix: entries appended before barrier N's step boundary are published at that barrier, append-only and immutable once appended, and Paula's processing changes only Paula's state.

**9. NOTE:** "(iv) therefore runs between steps" (ADR:120) is true only for the board; spec T5 resets from `on_frame`, nesting (iv) inside the hpos-0 hook — still correct (samples precede rows, the ring is empty, the clock's tap test reads cck 20); state the nested case.

**10. NOTE:** on a full ring Paula stops before the entry, cursor not advanced, filter untouched; `am_bus_audio_attach`/`_detach` also produce, so they return `AM_ERROR_CAPACITY` too.

**11. NOTE (D4):** state that `am_paula_t` entire and `am_bus_t.paula_ring_r` stay outside the hash (ADR-0063 D2 (e) hashes `am_bus_t` by value, and the read index depends on a schedule-dependent depth); the bus writes the digest at close; byte order native little-endian, as `den_fnv` in `am_den_record_close` (`am_denise.c:2004–2016`).

**12. NOTE:** D2 (b) "wherever `am_chipset_reset` runs" (ADR:65) contradicts A1.D4's amendment text (ADR:241–244); use "at the machine's two calls of `am_chipset_reset`".

**13. NOTE:** D3 (ii) "produced before the step returns" (ADR:107–109) → "before `am_machine_line` returns".

**14. NOTE (spec §4):** missing tests: a 129th reset-only digest (R-PA3); a no-sink run whose later samples equal the Reference's (A1.D1); the ring-overflow guard through a test-only path.

**15. NOTE (register):** R-DN7's owner holds only if Decision (2) is approved — add "or the separate release"; R-DN4's row omits ADR-0066 R-DN4's R0520 sentence, now superseded by the serial loop and R-DN8; R-PA1 see finding 2; R-DN1, R-DN8, R-PA3 accurate.

**16. NOTE:** attempt 4's disposition 1 says "as worded" but the applied wording differs; record the actual text.

Gate 3 follows the Gate Model Policy's escalation (`gate-new-mechanism-implementation`, Opus).

---

## Dispositions (applied in revision 6)

| # | disposition |
|---|---|
| 1 | Accepted: ADR-0056 dropped; ADR-0063 D1 (2)'s citation of ADR-0056 corrected in §Amends as a declared citation correction (its delivery ADR is ADR-0046, ADR-0056 being the Pi 4's PWM delivery) |
| 2 | **Accepted, the alternative adopted**: on the host schedule Paula processes the open record's entries and the bus delivers at the end of every `am_machine_step`; every step-driven driver gets the Reference's delivery at every step boundary, the board's elastic controller included, so ADR-0056 A3.5's derivation is untouched; (ii) and host (iii)–(iv) become cases of it; the deferred schedule keeps the barrier rule |
| 3 | Accepted: the cores production model stated (closed records any time; the open record only at a barrier's step boundary; overflow unreachable by depth) |
| 4 | Accepted: "at a step boundary at which Paula has no unprocessed entry — a barrier's, or before the first step after `am_machine_init`"; otherwise refused with `AM_ERROR_INVALID_ARGUMENT`; passed to Components on Cores in the register |
| 5 | **Accepted, by keeping every R0518 signature**: Paula's entries are a second entry list inside the same line record (`am_den_record_t`), which ADR-0063 D2 (c) already places in the line record; `am_bus_den_defer(bus, pool, n)` and `am_bus_den_wait` keep their signatures, and R0518's frozen test compiles and runs unchanged |
| 6 | Accepted: ADR-0063 D2 (c) in §Amends |
| 7–16 | Accepted as worded (note 16: attempt 4 disposition 1's applied text is recorded in review 4's table as amended here) |
