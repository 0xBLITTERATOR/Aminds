# R0392 — Tests

No test added or changed. The change is to a host instrument that lives
outside `verify`, and it alters what the instrument reports rather than
what the model does.

The register is self-reporting by construction: it prints every run
with hit counts, and marks any entry that never fired.
