# Checks lang/translations.txt against the launcher's sources: every text passed to T(), F() or N() (and the texts
# Make() and the Store table show) must have a line, with all eight columns filled and the same %1..%9 in each.
# usage: python lang/check_lang.py [--missing]   (--missing: print the English of the texts that have no line, one a line)
import os, re, sys

sys.stdout.reconfigure(encoding="utf-8")
here = os.path.dirname(os.path.abspath(__file__))
src = os.path.join(here, '..', 'src')
LANGS = 8  # en fr es pt de tr zh ar

LIT = r'L"(?:[^"\\]|\\.)*"'
LITS = r'(?:%s\s*)+' % LIT


def decode(lits):
    """C++ wide literals (adjacent ones joined) -> the text, with a line break written as \\n."""
    out = ''
    for body in re.findall(r'L"((?:[^"\\]|\\.)*)"', lits):
        i = 0
        while i < len(body):
            c = body[i]
            if c != '\\':
                out += c; i += 1; continue
            e = body[i + 1]
            if e == 'n': out += '\\n'; i += 2
            elif e in '"\\\'': out += e; i += 2
            elif e == 'x':
                m = re.match(r'[0-9A-Fa-f]+', body[i + 2:]); out += chr(int(m.group(0), 16)); i += 2 + len(m.group(0))
            elif e == 'u':
                out += chr(int(body[i + 2:i + 6], 16)); i += 6
            else: raise ValueError('escape \\%s in %s' % (e, body))
    return out


def texts():
    found = {}
    for name in sorted(os.listdir(src)):
        if not name.endswith(('.inc', '.cpp')) or name == 'store.inc': continue
        code = open(os.path.join(src, name), encoding='utf-8').read()
        code = re.sub(r'^\s*//.*$', '', code, flags=re.M)
        pats = [r'\b[TFN]\(\s*(%s)' % LITS,                                   # T(L"..."), F(L"...", ...), N(L"...")
                r'\b[TF]\(\s*[^;]*?\?\s*(%s)\s*:\s*(%s)' % (LITS, LITS),     # T(c ? L"a" : L"b")
                r'\bMake\(L"(?:STATIC|BUTTON)",\s*(%s)' % LITS,                # labels and buttons
                r'kWhatsNew\[\]\s*=\s*(%s)' % LITS]
        for p in pats:
            for m in re.finditer(p, code):
                for g in m.groups():
                    t = decode(g)
                    if t and re.search('[A-Za-z]', t): found.setdefault(t, name)
    # the Store's tags
    for t in re.findall(r'L"(ONE MOD MENU AT A TIME|COMES WITH CHIEV VI|ALREADY IN CHIEV VI)"', open(os.path.join(src, 'store.inc'), encoding='utf-8').read()):
        found.setdefault(t, 'store.inc')
    return found


def table():
    rows, bad = {}, 0
    for n, line in enumerate(open(os.path.join(here, 'translations.txt'), encoding='utf-8'), 1):
        line = line.rstrip('\n').rstrip('\r').lstrip('﻿')
        if not line or line.startswith('#'): continue
        cols = line.split('|')
        if len(cols) != LANGS:
            print('line %d: %d columns, not %d: %s' % (n, len(cols), LANGS, line[:80])); bad += 1; continue
        holes = sorted(re.findall(r'%[1-9]', cols[0]))
        for i, c in enumerate(cols[1:], 1):
            if not c.strip():
                print('line %d: column %d is empty: %s' % (n, i + 1, cols[0][:60])); bad += 1
            elif sorted(re.findall(r'%[1-9]', c)) != holes:
                print('line %d: column %d has other %%n than the English: %s' % (n, i + 1, c)); bad += 1
        if cols[0] in rows:
            print('line %d: the same English twice: %s' % (n, cols[0][:60])); bad += 1
        rows[cols[0]] = cols
    return rows, bad


# Names that stay as they are in every language (no line needed).
KEEP = {'Chiev VI ', 'Series S', 'Series X'}

found = {t: f for t, f in texts().items() if t not in KEEP}
rows, bad = table()
missing = [t for t in found if t not in rows]
unused = [t for t in rows if t not in found]
if '--missing' in sys.argv:
    for t in missing: print(t)
    sys.exit(0)
for t in missing: print('no line for (%s): %s' % (found[t], t))
for t in unused: print('not used any more: %s' % t)
print('%d texts in the sources, %d lines, %d missing, %d unused, %d problems' % (len(found), len(rows), len(missing), len(unused), bad))
sys.exit(1 if missing or bad else 0)
