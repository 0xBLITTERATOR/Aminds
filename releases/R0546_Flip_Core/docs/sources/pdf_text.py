import sys
from pdfminer.high_level import extract_pages
from pdfminer.layout import LTTextContainer
pdf=sys.argv[1]; out=sys.argv[2]
with open(out,'w') as f:
    for i,page in enumerate(extract_pages(pdf)):
        f.write("\n[[PAGE %d]]\n"%i)
        for el in page:
            if isinstance(el,LTTextContainer):
                f.write(el.get_text())
        if i%500==0:
            f.flush(); print(i,flush=True)
