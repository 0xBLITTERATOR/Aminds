#!/usr/bin/env python3
"""R0367 - flatten decoded reference-vector JSON for am68k_vectors.

The vectors are ~138 MB and are deliberately NOT committed: they are a
third-party corpus with its own home and its own version. This script
turns one decoded .json file into the line-per-case stream the runner
reads, so the runner itself needs no JSON parser in C.

Usage:  python3 tools/vecflat.py <decoded.json>  > cases.flat
"""
import json
import sys

REGS = ['d0', 'd1', 'd2', 'd3', 'd4', 'd5', 'd6', 'd7',
        'a0', 'a1', 'a2', 'a3', 'a4', 'a5', 'a6',
        'usp', 'ssp', 'sr', 'pc']


def flatten(state):
    out = [str(state[k]) for k in REGS]
    ram = state.get('ram', [])
    out.append(str(len(ram)))
    for addr, val in ram:
        out += [str(addr), str(val)]
    return out


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    cases = json.load(open(sys.argv[1]))
    for case in cases:
        row = flatten(case['initial']) + flatten(case['final'])
        row.append(str(case['length']))
        print(' '.join(row))


if __name__ == '__main__':
    main()
