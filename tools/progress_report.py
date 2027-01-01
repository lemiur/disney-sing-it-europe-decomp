"""progress_report.py [--version | FILE] writes an objdiff v2 report without the game.

The functions, their categories and their states are those of status_chart.py, which says where they come from.
Only link.py --write can establish which whole files of src/ come out as in the original (config/linked.csv).
"""
import json, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import status_chart as chart


def version():
    with open(chart.path('config', 'game.json'), encoding='utf-8') as f:
        return json.load(f)['exe']


def measures(functions, units, linked, percent=lambda part, whole: round(100 * part / whole, 4) if whole else 0):
    size, done = sum(f['bytes'] for f in functions), [f for f in functions if f['percent'] == 100]
    code = sum(f['bytes'] for f in done)
    return {'fuzzy_match_percent': percent(sum(f['bytes'] * f['percent'] / 100 for f in functions), size),
            'total_code': str(size), 'matched_code': str(code), 'matched_code_percent': percent(code, size),
            'total_functions': len(functions), 'matched_functions': len(done),
            'matched_functions_percent': percent(len(done), len(functions)),
            'complete_code': str(sum(f['bytes'] for f in linked)), 'complete_code_percent': percent(sum(f['bytes'] for f in linked), size),
            'total_units': units, 'complete_units': len({f['file'] for f in linked})}


def report():
    whole = {r['file'] for r in chart.table('linked.csv') if r['linked'] == 'yes'}
    files = {}
    for f in chart.functions():
        files.setdefault((f['category'], f['file']), []).append(f)

    units, linked = [], []
    kinds = {key: [] for key, _label in chart.CATEGORIES}
    counts = dict.fromkeys(kinds, 0)
    for (kind, source), functions in sorted(files.items()):
        complete = kind == 'game' and source[4:] in whole and all(f['percent'] == 100 for f in functions)
        if complete:
            linked.extend(functions)
        kinds[kind].extend(functions)
        counts[kind] += 1
        listed = [{'name': f['name'], 'size': str(f['bytes']), 'fuzzy_match_percent': round(f['percent'], 4),
                   'metadata': {'virtual_address': str(f['address'])}} for f in functions]
        units.append({'name': kind + '/' + source, 'measures': measures(functions, 1, functions if complete else []),
                      'functions': listed,
                      'metadata': {'complete': complete, 'source_path': source, 'progress_categories': [kind]}})
    categories = [{'id': k, 'name': label, 'measures': measures(kinds[k], counts[k], linked if k == 'game' else [])}
                  for k, label in chart.CATEGORIES]
    return {'version': 2, 'measures': measures([f for k in kinds.values() for f in k], len(units), linked),
            'units': units, 'categories': categories}


if __name__ == '__main__':
    if sys.argv[1:] == ['--version']:
        print(version())
    elif len(sys.argv) == 2:
        os.makedirs(os.path.dirname(os.path.abspath(sys.argv[1])), exist_ok=True)
        done = report()
        with open(sys.argv[1], 'w', encoding='utf-8', newline='\n') as f:
            json.dump(done, f, separators=(',', ':'))
        m = done['measures']
        print(f"{version()}: {m['matched_functions']} of {m['total_functions']} listed functions, "
              f"{m['matched_code']} of {m['total_code']} bytes; linked: {m['complete_units']} files, {m['complete_code']} bytes")
    else:
        sys.exit(__doc__)
