# Specification — The Destination Read

## S-1 — Which instructions read a memory destination they never use

**MOVE from SR, Scc and CLR do. MOVE does not.**

Architectural grounds: Table 8-6 and Table 8-12 give these instructions
a memory base of `8(1/1)+`, and Table 8-1 states that an effective
address time *"includes fetching any extension words, computing the
address, and fetching the memory operand."* The second read in the
composed cell is that fetch.

The value read is **discarded**. Only the bus cycle is real — and on an
Amiga a read of a write-only custom register is a chipset event, which
is why this is corrected before the Custom Chipset milestone rather than
after it.

## S-2 — `ea_write`'s parameter is a parameter, not a default

`read_destination_first` is passed explicitly at every call site. It is
**not** the layer's default behaviour, because the evidence names which
instructions do this and MOVE is measurably not among them.

A future instruction added through the layer must decide this
deliberately and cite its evidence. Copying a neighbouring call site is
not deciding.

## S-3 — Published counts and performed counts must agree

Normative, and the general form of what X-P14 was.

A published `am_cpu_timing_cell_t` states `n` clocks, `r` reads and `w`
writes. **The handler must perform exactly `r` reads and `w` writes.**
A cell claiming a bus cycle the handler does not carry out is a defect
whether or not any test notices, because ADR-0014 exists so that an
outside observer can read this model's own claim about its bus
behaviour.

`tests/machine/test_cpu_timing_access_count.c` is where that agreement
is checked. A deviation recorded there is a debt, not a licence.
