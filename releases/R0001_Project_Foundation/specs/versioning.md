# Technical Specification — Versioning Conventions
Release: R0001_Project_Foundation

## Objective
Define how git branches, commits, tags and build artifacts are named and
versioned, consistently with the Release identifier convention already
fixed in the Manifest (§10.1: `RXXXX_ShortName`).

## Branching
- `main` always reflects the most recently frozen Release. It is never
  committed to directly.
- Each Release is developed on a branch named `release/RXXXX-shortname`
  (e.g. `release/r0001-project-foundation`), merged into `main` only at
  Gate 5 (Release Freeze).
- This single-branch-per-release model is deliberately simpler than a
  multi-branch git-flow setup: with a team of one human and one AI
  Engineering Partner, there is no concurrent work to isolate branches
  from, and a simpler model is fewer things to explain and get wrong.

## Commits
Commit messages follow the Conventional Commits format:

    <type>(<scope>): <subject>

    <body, optional>

    Refs: RXXXX

- `type` is one of: `feat`, `fix`, `docs`, `test`, `build`, `refactor`.
- `scope` names the affected module once modules exist (e.g. `cpu`,
  `mem`), or the affected area for R0001 (`repo`, `build`, `docs`).
- Every commit references the Release it belongs to, so history stays
  traceable per Manifest §30.8.

## Tags
- The commit that freezes a Release is tagged `r0001`, `r0002`, etc.
  (lowercase, matching the Release ID).
- Tags are never moved once created, mirroring the Manifest's Release
  Identifier Immutability rule (§10.1).

## Build/artifact versioning
- The `amcheck` placeholder (and every future build artifact) is
  intended to report a version string of the form
  `RXXXX+<short-git-hash>`, so any built artifact can be traced back to
  the exact Release and commit that produced it — required for Build and
  Artifact Reproducibility (Manifest §30.11). This is not yet wired into
  CMake in R0001; it is specified here so R0002 implements it
  consistently rather than improvising it.
