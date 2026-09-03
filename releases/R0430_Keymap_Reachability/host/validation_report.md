# R0430 — On-Device Validation Report — for Francesco

Three keys, one minute. The image is rebuilt and the `.uf2` is in
`build-rp2040/`; flash it, then watch the Pi console as you press each
key. The rest of the keyboard is unchanged by this release.

| Check | Expected on the Pi | Observed | Pass? |
|---|---|---|---|
| **End** | `MAKE raw=0x5F` (Amiga HELP), `BREAK raw=0x5F` on release | | |
| **Ins** | `MAKE raw=0x5A` (Amiga numpad `(`) | | |
| **Home** | `MAKE raw=0x5B` (Amiga numpad `)`) | | |

If a row shows nothing at all, that key is not on your keyboard or is
shared behind Fn — tell me which and I will move the assignment; the
invariant does not care which PC key carries an Amiga key, only that
one does.

If a row shows the *wrong* code, that is a table defect and I want the
code you saw.

**Nothing else needs re-testing.** R0424's seven checks and R0422's six
are unaffected: this release changes three table entries and adds one
host test.

**I stop here. On-device validation is yours alone.**
