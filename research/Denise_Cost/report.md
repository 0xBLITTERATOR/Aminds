# Denise cost — research report (cycles 1–2, 2026-09-09)

**Deliverable of `charter.md`:** the decision matrix and one recommendation.
Evidence: `findings.md` §1–§10. Constraints held throughout: **determinism**
(bit-identical at every colour clock, no tolerances — proven on the frozen
guests, the per-clock goldens, the preserved-reference tests and, for the
deferred forms, the published-line + state trace oracle) and **the Manifest**
(no convention touched; §7.3 order applied; every architectural consequence
named, none decided here). All speed figures `MEASURED ON QEMU/M1` at the
shipped `-O3 -flto` level by interleaved differential timing; the A72 is
`TO VERIFY` for every row.

## Decision matrix

| strategy | determinism | measured speed-up (host) | overhead / cost | complexity | fidelity risk | architecture | A72 | status |
|---|---|---|---|---|---|---|---|---|
| **S1 + S1b** — batched shift registers + colour-path decode (`den_shift_cck`, `den_cpath`) | exact — every oracle + `test_denise_hoists` (2.5M clocks, 50M cases) | **busy_real −4.3 %, busy −2.7 %** (shipped form) | none at run time; +1.6 KB image | low | none | implementation-only amendment (ADR-0053, ratified) | pending — two-arm rule, images staged | **SHIPPED R0445** |
| **S2 — deferred Denise, reorder only** (forms 1–2: pending run replayed at flush points; landings logged; mean run 209 clocks) | exact — trace oracle identical on 3 guests | **−1.4 % / −2.3 % (SLOWER)** | the bookkeeping is the cost | medium | none | Denise runs later than its clock, never observably | not needed | **REFUTED** as a lever |
| **S2′ — deferred Denise + QUIET RUN** (form 3: one predicate per run; 37–42 % of clocks on busy guests, 100 % on an idle display) | exact — trace oracle identical on 3 guests; CLXDAT identical at 8,024 samples | **busy_real +7.0 %, busy +8.1 %, rulez +43 %** (net of the deferral's cost) | none at run time; ~840 B of `am_chipset_t` | medium | none in output; the *observation contract* must be stated (see below) | changes ADR-0042 D3's single-site shape for the quiet case; needs shared helpers to keep checks 3/6/8/11/12 single-spelled | **TO VERIFY** — `kernel8-S2-spike-arm.img` prepared vs `kernel8-E-r0445-arm.img` | **CANDIDATE** |
| S2″ — register-resident rewrite of the in-window line kernel | would be exact by the same oracles | **not measured**; the reorder result removes its first premise (locality), leaving only "fewer operations per period", unquantified | multi-session rewrite of `den_tick` + 3 callees | high | medium (a rewrite of ratified pixel logic) | new ADR | — | **INSUFFICIENT EVIDENCE** — not recommended without a bounded spike of its own |
| S3 — S2 on a helper core | untested; the deferral shows Denise IS separable (a pure function of its inputs + the flush points), which is S3's precondition | **not measured**; its gain would be parallelism (Denise ~40 % of the A72 run), not locality; sync/SMP costs unmeasured | SMP bring-up, per-core MMU/stacks, barriers, the SPSC/N4 residuals | very high | medium | new ADR + HAL contract (ARM64 family, S2′ as the always-available baseline) | — | **INSUFFICIENT EVIDENCE** — deferred; not before the single-core levers and Historical Boot |

## What cycle 2 established (beyond the numbers)

1. **The structure hypothesis in its locality form is false.** ~209 consecutive
   `den_tick` calls per batch, the display window inside them, and the model
   is 1.4–2.3 % *slower* than the interleaved per-clock form. The per-period
   body costs what it costs wherever it runs. Any further single-core gain
   inside the window must come from doing *fewer operations per period*, not
   from where they are done.
2. **An idle Denise is expensive.** rulez (no display) runs 43 % faster with
   the quiet run: the border/vblank per-period path — three stores, the bound
   test, the hold, two helper entries, the loop — is most of an idle line's
   cost. R0439 could not collect it per clock because its predicate taxed the
   window; a per-run predicate does not.
3. **The window's ~31 % (A72) is the structural residue** and it does not
   yield to reordering. It is the price of the ratified per-period model
   (four periods × window/colour/sprite/collision/emit/hold per clock).

## Recommendation (one)

**Bring S2′ — the deferred Denise with the quiet run — to a candidate ADR,
after the A72 arm confirms the sign.** Projected busy+output on the A72:
1.18× × 1.07 ≈ **1.26× (ESTIMATED; A72 TO VERIFY)** — the first lever since
the criterion's correction that would put real margin above 1.15× on the
model side. The ADR has three things to decide, none of which the spike
decided:

- **The observation contract of a deferred Denise.** A program observes
  Denise only through CLXDAT (read-and-clear) and the published line; both are
  flush points, so the program sees exactly today's values at every
  observable instant. The trace oracle (`tools/denise_trace.c`) becomes a
  golden-backed host test generated from the pre-change engine (as the
  `denise_state_*` goldens were). The per-clock `denise_state_*` goldens
  observe `den_out`/`den_sr_left` *from the harness, mid-line*; they need
  either a public sync hook the harness calls before observing or an
  explicit "observed at flush points" reading — an ADR decision.
- **The single-site invariants** (ADR-0037 D8, ADR-0038 D8, ADR-0039 D5,
  ADR-0042 D3/D5; checks 3, 6, 8, 11, 12): as prototyped the quiet run
  duplicates the window arithmetic, the emit and the hold, and adds a
  `den_collide` call site and a `bpl_vertical_open` caller. The ADR should
  restore single spellings by extracting shared helpers (one window helper,
  one emit helper) used by both paths — the discipline ADR-0053 used — or
  re-decide the checks explicitly. Alternative (G)'s Architectural-Correctness
  objection is answered by helpers, not waived.
- **Bounds and cost:** `am_chipset_t` grows (~840 B: the load log); `sizeof`
  sweep; no heap; no header API beyond a possible sync hook. Effort ~2–3
  sessions (the mechanism exists and is proven; the work is the helpers, the
  goldens/test, the Gate 2s).

**Not recommended now:** S2″ (no measured basis; the locality leg is gone)
and S3 (no cost model; its precondition is met by S2′, so it loses nothing by
waiting). Both stay in the register with their triggers.

**If Francesco prefers not to wait for the A72 arm:** the ADR can proceed on
the host evidence under the same two-arm, pre-declared rule R0445 uses; the
reasoning is stronger here (a +7 % host signal with every run separated, no
per-period predicate — the mechanism that sank R0439) but the sign is still a
measurement.

## Artefacts

- Scratch branch `research/denise-s2-defer` (from main `3e5f10c5`; NOT
  merged): the deferral (`den_flush`, `den_input_select`, the load log,
  `den_quiet_run`) under `AM_RESEARCH_DENISE_DEFER`, statistics under
  `AM_RESEARCH_DENISE_DEFER_STATS`, `tools/denise_trace.c`.
- Target arm prepared: `~/aminds-target-images/kernel8-S2-spike-arm.img`
  (research branch `22d31e9c`, the profiling instrument kept symmetric with
  the base — see findings §10; `-DAMINDS_ENGINE_PROFILE=ON`
  `-DAM_RESEARCH_DENISE_DEFER`, busy_real swap; **529,900 bytes, sha256
  `0071b5a38617da6b…`**; `sizeof(am_machine_t)` 1,320,176 on this branch) vs the
  staged `kernel8-E-r0445-arm.img` (its base, same configuration): compare
  the `cal` run's `ratio=` (both arms' wraps inactive) and `chip:all` net
  cyc/CCK; the `den`/`dncol` runs are not comparable across the two builds.
  Candidate ADR: ADR-0054 (R0446, PROPOSED, Gate 2 in progress).
