import sys
sys.path.insert(0, "/home/francesco/aminds-build/tmp/pypdf-whl/lib")
import pypdf
r = pypdf.PdfReader(sys.argv[1])
out = open(sys.argv[2], "w")
empty = 0
for i, p in enumerate(r.pages):
    t = p.extract_text() or ""
    if len(t.strip()) < 20: empty += 1
    out.write("\n=====PAGE %d=====\n" % (i + 1)); out.write(t)
print(len(r.pages), "pages", empty, "near-empty")
