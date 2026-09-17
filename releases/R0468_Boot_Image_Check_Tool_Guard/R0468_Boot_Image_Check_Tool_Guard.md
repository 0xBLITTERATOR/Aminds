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
2. The floating-point/SIMD check greps **empty `objdump` output** and finds no
   forbidden instruction, so it **passes vacuously**. That is the check which
   guards against a trap on real hardware, and it is precisely the one that
   cannot fail when the tool is missing.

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

**OPEN. Gate 0 not started.**
