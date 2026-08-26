# R0399 — `name` Removed; ADR-0020 Ratified

**Status:** FROZEN — **Date:** 2026-08-26.
**ADR-0020: RATIFIED by Francesco in writing, 2026-08-26.**

## 1. The choice

ADR-0020's independent Gate 2 review found the profile's `name` field
in breach of the release's own specification: it controlled nothing and
was read by nothing, under a rule saying a profile carries exactly what
it controls (§11.1 inversion, finding F-1).

Two repairs were available. R0398 applied the softer one — a carve-out
of exactly one field for Manifest §15.3's identity question. Francesco
chose the stricter one: **remove the field.**

He was right, and the review's own closing argument is why. The danger
it named was never `name` itself but **`name` as precedent** — a member
shipped under a rule requiring members to control something. A
carve-out, however tightly worded, is still something a later field can
point at. Nothing points at anything now.

Kickstart selection, memory geometry and chipset generation will each
arrive with a reasonable individual argument. Each now has to prove it
controls something, with no exception in the record to lean on.

## 2. §15.3 is still answered

Removing the field did not leave *"What real computer configuration did
this represent?"* unanswered. **The answer is which profile object a
machine points at** — `am_machine_profile_a500_pal` or
`am_machine_profile_a500_ntsc`, each named for the machine it describes.
Identity was never in the data; it was in the object.

That is what made removal available as a repair rather than a loss, and
it is recorded as spec **S-12** so a future release wanting a
human-readable name derives it from identity instead of storing it.

## 3. What changed

One field, its two initialisers, and one test's fixture. The profile is
now a single member.

Measured: both profiles **4 bytes, still `R`** (read-only). Removing the
field also retired review finding **F-11** entirely — the unexplained
bound of 24 and its host-silent NUL-truncation edge at exactly 24
characters are gone with the array.

`sizeof(am_machine_t)` is unchanged at 1,310,928: the machine holds a
pointer, not a copy. R0398's two static assertions still hold, on the
host and on the target toolchain.

## 4. Result

`verify`: **zero FAIL.** Bare-metal RPi4 image builds clean;
`kernel8.img` produced.

**ADR-0020 is ratified.** It was ratified after an independent review,
after its conditions were applied, and with the stricter of the two
repairs chosen — which is the order the project's own process asks for
and, at R0394, did not get.
