import sys; sys.dont_write_bytecode=True; sys.path.insert(0,"/home/francesco/aminds-build/r0576-7b-scratch"); import rc3 as rc, subprocess
D="/home/francesco/aminds-build/r0576-gate0-wt/releases/R0576_USB_Other_Pads/docs/gate2/port_check/"
cases=[l.strip() for l in open(D+"cases.txt") if l.strip()]
HP = subprocess.Popen(["./harness"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
def cwalk(d):
    HP.stdin.write("W %s\n" % d.hex()); HP.stdin.flush(); return HP.stdout.readline().strip()
def fmt(m):
    f = lambda k: "%d@%d/%d" % (int(m[k]["found"]), m[k]["off"], m[k]["size"])
    return "ok=%d rid=%d hat=%s[%d,%d] x=%s[%d,%d] y=%s[%d,%d] b0=%d@%d/%d b1=%d@%d/%d" % (int(m["ok"]), m["rid"], f("hat"), m["hmin"], m["hmax"], f("x"), m["xmin"], m["xmax"], f("y"), m["ymin"], m["ymax"], int(m["b"][0]["found"]), m["b"][0]["off"], m["b"][0]["size"], int(m["b"][1]["found"]), m["b"][1]["off"], m["b"][1]["size"])
bad=0
for c in cases:
    d=bytes.fromhex(c)
    if fmt(rc.walk(d))!=cwalk(d): bad+=1
print("port check:", len(cases), "lines,", bad, "mismatches")
