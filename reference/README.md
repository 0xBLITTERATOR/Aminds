# The Frozen Reference (Manifest §2.3.1–2.3.2)

**Named commit: `8aa205e5`** — the machine tree (`src/machine`) and its
headers (`include/aminds`) as frozen by R0506 on 2026-10-01, the last
commit that touched either. This directory is a byte-for-byte copy of both
at that commit, taken by R0511 with `git show 8aa205e5:<path>`;
`MANIFEST.sha256` lists every file's hash, and `tests/check_reference_frozen.sh`
fails `verify` if a byte here ever differs from the manifest or from the
named commit.

It builds as its own target, `aminds_reference` (root `CMakeLists.txt`),
with the same sources and flags as the machine library had at that commit.
The golden-output exporter (`tools/refexport`) links against it, so the
golden output in `golden/` is the Reference's by construction.

It is **never edited** except through a Reference-correcting release under
v1.3's own cycle-level rules (Manifest §28.5, §31.4): such a release changes
the tree here, re-names the commit in this file and in the manifest, and
regenerates the golden output. Everything else in the repository is free to
move; this tree is the instrument it is measured against (§17.8).
