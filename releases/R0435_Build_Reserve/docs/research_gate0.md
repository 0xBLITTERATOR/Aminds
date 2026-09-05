# R0435 (Build reserve — RTF-2) — Gate 0 record

**Status:** COMPLETE 2026-09-05. **Milestone:** Real-Time Fidelity
Recovery, RTF-2 (the build reserve). **Vehicle:** a build-configuration
release — it changes the bare-metal image's compiler flags and nothing
in `src/machine/`. **No new ADR** (the approved milestone proposal:
RTF-2's Gate 2 is a review of the §30.11 reproducibility record; the
decision to spend the one-shot reserve is Francesco's, given
2026-09-05, `research/RealTime_Fidelity_Recovery/attribution.md` §12).
**Model in force:** the session model; no project pin.

## What the reserve is, and the evidence for spending it

R0374 §8 registered two held levers — `-O3` over `-O2` and
`-mcpu=cortex-a72` over the generic baseline — "what the project has in
hand if the chipset consumes more than expected." Roadmap v1.4 recorded
them as a one-shot reserve. The Real-Time Fidelity Research measured,
on the reference target (the frozen R0375 method, Francesco's captures):

- **The machine is instruction-bound** (session 3: IPC 2.16, branch
  misprediction 0.83%, L1D/L1I/L2 and TLB refills at the noise floor) —
  the cost class under which `-O3` and LTO pay, and the hot/cold struct
  split does not.
- **The busy machine is below real time unspent** (session 4: 46.841 s,
  0.81×) — an open §4.5.1 violation.
- **The reserve, plus LTO, recovers it above the criterion** (session 5:
  `-O3 -mcpu=cortex-a72 -flto`, 29.126 s, 216 ns/CCK, **1.30×** — above
  the 1.25× declared criterion; −37.8%, larger than the idle −24%
  because the busy machine is more instruction-bound), **with the output
  byte-identical to `busy68k.golden`** (bit-exactness held).

The flag set adopted is therefore the session-5 set: **`-O3
-mcpu=cortex-a72 -flto`**. `-flto` was not part of R0374's registered
two but is the lever an instruction-bound, component-isolated build most
rewards (it inlines the per-CCK path across translation units); it is
adopted on the same measured basis.

## The one engineering question this release must answer

**LTO makes three of the fourteen bare-metal build-time checks vacuous.**
`tools/check_rpi4_boot_image.sh` asserts, per symbol, that `memset`,
`memcpy` and `snprintf` each resolve to a local `T`/`t` definition in
`src/hal/rpi4` (a `-nostdlib` link cannot import them). Under `-flto`
the compiler inlines these into their callers and they lose their
standalone symbols, so `nm` finds no `T memset` and the check FAILs
(11/14 in the session-5 image build). The check's INTENT is unmet only
in letter: what it guards against is an UNRESOLVED reference a
`-nostdlib` link cannot satisfy, and the check immediately above it —
"the linked image has no undefined symbols at all" — already guarantees
that. Under LTO the per-symbol test is the wrong instrument and the
no-undefined-symbols test is the right one.

**Re-basing (the release's substantive change):** the three per-symbol
checks become tolerant of inlining — a symbol that is neither a local
`T`/`t` definition NOR an undefined reference has been inlined away, and
is a PASS, because the no-undefined-symbols check (which runs first and
would fail on a genuinely missing memset) is the real guarantee. The
"memset/memcpy does not call itself" checks are kept unchanged (they
still apply to whatever code remains). This restores 14/14 under LTO
without weakening the guarantee: a real unresolved `memset` still fails
the no-undefined check.

## Ground truth and dependency analysis

Manifest §30.11 (build and artifact reproducibility): the flag set and
the `-mcpu=cortex-a72` binding are a documented artifact property; the
image is bound to the A72 (a Pi 5 / Cortex-A76 would need its own flag —
Roadmap §12's platform boundary made visible in the build). §6.5: the
change is confined to `src/hal/rpi4/CMakeLists.txt` and
`tools/check_rpi4_boot_image.sh`; `src/machine/` is untouched (the host
`verify` and all host suites keep `-O2`/Debug and are unaffected).
Bit-exactness is the acceptance floor (§ session 5: the golden held).
Model policy: a build-config release, Sonnet/the session model; no
escalation.

## What the release must do

D1 the flag change in the HAL build; D2 the §30.11 declaration; D3 the
LTO check re-basing; D4 obligations (the cross build green at 14/14; the
image boots and runs the guest — already measured, session 5, 1.30×,
golden byte-identical, which is the bare-metal validation; the host
`verify` unchanged; `guest.c`'s "built -O2" configuration string
corrected to reflect the flags, or derived — R0363's rule that a
performance line must not lie about its build).
