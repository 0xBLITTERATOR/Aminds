# R0002 — Bare-Metal Target Validation: Not Applicable

R0002's scope explicitly excludes Raspberry Pi 4 boot code, target-specific
linker scripts, and any physical hardware interaction (see the Release
Document, Section 4, "Excluded"). There is nothing to validate on
physical hardware for this Release.

This folder exists only to keep the Standard Release Directory Structure
(Manifest Sec 30.2) consistent across every Release, following the same
precedent set in R0001.

Target validation resumes with R0003 — Raspberry Pi 4 Platform Bring-Up.
