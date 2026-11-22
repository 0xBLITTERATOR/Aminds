def edit(rel, old, new, count=1):
    p = root + "/" + rel
    s = open(p).read()
    n = s.count(old)
    if n != count:
        raise SystemExit(f"{root}/{rel}: anchor found {n} times, expected {count}: {old[:100]!r}")
    s = s.replace(old, new)
    open(p, "w").write(s)
