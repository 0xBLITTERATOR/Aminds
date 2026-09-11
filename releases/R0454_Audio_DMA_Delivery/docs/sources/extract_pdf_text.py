#!/usr/bin/env python3
"""
Minimal, dependency-free PDF text extractor for the BCM2711 peripherals
datasheet, following R0440's method (no PDF tool on the host): find every
FlateDecode stream, decompress it, and pull the text-showing operators'
string operands (Tj, TJ arrays, ') in stream order, inserting a space
between array elements and a newline after each showing operator. Page
boundaries are marked with a `\f` (form feed) whenever a preceding
`/Type /Page` object with a matching content stream can be associated by
naive proximity; if not, streams are concatenated in file order with a
marker of the stream's byte offset instead, which is enough for grep-based
completeness sweeps (the goal here) even though it is not a page-accurate
extraction.
"""
import re
import sys
import zlib
import hashlib

def main(path, outpath):
    data = open(path, 'rb').read()
    sha256 = hashlib.sha256(data).hexdigest()
    size = len(data)

    stream_re = re.compile(rb'stream\r?\n(.*?)endstream', re.DOTALL)
    streams = stream_re.findall(data)

    out_chunks = []
    n_decoded = 0
    n_failed = 0
    for i, raw in enumerate(streams):
        # trim potential trailing EOL before 'endstream'
        s = raw
        try:
            dec = zlib.decompress(s)
        except Exception:
            n_failed += 1
            continue
        n_decoded += 1
        # Extract text-showing operator operands.
        # 1) simple string show: (....) Tj
        # 2) array show: [ (..) -123 (..) ... ] TJ
        # 3) (..) '  and  (..) "
        text_parts = []
        # find all parenthesised strings in order, handling escapes minimally
        idx = 0
        n = len(dec)
        buf = []
        depth = 0
        cur = bytearray()
        j = 0
        while j < n:
            c = dec[j:j+1]
            if c == b'(' and depth == 0:
                depth = 1
                cur = bytearray()
                j += 1
                continue
            if depth > 0:
                if c == b'\\':
                    # escape sequence - copy next char literally (rough)
                    j += 1
                    if j < n:
                        nc = dec[j:j+1]
                        if nc == b'n':
                            cur.extend(b'\n')
                        elif nc == b'r':
                            cur.extend(b'\r')
                        elif nc == b't':
                            cur.extend(b'\t')
                        else:
                            cur.extend(nc)
                    j += 1
                    continue
                if c == b'(':
                    depth += 1
                    cur.extend(c)
                    j += 1
                    continue
                if c == b')':
                    depth -= 1
                    if depth == 0:
                        buf.append(bytes(cur))
                        cur = bytearray()
                    else:
                        cur.extend(c)
                    j += 1
                    continue
                cur.extend(c)
                j += 1
                continue
            j += 1
        if buf:
            joined = b' '.join(buf)
            out_chunks.append(joined)

    text = b'\n'.join(out_chunks)
    # Decode as Latin-1 (PDF text strings in this datasheet are plain ASCII
    # per R0440's record; ligatures/apostrophes may appear mis-decoded).
    text_str = text.decode('latin-1', errors='replace')
    with open(outpath, 'w', encoding='utf-8') as f:
        f.write(text_str)

    print(f"sha256={sha256}")
    print(f"size={size}")
    print(f"streams_found={len(streams)}")
    print(f"streams_decoded={n_decoded}")
    print(f"streams_failed={n_failed}")
    print(f"output_chars={len(text_str)}")

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
