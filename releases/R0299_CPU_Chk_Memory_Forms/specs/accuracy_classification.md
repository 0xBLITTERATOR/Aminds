# R0299 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: derived by direct bit-position cross-check against CMPA's
  own already-frozen source-`<ea>` ladder, not re-verified against a
  fresh primary-source live fetch this Release.
- Semantics and CCR resolution: unchanged from R0298, reused verbatim
  via the new `chk_check_bounds` shared helper. See R0298's own
  `accuracy_classification.md` for the full "Undefined" fields
  disclosure, which continues to apply here unchanged.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release).
- `CHK` is now 100% complete across every valid addressing mode — no
  remaining scope gap for this mnemonic.
