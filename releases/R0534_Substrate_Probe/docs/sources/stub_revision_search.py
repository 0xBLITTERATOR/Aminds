# R0534 follow-up (docs/stub_revision_search.md). Scratch search: for every commit touching armstubs/armstub8.S in a local clone of
# raspberrypi/tools, build the three variants with the tool's own recipe and count the capture's equal windows. Stores nothing.
#   python3 -I stub_revision_search.py <clone> <capture 01-probe.log> <empty work dir>   (the clone and work dir outside the tree)
# It imports tests/host/compare_stub_dump.py by absolute path (unedited) and uses its functions only.
import sys, subprocess, hashlib, tempfile, shutil, importlib.util, os
T="/home/francesco/projects/Aminds/releases/R0534_Substrate_Probe/tests/host/compare_stub_dump.py"
spec=importlib.util.spec_from_file_location("csd",T); m=importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
repo=sys.argv[1]; cap_path=sys.argv[2]; tb="/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin"
cap=m.parse_capture(cap_path)
revs=subprocess.check_output(["git","-C",repo,"log","--format=%H %ad","--date=short","--","armstubs/armstub8.S"],text=True).split("\n")
revs=[r for r in revs if r]
for r in revs:
    h,d=r.split()
    src=subprocess.check_output(["git","-C",repo,"show",h+":armstubs/armstub8.S"])
    w=tempfile.mkdtemp(dir=sys.argv[3]); p=os.path.join(w,"s.S"); open(p,"wb").write(src)
    sha=hashlib.sha256(src).hexdigest()
    try:
        bl=m.build_all(p,tb,os.path.join(w,"o"))
    except SystemExit:
        print(h[:8],d,sha[:12],"BUILD FAILED"); shutil.rmtree(w); continue
    for b in m.BUILDS:
        dg=m.digests(bl[b]); eq=[s for s in sorted(dg) if cap["dig"].get(s)==dg[s]]
        words=[int.from_bytes(bl[b][o:o+8],"little")==cap["spin"][i] for i,o in enumerate((0xD8,0xE0,0xE8))] if len(bl[b])>0xF0 else None
        print(h[:8],d,sha[:12],"%-22s %3dB def %2d eq %2d diff %s words %s"%(b,len(bl[b]),len(dg),len(eq),["%03X"%s for s in sorted(dg) if s not in eq],words))
    shutil.rmtree(w)
