# R0451 Gate 0: splits pdftext.py output into one flattened text file per physical page
# (<name>_pages/pNNN.txt), dropping the reprint's vertical one-letter watermark lines, so the
# sweeps can list PAGES by bare match. usage: split_pages.py <name> <pdftext-output.txt>
import re, os, sys
name, fn = sys.argv[1], sys.argv[2]
os.makedirs(name + '_pages', exist_ok=True)
t = open(fn, 'rb').read().decode('latin-1')
parts = re.split(r'=== PAGE (\d+) \(obj \d+\) ===\n', t)[1:]
for i in range(0, len(parts), 2):
    p = int(parts[i]); body = parts[i + 1]
    keep = [l for l in body.split('\n') if len(l.strip()) > 1 and l.strip() != 'Freescale Semiconductor, Inc.']
    open('%s_pages/p%03d.txt' % (name, p), 'w', encoding='latin-1').write(re.sub(r'\s+', ' ', ' '.join(keep)) + '\n')
print(name, len(parts) // 2)
