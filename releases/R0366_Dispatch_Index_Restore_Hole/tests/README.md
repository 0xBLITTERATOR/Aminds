# R0366 — Test Strategy

One new executable, `test_cpu_dispatch_restore`, one test, six checks.
It calls `am_cpu_init` nowhere — that absence IS the test fixture, and
it must be preserved.

Written and run against R0365 first: **3 checks failed**, exactly the
silent `NOT_IMPLEMENTED` the ADR predicted. Against R0366: all pass.

Wired into `verify` and `ctest`. Debug `verify`: 25,362 [PASS] / 0
[FAIL]. Release `ctest`: 121/121. Zero warnings in both.
