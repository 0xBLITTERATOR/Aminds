# R0546 Gate 4, restart sitting of 2026-10-17: the probe and the repeated calibration, read

**Model in force:** Sonnet 5.5 (`claude-sonnet-5-5`), Q10's Gate 4 default; no escalation observed. The board was not touched. No ROM, ADF or firmware byte appears here or in the evidence (sha256 and build-id fields only). Nothing is applied to code or to ADR-0084; the A-1 numbers below are a proposal.

## 0. Inputs

Francesco's words (verbatim): "Avvio 1 e 2 completato log e foto nella directory indicata"; "Confermo che la scheda aveva ancora il start4.elf e fixup4.dat del 6 ottobre, nessun armstub*.bin, e config.txt di main senza modifiche."

| input | identity |
|---|---|
| probe capture `logs/r0546_f1_probe.log` | sha256 in `gate4_restart_evidence/capture_sha256.txt` (117 lines; banner `r0534-probe`) |
| calibration capture `logs/r0546_f2_cal.log` | idem (93 lines; banner `r0546-bench-c`, `flip-core=on flip-cal=on`); image rebuilt byte-identical, `kernel8.img` sha256 `87f1d3c4...` (`gate4_sd_restart.md` section 3) |
| photographs `logs/r0546_r_foto/_1072982.JPG` to `_1073041.JPG` | 60 files, 3 per step for 20 steps; sha256 of each in `photo_sha256.txt` (the photographs are not copied into the repository) |
| firmware copy `/home/francesco/aminds-target-images/fw-2026-10-06/` | `firmware_record.txt` |

**Firmware record (fields only).** `start4.elf` 2,298,912 bytes, sha256 `560ead37044d849325755d3684ac1f74654b3ce6450604a42df6dd832cda9ede`; `fixup4.dat` 5,510 bytes, sha256 `d181d5055daebac22513d6904fa9ce21d1e99b852cc391af095ade6f0b45c400`. Build-id fields of `start4.elf`: `VC_BUILD_ID_VERSION: a86983925695a7e63166327d7c002d64040ed31d (clean)`, build time/date `14:49:30` / `Sep 14 2026`, variant `start`, platform `raspberrypi_linux`, branch `HEAD`. So "del 6 ottobre" is a file date on his card; the firmware itself was built on 14 September 2026. The old firmware (file dated 2026-06-18) was never copied, so no build-id of it exists to compare: **that the firmware changed is his word and the file dates; the build-id of the old one cannot be shown.**

## 1. The probe (R-PROBE-FWREV fired)

**Verdict: the stub is unchanged. It is the same revision as on 2026-10-09: `raspberrypi/tools` `fc0e73c13865450e95edd046200e42a6e52d8256`, `armstubs/armstub8.S`, built `armstub8-gic`. No new NO MATCH. Nothing is owed to Francesco's decision on this row.**

- The 42 `[SUBSTRATE]` lines of the new capture are **identical, line for line,** to those of R0534's committed capture of 2026-10-09 (`probe_vs_2026-10-09.out`): same `midr`/`mpidr`/`cntfrq`, `sctlr`/`hcr`/`actlr`, cache registers, `spin` words (`d8`/`e0`/`e8`/`f0` all zero), `fw: f8=0x2EFF1E00 fc=0x00080000`, the 15 FNV-1a digests, GICD/GICC ID and control registers, `cptr_el2=0x000033FF`, `cpacr_el1`, `cbar_el1`, `cpuectlr=0x40`, `cpuactlr`, `l2ctlr`. `check_log_grammar.sh` passes (`probe_grammar.out`: 42 probe lines, 15 dig lines, no mem line, no dump-shaped line, complete). The probe ran to `done`, the machine restarted as an ordinary image and reached `*** R0374 PASS`; the capture ends inside R-PO's output (his stop).
- **The tool as written** (`tests/host/compare_stub_dump.py`, refuses any file not at its `PIN`, R0533's `439b6198`/`2e59fc67`): run on that pinned file it prints `VERDICT: NO MATCH` (windows equal: 1/7, 10/15, 9/15), exactly as on 2026-10-09 (`probe_compare_stub_dump_pin.out`). The tool is unchanged since R0534 and still cannot print the match.
- **The search route of 2026-10-09** (`docs/sources/stub_revision_search.py` over a fresh clone of `raspberrypi/tools`, all 11 revisions of `armstub8.S`, three variants, the tool's own build and digests): `fc0e73c1` `armstub8-gic` is **15 of 15 windows equal, `d8`/`e0`/`e8` equal**; the next best is `fc0e73c1` high-peripheral 13/15, then `2e59fc67` 10/15; every other revision and variant is below (`probe_stub_revision_search.out`, 33 lines; same numbers as `releases/R0534_Substrate_Probe/docs/stub_revision_search.md`).
- **Did anything the cores release relies on change? No, as far as the probe can read.** The stub's first 0x100 bytes and the GIC block (the 15 digests), the spin-table words and the firmware-patched words, the EL2 entry state, `CPUECTLR_EL1`, `L2CTLR_EL1`, the GIC registers and the trap behaviour of the probed registers are the same. The probe is read-only on core 0: it does not exercise core release, which the board's `[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=6/6/6` line in the calibration capture shows working on this firmware too (same format as before). The caveat of R0534's record stands: equality of 15 windows, not of the whole stub; hypothesis-grade as to what the firmware contains.
- Unsettled, not decided here: whether the firmware on the old card and the new one differ in anything the probe cannot see (the cut hang is investigated separately, `gate4_finding_b1_hang.md`).

## 2. The calibration (sitting (a) repeated on the new firmware)

Rules as in `gate4_sitting_a.md` (ADR-0084 D9-D11, SPEC 9.3, 10); the reading procedure was fixed and committed (7b442563) before any photograph was viewed: rho = 16 rows, a ruler tick read to the quarter, "agree" = range of at most 32 rows. Scripts `tests/host/flip_cal_reading.py` and `flip_cal_reading_2.sh` unchanged since sitting (a) (sha256 `16873460...` and `f96b8cd8...`, equal to `gate4_sitting_a_evidence/readers_agreement.txt`); `--selftest` passes (`selftest.out`).

### The reading

I viewed each of the 60 photographs and mapped it to its step by the `STEP nn` label; `photos.csv` (`photo,step,kind,rows`) is the result. Every photograph is a whole frame of one buffer (the stripes' phase and the letter agree), none shows a band, none is unreadable or blended. Steps 1-7: B in all 21 photographs; **steps 8 and 9: A in all six photographs** (three each; no blended frame this time, unlike photograph 923 at the first sitting); steps 10-20: B in all 33. Photograph `_1073026.JPG` (step 15) is washed grey by exposure but its letter and stripes read B. The outcome depends on no row, so rho was not exercised.

### Outcome: O2 (same shape as before)

Both readers exit 0 with **byte-identical output** (`reader1_py_*.out` = `reader2_perl_*.out`, for both invocations below).

- classes 1-7 B, **8 A, 9 A**, 10-20 B; 20 of 20 steps readable; no edge, so not O1.
- **O2:** X = {8, 9}, a circular span of 2 steps; first step 8, phi_1,first = -3,000 us. **J = (fskew 0..0) + frt max = 3,112 us** (steps 12 and 14); **s_max = 3,112 us** (step 12's `fsp` 2000/3112); **L_max = ceil((3,112 + 3,112) / 1,000) = 7**; 2 <= 7: O2.

### Validity (D10) and stops

- **VA1** capture complete (20 step lines, table of 20, `table end`, no FATAL or WARNING; `fmis=0 hfail=0` on every line). Firmware clause: his word names the 6 October firmware, the same one the probe saw (the script prints "his word: the same"; I passed `--firmware-same yes` on that basis; this clause cannot tell the old firmware from the new, it only ties the sitting to the firmware named). **VA2** `throttled=0x00000000` on all step and table lines (temperature 40.4 to 49.6 C). **VA3** 20 of 20 readable. **Valid.**
- **Stops: none.** S1 no (five buffers granted and honoured). S2 no (`anchored period_us=19999`; `hrt` max 14 us, 2 x 14 = 28 us, far below 12 ms). S3 does not apply. S4 not fired (classified, valid).

### The step-0 echoes and grant

`grant virt_h=2560 buffers=5 height=512 pitch=2560`. Step 0, both rounds: `y=0:0 y=512:512 y=1024:1024 y=1536:1536 y=2048:2048 y=2560:2048`: five offsets honoured, y = 2,560 clamped to 2,048, exactly as on the old firmware. **N_max = 5** from the echoes; a grant of exactly five is not a stop (D4.1, F-3 a).

**A rule I could not complete as written:** `--step0-seen` is *his word* on how many of step 0's six screens he saw, and his report this time contains no step-0 statement (run sheet item 4 asked for it). I ran the readers both ways: without it (`reader*_noword.out`, N_max = min(granted, honoured) = 5) and with `--step0-seen 5` (`reader*_seen5.out`, the figure from sitting (a)); the two outputs differ in the step-0 line only and every number below is the same. N_max = 5 stands from the echoes; his word is owed to close the clause. No photograph of step 0 was taken.

### `frt` / `hrt` / `fanc`

- `frt` (mailbox round trip): min/p50 52-53 us on every step (sitting (a): 84-85 us), p99 56-404 us, **max 1,049-3,112 us** (sitting (a): 1,300-1,907 us); the maximum is the tail J takes. Maxima above 2,500 us: step 4 2,610, step 5 3,078, step 6 2,942, step 12 3,112, step 14 3,112, step 15 2,957, step 17 2,890.
- `hrt` 11-14 us (sitting (a): 14-17 us).
- `fanc` maximum 103 us at step 1 (the first re-anchor after 24 s; sitting (a): 41 us), 0-2 us from step 2 on. O2: printed, not bounded.
- `fskew` 0/0/0/0 on every step (Gate 3 deviation D-3, unchanged); `fL` falls about 1,000 us a step and wraps at step 9, as before (O-1 stands).

### The A-1 numbers the rules derive (a proposal; not applied to code or to the ADR)

| number | rule | this reading | old firmware (sitting (a), 2026-10-15) |
|---|---|---|---|
| N | min(N_max, granted rows / 512) | **5** | 5 |
| phi (O2) | phi_1,first - J, into [-10,000, +9,999] | -3,000 - 3,112 = **-6,112 us** | -4,907 us |
| n_1 (O2) | fixed 100 (D5.3); cost 1/1,200 | **100** | 100 |
| H_guard | smallest whole ms not below 2 x `hrt` max | 2 x 14 us = 28 us: **1 ms** | 1 ms |
| L_late (O2) | P / 2 | **10,000 us** | 10,000 us |
| F3 `fanc` | O2: printed, not bounded | not bounded | not bounded |
| J | (fskew max - min) + frt max | **3,112 us** | 1,907 us |
| L_max | ceil((s_max + J) / 1,000) | **7** | 4 |
| s_max | largest printed spacing | 3,112 us | 2,000 us |
| m, health period, `fstall`, teardown wait, stack bound, `hage_ms` bound | fixed in D4.5/D11 | unchanged | unchanged |

**What differs, and why it matters little:** only phi (and J, which it comes from) moved, by 1,205 us, because the round-trip tail, not the latch, set J: J is the largest `frt` seen in 20 six-second steps, and `frt` p50 itself is *lower* on this firmware (52 vs 84 us). The latch region X = {8, 9} is the same two steps as before (phi_1 -3,000 us). In O2 phi sets latency only (a latched display is whole at any phi). N, n_1, H_guard, L_late are unchanged. J's size is a single-sitting maximum (7 of 20 steps above 2,500 us this time against none before), so I draw no conclusion about the firmware's tail beyond the figures.

## 3. What is and is not settled

- The probe row R-PROBE-FWREV: fired, **matched again at `fc0e73c1`**; no decision owed. The trigger text is unchanged and fires again on a change of `start4.elf`, `config.txt` or a NO MATCH.
- The calibration: valid, O2, no stop. The numbers above supersede the suspended ones **as a proposal only**; he has not seen them and sitting (b) does not run on them until he has had his veto (`gate4_sd_restart.md` section 4). `docs/adr_0084.md` Annotation A-1 and the constants still carry the old values (N=5, phi=-4,907, n_1=100, H_guard 1 ms, L_late 10 ms, J 1,907); changing them is a Part B edit, not made here.
- The calibration image has no cut and ran fine (20 steps, no WARNING). The cut hang is investigated separately and is no part of this reading.

## Open items

1. **His step-0 word** (how many of the six screens he saw) for this sitting: not received; N_max = 5 stands from the echoes.
2. **His veto of the re-proposed A-1** (phi -4,907 -> -6,112 us; J 1,907 -> 3,112 us) before any code or ADR annotation changes; and whether the A-1 constants stay as applied (they were set on the old firmware and the cut-off image).
3. The old firmware's build-id was never captured, so "firmware changed" rests on his word and file dates.
4. The 6 October card file date is his word; the copy's own mtimes are copy times.

**Open item 1 closed (2026-10-17):** Francesco's step-0 word for the repeated calibration, verbatim: "ho visto Mi aspetto A, B, 2, 3, 4, senza il 5." He saw A, B, 2, 3, 4 without the 5, which is `--step0-seen 5` and matches the echoes (y=2560 echoed 2048). The reading with `--step0-seen 5` stands; nothing else changes.
