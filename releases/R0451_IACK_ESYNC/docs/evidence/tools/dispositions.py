# R0451 Gate 0: generates research_gate0.md Sec 6.1-6.3 from sweeps_out.txt.
# usage: dispositions.py sweeps_out.txt folio_um.txt  (folio_um.txt: "<page> <printed folio>" per UM page)
# Every hit must have a disposition below, or the script raises - no hit can go undispositioned.
# 2026-09-11 (Gate 2 attempt 2, B-2): the finding labels were corrected to the findings that
# actually cite each page (checked mechanically: the F-IA section containing "p. <folio>");
# F-IA10 (nonexistent) -> F-IA8; p115 USED -> consulted (no finding cites p. 7-10).
import re, sys
out = open(sys.argv[1]).read().strip().split('\n')
folio = dict(l.split() for l in open(sys.argv[2]) if len(l.split()) == 2)
U = {
 'p002': ('vii', 'index', 'TOC: "3.7 M6800 Peripheral Control" - locator only'),
 'p006': ('xi', 'index', 'TOC: lists Appendix B with B.1/B.2 in this reprint (the pages are the scanned B-1..B-5, pp.185-189) - locator'),
 'p007': ('xii', 'index', 'List of figures: 5-11 "Interrupt Acknowledge Cycle Timing Diagram" (5-10), 5-12 - locator; 5-11 opened (F-IA5)'),
 'p008': ('xiii', 'index', 'List of figures: 10-6 (best-case M6800 timing) - locator'),
 'p009': ('xiv', 'index', 'List of figures: B-1..B-6, incl. "B-6 Autovector Operation Timing Diagram" - the Appendix B figure count (six), all six opened'),
 'p025': ('2-11', 'irrelevant', 'instruction summary: BKPT "run breakpoint acknowledge cycle" (MC68010 only)'),
 'p029': ('3-1', 'USED', 'Figure 3-1 (MC68000, MC68HC000, MC68010): ADDRESS BUS A23-A1 - the MC68000 has no A0 pin (F-IA1)'),
 'p030': ('3-2', 'irrelevant', 'Figure 3-2 (MC68HC001) and following signal-group figures (names only)'),
 'p031': ('3-3', 'irrelevant', 'MC68008 signal-group figures'),
 'p032': ('3-4', 'USED', 'Sec 3.1/3.2: during an IACK "address lines A1, A2, and A3 provide the level number ... A23-A4 and A0 are driven to logic high"; vector on D7-D0 (F-IA1)'),
 'p034': ('3-6', 'irrelevant', '"acknowledge" = bus grant acknowledge'),
 'p036': ('3-8', 'USED', 'Sec 3.7: E = 10 clocks (6 low/4 high), free-running, phase undefined at power-on; VPA "also indicates that the processor should use automatic vectoring for an interrupt" (F-IA1, F-IA2)'),
 'p038': ('3-10', 'irrelevant', 'Table 3-4 signal summary (directions/levels)'),
 'p041': ('4-3', 'consulted', '8-bit-bus (Sec 4) read-cycle walk: same "When VPA is asserted during S4, the cycle becomes a peripheral cycle" - corroborates 5-4, not needed'),
 'p043': ('4-5', 'consulted', 'as 4-3 (8-bit write cycle)'),
 'p045': ('4-7', 'consulted', 'as 4-3 (8-bit read-modify-write)'),
 'p046': ('4-8', 'consulted', 'as 4-3 (RMW write half, S16)'),
 'p050': ('5-4', 'USED', 'word read-cycle walk: "When VPA is asserted during S4, the cycle becomes a peripheral cycle (refer to Appendix B)" (F-IA2)'),
 'p052': ('5-6', 'consulted', 'write-cycle walk, same S4 sentence'),
 'p054': ('5-8', 'consulted', 'RMW read half, same S4 sentence'),
 'p055': ('5-9', 'USED', 'Sec 5.1.4 CPU Space Cycle: FC all high; "Only the interrupt acknowledge cycle, in which A16-A19 are high, applies to all the microprocessors described in this manual" (F-IA1)'),
 'p056': ('5-10', 'USED', 'IACK/autovector prose ("the interrupting device asserts VPA instead of DTACK"; vector = $18 + level; "both data strobes are asserted") and Figure 5-11 - rendered from its vector paths and read (F-IA1, F-IA5)'),
 'p057': ('5-11', 'irrelevant', 'breakpoint acknowledge cycle (MC68010 only), Figure 5-12'),
 'p078': ('5-32', 'irrelevant', 'Sec 5.8 asynchronous operation: VPA "only for M6800 peripheral cycles"'),
 'p088': ('6-3', 'USED', 'Table 6-1: FC2-FC0 = 111 is CPU Space, "used by interrupt acknowledge cycles" (F-IA1; F-IA7 by table name)'),
 'p089': ('6-4', 'USED', 'Sec 6.2: the four logical steps of exception processing (F-IA5)'),
 'p092': ('6-7', 'consulted', 'Table 6-2: autovectors 25-31 at $064-$07C - ADR-0012 fact, re-confirmed, no decision'),
 'p096': ('6-11', 'USED', 'Sec 6.2.5: "For interrupts, the vector number is obtained by a processor bus cycle classified as an interrupt acknowledge cycle" (F-IA9)'),
 'p097': ('6-12', 'USED', 'Sec 6.3.2 narrative: copy SR, set S, suppress T, set mask, then the IACK, then the stacking and vector fetch (F-IA5)'),
 'p098': ('6-13', 'consulted', 'Sec 6.3.3/6.3.4: DTACK, VPA (AVEC) or BERR terminate an IACK; spurious/uninitialized vectors - no decision here'),
 'p099': ('6-14', 'irrelevant', 'Sec 6.3.6: MC68010 breakpoint acknowledge'),
 'p115': ('7-10', 'consulted', 'Sec 7.12 header (MC68008 exception times) - locates Table 7-15; the B-i cross-check itself cites p. 7-11 (F-IA3)'),
 'p116': ('7-11', 'USED', 'Table 7-15: MC68008 Interrupt 72(9/6)* - same 12 internal clocks as 44(5/3); the single-asterisk footnote is NOT printed on this page (only "+" and "**") - recorded (F-IA3)'),
 'p126': ('8-10', 'USED', 'Sec 8.12: "The numbers of clock periods include the times for all stacking, the vector fetch, and the fetch of the first instruction of the handler routine" (F-IA3)'),
 'p127': ('8-11', 'USED', 'Table 8-14: "Interrupt 44 (5/3)*", footnote "* The interrupt acknowledge cycle is assumed to take four clock periods." (F-IA3, F-IA4)'),
 'p140': ('9-13', 'USED', 'Table 9-19 (MC68010): "Interrupt* 46 (5/4)", footnote "The interrupt acknowledge and breakpoint cycles are assumed to take four clock periods." - B-i corroboration of the footnote only (F-IA3)'),
 'p147': ('10-7', 'irrelevant', 'DC characteristics (VPA input leakage)'),
 'p148': ('10-8', 'irrelevant', 'DC characteristics'),
 'p151': ('10-11', 'irrelevant', 'AC specs #40/#43 (ns-level VMA/E relations)'),
 'p152': ('10-12', 'irrelevant', 'AC specs (bus arbitration)'),
 'p155': ('10-15', 'consulted', 'Sec 10.11 and its note 2 (E falls with the strobes) - ADR-0024 I-5\'s anchor source, unchanged by this release'),
 'p156': ('10-16', 'consulted', 'Figure 10-6 best case - R0408\'s F-ES1, corroborated here by Figure B-4 (10 clocks)'),
 'p157': ('10-17', 'irrelevant', 'AC specs (MC68EC000)'),
 'p158': ('10-18', 'irrelevant', 'asynchronous input setup #47 (VPA among the inputs)'),
 'p159': ('10-19', 'irrelevant', 'bus arbitration timing figure (VMA pin drawn)'),
 'p160': ('10-20', 'irrelevant', 'as 10-19'),
 'p161': ('10-21', 'irrelevant', 'as 10-19'),
 'p162': ('10-22', 'irrelevant', 'as 10-19'),
 'p165': ('10-25', 'irrelevant', 'MC68EC000 AC specs (#44 AS negated to VPA negated)'),
 'p171': ('11-2', 'irrelevant', 'pin assignment'),
 'p172': ('11-3', 'irrelevant', 'pin assignment'),
 'p173': ('11-4', 'irrelevant', 'pin assignment'),
 'p174': ('11-5', 'irrelevant', 'pin assignment'),
 'p175': ('11-6', 'irrelevant', 'pin assignment'),
}
P = {
 'p157': ('4-53', 'irrelevant', 'BKPT: breakpoint acknowledge (MC68010+); "For the MC68000 and MC68008, the breakpoint cycle is not run" (the text layer splits "VPA" as "VP" here, which is why PRM-S1 is empty)'),
 'p629': ('B-2', 'consulted', 'Table B-1: vectors 25-31 = Level 1-7 Interrupt Autovector at $064-$07C - corroborates UM Table 6-2, no decision'),
}
A = {
 'node000A': 'irrelevant - false hit ("Devpac" contains "vpa")',
 'node00FE': 'consulted - expansion-connector pin list: /VPA (48), E Clock (50), /VMA (51) are on the connector; names only, no cycle behaviour',
 'node0292': 'irrelevant - A3000 Zorro II bus: /VPA and /VMA ABSENT there; not the A500',
 'node02C9': 'irrelevant - Zorro signal-name table',
 'node000C': 'irrelevant - 68010+ compatibility (autovectors relocatable by VBR)',
 'node02AC': 'consulted - Zorro III quick interrupts; "an automatic autovector timeout" (A3000 bus controller) - an abstention for the A500\'s IACK timing',
 'node02B1': 'consulted - Zorro III interrupts "can be handled Zorro II style, via autovectors" - consistent with the Amiga\'s autovectoring, silent on A500 VPA timing (abstention)',
 'node0291': 'irrelevant - A3000 bus-change index',
 'node029E': 'consulted - Zorro III clocks: E "four 7M clocks high, six clocks low, as per the 68000 spec" - corroborates UM 3.7\'s duty cycle (B-i), no decision',
 'node02B0': 'consulted - same E-clock sentence (Zorro II/III clock signals)',
 'node02BD': 'irrelevant - bus loading, E clock listed',
 'node01AD': 'index - list of figures (K-8 "Interrupt Vector Cycle" is a Zorro III drawing inside node02AC, read there)',
 'node028F': 'irrelevant - Zorro III rationale (vector cycles of Zorro III)',
 'node02A2': 'irrelevant - Zorro function-code gating',
 'node02B4': 'irrelevant - Zorro III address-space types from FC',
 'node0117': 'consulted - CIA-A at BFEx01 (A12*), CIA-B at BFDx00 (A13*)',
 'node014A': 'consulted - same port/address table',
 'node014B': 'USED - "The system hardware selects the CIAs when the upper three address bits are 101" (F-IA8: an IACK at $FFFFFx cannot select a CIA although VMA is asserted); outbound links: node014A, node014C, node0240 (index) - no figure node',
}
# 2026-09-11 (Gate 2 attempt 3, C-5): dispositions PER HIT where a page hits two sweeps for
# different reasons - the per-page reason above is true only of the page's other hit.
O = {
 ('UM-S4', 'p031'): ('3-3', 'USED', 'Sec 3.1 "ADDRESS BUS (A23-A1)": "During interrupt acknowledge cycles, address lines A1, A2, and A3 provide the level number of the interrupt being acknowledged, and address lines A23-A4 are driven to logic high." - the MC68000\'s own statement of the acknowledge address, with no A0 (F-IA1)'),
 ('UM-S4', 'p034'): ('3-6', 'consulted', 'Sec 3.5: the interrupt request "must remain asserted until the processor signals interrupt acknowledge (FC2-FC0 and A19-A16 high)" - consistent with F-IA1\'s CPU-space cycle, no decision'),
}
rows = []
used = {'UM': U, 'PRM': P}
for line in out:
    m = re.match(r'(\S+) \[(.*)\] -> (\d+) hits:(.*)', line)
    lab, pat, n, hits = m.group(1), m.group(2), int(m.group(3)), m.group(4).split()
    corpus = lab.split('-')[0]
    rows.append('**%s** `%s` - %d hits (from `sweeps_out.txt`)\n' % (lab, pat.replace('|', '\\|'), n))
    if n == 0:
        rows.append('- none (disposition: a recorded absence)\n'); continue
    rows.append('| hit | folio | disposition |\n|---|---|---|')
    for h in hits:
        if corpus == 'AHRM':
            d = A[h]; rows.append('| %s | - | %s |' % (h, d))
        else:
            f, k, why = O.get((lab, h), used[corpus][h])
            if corpus == 'UM': assert folio[h[1:]] == f, (h, folio[h[1:]], f)
            rows.append('| %s | %s | **%s** - %s |' % (h, f, k, why))
    rows.append('')
print('\n'.join(rows))
