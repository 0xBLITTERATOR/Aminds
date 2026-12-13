# The ADR record and the two machines — scope index (R0502, 2026-09-29)

**Status: RATIFIED by Francesco 2026-10-02 as guidance, in one word ("REFERENCE_SCOPE.md: ratifica").** Under Manifest v2.1 (proposed the same day) the scanline machine keeps the Reference's bus loop whole, so every per-slot ADR carries over as code inside the bus process; this index's per-ADR reach remains the guide for what Denise's, Paula's output's and the HAL-side models' ADRs may change. *(Original header follows.)*

**Status (as proposed): PROPOSED to Francesco for ratification as one item.** It changes no
ADR's status: every ADR below stays exactly as ratified, **in force for the
Frozen Reference** (Manifest v2.0 §2.3.1), whose cycle-level rules they are
(§28.5, §31.4). What this index adds is one word per ADR: how far each one
reaches into the **scanline machine** Manifest v2.0 §17 defines, which is
guidance for the Scanline Skeleton milestone's own ADRs — not a decision
taken for them. Francesco ruled on 2026-09-29 that the record stands as it is;
Roadmap v2.0 §9B step (1) asks that the ADRs specifying per-slot behaviour be
disposed of as *Reference-only* or *superseded*: **none is superseded**, ten
are Reference-only, and the rest carry over whole or in their semantics.

Classes:

- **P — carried whole.** Platform, process, configuration, sources: binds
  both machines as written.
- **S — semantics carried, timing Reference-only.** The component's state,
  registers and behaviour carry over; its colour-clock or bus-slot timing is
  the Reference's and is replaced by §17.3's positions and per-line budgets.
- **R — Reference-only.** A per-clock mechanism or a per-clock optimisation
  that has no counterpart at the scanline.
- **—** closed before v2.0 (superseded or withdrawn).

| ADR | title (short) | class | note |
|---|---|---|---|
| 0001 | Language and build | P | |
| 0002 | Raspberry Pi 4 as reference target | P | |
| 0003 | Machine skeleton, four subsystems | S | the decomposition carries; per-clock coordination does not |
| 0004 | Deferred machine bus | S | |
| 0005 | CPU-to-memory direct call | — | superseded 2026-08-24 |
| 0006 | Instruction execution primitive | S | |
| 0007 | Opcode dispatch table | S | |
| 0008 | Bare-metal HAL boundary | P | |
| 0009 | Exception entry | S | |
| 0010 | Address error | S | |
| 0011 | Data-access alignment | S | |
| 0012 | Autovectored interrupt entry | S | the priority decode carries; the acknowledge's position is §17.3's |
| 0013 | The CCK master clock | R | the line is the unit of execution; CCK remains the unit of position (§17.2) |
| 0014 | Instruction timing exposure | S | cycle counts feed the 68000's per-line budget (§18.3) |
| 0015 | The timed bus path, grants | R | per-slot arbitration; the budget replaces it |
| 0016 | The historical address map | S | the map carries whole; ARBITRATED/FAST classes become budget classes |
| 0017 | Generic effective-address layer | S | |
| 0018 | Direct dispatch index | S | |
| 0019 | Side-effect ordering | — | withdrawn 2026-08-25 |
| 0020 | Machine profiles | P | |
| 0021 | Undecoded opcode → Illegal | S | |
| 0022 | The 8520 CIA pair | S | E-clock semantics carry; E-sync bus timing is ADR-0024's |
| 0023 | INTENA/INTREQ backbone | S | raises and acknowledges become positioned events (§17.3) |
| 0024 | E-synchronised CIA access | R | |
| 0025 | Agnus skeleton, beam, DMACON, VERTB | S | |
| 0026 | Bitplane DMA fetch engine | S | fetch slots carry as the fixed per-line schedule (exact, §17.6) |
| 0027 | The Copper | S | position-exact within the line by §17.3 |
| 0028 | Sprite DMA | S | |
| 0029 | Audio DMA | S | fixed slots exact; register writes seen at the barrier (§17.6) |
| 0030 | The grid anchor corrective | R | |
| 0031 | Disk DMA | S | |
| 0032 | Serial UART | S | |
| 0033 | Controller ports, potentiometers | S | |
| 0034 | Keyboard serial input, offload | P | |
| 0035 | The prefetch queue | S | queue state carries; its bus timing is Reference-only [Annotated by ADR-0035 A1 (R0586), RATIFIED 2026-12-12; placed 2026-12-12; FROZEN 2026-12-13 (R0586, his "a: congela e unisci (Recommended)"): "queue state carries" is now literal - the three members are in both trees; the barrier hash of them is machine-side only (ADR-0069 D2 unchanged: the members are hashed in group 2)] |
| 0036 | The Blitter | S | block-image semantics carry; slot stream, nasty rule are Reference-only; start position is §17.3's provisional choice |
| 0037 | Denise, playfield serializer | S | |
| 0038 | Denise, sprites | S | |
| 0039 | Denise, collisions | S | CLXDAT read-to-clear becomes a positioned write (§17.3) |
| 0040 | Interlace timing, LOF | S | |
| 0041 | Audio quiescence gate | R | |
| 0042 | Denise quiescence gate | R | |
| 0043 | Serial quiescence gate | R | |
| 0044 | HAL display sink | P | |
| 0045 | Paula audio output, filter (A1) | S | the DAC path and the filter carry; per-clock evaluation does not |
| 0046 | HAL audio sink | P | |
| 0047 | E1 evaluated, not adopted | R | |
| 0048 | Framebuffer copy off Core 0 | P | |
| 0049 | RGB565 framebuffer | P | |
| 0050 | Table-driven draw path | P | |
| 0051 | Table-driven collisions | P | the table; its per-clock use is Denise's |
| 0052 | The real-time governor | P | pacing per field carries; A2 refused |
| 0053 | Denise per-colour-clock hoists | R | |
| 0054 | The deferred Denise, quiet run | R | |
| 0055 | DF0 present and empty | P | |
| 0056 | Audio DMA delivery (PWM) | P | |
| 0057 | Image layout policy | P | |
| 0058 | Display fidelity mapping | P | |
| 0059 | SD storage path (A2, A3) | P | |
| 0060 | Sources and FatFs | P | |
| 0061 | The drive and the medium | S | medium and drive semantics carry; the per-CCK drive tick is Reference-only |
| 0062 | Aminds Fast edition | — | withdrawn 2026-09-29 |

**What is asked of Francesco:** to ratify this index as guidance — or to move
any row. A row moved from S to P, or from R to S, widens what the Scanline
Skeleton must carry unchanged; nothing here is implemented until that
milestone's own ADRs decide each mechanism in v2.0's terms.
