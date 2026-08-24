# R0364 — Release-Specific Documentation

A one-line fix worth a document only because of what it says about the
gate that missed it.

`verify` is the mandatory gate, it builds `Debug`, and `Debug` is what
`CMakeLists.txt` selects when nobody asks for anything else. So for
three releases the project has been fully verified — 119 suites, tens
of thousands of assertions, zero failures — against a build
configuration that is not the one anybody would ship, and twice now
something has been hiding in the gap:

- **R0363**: a performance ratio 5.3x pessimistic, published as a fact
  about the machine.
- **R0364**: a build that does not compile at all.

Neither is a large defect. Both were invisible to a green gate, which
is the part worth recording. The mandatory gate proves the code is
correct in the configuration it tests, and the project had been reading
that as "correct".

The immediate fix is one statement. The real question — whether
`verify` should also build Release, or whether the default should
change — is Francesco's, and R0363 already put it to him. This release
adds the second data point rather than deciding it.
