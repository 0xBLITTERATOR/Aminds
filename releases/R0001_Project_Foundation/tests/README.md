# R0001 — Test Assets

R0001 does not introduce release-specific test code. It relies entirely
on the repository-wide verification tooling defined by this Release's
own Technical Specifications:

- `tests/verify_repository.sh` (repository root) — repository integrity
  and deterministic-build checks. See `../specs/build_system.md` for
  what it verifies and why.

Future Releases that add release-specific tests (e.g. CPU instruction
tests in a later Release) will document them here, following the same
pattern, without duplicating the shared tooling at the repository root.
