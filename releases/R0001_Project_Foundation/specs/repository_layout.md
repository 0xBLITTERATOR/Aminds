# Technical Specification — Repository Layout
Release: R0001_Project_Foundation

## Objective
Define the top-level directory structure of the Aminds repository, and
the responsibility of each directory, so every future Release has an
unambiguous place to put its artifacts.

## Layout

```
/
├── README.md                Project overview and entry point
├── LICENSE                  License status (see docs/adr, Manifest §1.9.1)
├── CMakeLists.txt           Root build definition
├── docs/                    Repository-wide documentation
│   ├── adr/                 Architectural Decision Records (Manifest §7.5, §30.7)
│   └── guides/               Human-facing how-to guides (e.g. build-and-verify.md)
├── releases/                One folder per Release, per Manifest §30.2
│   └── RXXXX_ShortName/
│       ├── RXXXX_ShortName.md   Release Document (entry point)
│       ├── specs/                 Technical Specifications for this Release
│       ├── tests/                 Test Assets specific to this Release
│       ├── host/                  Host-Side validation evidence
│       ├── target/                Bare-Metal Target validation evidence
│       ├── docs/                  Release-specific documentation
│       └── src/                   Notes on what this Release added to src/
├── src/                     Emulator source code (grows release by release)
├── tests/                   Repository-wide test tooling, reused across Releases
└── tools/                   Developer tooling (scripts, generators) — empty in R0001
```

## Rules
- A Release never invents its own top-level directory. It only adds
  files under the structure above.
- Reusable tooling (test scripts, build helpers) lives at the repository
  root (`tests/`, `tools/`) so it is not duplicated per Release. A
  Release's own `tests/` folder documents *which* repository-wide tests
  it relies on and adds, rather than duplicating the tooling itself.
- `src/` is intentionally almost empty in R0001. Emulator source code
  begins in R0002, organized by architectural component as defined in
  the Manifest (Part IV) once those components exist.

## Rationale
This mirrors the Manifest's Standard Release Directory Structure (§30.2)
exactly, and resolves — once, here — the same "where does this go"
question that would otherwise be answered differently by every future
Release.
