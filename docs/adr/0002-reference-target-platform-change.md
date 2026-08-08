# ADR-0002: Change of Reference Target Platform (Raspberry Pi 5 → Raspberry Pi 4)

**Status:** Proposed — pending Manifest revision (see Consequences)
**Release:** Pre-R0002 (Research phase)
**Date:** 2026-08-07

## Context

The Manifest (v1.1) names Raspberry Pi 5 (BCM2712) as AMinds' reference
ARM64 bare-metal platform. Two facts, discovered while researching
R0002, change the risk profile of that choice enough to warrant
revisiting it:

1. The project owner does not currently own a Raspberry Pi 5, or any
   Raspberry Pi.
2. Raspberry Pi 5's I/O (UART, GPIO, and effectively every peripheral
   needed for a first bare-metal "sign of life") is not directly
   memory-mapped for the ARM cores as on earlier Pi models. It sits
   behind the RP1 southbridge chip, which the BCM2712 reaches over an
   internal PCIe link. In practice this means a first bare-metal boot on
   Pi 5 may require bringing up a working PCIe link before anything as
   simple as a UART message can be produced — a substantially harder
   problem than "boot, initialize UART, print a string." Even
   experienced embedded developers report difficulty obtaining any
   serial output from a bare-metal Pi 5 in current (2024) public forum
   discussions.
3. Raspberry Pi 5's debug serial console is exposed on a dedicated debug
   port between the two HDMI ports, requiring a specific USB-to-serial
   debug cable — not the GPIO-header UART wiring used on earlier Pi
   models, which is what most existing bare-metal tutorials (and the
   project owner's general expectations) assume.
4. By contrast, Raspberry Pi 4 (BCM2711) exposes UART, GPIO, timers, the
   interrupt controller, DMA, I2C, SPI and PWM as classic, directly
   memory-mapped peripherals, documented in an official, freely
   downloadable datasheet published by Raspberry Pi Ltd itself (the
   "BCM2711 ARM Peripherals" datasheet). It also has a large, mature
   ecosystem of open-source bare-metal tutorials and reference operating
   systems written specifically for it.

Given the Roadmap's Human-Scale Increments policy (§10) and the
project's team composition (one non-expert human owner, one AI
Engineering Partner — Roadmap §3), a first hardware release that may
require bringing up PCIe before anything else works is not a
human-scale increment.

## Alternatives Considered

- **Keep Raspberry Pi 5 as the reference platform.** Rejected for now:
  the complexity described above is disproportionate for R0002's
  intended scope ("Platform Abstraction Foundation" — a minimal,
  observable first boot), and the owner does not yet own the hardware to
  even attempt it.
- **Use QEMU's ARM64 `virt` platform as the reference target.** Rejected
  as a *reference platform*: it would contradict the Manifest's Machine
  First / Dedicated Hardware Experience vision (§1.4, §3.4), which is
  specifically about a physical, dedicated machine, not a virtual one
  running on a development PC. It remains a legitimate *development aid*
  during Implementation, ahead of Bare-Metal Target Validation on real
  hardware — but that is a tooling choice, not a platform decision, and
  does not require an ADR.
- **Raspberry Pi 3 (BCM2837).** Considered: also well documented for
  bare-metal (in fact the platform most classic ARM64 bare-metal
  tutorials were originally written for) and inexpensive. Not chosen
  over the Pi 4 mainly because the Pi 4 is the more current, more
  available board, with an equally strong — arguably more actively
  maintained — documentation and tutorial ecosystem, and a closer
  generational relationship to the eventual Pi 5 portability target.
- **Raspberry Pi 4 Model B (BCM2711).** Chosen. See Decision.

## Decision

AMinds' reference ARM64 bare-metal platform changes from **Raspberry Pi
5** to **Raspberry Pi 4 Model B (BCM2711, quad-core Cortex-A72)**.

Raspberry Pi 5 is not removed from the project's architectural scope.
Under the ARM64 Platform Portability principle already established in
the Manifest (§13.6) and the Roadmap's deferred-portability decision
(§12), Raspberry Pi 5 becomes a strong candidate for the *first* future
ARM64 portability target once the HAL boundary has been proven on the
reference platform — its added complexity is exactly the kind of thing
that principle was written to accommodate later, not to solve on day
one.

## Consequences

- This is a change to a fundamental, named element of the Manifest
  (every section that names Raspberry Pi 5 as "the reference
  implementation" — at minimum §1.5, §1.6, §1.6.1, §1.8, §2.1, §2.8,
  §3.4, §13.2, §14.4, §17.2, §26, §37.4, and the Glossary), not an
  editorial correction. Per the Manifest's own Living Document
  Philosophy, a change of this kind requires deliberate human review and
  a recorded revision (Manifest → v1.2), not a silent edit.
- R0001 is unaffected: it never touched target hardware.
- R0002's eventual Release Document should name Raspberry Pi 4 wherever
  it would otherwise have named Raspberry Pi 5.
- The project owner will need to acquire a Raspberry Pi 4 Model B (and a
  standard GPIO-header USB-to-serial UART adapter, not a Pi 5 debug
  cable) before Bare-Metal Target Validation can happen.

## Future Implications

When AMinds' HAL is mature enough to attempt a second ARM64 platform
(per Manifest §13.6), Raspberry Pi 5 is the natural first candidate to
revisit — at that point its PCIe-attached I/O becomes a HAL
implementation problem for one specific platform, isolated from the
rest of the system, rather than a blocker for the entire project's
first release.
