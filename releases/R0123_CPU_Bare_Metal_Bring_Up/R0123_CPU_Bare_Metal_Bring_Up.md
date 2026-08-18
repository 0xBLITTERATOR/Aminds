# Release R0123
## CPU Bare-Metal Bring-Up

**Release ID:** R0123
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on
Debian ARM64; Bare-Metal Target Validation confirmed PASS by Francesco
on the physical Raspberry Pi 4 Model B Rev. 1.5 — banner and TX+RX echo
both observed over PL011 UART0. The project's first-ever real-hardware
validation. See `target/validation_report_template.md`.)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0123 boots the Raspberry Pi 4 reference hardware to a known state and
proves the PL011 UART0 serial port works in both directions — the exact
"boot, initialize UART, print a string" milestone ADR-0002 named as the
reason Raspberry Pi 4 was chosen as the reference platform in the first
place. This is the first Release in the project's history to run any
code on physical hardware, or to introduce any platform-specific code
at all.

Triggered directly by Francesco: his Raspberry Pi 4 Model B Rev. 1.5
(1GB RAM) has physically arrived and been tested, and he requested a
Release dedicated exclusively to this bring-up, with initial debug/test
output over PL011 UART0, before any further CPU Architecture `<ea>`
work (SUB's own addressing-mode surface reached 100% completion at
R0122 immediately prior — see `CPU_MILESTONE_STATE.md`). Reaching real
target hardware is the named stop condition in the CPU Architecture
milestone's own COMPREHENSIVE AUTONOMY grant, so this Release is
planned and executed with direct, explicit confirmation from Francesco
at each open architectural decision, not autonomously.

---

# 2. Architectural Rationale

This is the first Release to introduce platform-specific code
(R0001-R0122 are all purely host-side; R0002's own Release Document
explicitly excluded "Raspberry Pi 4 boot code... `kernel8.img`...
firmware configuration, target UART/exception-vector setup" from its
own scope). The Manifest (Sec 14.4) requires all such code confined to
a Hardware Abstraction Layer boundary. **A new ADR was required** — see
Section 12 and `docs/README.md` — establishing `src/hal/rpi4/` as that
boundary, while deliberately deferring the full abstract HAL interface
(host-side mock + target-side real implementation duality) since no
component of the emulation core has a real reason to call one yet,
mirroring ADR-0004's own reasoning for deferring the Machine Bus.

Three scope decisions were confirmed directly with Francesco before any
code was written:

1. **Release numbering**: R0123, continuing the CPU Architecture
   milestone's own sequence (rather than opening a separate, unnumbered
   phase) — the SUB→CMP/AND/OR/EOR `<ea>` sequence resumes at R0124
   once this Release reaches Gate 5.
2. **Observable Result scope**: TX **and** RX (echo), not TX-only —
   proving the serial channel works in both directions in one
   Human-Scale Increment (Roadmap Sec 10), rather than splitting it
   into two Releases.
3. **Toolchain**: the Arm GNU Toolchain (`aarch64-none-elf-gcc` 15.2.1),
   confirmed present on Francesco's own machine at
   `~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/`
   and used directly by `tools/rpi4-baremetal.toolchain.cmake`.

The boot sequence (load address `0x80000`, core-parking via `MPIDR_EL1`)
and the PL011 UART0 register map/initialization sequence are derived
from the official BCM2711 peripherals datasheet and independently
cross-checked sources — full derivation in `specs/boot_sequence.md` and
`specs/uart0_pl011_driver.md`. The GPIO pull-up/down control mechanism
is genuinely BCM2711-specific (a direct 2-bit-per-pin register,
replacing the clocked GPPUD/GPPUDCLK0 sequence every earlier Pi model
used) and was independently re-verified rather than assumed to transfer
from an older Pi's own bare-metal tutorial.

---

# 3. Engineering Goal

Produce a `kernel8.img` that: boots on the Raspberry Pi 4 Model B Rev.
1.5 reference hardware, initializes PL011 UART0 (GPIO14/15, 115200
8N1), prints a banner, and echoes every character typed back to the
terminal — with a fully independent, host-side-buildable and
host-side-statically-checkable cross-compilation path that leaves the
existing 8073-check native `verify` pipeline completely unaffected.

---

# 4. Scope

### Included

- `docs/adr/0008-bare-metal-bootstrap-hal-boundary.md` — new ADR
- `src/hal/rpi4/` — `boot.S`, `link.ld`, `uart0.h`/`uart0.c`, `main.c`,
  `config.txt`, `CMakeLists.txt` (independent bare-metal build)
- `tools/rpi4-baremetal.toolchain.cmake` — CMake toolchain file
- `tools/check_rpi4_boot_image.sh` — Host-Side Automated Validation
  (static ELF/objdump checks)
- `tests/check_no_dynamic_allocation.sh` extended to also scan
  `src/hal/`
- Bare-Metal Target Validation — for the first time, actually performed
  (by Francesco; see Section 11)

### Excluded

- Any connection between `src/hal/rpi4/` and `aminds_machine` / the
  emulation core (`am_cpu_t`, `am_memory_t`, `am_machine_t`) — this
  Release is pure platform bring-up, nothing else
- The full abstract HAL interface (host-side mock + target-side real
  implementation) — deferred per ADR-0008
- Dropping to EL1, MMU configuration, `CPACR_EL1`/floating-point
  enablement, interrupts, DMA, multi-core use of cores 1-3
- Any change to `am_machine.c`, `am_machine.h`, `am_status.h`,
  `am_memory.h`/`.c`, `am_cpu.h`/`.c`, any `tests/machine/*.c` file, or
  the root `CMakeLists.txt` — zero diff, verified
- Continuation of the SUB→CMP/AND/OR/EOR `<ea>` sequence (resumes at
  R0124, after this Release reaches Gate 5)
- Raspberry Pi 5 / ARM64 platform portability work of any kind

---

# 5. Dependencies

ADR-0002 (Reference Target Platform Change) — named "boot, initialize
UART, print a string" as the canonical first bring-up goal for exactly
this hardware, and confirmed GPIO-header UART wiring (not a dedicated
debug cable) applies to the Pi 4. ADR-0004 (Deferred Machine Bus) — the
precedent ADR-0008 mirrors for deferring the full HAL interface.
R0002's own Release Document — explicitly deferred all of this
Release's own scope to "whenever hardware became available."

---

# 6. Inputs

- Aminds Development Manifest v1.3 (Sec 4.6 "No Magic," Sec 14.4 "Bare-
  Metal HAL Boundaries")
- Aminds Strategic Roadmap v1.3 (Sec 6, Sec 10 "Incremental Progress"/
  "Human-Scale Increments")
- ADR-0002, ADR-0004
- The official "BCM2711 ARM Peripherals" datasheet (Raspberry Pi Ltd)
- The Linux kernel's own `pinctrl-bcm2835` driver source (BCM2711 pull
  control) and boot log (`ttyAMA0 at MMIO 0xfe201000`)
- ARM's own PL011 Technical Reference Manual register/behavior
  conventions (the IBRD/FBRD-latched-on-LCRH-write rule specifically)
- The `rpi4-osdev` tutorial series (GPIO ALT-function cross-check only,
  not a code donor — same secondary-cross-check-only posture this
  project already applies to Musashi/Emu68)

---

# 7. Outputs

- A working `kernel8.img`, cross-built and statically verified
  host-side (entry point `0x80000`, no floating-point/SIMD
  instructions, sane image size)
- `docs/adr/0008-bare-metal-bootstrap-hal-boundary.md`, establishing
  `src/hal/rpi4/` as the project's first real HAL boundary
- First-ever Bare-Metal Target Validation report with real hands-on
  content (pending Francesco's own execution — see Section 11)
- `CPU_MILESTONE_STATE.md` updated to record that the milestone's own
  named stop condition ("an actual bare-metal Raspberry Pi 4 validation
  step is reached") has now genuinely occurred

---

# 8. Deliverables

```
docs/adr/
    0008-bare-metal-bootstrap-hal-boundary.md

src/hal/rpi4/
    boot.S
    link.ld
    uart0.h
    uart0.c
    main.c
    config.txt
    CMakeLists.txt

tools/
    rpi4-baremetal.toolchain.cmake
    check_rpi4_boot_image.sh

tests/
    check_no_dynamic_allocation.sh   (extended to also scan src/hal/)
```

No new ADR beyond ADR-0008. No changes to `am_machine.c`,
`am_machine.h`, `am_status.h`, `am_memory.h`/`.c`, `am_cpu.h`/`.c`, any
`tests/machine/*.c` file, or the root `CMakeLists.txt`.

---

# 9. Acceptance Criteria

R0123 is considered complete when:

- `cmake --build build-rpi4 --target verify` succeeds: clean
  cross-build plus all three static checks (entry point `0x80000`, no
  floating-point/SIMD instructions, sane `kernel8.img` size) PASS;
- disassembly sanity-check confirms core-parking logic, correct
  `_stack_top`/`__bss_start`/`__bss_end` placement, and `kernel_main` is
  reached (Section 11's own Host-Side layer);
- the existing host-side `cmake --build build --target verify` still
  passes all 8073 pre-existing checks unchanged, including the extended
  dynamic-allocation check now also covering `src/hal/`;
- `git diff` on the root `CMakeLists.txt` and every `src/machine/`/
  `tests/machine/*.c` file is empty;
- **Bare-Metal Target Validation, performed by Francesco directly**
  (Roadmap Sec 6), confirms: the banner text appears over PL011 UART0
  at 115200 8N1 within a second or two of power-on, and typed
  characters echo back correctly — recorded in
  `target/validation_report_template.md`.

**All criteria met, including the last one — see
`target/validation_report_template.md`: PASS, confirmed by Francesco on
2026-08-18.**

---

# 10. Observable Result

Connected via a USB-to-TTL 3.3V adapter to GPIO14 (TXD0)/GPIO15
(RXD0)/GND at 115200 8N1, powering on the Pi 4 with this Release's own
`kernel8.img` and `config.txt` on the SD card produces:

```

Aminds R0123 - Raspberry Pi 4 Bare-Metal Bring-Up
PL011 UART0 (GPIO14/15, 115200 8N1) is alive.
Type a character to see it echoed back:
```

— followed by each typed character being echoed back immediately.

---

# 11. Validation

- **Host-Side Automated Validation:** Complete — see
  `host/validation_report_template.md`. Clean cross-build, all three
  static checks PASS, disassembly sanity-checked, full pre-existing
  8073-check native suite unaffected.
- **Bare-Metal Target Validation:** **PASS — the first successful
  Bare-Metal Target Validation in this project's history.** Performed
  by Francesco directly on the physical Raspberry Pi 4 Model B Rev.
  1.5, per Roadmap Sec 6. Banner text appeared over PL011 UART0 at
  115200 8N1 on power-on, and typed characters echoed back correctly —
  both directions of the serial channel confirmed working on real
  hardware. Full report in `target/validation_report_template.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (three open architectural questions
  confirmed directly with Francesco: release numbering/framing, UART
  TX+RX observable-result scope, toolchain identity)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (**new ADR required** — ADR-0008, the
  first since ADR-0007/R0007, and the first architectural decision of
  any kind since R0006 — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side complete; Bare-Metal Target
  **PASS** — the first Release in this project's history where this
  layer was actually applicable, and the first time it has ever
  passed)
- Gate 5 — Release Freeze — **complete**

---

# 13. Freeze Conditions

As R0001-R0122, **plus**: this Release additionally required
`target/validation_report_template.md` filled in by Francesco with a
recorded PASS result before the freeze commit could be made. This is a
categorically different freeze condition than any prior Release in the
CPU Architecture milestone has had, since none of them had an
applicable Target-Side layer at all. **Satisfied 2026-08-18.**

---

# 14. Out of Scope

Connecting `src/hal/rpi4/` to `aminds_machine`. The full abstract HAL
interface (deferred, ADR-0008). Dropping to EL1, MMU, `CPACR_EL1`/FP
enablement, interrupts, DMA, multi-core use. Any change to
`am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*`/`am_cpu.*`/
any `tests/machine/*.c` file/the root `CMakeLists.txt`. Continuation of
the SUB→CMP/AND/OR/EOR `<ea>` sequence. Raspberry Pi 5 / ARM64
portability.

---

# 15. Next Release

Not prescribed by this document. Once R0123 reaches Gate 5 (Target-Side
validation confirmed PASS), the CPU Architecture milestone's own
COMPREHENSIVE AUTONOMY grant resumes and the SUB→CMP/AND/OR/EOR `<ea>`
sequence continues at R0124, per `CPU_MILESTONE_STATE.md`'s own
pre-existing "Next Atomic Action" (opening Gate 0 for the next
mnemonic's own `<ea>` support). Future HAL work — display, audio,
input, timers, storage — is not scheduled by this Release; per
ADR-0008, it begins whenever a real emulation-core consumer needs it.

---

# 16. Release Directory Structure

```
releases/
└── R0123_CPU_Bare_Metal_Bring_Up/
    ├── R0123_CPU_Bare_Metal_Bring_Up.md   (this document)
    ├── specs/
    │   ├── boot_sequence.md
    │   ├── uart0_pl011_driver.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/
    │   └── README.md
    ├── host/
    │   └── validation_report_template.md
    ├── target/
    │   └── validation_report_template.md
    ├── docs/
    │   └── README.md
    └── src/
        └── README.md
```
