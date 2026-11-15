# ADR-0041 Amendment A1 (R0559) - the audio countdown deferred: a debt of pure-countdown colour clocks, paid at a closed set of observation points

**DRAFT revision 1, 2026-11-15. NOT RATIFIED. Nothing here binds until Francesco ratifies it after a blind Gate 2.** Written at Gate 0 of R0559 (Sonnet 5.5). No `src/`, `reference/` or test change accompanies this draft; every file named below is a Gate 3 file.

- **Amends:** ADR-0041 (the audio quiescence gate), in place and dated at Gate 3, in the way ADR-0041 amended ADR-0029: its sentence that the countdown fast path is *"not deferred"* is **withdrawn**, and the one thing this amendment defers is named.
  - The sentence being withdrawn is not in ADR-0041 itself: it is R0481's, in the code comment at `aud_tick` (`src/machine/am_chipset.c:5779-5802`: *"nothing is deferred, batched or made lazy, which is why no ADR moves"*) and in `releases/R0481_Audio_Event_Scheduling/R0481_Audio_Countdown_Fast_Path.md`, which said that *"event scheduling with a lazily materialised counter would have changed the model's observable state between events and needed an amendment with its own Gate 2"*. This amendment is that amendment.
- **Does not amend:** ADR-0029 (the arc table D2, the order D7, the delivery D5), ADR-0045 (the output stage), ADR-0046/0067 (the tap). No arc, no action, no encoding changes. The Frozen Reference is untouched (`reference/`, tag `frozen-reference-r0557`).
- **Binding decisions already taken by Francesco** (R0545's questions, 2026-11-07, *"R0552: Q1 confermo; ...; Q5 non vincola; Q6 sì."*; and R-BUS-LAZY's row): **Q1** the reading of Manifest section 4.4 stands, a release may change *how* the bus process computes provided every observation is exact, no erratum; **Q5** the refusal of 29 September does not bind; **Q6** the Oracle at epsilon = 0 on the acceptance titles, the whole-machine hash at every line (`--barrier-groups`) and the per-cycle bus trace are **all mandatory**. R0559 opened on his *"R0558 congela, R0559 apri"* after *"R0558: Q1 b, Q2 audio"*.
- **Gates (Gate Model Policy, `CONCURRENT_RELEASE_PROTOCOL.md`):** genuinely new mechanism in the bus process (state deferred between observations): **Gate 2 blind on `gate-architecture-review` (Opus), Gate 3 on `gate-new-mechanism-implementation` (Opus)**, decided once here.
- **Evidence:** `docs/research/r0559_lazy_audio/gate0_findings.md` (every F-LA number below is defined there).

## A1.1 - Why

The audio engine is the largest single participant in core 0's host time on *Spooky Town* (79-101 ms of 565-695 ms per 5 s window, about 15 %; R0558 gate0 section 2), and core 0 is the bound: on the board its own work is 100,088 cycles a line at t = 40 (103.8 % of B = 96,450) and about 97,400 in the credits, with no wait to remove (R0558 S1 map, `W_P` = 0 in every window). Francesco's goal, read by rule L as restated in R0558, is `lead_min_us >= -5000`, `ratio = 100`, `throttled = 0` and his ear, in every 5 s window.

After R0481 the engine does, on every colour clock and for every non-quiet channel in an output state, one decrement of `aud_percnt` (`aud_tick`, `am_chipset.c:5805-5815`) and nothing else, and does it through a loop over four channels. A channel's state changes once per period, at least 124 colour clocks. The decrement is a **pure function of elapsed colour clocks**; nothing reads it between two events.

R0545 prototyped deferring it (P2) and found it wrong at first; the per-line hash caught that about 800 fields before the audio showed it. This amendment is the ratifiable form of that design, with the proofs R0545 said were missing.

## A1.2 - Decisions

### D1 - What is deferred, and nothing else

**Only the period counter's decrement** of a channel that is **non-quiet, in state 010 or 011, with `aud_percnt` neither 1 nor 0**. This is exactly the case R0481 proved is *"the whole effect of `aud_arc`"* (`if (!perfin) { percnt--; return; }`), and the only effect a colour clock has on such a channel apart from `aud_service`, which D3 keeps live.

Not deferred, and evaluated at the Reference's own colour clock, exactly as today: every arc (`aud_arc`), every transition, every `aud_dr`/`dmasen` request, `aud_service` (the DMA slot, `dma_slot_taken`), every `AUDxIR` raise and the derived IPL of the same tick, every `aud_outsample` change, `aud_requiet`, every write (the CPU's, the Copper's, the DMA delivery's).

**AHRM basis** (node00F2, node0013, node0016, node0170; the sweep and dispositions are in findings section 3): the period counter is *"clocked at the clock constant rate"*; *"transitions such as 010->011->010 occur whenever the period counter counts down to one. The period counter is reloaded at these transitions."* The counter has no register through which software can read it: `AUDxPER`, `AUDxLEN`, `AUDxVOL`, `AUDxDAT`, `AUDxLC` are write-only (node0013-0017: `W`); DMACONR, INTREQR and ADKCONR do not carry it. **Nothing in the sources states that the counter's intermediate values are observable**, and nothing in this amendment relies on a statement they do not make: it relies on (a) the sources' description of the counter as a clocked down-counter whose terminal value (1) causes the transition, and (b) the model's own, already ratified, arc table (ADR-0029 D2), which this amendment does not touch. The sources' silence on intermediate values is recorded as such (findings section 3.4), not as "the sources say it is unobservable".

### D2 - State

`am_chipset_t` gains, next to `aud_quiet` (the R0432 placement argument: derived state inside the struct, so whole-machine comparisons see it):

| field | type | meaning | reset |
|---|---|---|---|
| `aud_lazy_debt` | `uint32_t` | colour clocks whose decrement has been skipped and not yet subtracted from the stored counters of the non-quiet channels | 0 |
| `aud_lazy_left` | `uint32_t` | how many more colour clocks may be skipped before the next evaluation (0 = evaluate every clock, today's behaviour) | 0 |

`aud_percnt` is **renamed `aud_percnt_stored`** (Gate 3), because its meaning changes: it is exact only when `aud_lazy_debt` is 0 (or for a quiet channel). Its exact value is `aud_percnt_stored[x] - aud_lazy_debt` for a non-quiet channel and `aud_percnt_stored[x]` for a quiet one. **The rename is the structural guard** (D6): any reader written later that names the old field fails to compile; any reader that names the new one is found by the structural check.

**Invariants** (asserted by the new suite after every colour clock of every scenario):
1. **`debt + left` is constant between two evaluations**: a skipped colour clock moves one from `left` to `debt`, a payment changes `debt` only, an evaluation sets `debt = 0` and recomputes `left`, and a write (O2, O3) pays and sets `left = 0`. `left` therefore reaches 0 exactly at the colour clock before the first arc that D3 does not defer, whether or not a payment was made on the way (a barrier hash, a write).
2. While `aud_lazy_left != 0` or `aud_lazy_debt != 0`: **every non-quiet channel is in state 010 or 011 and its exact counter is greater than 1**.
3. A quiet channel's stored counter equals its period register (R0432's third term) and is never decremented.

### D3 - The tick

```
aud_tick(chipset, timing, storage, changed):
    if aud_quiet == 0x0F:                                   return    /* ADR-0041 D3, unchanged */
    if aud_lazy_left != 0 and not in the audio slot window: /* hpos in $0D..$13 */
        aud_lazy_left--; aud_lazy_debt++;                   return    /* a pure-countdown colour clock */
    pay()                                                          /* D4: the debt, now */
    <the existing loop, unchanged: service, R0481's fast path, aud_arc, aud_requiet>
    left = (every non-quiet channel is in 010/011 with stored counter not in {0}) ? min(counter) - 1 : 0
```

- **The slot window** `$0D..$13` (`AM_CHIPSET_AUD_SLOT0` + 0..6) is evaluated live, always: `aud_service` runs at `hpos == $0D + 2x` and may take the DMA slot (`dma_slot_taken`, which the Blitter reads). Seven of every 227 colour clocks run the existing loop. (Narrowing it to the four exact slots, or to channels with `aud_dr` pending, is a Gate 3 option; it is not needed for the gain and widens the proof.)
- **The horizon.** After an evaluated colour clock every counter is exact (the debt is 0). A channel whose counter reads *p* performs `percnt--` on the next *p - 1* colour clocks and its **arc on the *p*-th**. `left = min(p) - 1` therefore skips only colour clocks on which no channel's arc fires and (outside the window) no service runs; the *p*-th colour clock is evaluated, with the counter exact, so the arc sees `perfin` at the same colour clock as today.
- **Counter 0** (a period register of 0: the counter wraps and runs 65,536 counts, F-17) and **counter 1** give `left = 0`: no skipping while such a channel is non-quiet. (Counter 1 gives min - 1 = 0 by the formula; counter 0 is excluded explicitly. The alternative, treating 0 as 65,536, is exact too and is not needed: no title programs period 0.)
- The `AM_ENGINE_PROFILE` classifier `am_ep_aud_class` reads `aud_quiet` only and is unchanged.

### D4 - Payment, and where it is made

`pay()`: for each channel with its `aud_quiet` bit clear, `aud_percnt_stored[x] -= aud_lazy_debt` (modulo 2^16, as the decrement is); then `aud_lazy_debt = 0`. **`aud_lazy_left` is not touched by `pay()`**: a payment changes the representation, not the horizon. (This is the form chosen over a (span, debt) pair, whose payment must also shrink the span: a payment taken at a barrier hash that forgot to would extend the horizon past the next arc. The prototype of this Gate 0 had that defect in its first form; the per-line hash is the instrument that would show it. Findings section 6.)

`pay()` is one static function, `aud_lazy_pay`, and one public wrapper, `am_chipset_aud_percnt` (D5, O7), that returns the exact value **without** mutating.

### D5 - The observation points: a CLOSED set

An *observation point* is any place that **reads the stored counter or changes the set of non-quiet channels or the horizon's premises** (D2 invariants 2-3). There are exactly these, and the structural check (D6) holds the set closed:

| id | site (base `main` 8259b2d8) | what it does |
|---|---|---|
| **O1** | `aud_tick`, the evaluated colour clock (`am_chipset.c:5763`; called once per colour clock at `:7994` from `am_chipset_tick`, which `am_bus.c:130` calls from `enter_one_cck`) | `pay()` before the loop; recompute `left` after it |
| **O2** | `am_chipset_custom_write`, the AUDx case (`:1793-1935`): the CPU's write (`am_memory.c:843` -> `am_chipset_custom_write_offset` `:2946`), the Copper's MOVE (`:4443`) and the audio DMA's and attach's own deliveries (`aud_deliver`, `:5211`; `aud_service` `:5371`, `aud_attach` `:5252`) all reach it | `pay()`, then `aud_lazy_left = 0`, then the existing `aud_quiet &= ~bit` |
| **O3** | `am_chipset_custom_write`, the DMACON tail (`:2471`) | `pay()`, then `aud_lazy_left = 0`, then `aud_quiet = 0` |
| **O4** | `line_barrier` (`am_machine.c:1232`), the audio fields of the whole-machine hash (`:1275-1277`) | `pay()` first; the hash then reads the stored fields, which are exact |
| **O5** | `am_chipset_state_equal` (`am_machine.c:1578`) | compares every field except the three lazy ones by `memcmp`, and the exact counters through the non-mutating accessor |
| **O6** | `am_chipset_reset` (`:372`, reached from `am_machine_reset` `am_machine.c:219` and the RESET instruction `:682`) and `am_chipset_init` (`:322`) | `aud_lazy_debt = 0`, `aud_lazy_left = 0` (the counters are overwritten with 0 and `aud_quiet = 0x0F`; nothing is owed) |
| **O7** | the accessor `am_chipset_aud_percnt(const am_chipset_t *, unsigned)` | the only way a test, a tool or the HAL reads the exact counter without paying; `tools/research/run_guest_hash.c` and the suites that read `aud_percnt` move to it |

**Not observation points, with the reason** (each one was searched, findings section 4; none reads the stored counter):
- **The 68000's and the Copper's reads of custom registers**: AUDxLC/LEN/PER/VOL/DAT are write-class (`am_chipset.c:2696-2720` class table); DMACONR, INTREQR, ADKCONR return `dmacon`, `intreq`, `adkcon`, which are not deferred.
- **INTREQ / interrupt line / `derive_ipl`**: `AUDxIR` is raised in an arc at an evaluated colour clock (D1, D3: the arc colour clock is always evaluated), so the INTREQ bit and the IPL of that tick are the Reference's; a write to INTREQ, INTENA or ADKCON changes inputs read **only at an arc** (`aud_ip`, `aud_napnav`), never by the decrement, and needs no payment.
- **DMA requests and the slot claim**: `aud_dr`, `aud_dmasen` change only in arcs; `aud_service` runs at the slot window, always evaluated (D3).
- **The output tap** (`am_chipset_audio_inputs` `:7653`, called once at `am_bus.c:294`, every 64th colour clock): reads `aud_outsample` and `aud_vol`, which change only in arcs and writes.
- **The barrier** other than the hash (D5 O4): the barrier publishes the line record; the audio fields enter the record only through the tap.
- **Denise, Paula, presentation**: consume the line record; read nothing of the audio state.
- **A savestate**: there is none in `src/machine` (grep, findings section 4). If one is added it must be a new observation point of this table: an amendment.

### D6 - The structural check: a new reader cannot bypass the payment

`tests/check_audio_lazy_structure.sh`, in the counted-set idiom of `check_drive_event_closure.sh` and `check_blitter_structure.sh` (comments stripped before every grep; a missing stripper fails loudly; blind spots named):

1. **`aud_percnt_stored` is named only inside an allowed list of functions** of `src/machine/am_chipset.c`, counted: `aud_lazy_pay`, `am_chipset_aud_percnt`, the arc cluster (`aud_arc`, `aud_service`, `aud_requiet`, `aud_dat_write_event`, `aud_tick`, `aud_tick`'s loop, `am_chipset_reset`/`am_chipset_init`) and `line_barrier` (hash, after the pay), `am_chipset_state_equal` (via the accessor only). Any other file naming it fails. The list is the table D5 in code form: adding a reader is a visible diff to the check, which is the point.
2. **`aud_lazy_pay(` is called exactly at O1, O2, O3 and O4** (four call sites in `src/`, counted) and defined once.
3. **`aud_lazy_debt` and `aud_lazy_left` are assigned only** in `aud_lazy_pay` (debt), `aud_tick` (both), the O2 and O3 sites (left), `am_chipset_reset`/`am_chipset_init`.
4. **Every function that reads `aud_percnt_stored` and is reachable from outside `aud_tick`** (`aud_dat_write_event` is: it is called from the AUDx write case) **is dominated by a `pay`**: checked structurally by pinning that its one caller is the AUDx case, whose first statement after the comment block is the O2 pay. (A dominance proof by grep is the weakest clause and is named as such; the behavioural proof for it is the differential harness, D8 T2, whose mutants M3 and M4 are exactly "the O2/O3 payment removed".)
5. **The three lazy fields appear in `check_hash_coverage.sh`'s exclusion table by name with a reason** (representation, not machine state: the values they stand for are hashed after the payment), and `aud_percnt_stored` appears **hashed** (`LH(cs->aud_percnt_stored)`, after the pay at O4).
6. **The only const cast the check allows is none**: `line_barrier` takes `am_machine_t *m` and pays through `&m->chipset`; `am_chipset_state_equal` is non-mutating (O5).
7. **`am_chipset_tick`'s call to `aud_tick` stays one call site, once per colour clock** (`:7994`), and `am_chipset_tick` has one caller (`am_bus.c:130`), because the debt counts *calls* (D7 dependency 1).
8. **`aud_deliver` reaches the chipset only through `am_chipset_custom_write`** (ADR-0029 D5's *one spelling, three writers*), and in the AUDx case and the DMACON clause **the pay precedes the first assignment to `aud_quiet`** (statement order, checked within the case). This is the clause that M3's equivalence (D8 T3) leaves to the structure.

Mutants for the check itself (D8 T4): add a reader of the stored field in a new function; add a second `aud_lazy_pay` call; remove the pay from O2; each must make the check fail.

### D7 - Dependencies stated, not assumed

1. **The debt counts calls to `aud_tick`**, one per colour clock, in order: a colour clock not delivered to the chipset is a colour clock the base model would also have lost (every other engine counts them the same way), but the debt, unlike the base, would not show it in `aud_percnt` until paid. Held by D6 clause 7 and by the bus's own structure (`enter_one_cck` is the only caller). No clock value is read: the design is independent of `timing->cck`, so a machine reset that rewinds the timing (`am_machine.c:212-219`) cannot leave a stale base clock. *(The prototype of R0545 keeps a base clock; this amendment does not, for that reason; findings section 5.)*
2. **Writes reach `am_chipset_custom_write`**, and only it: verified by grep for `aud_per`, `aud_vol`, `aud_len`, `aud_lc`, `aud_dat` and `dmacon` writers (ADR-0041 D2's own statement, re-verified; `aud_per` has exactly one non-reset writer, `:1873`, `dmacon` one, the SET/CLR tail).
3. **The ascending channel order** and **the quiescence mask** (ADR-0041 D1-D3) are untouched: the mask is still read per iteration inside the loop that runs on evaluated colour clocks, and a channel that wakes (a write, an attach delivery) is evaluated at once because O2/O3 clear `left`.
4. **The cores schedule** (ADR-0080/0081): the chipset is the bus process's, core 0 only. Denise's replay and Paula read the line record and the tap's inputs; neither reads `am_chipset_t`'s audio fields (findings section 4). No cross-core traffic is added.

### D8 - Tests first, then code (the order is binding)

Gate 3 writes these **before** `aud_tick` is touched, against the unmodified machine, and they must pass on it (they test behaviour, not representation):

- **T1 - the goldens.** `tests/machine/frozen/audio_state_*.golden` (15 scenarios, R0432) and `audio_output_sineramp.golden` are reproduced **byte for byte** after the change. The suite reads the counter through `am_chipset_aud_percnt` (O7); the goldens are not regenerated.
- **T2 - the audio differential harness**, which R0545 said the prototype lacked: random programs of `AUDxLC/LEN/PER/VOL/DAT`, DMACON, ADKCON, INTREQ and INTENA writes at random colour clocks, dense (one per 3 clocks) to sparse (one per 10,000), periods 0, 1, 2, 3, 124-65535, lengths 0, 1, 2, 3..., attach on and off in every combination, DMA on and off mid-output, AUDxDAT in direct mode, with the storage view present and `NULL`; **two builds of one source**, one against `aminds_machine`, one against `aminds_reference` (the `_ref` mechanism of R0549/R0551/R0556), each writing a per-colour-clock record: every audio field (counter through the accessor), `dma_slot_taken`, `intreq & $0780`, the IPL, `aud_outsample` and `aud_vol`; the records are **compared by `cmp`**. Gate 3 sizes it like R0545's CIA test (400 seeds x 400,000 colour clocks). Gate 0's scratch version (`docs/research/r0559_lazy_audio/evidence/tools/audio_diff.c`) already finds prototype E's trace equal to the Reference's over 400 seeds x 200,000 colour clocks (80 M clocks; findings section 6) and catches eight of the eleven mutants; its audio-DMA coverage is thin (92,224 slot claims) and the release's version must raise it (sustained four-channel play in every seed, a storage view always present except in dedicated seeds).
- **T3 - the mutants** (a runner like R0545's `mutate_*.sh`; the Gate 0 prototype's runner is `evidence/tools/mutants.sh` and `mutants_ad.sh`). Each of the eleven below must be caught by T1, T2, the Oracle's per-line hash or the structural check; **a mutant that nothing catches is either equivalent, and then the draft says why and holds it structurally, or a defect of the instrument.** Gate 0 ran them on the prototype (findings section 7): **M1** the slot window removed (a service missed); **M2** `left = min` (the arc one colour clock late); **M3** O3's payment removed; **M4** O2's payment removed; **M5** O2/O3 do not clear `left` (**the first-version bug of R0545**); **M6** `pay()` leaves `debt` (a double payment); **M7** `pay()` also decrements quiet channels; **M8** O4's hash without the payment; **M9** the reset leaves `debt` and `left`; **M10** counter 0 admitted to the horizon; **M11** the horizon from the largest counter. **Measured on the prototype:** M1, M2, M5, M6, M11 are caught by the titles' digests and the per-line hash and by the harness; **M7 and M8 by the per-line hash and not by the titles' digests (the harness also finds M7; only the hash can see M8)**; **M4 and M10 only by the harness**; **M3 and M9 by nothing, and they are equivalent in effect**: in the (debt, left) form the next evaluated colour clock pays every non-quiet channel and a quiet channel that a DMACON write has made non-quiet has its counter reloaded by its 000 arc in that same clock (M3); after a reset every channel is quiet and the next un-quiet event is a write that pays nobody and clears `left` (M9). **The draft keeps O3's payment and O6's clearing regardless**, because the equivalence rests on an arc's reload and not on the invariant (*a debt is owed by exactly the channels that were non-quiet when it accrued; pay before that set changes*), and holds them with D6 clauses 2-3 and the check's own mutants (T4). The release's runner adds, for the form it ships, **M12**: the attach delivery's route changed so that it bypasses `am_chipset_custom_write` (the O2 site) - which the structural check's clause on `aud_deliver` must catch.
- **T4 - the structural check's mutants** (D6).
- **T5 - the proofs on the machine**, all on the host, serial **and** the cores schedule (`refexport_cores`, `--cores-delay-seed 1`), on *State of the Art*, *Capricorn One*, *Workbench 1.3* and *Spooky Town*: manifest, rows, raw audio and the barrier stream with groups **byte-identical** to the unchanged machine's; `oracle frames` and `oracle audio` against the Frozen Reference **VERDICT PASS, 0 differing**; the per-cycle bus trace digest identical; the end-state digest identical. Numbers to reproduce: findings section 6.
- **T6** `tests/verify_repository.sh` green, with `check_hash_coverage.sh`'s table updated and the HAL's `sizeof(am_machine_t)` assertions (`src/hal/rpi4/main.c:242-245`, `mmu.h`) re-stated at the **measured** figure (ADR-0041 D5's rule: measured, never predicted).

### D9 - What changes and what is byte-identical

**Byte-identical (the claim T5 tests):** every register value a guest can read at every colour clock; the INTREQ bits and the IPL at every colour clock; every bus cycle the 68000 and the Blitter are granted (the bus trace); the audio output stream; the line records; Denise's rows; the whole-machine hash at every barrier (O4 pays first); the Frozen Reference. **The PC output of every title is therefore expected to be identical**, and the release says so before it measures.

**What changes:** the bytes of every image (bus code, two fields, a struct that grows by 8 bytes and may move `sizeof(am_machine_t)`): R0541's `baseline_hashes.txt` and the identity guards (`offbuild_identity.sh`, `check_smp_flip.sh`) are re-baselined by the release; the board hash images (H, W) pay at each barrier (a few tens of cycles, in those images only); `am_chipset_state_equal`; the suites that read `aud_percnt`; the research tool `run_guest_hash.c`; the R0481 code comment, annotated in place (not deleted).

### D10 - The board

By Francesco's rule *"quando sul PC le immagini sono identiche saltiamo il test sulla board"*, then *"a"* (R0558 sitting; the pictures and sound, not the kernels): the acceptance titles' board rows (the three titles' pictures and sound, the board Oracle) apply **only if the PC output differs**, and D9 says it will not. **The sitting is *Spooky Town* on the shipped F image, read by rule L** (`lead_min_us >= -5000` in every 5 s window, `ratio = 100`, `throttled = 0`, his ear). One optional second boot, the S1 image (the K instrument of R0558), reads core 0's own work per line, which is the number the estimate must meet (`O_P` was 100,088 at t = 40); it is his choice (domande_ratifica Q3). The expected gain on the board is an **ESTIMATE** until then (findings section 8).

### D11 - Not decided here

The lazy CIA (R0545 C1; his Q2 puts it second; an ADR-0022 amendment of its own); the governor; Denise; the R0556 +4.5 %. They are not in this amendment, and nothing in it forecloses them: the CIA's deferred state is independent of the audio's.

## A1.3 - Alternatives considered

- **(A) R0545's prototype as measured: a base clock and an absolute `skip_until`.** Exact on the three titles, but it reads `timing->cck`: a machine reset rewinds the timing and must also rewind the base (a stale base underflows the debt), the unit tests that tick a chipset with a hand-built timing would need the clock to advance by one, and the payment is a subtraction of a clock difference. The (debt, left) form reads nothing but `hpos` and cannot be broken by the clock. Measured (findings section 5.2): L1 is about 0.6 points of the whole serial run better than E on the host (about 1 point of core 0), inside the repetition noise of the A/B and in the same direction in the three demos; the price of reading no clock is that small, and it buys the robustness above.
- **(B) Batch per line**: evaluate the four channels once a line and in the slot window. Rejected: an arc may fall anywhere in the line, and its `AUDxIR` and `aud_dr` must be raised at its own colour clock (Manifest 17.3, Interrupts within the line).
- **(C) Next-event scheduling with an event queue.** Rejected: one horizon (a minimum) serves four channels and costs one compare on a skipped clock; a queue adds a structure to hash and to prove.
- **(D) Defer the slot window too**, when no channel has `aud_dr` pending. Rejected for now: it needs the proof that no write sets `aud_dr` between (all writes clear `left`, so it holds) and saves 3 % of the colour clocks; the simple rule is kept and the option recorded.
- **(E) A runtime switch (`aud_lazy_enable`) so one binary holds both models.** Rejected: it would ship the slow model in the image and the differential harness is better served by two builds of one source against two libraries.
- **(F) Do nothing and take the CIA first (R0545's order).** Not mine to decide: his Q2 was *audio*.

## A1.4 - Consequences

- The audio engine costs a compare and two increments on a pure-countdown colour clock, and the existing loop on the others. Measured on the host (findings section 5): core 0 down by the figures there; **on the board an estimate**, findings section 8.
- ADR-0041's D1-D3 stand; D4's golden instrument gains one reader (the accessor) and nothing else.
- R0481's comment is annotated: *nothing is deferred* is true of R0481 and false of R0559.
- New standing rows for the live register: **R-LA-OBS** *the closed set of observation points of the audio countdown (D5), held by `check_audio_lazy_structure.sh`; trigger: any new reader of audio state, a savestate, a debugger, a second chipset consumer*; **R-LA-CLOCK** *the debt counts `aud_tick` calls (D7.1); trigger: any path that ticks the chipset other than `enter_one_cck`*.
