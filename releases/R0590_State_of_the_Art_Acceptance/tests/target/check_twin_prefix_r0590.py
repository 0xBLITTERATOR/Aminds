#!/usr/bin/env python3
"""R0590 Gate 3 - THE TWIN-PREFIX CHECK (docs/gate1/f_reader_spec.txt section 5; Gate 0 finding 9.4; AT-5). R0589's K reader (frozen, not edited) accepts as the twin of a
U capture ANY paced F banner with the shipped token set and a name r<4 digits>-f (read_k_unpaced_r0589.py load_twin), without comparing the four digits with the U capture's.
This script compares the two banners' NAMES first: the F capture (the twin) must be r<P>-f and the U-sota capture r<P>-u-sota with the SAME <P>, and <P> must be this release's
(--prefix, default r0590). A mismatch is "TWIN OF ANOTHER BUILD" and the reading script does not call the K reader.

What it does NOT prove (Gate 2 F12): the prefix is the name of every F build of the release, so a rebuild at another commit keeps it. The prefix check catches a twin from ANOTHER
RELEASE; a same-release, different-commit twin is caught only by the K reader's AU-8 equality (frame, pc, dmacon, bplcon0, color00, max_step_cck, dsk at every t) and by the builder
(all five images at one commit C*). Not "the same commit".

  python3 -I -B check_twin_prefix_r0590.py [--prefix r0590] <paced F capture (the twin)> <U-sota capture>
Exit: 0 same build prefix; 1 TWIN OF ANOTHER BUILD; 3 a banner is missing or not of the expected family; 2 unreadable; 4 usage.
"""
import re, sys

BANNER = re.compile(r"=== Aminds IMAGE: (\S+) \[[^\]]*\] ===")
NAME_F = re.compile(r"^(r\d{4})-f$")
NAME_U = re.compile(r"^(r\d{4})-u-sota$")


def name_of(path):
    raw = open(path, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1")
    for l in raw.split("\n"):
        m = BANNER.search(l)
        if m:
            return m.group(1)
    return None


def check(f_name, u_name, prefix):
    """-> (rc, text)"""
    mf, mu = (NAME_F.match(f_name or ""), NAME_U.match(u_name or ""))
    if not mf or not mu:
        return 3, "TWIN-PREFIX: a banner is missing or not of the family (F capture %r want r<4 digits>-f, U capture %r want r<4 digits>-u-sota)" % (f_name, u_name)
    if mf.group(1) != mu.group(1) or mf.group(1) != prefix:
        return 1, "TWIN OF ANOTHER BUILD: the F capture is %s, the U-sota capture %s; both must be %s-f / %s-u-sota (this release's build): the K reader is not called" % (f_name, u_name, prefix, prefix)
    return 0, "TWIN-PREFIX OK: %s with %s (same build prefix; same-commit is shown only by the K reader's AU-8 equality and the builder, not by this check)" % (f_name, u_name)


def main(a):
    prefix, args, i = "r0590", [], 0
    while i < len(a):
        if a[i] == "--prefix" and i + 1 < len(a):
            prefix = a[i + 1]
            i += 2
        else:
            args.append(a[i])
            i += 1
    if len(args) != 2:
        print(__doc__)
        return 4
    try:
        fn, un = name_of(args[0]), name_of(args[1])
    except OSError as e:
        print("unreadable: %s" % e)
        return 2
    rc, text = check(fn, un, prefix)
    print(text)
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
