# R0405 host validation

Architecture-only release: host validation is the independent Gate 2
review (R0398 rule). First attempt 2026-08-26: **FAIL** — 3 blocking
findings, 11 conditions; all applied as revision 2 (see the release
document §2 for the findings and the ADR for their resolutions).
Re-attempt 2026-08-26: **PASS WITH CONDITIONS** — all three blockers
verified discharged; 10 conditions (none moving the seven decisions),
applied same day. Both reports archived verbatim:
`../docs/gate2_review_attempt1.md`, `../docs/gate2_review_attempt2.md`.
Draft-core standalone suite at the condition pass: **89/89 PASS**
(`gcc -std=c17 -Wall -Wextra -Werror`, chip core + test compiled
outside the build system, CMake untouched).
