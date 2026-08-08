# tests/

Repository-wide test tooling, reused across Releases. A Release's own
`releases/RXXXX/tests/` folder documents which of these it relies on or
extends — the tooling itself lives here once, per
`releases/R0001_Project_Foundation/specs/repository_layout.md`.

- `verify_repository.sh` — Host-Side Automated Validation added by
  R0001: repository integrity and deterministic build.
