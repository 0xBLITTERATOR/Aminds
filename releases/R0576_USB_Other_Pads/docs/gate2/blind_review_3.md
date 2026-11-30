Gate 2 attempt 3 (narrow), Opus 5.5, blind

# R0576: blind architecture review 3 (Gate 2, narrow re-check of revision 3)

I wrote none of the drafts, none of the earlier reviews and none of the responses. I judged from the texts, the unedited code and host probes only. Nothing was built in any repository or worktree, nothing was committed, and the board was not touched. Every probe ran under `nice -n 19` with `TMPDIR=/home/francesco/aminds-build/tmp`, in `/home/francesco/aminds-build/r0576-gate2c-scratch/`, against:
- `rc3.py`, a COPY of `docs/gate1/rdesc_check.py` revision 3 (sha256 `6d3eeab0...`; its `--selftest` passes on the copy);
- `./harness`, the earlier reviewer's `harness.c` compiled in my scratch from the worktree's UNEDITED `src/hal/usbhid/am_hid_descriptor.c` (`7cf62b45...`) and `am_pad_report.c` (`666d92b1...`).

Texts read: CLAUDE.md; gate0/gate1 `risposte.md` (binding); `blind_review_1.md`, `response_1.md`, `blind_review_2.md`, `response_2.md`, `response_2_probes.txt`; SPEC revision 3 (sections 1, 4-7, 10, 11, 15-17 in full, and the two change lists); the A5 and A2 drafts (revision 3: the clauses on the new mechanisms); `rdesc_check.py` in full; `docs/gate2/domande.md`.

## Verdict: PASS WITH CONDITIONS

The four new mechanisms are sound in the model, with one exception: a corner of the W8 repair (C3-1) introduces a silent misread that the Pico does not have. The fix is one comparison. Two smaller conditions are a precision of the scratch table's contract (C3-2) and corrections of facts and costs in Domande 7-9 (C3-3). None of them needs a further full review. A coordinator check of the three edits plus a re-run of `p_targeted.py` is enough.

## Summary of the evidence

| probe (scratch file) | what it checks | result |
|---|---|---|
| `p_truthfuzz.py` (seeds 3576 and 77, 20,000 interfaces each) | GENERATIVE TRUTH. Pads are generated with a known layout: 1-3 joystick collections with IDs or none; a hat, X/Y of 4/8/16 bits (signed or unsigned), maxima written in widths 1/2/4 including the W8 shapes, Push/Pop with the field after the Pop, foreign-ID Inputs inside the collection and back (W2/W4), agreeing 4-byte usages, Delimiter sets, and foreign top-level collections of random length. For every DRIVEN record the map is compared with the truth; every interface with a driven record is checked for reports <= MPS and distinct slot IDs; `predict` runs twice for determinism. | 38,396 driven collections: **0 misreads, 0 reports over the MPS, 0 duplicate IDs, 0 non-determinism**. Every refusal is legitimate: MULTIPKT where the generator built long foreign reports, MALFORMED where it shared an ID between top-level collections (checked by `p_mal.py`). |
| `fuzz_on_r3.py` (the attempt-2 differential fuzz re-run on revision 3) | the port against the C walk | raw 0 mismatches; projections 0 of 1,583. There are 5 "identity" differences, all W8-shaped, so they are outside OP-5.5's precondition as revision 3 states it. **Two of the five have a 3-bit field with a repaired maximum of 255**, the case of C3-1. |
| `probes_r2_on_r3b.py` (probes A-G of attempt 2) plus the decode of D | C2-1..C2-8 spot-checks | A `extusage`; B `malformed coll=0/0`; C `multipkt rid=2`; D driven x=[0..255] (centre `sw=0x00`, extreme `0x0a`, origin `0x05`); E driven; F `long`; G `extusage`, then collection 1 `driven`. All as `response_2.md` says. |
| `p_targeted.py` | the four mechanisms, case by case (below) | `p_targeted.out` |
| `p_time.py` | the worst interface that the budget lets be walked in FULL | `p_time.out` |
| `rc3fix.py`, `p_fix.out` | the fix proposed in C3-1 | the self-test passes; b1 and b2 decode `0x00` (the Pico's dead axis); D is unchanged; the truth fuzz still shows 0 misreads |

## (1) The four new mechanisms

### (a) The report-length table (C2-2): SOUND, with a contract gap (C3-2)
- **IDs 0..255.** An index above 255 cannot occur. A Report ID above 255 or equal to 0 is refused at the item, before any addition (a4: `86 00 01` gives `malformed coll=0/0`). A Pop restores only IDs that were already checked. Entry 0 is non-zero only in a descriptor without IDs, because an ID-less Input in a descriptor that has IDs is descriptor-level MALFORMED.
- **Boundaries.** ID 255 is driven (a1). A foreign ID 255 report of 64 bytes passes and 65 bytes gives `multipkt rid=255` (a2/a3). At MPS 8, 8 bytes pass and 9 are refused (a9/a10). A depth-0 Input of a foreign ID that is too long is refused (a6). A depth-0 Input of the gamepad's own ID gives the shared-report MALFORMED (a5). Size and Count 0xFFFFFFFF on the no-ID entry saturate with no overflow (a11). A 200-byte Feature report is NOT counted (a12), which is correct because only Input reports travel on the interrupt IN pipe.
- **Aliasing.** It is sound as written. The table lives in the first 512 bytes of the projection buffer. It is read only at the end of pass 1, inside `am_hid_select`. The projector neither reads nor needs it. After the loop the glue keeps only the scratch map, and the PADCLS record keeps only lengths. Nothing reads a previous projection after the next `am_hid_select` call. Two contract points are missing; see C3-2.

### (b) Tracked Logical Maximum and width byte (C2-3): SOUND except in one corner (C3-1)
These cases are correct:
- **Push/Pop.** In b3, `25 FF` is pushed, `26 FF 03` is set inside, then Pop, and the X/Y fields rely on the restored value. The snapshot emits -1, the repair emits 255, and the decode at centre is `0x00` and at the extreme `0x0a`. In b7, a Pop that restores `25 7F` leaves no stale repaired value.
- **Order and signedness.** In b4, `25 FF 15 00` (maximum before minimum) is repaired at the Input. A later `15 81` makes the minimum negative; the projector then re-emits -1 for the walk, so the result is the same as the Pico.
- **Width 4 and Physical extents.** `27 FF FF FF FF` (b6) is left as the Pico leaves it. Physical extents (b5) neither trigger nor suppress anything, and the projection keeps the identity shape.
- **Cost.** One 5-byte item per CHANGE of the maximum, as stated (b8: the hat's `25 07` restores the walk's maximum by itself).

**The corner that is wrong: C3-1.**

### (c) The per-interface budget (C2-6): SOUND and deterministic
- **What it counts.** It counts projections, including one that exceeds the cap, consistently in OP-5.4 and the model. Refusals raised during the scan do not consume it. The result is a pure function of the bytes and the MPS.
- **Bound.** The term-by-term bound holds: at most 8 pass-1 scans (`min(ncoll, 8)` calls), 8 projections, 8 walks and at most 8 x 512 field iterations. The 2,000 us criterion is summed per interface in OP-10.2, OP-11.2, OP-11.5, AT-8 and HP4 consistently.
- **TIME-E cannot be built as written.** "8 collections of one ID each of 504 one-bit fields written one item a field" needs about 8 KB, so it cannot fit in 1,024 bytes. The real worst fully-walked shape uses Pop expansions. `p_time.py` builds a 1,000-byte descriptor with 8 collections, each projection 882 bytes and each report 63 data bytes, all 8 driven. On this host, the 8 C walks take 9.4 us and one 1,000-byte pass takes 4.5 us. So the 0.5-1.4 ms A72 estimate is conservative, and the detector stands (N3-1).
- **Effect on an adapter.** An 8-joystick adapter with one ID each: 8 driven (c1). With one extra report per joystick declared BEFORE the joystick's own report: 4 driven, then 4 `long` (c2). Declared after: 8 driven (c3). A 9th joystick appears as `extra=1` (c4). A 2- or 4-port adapter is never affected. This is a visible, order-dependent limit, and Domanda 7 does not name it (C3-3 iii).

### (d) Refusal classes and pass 1 scanning to the end (C2-5): SOUND
- **Classes are collection-independent.** Every descriptor-level cause is independent of the collection asked for, so it always surfaces at the call for collection 0 and the loop stops there. Examples: d2 (a Report ID 0 in a later vendor collection), d3 (a long item later on), d4 (an unclosed Delimiter in collection 1). Each gives ONE `malformed coll=0/0 app=none` record.
- **Collection-level refusals do not stop the loop.** d1 (TOORID, then a driven collection) and d5 (driven, FIELDBIG, driven) behave as specified.
- **The OP-11.1 table matches the model** row by row, for these verdicts: driven, struct, the candidate refusals (`rid` = the first refused ID), the scan refusals (`rid=0 cand=0`), descriptor-level MULTIPKT (`0/N`, collection 0's app and candidates; d8 also covers TOORID within collection 0), NOTJOY and the syntax refusals. One field is undefined; see N3-3.

### C3-1. The W8 repair can produce a range the field cannot reach, which holds a direction where the Pico has a dead axis (SILENT MISREAD, new in revision 3)
**Evidence (`p_targeted.out` b1, b2; `fuzz_on_r3.out`).**
- b1: an 8-bit X/Y with `15 00 26 FF FF`. The projection repairs the maximum to 65,535, which an 8-bit field never reaches. Every value is at or below `min + quarter`, so the C decoder returns **`sw=0x05` (FORWARD|LEFT) at centre, at full right/back and at full left/forward**. The bare walk (the Pico) gives a degenerate range and `sw=0x00`.
- b2: a 4-bit X/Y with `25 FF` behaves the same way.
- The random corpus produces this shape by itself: 2 of the 5 W8 cases have a 3-bit field with a maximum of 255.

**Why it matters.**
- The pad is DRIVEN with a permanently held diagonal.
- Under OP-7.4 its word is OR-summed into the one SW_STATE word, so it also disables every other pad on the second port.
- Revision 2's map-side repair was replaced exactly because it produced a held diagonal (probe D). The new check, "the maximum never negative" (`response_2_probes.txt`), cannot see this case.

**Fix (one comparison; modelled in `rc3fix.py`, which passes its self-test, decodes b1/b2 as `0x00` and keeps D at 0..255, with 0 truth-fuzz misreads).**
- OP-5.3 (4) gets one more condition: emit the repair only if the item-width unsigned value is at most `2^ReportSize - 1` at that Input item (`ReportSize >= 32` always fits). Otherwise the walk keeps its value: the Pico's dead axis.
- One T-PROJ case (b1) and one mutant ("repair without the fit test").
- The same comparison goes in RC.
- Optional, for completeness: name the Pico-shared form in OP-1.5 (D). Without W8, `15 00 26 FF 00` on a 4-bit field holds a direction on both the Pi and the Pico.

### C3-2. The scratch table's contract: cleared at every entry, and typed storage
**Gap 1: clearing.** OP-5.2 and OP-6.5 say the table is "rebuilt by each call" from a buffer that, at call k >= 1 or at the next interface, holds the previous projection's bytes. Nothing requires the 256 entries to be ZEROED at the entry of every `am_hid_select`, and no test or mutant would catch a missing clear: every T-SEL case runs on a fresh buffer. If the clear is missing, stale projection bytes become report lengths. That gives a spurious descriptor-level MULTIPKT at k >= 1 (one record that the OP-11.1 table says cannot exist, and the loop stops) or a refused pad at k = 0. The board and the script then disagree, so HP2 would FAIL with no defect in the selection rule.

**Gap 2: storage.** The glue passes "the first 512 bytes of the projection buffer" (uint8) to a uint16 table. Under the image's `-O3` (`src/hal/rpi4/CMakeLists.txt:76`, with no `-fno-strict-aliasing`), that is a type-punned access with unspecified alignment.

**Fix.**
- Clearing: "zeroed at the entry of every call", plus one T-SEL case (a call for collection 1 after a projection filled the buffer with non-zero bytes) and one mutant ("table not cleared").
- Storage: declare it in OP-6.5 as `union { uint8_t proj[1024]; uint16_t replen[256]; }` in `usbh_state` (or require byte-wise access).

### C3-3. Domande 7-9: three corrections of fact or cost before they are asked
(i) **Domanda 9 omits the most likely real consequence.** A pad with a stick (X/Y) AND a cross of four buttons or D-pad usages is NOT refused. It is DRIVEN by its stick, and its cross does nothing (OP-4.2: the walk needs only one hat or X/Y). The question describes only the refused pad ("un pad con la croce fatta di quattro tasti ... non si muove"). This is a further unasked narrowing of "una croce" (D2 a), covered by the same answer. Add one sentence: "un pad che ha anche uno stick funziona con lo stick; la sua croce non fa nulla".

(ii) **Domanda 8's example "per i LED" is wrong.** LED reports are OUTPUT reports. They are not counted, and correctly so: only Input reports travel on the interrupt IN pipe (probe a12, with Feature, behaves the same way). Keep "per il fornitore" and drop "per i LED". Also, "TUTTI i messaggi del dispositivo" should be "...di quella interfaccia" (the descriptor is per interface).

(iii) **Domanda 7's costs.**
- "un po' piu' di progetto e di test" understates what option a carries. OP-6.7 is the sole reason for the slot chain, the ID dispatch over a chain, one record per collection, the two refusal classes (C2-5), the budget (C2-6), px_coll and most of the OP-11.1 table. The question must say that b removes them, so that the owner compares like with like.
- "0,5-1,4 millisecondi" for an 8-joystick adapter is the bound for the WORST descriptor, not for an adapter. A real adapter has about a third of the item-bytes and no long reports. Say "fino a circa 1,4 ms nel caso peggiore".
- "nemmeno il Competition Pro" is true only if the adapter enumerates first. Otherwise one of the adapter's joysticks is POOLFULL.
- The budget's order-dependent limit (c2) should be named: an adapter of more than 4 joysticks, each with an extra report declared first, drives only 4.

The Recommended answers equal the spec's text (7 a: OP-6.7; 8 a: OP-5.2's MULTIPKT; 9 a: OP-4.3). I found no other unasked narrowing of D2 a or D3 a beyond (i) and the budget limit in (iii). The remaining refusals (TOORID, PUSHDEEP, LONG, EXTUSAGE, FIELDBIG, MALFORMED) concern descriptors that are malformed or extreme, are visible, and are within "una descrizione che non so leggere" as Domande 7 and 8 already frame them.

## (2) C2-1..C2-10: resolved, with no new defect except C3-1
- C2-1, C2-2, C2-4, C2-5, C2-6 and C2-8 are confirmed by the re-run probes, the targeted cases and the fuzz; the results are in the summary table above.
- C2-3 is fixed for probe D, but its replacement mechanism is the subject of C3-1.
- C2-7 and C2-9 are text, and C3-3 covers what remains of them.
- C2-10 was read and is applied.
- The rdesc_check self-test passes on the copy.

## Notes (no condition)
- **N3-1 (TIME-E).** Replace TIME-E's impossible shape with the Pop-expansion shape of `p_time.py` (1,000 bytes, 8 x 882-byte projections, all driven): that is the real worst fully-walked interface. The estimate in OP-10.2 is a sum of independent maxima and stays conservative.
- **N3-2 (px_prj is ill-defined).** "The projection differs from the descriptor" is always true byte for byte, because of the 25-byte snapshot. Define it as a flag the projector sets when it REWRITES (Feature rewrite, dropped Report ID, Delimiter or alternative, Pop snapshot, W8 item), and state that it costs no extra walk of the original, which would fall outside the budget.
- **N3-3 (app with no Usage).** A top-level collection with no Usage item gives the script `app=1:-` (d7), and OP-11.1 does not define `b` for it. Fix one value, for example usage 0xFFFF.
- **N3-4 (TOORID).** With the per-interface budget, TOORID's time reason is gone; only the fixed array of 4 candidates remains. Either state that remaining reason or, later, try the first 4 and refuse the rest LONG. Not needed for ratification.
- **N3-5 (positive).** The W8 condition is judged at the Input with the extents in force, so an order such as `25 FF 15 00` is handled. The page-at-Input rule (C2-1) and the descriptor-wide ID rule (C2-4) produced no false refusal in 40,000 generated interfaces.

## (4) Stability judgment
The design has converged on its correctness. Attempt 1 found 22 points and attempt 2 found 10 conditions, including four silent misreads. This attempt finds one silent misread, confined to inconsistent descriptors (a maximum wider than its field), fixed by one comparison, and two text-contract gaps. A generative-truth fuzz of about 38,000 driven collections finds no misread.

But each round has paid for its fixes with new mechanism, and the source is visible. C2-5 (refusal classes) and C2-6 (the budget), plus the chain, the dispatch and the per-collection table, exist only because of OP-6.7, which is Domanda 7 a: a feature for an adapter that nobody owns and that can be shown only on the PC (D1 b). The W8 repair is the other Pi-only addition, and it is the one that produced C3-1.

I judge revision 3 ratifiable once C3-1..C3-3 are applied, with no further full review. If the owner or the coordinator wants to stop the growth, the cut that removes the most mechanism for the least loss is Domanda 7 b (drive the first joystick collection; count the others). That should be offered to him with its true cost, not "un po'", rather than adding further handling.
