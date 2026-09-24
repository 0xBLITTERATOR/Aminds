# `logs/` — the transcripts of this repository's own builds and checks

Francesco's instruction, 2026-09-24: *"fai una directory per gestire i log
e mettici dentro tutti log che hai creato e che creerai"*.

**Everything a session writes about building or checking this repository
goes here, at the moment the command is written** — not moved here
afterwards:

```sh
cmake --build build-verify-rXXXX --target verify > logs/verify-rXXXX.log 2>&1
cmake --build build-rpi4-rXXXX -j4                > logs/cross-rXXXX.build.log 2>&1
```

Why it exists: a log written to the repository root is one `git add -A`
away from a commit, and two 85,000-line build transcripts reached `main`
that way on 2026-09-24 (R0498's Gate 3; found by that amendment's blind
Gate 2 and removed). The root is also what Francesco browses to find
release documents, and twenty megabytes of build output does not belong
in his way.

**Git:** this directory is ignored except for this file. Nothing in it is
evidence — evidence lives in the release that owns it,
`releases/RXXXX_Name/docs/` and `tests/target/` (Manifest §30.2), and is
committed there deliberately. A log here is disposable and is overwritten
by the next run of the same thing.

**What is NOT here:** the board captures Francesco pastes or saves himself
(`sessione*.log` at the root, at the time of writing) — they are his, and
this directory is for the logs a session creates. Release evidence, per
above, stays with its release.
