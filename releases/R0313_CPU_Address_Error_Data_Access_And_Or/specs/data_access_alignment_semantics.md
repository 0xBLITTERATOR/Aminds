# R0313 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0313 introduces no new primitives. It applies R0311's own four
wrapper functions and the uniform conversion pattern to 91 more call
sites, across AND's and OR's own entire memory-form family. See
R0311's own `specs/data_access_alignment_semantics.md` for the
wrapper functions' full signatures, and R0312's own equivalent file
for the DI/PCDI extension-word-vs-computed-address distinction - both
unchanged and directly applicable here.

## Identical shape to ADD/SUB, different CCR formula

AND's and OR's own memory-form handlers (`handle_and_w_ai_dn`,
`handle_or_l_dn_ai`, etc.) have the exact same read/read-modify-write
structure R0312's own ADD/SUB conversion already proved: a single
`am_memory_read{16,32}` for the `ea->Dn` direction, a read followed by
a write at the SAME address for the `Dn->ea` direction. The only
difference from ADD/SUB is the CCR computation after the memory
access completes (AND/OR unconditionally clear V and C rather than
computing them from carry/overflow), which the wrapper conversion
does not touch at all - the script's own pattern-matching operates
purely on the `am_memory_*` call + its `if (status != AM_OK)` guard,
never on the surrounding arithmetic or flag logic.

## The pre-existing `handle_and_w_pcdi_dn` gap

The conversion script found 45 AND call sites (not the 46 a fully
symmetric 9-source-mode family would produce) because `handle_and_w_
pcdi_dn` does not exist in the codebase - AND.W's own PC-relative-
with-displacement source form was never implemented, a gap unrelated
to R0311/R0312/R0313's own wrapper campaign. This Release does not
add the missing handler (out of scope for a data-access-alignment
rollout), and records the gap here rather than silently working
around it.
