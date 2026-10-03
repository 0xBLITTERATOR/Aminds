# ADR-0067 revision 8 — blind Gate 2, attempt 7

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, frontmatter
default; effort not read; no fallback observed), blind, 2026-10-03, against
revision 8, its release document and spec, attempts 1–6 and their
dispositions, register rows R-DN1, R-DN4, R-DN7, R-DN8, R-PA1, R-PA3, R-PA4,
E-0063-D1.2, the Manifest, the Roadmap, ADR-0029/0041/0045/0046/0054/0056/
0063/0064/0066, R0518's spec and frozen test, R0517's release document and
the code. Every finding is recorded with its evidence and fix, followed by
the dispositions.

---

**Verdict: FAIL.** One BLOCKING finding under §6.4: revision 8 attributes its central rule to ratified ADR-0066, which does not state it. Nothing in the design is wrong: every sample bit-identical; on the host every sample delivered by the end of the step that executed its tap, for every driver; the hash schedule-independent; R0518's frozen signatures unchanged; ADR-0056 really untouched. Four conditions and eight notes. Nothing sends the release back to Gate 0.

**What is genuinely new:** a second consumer of the per-line record with no machine-visible output; the first consumer in the model path that reads entries of a still-open record (host: every step end and attach/detach/reset; cores: at a barrier, subject to Decision (3)); the sink call moved to ring delivery; the filter state's owner changed; a persistent machine-level reset-only list correcting R-DN7. A new ADR is required (§7.5, §6.3, §14.4).

**§7.3:** Historical Fidelity met (exporter partition and the board's per-field queue match the Reference); Architectural Correctness met apart from findings 1–4; Performance one cursor compare per step; Maintainability shared record machinery; Reproducibility schedule-independent digest.

**Dispositions of attempts 1–6:** attempts 1–5 applied; attempt 6 #1 applied as option (A) but mis-attributed (finding 1); #2 dissolved; #3, #5–#11 applied; #4 recorded "as worded" though the text still says "skips (i) and (ii)" — dissolved by redefining (ii), not applied as worded (note 10).

**Answers.** (1) Yes on every path: inputs `am_chipset.h:1825`, `:1867`; clamp and side map `am_chipset.c:7717–7750`; filter `:7662–7710`; state `am_chipset.h:2881–2882`, zeroed only by `am_chipset_reset` (`am_chipset.c:683–697`), called only at `am_machine.c:179`, `:521`, each preceded by its reset append (`:173`, `:520`); the tap at `am_bus.c:240` after `:107`, `:154–160`, `:189–193`; close/open at `:98–105`, so an hpos-0 TAP falls in record N+1; callback order relative to `on_line`/`on_frame` preserved. Exporter `refexport.c:145`, `:313–336`, `am_machine.c:901–908`. Board `guest.c:515–522`, `:828–853`; field sample `main.c:1249–1252`; /KBRST `main.c:2390–2423`; every consumer of the board's queue (drain `main.c:303`, `:1324`; the controller) runs between steps; `fb_on_line` (`am_fb_rpi4.c:595–735`) calls no mailbox wait; ADR-0056 A3.5's premise (`0056:1808–1812`) holds. Release tools `run_audiotap.c:117`, `valk_host_check.c:26`. k-line, machine reset (nested reads `cck` 20), RESET instruction, attach/detach (`:259`), no sink — exact. Deferred: `am_bus_den_defer` copies Paula's list (`am_bus.c:1183–1194`); guard `:1135–1146` sufficient. (2) 9 against 16; flag `am_chipset.h:2755`, new check after the TAP (Denise's at `am_bus.c:110` precedes it); ring 8 by alternation, 4 × (Q+1) on cores; persistent list corrects `am_machine.c:886`, `:942`; 128 chosen (R-PA3). (3) Order and bytes fully specified (as `am_denise.c:2004–2016`), schedule-independent. (4) Every quoted clause matches (ADR-0046 `:84–99`, `:86–87`, `:96`, `:111–117`, `:223–224`, `:233`; ADR-0045 `:99–103`, D4, `:268–270`, `:331–341`; ADR-0063 `:36`, `:51–52`, `:58–59`, `:83`, `:99`, `:100`, `:124`, `:181`, `:203`; ADR-0064 `:44–47`; ADR-0066 `:53`, `:100–101`, `:127`); gaps notes 7, 9; R0518 signatures unchanged (`test_denise_process.c:144`, `:256`; `CMakeLists.txt:2147–2148`); ADR-0056 untouched. (5) Citations carry except finding 1 (Manifest §17.3 `:1966–1982`, §17.6 `:2032`, §13.5 `:1544`, §28.3 `:2744`, §36.2 `:3737ff`; Roadmap 290; R0517 doc 78–79; R0518 spec §1, §2, §6 T5, §8; ADR-0064 D3 `:55–57`; ADR-0054 D5 `:617–618`); register rows accurate with owners and triggers; §28.3 by Decision (2); §36.2 by R-PA2; §17.6 within the disclosure; §17.3 finding 1; §15.6 correct apart from finding 4.

## Findings

**1. BLOCKING (§6.4): D3's rule is attributed to ADR-0066, which does not state it.** ADR:109–115 "Paula's output may process any entry already appended, at any point where the bus process is stopped. This is the rule ratified ADR-0066 applies to Denise's replay at the line's close"; Decision (3) repeats it (ADR:447–448). ADR-0066 processes only **closed** records ("The replay of line N runs after record N has closed", `0066:75`), on cores **while the bus process runs** ("whenever Denise's process reaches record N", `0066:78–80`), and keeps any read of an open record test-only ("a test-only continuation … never a trigger in the model", `0066:142`); the quoted equivalence (`0066:162–167`) rests on "Record N cannot change after its close". Neither the scope (open records) nor the condition (bus stopped) is ADR-0066's. The mis-statement also makes the design look inconsistent: literally, the rule admits the cores barrier read (the bus is stopped there), so Decision (3) looks redundant though the ADR says without it samples "would reach the exporter one step late" (ADR:449–451); and it does not cover the ADR's own cores clause "Paula may process any closed record at any time" (ADR:180). The coherent reading: the host needs no new reading of §17.3, its per-step schedule giving the same samples, order and hashes as a cores schedule reading closed records only (ADR-0066 D2), delivery timing being presentation; only the cores barrier read of the open prefix needs Decision (3). **Fix:** three clauses — (a) ADR-0066's, cited as such: a closed record may be processed at any time, on any schedule (`0066:75–80`, `:162–167`); (b) this ADR's own extension, argued in its own voice: on a single-threaded schedule Paula may process entries already appended to the open record wherever the bus process is stopped — each entry immutable (fact 5), nothing published back (fact 2, §17.3), delivery presentation — so samples, order and hashes equal a cores schedule using (a) alone, which is why the host needs no reading of §17.3; (c) on cores the open record only at a barrier, only under Decision (3). Reword Decision (3)'s host sentence; annotate ADR-0063 D1 (4)'s amendment that Paula reads entries of the open record, as ADR-0066's D1 (3) amendment declared its early read; record that Independent Components' audit "reads nothing but its record" (Roadmap:296) must apply (b), not §17.3 (a) literally.

**2. CONDITION:** Decisions (1) and (3) cannot be ratified separately: D3's cores clause, ratified under (1), "rests on" (3) (ADR:183–184), which "can also wait" (ADR:452). Fix: make the cores open-prefix clause conditional on (3), state the fallback (the open prefix read at barrier N+1, consumers re-partitioning by stamp, R-PA1, ADR-0069), and if (3) is deferred add a register row (owner *Components on Cores*, trigger its Gate 0).

**3. CONDITION:** on cores an attach/detach/reset is accepted only "at a step boundary at which Paula has no unprocessed entry" (ADR:190–193); the reset appends a RESET entry and D3 never says (iv) runs on cores, so the exporter's reset (`refexport.c:267`) then attach (`:273`) would be refused. Fix: on cores an accepted attach, detach or reset performs (iii)/(iv) synchronously, a wait at a barrier's boundary or before the first step, never inside a line; add to R-PA4.

**4. CONDITION (§16.2, §14.2):** the TAP's read of its eight inputs has no named interface; today the bus reads audio state only through `am_chipset_audio_output` (`am_bus.c:243`), its only direct chipset reads `den_rec` and `den_record_overflow`; D1 retires the accessor. Fix: name a const chipset function in `am_chipset.c` returning the raw inputs (or append from inside the chipset), checked in D5 as called only from the TAP append, and in spec §2.

**5. CONDITION:** release document lines 49–52 still say "processes the open record's prefix at every barrier". Fix: "…at the end of every step on the host (on cores, at the barrier)".

**6. NOTE:** the deferred schedule processes the open prefix at (iii)/(iv) at any step boundary (ADR:176–177), where cores would refuse (R-PA4): it emulates production timing, not the refusal; say so or make it refuse.

**7. NOTE:** ADR-0066 D3's second-to-last sentence also places the audio partition on the wrap ("its audio partition … stay on it", `0066:100`); amend "D3's last two sentences".

**8. NOTE (§7.5):** add "Paula's output calls the sink itself" to the Alternatives (the Roadmap says "(mix, filter, sink)", line 290; ratified ADR-0063 D1 (2) said the call "moves to Paula's output process"); reasons: ADR-0046 D2 gives the bus the call site; ADR-0066 D3's precedent; on cores the HAL sink would be called from another core.

**9. NOTE:** the disk-block offsets lie inside `am_chipset_t` (`main.c:224–240`, ≤ 306) and `aud_flt_*` is the struct's last member (`am_chipset.h:2881–2883`); say "confirmed unchanged"; only `sizeof(am_machine_t)` changes.

**10. NOTE:** record attempt 6's disposition 4 as actually applied (dissolved by redefining (ii)).

**11. NOTE:** R-PA1's "drives `am_bus_elapse`" also covers `am_bus_cpu_cycle`/`am_bus_settle`; spec §2's "before the first barrier" on the deferred schedule should be "unconditionally" (a boundary can close only a reset-only record, k = 0; attempt 2's note 9).

**12. NOTE (§36.2):** the extension note on R0518's spec follows the ratified precedent (R0517's spec header note, `e9217bda`); keep the formula "The text below is R0518's as frozen".

Boundaries: §14.2/§14.3 kept; §14.4 declared; §15.6 correct, input read open (finding 4); §16.2 input interface open (finding 4); §16.3 kept; §4.4 holds. Re-attempt: reword D3's rule and Decision (3); conditions 2–5; notes 6–12; spec edits for finding 4 and note 11. Gate 3 stays escalated (`gate-new-mechanism-implementation`, Opus).

---

## Dispositions (applied in revision 9)

| # | disposition |
|---|---|
| 1 | Accepted as worded: D3's rule in three clauses — (a) ADR-0066's, cited; (b) this ADR's own extension for single-threaded schedules, argued in its own voice; (c) cores, under Decision (3); Decision (3)'s host sentence reworded; ADR-0063 D1 (4)'s amendment declares the open-record read; the Independent Components audit note recorded |
| 2 | Accepted: the cores open-prefix clause is conditional on Decision (3), with the fallback stated; register row **D-0067-3** (owner *Components on Cores*, trigger its Gate 0) if deferred |
| 3 | Accepted: on cores an accepted attach, detach or reset performs (iii)/(iv) synchronously; R-PA4 extended |
| 4 | Accepted: `am_chipset_audio_inputs(const am_chipset_t *, int8_t out[4], uint16_t vol[4])` in `am_chipset.c`, called only from the TAP append (D5, spec §2) |
| 5 | Accepted |
| 6 | Accepted: stated (production timing emulated, not the refusal) |
| 7–12 | Accepted as worded; attempt 6's disposition 4 re-recorded in review 6's table |
