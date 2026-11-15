#!/usr/bin/env python3
# R0562 Gate 0: the arithmetic behind gate0_findings.md sections 3 and 4. Every input is a number read from the repository or
# a stated assumption; nothing here is measured by this script. Run: python3 -I numbers.py
B = 96450.0                 # cycles a line (ADR-0085 D8.3; R0558 s1_map.py)
HZ = 1.5e9
lines_field = 312.5

print("== F capture, t=40 (releases/R0557_Spooky_Artefacts/tests/target/sitting_2026-11-14/r0557_f_spooky.log), the shipped image on Spooky Town")
inst, cyc = 12107042428, 7766870663
lines = 250 * lines_field
print("lines in the window (250 fields x 312.5): %.0f" % lines)
print("instructions a line: %.0f (S1's K image at t=40: 155,545)" % (inst/lines))
print("cycles a line: %.0f (S1's T_P at t=40: 100,091; O_P 100,088)" % (cyc/lines))

print("\n== deficit at the worst S1 windows")
for t, o in (("t=35", 98841), ("t=40", 100088), ("credits t=300", 97414)):
    print("%s: O_P %d = %.1f%% of B, over by %.0f cycles" % (t, o, 100*o/B, o-B))

print("\n== R0537's board profile (releases/R0537_Line_Profile/docs/gate4_board_sitting.md:125), cycles a line, pooled valid windows")
P = (423.4, 425.2, 478.9, 478.8); R = (4125.8, 4126.8, 3943.2, 4347.7); H = (494.9, 487.7, 649.9, 4449.2)
for n, p, r, h in zip(("sota1", "sota2", "capricorn", "wb13"), P, R, H):
    print("%-9s P %7.1f  R %7.1f  H %7.1f   P+R+H %7.1f = %.1f%% of B" % (n, p, r, h, p+r+h, 100*(p+r+h)/B))
print("R at 672 columns (666 pixels drawn; R0537's was 640 columns, 634 drawn if the same six-column rule: ratio 666/634 = %.3f): %.0f-%.0f" % (666/634.0, min(R)*666/634.0, max(R)*666/634.0))

print("\n== the clean (computed, never measured on a drawing stage; R0548 gate0 1.4, 3.2; R0550 gate0 4.1)")
bytes_ = 672*512*4
print("buffer %d bytes = %d lines of 64 B = %.0f chunks of 64 KiB" % (bytes_, bytes_//64, bytes_/65536.0))
for us in (60, 82):
    ms = bytes_/65536.0*us/1000.0
    print("at %d us a 64 KiB: %.2f ms a field = %.2f M cycles = %.0f cycles a line = %.1f%% of B" % (us, ms, ms*1e-3*HZ/1e6, ms*1e-3*HZ/lines_field, 100*ms*1e-3*HZ/lines_field/B))

print("\n== the record digests (am_den_record_close, am_pa_record_close: byte-wise FNV-1a, shipped image computes them, nothing reads them without a line attached)")
# bytes: Denise 8 (serial) + 1 + 1 = 10, 6 a entry (hpos, phase, kind, select, value:2), 12 a word-bearing entry's six words; Paula 4 (pa_n) + 14 a TAP (kind, hpos, outsample 4, vol 4 x 2)
taps = 227/64.0
print("TAP entries a line: 227 / 64 = %.2f (AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK = 64)" % taps)
rows = (("sota", 23.9, 20.8), ("capricorn", 15.4, 15.3), ("wb13", 33.2, 32.8), ("max seen (82 entries, 40 words)", 82, 40))
for n, e, w in rows:
    d = 10 + 6*e + 12*w
    pa = 4 + 14*taps
    tot = d + pa
    print("%-34s Denise %5.0f B + Paula %4.0f B = %5.0f B; at 4 / 5 / 6 cycles a byte: %5.0f / %5.0f / %5.0f cycles = %.1f / %.1f / %.1f%% of B; instructions (3 a byte): %.0f" % (n, d, pa, tot, 4*tot, 5*tot, 6*tot, 100*4*tot/B, 100*5*tot/B, 100*6*tot/B, 3*tot))
print("The 4-6 cycles a byte is an ASSUMPTION (a 64-bit mul of 3-5 cycles latency plus the eor, on a serial chain); the A72's own multiply latency is not in the repository (No Fabricated Knowledge, 6.4): the instrument reads it.")

print("\n== instruction share of what is drawn (from the disassembly)")
print("draw: %d of 155,545 = %.1f%%; clean loop 275 = %.2f%%; digests ~%d = %.1f%%" % (666*7+60, 100*(666*7+60)/155545.0, 100*275/155545.0, 3*457, 100*3*457/155545.0))
