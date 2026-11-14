# R0558 - Spooky Town in real time: core 0 (the bus process)

**Status: Gate 0 (research), 2026-11-14. Nothing ratified. No `src/` or `reference/` change.**

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), ledger row R0558. It runs beside R0557 (the credits and the skull columns; branch `r0557-gate3`), which it does not touch.

**Model.** Gate 0 ran on Sonnet 5.5, the Gate Model Policy default. The escalation verdict is in `docs/research/r0558_core0/gate0_findings.md`, section 10.

## What opens it

His words on R0555's freeze, 2026-11-14, verbatim: *"R0555: Q1 a, Q2 a; R0557 SOTA a"*.
- **Q1 a:** freeze R0555 as an improvement, keep R-SPEED-SPOOKY open, open R0558 for core 0.
- **Q2 a:** correct the K instrument's rule (a) in R0558 (R0555-KSW).

His standing goal, verbatim, 2026-11-09: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*. Rule L (agreed 2026-11-10, "R0555: L sì"): on the shipped image of *Spooky Town*, in every 5 s window `aw: late=0`, `ratio=100`, `throttled=0`, and his ear hears no slow-down and no crackles.

## Scope

1. **Core 0's cost** on *Spooky Town* (R-SPEED-SPOOKY after R0555): core 0 (the bus process) is the limit at t = 30-45 and t = 300-345 on the K all-P image (`T_P` up to 103.5 % of B), and its late fields cluster at t = 120. Gate 0's answer: `docs/research/r0558_core0/gate0_findings.md`.
2. **Candidates** to make it cheaper, ranked there: the instrument first (S1-S3), then R0545's lazy audio countdown and lazy CIA (R-BUS-LAZY, whose trigger has fired), a pacing lead in the governor, less cross-core traffic if the board confirms the contention, dispatch hoisting and the R0556 +4.5 %.
3. **R0555-KSW:** the corrected text of ADR-0085 D8.1 and D8.3 (a) and the reader (`docs/research/r0558_core0/evidence/k_allp_rule_proposed.py`), as an Amendment A2 for his ratification.

Out of scope: the Frozen Reference (no fidelity defect found), the presentation, Denise's path, R0557's sprite fetch.

## What Gate 0 found (one paragraph)

On the board core 0's own work is at 95-104 % of B in the stretches where it is readable, and unreadable in 62 of 76 windows (the pacing hides it). It rose 14-17 k cycles a line between R0553 and R0555 in the heavy windows; the host explains about 4 k of that (R0556's corrections, +4.5 %) and the rest follows Denise's load, not the code: a shared-resource effect, inferred, not measured. The host's profile of core 0 is flat. R0545's lazy audio and CIA cut core 0's host cost by 11 % and 8 % (19 % both) on this title with identical state and output digests; the board gain is estimated at 8-14 %. t = 120 is a cluster, not a burst, and a deeper audio ring does not change `late`. `sw`'s ticks are the cost of a no-op bracket, not a wait.

## Questions for Francesco (in Italian, short; recommendation in bold)

- **Q1. Riapriamo R-BUS-LAZY (CIA e audio "a eventi")?** (a) Sì, subito, audio per primo. (b) Prima la seduta S1/S3, poi (a). (c) Resta parcheggiato. **Consiglio (b) poi (a):** il trigger è scattato (`O_P` supera B), ma la seduta dice se il collo di bottiglia è la contesa di memoria con Denise.
- **Q2. Se (a): audio o CIA per primo?** Audio: -11,2 % sull'host contro -8,4 %; la CIA è il pilota più semplice (R0545). **Consiglio audio per primo** se vuoi il guadagno prima; CIA per primo se vuoi il pilota più sicuro.
- **Q3. Un anticipo (lead) nel regolatore, circa 5 ms.** (a) Sì: la macchina può correre fino a 5 ms avanti, la regola L resta com'è. (b) No: la regola L resta irraggiungibile se non ogni campo è sotto B. (c) Cambiare "late" in "più di 5 ms in ritardo". **Consiglio (a):** costa 5 ms di latenza e non cambia lo stato pubblicato.
- **Q4. L'anello audio** (4.096 coppie, 85 ms): (a) lascio com'è; (b) lo allargo solo per l'orecchio. **Consiglio (a):** non cambia `late` e non assorbe i 109 ms di t = 120.
- **Q5. R0555-KSW.** Ratifichi l'Emendamento A2 (lo strumento conta `sw` solo se la classe cambia; il lettore usa una soglia di 32 tick a chiamata per le vecchie catture)? **Consiglio sì.**
- **Q6. I +4,5 % di R0556:** includo il profilo di dove sono finiti nella prima release? **Consiglio sì.**
- **Q7. La seduta S1+S2+S3** (un'immagine K con l'attesa di passo contata, il numero del campo peggiore e gli eventi L2; la stessa con il core flip acceso; la stessa con Denise senza replay): la autorizzi come prima seduta di R0558, prima di ogni codice? **Consiglio sì.**

## Next

His answers, then Gate 1 for the first item he opens (the Amendment A2 text in `gate0_findings.md` section 7 is ready for ratification now). A board sitting is his alone (Bare-Metal Target Validation); none was run or simulated here.

## Documents

- `docs/research/r0558_core0/gate0_findings.md` - findings, candidates, questions.
- `docs/research/r0558_core0/evidence/` - the tools, tables and readings.


## His answers, verbatim, 2026-11-14

*"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"*

Read against the questions as asked (above):
- **Q1 b:** the S1-S3 sitting first, then R-BUS-LAZY re-opened.
- **Q2:** audio first.
- **Q3 a:** a governor lead of about 5 ms, rule L unchanged.
- **Q4 a:** the audio ring left as it is.
- **Q5 sì:** Amendment A2 (R0555-KSW) RATIFIED, as written in `gate0_findings.md` section 7.
- **Q6 sì:** the profile of R0556's +4.5 % goes into the first release.
- **Q7 sì:** the S1+S2+S3 sitting before any lazy-evaluation code.

## Follow-up after his answers (2026-11-14, Sonnet 5.5)

- **A2 (R0555-KSW) RATIFIED by Q5 and implemented:** ADR-0085 Amendment A2 section and log rows; the K bracket counts a class change only (`guest.c`, `board_cores.c/.h`); `tests/host/test_ksw.c` (6 checks), `mutate_ksw.sh` (5 of 5 killed), the reader `tests/target/k_allp_rule_ksw.py` (selftest PASS; R0555's reader unedited); the shipped image (F) byte-identical, K differs as declared (`tests/target/ksw_identity.txt`).
- **A3 (S1-S3) PROPOSED, not coded:** `docs/adr_0085_a3.md`. **The governor lead (his Q3 a), Gate 1 draft for the coordinator's Gate 2:** `docs/adr_lead_draft.md` (it states that R0557's credits are not covered by a 5 ms lead). **Questions for him in Italian:** `docs/domande_ratifica.md`.
- **His Q6 sì:** `docs/research/r0558_core0/evidence/r0556_where_the_4_5_percent_went.md`: the +3.5-4 % is the lores BPU = 7 remap in `bpl_tick`, a whole-function codegen effect, not the Blitter or Denise.


## His answers to the re-asked questions, verbatim, 2026-11-14

These replace Q3 and narrow Q7. The questions were put in Italian:
- **L1:** (c0) a reading rule only: in every window the latest field is within T ms (`lead_min_us >= -T`), with no code and valid on old captures too; (b) strict, T = 0; (a) the governor lead.
- **L2:** the value of T, fixed now, before the sitting.
- **A3:** (a) only the first instrument, S1: 5 boots, 1 measurement plus R0557-BOARD's 4 rows; or (b) also S3.

His reply: *"R0558: L1 c0, L2 5, A3 a"*.

So:
- **Rule L (R-SPEED-SPOOKY) is restated.** On the shipped image of *Spooky Town*, from power-on to the demo's end, every 5 s window must read `lead_min_us >= -5000` (no field ends more than 5 ms after its deadline), `ratio=100` and `throttled=0`, and his ear must hear no slow-down and no crackles. The strict `late` is still printed and recorded.
- **No governor change and no firmware for the reading.** ADR-0052 A3 (the lead) and option (c') are not pursued.
- **A3 is narrowed to S1.** S2 was withdrawn earlier and S3 is now withdrawn. S1's text, as reviewed in revisions 1-3, is what he approved.

## Forward note after his "R0558: L1 c0, L2 5, A3 a" (2026-11-14)

- **S2 was withdrawn** (its premise, that the flip core takes presentation off core 0, is false) **and S3 is withdrawn** (his A3 (a)); his earlier Q7 above is history. **A3 is RATIFIED for S1 only** (ADR-0085 A3, `docs/adr_0085_a3.md` revision 4).
- **Rule L is restated as a reading rule** (L1 c0, L2 5): `lead_min_us >= -5000`, `ratio=100`, `throttled=0` in every 5 s window, and his ear; the strict `late` still printed. **No governor lead, no firmware:** `docs/adr_lead_draft.md` is NOT PURSUED. Reader: `tests/target/rule_l_reader.py`; its reading of the R0555 and R0557 Spooky captures is in `docs/readings/`.
- **Gate 3 of S1** (tests first): `tests/host/test_probe.c`, `mutate_probe.sh`, `check_r0558_structure.sh`, `test_fields_ordinal.c`, `tests/target/s1_map.py`; the board images are built by `tests/target/build_r0558_images.sh`; the sitting is five boots (S1 and R0557-BOARD's four rows).

