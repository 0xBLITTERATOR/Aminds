# R0367 — Tests

This release adds no test to `verify`; it adds a comparison harness
that runs outside it (see `specs/harness_boundary.md`).

## Running it

```sh
tools/fetch_vectors.sh vectors            # ~138 MB, one time
cmake --build build --target am68k_vectors
python3 tools/vecflat.py vectors/v1/ADD.l.json | ./build/am68k_vectors
```

`vecflat.py` flattens a decoded case file into one line per case so the
runner parses no JSON — deliberate: a JSON parser in the runner would
be a second place for a bug to hide between the corpus and the
comparison.

## Reading the output

Five tallies, then the exception line. **The exception line is part of
the result, not a footnote** (`specs/vector_track_method.md`, S-5): the
agreement figure is over non-exception cases only, and quoting it
without the exclusion count misreports it.

## What `verify` still owns

Everything it owned before. This release changed no machine code, so
the existing suites remain the authority on the machine's own address
map, its timed bus path and its exception behavior — none of which this
harness exercises, since it replaces the map with flat memory.
