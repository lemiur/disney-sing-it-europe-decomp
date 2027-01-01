"""status_chart.py [--check]: the progress map docs/status.svg, the figures of the README's banners (docs/readme/banner-dark.svg and
banner-light.svg) and the line under the map in README.md.

It needs neither the game nor a compiler, only the lists in config/:
  game      config/functions.csv, without the functions that the compiler wrote; open ones stand in config/open.csv
  engine    config/engine.csv, the engine's functions built without optimisation; open ones stand in config/open.csv
  compiler  what the compiler wrote into the game's files (config/functions.csv) and what it made from templates and headers
            (config/emitted.csv, which tools/emitted.py writes)
  library   config/named.csv, which tools/named.py writes, and the library functions that only config/emitted.csv has
            and FMOD's written functions: config/fmod.csv, which tools/fmod.py writes
  unwritten config/left_out.csv, the functions that stand in none of these lists: nobody has written them yet. Nearly all were built with
            optimisation
tools/compare.py, named.py, fmod.py and emitted.py prove the states, on a computer that has the game.
Left in the map: every listed function in address order. Right: the folders of the source, each sized by its functions and filled from the
bottom with its matched share.
--check changes nothing and ends with exit code 1 if a file is out of date."""
import csv, html, math, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BACKGROUND, DONE, OPEN, TEXT = '#0d1117', '#2ea043', '#a4a61d', '#f0f6fc'
FONT = 'font-family="Verdana,Geneva,sans-serif"'
WIDTH, CELL, COLUMNS, RIGHT_X, RIGHT_WIDTH, TOP = 1200, 4, 100, 426, 762, 66
CATEGORIES = [('game', 'Game code'), ('engine', 'Engine, without optimisation'),
              ('compiler', 'From templates and headers'), ('library', 'Libraries'), ('unwritten', 'Not written yet')]
COMPILER_MADE = ('Game', 'STL game', 'STL helpers', 'GCC threads')
FIGURE = re.compile(r'<g data-figure="(\w+)" data-end="([\d.]+)" data-advance="([\d.]+)" data-spacing="([\d.]+)"([^>]*)>'
                    r'.*?</g>', re.S)
BAR = re.compile(r'<rect data-bar="(\w+)" data-full="([\d.]+)"([^>]*?) width="[\d.]+"')


def path(*parts):
    return os.path.join(ROOT, *parts)


def table(name):
    if not os.path.exists(path('config', name)):
        return []
    with open(path('config', name), encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f))


def functions():
    """[dict(category, address, bytes, name, file, percent)] in address order; each address once. An open function never has 100%."""
    out = {}

    def add(category, source, name, address, size, percent):
        out.setdefault(int(address, 16), dict(category=category, address=int(address, 16), bytes=int(size), name=name,
                                              file=source, percent=percent))

    waiting = {(r['file'], r['name']): min(99.99, float(r['right'] or 0)) for r in table('open.csv')}
    unused = set(waiting)

    def state(source, name):
        unused.discard((source, name))
        return waiting.get((source, name), 100)

    for r in table('functions.csv'):
        if r['kind'] == 'generated':
            add('compiler', 'src/' + r['file'], r['name'], r['address'], r['size'], state(r['file'], r['name']))
        elif r['kind'] != 'engine':
            add('game', 'src/' + r['file'], r['name'], r['address'], r['size'], state(r['file'], r['name']))
    for r in table('engine.csv'):
        source = r['unit'] if r['unit'].startswith('engine/') else r['header'] or 'src/' + r['unit']
        if not source.startswith(('engine/', 'src/')):
            source = 'src/' + source
        add('engine', source, r['name'], r['address'], r['size'], state(r['unit'], r['name']))
    for r in table('named.csv'):
        right = 100 if r['state'] == 'match' else min(99.99, float(r['right'] or 0))
        add('library', r['file'] or 'named/(not written)', r['name'], r['address'], r['size'], right)
    for r in table('fmod.csv'):
        if r['state']:                                       # the others are not written yet: config/left_out.csv has them
            add('library', r['file'], r['name'], r['address'], r['size'], 100 if r['state'] == 'match' else min(99.99, float(r['right'] or 0)))
    for r in table('emitted.csv'):
        if r['state'] == 'optimised':
            continue
        unit = re.sub(r'^.*src/main/', '', r['unit'])
        where = r['object'] or (unit if not unit.startswith('..') else '')
        if where and not where.startswith(('engine/', 'named/')):
            where = 'src/' + where
        category = 'compiler' if r['library'] in COMPILER_MADE else 'library'
        add(category, where or 'named/(not written)', r['name'], r['address'], r['size'], 100 if r['state'] == 'match' else 0)
    for r in table('left_out.csv'):
        add('unwritten', 'not written/' + r['what'], r['name'], r['address'], r['size'], 0)
    if unused:
        sys.exit('in config/open.csv but in no list: ' + ', '.join(name for _file, name in sorted(unused)))
    return [out[a] for a in sorted(out)]


def share(part, whole):
    """A percentage that says 100 only when nothing is left."""
    return '100' if part == whole else f'{min(99.99, 100 * part / whole):.2f}'


def count(rows):
    """matched functions, functions, matched bytes, bytes"""
    done = [r for r in rows if r['percent'] == 100]
    return len(done), len(rows), sum(r['bytes'] for r in done), sum(r['bytes'] for r in rows)


def sentence(label, rows):
    a, b, c, d = count(rows)
    return f'{label}: {a:,} of {b:,} functions ({share(a, b)}%), {c:,} of {d:,} bytes ({share(c, d)}%).'


def width_of(s, size, bold=False):
    groups = [('ijl|', .274), ('f ', .352), ('.,;\'', .364), ('t', .394), ('r', .427), ('/():-', .454),
              ('csz', .525), ('aekvxy', .6), ('bdgpqhnuo', .623), ('0123456789_', .636), ('w=', .818), ('m', .973)]
    return 1.05 * size * (1.12 if bold else 1) * sum(next((v for k, v in groups if c in k), .8) for c in s)


def squarify(items, x, y, w, h):
    """items: [(value, key)], largest first; returns [(key, x, y, w, h)]"""
    out, total = [], sum(v for v, _ in items)
    while items:
        scale, short, row, best = w * h / total, min(w, h), [], math.inf
        for v, k in items:
            trial = row + [(v * scale, k)]
            s = sum(a for a, _ in trial)
            worst = max(max(short * short * a / (s * s), s * s / (short * short * a)) for a, _ in trial)
            if worst > best:
                break
            row, best = trial, worst
        thick, pos = sum(a for a, _ in row) / short, 0
        for a, k in row:
            out.append((k, x, y + pos, thick, a / thick) if w >= h else (k, x + pos, y, a / thick, thick))
            pos += a / thick
        if w >= h:
            x, w = x + thick, w - thick
        else:
            y, h = y + thick, h - thick
        total -= sum(v for v, _ in items[:len(row)])
        items = items[len(row):]
    return out


def folder(source):
    parts = source.split('/')
    if source == 'named/(not written)':
        return 'no source'
    if parts[0] == 'engine':
        return 'engine'
    if parts[:2] == ['named', 'shared']:
        return '/'.join(parts[1:3])
    return parts[1] if len(parts) > 2 else parts[0]


def chart(rows, line):
    lines = math.ceil(len(rows) / COLUMNS)
    tall = max(lines * CELL, 240)
    height = TOP + tall + 14
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH}" height="{height}" viewBox="0 0 {WIDTH} {height}">',
           f'<rect width="{WIDTH}" height="{height}" fill="{BACKGROUND}"/>']
    out.append(f'<text x="12" y="26" font-size="13" fill="{TEXT}" {FONT}>Every listed function, in address order</text>')
    out.append(f'<text x="12" y="50" font-size="11" fill="{TEXT}" {FONT}>{html.escape(line)}</text>')
    title = 'Every source folder, sized by its functions'
    out.append(f'<text x="{RIGHT_X}" y="26" font-size="13" fill="{TEXT}" {FONT}>{title}</text>')
    x = RIGHT_X + width_of(title, 13) + 20
    for colour, label in ((DONE, 'matched'), (OPEN, 'open')):
        out.append(f'<rect x="{x:.1f}" y="16" width="11" height="11" fill="{colour}"/>'
                   f'<text x="{x + 15:.1f}" y="26" font-size="11" fill="{TEXT}" {FONT}>{label}</text>')
        x += 31 + width_of(label, 11)
    for n in range(lines):
        states = [DONE if r['percent'] == 100 else OPEN for r in rows[n * COLUMNS:(n + 1) * COLUMNS]]
        c = 0
        while c < len(states):
            e = c
            while e < len(states) and states[e] == states[c]:
                e += 1
            out.append(f'<rect x="{12 + c * CELL}" y="{TOP + n * CELL}" width="{(e - c) * CELL}" height="{CELL - 1}" '
                       f'fill="{states[c]}"/>')
            c = e
    folders = {}
    for r in rows:
        folders.setdefault(folder(r['file']), []).append(r['percent'] == 100)
    items = sorted(((len(s), n) for n, s in folders.items()), reverse=True)
    for name, bx, by, bw, bh in squarify(items, RIGHT_X, TOP, RIGHT_WIDTH, tall):
        states, bottom = folders[name], by + bh
        for colour, h in ((DONE, bh * states.count(True) / len(states)), (OPEN, bh * states.count(False) / len(states))):
            if h:
                bottom -= h
                out.append(f'<rect x="{bx:.1f}" y="{bottom:.1f}" width="{bw:.1f}" height="{h:.1f}" fill="{colour}"/>')
        out.append(f'<rect x="{bx:.1f}" y="{by:.1f}" width="{bw:.1f}" height="{bh:.1f}" fill="none" '
                   f'stroke="{BACKGROUND}" stroke-width="{2 if min(bw, bh) > 8 else 1}"/>')
        for label, size in ((f'{name} {states.count(True)}/{len(states)}', 11), (name, 11), (name, 9)):
            if width_of(label, size, True) + 10 <= bw and bh >= size + 9:
                out.append(f'<text x="{bx + 6:.1f}" y="{by + size + 4:.1f}" font-size="{size}" font-weight="bold" '
                           f'fill="{TEXT}" {FONT}>{html.escape(label)}</text>')
                break
    return '\n'.join(out + ['</svg>']) + '\n'


def fill_banner(svg, values):
    """The banner with its figures. values: key to (text, share). Each character is a <use> of a glyph in the banner."""
    def figure(m):
        text, end, advance, spacing = values[m[1]][0], float(m[2]), float(m[3]), float(m[4])
        x, uses = end - (len(text) * advance - spacing), []
        for c in text:
            if c != ' ':
                uses.append(f'<use href="#figure-glyph-{ord(c):x}" x="{x:.1f}"/>')
            x += advance
        return (f'<g data-figure="{m[1]}" data-end="{m[2]}" data-advance="{m[3]}" data-spacing="{m[4]}"{m[5]}>'
                f'{"".join(uses)}</g>')
    svg = FIGURE.sub(figure, svg)
    return BAR.sub(lambda m: f'<rect data-bar="{m[1]}" data-full="{m[2]}"{m[3]} '
                             f'width="{max(6, float(m[2]) * values[m[1]][1]):.1f}"', svg)


def main():
    rows = functions()
    of = {key: [r for r in rows if r['category'] == key] for key, _label in CATEGORIES}
    done, total, code, whole = count(of['game'])
    group = lambda n: f'{n:,}'.replace(',', ' ')
    values = {'functions': (f'{group(done)} / {group(total)}', done / total), 'code': (f'{share(code, whole)} %', code / whole)}
    a, b, _c, _d = count(rows)
    new = {path('docs', 'status.svg'): chart(rows, f'{a:,} of {b:,} listed functions matched ({share(a, b)}%)')}
    for theme in ('dark', 'light'):
        name = path('docs', 'readme', f'banner-{theme}.svg')
        with open(name, encoding='utf-8', newline='') as f:
            new[name] = fill_banner(f.read(), values)
    sentences = [sentence(label, of[key]) for key, label in CATEGORIES]
    with open(path('README.md'), encoding='utf-8', newline='') as f:
        new[path('README.md')] = re.sub(r'(<!-- status:figures -->)[^\n]*', lambda m: m[1] + ' '.join(sentences), f.read())
    stale = []
    for name, text in new.items():
        old = None
        if os.path.exists(name):
            with open(name, encoding='utf-8', newline='') as f:
                old = f.read()
        if old is None or old.replace('\r\n', '\n') != text.replace('\r\n', '\n'):
            stale.append(os.path.relpath(name, ROOT))
            if '--check' not in sys.argv:
                with open(name, 'w', encoding='utf-8', newline='\n') as f:
                    f.write(text.replace('\r\n', '\n'))
    print('\n'.join(sentences))
    if '--check' in sys.argv and stale:
        sys.exit('out of date, run tools/status_chart.py: ' + ', '.join(stale))


if __name__ == '__main__':
    main()
