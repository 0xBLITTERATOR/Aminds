# R0400 — Documentation

The release IS the documentation change. Four files modified:
`README.md`, `CLAUDE.md`, `CORRECTNESS_CAMPAIGN_STATE.md`,
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`.

## The one thing worth carrying forward

Three of the six defects were the same defect: **a fact stated in a
place that does not own it.** The README owned a release number it
could not maintain; `CLAUDE.md` owned the active milestone in four
places when one line was meant to; H-8 owned a coverage fact inside a
timing hypothesis.

Each repair moves the fact to its owner or replaces it with a reference.
That is why D1 and D2 were not simply corrected.
