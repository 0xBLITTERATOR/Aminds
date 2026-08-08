# R0001 — Bare-Metal Target Validation: Not Applicable

R0001's scope explicitly excludes ARM64 boot, the HAL, and any target
hardware interaction (see the Release Document, Section 4, "Excluded").

There is therefore nothing to validate on physical Raspberry Pi 5
hardware for this Release. This folder exists only to keep the Standard
Release Directory Structure (Manifest §30.2) consistent across every
Release.

Target validation resumes starting with R0002, once ARM64 bare-metal
boot is in scope.
