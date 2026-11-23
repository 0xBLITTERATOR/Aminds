import sys
sys.path.insert(0, "/home/francesco/aminds-build/tmp/pypdf-whl/lib")
import pypdf
r = pypdf.PdfReader(sys.argv[1])
if r.is_encrypted: print("decrypt:", r.decrypt(""))
out = open(sys.argv[2], "w")
for i, p in enumerate(r.pages):
    out.write("\n=====PAGE %d=====\n" % (i + 1)); out.write(p.extract_text() or "")
print(len(r.pages), "pages; metadata:", r.metadata)
