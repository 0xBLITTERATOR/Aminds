# R0468 — The boot-image check cannot tell a missing tool from a broken image

**OPENED 2026-09-17** under Manifest §28.3, by the session's own decision on a
residual whose trigger has fired repeatedly and whose repair no release has
adopted. Owner: the **Platform Output** track.

It is opened as a **release of its own**, not folded into anything: it changes
an acceptance instrument, it has its own failure mode, and the two releases
frozen the same day were opened for different objectives. Bundling an
instrument repair into a feature release is exactly what §28.3 forbids.

## The finding

`tools/check_rpi4_boot_image.sh` takes its three tools from the environment
with defaults and **never checks that they exist**:

```sh
OBJDUMP="${RPI4_OBJDUMP:-aarch64-none-elf-objdump}"
NM="${RPI4_NM:-${OBJDUMP%objdump}nm}"
READELF="${RPI4_READELF:-aarch64-none-elf-readelf}"
```

The file contains **zero** occurrences of `command -v`. On a host without the
cross toolchain on `PATH` two things follow, and the second is the dangerous
one:

1. `readelf` and `nm` produce nothing, so three checks report **FAILs that look
   like image defects** — an empty field read as a mismatch.
2. Clauses **pass vacuously** — the floating-point/SIMD check greps **empty
   `objdump` output** and finds no forbidden instruction, which is the check
   guarding against a trap on real hardware and precisely the one that cannot
   fail when the tool is missing.

*(Corrected at Gate 0, 2026-09-17, by measuring instead of reading: there is not
**one** vacuous pass but **eleven**, and the worst of them is not the
floating-point check. `nm` absent also makes *"the linked image has no undefined
symbols at all"* pass — and the libc loop's own comment **delegates its guarantee
to that check**, so the whole chain collapses from the top and a genuinely
unresolved `memset` is reported as "inlined away under LTO". The run also throws
away **23 source-level clauses that need no toolchain at all** and are computed
correctly before being buried under a meaningless non-zero exit. Full figures and
method: `docs/research_gate0.md` §1.)*

Found at R0461's Gate 3, 2026-09-12. Recorded with owner and trigger the same
day. **Four releases have run this script since — R0463 both ran and modified
it, and R0465, R0466 and R0467 each ran it through the Pi 4 `verify` — and the
repair went unmade.** The register row is explicit that the repair was small and
not R0461's under §6.5; what that produced was five days of nobody's.

## Why now, and with a worked example

R0466's Gate 5 obligation — the 14-mutation run of
`check_r0463_clauses_bite.sh` — needed the cross binutils. Two attempts on
2026-09-17 produced, between them, both halves of this defect from the outside:

- with no ELF and image given, the mutation harness printed
  `[SKIP] the boot-image clauses need the cross-built ELF and kernel8.img`;
- with `aarch64-linux-gnu-*` binutils substituted — not output-compatible — it
  read **`ELF entry point is '', expected 0x80000`** and then refused to go on:
  *"the unmutated copy FAILS the boot-image check — nothing below would mean
  anything."*

**One harness in this repository refuses to pass vacuously and the other cannot
tell the difference.** The empty entry point above is the exact shape of the
failure `check_rpi4_boot_image.sh` reports as an image defect, and the same
absence silently satisfies its floating-point check. The difference between the
two is about fifteen lines.

## What this release owes

- **Gate 0** is expected to be short: this is an instrument repair against a
  known, reproduced failure, not new architecture or new machine state. It must
  still answer one real question — whether a missing tool should make the script
  **fail loudly** or **skip explicitly**, and what each choice does to a CI
  invocation that has no toolchain at all.
- **The bar**, stated before the work: on a host with the cross toolchain absent
  the script must **not** report an image defect and must **not** report a pass;
  with it present the script's verdicts must be unchanged, byte for byte,
  against the image `verify` already accepts. The mutation harness
  (`releases/R0463_SD_Storage_Path/tests/host/check_r0463_clauses_bite.sh`) is
  the natural place to prove the new clause bites, since it already exercises
  this script's other clauses and already knows how to refuse a vacuous pass.
- **No ADR is expected.** If Gate 0 finds one is needed, it goes to Francesco
  before any code is written.

## Status

**OPEN. Gate 0 COMPLETE 2026-09-17** (`docs/research_gate0.md`). **Gate 1 CLOSED
the same day** (`specs/boot_image_check_tool_guard.md`). **Gate 3 DONE 2026-09-17** (`docs/gate3.md`), **and Gate 4's acceptance is
discharged with it** — this release has no board component, so its bar is the
eight host criteria, all eight measured and their outputs committed in
`docs/evidence/`. **FROZEN — Gate 5, 2026-09-17.**

**Definition of Done (§32), item by item.** *Functional:* the bar this release
opened with is met — with the toolchain absent the script reports neither an
image defect nor a pass, and with it present every verdict is unchanged byte for
byte. *Technical:* no clause's logic was touched, which A1's empty `diff` proves
rather than asserts; host `verify` reads **29,365 `[PASS]`, 0 `[FAIL]`**.
*Validation:* host-side only **by design, not by omission** — this release
changes an acceptance instrument and has no board component, so its bar is the
eight criteria, all eight measured, each run's output committed under
`docs/evidence/`. *Documentation:* this document, `docs/research_gate0.md`,
`specs/boot_image_check_tool_guard.md`, `docs/gate3.md`, and residual **R-TG1**
carrying an owner and a trigger in `PLATFORM_INPUT_MILESTONE_STATE.md`. **No ADR
was needed**, so there is no Gate 2 history to move out.

**What it cost the project:** one script, 484 → 553 lines, and nothing else —
no source file, no build option, no convention, no machine behaviour.

**What it bought:** eleven clauses that used to pass while proving nothing now
refuse to run, and the 23 source-level clauses that need no toolchain — which
the old script computed correctly and then buried under a meaningless non-zero
exit — are reported and usable. The check can now tell a missing tool from a
broken image, which is the sentence this release was opened to make true.

`tools/check_rpi4_boot_image.sh` goes from 484 to 553 lines: a guard before the
first verdict, and eight `if`/`fi` pairs placed **around** the tool-dependent
groups without re-indenting their bodies, so not one grep, awk field, threshold
or message changed. **A1 proves it**: with the tools present the output is byte
for byte what it was, `diff` empty. **A2–A5**: with all three tools gone the run
reads exit 1, **24 passes, three named failures, and not one of the eleven
vacuous passes**. **A6** closes the partition arithmetically — 40 baseline, 39 /
35 / 30 with one tool missing, 24 with all three, every group's passes accounted
for. **A7**: the harness now runs **15 mutations, 15 distinct failures**, and the
new one shows the guard bites. **A8**: host `verify` 29,365 / 0.

**Two defects of my own were found by the criteria themselves and are recorded
rather than tidied away.** A6 caught a first implementation whose "not
performed" list named all eight groups whatever was missing — announcing it had
skipped five checks it had just performed and printed passes for, which is this
release's own defect in the other direction. And the first A7 mutation matched
nothing, because perl's `\Q…\E` suppresses metacharacters but **not**
interpolation; the harness refused to credit it, which is exactly the guarantee
A7 was routed through that harness to obtain.

The specification is written against the script at commit `2dc4d00c`, not against
this document's prose: it enumerates the **eight tool-dependent clause groups by
line range** and the **nine source-only ones**, so Gate 3 implements rather than
re-derives. The guard goes in once, before any verdict is printed, in the shape
four scripts here already use; it names every missing tool **and the environment
variable that overrides it**, withholds only the groups whose tool is gone, lets
the 23 source-level clauses run, and exits non-zero.

**Two acceptance criteria carry the release.** **A1**: with the tools present the
output is **byte for byte** what it is today — which is what proves the repair
changed nothing it was not meant to. **A7**: the new clause is **shown to bite**,
by a mutation in `check_r0463_clauses_bite.sh` that fails unless an unguarded copy
misbehaves — without which this release would have added a guard that cannot
fail, the same defect in a new place.

**Recorded as a residual rather than fixed here (R-TG1):** this 484-line script
has now had **two** vacuity defects, the LTO one at R0435 and this one, and
**neither was found by the script itself**. A7's mutation is the first step
toward closing that, and it covers only the new clause.

Gate 0 answered the one question it was given — fail loudly or skip explicitly —
**on this repository's own precedent rather than on taste**: four scripts here
already refuse loudly when a required tool is absent
(`check_r0463_line_spelling.sh`, `check_storage_confinement.sh`,
`check_fatfs_call_sites.sh`, and `check_fatfs_vendoring.sh` which accumulates a
missing list). A skip would be worse here than anywhere else, because the clause
it would hide is the floating-point one.

**It also costs the build nothing.** The cross `verify` target passes all three
tools explicitly from the toolchain (`src/hal/rpi4/CMakeLists.txt:494-505`) and
cannot even be configured without it, so in the invocation that governs a release
the tools are present by construction and a guard can never make a passing build
fail.

**And it enlarged the finding by measuring it:** eleven vacuous passes rather
than one, the worst being the undefined-symbol check the libc loop delegates its
guarantee to; plus 23 source-level clauses that need no toolchain, computed
correctly today and then discarded behind a meaningless exit.

**No ADR is needed and no escalation applies** — nothing here touches ratified
text, a public surface, a convention or machine behaviour. If Gate 1 finds
otherwise it goes to Francesco before any code is written.
