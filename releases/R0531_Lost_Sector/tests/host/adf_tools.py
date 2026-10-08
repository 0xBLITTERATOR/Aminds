#!/usr/bin/env python3
"""R0531: read-only helpers over scratch ADF images (the OFS walker is R0530's, docs/gate0_scratch/ofs.py, reused by path).
   adf_tools.py walk <img>        -> 'dirs=N errors=E unref=U bmx=B'  (errors = the walker's own findings; unref = allocated in the tree but
                                     free in the bitmap; bmx = used in the bitmap but not in the tree); details with -v
   adf_tools.py diff <a> <b>      -> the sorted list of 512-byte blocks that differ
   adf_tools.py sha <img>         -> sha256
Nothing is written."""
import sys, hashlib, importlib.util, os
HERE = os.path.dirname(os.path.abspath(__file__))
OFS = os.path.join(HERE, '..', '..', 'docs', 'gate0_scratch', 'ofs.py')
spec = importlib.util.spec_from_file_location('ofs', OFS); ofs = importlib.util.module_from_spec(spec); spec.loader.exec_module(ofs)
def main():
    a = sys.argv[1:]
    verbose = '-v' in a; a = [x for x in a if x != '-v']
    if a[0] == 'walk':
        D = ofs.Disk(a[1]); dirs = []
        used, mu, errs, bmf, pages = ofs.walk(D, lambda s: dirs.append(s) if s.startswith('DIR') else None)
        unref = sorted(used - mu - {0, 1}); bmx = sorted(mu - used)
        print('dirs=%d errors=%d unref=%d bmx=%d' % (len(dirs), len(errs), len(unref), len(bmx)))
        if verbose:
            for e in errs: print('  ' + e)
            print('  allocated-but-free:', unref); print('  used-not-in-tree:', bmx)
    elif a[0] == 'diff':
        x = open(a[1], 'rb').read(); y = open(a[2], 'rb').read()
        print(' '.join(str(i) for i in range(1760) if x[i*512:(i+1)*512] != y[i*512:(i+1)*512]))
    elif a[0] == 'sha':
        print(hashlib.sha256(open(a[1], 'rb').read()).hexdigest())
    else:
        sys.exit(2)
main()
