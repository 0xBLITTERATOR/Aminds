#!/usr/bin/env python3
"""R0576 - the check to run on R0574's S3b log for the receiver's report descriptors (SPEC OP-12.2). Revision 5 (his Domanda 7 b, 2026-11-30: ONE joystick collection per interface, the first; a REMOVAL of the per-collection loop, the budget and the refusal classes: SPEC OP-21.3, docs/gate2/removal_7b.md; revision 4: C3-1, C3-2; revision 3: C2-1..C2-6, C2-8, N2-3; revision 2: C-9, C-11 b).

Usage:  python3 -I rdesc_check.py <log>          read the log, print one block per (slot, interface) descriptor
        python3 -I rdesc_check.py --selftest     exercise the parser, the selection, the projection and the walk port on fixtures

READ-ONLY on the log (it is root-owned; never copy it into the repository). Reads the records
  [USBH] rdesc t=<ms> slot=<n> if=<i> off=<16k> len=<L> hex=<2*min(16,L-off) lower-case hex digits> #<seq>
  [USBH] hid t=<ms> slot=<n> if=<i> rdlen=<L> rdsum=0x<8 hex> #<seq>          (the LEN record)
  [USBH] hid t=<ms> slot=<n> if=<i> rd=<named|stall|skip|...> ...              (no descriptor: never walked)
  [USBH] if t=<ms> slot=<n> if=<i> cls=<c/s/p> ep=0x<..> mps=<m> ...           (the class and the packet size)
  [USBH] dev t=<ms> slot=<n> ... vid=0x<..> pid=0x<..> ...                     (the named device is 0x0079:0x181c)
(R0574 spec MJ-9.1; usb_boot.c's printers; the grammar was read in logs/r0573_s3a_f.log, which has no rdesc records).

What it does, per SPEC OP-12.2 steps (1)-(4):
 (1) reassembles the bytes, checks the byte count against len= and the byte sum against rdsum= (a descriptor of more than 256 bytes is "NOT CHECKABLE":
     the dump carries 256 bytes, R0574 usb_enum.c:1010-1016, and no verdict is predicted for it);
 (2) requires an interface of 177 bytes / 0x271d and one of 20 bytes / 0x6ba (the receiver's if1 and if2) or says that none has those identities (exit 3);
 (3) predicts the verdict of the C piece am_hid_select + the UNEDITED walk (SPEC OP-4, OP-5): an INDEPENDENT reimplementation here of the selection
     (layer 1 with the Usage Page bound at the Collection item, the FIRST joystick collection only and the others counted, FIELDBIG, MULTIPKT with the logged MPS for EVERY report of the descriptor, EXTUSAGE with the page compared at the Input item, Delimiter sets, the shared-report rule, the refusals of OP-4.6 in their order),
     of the projection (OP-5.3, with the W8 repair emitted into it and the 1,024-byte cap) and of the walk (a port of am_hid_descriptor_walk, with its uint8 and uint16 casts, Usage Maximum before Minimum included);
 (4) prints the predicted PADCLS line in the printer's form, without dt; and the expected px_walk (the LEN records of class 3/0/0 interfaces of non-named devices).
If any interface of the receiver is predicted DRIVEN it says so in capitals and exits 4: THE RELEASE GOES BACK TO THE OWNER (SPEC OP-12.5).
It decides nothing by itself: its output is typed into T-RECV and into the reader BEFORE the image is built, and Gate 3 cross-checks it against the C piece on the corpus.
"""
import re
import sys

OP_DESC_MAX, OP_PUSH_MAX, OP_RID_MAX, COPY_MAX, DUMP_MAX = 1024, 4, 4, 64, 256
PROJ_CAP = OP_DESC_MAX        # OP-5.3: a projection over this is LONG
REP_CLAMP = 0xFFFF            # OP-5.2: a Report ID's Input bits saturate here (above 8 x the largest MPS 2,047 = 16,376 anyway)
NAMED = (0x0079, 0x181C)
VERDICT_NAMES = ("driven", "notjoy", "struct", "long", "malformed", "pushdeep", "extusage", "fieldbig", "multipkt", "poolfull", "torid")


# ------------------------------------------------------------------ the log
def parse_log(text):
    hid, rds, ifs, devs, groups, cur = {}, {}, {}, {}, [], None
    for n, ln in enumerate(text.splitlines()):
        m = re.search(r"\[USBH\] hid t=(\d+) slot=(\d+) if=(\d+) rdlen=(\d+) rdsum=0x([0-9a-f]+)", ln)
        if m:
            hid.setdefault((int(m.group(2)), int(m.group(3))), []).append((n, int(m.group(4)), int(m.group(5), 16), devs.get(int(m.group(2)))))     # + the device in force at this log line (N2-3)
            continue
        m = re.search(r"\[USBH\] hid t=(\d+) slot=(\d+) if=(\d+) rd=(\w+)", ln)
        if m:
            rds.setdefault((int(m.group(2)), int(m.group(3))), []).append((n, m.group(4)))
            continue
        m = re.search(r"\[USBH\] if t=(\d+) slot=(\d+) if=(\d+) cls=(\d+)/(\d+)/(\d+) ep=0x([0-9a-f]+) mps=(\d+)", ln)
        if m:
            ifs.setdefault((int(m.group(2)), int(m.group(3))), []).append((n, (int(m.group(4)), int(m.group(5)), int(m.group(6))), int(m.group(8))))
            continue
        m = re.search(r"\[USBH\] dev t=(\d+) slot=(\d+) .*vid=0x([0-9a-f]+) pid=0x([0-9a-f]+)", ln)
        if m:
            devs[int(m.group(2))] = (int(m.group(3), 16), int(m.group(4), 16))
            continue
        m = re.search(r"\[USBH\] rdesc t=(\d+) slot=(\d+) if=(\d+) off=(\d+) len=(\d+) hex=([0-9a-f]*)", ln)
        if not m:
            continue
        slot, ifn, off, ln_, hx = int(m.group(2)), int(m.group(3)), int(m.group(4)), int(m.group(5)), m.group(6)
        if off == 0 or cur is None or cur["key"] != (slot, ifn):
            cur = {"key": (slot, ifn), "line": n, "len": ln_, "chunks": {}}
            groups.append(cur)
        cur["chunks"][off] = bytes.fromhex(hx)
    for g in groups:
        k = g["key"]
        g["hid"] = next(((r, s) for (n, r, s, _) in hid.get(k, []) if n < g["line"]), None)
        later = [t for t in ifs.get(k, []) if t[0] > g["line"]] or ifs.get(k, [])
        g["if"] = later[0] if later else None
        g["dev"] = devs.get(k[0])
    return groups, hid, rds, ifs, devs


def reassemble(g):
    out, notes = b"", []
    for off in sorted(g["chunks"]):
        if off != len(out):
            notes.append("gap or overlap at off=%d (have %d)" % (off, len(out)))
        out += g["chunks"][off]
    return out, notes


# ------------------------------------------------------------------ the walk, a port of am_hid_descriptor_walk (C line numbers in comments)
def s32(v):
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v & 0x80000000 else v


def item_data(b):
    return int.from_bytes(b, "little") if b else 0


def item_data_signed(b):                       # :34-45: sign-extended by item width 1 or 2; 4 bytes as int32; 0 bytes 0
    v = item_data(b)
    if len(b) == 1 and v & 0x80:
        return s32(v | 0xFFFFFF00)
    if len(b) == 2 and v & 0x8000:
        return s32(v | 0xFFFF0000)
    return s32(v)


def new_map():
    f = lambda: {"off": 0, "size": 0, "found": False}
    return {"ok": False, "rid": 0, "hat": f(), "x": f(), "y": f(), "b": [f(), f()], "hmin": 0, "hmax": 0, "xmin": 0, "xmax": 0, "ymin": 0, "ymax": 0}


def walk(d):
    """am_hid_descriptor_walk on the bytes d, faithfully: uint8 size/count/id, uint16 page and cursor, usage[16], 32-bit usage_min/max."""
    w = dict(page=0, size=0, count=0, rid=0, lmin=0, lmax=0, usage=[], umin=0, umax=0, rng=False, cur=0, btn=0)
    out = new_map()
    i, n = 0, len(d)

    def take_input():
        for k in range(w["count"]):
            off = (w["cur"] + k * w["size"]) & 0xFFFF
            if k < len(w["usage"]):
                u = w["usage"][k]
            elif w["rng"] and ((w["umin"] + k) & 0xFFFFFFFF) <= w["umax"]:
                u = (w["umin"] + k) & 0xFFFFFFFF
            elif len(w["usage"]) == 1:
                u = w["usage"][0]
            else:
                continue
            if w["page"] == 1 and u == 0x39 and not out["hat"]["found"]:
                out["hat"].update(off=off, size=w["size"], found=True)
                out["hmin"], out["hmax"] = w["lmin"], w["lmax"]
            elif w["page"] == 1 and u == 0x30 and not out["x"]["found"]:
                out["x"].update(off=off, size=w["size"], found=True)
                out["xmin"], out["xmax"] = w["lmin"], w["lmax"]
            elif w["page"] == 1 and u == 0x31 and not out["y"]["found"]:
                out["y"].update(off=off, size=w["size"], found=True)
                out["ymin"], out["ymax"] = w["lmin"], w["lmax"]
            elif w["page"] == 9 and w["btn"] < 2:
                out["b"][w["btn"]].update(off=off, size=w["size"], found=True)
                w["btn"] += 1
        w["cur"] = (w["cur"] + (w["size"] & 0xFFFF) * (w["count"] & 0xFFFF)) & 0xFFFF

    while i < n:
        p = d[i]
        i += 1
        tag, typ, dl = p >> 4, (p >> 2) & 3, (4 if (p & 3) == 3 else (p & 3))
        if dl > n - i:
            break                                                          # :200 truncated item: stop
        dat = d[i:i + dl]
        if typ == 1:
            if tag == 0: w["page"] = item_data(dat) & 0xFFFF
            elif tag == 1: w["lmin"] = item_data_signed(dat)
            elif tag == 2: w["lmax"] = item_data_signed(dat)
            elif tag == 7: w["size"] = item_data(dat) & 0xFF
            elif tag == 9: w["count"] = item_data(dat) & 0xFF
            elif tag == 8:
                w["rid"] = item_data(dat) & 0xFF
                w["cur"] = 0
                out["rid"] = w["rid"]
        elif typ == 2:
            if tag == 0:
                if len(w["usage"]) < 16:
                    w["usage"].append(item_data(dat) & 0xFFFF)
            elif tag == 1:
                w["umin"], w["rng"] = item_data(dat), True
            elif tag == 2:
                w["umax"], w["rng"] = item_data(dat), True                 # order of Min and Max does not matter (:246-253)
        elif typ == 0:
            if tag == 8:
                take_input()
            w["usage"], w["umin"], w["umax"], w["rng"] = [], 0, 0, False
        i += dl
    out["ok"] = (out["hat"]["found"] or (out["x"]["found"] and out["y"]["found"])) and out["b"][0]["found"] and out["b"][1]["found"]
    return out


def fmask(m):
    return (1 if m["hat"]["found"] else 0) | (2 if m["x"]["found"] else 0) | (4 if m["y"]["found"] else 0) | (8 if m["b"][0]["found"] else 0) | (16 if m["b"][1]["found"] else 0)


# ------------------------------------------------------------------ the selection (SPEC OP-5.2) and the projection (OP-5.3)
# Revision 5 (Domanda 7 b): one call per interface, for the FIRST joystick or gamepad collection; the others are only counted (ncoll). A refusal that the scan finds in the descriptor as a whole
# (syntax, an unbalanced item, an ID-less Input in a descriptor with IDs, a report longer than the MPS) is named before one that only the selected collection has (SPEC OP-4.6's order, kept).
def short_items(d):
    """list of (pos, type, tag, size_code, data); None if a long or truncated item is met (MALFORMED)."""
    its, i = [], 0
    while i < len(d):
        p = d[i]
        if p == 0xFE:
            return None
        n = 4 if (p & 3) == 3 else (p & 3)
        if i + 1 + n > len(d):
            return None
        its.append((i, (p >> 2) & 3, p >> 4, p & 3, d[i + 1:i + 1 + n]))
        i += 1 + n
    return its


def snapshot(g):
    def it(prefix, v):
        return bytes([prefix | 3]) + (v & 0xFFFFFFFF).to_bytes(4, "little")
    return it(0x04, g["page"]) + it(0x14, g["lmin"]) + it(0x24, g["lmax"]) + it(0x74, g["size"]) + it(0x94, g["count"])


def new_shadow():
    return dict(page=0, lmin=0, lmax=0, lmax_w=4, size=0, count=0, rid=0)       # lmax_w: the data width (1, 2 or 4) of the Logical Maximum item in force (C2-3)


def select(d, mps, scratch=None, clear=True):
    """OP-5.2 pass 1 for the FIRST joystick collection (revision 5). returns (verdict, info).
    info: ncoll, app, cands [(rid, refusal|None, bits, length)], span, its, bad_rid (MULTIPKT: the lowest Report ID whose report is longer than mps)."""
    info = {"ncoll": 0, "app": None, "cands": [], "span": None, "bad_rid": 0}

    def desc_refuse(v):                                                    # a refusal of the descriptor as a whole: pass 1 stops, nothing counted (the record prints 0/0 and app none)
        info.update(ncoll=0, app=None, cands=[])
        return v, info
    if len(d) > OP_DESC_MAX:
        return desc_refuse("long")
    its = short_items(d)
    if its is None:
        return desc_refuse("malformed")
    any_rid = any(t == 1 and tag == 8 for (_, t, tag, _, _) in its)
    g = new_shadow()
    stack, depth, delim, delim_seen = [], 0, False, False
    first_usage, first_top = None, None
    jcount, in_sel, sel_start, sel_end = 0, False, None, None
    cands, outside_ids, outside_noid, rid0_input = [], set(), False, False
    # C3-2: the report-length table is 256 uint16 entries in the caller's scratch (the first 512 bytes of the projection buffer, a union with it), ZEROED AT THE ENTRY OF EVERY CALL.
    # `scratch` stands for that storage: the caller may pass one list across calls and interfaces (it then holds the previous projection's bytes in the real glue); clear=False is the mutant "table not cleared".
    rep = scratch if scratch is not None else [0] * 256                    # Report ID -> Input bits, EVERY Input item of the descriptor, clamped at REP_CLAMP (C2-2)
    if clear:
        rep[:] = [0] * 256
    cref = None                                                            # the first refusal raised inside the selected collection (scan order)
    ext_first, ext_diff = None, False                                      # the pending 4-byte Usages' pages since the last Main item: the first page, and whether two differ (C2-1)
    for idx, (pos, t, tag, sc, data) in enumerate(its):
        if t == 1:
            v = item_data(data)
            if tag == 0: g["page"] = v & 0xFFFF
            elif tag == 1: g["lmin"] = item_data_signed(data)
            elif tag == 2: g["lmax"], g["lmax_w"] = item_data_signed(data), len(data)
            elif tag == 7: g["size"] = v
            elif tag == 9: g["count"] = v
            elif tag == 8:
                if v == 0 or v > 255:
                    return desc_refuse("malformed")
                g["rid"] = v
            elif tag == 10:
                if len(stack) >= OP_PUSH_MAX:
                    return desc_refuse("pushdeep")
                stack.append(dict(g))
            elif tag == 11:
                if not stack:
                    return desc_refuse("malformed")
                g = stack.pop()
        elif t == 2:
            if tag == 10:                                                  # Delimiter
                delim_seen = True
                if data and item_data(data) == 1:
                    if delim:
                        return desc_refuse("malformed")
                    delim = True
                elif data and item_data(data) == 0:
                    if not delim:
                        return desc_refuse("malformed")
                    delim = False
                else:
                    return desc_refuse("malformed")
            elif tag in (0, 1, 2):
                if tag == 0 and first_usage is None:
                    first_usage = (((item_data(data) >> 16) if len(data) == 4 else g["page"]), item_data(data) & 0xFFFF, len(data) == 4)
                if in_sel and len(data) == 4:
                    if tag in (1, 2):
                        cref = cref or "extusage"                          # a 4-byte Usage Minimum or Maximum: at the item
                    elif tag == 0:                                         # a 4-byte Usage: its page is compared at the Input item that consumes it (C2-1)
                        pg = item_data(data) >> 16
                        if ext_first is None:
                            ext_first = pg
                        elif pg != ext_first:
                            ext_diff = True
        else:
            if delim:
                return desc_refuse("malformed")                            # a Main item inside an open set
            if tag == 10:                                                  # Collection
                if depth == 0 and item_data(data) == 1:
                    if delim_seen:
                        return desc_refuse("malformed")                    # HID l.2135: no Delimiter on an Application collection's usage
                    if first_usage is None:
                        usage = (g["page"], 0xFFFF)                                  # N3-3: a top-level collection with no Usage item: usage 0xFFFF
                    else:
                        usage = (first_usage[0] if first_usage[2] else g["page"], first_usage[1])    # the page IN FORCE AT THE COLLECTION ITEM (C-9)
                    if first_top is None:
                        first_top = usage
                    if usage[0] == 1 and usage[1] in (4, 5):
                        if jcount == 0:                                    # the FIRST joystick or gamepad collection is the selected one; the others only count (Domanda 7 b)
                            in_sel, sel_start = True, idx
                            info["app"] = usage
                        jcount += 1
                depth += 1
            elif tag == 12:
                if depth == 0:
                    return desc_refuse("malformed")
                depth -= 1
                if depth == 0 and in_sel:
                    in_sel, sel_end = False, idx
            elif tag == 8:                                                 # Input
                r = g["rid"]
                rep[r] = min(rep[r] + g["size"] * g["count"], REP_CLAMP)      # the true size in untruncated arithmetic, saturating (C2-2)
                if r == 0:
                    rid0_input = True                                      # descriptor-wide (C2-4): in or out of the selected collection
                if in_sel:
                    if g["size"] == 0 and g["count"] > 0:
                        cref = cref or "malformed"                         # a field of no bits (collection-level)
                    if ext_first is not None and (ext_diff or ext_first != g["page"]):
                        cref = cref or "extusage"                          # C2-1: the page in force AT THIS INPUT
                    c = next((c for c in cands if c[0] == r), None)
                    if c is None:
                        if len(cands) == OP_RID_MAX:
                            cref = cref or "torid"
                        else:
                            c = [r, None]
                            cands.append(c)
                    if c is not None and c[1] is None and (g["size"] > 255 or g["count"] > 255):
                        c[1] = "fieldbig"
                elif r == 0:
                    outside_noid = True
                else:
                    outside_ids.add(r)
            first_usage, delim_seen, ext_first, ext_diff = None, False, None, False
    # ---- end of pass 1: the checks of the descriptor as a whole, in this order (the first that fires is the verdict)
    if depth != 0 or delim:
        return desc_refuse("malformed")
    if rid0_input and any_rid:
        return desc_refuse("malformed")                                    # C2-4
    info["ncoll"] = jcount                                                 # the scan completed: ncoll, app and the candidates are known from here on
    info["first_top"] = first_top
    bad = [r for r, bits in enumerate(rep) if bits and (1 if r else 0) + (bits + 7) // 8 > mps]
    if jcount > 0 and bad:                                                 # C2-2: a report of the descriptor longer than one packet, whatever its collection or ID
        info.update(bad_rid=bad[0], cands=[[c[0], c[1], rep[c[0]], 0] for c in cands] if cands else [])
        return "multipkt", info
    if jcount == 0:
        info["app"] = first_top
        return "notjoy", info
    # ---- the results that concern the selected collection
    if cref:
        return cref, info                                                  # cands stays [] (cand=0) for a refusal raised during the scan
    if not cands:
        cands = [[0, None]]
    out = []
    for r, ref in cands:
        if (r == 0 and outside_noid) or (r != 0 and r in outside_ids):
            info["cands"] = []
            return "malformed", info                                       # the selected collection shares a report with another top-level collection
        bits = rep[r]
        length = (1 if r else 0) + (bits + 7) // 8
        if ref is None and length > min(mps, COPY_MAX):
            ref = "multipkt"                                               # the 64-byte copy bound (OP-7.3 (b)); longer than mps is refused above
        out.append((r, ref, bits, length))
    info["span"] = (sel_start, sel_end)
    info["its"] = its
    info["cands"] = out
    return "ok", info


def project(info, d, c):
    """OP-5.3 pass 2 for candidate c. returns the projection bytes, or None when it exceeds PROJ_CAP (LONG)."""
    its = info["its"]
    a, b = info["span"]
    g = new_shadow()
    stack, out, in_set, kept = [], bytearray(), False, 0
    wl = None                                                              # the Logical Maximum the WALK holds at this point of the output (C2-3)

    def emit_snapshot():
        nonlocal wl
        out.extend(snapshot(g))
        wl = g["lmax"]
    for idx, (pos, t, tag, sc, data) in enumerate(its):
        raw = bytes([(tag << 4) | (t << 2) | sc]) + data
        inside = a <= idx <= b
        if idx == a:
            emit_snapshot()
            if c:
                out += bytes([0x85, c])
        if t == 1:
            v = item_data(data)
            if tag == 0: g["page"] = v & 0xFFFF
            elif tag == 1: g["lmin"] = item_data_signed(data)
            elif tag == 2: g["lmax"], g["lmax_w"] = item_data_signed(data), len(data)
            elif tag == 7: g["size"] = v
            elif tag == 9: g["count"] = v
            elif tag == 8: g["rid"] = v
            elif tag == 10:
                stack.append(dict(g))
                continue
            elif tag == 11:
                g = stack.pop()
                if inside:
                    emit_snapshot()
                continue
            if tag == 8:
                continue                                                   # Report ID items are dropped
            if inside:
                out += raw
                if tag == 2:
                    wl = item_data_signed(data)
            continue
        if not inside:
            continue
        if t == 2 and tag == 10:
            in_set = item_data(data) == 1
            kept = 0
            continue
        if t == 2 and tag in (0, 1, 2) and in_set:
            if tag == 0 and kept == 0: kept = 1
            elif tag == 1 and kept == 0: kept = 2
            elif tag == 2 and kept == 2: kept = 1
            else: continue
            out += raw
            continue
        if t == 0 and tag == 8:
            if g["rid"] != c:
                raw = bytes([0xB0 | sc]) + data                            # Input -> Feature, same length
            else:                                                          # C2-3: the W8 repair, where the item's width is still known
                want = g["lmax"]
                if g["lmin"] >= 0 and g["lmax"] < 0 and g["lmax_w"] in (1, 2):
                    v = g["lmax"] & ((1 << (8 * g["lmax_w"])) - 1)
                    if g["size"] >= 32 or v <= (1 << g["size"]) - 1:       # C3-1: repair only a maximum the field CAN reach; else the walk keeps its value (the Pico's dead axis)
                        want = v
                if want != wl:
                    out += bytes([0x27]) + (want & 0xFFFFFFFF).to_bytes(4, "little")
                    wl = want
        out += raw
    return bytes(out) if len(out) <= PROJ_CAP else None


def predict(d, mps=COPY_MAX):
    """the ONE per-interface result {coll, verdict, app, rid, ncand, plen, f, ncoll}, in a list of one (the shape of the earlier revisions): the PADCLS fields of every verdict are those of SPEC OP-11.1's table.
    Revision 5: no loop over collections and no budget (at most 4 candidates, so at most 4 projections and 4 walks, OP-10.3)."""
    sc = [0] * 256                                                         # the report-length table of the caller's scratch, zeroed at the entry of the call (C3-2)
    v, info = select(d, mps, sc)
    ncoll = info["ncoll"]
    r = {"coll": 0, "verdict": v, "app": info.get("app"), "rid": 0, "ncand": len(info.get("cands", [])), "plen": 0, "f": 0, "ncoll": ncoll}
    if v != "ok":
        r["rid"] = info.get("bad_rid", 0) if v == "multipkt" else 0
        return [r]
    first_ref, win = None, None
    for (rid, ref, bits, length) in info["cands"]:
        if ref is not None:
            first_ref = first_ref or (ref, rid)
            continue
        proj = project(info, d, rid)
        if proj is None:
            first_ref = first_ref or ("long", rid)
            continue
        m = walk(proj)
        if m["ok"]:
            win = (rid, proj, m)
            break
    if win:
        r.update(verdict="driven", rid=win[0], plen=len(win[1]), f=fmask(win[2]), map=win[2])
    elif first_ref:
        r.update(verdict=first_ref[0], rid=first_ref[1])
    else:
        r.update(verdict="struct")
    return [r]


def pad_line(slot, ifn, r, srclen, mps):
    app = "none" if r["app"] is None else "%x:%s" % (r["app"][0], "-" if r["app"][1] is None else "%x" % r["app"][1])
    return ("[USBH] padcls slot=%d if=%d coll=%d/%d verdict=%s app=%s rid=%d cand=%d extra=%d len=%d/%d mps=%d f=0x%02x"
            % (slot, ifn, r["coll"], r["ncoll"], r["verdict"], app, r["rid"], r["ncand"], max(0, r["ncoll"] - 1), srclen, r["plen"], mps, r["f"]))


# ------------------------------------------------------------------ the report
RECEIVER_IDS = {(177, 0x271D): "if1", (20, 0x6BA): "if2"}      # R0568/R0573's record (logs/r0573_s3a_f.log:187-188)


def report(log_text, out=print, ids=RECEIVER_IDS):
    groups, hid, rds, ifs, devs = parse_log(log_text)
    rc = 0
    if not groups:
        out("no rdesc records in the log (R0574's S3b was not run with the dump, or the log is from another image)")
        return 1
    ident = {}
    driven = []
    for g in groups:
        d, notes = reassemble(g)
        slot, ifn = g["key"]
        out("slot=%d if=%d: %d bytes reassembled (len= says %d)" % (slot, ifn, len(d), g["len"]))
        for nn in notes:
            out("  NOTE " + nn)
        rl, rs = g["hid"] if g["hid"] else (None, None)
        ident[(rl, rs)] = (slot, ifn)
        if g["hid"]:
            out("  hid record: rdlen=%d rdsum=0x%08x" % (rl, rs))
        else:
            out("  no preceding hid LEN record for this (slot, if): the sum is not checked")
        mps = g["if"][2] if g["if"] else COPY_MAX
        out("  if record: %s" % ("cls=%d/%d/%d mps=%d" % (g["if"][1] + (g["if"][2],)) if g["if"] else "none (mps assumed 64)"))
        if g["len"] > DUMP_MAX:
            out("  NOT CHECKABLE FROM THE LOG: the descriptor has %d bytes and the dump carries %d; no verdict is predicted (SPEC OP-11.5)" % (g["len"], DUMP_MAX))
            out("  (the reader shows the board's verdict as INFORMATION)")
            continue
        if len(d) != g["len"]:
            out("  MISMATCH: byte count differs from len= (a printer or a log fault, not a verdict): no prediction")
            rc = max(rc, 2)
            continue
        if g["hid"]:
            out("  byte sum 0x%08x -> %s" % (sum(d), "equal" if (rl == g["len"] and sum(d) == rs) else "DIFFERENT (a printer or a log fault): no prediction"))
            if not (rl == g["len"] and sum(d) == rs):
                rc = max(rc, 2)
                continue
        for r in predict(d, mps):
            out("  PREDICTED " + pad_line(slot, ifn, r, len(d), mps))
            if r["verdict"] == "driven":
                driven.append((slot, ifn, r["coll"]))
        out("  bytes: " + d.hex())
    # step 2: the receiver's identities
    k1, k2 = sorted(ids)
    has1, has2 = k1 in ident, k2 in ident
    out("receiver identity: if1 (%d B / 0x%x) %s; if2 (%d B / 0x%x) %s" % (k1 + (("at slot=%d if=%d" % ident[k1]) if has1 else "NOT in the log",) + k2 + (("at slot=%d if=%d" % ident[k2]) if has2 else "NOT in the log",)))
    if not (has1 and has2):
        out("NO interface of the log has the receiver's identity: a different device or firmware; nothing above is read as the receiver's (exit 3)")
        rc = max(rc, 3)
    # px_walk's expected value: the LEN records of class 3/0/0 interfaces of non-named devices
    n_walk = 0
    for k, recs in hid.items():
        for (ln, _, _, dv) in recs:                                        # N2-3: each LEN record is attributed to the device and the `if` record in force AT ITS OWN LOG LINE
            before = [t for t in ifs.get(k, []) if t[0] < ln]
            ifr = before[-1] if before else (ifs.get(k) or [(0, None, 0)])[0]
            if ifr[1] == (3, 0, 0) and dv != NAMED:
                n_walk += 1
    stalls = sum(1 for k, v in rds.items() for (_, s) in v if s in ("stall", "skip"))
    out("expected px_walk = %d (the hid LEN records of class 3/0/0 interfaces of non-named devices); %d rd=stall/skip records have no LEN record and are NOT counted" % (n_walk, stalls))
    if driven and (has1 or has2):
        recv = [t for t in driven if ident.get(k1) == t[:2] or ident.get(k2) == t[:2]]
        if recv:
            out("THE RECEIVER'S INTERFACE IS PREDICTED DRIVEN (%s): THE RELEASE GOES BACK TO THE OWNER BEFORE GATE 3 (SPEC OP-12.5)" % recv)
            rc = max(rc, 4)
    return rc


# ------------------------------------------------------------------ fixtures
def H(s):
    return bytes.fromhex(s.replace(" ", ""))


def gamepad(total_bits, rid=0, extra=""):
    """hat (4) + 2 buttons (2) + 2 pad bits = 8 bits, then constant padding to total_bits, one item per 255 bits; synthetic, SPEC OP-15.3."""
    d = H("05 01 09 05 A1 01") + (bytes([0x85, rid]) if rid else b"")
    d += H("05 01 09 39 15 00 25 07 75 04 95 01 81 42  05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02  75 01 95 02 81 01")
    pad = total_bits - 8
    while pad > 0:
        n = min(pad, 255)
        d += bytes([0x75, 1, 0x95, n, 0x81, 1])
        pad -= n
    return d + H(extra) + b"\xC0"


CPRO = H("05 01 09 05 a1 01 15 00 25 01 35 00 45 01 75 01 95 0f 05 09 19 01 29 0f 81 02 95 01 81 01 05 01 25 07 46 3b 01 75 04 95 01 65 14 09 39 81 42 65 00 95 01 81 01 26 ff 00 46 ff 00 09 30 09 31 09 32 09 35 75 08 95 04 81 02 05 02 15 00 26 ff 00 09 c4 09 c5 95 02 75 08 81 02 05 08 09 43 15 00 26 ff 00 35 00 46 ff 00 75 08 95 01 91 82 09 44 91 82 09 45 91 82 09 46 91 82 c0")
MOUSE = H("05 01 09 02 A1 01 09 01 A1 00 05 09 19 01 29 03 15 00 25 01 95 03 75 01 81 02 95 01 75 05 81 01 05 01 09 30 09 31 15 81 25 7F 75 08 95 02 81 06 C0 C0")
D1 = H("05 01 09 04 A1 01 05 01 09 01 A1 00 15 81 25 7F 75 08 95 02 A4 09 30 09 31 81 02 09 39 15 00 25 03 35 00 46 0E 01 65 14 95 01 75 04 81 42 15 00 25 01 95 02 75 01 05 09 19 01 29 02 65 00 81 02 C0 19 03 29 04 81 02 B4 09 32 95 01 81 02 C0")
TWOID = H("05 01 09 04 A1 01 85 01 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 95 06 81 01 85 02 05 01 09 39 15 00 25 07 75 04 95 01 81 42 75 04 81 01 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0")
XY255 = H("05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 08 95 02 81 02 05 09 19 01 29 02 25 01 75 01 95 02 81 02 C0")                                 # P2-B (probe2.c lmax1)
RC256 = H("05 01 09 05 A1 01 06 00 FF 09 01 15 00 26 FF 00 75 08 96 00 01 81 02 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0")  # P2-A
UMAXMIN = H("05 01 09 05 A1 01 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 29 02 19 01 15 00 25 01 75 01 95 02 81 02 C0")                         # Usage Maximum BEFORE Minimum
DELIM = H("05 01 09 05 A1 01 A9 01 09 30 09 32 A9 00 09 31 15 00 26 FF 00 75 08 95 02 81 02 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0")      # X (alt Z) then Y
TWOCOLL = H("05 01 09 05 A1 01 85 01 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0 "
            "05 01 09 04 A1 01 85 02 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0")
SAMEID = H("05 01 09 05 A1 01 85 01 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0 "
           "05 01 09 04 A1 01 85 01 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0")
RC256B = H("05 01 09 05 A1 01 06 00 FF 09 01 15 00 25 01 75 01 96 00 01 81 02 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0")   # Report Count 256 of one bit before the hat
PAGE_A = H("05 01 09 05 05 09 A1 01 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0")                     # 09 05 05 09 A1 01: page 9
PAGE_B = H("05 09 09 05 05 01 A1 01 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0")                     # page 1 at the Collection: a Game Pad


def log_of(fixtures, mps=None, extra_lines=()):
    log = []
    for n, (slot, ifn, d, m) in enumerate(fixtures):
        log.append("[USBH] hid t=10 slot=%d if=%d rdlen=%d rdsum=0x%08x #%d" % (slot, ifn, len(d), sum(d), n))
        for k in range(0, min(len(d), 256), 16):
            log.append("[USBH] rdesc t=11 slot=%d if=%d off=%d len=%d hex=%s #%d" % (slot, ifn, k, len(d), d[k:k + 16].hex(), n))
        log.append("[USBH] if t=12 slot=%d if=%d cls=3/0/0 ep=0x8%d mps=%d bint=1 ival=3 ring=B ce=1 #%d" % (slot, ifn, ifn + 1, m, n))
    log += list(extra_lines)
    return "\n".join(log)


def selftest():
    def v1(d, mps=64):
        return predict(d, mps)[0]
    # 1. the logged and standard fixtures
    r = v1(CPRO)
    assert (r["verdict"], r["f"], r["rid"], r["ncand"]) == ("driven", 0x1F, 0, 1), r
    assert r["plen"] == 25 + (123 - 4), r["plen"]                                  # snapshot 5 x 5 bytes + every item from the Collection item (hand-derived)
    assert len(CPRO) == 123 and sum(CPRO) == 0x1CB7
    assert walk(CPRO)["hat"]["off"] == 16 and walk(CPRO)["b"][0]["off"] == 0       # R0574's map, hand-decoded (MJ-7.8): the bare walk
    assert project(select(CPRO, 64)[1], CPRO, 0) and walk(project(select(CPRO, 64)[1], CPRO, 0))["hat"]["off"] == 16   # identity property
    assert v1(MOUSE)["verdict"] == "notjoy" and walk(MOUSE)["ok"]                  # W1: the bare walk accepts the mouse
    r = v1(D1)
    assert r["verdict"] == "driven" and r["plen"] == 25 + (len(D1) - 4) - 1 - 1 + 25, r      # D.1 has a Push and a Pop: its own case (N-8)
    r = v1(TWOID)
    assert (r["verdict"], r["rid"], r["ncand"]) == ("driven", 2, 2), r
    # 2. the reviewer's probes (C-2 a, C-4/W8)
    assert walk(RC256)["ok"] and walk(RC256)["hat"]["off"] == 0                    # the bare walk's wrong map: hat at bit 0 (truth 2048)
    assert v1(RC256)["verdict"] == "multipkt" and v1(RC256, 512)["verdict"] == "fieldbig"   # revision 3: its report is 257 bytes: longer than a 64-byte packet (descriptor-level MULTIPKT; revision 2 said FIELDBIG), and at MPS 512 only FIELDBIG refuses it
    assert v1(RC256B)["verdict"] == "fieldbig" and walk(RC256B)["ok"] and walk(RC256B)["hat"]["off"] == 0       # 256 one-bit fields (32 bytes) fit a packet: only FIELDBIG refuses; the bare walk misreads
    assert walk(XY255)["xmax"] == -1                                               # W8 on the bare walk
    r = v1(XY255)
    assert r["verdict"] == "driven" and r["map"]["xmax"] == 255 and r["map"]["ymax"] == 255, r
    # 3. C-9: the page is bound at the Collection item
    assert v1(PAGE_A)["verdict"] == "notjoy" and v1(PAGE_B)["verdict"] == "driven"
    # 4. the old script's Usage Maximum before Minimum (C-11 b)
    assert walk(UMAXMIN)["ok"] and v1(UMAXMIN)["verdict"] == "driven"
    # 5. Delimiter sets (W7): the bare walk misbinds, the projection keeps the first usage
    assert not walk(DELIM)["ok"]
    r = v1(DELIM)
    assert r["verdict"] == "driven" and r["f"] & 6 == 6, r
    # 6. C-3: the report length against min(MPS, 64): no ID 64 data bytes / ID 63 data bytes
    assert v1(gamepad(512), 64)["verdict"] == "driven" and v1(gamepad(513), 64)["verdict"] == "multipkt"
    assert v1(gamepad(504, rid=1), 64)["verdict"] == "driven" and v1(gamepad(505, rid=1), 64)["verdict"] == "multipkt"   # revision 1 passed 505..512
    assert v1(gamepad(512), 512)["verdict"] == "driven" and v1(gamepad(513), 512)["verdict"] == "multipkt"               # the 64-byte copy
    assert v1(gamepad(64), 8)["verdict"] == "driven" and v1(gamepad(72), 8)["verdict"] == "multipkt"                      # 8 bytes pass, 9 do not
    assert v1(gamepad(80), 8)["verdict"] == "multipkt"                                                                    # HID 8.4's own 10-byte example
    # 7. refusals
    assert v1(bytes(1025))["verdict"] == "long"
    assert v1(H("05 01 09 05 A1 01 FE 01 00 00 C0"))["verdict"] == "malformed"     # long item
    assert v1(H("05 01 09 05 A1 01"))["verdict"] == "malformed"                    # unbalanced
    assert v1(H("05 01 09 05 A1 01 05"))["verdict"] == "malformed"                 # truncated
    assert v1(H("05 01 09 05 A1 01 75 00 95 04 81 02 C0"))["verdict"] == "malformed"      # Report Size 0
    assert v1(H("05 01 09 05 A1 01 85 00 C0"))["verdict"] == "malformed"           # Report ID 0
    assert v1(H("A4 A4 A4 A4 A4 05 01 09 05 A1 01 C0"))["verdict"] == "pushdeep"
    assert v1(H("05 01 09 05 A1 01 0B 01 00 09 00 05 01 09 39 15 00 25 07 75 04 95 01 81 42 C0"))["verdict"] == "extusage"   # a 4-byte usage of page 9 consumed by an Input under page 1
    assert v1(H("05 01 09 05 A1 01 1B 00 00 01 00 2B 07 00 01 00 15 00 25 07 75 04 95 01 81 42 C0"))["verdict"] == "extusage"       # 4-byte Min/Max
    assert v1(H("05 01 09 05 A1 01 85 01 81 02 85 02 81 02 85 03 81 02 85 04 81 02 85 05 81 02 C0"))["verdict"] == "torid"
    assert v1(H("05 01 09 05 A1 01 85 01 75 08 95 04 81 02 81 02 C0")) ["verdict"] != "driven"
    # 8. more than 16 usages: silently dropped as on the Pico (no USAGEQ): STRUCT here (no hat/XY inside the queue), not a refusal
    assert v1(H("05 01 09 05 A1 01 " + "09 30 " * 17 + "75 08 95 11 81 02 C0"))["verdict"] == "struct"
    # 9. several collections of one interface (revision 5, Domanda 7 b): ONE record, the FIRST collection driven, the others counted in `extra`; and the shared-report rule
    rs = predict(TWOCOLL, 64)
    assert [(x["coll"], x["ncoll"], x["verdict"], x["rid"]) for x in rs] == [(0, 2, "driven", 1)], rs
    assert pad_line(1, 1, rs[0], len(TWOCOLL), 64).split(" cand=")[1].startswith("1 extra=1 "), pad_line(1, 1, rs[0], len(TWOCOLL), 64)
    assert predict(SAMEID, 64)[0]["verdict"] == "malformed"
    # 10. the adversarial descriptors (C-8): refused before any walk
    timea = H("05 01 09 05 A1 01") + H("75 01 95 FF 81 02") * ((1023 - 7) // 6) + b"\xC0"
    assert len(timea) <= 1024 and v1(timea)["verdict"] == "multipkt"
    # 11. the log: reassembly, identity, px_walk's expected value, the stall and skip rows, > 256 bytes, a DRIVEN receiver
    fx = [(1, 1, MOUSE, 16), (1, 2, CPRO, 64)]
    out = []
    rc = report(log_of(fx, extra_lines=["[USBH] dev t=1 slot=1 id=2 addr=2 speed=fs vid=0x3151 pid=0x4011 cls=0/0/0 #1",
                                        "[USBH] hid t=20 slot=1 if=3 rd=stall cc=6 #9", "[USBH] hid t=21 slot=1 if=4 rd=skip #10"]), out.append)
    text = "\n".join(out)
    assert "expected px_walk = 2" in text and "2 rd=stall/skip records" in text, text      # the stalled and the skipped interface are not counted
    assert "NO interface of the log has the receiver's identity" in text and rc == 3        # step 2: the real identities are absent from these fixtures
    # the same log with the identities of the fixtures standing for the receiver's: step 2 passes, MOUSE is NOTJOY (exit 0), CPRO is DRIVEN (exit 4)
    ids = {(len(MOUSE), sum(MOUSE)): "if1", (len(CPRO), sum(CPRO)): "if2"}
    out = []
    rc = report(log_of(fx), out.append, ids=ids)
    text = "\n".join(out)
    assert "PREDICTED [USBH] padcls slot=1 if=1 coll=0/0 verdict=notjoy app=1:2" in text, text
    assert "PREDICTED [USBH] padcls slot=1 if=2 coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=123/144 mps=64 f=0x1f" in text, text
    assert "THE RELEASE GOES BACK TO THE OWNER" in text and rc == 4, (rc, text)
    out = []
    rc = report(log_of([(1, 1, MOUSE, 16), (1, 2, XY255, 8)]), out.append, ids={(len(MOUSE), sum(MOUSE)): "if1", (len(XY255), sum(XY255)): "if2"})
    assert rc == 4                                                                          # a DRIVEN X/Y pad is a DRIVEN receiver interface too
    out = []
    rc = report(log_of([(1, 1, MOUSE, 16), (1, 2, gamepad(512), 8)]), out.append, ids={(len(MOUSE), sum(MOUSE)): "if1", (len(gamepad(512)), sum(gamepad(512))): "if2"})
    assert "verdict=multipkt" in "\n".join(out) and rc == 0                                # at mps=8 the 64-byte report is refused, not driven
    big = H("05 01 09 05 A1 01") + H("05 06 09 00 75 08 95 01 81 02") * 28 + b"\xC0"           # 300 bytes: more than the dump
    assert len(big) > 256
    out = []
    rc = report(log_of([(1, 1, big, 16)]), out.append)
    assert any("NOT CHECKABLE FROM THE LOG" in x for x in out) and not any("PREDICTED" in x for x in out), out
    out = []
    rc = report("", out.append)
    assert rc == 1
    # 12. Gate 2 attempt 2 (revision 3): the reviewer's probes A-H and their fixed rules (docs/gate2/response_2.md, response_2_probes.txt)
    GPT = "05 01 09 39 15 00 25 07 75 04 95 01 81 42 75 04 95 01 81 01"
    BT2 = "05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 06 95 01 81 01"
    GP1 = H("05 01 09 05 A1 01 85 01 " + GPT + " " + BT2 + " C0")
    A = H("05 01 09 05 A1 01 " + GPT + " 05 01 0B 30 00 01 00 05 09 15 00 26 FF 00 75 08 95 01 81 02 19 01 29 01 25 01 75 01 95 01 81 02 75 07 95 01 81 01 C0")
    assert v1(A)["verdict"] == "extusage"                                                  # C2-1 probe A: the page is compared at the Input item (page 9 in force, extended page 1)
    A2 = H("05 01 09 05 A1 01 " + GPT + " 0B 01 00 09 00 05 09 15 00 25 01 75 01 95 01 81 02 19 02 29 02 95 01 81 02 75 06 95 01 81 01 C0")
    assert v1(A2)["verdict"] == "driven"                                                   # C2-1 mirror: extended page 9, Usage Page 9 in force at the Input: the pages agree
    assert v1(H("05 01 09 05 A1 01 " + GPT + " 0B 01 00 09 00 0B 30 00 01 00 05 09 15 00 25 01 75 01 95 02 81 02 C0"))["verdict"] == "extusage"      # two different pending pages: one of them differs from the page in force
    assert v1(H("05 01 09 05 A1 01 " + GPT + " 0B 01 00 09 00 05 09 " + BT2 + " C0"))["verdict"] == "driven"                                          # a pending page cleared by a Main item is not carried over
    VEND = lambda n: H("06 00 FF 09 01 A1 01 85 02 09 01 15 00 26 FF 00 75 08 95 %02X 81 02 C0" % n)
    r = predict(GP1 + VEND(100), 64)
    assert len(r) == 1 and (r[0]["verdict"], r[0]["rid"], r[0]["coll"], r[0]["ncoll"]) == ("multipkt", 2, 0, 1), r             # C2-2 probe C: a FOREIGN report of 101 bytes
    assert v1(GP1 + VEND(63))["verdict"] == "driven" and v1(GP1 + VEND(64))["verdict"] == "multipkt"                             # 64 bytes with its ID fit one packet, 65 do not
    assert v1(GP1 + VEND(100), 512)["verdict"] == "driven"                                                                       # at MPS 512 the same report is one packet
    assert v1(GP1 + H("06 00 FF 09 01 A1 01 85 02 09 01 77 FF FF FF FF 97 FF FF FF FF 81 02 C0"))["verdict"] == "multipkt"       # saturation: no overflow
    D = H("05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 10 95 02 81 02 05 09 19 01 29 02 25 01 75 01 95 02 81 02 75 06 95 01 81 01 C0")
    r = v1(D)
    assert r["verdict"] == "driven" and (r["map"]["xmax"], r["map"]["ymax"]) == (255, 255) and r["plen"] == 67, r                  # C2-3 probe D: 16-bit field, one-byte maximum: 255, not 65,535
    assert v1(D.replace(b"\x25\xFF", b"\x26\xFF\xFF"))["map"]["xmax"] == 65535                                                    # a two-byte maximum 0xFFFF: 65,535
    assert v1(H("05 01 09 05 A1 01 09 30 09 31 15 00 25 80 75 08 95 02 81 02 " + BT2 + " C0"))["map"]["xmax"] == 128                 # 8-bit field, `25 80`: 128
    assert v1(H("05 01 09 05 A1 01 09 30 09 31 15 81 25 7F 75 08 95 02 81 02 " + BT2 + " C0"))["map"]["xmin"] == -127                 # a signed range is left alone
    r = predict(MOUSE + GP1, 64)
    assert len(r) == 1 and (r[0]["verdict"], r[0]["coll"], r[0]["ncoll"], r[0]["app"]) == ("malformed", 0, 0, None), r             # C2-4 probe B: an ID-less Input in ANOTHER collection
    assert v1(MOUSE)["verdict"] == "notjoy"                                                                                        # (a descriptor with no Report ID at all is untouched)
    G = H("05 01 09 05 A1 01 85 01 1B 01 00 09 00 2B 02 00 09 00 " + GPT + " 75 01 95 02 81 02 C0") + H("05 01 09 04 A1 01 85 02 " + GPT + " " + BT2 + " C0")
    r = predict(G, 64)
    assert [(x["coll"], x["ncoll"], x["verdict"], x["rid"], x["ncand"], x["plen"], x["f"]) for x in r] == [(0, 2, "extusage", 0, 0, 0, 0)], r   # probe G under Domanda 7 b: the first collection refused, the second NOT tried (counted)
    GR = H("05 01 09 04 A1 01 85 02 " + GPT + " " + BT2 + " C0 ") + H("05 01 09 05 A1 01 85 01 1B 01 00 09 00 2B 02 00 09 00 " + GPT + " 75 01 95 02 81 02 C0")
    assert [(x["coll"], x["ncoll"], x["verdict"], x["rid"], x["f"]) for x in predict(GR, 64)] == [(0, 2, "driven", 2, 0x19)]               # probe G reversed: the first is good, the refused second is only counted
    GU = H("05 01 09 04 A1 01 85 01 " + GPT + " " + BT2 + " C0 05 01 09 04 A1 01 85 02 " + GPT + " " + BT2)
    r = predict(GU, 64)
    assert len(r) == 1 and (r[0]["verdict"], r[0]["coll"], r[0]["ncoll"], r[0]["app"], r[0]["ncand"]) == ("malformed", 0, 0, None, 0), r   # C2-5: a descriptor-level fault ends the interface, ONE record
    GS = H("05 01 09 05 A1 01 85 01 " + GPT + " " + BT2 + " C0 05 01 09 04 A1 01 85 01 " + GPT + " " + BT2 + " C0 05 01 09 04 A1 01 85 03 " + GPT + " " + BT2 + " C0")
    assert [(x["coll"], x["verdict"]) for x in predict(GS, 64)] == [(0, "malformed")]                                            # the shared report: collection 0 shares ID 1 with collection 1 (the third is only counted)
    GS2 = H("05 01 09 05 A1 01 85 01 " + GPT + " " + BT2 + " C0 05 01 09 04 A1 01 85 03 " + GPT + " " + BT2 + " C0 05 01 09 04 A1 01 85 03 " + GPT + " " + BT2 + " C0")
    assert [(x["coll"], x["verdict"], x["rid"]) for x in predict(GS2, 64)] == [(0, "driven", 1)]                                  # a shared report BETWEEN the others does not touch collection 0
    r = predict(GP1 + VEND(100), 64)[0]
    assert pad_line(1, 1, r, 74, 64) == "[USBH] padcls slot=1 if=1 coll=0/1 verdict=multipkt app=1:5 rid=2 cand=1 extra=0 len=74/0 mps=64 f=0x00"     # the fields after a refusal, OP-11.1's table
    dh = b""
    for k in range(8):
        dh += H("05 01 09 04 A1 01 75 01")
        for j in range(4):
            dh += bytes([0x85, 4 * k + j + 1]) + H("95 FC 81 03 81 03")
        dh += b"\xC0"
    r = predict(dh, 64)
    assert [(x["verdict"], x["ncoll"], x["ncand"]) for x in r] == [("struct", 8, 4)], r                                           # probe H's shape under Domanda 7 b: collection 0 only, at most 4 projections and 4 walks, 7 collections counted
    assert pad_line(1, 1, r[0], len(dh), 64).split(" cand=")[1].startswith("4 extra=7 "), pad_line(1, 1, r[0], len(dh), 64)
    r = predict(TWOCOLL, 64)
    assert [x["verdict"] for x in r] == ["driven"]
    E = H("05 01 09 05 A1 01 A9 01 09 01 09 02 A9 00 A1 00 " + GPT + " " + BT2 + " C0 C0")
    assert v1(E)["verdict"] == "driven"                                                    # C2-8 b: a Delimiter set before a Physical collection is not refused (HID l.2135)
    assert v1(H("A9 01 09 05 09 04 A9 00 05 01 A1 01 " + GPT + " " + BT2 + " C0"))["verdict"] == "malformed"       # ... one before an Application collection is
    F = H("05 01 09 05 A1 01 " + "A4 B4 " * 45 + GPT + " " + BT2 + " C0")
    assert v1(F)["verdict"] == "long" and v1(H("05 01 09 05 A1 01 " + "A4 B4 " * 3 + GPT + " " + BT2 + " C0"))["verdict"] == "driven"   # C2-8 a: a projection over 1,024 bytes is LONG
    assert v1(H("05 01 09 05 A1 01 05 01 09 90 09 91 09 92 09 93 15 00 25 01 75 01 95 04 81 02 " + BT2 + " C0"))["verdict"] == "struct"    # C2-9: the D-pad usages are NOT driven (Domanda 9)
    # LEN records follow the device in force at their own log line (N2-3)
    lg = log_of([(1, 1, MOUSE, 16), (1, 2, TWOID, 8)])
    lg = "[USBH] dev t=1 slot=1 id=2 addr=2 speed=fs vid=0x3151 pid=0x4011 cls=0/0/0 #0\n" + lg + "\n[USBH] dev t=90 slot=1 id=5 addr=5 speed=fs vid=0x0079 pid=0x181c cls=0/0/0 #50\n[USBH] hid t=91 slot=1 if=0 rd=named #51"
    out = []
    report(lg, out.append)
    assert any("expected px_walk = 2" in x for x in out), out
    # 13. Gate 2 attempt 3 (revision 4): C3-1 the W8 repair only when the maximum fits the field; C3-2 the length table zeroed at every call
    b1 = H("05 01 09 05 A1 01 09 30 09 31 15 00 26 FF FF 75 08 95 02 81 02 " + BT2 + " C0")                  # 8-bit X/Y, maximum written `26 FF FF` = 65,535 > 255: NOT repaired
    r = v1(b1)
    assert r["verdict"] == "driven" and (r["map"]["xmax"], r["map"]["ymax"]) == (-1, -1), r                  # the walk keeps its value: the Pico's dead axis (b1 of blind_review_3)
    b2 = H("05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 04 95 02 81 02 " + BT2 + " C0")                      # 4-bit X/Y, `25 FF` = 255 > 15: not repaired
    assert v1(b2)["map"]["xmax"] == -1
    assert v1(H("05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 08 95 02 81 02 " + BT2 + " C0"))["map"]["xmax"] == 255     # fits exactly (255 = 2^8 - 1): repaired
    assert v1(H("05 01 09 05 A1 01 09 30 09 31 15 00 25 80 75 07 95 02 81 02 " + BT2 + " C0"))["map"]["xmax"] == -128    # 128 > 2^7 - 1: not repaired
    assert v1(H("05 01 09 05 A1 01 09 30 09 31 15 00 25 7F 75 07 95 02 81 02 " + BT2 + " C0"))["map"]["xmax"] == 127     # a positive one-byte maximum is not a W8 shape
    assert v1(D.replace(b"\x25\xFF", b"\x26\xFF\xFF"))["map"]["xmax"] == 65535                                         # 16-bit field, `26 FF FF`: fits: repaired
    assert v1(H("05 01 09 05 A1 01 09 30 09 31 15 00 26 FF FF 75 20 95 02 81 02 " + BT2 + " C0"))["map"]["xmax"] == 65535  # Report Size >= 32 always fits
    r = v1(H("05 01 A1 01 C0"))                                                                               # N3-3: no Usage item on the collection: app=1:ffff
    assert r["verdict"] == "notjoy" and pad_line(1, 1, r, 5, 64).split(" app=")[1].split()[0] == "1:ffff", r
    # C3-2: one scratch carried from interface to interface (the real storage holds the previous interface's projection); the clear at the entry of the call is what makes the next call independent
    GA = H("05 01 09 04 A1 01 85 01 " + GPT + " " + BT2 + " C0 05 01 09 04 A1 01 85 02 " + GPT + " " + BT2 + " C0")
    sc = [0] * 256
    sc[:] = [0xFFFF] * 256                                                                                   # a projection's bytes left in the buffer
    assert select(GA, 64, sc)[0] == "ok"                                                                     # cleared at entry: the call sees only this descriptor
    sc[:] = [0xFFFF] * 256
    assert select(GA, 64, sc, clear=False)[0] == "multipkt"                                                  # the mutant "table not cleared": a spurious descriptor-level MULTIPKT
    print("selftest OK (fixtures only: nothing here is a reading of the receiver)")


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
    return report(text)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
