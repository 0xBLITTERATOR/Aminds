#!/usr/bin/env python3
# R0564: folds specs/disk_menu_rev3_delta_rev2.txt into specs/disk_menu.md (revision 2) and adds section 14 (Gate 3's findings resolved),
# writing specs/disk_menu_rev3.txt. Run from this directory: python3 -I fold_rev3.py. Every anchor is asserted; a missing one stops it.
import sys

spec = open('disk_menu.md').read().split('\n')
delta = open('disk_menu_rev3_delta_rev2.txt').read()


def dsec(prefix):
    """The body of the delta's '## <prefix>...' section, without its heading."""
    i = delta.index('\n## ' + prefix)
    ends = [x for x in (delta.find('\n## ', i + 4), delta.find('\n---\n', i + 4)) if x != -1]
    j = min(ends)
    return delta[i + 1:j].split('\n', 1)[1].strip('\n')


def find(prefix, start=0):
    for k in range(start, len(spec)):
        if spec[k].startswith(prefix):
            return k
    sys.exit('anchor not found: ' + prefix)


def table_rows(text, names):
    return [l for l in text.split('\n') if any(l.startswith('| ' + n) for n in names)]


# --- header
k = find('**Status:**')
spec[k] = ('**Status:** Gate 1, **revision 3** (2026-11-18): revision 2 with ADR-0086 Amendment A1 applied (A1 RATIFIED by Francesco '
           '2026-11-18, his answers as received: "a: ratifico (Recommended)" to A1-1 and "a: sì, anche aperto (Recommended)" to A1-2; the delta '
           'was reviewed blind with A1, `releases/R0564_Disk_Menu/docs/gate2_a1_review.md`, and its conditions are applied in '
           '`specs/disk_menu_rev3_delta_rev2.txt`, folded here by `specs/fold_rev3.py`), and Gate 3\'s findings resolved where revision 2 was '
           'silent (section 14). Revision 2 is `specs/disk_menu.md` at `debbe2be`. *(Revision 2\'s status line, kept: '
           + spec[k][len('**Status:** '):] + ')*')
k = find('**Model in force:**')
spec[k] += (' **Revision 3** was folded by Opus 5.5 (`claude-opus-5-5`, the Gate 3 escalation, configured effort high) from the reviewed '
            'delta and Gate 3\'s record: a rule-14 deviation, recorded.')

# --- section 1: G1-13, G1-11's reason
k = find('| G1-12')
spec.insert(k + 1, table_rows(dsec('Section 1'), ['G1-13'])[0])
k = find('| G1-11')
spec[k] = spec[k].replace('| 6, 10 |', '| 6, 10 (revision 3: A1.7\'s identity form, not the loop comparison) |')

# --- 6.2 replaced whole
a, b = find('### 6.2 '), find('### 6.3 ')
spec[a:b] = (['### 6.2 `am_fb_rpi4.{c,h}`: constants, state, the panel line function, the switch (revision 3: ADR-0086 A1)', '']
             + dsec('6.2 (replaced whole)').split('\n') + [''])

# --- 6.4: the attach's call, then the C-12 paragraph replaced by the delta's 6.4
k = find('The type is **declared in `am_fb_rpi4.h`**')
assert 'am_fb_rpi4_panel_attach(&g_fb, &g_panel)' in spec[k]
spec[k] = spec[k].replace('am_fb_rpi4_panel_attach(&g_fb, &g_panel)', 'am_fb_rpi4_panel_attach(&g_fb, &g_panel, &g_fb_sink)')
spec[k] = spec[k].replace('which sets `fb->panel`, `p->fits` and `p->pal`', 'which sets `fb->panel`, `p->fits`, `p->pal` and the four `[wiring]` pointers of 6.2')
k = find('**What the latch writes, stated exactly (C-12).**')
spec[k:k + 1] = (['**Revision 3 (ADR-0086 A1): the attach, the switch, and what the latch writes.** Revision 2\'s paragraph "What the latch '
                  'writes, stated exactly (C-12)" is replaced by the following.', ''] + dsec('6.4: what changes').split('\n'))
k = find('if (fb->panel == NULL) return;')
# the latch's pseudo-code: one statement after panel_buf
k2 = find('fb->panel_buf   = p->back ^ 1u;', k)
spec.insert(k2 + 1, 'if (fb->panel_sink != NULL) fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed;   /* revision 3 (A1.3): the switch */')

# --- 6.5: the mark (section 14, item 3)
k = find('Several keys decoded in one field cost one render')
spec.insert(k + 1, '')
spec.insert(k + 2, '`void am_fb_panel_mark(am_fb_panel_t *p);` (revision 3, section 14 item 3): `mark_seq++`, the one writer of `mark_seq`, called by `ks_menu_step` after the render when 6.6\'s rule says a new `Inserting` row was drawn; so every `[render]` member is written by an `am_fb_panel_*` function.')
k = next(i for i, l in enumerate(spec) if l.startswith('At each field with `hv.state != CLOSED`') and '`p->mark_seq++`' in l)
spec[k] = spec[k].replace('`p->mark_seq++`', '`am_fb_panel_mark(p)` (revision 3: the function of 6.5)')

# --- 9
k = find('- **Under the option:**')
assert "`fb_on_line`'s per-line test and `fb_panel_line`" in spec[k]
spec[k] = spec[k].replace("`fb_on_line`'s per-line test and `fb_panel_line`", '`fb_on_line_panel` (and `_c0p`), the switch in the latch (revision 3)')
spec.insert(k + 1, '- **Revision 3 (A1):** "Unconditional" also holds the four `[wiring]` members of 6.2 (outside the `#ifdef`, like every member); the option\'s help text names "the sink switch" instead of "the per-line test" (N-6); `am_disk_menu.c` and `am_menu_font.c` join the board build by `target_sources(aminds_rpi4_boot PRIVATE ...)` under `if(AMINDS_DISK_MENU)`, right after the source list (section 14 item 10).')

# --- 10.2: T-PANEL, T-HASH, T-ID replaced (the delta gives them as titled paragraphs; the table row keeps a pointer to them)
d102 = dsec('10.2: three rows replaced')
for name in ('T-PANEL', 'T-HASH', 'T-ID'):
    k = find('| **%s**' % name)
    spec[k] = '| **%s** | revision 3 (A1): see "%s, revision 3" below this table | (below) | (below) |' % (name, name)
k = find('| **T-STRUCT**')
spec.insert(k + 1, '')
spec.insert(k + 2, '**The three rows replaced by revision 3 (ADR-0086 A1.7, A1.8; the blind Gate 2\'s C-1, C-2, C-8):**')
spec.insert(k + 3, '')
spec[k + 4:k + 4] = d102.split('\n')

# --- 10.3: rows changed / added
d103 = dsec('10.3: rows changed or added')
k = find('| `tests/check_board_hash.sh` (12), `:333-362`')
spec[k] = table_rows(d103, ['`tests/check_board_hash.sh` (12)'])[0]
k = find('| `tools/check_rpi4_boot_image.sh` |')
for r in reversed(table_rows(d103, ['T-ID', '**`tests/check_component_observation.sh` R16', "R0559's", '`releases/R0564_Disk_Menu/tests/host/image_compare.py`'])):
    spec.insert(k + 1, r)

# --- 11: boots 2 and 4
d11 = dsec('11: boots 2 and 4')
k = find('| **2** |')
spec[k] = ('| **2** | `kernel8-r0564-f.img` on *Spooky Town* | revision 3: see "Boots 2 and 4, revision 3" below the table |')
k = find('| **4** |')
spec[k] = ('| **4** | `kernel8-r0564-p.img` (core-0 probe) on *Spooky Town* | revision 3: see "Boots 2 and 4, revision 3" below the table |')
k = find('| **5** |')
spec[k + 1:k + 1] = ['', '**Boots 2 and 4, revision 3** (ADR-0086 A1.8, Question A1-2 answered (a): rule L with the menu open too):', ''] + d11.split('\n')

# --- 12.1
k = find('10. **R-DM-STOPFRAME, one more clause (N-7):**')
spec[k + 1:k + 1] = [l for l in dsec('12: 12.1 gains two items').split('\n') if l.strip()]

# --- 13: revision 3's log appended after the revision 2 table
d13 = dsec('13: revision log (revision 3)')
spec += ['', '## 13b. Revision log (revision 3, 2026-11-18)', ''] + d13.split('\n')

# --- 14: Gate 3's findings resolved (where revision 2 was silent)
spec += ['', '## 14. Gate 3\'s findings resolved (revision 3)', '',
         'Gate 3 (`releases/R0564_Disk_Menu/docs/gate3/gate3_record.txt` section 4) met ten places where revision 2 was silent or said two things. Each is resolved here; the choice binds Gate 3.', '',
         '| # | finding | choice | reason |', '|---|---|---|---|',
         '| 1 | the menu unit needs `AM_PKT_HOST_MENU` (5.1 names it), `AM_PKT_STATUS_ATTACHED` and `AM_PKT_DEV_ATTACHED`/`_SWITCH`, but section 5\'s include list omits `aminds/am_packet.h` | `am_disk_menu.c` also includes `aminds/am_packet.h`; the new structure-check row (5.6) allows it | the shared contract header carries those names (ADR-0086 D1.7); spelling them again in the menu would be a second source |',
         '| 2 | `am_fb_panel_set_row` "marks the row changed", but 6.4\'s struct has no member for it | a changed row is set in BOTH stale masks; `am_fb_panel_render` draws `stale[back]` and clears it; no new member | equivalent to 6.5\'s rule ("draws `changed | stale[back]`, clears `stale[back]`, sets the changed rows in `stale[back ^ 1]`") with one member fewer |',
         '| 3 | 6.6 writes `p->mark_seq++` in `ks_menu_step`, while 6.4 tags `mark_seq` `[render]`, "written only by `am_fb_panel_*`" | the function `am_fb_panel_mark(p)` (6.5) does the increment; `ks_menu_step` calls it | keeps 6.4\'s one-writer rule literal for the structure check |',
         '| 4 | 5.3 has no row for a new outcome while OPEN (the menu reopened after RESET closed it with a request unanswered) | `seen = out.seq` only, as CLOSED; the menu does not close on `ARMED` there | the menu was not inserting; the status row is right anyway, because `answered` overrides it (5.5) |',
         '| 5 | after a refusal, Esc, then F12, the literal `answered` override (5.5, ADR D3.4) shows the old refusal again | kept literal | ADR D3.4 and 5.5 say it; the row says something true of the last request; his eye judges it at boot 4 (recorded, not changed) |',
         '| 6 | 6.1 spells the rows\' strings but not their first cell | every row starts at cell 0 as spelled; the title\'s leading space is part of its spelling | no rule exists; the spelled strings are the spec\'s text |',
         '| 7 | 6.1 says the help row is "(60 cells)"; the string as spelled is 59 | the string as spelled, 59 cells; "(60 cells)" corrected | the string is the normative text |',
         '| 8 | the title\'s `n/N` with an empty catalogue | `0/0` | `n` is `cursor + 1` of an entry; with none there is no entry |',
         '| 9 | 4.5 step 5 prints `[R0564] menu opened at field <f>` without saying which count | `g_dm_fields`, `ks_menu_step`\'s own count (once per `ks_field`, every image) | it exists in the hash image, where `am_disk_swap_fields` does not (C-4\'s reason) |',
         '| 10 | section 9 puts the two sources "beside `am_disk_select.c`" and also "under the option" | `target_sources` under `if(AMINDS_DISK_MENU)` | "under the option" is the binding half; an image without the menu does not carry them |',
         '']
k = find('| 15 | help: `Up/Down move')
spec[k] = spec[k].replace('(60 cells)', '(59 cells; revision 3, section 14 item 7)')
open('disk_menu_rev3.txt', 'w').write('\n'.join(spec) + '\n')
print('disk_menu_rev3.txt: %d lines' % len(spec))
