# R0363 — Host-Side Validation Report

Date: 2026-08-24 · Host: Debian trixie ARM64 (4 cores), GCC, CMake

| Build | Flags | 38 s of Amiga time | Ratio |
|---|---|---|---|
| Debug (default) | `-g -std=c17` | 80.9 s | 0.469x |
| Release | `-O3 -DNDEBUG -std=c17` | 15.3 s | **2.477x** |

Second workload (R0359's compiled suite, 224,517 instructions):
0.456 s Debug -> 0.090 s Release, **5.1x**.

Dispatch scan depth for the timed guest's instructions: `SUBQ.L` row
767, `BNE.S` row 1,341, of 1,394.

- Both builds: all twenty timing assertions pass, identical machine
  behaviour, ALL CHECKS PASSED.
- `verify`: unchanged, 119/119, zero warnings.
- Zero-diff: machine model untouched.
