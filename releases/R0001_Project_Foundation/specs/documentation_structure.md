# Technical Specification — Documentation Structure
Release: R0001_Project_Foundation

## Objective
Define what kind of knowledge goes where, so documentation does not
accumulate as an undifferentiated pile, and so both the human owner and
the AI Engineering Partner know where to look for — and where to write —
a given piece of information.

## Categories

### Repository-wide (`docs/`)
Knowledge that outlives any single Release.
- `docs/adr/` — Architectural Decision Records (Manifest §7.5). One file
  per decision, numbered sequentially, never edited after acceptance
  (superseded by a new ADR instead, per normal ADR practice).
- `docs/guides/` — Human-facing how-to documentation, such as
  `build-and-verify.md`. Written in plain language, assuming no prior
  embedded or C experience, per Roadmap §3.

### Per-Release (`releases/RXXXX_ShortName/`)
Knowledge specific to one engineering increment, per Manifest §30.
- The Release Document itself (objective, scope, acceptance criteria).
- `specs/` — this Release's Technical Specifications (this file is one).
- `host/`, `target/` — validation evidence.
- `docs/` — anything specific to explaining *this* Release that does not
  belong in a repository-wide guide.

## Rule
If a piece of documentation would still be true and relevant after ten
future Releases, it belongs in `docs/`, not inside a `releases/RXXXX/`
folder. If it is only true because of what this specific Release did, it
belongs inside that Release's own folder. When in doubt, it starts
inside the Release folder — it is easier to promote it to `docs/` later
than to find and fix scattered outdated copies.

## Relationship to the Manifest and Roadmap
This specification defines *where documentation about AMinds
implementation lives*. It does not redefine what the Manifest and
Roadmap already define about themselves — those remain at the repository
root, outside `docs/`, as the project's top-level normative and
strategic documents.
