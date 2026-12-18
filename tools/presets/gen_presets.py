#!/usr/bin/env python3
"""STYLE LIBRARY generator:  tools/presets/styles.txt  ->  presets.h  (committed, included from tables.h)

    python3 tools/presets/gen_presets.py            # (re)generate presets.h
    python3 tools/presets/gen_presets.py --check    # exit 1 if presets.h is not up to date (used by the host tests)

One STYLE = one "type" inside a genre.  Each style has 7 sections x (drum 8 lanes + bass + chord) of ONE bar (16 steps):
    INTRO MAIN VAR FILL1 FILL2 BREAK END
MAIN and VAR are written by hand in styles.txt.  Any other section that is not written is DERIVED here by simple rules
(the first 14 styles still use the old rules for BREAK/FILL1 so that they stay byte-identical to the earlier firmware).

Binary layout of one section (44 bytes, identical to the Song layout so loading a drum pattern is a memcpy):
    dr[32] : 8 lanes x 4 bytes, 2 bits per step (0 off, 1 ghost, 2 normal, 3 accent)   == Song.dr[pattern]
    bs[8]  : 16 steps x 4 bits (0 rest, 1..6 chord degree, 7 tie)
    cr[4]  : 16 steps x 2 bits (0 rest, 1 hit, 2 tie)
"""
import os, sys, re

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, 'styles.txt')
OUT = os.path.join(HERE, '..', '..', 'presets.h')
SECS = ['INTRO', 'MAIN', 'VAR', 'FILL1', 'FILL2', 'BREAK', 'END']
LANES = 8


def fail(msg):
    print('presets: ERROR: ' + msg, file=sys.stderr)
    sys.exit(2)


def parse():
    styles, cur, sec = [], None, None
    for n, raw in enumerate(open(SRC, encoding='utf-8'), 1):
        line = raw.split('#', 1)[0].rstrip()
        if not line.strip():
            continue
        t = line.split()
        key = t[0]
        if key == 'style':
            cur = dict(name=line.split(None, 1)[1].strip(), genre='', bpm=120, swing=0, kit=0, bassinst=0, chordinst=0, tmode=0, sec={}, line=n)
            styles.append(cur); sec = None
        elif cur is None:
            fail('line %d: "%s" before any "style"' % (n, key))
        elif key in ('genre',):
            cur['genre'] = line.split(None, 1)[1].strip()
        elif key in ('prog', 'lead'):                      # the style's suggested chord progression / lead phrase (the starting point of the two libraries)
            cur[key + 'name'] = line.split(None, 1)[1].strip()
        elif key in ('bpm', 'swing', 'kit', 'bassinst', 'chordinst', 'tmode'):
            cur[key] = int(t[1])
        elif key == 'section':
            if t[1] not in SECS:
                fail('line %d: unknown section %s' % (n, t[1]))
            sec = dict(d=['.' * 16] * LANES, b='.' * 16, c='.' * 16)
            cur['sec'][t[1]] = sec
        elif sec is None:
            fail('line %d: "%s" outside a section' % (n, key))
        elif re.fullmatch(r'd[0-7]', key):
            sec['d'][int(key[1])] = t[1]
        elif key == 'b':
            sec['b'] = t[1]
        elif key == 'c':
            sec['c'] = t[1]
        else:
            fail('line %d: unknown key %s' % (n, key))
    return styles


def check_section(st, sn, s):
    w = '%s / %s' % (st['name'], sn)
    for l, d in enumerate(s['d']):
        if len(d) != 16 or re.search(r'[^.oxX]', d):
            fail('%s: drum lane %d must be 16 chars of . o x X (got "%s")' % (w, l, d))
    if len(s['b']) != 16 or re.search(r'[^.\-1-6]', s['b']):
        fail('%s: bass must be 16 chars of . - 1-6 (got "%s")' % (w, s['b']))
    if len(s['c']) != 16 or re.search(r'[^.\-x]', s['c']):
        fail('%s: chord must be 16 chars of . - x (got "%s")' % (w, s['c']))
    if s['b'][0] == '-' or s['c'][0] == '-':
        pass  # a tie on step 0 simply continues the previous bar's note; allowed


def lane_set(lane, steps):
    l = list(lane)
    for i, ch in steps.items():
        l[i] = ch
    return ''.join(l)


def derive(st, name):
    """derived sections (used when styles.txt does not give them)"""
    m, v = st['sec']['MAIN'], st['sec']['VAR']
    E = '.' * 16
    if name == 'BREAK':          # old pattern C: only the hat-like lanes (2,3,6) of MAIN keep playing
        d = [m['d'][l] if l in (2, 3, 6) else E for l in range(LANES)]
        return dict(d=d, b=m['b'], c=m['c'])
    if name == 'FILL1':          # old pattern D: MAIN + snare roll on the last 4 steps + toms on the last 2
        d = list(m['d'])
        d[1] = lane_set(d[1], {12: 'x', 13: 'x', 14: 'x', 15: 'X'})
        d[4] = lane_set(d[4], {14: 'x', 15: 'x'})
        return dict(d=d, b=m['b'], c=m['c'])
    if name == 'FILL2':          # half-bar snare build: o . o . x x x X, hats stop for the last 4 steps
        d = list(m['d'])
        d[1] = lane_set(d[1], {8: 'o', 9: '.', 10: 'o', 11: '.', 12: 'x', 13: 'x', 14: 'x', 15: 'X'})
        d[2] = lane_set(d[2], {12: '.', 13: '.', 14: '.', 15: '.'})
        d[3] = lane_set(d[3], {12: '.', 13: '.', 14: '.', 15: '.'})
        return dict(d=d, b=m['b'], c=m['c'])
    if name == 'INTRO':          # groove without kick/snare: hats of MAIN + kick on beats 1 and 3 + crash, long bass/chord
        d = [m['d'][l] if l in (2, 3, 6) else E for l in range(LANES)]
        d[0] = lane_set(E, {0: 'x', 8: 'x'}); d[7] = lane_set(E, {0: 'X'})
        return dict(d=d, b='1' + '-' * 7 + '1' + '-' * 7, c='x' + '-' * 15)
    if name == 'END':            # final hit: kick + snare + crash on step 1, everything rings out
        d = [E] * LANES
        d[0] = lane_set(E, {0: 'X'}); d[1] = lane_set(E, {0: 'x'}); d[7] = lane_set(E, {0: 'X'})
        return dict(d=d, b='1' + '-' * 15, c='x' + '-' * 15)
    raise KeyError(name)


def pack(s):
    dr = [0] * 32
    for l, d in enumerate(s['d']):
        for i, ch in enumerate(d):
            v = {'.': 0, 'o': 1, 'x': 2, 'X': 3}[ch]
            dr[l * 4 + (i >> 2)] |= v << ((i & 3) * 2)
    bs = [0] * 8
    for i, ch in enumerate(s['b']):
        v = 7 if ch == '-' else (0 if ch == '.' else int(ch))
        bs[i >> 1] |= v << ((i & 1) * 4)
    cr = [0] * 4
    for i, ch in enumerate(s['c']):
        v = 2 if ch == '-' else (1 if ch == 'x' else 0)
        cr[i >> 2] |= v << ((i & 3) * 2)
    return dr, bs, cr


def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def generate():
    styles = parse()
    if not styles:
        fail('no styles')
    names = set()
    for st in styles:
        w = st['name']
        if w in names:
            fail('duplicate style name ' + w)
        names.add(w)
        if len(w) > 16 or len(st['genre']) > 20:
            fail('%s: name must be <= 16 chars and genre <= 20 chars' % w)
        if not st['genre']:
            fail('%s: genre missing' % w)
        if not (50 <= st['bpm'] <= 200 and 0 <= st['swing'] <= 3):
            fail('%s: bpm 50-200 / swing 0-3' % w)
        for need in ('MAIN', 'VAR'):
            if need not in st['sec']:
                fail('%s: section %s is required' % (w, need))
        for sn in SECS:
            if sn not in st['sec']:
                st['sec'][sn] = derive(st, sn)
            check_section(st, sn, st['sec'][sn])
    pcats, progs = build_progs(); lcats, leads = build_leads()
    pidx = {p['name']: i for i, p in enumerate(progs)}; lidx = {p['name']: i for i, p in enumerate(leads)}
    for st in styles:
        for key, idx, lib in (('prog', pidx, 'progressions.txt'), ('lead', lidx, 'leads.txt')):
            nm = st.get(key + 'name')
            if nm is None:
                st[key + 'idx'] = 255
            elif nm not in idx:
                fail('%s: suggested %s "%s" is not in %s' % (st['name'], key, nm, lib))
            else:
                st[key + 'idx'] = idx[nm]
    genres = []
    for st in styles:
        if st['genre'] not in genres:
            genres.append(st['genre'])
    order = [i for g in genres for i, st in enumerate(styles) if st['genre'] == g]   # display order: grouped by genre, file order inside
    o = []
    o.append('// GENERATED by tools/presets/gen_presets.py from tools/presets/styles.txt -- DO NOT EDIT BY HAND\n')
    o.append('// %d styles x %d sections.  Section layout: dr[32] (== Song.dr[pattern]), bs[8] (4 bit/step: 0 rest 1-6 degree 7 tie), cr[4] (2 bit/step: 0 rest 1 hit 2 tie)\n' % (len(styles), len(SECS)))
    o.append('#define NSTYLE %d\n#define NSEC %d\n#define NGENRE %d\n' % (len(styles), len(SECS), len(genres)))
    o.append('const char* const SECN[NSEC] = { %s };\n' % ', '.join(cstr(s) for s in SECS))
    o.append('const StyleDef STYLE[NSTYLE] = {\n')
    for st in styles:
        o.append(' { %s, %s, %d, %d, %d, %d, %d, %d },\n' % (cstr(st['name']), cstr(st['genre']), st['bpm'], st['swing'], st['kit'], st['bassinst'], st['chordinst'], st['tmode']))
    o.append('};\n')
    o.append('const uint8_t STYLE_ORD[NSTYLE] = { %s };   // style indices in display order (grouped by genre)\n' % ', '.join(str(i) for i in order))
    o.append('const uint8_t STYLE_PROG[NSTYLE] = { %s };   // the style\'s suggested chord progression (index into PROG[] in progs.h) or 255\n' % ', '.join(str(st['progidx']) for st in styles))
    o.append('const uint8_t STYLE_LEAD[NSTYLE] = { %s };   // the style\'s suggested lead phrase (index into LEADP[] in leads.h) or 255\n' % ', '.join(str(st['leadidx']) for st in styles))
    o.append('const PSec PSECS[NSTYLE][NSEC] = {\n')
    for st in styles:
        o.append(' { // %s\n' % st['name'])
        for sn in SECS:
            dr, bs, cr = pack(st['sec'][sn])
            o.append('  { {%s}, {%s}, {%s} }, // %s\n' % (','.join(map(str, dr)), ','.join(map(str, bs)), ','.join(map(str, cr)), sn))
        o.append(' },\n')
    o.append('};\n')
    return ''.join(o), len(styles)



# ============================ chord progressions & lead phrases ============================
PROG_SRC = os.path.join(HERE, 'progressions.txt')
LEAD_SRC = os.path.join(HERE, 'leads.txt')
PROG_OUT = os.path.join(HERE, '..', '..', 'progs.h')
LEAD_OUT = os.path.join(HERE, '..', '..', 'leads.h')
FIG_SRC = os.path.join(HERE, 'figures.txt')
FIG_OUT = os.path.join(HERE, '..', '..', 'figs.h')
BFIG_SRC = os.path.join(HERE, 'bassfigs.txt')
BFIG_OUT = os.path.join(HERE, '..', '..', 'bassfigs.h')
SCALES = {'MAJOR': 0, 'MINOR': 1, 'DORIAN': 2, 'MIXOLYD': 3, 'HARM MIN': 7, 'LYDIAN': 17, 'PHRYGIAN': 18}   # = SCNAME[] in tables.h
ROMAN = {'I': 0, 'II': 2, 'III': 4, 'IV': 5, 'V': 7, 'VI': 9, 'VII': 11}
# chord quality numbers = CQN[] in tables.h:  0 major  1 minor  2 7th  3 m7  4 M7  5 sus4  6 dim  7 power
def parse_chord(tok):
    """Roman numeral (relative to the tonic) -> (semitones above the tonic, quality)"""
    m = re.fullmatch(r'([b#]?)(VII|VI|IV|V|III|II|I|vii|vi|iv|v|iii|ii|i)(M7|maj7|7|sus4|dim|5)?', tok)
    if not m:
        raise ValueError('bad chord "%s"' % tok)
    acc, rn, suf = m.groups()
    upper = rn.isupper()
    off = (ROMAN[rn.upper()] + (1 if acc == '#' else -1 if acc == 'b' else 0)) % 12
    if suf is None:
        q = 0 if upper else 1
    elif suf == '7':
        q = 2 if upper else 3
    elif suf in ('M7', 'maj7'):
        if not upper:
            raise ValueError('"%s": a major 7th needs an upper-case numeral' % tok)
        q = 4
    elif suf == 'sus4':
        if not upper:
            raise ValueError('"%s": sus4 needs an upper-case numeral' % tok)
        q = 5
    elif suf == 'dim':
        q = 6
    else:
        q = 7
    return off, q


def parse_lib(path, kind):
    cats, items, cur = [], [], None
    for n, raw in enumerate(open(path, encoding='utf-8'), 1):
        line = raw.split('#', 1)[0].strip()
        if not line:
            continue
        if line.startswith('cat '):
            name = line[4:].strip()
            if len(name) > 12:
                fail('%s line %d: category name <= 12 chars' % (os.path.basename(path), n))
            if name not in cats:
                cats.append(name)
            cur = cats.index(name)
        elif line.startswith(kind + ' '):
            if cur is None:
                fail('%s line %d: %s before any cat' % (os.path.basename(path), n, kind))
            parts = [x.strip() for x in line[len(kind) + 1:].split('|')]
            items.append((parts, cur, n))
        else:
            fail('%s line %d: unknown line "%s"' % (os.path.basename(path), n, line))
    return cats, items


def build_progs():
    cats, items = parse_lib(PROG_SRC, 'prog')
    progs, names = [], set()
    for parts, cat, n in items:
        if len(parts) != 3:
            fail('progressions.txt line %d: prog NAME | SCALE | chords' % n)
        name, scale, chords = parts
        if not name or len(name) > 16 or name in names:
            fail('progressions.txt line %d: name "%s" must be 1-16 chars and unique' % (n, name))
        names.add(name)
        if scale not in SCALES:
            fail('progressions.txt line %d: unknown scale "%s" (%s)' % (n, scale, ', '.join(SCALES)))
        toks = chords.split()
        if not 1 <= len(toks) <= 16:
            fail('progressions.txt line %d: 1-16 chords (got %d)' % (n, len(toks)))
        try:
            ch = [parse_chord(t) for t in toks]
        except ValueError as e:
            fail('progressions.txt line %d: %s' % (n, e))
        progs.append(dict(name=name, cat=cat, scale=SCALES[scale], len=len(toks), ch=[(q << 4) | off for off, q in ch], text=chords))
    # no two progressions may be the same chords (they would only clutter the list)
    bykey = {}
    for p in progs:
        k = tuple(p['ch'][:p['len']])
        if k in bykey:
            fail('progressions.txt: "%s" has exactly the same chords as "%s"' % (p['name'], bykey[k]))
        bykey[k] = p['name']
    # contiguous categories (the file order is the display order)
    seen = []
    for p in progs:
        if not seen or seen[-1] != p['cat']:
            if p['cat'] in seen:
                fail('progressions.txt: category "%s" appears in two places' % cats[p['cat']])
            seen.append(p['cat'])
    return cats, progs


def lead_byte(c):
    if c == '.':
        return 0
    if c == '-':
        return 1
    if '1' <= c <= '7':
        return 20 + ord(c) - ord('1')
    if 'a' <= c <= 'g':
        return 27 + ord(c) - ord('a')
    if 'A' <= c <= 'G':
        return 13 + ord(c) - ord('A')
    raise ValueError('bad note character "%s"' % c)


def build_leads():
    cats, items = parse_lib(LEAD_SRC, 'lead')
    leads, names = [], set()
    for parts, cat, n in items:
        if len(parts) != 2:
            fail('leads.txt line %d: lead NAME | bars' % n)
        name, bars = parts
        if not name or len(name) > 16 or name in names:
            fail('leads.txt line %d: name "%s" must be 1-16 chars and unique' % (n, name))
        names.add(name)
        bl = bars.split()
        if len(bl) not in (1, 2, 4):
            fail('leads.txt line %d: a phrase has 1, 2 or 4 bars (got %d)' % (n, len(bl)))
        d = [[0] * 16 for _ in range(4)]
        for b, bar in enumerate(bl):
            if len(bar) != 16:
                fail('leads.txt line %d: bar %d must be 16 characters (got %d)' % (n, b + 1, len(bar)))
            try:
                d[b] = [lead_byte(c) for c in bar]
            except ValueError as e:
                fail('leads.txt line %d: %s' % (n, e))
            if bar[0] == '-' and b == 0:
                fail('leads.txt line %d: a phrase cannot start with a tie' % n)
        leads.append(dict(name=name, cat=cat, len=len(bl), d=d))
    bykey = {}
    for p in leads:
        k = tuple(tuple(b) for b in p['d'][:p['len']])
        if k in bykey:
            fail('leads.txt: "%s" is exactly the same phrase as "%s"' % (p['name'], bykey[k]))
        bykey[k] = p['name']
    seen = []
    for p in leads:
        if not seen or seen[-1] != p['cat']:
            if p['cat'] in seen:
                fail('leads.txt: category "%s" appears in two places' % cats[p['cat']])
            seen.append(p['cat'])
    return cats, leads


def fig_byte(c):
    """chord-tone figure character -> byte: 0 rest, 1 tie, 2 + (octave+1)*4 + tone  (tone 0 root, 1 third, 2 fifth, 3 top tone; octave -1 0 +1)"""
    if c == '.':
        return 0
    if c == '-':
        return 1
    for oct_, chars in ((-1, 'ACEG'), (0, '1357'), (1, 'aceg')):
        if c in chars:
            return 2 + (oct_ + 1) * 4 + chars.index(c)
    raise ValueError('bad chord-tone character "%s"' % c)


def build_figs():
    cats, items = parse_lib(FIG_SRC, 'fig')
    figs, names = [], set()
    for parts, cat, n in items:
        if len(parts) != 2:
            fail('figures.txt line %d: fig NAME | bar [bar]' % n)
        name, bars = parts
        if not name or len(name) > 16 or name in names:
            fail('figures.txt line %d: name "%s" must be 1-16 chars and unique' % (n, name))
        names.add(name)
        bl = bars.split()
        if len(bl) not in (1, 2):
            fail('figures.txt line %d: a figure has 1 or 2 bars (got %d)' % (n, len(bl)))
        d = [[0] * 16 for _ in range(2)]
        for b, bar in enumerate(bl):
            if len(bar) != 16:
                fail('figures.txt line %d: bar %d must be 16 characters (got %d)' % (n, b + 1, len(bar)))
            try:
                d[b] = [fig_byte(c) for c in bar]
            except ValueError as e:
                fail('figures.txt line %d: %s' % (n, e))
            if not any(v > 1 for v in d[b]):
                fail('figures.txt line %d: bar %d needs at least one note' % (n, b + 1))
            for i in range(16):
                if d[b][i] == 1:
                    prev = d[b][i - 1] if i > 0 else (d[b - 1][15] if b > 0 else 0)
                    if prev == 0:
                        fail('figures.txt line %d: a tie must follow a note (bar %d step %d)' % (n, b + 1, i + 1))
        figs.append(dict(name=name, cat=cat, len=len(bl), d=d))
    bykey = {}
    for p in figs:
        k = tuple(tuple(b) for b in p['d'][:p['len']])
        if k in bykey:
            fail('figures.txt: "%s" is exactly the same figure as "%s"' % (p['name'], bykey[k]))
        bykey[k] = p['name']
    seen = []
    for p in figs:
        if not seen or seen[-1] != p['cat']:
            if p['cat'] in seen:
                fail('figures.txt: category "%s" appears in two places' % cats[p['cat']])
            seen.append(p['cat'])
    return cats, figs


def gen_figs_h():
    cats, figs = build_figs()
    o = ['// GENERATED by tools/presets/gen_presets.py from tools/presets/figures.txt -- DO NOT EDIT BY HAND\n',
         '// step byte: 0 rest, 1 tie, else 2 + (octave+1)*4 + tone (tone 0 root, 1 third, 2 fifth, 3 top tone; octave -1 0 +1); len = 1 or 2 bars; resolved to the chord of each bar when applied\n',
         '#define NFIG %d\n#define NFCAT %d\n' % (len(figs), len(cats)),
         'const char* const FCATN[NFCAT] = { %s };\n' % ', '.join(cstr(c) for c in cats),
         'const PFig FIGP[NFIG] = {\n']
    for p in figs:
        bars = ','.join('{%s}' % ','.join(map(str, b)) for b in p['d'])
        o.append(' { %s, %d, %d, {%s} },\n' % (cstr(p['name']), p['cat'], p['len'], bars))
    o.append('};\n')
    return ''.join(o), len(figs)


def bfig_byte(c):
    """bass figure character -> the BASS pattern byte (0 rest, 128 tie, 1 root, 2 third, 3 fifth, 4 octave up, 5 top tone, 6 root octave down)"""
    m = {'.': 0, '-': 128, '1': 1, '3': 2, '5': 3, '8': 4, '7': 5, 'L': 6}
    if c in m:
        return m[c]
    raise ValueError('bad bass character "%s"' % c)


def build_bfigs():
    cats, items = parse_lib(BFIG_SRC, 'bfig')
    figs, names = [], set()
    for parts, cat, n in items:
        if len(parts) != 2:
            fail('bassfigs.txt line %d: bfig NAME | bar' % n)
        name, bar = parts
        if not name or len(name) > 16 or name in names:
            fail('bassfigs.txt line %d: name "%s" must be 1-16 chars and unique' % (n, name))
        names.add(name)
        if len(bar) != 16:
            fail('bassfigs.txt line %d: a figure is exactly 16 characters (got %d)' % (n, len(bar)))
        try:
            d = [bfig_byte(c) for c in bar]
        except ValueError as e:
            fail('bassfigs.txt line %d: %s' % (n, e))
        if not any(0 < v < 128 for v in d):
            fail('bassfigs.txt line %d: a figure needs at least one note' % n)
        if d[0] == 128:
            fail('bassfigs.txt line %d: a figure cannot start with a tie' % n)
        for i in range(1, 16):
            if d[i] == 128 and d[i - 1] == 0:
                fail('bassfigs.txt line %d: a tie must follow a note (step %d follows a rest)' % (n, i + 1))
        figs.append(dict(name=name, cat=cat, d=d))
    bykey = {}
    for p in figs:
        k = tuple(p['d'])
        if k in bykey:
            fail('bassfigs.txt: "%s" is exactly the same figure as "%s"' % (p['name'], bykey[k]))
        bykey[k] = p['name']
    seen = []
    for p in figs:
        if not seen or seen[-1] != p['cat']:
            if p['cat'] in seen:
                fail('bassfigs.txt: category "%s" appears in two places' % cats[p['cat']])
            seen.append(p['cat'])
    return cats, figs


def gen_bfigs_h():
    cats, figs = build_bfigs()
    o = ['// GENERATED by tools/presets/gen_presets.py from tools/presets/bassfigs.txt -- DO NOT EDIT BY HAND\n',
         '// step byte = the BASS pattern byte itself: 0 rest, 128 tie, 1 root, 2 third, 3 fifth, 4 octave up, 5 top tone, 6 root octave down (chord-relative: it follows the chords by itself)\n',
         '#define NBFIG %d\n#define NBFCAT %d\n' % (len(figs), len(cats)),
         'const char* const BFCATN[NBFCAT] = { %s };\n' % ', '.join(cstr(c) for c in cats),
         'const PBFig BFIGP[NBFIG] = {\n']
    for p in figs:
        o.append(' { %s, %d, {%s} },\n' % (cstr(p['name']), p['cat'], ','.join(map(str, p['d']))))
    o.append('};\n')
    return ''.join(o), len(figs)


def gen_progs_h():
    cats, progs = build_progs()
    o = ['// GENERATED by tools/presets/gen_presets.py from tools/presets/progressions.txt -- DO NOT EDIT BY HAND\n',
         '// chord byte = (quality << 4) | semitones above the tonic (the song key is added when applied); quality numbers = CQN[]\n',
         '#define NPROG %d\n#define NPCAT %d\n' % (len(progs), len(cats)),
         'const char* const PCATN[NPCAT] = { %s };\n' % ', '.join(cstr(c) for c in cats),
         'const PProg PROG[NPROG] = {\n']
    for p in progs:
        ch = p['ch'] + [0] * (16 - len(p['ch']))
        o.append(' { %s, %d, %d, %d, {%s} }, // %s\n' % (cstr(p['name']), p['cat'], p['scale'], p['len'], ','.join(map(str, ch)), p['text']))
    o.append('};\n')
    return ''.join(o), len(progs)


def gen_leads_h():
    cats, leads = build_leads()
    o = ['// GENERATED by tools/presets/gen_presets.py from tools/presets/leads.txt -- DO NOT EDIT BY HAND\n',
         '// note byte: 0 rest, 1 tie, 13..33 = scale degree + 20 (degree -7..+13, 0 = the key note; resolved to the song key/scale when loaded)\n',
         '#define NLEAD %d\n#define NLCAT %d\n' % (len(leads), len(cats)),
         'const char* const LCATN[NLCAT] = { %s };\n' % ', '.join(cstr(c) for c in cats),
         'const PLead LEADP[NLEAD] = {\n']
    for p in leads:
        bars = ','.join('{%s}' % ','.join(map(str, b)) for b in p['d'])
        o.append(' { %s, %d, %d, {%s} },\n' % (cstr(p['name']), p['cat'], p['len'], bars))
    o.append('};\n')
    return ''.join(o), len(leads)


def selftest():
    """the derivation rules (used for any section styles.txt does not give) must keep working: they are the safety net for new styles"""
    E = '.' * 16
    main = dict(d=['x.....x.x.x.....', '....x.......x...', 'x.x.x.x.x.x.x.x.', E, E, E, E, E], b='1.1.1.1.1.1.1.1.', c='x-x-x-x-x-x-x-x-')
    st = dict(name='T', sec=dict(MAIN=main, VAR=main))
    def hit(sec, l, i): return sec['d'][l][i] != '.'
    br = derive(st, 'BREAK'); assert [l for l in range(8) if br['d'][l] != E] == [2], 'BREAK keeps only the hat-like lanes'
    f1 = derive(st, 'FILL1'); assert f1['d'][1][12:] == 'xxxX' and f1['d'][4][14:] == 'xx', 'FILL1 = snare roll + toms in the last steps'
    f2 = derive(st, 'FILL2'); assert f2['d'][1][8:] == 'o.o.xxxX' and f2['d'][2][12:] == '....', 'FILL2 = half-bar snare build, hats stop'
    it = derive(st, 'INTRO'); assert hit(it, 0, 0) and hit(it, 0, 8) and not hit(it, 0, 4) and it['d'][7][0] == 'X' and it['d'][1] == E and it['d'][2] == main['d'][2], 'INTRO = hats + kick on 1 and 3 + crash, no snare'
    en = derive(st, 'END'); assert en['d'][0][0] == 'X' and en['d'][1][0] == 'x' and en['d'][7][0] == 'X' and en['d'][0][1:] == '.' * 15 and en['b'] == '1' + '-' * 15 and en['c'] == 'x' + '-' * 15, 'END = one big hit that rings out'
    for sn in ('BREAK', 'FILL1', 'FILL2', 'INTRO', 'END'):
        check_section(dict(name='T'), sn, derive(st, sn))
    print('presets selftest OK (derivation rules)')
    # --- Roman numerals ---
    exp = {'I': (0, 0), 'V7': (7, 2), 'vi': (9, 1), 'bVII': (10, 0), 'IM7': (0, 4), 'imaj7' if False else 'IVmaj7': (5, 4), 'iidim': (2, 6), 'bIII': (3, 0), 'iv': (5, 1), 'ii7': (2, 3),
           'i7': (0, 3), 'Isus4': (0, 5), 'I5': (0, 7), '#iv': (6, 1), 'bII': (1, 0), 'viidim': (11, 6), 'bVI7': (8, 2), 'III': (4, 0), 'VII': (11, 0)}
    for t, v in exp.items():
        assert parse_chord(t) == v, 'parse_chord(%s) = %s, expected %s' % (t, parse_chord(t), v)
    for bad in ('', 'IIII', 'VIII', 'x', 'iM7', 'isus4', 'I9', 'bb', 'Imaj', '7'):
        try:
            parse_chord(bad)
        except ValueError:
            continue
        raise AssertionError('parse_chord accepted "%s"' % bad)
    # --- lead characters ---
    assert [lead_byte(c) for c in '.-1357abgABG'] == [0, 1, 20, 22, 24, 26, 27, 28, 33, 13, 14, 19], 'lead_byte'
    assert lead_byte('1') - 20 == 0 and lead_byte('a') - 20 == 7 and lead_byte('A') - 20 == -7
    for bad in ('x', '8', 'h', 'H', '0', '#'):
        try:
            lead_byte(bad)
        except ValueError:
            continue
        raise AssertionError('lead_byte accepted "%s"' % bad)
    print('presets selftest OK (Roman numerals, lead characters)')
    # --- chord-tone figure characters ---
    assert [fig_byte(c) for c in '.-1357aceg'] == [0, 1, 6, 7, 8, 9, 10, 11, 12, 13] and [fig_byte(c) for c in 'ACEG'] == [2, 3, 4, 5], 'fig_byte'
    for bad in ('x', '2', '4', '6', 'b', 'B', 'h', '0'):
        try:
            fig_byte(bad)
        except ValueError:
            continue
        raise AssertionError('fig_byte accepted "%s"' % bad)
    assert [bfig_byte(c) for c in '.-13578L'] == [0, 128, 1, 2, 3, 5, 4, 6], 'bfig_byte'
    for bad in ('x', '2', '4', '6', '9', 'l', 'a', '0'):
        try:
            bfig_byte(bad)
        except ValueError:
            continue
        raise AssertionError('bfig_byte accepted "%s"' % bad)
    print('presets selftest OK (chord-tone figure characters, bass figure characters)')



if __name__ == '__main__':
    if '--selftest' in sys.argv:
        selftest(); sys.exit(0)
    outs = []
    text, n = generate()
    outs.append((OUT, text, '%d styles' % n))
    t2, n2 = gen_progs_h(); outs.append((PROG_OUT, t2, '%d progressions' % n2))
    t3, n3 = gen_leads_h(); outs.append((LEAD_OUT, t3, '%d lead phrases' % n3))
    t4, n4 = gen_figs_h(); outs.append((FIG_OUT, t4, '%d chord-tone figures' % n4))
    t5, n5 = gen_bfigs_h(); outs.append((BFIG_OUT, t5, '%d bass figures' % n5))
    if '--check' in sys.argv:
        bad = False
        for path, txt, what in outs:
            cur = open(path, encoding='utf-8').read() if os.path.exists(path) else ''
            if cur != txt:
                print('%s is OUT OF DATE: run python3 tools/presets/gen_presets.py' % os.path.basename(path)); bad = True
            else:
                print('%s is up to date (%s)' % (os.path.basename(path), what))
        sys.exit(1 if bad else 0)
    for path, txt, what in outs:
        open(path, 'w', encoding='utf-8').write(txt)
        print('wrote %s (%s, %d bytes)' % (os.path.normpath(path), what, len(txt)))
