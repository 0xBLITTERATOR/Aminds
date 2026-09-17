# R0468 — Gate 0: what a missing tool actually does, measured

**2026-09-17.** Model and effort: Opus, as configured for this session; no
subagent was used — this is a 484-line shell script and one CMake target, and
the whole question is answerable by reading them and running the script.

The release document asked Gate 0 one question: **should a missing tool make
the script fail loudly or skip explicitly, and what does each choice do to a CI
invocation with no toolchain at all?** It is answered below, on the repository's
own precedent rather than on taste — and the measurement along the way found the
defect is **materially larger than the register row that opened it said**.

---

## 1. The finding, measured rather than read

The register row said *"three FAILs that look like image defects, and one
vacuous pass"*. That was written from reading. Run instead, with all three tools
pointed at nonexistent binaries and a real ELF and image supplied:

```sh
RPI4_OBJDUMP=/nonexistent-objdump RPI4_NM=/nonexistent-nm \
RPI4_READELF=/nonexistent-readelf \
bash tools/check_rpi4_boot_image.sh build-rpi4-kickstart/aminds_rpi4_boot.elf \
                                    build-rpi4-kickstart/kernel8.img
```

**exit=1, 35 `[PASS]`, 4 `[FAIL]`.** Of those 35 passes, **eleven are vacuous**:

| # | the clause that passed with no tool | why it is vacuous |
|---|---|---|
| 1 | no floating-point/SIMD instructions in disassembly | empty `objdump` output greps to nothing (`:50-59`) |
| 2 | **the linked image has no undefined symbols at all** | `nm -u` produces nothing, so the count is 0 (`:125-132`) |
| 3–7 | `memset` / `memcpy` / `snprintf` / `memcmp` / `strchr` **inlined away under LTO** | neither `nm` branch matches, so control falls to the `else` that means *inlined* (`:147-156`) |
| 8–11 | `memset` / `memcpy` / `memcmp` / `strchr` **does not call itself** | empty `objdump` output matches no `bl` (`:159-167`) |

**Clause 2 is the serious one, and it is why the count is eleven rather than
one.** The libc loop delegates its guarantee to it explicitly, in its own
comment: *"the guarantee this loop exists for — a `-nostdlib` link must not
leave any of them UNRESOLVED — is already given by the 'no undefined symbols at
all' check above, which runs first and fails on a genuinely missing memset."*
With `nm` absent that check passes vacuously, so **the delegation chain collapses
from the top**: the trusted check and the five that lean on it all report success
while proving nothing. A genuinely unresolved `memset` — the exact failure the
design says is caught — would be reported as *inlined away under LTO*.

The remaining 24 passes are real: `kernel8.img is 876852 bytes` uses `wc -c`, and
the other 23 are source-level clauses that need no binutils at all.

The 4 failures are the loud half: the ELF entry point, `.bss` bounds,
`_stack_top`, and the eleven storage entry points — each reported as though the
**image** were defective.

## 2. The two families, which is what makes a repair possible

Reading the script through, its clauses divide cleanly:

- **Tool-dependent (7 clause groups):** entry point (`READELF`); FP/SIMD and the
  self-call loop (`OBJDUMP`); `.bss` size and alignment, `_stack_top`, undefined
  symbols, the libc resolution loop, and the eleven storage/block-device entry
  points (`NM`).
- **Source-only (9 clause groups, 23 passes):** the audio drain never prints; the
  three DMA-path files never print, never call the mailbox, never call storage;
  the EMMC2 block device never prints; the storage stage's wiring (five
  properties); `am_fb_rpi4_flip`'s clean order; the instrument window (four
  properties); the embedded guest image's two hashes. **None of these needs a
  cross toolchain.** Today they are computed correctly and then buried under a
  non-zero exit whose causes are meaningless.

## 3. What the real invocation does — and why this costs the build nothing

`src/hal/rpi4/CMakeLists.txt:494-505` runs the script from the cross `verify`
target and **passes all three tools explicitly**:

```cmake
COMMAND ${CMAKE_COMMAND} -E env
        RPI4_OBJDUMP=${CMAKE_OBJDUMP}
        RPI4_READELF=${RPI4_READELF}
        RPI4_NM=${RPI4_TOOLCHAIN_BIN}/aarch64-none-elf-nm
        bash .../tools/check_rpi4_boot_image.sh ...
```

That target exists only inside the cross build, which cannot be configured at all
without the toolchain. **So in the one invocation that governs a release, the
tools are present by construction**, and a guard can never make a passing build
fail. The absent-tool case arises exactly three ways: a hand invocation, a CI job
without the toolchain, and — as happened on 2026-09-17 — a harness running the
script on a host that has no cross binutils.

## 4. The answer, on this repository's own precedent

The question does not need a new policy, because **four scripts here have
already answered it**:

| script | what it does |
|---|---|
| `tools/check_r0463_line_spelling.sh:60` | `command -v "${t}" … \|\| fail "required tool '${t}' not found - refusing to …"` |
| `tests/check_storage_confinement.sh:23` | `… \|\| { echo "  [FAIL] required tool '${t}' not found"; exit … }` |
| `tests/check_fatfs_call_sites.sh:58` | the same shape |
| `tests/check_fatfs_vendoring.sh:41` | accumulates a `MISSING` list and reports it |

**The house answer is: refuse, loudly, naming the tool.** A skip would be worse
here than anywhere else in the repository, because the clause a skip would hide
is the floating-point one, which guards against a trap on real hardware — and
because this script's exit status is what the cross `verify` reports.

**The design Gate 1 will specify**, stated here so the bar can be written against
it:

1. Check the three tools **once, up front**, with `command -v`, before any clause
   runs — the shape `check_r0463_line_spelling.sh` already uses.
2. If any is missing: print one `[FAIL]` per missing tool, **naming the tool and
   the environment variable that overrides it** (`RPI4_OBJDUMP`, `RPI4_NM`,
   `RPI4_READELF`), and **refuse to run the tool-dependent clauses at all**
   rather than let them produce eleven meaningless passes.
3. **Still run the 23 source-level clauses**, because they are valid without any
   toolchain and throwing them away is the second half of today's defect. They
   report as they do now.
4. Exit non-zero. A run that could not evaluate the FP/SIMD guarantee has not
   established it, and must not look as though it had.

## 5. Two things that are NOT this release's, recorded so they are not conflated

- **The LTO vacuity is a different defect, already repaired.**
  `src/hal/rpi4/CMakeLists.txt:74` records that `-flto` *"makes three of
  check_rpi4_boot_image.sh's symbol checks vacuous by inlining, which that script
  now handles (R0435 D3)"*. That is inlining, not tool absence; the `else` branch
  R0435 added is correct for its own case and is precisely what makes the
  tool-absent case report *inlined away*. **The repair must not weaken R0435's
  branch** — with the tools present its behaviour stays byte for byte what it is
  today, which is the bar's second half.
- **This script has therefore had a vacuity defect before**, found the same way:
  by something outside it changing. That is worth one sentence in the release
  document, not a scope extension.

## 6. What Gate 0 concludes

- **No ADR is needed.** Nothing here touches ratified text, a public surface, a
  convention or machine behaviour: it is an acceptance instrument that fails to
  say what it knows. The question Gate 0 was opened with is answered by four
  existing precedents in the same repository.
- **No new architecture, no new machine state** — so no escalation under the Gate
  Model Policy.
- **The bar in the release document stands and is now measurable**: with the
  toolchain absent the script reports neither an image defect nor a pass; with it
  present every verdict is unchanged byte for byte. The second half is checkable
  by running the script before and after against the same ELF and image and
  diffing the output; the first by the run in §1 above, which must then produce
  three named tool failures and the 23 source-level results.
