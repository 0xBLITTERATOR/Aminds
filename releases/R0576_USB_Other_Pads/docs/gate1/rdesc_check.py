#!/usr/bin/env python3
"""R0576 Gate 1 - the check to run on R0574's S3b log for the receiver's report descriptors (SPEC OP-12.2).

Usage:  python3 -I rdesc_check.py <log>          read the log, print one block per (slot, interface) descriptor
        python3 -I rdesc_check.py --selftest     exercise the parser on fixtures formatted as the log's records

READ-ONLY on the log (it is root-owned; never copy it into the repository). Reads `rdesc` records
  [USBH] rdesc t=<ms> slot=<n> if=<i> off=<16k> len=<L> hex=<2*min(16,L-off) lower-case hex digits> #<seq>
and the existing
  [USBH] hid t=<ms> slot=<n> if=<i> rdlen=<L> rdsum=0x<8 hex> #<seq>
(R0574 spec MJ-9.1; usb_boot.c's printer). It reassembles the bytes, checks the length and the byte sum against the
`hid` record that precedes the group, decodes the TOP-LEVEL application collections (SPEC OP-4.1) and predicts the verdict
of the C unit am_hid_select + the unedited walk (SPEC OP-5.2-5.4), reimplemented here INDEPENDENTLY and only as far as the
verdict needs (hat / X / Y / the first two Button-page fields per candidate Report ID). It decides nothing by itself: its
output is the prediction that is typed into T-RECV and into the reader BEFORE the image is built, and that Gate 3 cross-checks
against the C unit on the corpus. It was exercised at Gate 1 ONLY on --selftest fixtures (no receiver bytes exist yet).
"""
import re
import sys

OP_DESC_MAX, OP_PUSH_MAX, OP_RID_MAX, USAGE_Q = 1024, 4, 4, 16


def parse_log(text):
    hid, groups, cur = {}, [], None
    for ln in text.splitlines():
        m = re.search(r"\[USBH\] hid t=(\d+) slot=(\d+) if=(\d+) rdlen=(\d+) rdsum=0x([0-9a-f]+)", ln)
        if m:
            hid[(int(m.group(2)), int(m.group(3)))] = (int(m.group(4)), int(m.group(5), 16))
            continue
        m = re.search(r"\[USBH\] rdesc t=(\d+) slot=(\d+) if=(\d+) off=(\d+) len=(\d+) hex=([0-9a-f]*)", ln)
        if not m:
            continue
        slot, ifn, off, ln_, hx = int(m.group(2)), int(m.group(3)), int(m.group(4)), int(m.group(5)), m.group(6)
        if off == 0 or cur is None or cur["key"] != (slot, ifn):
            cur = {"key": (slot, ifn), "len": ln_, "chunks": {}, "hid": hid.get((slot, ifn))}
            groups.append(cur)
        cur["chunks"][off] = bytes.fromhex(hx)
    return groups


def reassemble(g):
    out, notes = b"", []
    for off in sorted(g["chunks"]):
        if off != len(out):
            notes.append("gap or overlap at off=%d (have %d)" % (off, len(out)))
        out += g["chunks"][off]
    return out, notes


def items(d):
    """short items only; yields (type, tag, size_code, data_bytes) or ('LONG'|'TRUNC', pos)."""
    i = 0
    while i < len(d):
        p = d[i]
        if p == 0xFE:
            yield ("LONG", i)
            return
        n = (4 if (p & 3) == 3 else (p & 3))
        if i + 1 + n > len(d):
            yield ("TRUNC", i)
            return
        yield ((p >> 2) & 3, p >> 4, p & 3, d[i + 1:i + 1 + n])
        i += 1 + n


def val(b, signed=False):
    return int.from_bytes(b, "little", signed=signed) if b else 0


def predict(d):
    """returns (verdict, info dict) following SPEC OP-4/OP-5."""
    info = {"app": None, "extra": 0, "cands": [], "rid": 0}
    if len(d) > OP_DESC_MAX:
        return "long", info
    # ---- pass 1: structure
    g = {"page": 0, "size": 0, "count": 0, "rid": 0, "lmin": 0, "lmax": 0}
    stack, depth, local_usage, nusage = [], 0, None, 0
    sel = None                   # [start item index, end item index]
    its = []
    for it in items(d):
        if it[0] in ("LONG", "TRUNC"):
            return "malformed", info
        its.append(it)
    any_rid = any(t == 1 and tag == 8 for t, tag, _, _ in its)
    rids = []
    first_top = None
    for idx, (t, tag, sc, data) in enumerate(its):
        if t == 1:                                            # global
            if tag == 0: g["page"] = val(data)
            elif tag == 1: g["lmin"] = val(data, True)
            elif tag == 2: g["lmax"] = val(data, True)
            elif tag == 7: g["size"] = val(data)
            elif tag == 9: g["count"] = val(data)
            elif tag == 8:
                if val(data) == 0: return "malformed", info
                g["rid"] = val(data)
            elif tag == 10:
                if len(stack) >= OP_PUSH_MAX: return "pushdeep", info
                stack.append(dict(g))
            elif tag == 11:
                if not stack: return "malformed", info
                g = stack.pop()
        elif t == 2:                                          # local
            if tag == 0:
                if local_usage is None:
                    local_usage = (val(data) >> 16, val(data) & 0xFFFF) if len(data) == 4 else (g["page"], val(data))
                nusage += 1
                if sel is not None and sel[1] is None:
                    if len(data) == 4: return "extusage", info
                    if nusage > USAGE_Q: return "usageq", info
            elif tag in (1, 2) and sel is not None and sel[1] is None and len(data) == 4:
                return "extusage", info
        else:                                                 # main
            if tag == 10:                                     # collection
                if depth == 0 and val(data) == 1:
                    usage = local_usage if local_usage else (g["page"], 0xFFFF)
                    if first_top is None: first_top = usage
                    if usage[0] == 1 and usage[1] in (4, 5):
                        if sel is None:
                            sel = [idx, None]; info["app"] = usage
                        else:
                            info["extra"] += 1
                depth += 1
            elif tag == 12:
                if depth == 0: return "malformed", info
                depth -= 1
                if depth == 0 and sel is not None and sel[1] is None:
                    sel[1] = idx
            elif tag == 8:                                    # input
                if sel is not None and sel[1] is None:
                    if any_rid and g["rid"] == 0: return "malformed", info
                    if g["rid"] not in rids: rids.append(g["rid"])
            local_usage, nusage = None, 0
    if depth != 0:
        return "malformed", info
    if sel is None:
        info["app"] = first_top
        return "notjoy", info
    if len(rids) > OP_RID_MAX:
        return "torid", info
    cands = [r for r in rids if r != 0] or [0]
    info["cands"] = cands
    # ---- pass 2: per candidate, the walk's rule (hat | X&Y) and two buttons, in the selected collection and report
    for c in cands:
        g = {"page": 0, "size": 0, "count": 0, "rid": 0}
        stack = []
        hat = x = y = False
        btn = 0
        lu, lrange, uq = [], None, []
        depth = 0
        for idx, (t, tag, sc, data) in enumerate(its):
            if t == 1:
                if tag == 0: g["page"] = val(data)
                elif tag == 7: g["size"] = val(data)
                elif tag == 9: g["count"] = val(data)
                elif tag == 8: g["rid"] = val(data)
                elif tag == 10: stack.append(dict(g))
                elif tag == 11: g = stack.pop()
            elif t == 2:
                if tag == 0: uq.append(val(data))
                elif tag == 1: lrange = [val(data), None]
                elif tag == 2 and lrange: lrange[1] = val(data)
            else:
                inside = sel[0] <= idx <= sel[1]
                if tag == 8 and inside and g["rid"] == c:
                    for k in range(g["count"]):
                        if k < len(uq): u = uq[k]
                        elif lrange and lrange[1] is not None and lrange[0] + k <= lrange[1]: u = lrange[0] + k
                        elif len(uq) == 1: u = uq[0]
                        else: continue
                        if g["page"] == 1 and u == 0x39: hat = True
                        elif g["page"] == 1 and u == 0x30: x = True
                        elif g["page"] == 1 and u == 0x31: y = True
                        elif g["page"] == 9 and btn < 2: btn += 1
                uq, lrange = [], None
        if (hat or (x and y)) and btn >= 2:
            info["rid"] = c
            return "driven", info
    return "struct", info


def report(g):
    d, notes = reassemble(g)
    slot, ifn = g["key"]
    print("slot=%d if=%d: %d bytes reassembled (len= says %d)" % (slot, ifn, len(d), g["len"]))
    for n in notes:
        print("  NOTE", n)
    if len(d) != g["len"] and g["len"] <= 256:
        print("  MISMATCH: byte count differs from len= (a printer or log fault, not a verdict)")
    if g["hid"]:
        rdlen, rdsum = g["hid"]
        ok = (rdlen == g["len"] and sum(d) == rdsum) if len(d) == g["len"] else False
        print("  hid record: rdlen=%d rdsum=0x%08x; sum of the bytes 0x%08x -> %s" % (rdlen, rdsum, sum(d), "equal" if ok else "DIFFERENT"))
    else:
        print("  no preceding hid record for this (slot, if): the sum is not checked")
    v, info = predict(d)
    app = "none" if info["app"] is None else "%x:%x" % info["app"]
    print("  top-level collection of the verdict: app=%s extra=%d candidates=%s rid=%d" % (app, info["extra"], info["cands"], info["rid"]))
    print("  PREDICTED verdict=%s  (the C unit must give the same on these bytes: T-RECV)" % v)
    print("  bytes: " + d.hex())


def selftest():
    cpro = bytes([
        0x05, 0x01, 0x09, 0x05, 0xa1, 0x01, 0x15, 0x00, 0x25, 0x01, 0x35, 0x00, 0x45, 0x01, 0x75, 0x01,
        0x95, 0x0f, 0x05, 0x09, 0x19, 0x01, 0x29, 0x0f, 0x81, 0x02, 0x95, 0x01, 0x81, 0x01, 0x05, 0x01,
        0x25, 0x07, 0x46, 0x3b, 0x01, 0x75, 0x04, 0x95, 0x01, 0x65, 0x14, 0x09, 0x39, 0x81, 0x42, 0x65,
        0x00, 0x95, 0x01, 0x81, 0x01, 0x26, 0xff, 0x00, 0x46, 0xff, 0x00, 0x09, 0x30, 0x09, 0x31, 0x09,
        0x32, 0x09, 0x35, 0x75, 0x08, 0x95, 0x04, 0x81, 0x02, 0x05, 0x02, 0x15, 0x00, 0x26, 0xff, 0x00,
        0x09, 0xc4, 0x09, 0xc5, 0x95, 0x02, 0x75, 0x08, 0x81, 0x02, 0x05, 0x08, 0x09, 0x43, 0x15, 0x00,
        0x26, 0xff, 0x00, 0x35, 0x00, 0x46, 0xff, 0x00, 0x75, 0x08, 0x95, 0x01, 0x91, 0x82, 0x09, 0x44,
        0x91, 0x82, 0x09, 0x45, 0x91, 0x82, 0x09, 0x46, 0x91, 0x82, 0xc0])           # am_pad_quirk.c, 123 bytes
    assert len(cpro) == 123 and sum(cpro) == 0x1cb7                                  # R0574 Gate 1: length 123, sum 0x1cb7
    mouse = bytes([
        0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x09, 0x01, 0xA1, 0x00, 0x05, 0x09, 0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01, 0x81, 0x02,
        0x95, 0x01, 0x75, 0x05, 0x81, 0x01, 0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x02, 0x81, 0x06, 0xC0, 0xC0])   # HID B.2 (walk_probe.c)
    d1 = bytes([
        0x05, 0x01, 0x09, 0x04, 0xA1, 0x01, 0x05, 0x01, 0x09, 0x01, 0xA1, 0x00, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x02, 0xA4, 0x09, 0x30, 0x09, 0x31, 0x81, 0x02,
        0x09, 0x39, 0x15, 0x00, 0x25, 0x03, 0x35, 0x00, 0x46, 0x0E, 0x01, 0x65, 0x14, 0x95, 0x01, 0x75, 0x04, 0x81, 0x42, 0x15, 0x00, 0x25, 0x01, 0x95, 0x02, 0x75, 0x01,
        0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x65, 0x00, 0x81, 0x02, 0xC0, 0x19, 0x03, 0x29, 0x04, 0x81, 0x02, 0xB4, 0x09, 0x32, 0x95, 0x01, 0x81, 0x02, 0xC0])  # HID D.1 (walk_probe.c)
    two = bytes([
        0x05, 0x01, 0x09, 0x04, 0xA1, 0x01, 0x85, 0x01, 0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0x95, 0x06, 0x81, 0x01,
        0x85, 0x02, 0x05, 0x01, 0x09, 0x39, 0x15, 0x00, 0x25, 0x07, 0x75, 0x04, 0x95, 0x01, 0x81, 0x42, 0x75, 0x04, 0x81, 0x01, 0x05, 0x09, 0x19, 0x01, 0x29, 0x02,
        0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0xC0])                          # walk_probe.c's two-Report-ID descriptor
    expect = [("Competition Pro 123 B", cpro, "driven"), ("HID B.2 mouse (report protocol)", mouse, "notjoy"),
              ("HID D.1 example joystick", d1, "driven"), ("two Report IDs, hat+buttons under ID 2", two, "driven")]
    log = []
    for n, (name, d, want) in enumerate(expect):
        slot, ifn = 1, n
        log.append("[USBH] hid t=10 slot=%d if=%d rdlen=%d rdsum=0x%08x #%d" % (slot, ifn, len(d), sum(d), n))
        for k in range(0, min(len(d), 256), 16):
            log.append("[USBH] rdesc t=11 slot=%d if=%d off=%d len=%d hex=%s #%d" % (slot, ifn, k, len(d), d[k:k + 16].hex(), n))
    groups = parse_log("\n".join(log))
    assert len(groups) == len(expect)
    for g, (name, d, want) in zip(groups, expect):
        assert reassemble(g)[0] == d, name
        v, info = predict(reassemble(g)[0])
        print("%-44s predicted=%-8s want=%-8s app=%s rid=%d" % (name, v, want, info["app"], info["rid"]))
        assert v == want, name
    # the two-ID descriptor: buttons under ID 1 only, hat+buttons under ID 2: candidate 1 has no hat/XY -> candidate 2 wins
    assert predict(two)[1]["cands"] == [1, 2] and predict(two)[1]["rid"] == 2
    # refusals
    assert predict(bytes([0x05, 0x01, 0x09, 0x04, 0xA1, 0x01, 0xFE, 0x01, 0x00, 0x00, 0xC0]))[0] == "malformed"       # a long item
    assert predict(bytes([0x05, 0x01, 0x09, 0x04, 0xA1, 0x01]))[0] == "malformed"                                       # unbalanced
    assert predict(bytes(1025))[0] == "long"
    print("selftest OK (synthetic fixtures only: nothing here is a reading of the receiver)")


def main(argv):
    if len(argv) == 2 and argv[1] == "--selftest":
        selftest()
        return 0
    if len(argv) != 2:
        print(__doc__)
        return 2
    try:
        text = open(argv[1], "r", errors="replace").read()
    except OSError as e:
        print("cannot read the log: %s" % e)
        return 2
    groups = parse_log(text)
    if not groups:
        print("no rdesc records in the log (R0574's S3b was not run with the dump, or the log is from another image)")
        return 1
    for g in groups:
        report(g)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
