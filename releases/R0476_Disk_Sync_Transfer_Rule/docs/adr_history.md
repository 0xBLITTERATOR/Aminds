# ADR-0031 Amendment A2 — the drafting history

**Kept out of the ratified ADR deliberately.** The ADR states the decision; this
file states the road to it, so that the road is not lost and the decision is not
cluttered by it.

**One attempt, one blind independent Gate 2 review, six repairs.** The review's
verdict was **PASS WITH CONDITIONS**: it attacked the rule through the corpus,
the code, mutation testing and the full suite and could not break it, then broke
the record in six places. Every finding below was confirmed by reading the
sources, not by accepting the report.

## What the first attempt got wrong

### B-1 — the public contract still stated the repealed rule (blocking)

`include/aminds/am_chipset.h` carried, in the block documenting **the very
function A2 amends**, the sentence *"a matching word is a SYNC MARKER and is
never itself transferred while WORDSYNC is on"*.

**It also falsified two claims the release made about itself**: that *"no public
surface moves"*, and that the rule had been **swept** for — A2.4's own words were
*"found by sweeping for the rule rather than by remembering where it lived"*.
The sweep had covered `src/` and `tests/` and missed the header that defines the
contract. Under §11.1 an approved document outranks the implementation, so for
the length of one commit the repository's authority order pointed at the rule
that had just been repealed.

### B-2 — a misattributed citation (blocking, per Francesco's ruling of 2026-09-06)

The first attempt cited **AHRM node015B** for *"two `$4489` at words 2-3 of every
sector"*. **AHRM node015B is `7 / Collision Detection / How Collisions are
Determined`.**

The claim is real but lives in a **different manual with its own node
numbering**: RKM Devices Appendix C, *"two bytes of A1\* (\"standard sync byte\"
…) (MFM = $4489 each)"*. The bare node id had been copied out of `am_drive.c`'s
existing comments — where the project means the *Devices* manual, and where
R0462's own Gate 0 record correctly writes "RKRM node015B" — straight into an
AHRM-scoped table.

**The aggravating detail: the file had been downloaded and never opened.** It sat
in the research directory while a disposition was written beside its name. In a
release whose entire subject is reading a source correctly, that is the worst
available defect.

### B-3 — the Gate 0 sweep was chapter-scoped

The record dispositioned *"the disk chapter's neighbourhood"*. That is a
chapter-scope boundary, which `docs/guides/GATE0_RESEARCH_PROTOCOL.md` A-i
forbids as a substitute for a name-level sweep and A3 names as the mechanism
that swallowed R0409's six nodes.

It was not academic. The sweep had missed **node018C**, which carries the
strongest AHRM sentence available to this amendment: *"It can DMA an entire
track of **raw MFM data** into memory in a single disk revolution."* Also missed:
node0012, node0030, node0031, node0032, node0034, node016D and node018D.

### C-1 — an invented explanation, contradicted by the corpus

The first attempt explained Workbench's immunity as *"trackdisk.device reads a
sector at a time and never searches a buffer"*. **Invented (§6.4)** — and RKM
Devices Appendix C says the opposite of real trackdisk: *"The Amiga does a full
track read … The data buffer is examined … It can then search past the gap for
the next sync byte."*

The true reason was already **measured in this repository** and had simply not
been looked for: R0462's Gate 4 host run records *"ADKCON reads `$1100` all run —
WORDSYNC (bit 10) is never set"*.

### C-2 — a vacuous control reported as strong evidence

Criterion **D10** compared a Workbench boot before and after the change, found it
**bit-identical**, and the release presented that as *"the regression that would
matter most, since trackdisk.device is the other user of this path"*.

Kickstart never sets WORDSYNC, so it never enters the changed branch; `accepted`
is 1 before and after. **Bit-identity there is the expected output of a no-op.**

And the vacuum hid the real gap: **no test anywhere exercised a WORDSYNC-ON read
through the R0462 drive layer**, because `test_disk_drive.c` writes ADKCON with
bit 15 clear — which is a CLEAR, as its own comment says. The release's only
evidence for the amended path through a real drive was one demo on the host.

### C-3 — the gate's lifetime was stated wrongly

A2.2 said the gate opens *"once per arming"*. `dsk_synced` is deliberately **not**
cleared at arming, and is set at every match — even with WORDSYNC clear, even
while disarmed. **ADR-0061's register already carried this as S-1**, and
promoting the flag to *the gate* enlarges S-1's consequence rather than leaving
it where it was.

### C-4, C-5 and the minors

Four changed-or-unchanged observables were missing from the register (LENGTH and
DSKBLK timing, the ADR-0036 D6 slot observable, C-F1/C-F2 reachability, and the
explicitly-unchanged DSKBYTR/WORDEQUAL/DSKSYN). The ADR's own banner and
Decision 3 still taught the old reading, as did the test group banner. The
evidence was ranked with node0192 first and called a refutation *"needing no
interpretation"* when it supports the amendment by inference; node0194 was filed
as merely READ when it says *"enables synchronizing and **starting** of DMA"*.

## What the repair added

`group_d_read_wordsync` — a whole-track read with the gate in play, asserting
that **the first transferred word is itself a `$4489`** (the second of the pair)
and that every later mark reaches RAM unfiltered. **Three of its assertions fail
under the repealed rule**, proved by mutation with the tree restored afterwards.

Host `verify` **rc=0, 29,518 `[PASS]`, 0 `[FAIL]`** — the **+10** over the
pre-review 29,508 is exactly that test's own CHECKs. Cross rc=0, 884,372 bytes.

## What survived unchanged

**The rule.** The reviewer stated the strongest possible case for the old reading
— that "resync" might reset a bit counter and so suppress the word-complete latch
at every match — and then found three independent corpus statements against it,
none of which the first attempt had filed. The amendment is correct, and is
better evidenced after the review than the release first claimed.
