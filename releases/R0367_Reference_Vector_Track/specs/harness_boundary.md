# Specification — Harness Boundary

## Why this track is outside `verify`

`verify` is this project's mandatory gate: it must be runnable from a
clean checkout, on any developer's machine, with no network and no
external data. This track needs ~138 MB of third-party corpus that is
deliberately not committed. Making `verify` depend on it would make the
mandatory gate fail for reasons that have nothing to do with the code.

`am68k_vectors` therefore **builds** with the project and **runs**
manually. This is permanent, not a staging decision.

## Why the corpus is not committed

SingleStepTests/m68000 is a third-party artefact with its own upstream,
its own version and its own author. Vendoring 138 MB of it into this
repository would (a) make this repository appear to be the authority on
data it did not produce, and (b) freeze a snapshot whose provenance
would drift silently from upstream. `tools/fetch_vectors.sh` fetches it
on demand and decodes it with **the corpus repository's own
`decode.py`**, so the decode is upstream's, not a reimplementation of
upstream's that could disagree with it.

## Invariants

1. No file under `src/` or `include/` references this harness, the
   `--wrap` lever, or the corpus.
2. `am68k_vectors` is never added to `verify` or to any target `verify`
   depends on.
3. The `--wrap` link options belong to this target alone. In
   particular this harness and R0355's memfault harness never share a
   binary: both wrap the same six symbols and linking both would make
   which interposition wins a link-order accident.
