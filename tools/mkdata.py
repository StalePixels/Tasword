#!/usr/bin/env python3
"""Write the C data files that the port takes from the original program.

    mkdata.py DSKDIR OUTDIR

DSKDIR is the disassembly build's side A folder, build/dsk/tasword-a,
with TC1.BIN.bin (loaded at 0xA400), TC2.BIN.bin (0x62D4), TC3.BIN.bin
(0x9800) and TASTABLE.BIN.bin (0xD000); Tas-Spell's files are in the folder
beside it, tasspell-a: TASSPELL.BIN.bin (0x9C00) and TC4.BIN.bin (0xF000).
OUTDIR gets six C files, one for each bank that uses the data:

  boot_data.c   help text (80 columns, and 40 columns: help40), header and footer lines, status line
                template, banners and ruler messages (bank boot copies them
                into place at start-up); the help rows and the help bar are
                widened from 64 to 80 columns (widen)
  ed_data.c     the editor's prompt texts (bank ed)
  files_data.c  the main menu, file prompt and customise texts (bank files)
  prt_data.c    the printing, data merge and printer customise texts, and the
                printer table (TASTABLE 0xE700-0xEFEF) (bank prt)
  spell1_data.c, spell2_data.c
                Tas-Spell's texts, the dictionary's ending and fragment
                strings, the character classes and the common words, static,
                for the one source file of each of its banks, spell and
                spell2

Texts that end in 0xFF in the original keep the 0xFF; Tas-Spell's end in 0x00,
as in the original. This script reads the files the disassembly build extracts and writes nothing else.
"""
import os
import sys


def widen(rows, width, fill=(0x20, 0x83)):
    """Rows of 64 columns, one help page, widened to width: columns that are
    a fill byte (a space or a line, 0x83) in every row are repeated, spread
    over the width, so the boxes stay boxes and no text is split."""
    n = len(rows[0])

    def isfill(r, c):
        # A line byte counts only in a run of them: 0x83 alone is the glyph
        # of a printer code (help page 5).
        if r[c] == 0x83 and 0x83 in fill:
            return (c and r[c - 1] == 0x83) or (c + 1 < n and r[c + 1] == 0x83)
        return r[c] in fill
    free = [c for c in range(n) if all(isfill(r, c) for r in rows)]
    extra = width - n
    picks = []
    for i in range(extra):
        want = (2 * i + 1) * n / (2 * extra)
        picks.append(min(free, key=lambda c: (abs(c - want), c)))
    out = []
    for r in rows:
        w = bytearray()
        for c in range(n):
            w.append(r[c])
            w.extend(bytes([r[c]]) * picks.count(c))
        out.append(bytes(w))
    return out


# Bytes that can end a help column: a space and the original's box glyphs.
HELP_BOUND = (0x20, 0x83, 0x85, 0x87, 0x8A, 0x8B, 0x8D, 0x8E, 0x8F)


def help40(data):
    """The 36 help rows of 64, six pages of six rows, laid out for 40
    columns: each page in two, split at a column where every row has a gap
    (two spaces, or a box glyph), or failing that a space, so no entry is
    cut, nearest the middle of those that leave both halves 40 wide. A half gets a box edge on its open
    side when there is room. A top row of line glyphs keeps its titles,
    with a space between them, in the middle of a row of line glyphs, in
    both halves. 72 rows of 40."""
    import re
    out = b''
    for p in range(6):
        rows = [data[(6 * p + i) * 64:(6 * p + i + 1) * 64] for i in range(6)]

        def fits(s, gap):
            ok = all(r[s] in HELP_BOUND and (not gap or r[s - 1] in HELP_BOUND or r[s] != 0x20)
                     for r in rows[1:])
            left = max(len(r[:s].rstrip()) for r in rows[1:])
            right = max(len(r[s:].rstrip()) for r in rows[1:])
            return ok and left <= 40 and right <= 40
        # A page whose entries are a single space apart has no gap: then a
        # single space.
        cuts = [c for c in range(20, 46) if fits(c, True)] or [c for c in range(20, 46) if fits(c, False)]
        s = min(cuts, key=lambda c: (abs(c - 32), c))
        title = None
        if rows[0].count(0x83) >= 10:
            words = [w for w in re.split(rb'[\x83\x8b\x87]+', rows[0]) if w.strip()]
            title = b' '.join(words)[:38]
        for half in range(2):
            for i, r in enumerate(rows):
                if i == 0 and title is not None:
                    pad = 40 - len(title)
                    out += b'\x83' * (pad // 2) + title + b'\x83' * (pad - pad // 2)
                    continue
                if half == 0:
                    part = r[:s].rstrip()
                    out += part.ljust(39, b' ') + b'\x85' if len(part) < 40 else part
                else:
                    part = r[s:].rstrip()
                    if len(part) < 40 and part[:1] not in (b'\x8a', b'|'):
                        part = b'\x8a' + part
                    out += part.ljust(40, b' ')[:40]
    return out


def bar40(bar):
    """The help bar's words (runs between its 0x8F glyphs) in two bars of
    40, as many words in the first as fit, the rest in the second; each
    padded with 0x8F."""
    words = [w for w in bar.split(b'\x8f') if w]
    bars, cur = [], b''
    for w in words:
        nxt = (cur + b'\x8f' + w) if cur else w
        if len(nxt) > 38 and cur:
            bars.append(cur)
            cur = w
        else:
            cur = nxt
    bars.append(cur)
    out = b''
    for b in bars[:2] + [b''] * (2 - len(bars[:2])):
        b = b'\x8f' + b
        out += b.ljust(40, b'\x8f')[:40]
    return out


def widen_help(data, width):
    """The 36 help rows, six pages of six rows, each page widened."""
    out = b''
    for p in range(6):
        rows = [data[(6 * p + i) * 64:(6 * p + i + 1) * 64] for i in range(6)]
        out += b''.join(widen(rows, width))
    return out


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    src, out = sys.argv[1:]
    mem = bytearray(65536)
    for name, org in (('TC2.BIN.bin', 0x62D4), ('TC3.BIN.bin', 0x9800),
                      ('TC1.BIN.bin', 0xA400), ('TASTABLE.BIN.bin', 0xD000)):
        data = open(os.path.join(src, name), 'rb').read()
        mem[org:org + len(data)] = data

    def blk(addr, n):
        return bytes(mem[addr:addr + n])

    def ffstr(addr):
        end = mem.index(0xFF, addr)
        return bytes(mem[addr:end + 1])

    # The printer table is changed by customise I and T, so it is not const.
    writable = ('gp_table',)

    def carray(name, data):
        rows = []
        for i in range(0, len(data), 16):
            rows.append('    ' + ','.join('0x%02X' % b for b in data[i:i + 16]))
        return '%suint8_t %s[%d] = {\n%s\n};\n' % ('' if name in writable else 'const ',
                                                    name, len(data), ',\n'.join(rows))

    head = ('/* Generated by tools/mkdata.py from the original program files. */\n'
            '#include <stdint.h>\n\n')
    os.makedirs(out, exist_ok=True)

    boot = [
        ('gd_help', widen_help(blk(0xDD00, 0x900), 80)),   # 36 help rows of 80
        ('gd_hf', blk(0xE600, 0x100)),         # header and footer lines
        ('gd_status_tpl', blk(0xCCF0, 64)),
        ('gd_onoff', blk(0xCD30, 9)),
        ('gd_graph', blk(0xCD39, 15)),
        ('gd_helpbar', widen([blk(0xCDD5, 64)], 80, (0x8F,))[0]),
        ('gd_help40', help40(blk(0xDD00, 0x900))),     # 72 help rows of 40
        ('gd_helpbar40', bar40(blk(0xCDD5, 64))),     # two help bars of 40
        ('gd_banners', blk(0xCC5A, 150)),
        ('gd_rmsg1', ffstr(0xCD48)),
        ('gd_rmsg2', ffstr(0xCEE1)),
        ('gd_rmsg3', ffstr(0xCF05)),
        ('gd_rmsg4', ffstr(0xCF29)),
    ]
    ed = [
        ('gd_clr1', ffstr(0xCD6A)),
        ('gd_clr2', ffstr(0xCD7E)),
        ('gd_clr3', ffstr(0xCD90)),
        ('gd_clr4', ffstr(0xCDB2)),
        ('gd_helpline', blk(0xCF4B, 24)),
        ('gd_askline', ffstr(0xCF9D)),
        ('gd_askpage', ffstr(0xCFB4)),
        ('gd_f_title', ffstr(0xCE15)),
        ('gd_f_what', ffstr(0xCE30)),
        ('gd_f_case', ffstr(0xCE54)),
        ('gd_f_yn', ffstr(0xCE66)),
        ('gd_f_word', ffstr(0xCE72)),
        ('gd_f_wp', ffstr(0xCE8E)),
        ('gd_f_with', ffstr(0xCE9A)),
        ('gd_f_sel', ffstr(0xCEBE)),
        ('gd_f_sa', ffstr(0xCED5)),
    ]
    files = [
        ('gd_title', ffstr(0x8974)),
        ('gd_title2', ffstr(0x898B)),
        ('gd_title3', ffstr(0x89A2)),
        ('gd_m_print', ffstr(0x89C1)),
        ('gd_m_dmerge', ffstr(0x89DD)),
        ('gd_m_save', ffstr(0x89F9)),
        ('gd_m_load', ffstr(0x8A15)),
        ('gd_m_merge', ffstr(0x8A31)),
        ('gd_m_view', ffstr(0x8A4D)),
        ('gd_m_erase', ffstr(0x8A69)),
        ('gd_m_rename', ffstr(0x8A85)),
        ('gd_m_return', ffstr(0x8AA1)),
        ('gd_m_spell', ffstr(0x8ABD)),
        ('gd_m_cust', ffstr(0x8AD9)),
        ('gd_m_savetw', ffstr(0x8AF5)),
        ('gd_m_basic', ffstr(0x8B11)),
        ('gd_words', ffstr(0x8B5B)),
        ('gd_chars', ffstr(0x8B66)),
        ('gd_lines', ffstr(0x8B71)),
        ('gd_free', ffstr(0x8B87)),
        ('gd_drive', ffstr(0x9253)),
        ('gd_press', ffstr(0x8B7C)),
        ('gd_enter', ffstr(0x8D26)),
        ('gd_toconfirm', ffstr(0x8B2D)),
        ('gd_delete', ffstr(0x8B40)),
        ('gd_tochange', ffstr(0x8B4B)),
        ('gd_either', ffstr(0x8F7E)),
        ('gd_typename', ffstr(0x8F99)),
        ('gd_truevid', ffstr(0x8F66)),
        ('gd_editret', ffstr(0x9281)),
        ('gd_ask_save', ffstr(0x8E30)),
        ('gd_ask_load', ffstr(0x8FBD)),
        ('gd_ask_merge', ffstr(0x8FE1)),
        ('gd_ask_view', ffstr(0x8E89)),
        ('gd_toobig', ffstr(0x9049)),
        ('gd_anykey', ffstr(0x90B6)),
        ('gd_wrongtype', ffstr(0x9389)),
        ('gd_notfound', ffstr(0x93BC)),
        ('gd_respecify', ffstr(0x907A)),
        ('gd_editret2', ffstr(0x9287)),
        ('gd_blkname', ffstr(0xCF63)),
        ('gd_v_title', ffstr(0x8EAC)),
        ('gd_v_pause', ffstr(0x8ED1)),
        ('gd_v_quit', ffstr(0x8EF6)),
        ('gd_v_end', ffstr(0x8F2A)),
        ('gd_t_option', ffstr(0x919B)),
        ('gd_t_press', ffstr(0x9212)),
        ('gd_t_proceed', ffstr(0x91B3)),
        ('gd_c_exit', ffstr(0x9E45)),
        ('gd_c_menu', ffstr(0x9E68)),
        ('gd_c_defaults', ffstr(0x9E7E)),
        ('gd_c_confirm', ffstr(0x9E9A)),
        ('gd_c_layout', ffstr(0x9ED7)),
        ('gd_c_layout_t', ffstr(0x9EF5)),
        ('gd_c_dprinter', ffstr(0x9F8F)),
        ('gd_c_init', ffstr(0x9FA0)),
        ('gd_c_dprint', ffstr(0x9FE1)),
        ('gd_c_trans', ffstr(0x9FF1)),
        ('gd_c_program', ffstr(0xA130)),
        ('gd_ask_dmerge', ffstr(0x9028)),
    ]
    # The option lists of customise (0x9F0B, 0xA14E): each entry's text.
    def optlist(addr, names):
        out = []
        for name in names:
            out.append((name, ffstr(addr)))
            addr = mem.index(0xFF, addr)
            while mem[addr] == 0xFF:
                addr += 1
            kind = mem[addr]
            addr += 1 + (0 if kind == 0 else 5 if kind == 1 else 2)
        return out
    files += optlist(0x9F0B, ['gd_o_top', 'gd_o_head', 'gd_o_lines', 'gd_o_foot', 'gd_o_bot'])
    prog = optlist(0xA14E, ['gd_o_pen1', 'gd_o_pen2', 'gd_o_paper', 'gd_o_bord1', 'gd_o_bord2',
                            'gd_o_cursor', 'gd_o_lmargin', 'gd_o_rmargin', 'gd_o_mergech',
                            'gd_o_filech', 'gd_o_stops', None, 'gd_o_spool', None,
                            'gd_o_confirm', 'gd_o_unlock', 'gd_o_edge'])
    files += [(n, d) for n, d in prog if n]
    prt = [
        ('gp_title', ffstr(0x8974)),
        ('gp_title2', ffstr(0x898B)),
        ('gp_title3', ffstr(0x89A2)),
        ('gp_press', ffstr(0x9212)),
        ('gp_enter', ffstr(0x8D26)),
        ('gp_defaults', ffstr(0x8D31)),
        ('gp_invvid', ffstr(0x8D42)),
        ('gp_again', ffstr(0x8D4E)),
        ('gp_truevid', ffstr(0x8D62)),
        ('gp_toprint', ffstr(0x8D6F)),
        ('gp_edit', ffstr(0x905A)),
        ('gp_tomenu', ffstr(0x9063)),
        ('gp_quit', ffstr(0x8925)),
        ('gp_paper', ffstr(0x8945)),
        ('gp_loading', ffstr(0x92A3)),
        ('gp_notfound', ffstr(0x93BC)),
        ('gp_anykey', ffstr(0x90B6)),
        ('gp_dm_title', ffstr(0x909C)),
        ('gp_dm_all', ffstr(0x90CE)),
        ('gp_dm_sel', ffstr(0x90E9)),
        ('gp_dm_print', ffstr(0x9109)),
        ('gp_dm_skip', ffstr(0x912E)),
        ('gp_dm_bad', ffstr(0x914C)),
        ('gp_dm_cont', ffstr(0x917D)),
        ('gp_e1', ffstr(0x8D89)),
        ('gp_e2', ffstr(0x8DAD)),
        ('gp_e3', ffstr(0x8DC7)),
        ('gp_e4', ffstr(0x8DDA)),
        ('gp_e5', ffstr(0x8DF9)),
        ('gp_e6', ffstr(0x8E14)),
        ('gp_c_defaults', ffstr(0x9E7E)),
        ('gp_c_init', ffstr(0x9FBE)),
        ('gp_c_trans', ffstr(0xA00F)),
        ('gp_c_type', ffstr(0xA030)),
        ('gp_c_seqfor', ffstr(0xA052)),
        ('gp_c_keys', ffstr(0xA077)),
        ('gp_c_seq', ffstr(0xA0D9)),
        ('gp_c_retry', ffstr(0xA110)),
        # The table may hold 0xEFCE - 0xE700 bytes; a new record is parsed
        # after its end before that is checked, so it gets 0x22 more.
        ('gp_table', blk(0xE700, 0xEFF0 - 0xE700)),
    ]
    prt += optlist(0x8B97, ['gp_o_start', 'gp_o_finish', 'gp_o_copies', 'gp_o_spacing',
                            'gp_o_single', 'gp_o_ff', 'gp_o_header', 'gp_o_footer',
                            'gp_o_numbers', 'gp_o_topbot', 'gp_o_sides', 'gp_o_startpg',
                            'gp_o_lmargin', 'gp_o_ffend'])
    for fname, items in (('boot_data.c', boot), ('ed_data.c', ed), ('files_data.c', files),
                         ('prt_data.c', prt)):
        with open(os.path.join(out, fname), 'w') as f:
            f.write(head + '\n'.join(carray(n, d) for n, d in items))
    # Tas-Spell's two banks each take their data into their one source file
    # (src/spell/spell1.c, src/spell2/spell2.c), so the tables both need are
    # in both, static.
    spell = spell_data(os.path.join(os.path.dirname(os.path.normpath(src)), 'tasspell-a'))
    both = ('gs_strs', 'gs_stroff', 'gs_class', 'gs_q_')
    two = ('gs_a_', 'gs_w_', 'gs_v_')
    for fname, keep in (('spell1_data.c', lambda n: n.startswith(both) or not n.startswith(two)),
                        ('spell2_data.c', lambda n: n.startswith(both) or n.startswith(two))):
        with open(os.path.join(out, fname), 'w') as f:
            f.write(head + '\n'.join('static ' + carray(n, d) for n, d in spell if keep(n)))


# Tas-Spell's texts (TASSPELL.BIN and TC4.BIN), each 0-terminated: name and
# address.
SPELL_TEXTS = [
    ('gs_nodict', 0xACB6), ('gs_noary', 0xAD15),
    ('gs_m_title', 0xAE5F), ('gs_m_text', 0xAE69), ('gs_m_word', 0xAE86),
    ('gs_m_anag', 0xAEA3), ('gs_m_wild', 0xAEC0), ('gs_m_view', 0xAEDD),
    ('gs_m_user', 0xAEFA), ('gs_m_exit', 0xAF17),
    ('gs_t_printer', 0xA06D), ('gs_t_single', 0xA089), ('gs_t_quit', 0xA0A7),
    ('gs_t_blank', 0xA0BA), ('gs_t_more', 0xA0ED), ('gs_t_done', 0xA108),
    ('gs_v_title', 0xB824), ('gs_v_prompt', 0xB834), ('gs_v_last', 0xB89B),
    ('gs_v_end', 0xB8A4), ('gs_v_keys', 0xB8E2), ('gs_v_keys2', 0xB91F),
    ('gs_v_last2', 0xBA5A), ('gs_v_end2', 0xBA63),
    ('gs_u_vtitle', 0xBE41), ('gs_u_vkey', 0xBE56), ('gs_u_current', 0xC02E),
    ('gs_u_title', 0xC042), ('gs_u_add', 0xC052), ('gs_u_view', 0xC06F),
    ('gs_u_delete', 0xC08C), ('gs_u_change', 0xC0A9), ('gs_u_exit', 0xC0C6),
    ('gs_u_name', 0xC224), ('gs_u_create', 0xC26B), ('gs_u_type', 0xC697),
    ('gs_u_full', 0xC6B9), ('gs_u_isin', 0xC6E3), ('gs_u_notin', 0xC717),
    ('gs_c_title', 0xCBD2), ('gs_c_prompt', 0xCBDD), ('gs_c_isin1', 0xCC04),
    ('gs_c_notin1', 0xCC1B), ('gs_c_wait', 0xCC36), ('gs_c_unwait', 0xCC44),
    ('gs_c_isin', 0xCC52), ('gs_c_notin', 0xCC69), ('gs_c_heads', 0xCC84),
    ('gs_c_none', 0xCCB8), ('gs_c_wait2', 0xCCBD), ('gs_c_none2', 0xCCCB),
    ('gs_c_again', 0xCCD0), ('gs_q_want', 0xCDA8), ('gs_q_sugg', 0xCDB5),
    ('gs_q_more', 0xCDD0), ('gs_q_match', 0xCDF0), ('gs_q_blank', 0xCE0A),
    ('gs_a_title', 0xD5C3), ('gs_a_prompt', 0xD5CD), ('gs_a_single', 0xD5F4),
    ('gs_a_wait', 0xD622), ('gs_a_blank', 0xD630), ('gs_a_unwait', 0xD65B),
    ('gs_a_none', 0xD669), ('gs_a_again', 0xD697),
    ('gs_w_title', 0xDC31), ('gs_w_help', 0xDC3F), ('gs_w_prompt', 0xDCCA),
    ('gs_w_last', 0xDCF1), ('gs_w_end', 0xDCFA), ('gs_w_title2', 0xDD1B),
    ('gs_w_again', 0xDD33),
    ('gs_4_nodict', 0xF1EA), ('gs_4_key', 0xF205), ('gs_4_nouser', 0xF54D),
    ('gs_4_key2', 0xF568),
]


def spell_data(src):
    """The data of bank spell, from TASSPELL.BIN (0x9C00) and TC4.BIN
    (0xF000)."""
    mem = bytearray(65536)
    for name, org in (('TC4.BIN.bin', 0xF000), ('TASSPELL.BIN.bin', 0x9C00)):
        data = open(os.path.join(src, name), 'rb').read()
        mem[org:org + len(data)] = data

    def cstr(addr):
        return bytes(mem[addr:mem.index(0, addr) + 1])

    def w16(addr):
        return mem[addr] | mem[addr + 1] << 8
    out = [(name, cstr(addr)) for name, addr in SPELL_TEXTS]
    # The +3DOS gate's "Press any key ..." after an error message (0xDDE5),
    # ending 0xFF.
    out.append(('gs_dos_key', bytes(mem[0xDDE5:mem.index(0xFF, 0xDDE5) + 1])))
    # The 8 endings (0xECF6) and 128 fragments (0xED06) of DICTION.ARY's
    # records: the strings one after another, each 0-terminated, and the
    # offset of each in that block.
    blob, offs = bytearray(), []
    for i in range(8):
        offs.append(len(blob))
        blob += cstr(w16(0xECF6 + 2 * i))
    for i in range(128):
        offs.append(len(blob))
        blob += cstr(w16(0xED06 + 2 * i))
    out.append(('gs_strs', bytes(blob)))
    out.append(('gs_stroff', b''.join(o.to_bytes(2, 'little') for o in offs)))
    # The character classes 0xEE14 (0xEE13 + 1 + c), for c 0-127; bit 0 is
    # a capital letter.
    out.append(('gs_class', bytes(mem[0xEE14:0xEE14 + 128])))
    # The common words of check text (0xEA2E + 24 n, n 0-29), each
    # 0-terminated. Slot 30 overlaps the ending pointers at 0xECF6 and holds
    # no word.
    out.append(('gs_common', b''.join(cstr(0xEA2E + 24 * n) for n in range(30))))
    # 0xF264-0xF35D at the start of a session: check word's suggestions and
    # scores lie over TC4's code, which Tasword loaded at 0xF000.
    out.append(('gs_tc4_sugg', bytes(mem[0xF264:0xF35E])))
    return out


if __name__ == '__main__':
    main()
