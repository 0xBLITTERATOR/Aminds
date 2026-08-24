# Bare-Metal Target Validation — Not Applicable

Host-side validation. The guest binary is, however, exactly the kind of
artifact a future bare-metal release would reuse: it needs no host
services beyond the TRAP #15 hostcall, and its correctness criterion is
the machine's own clock rather than anything host-provided. Bare-Metal
Target Validation on physical hardware is performed by Francesco alone.
