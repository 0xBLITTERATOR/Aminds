#!/usr/bin/env python3
"""R0558 (Gate 2 review 1 of the governor lead, Appendix A, reproduced): the lead is today's governor with its anchor L earlier.
Integer microseconds. run(work, lead): per field c = e + w (completion); the first completion primes t0 (main.c gov_deadline); D = t0 + k*P;
lead_k = D - c, read BEFORE the wait; the throttle exits at e = max(c, D - lead). Claim: once the shift is established, c' = c - L exactly and
late' (lead' < 0) = #(lead < -L). Expected output: mismatches 0."""
import random
P = 19968; L = 5000
def run(work, lead):
    t0 = None; e = 0; leads = []; ends = []
    for k, w in enumerate(work):
        c = e + w
        if t0 is None: t0 = c
        D = t0 + k * P
        leads.append(D - c)
        e = max(c, D - lead)
        ends.append(c)
    return leads, ends
bad = 0
for seed in range(2000):
    r = random.Random(seed); mean = r.choice([0.90, 0.95, 0.99, 1.0, 1.002, 1.02, 1.05]); n = 3000
    work = [max(1, int(P*mean*(1 + r.gauss(0, 0.03)) + (P*0.16 if r.random() < 0.01 else 0))) for _ in range(n)]
    for i in range(10): work[i] = int(P*0.5)
    a, ca = run(work, 0); b, cb = run(work, L)
    k0 = next((i for i in range(n) if ca[i] - cb[i] == L), None)
    if k0 is None: continue
    if sum(x < 0 for x in b[k0:]) != sum(x < -L for x in a[k0:]) or any(cb[i] != ca[i] - L for i in range(k0, n)): bad += 1
print("mismatches", bad)
