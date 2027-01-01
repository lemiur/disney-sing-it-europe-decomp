"""fmod_wrappers.py HEADERS [--out DIR]    write FMOD's pass-through functions from the original's instructions

Two shapes are handled: the public classes' methods (validate the handle, call the same method of the object) and the C interface of the
events (check the pointer, call the method of the object). What each argument of the call is comes from following the registers.
Only files that don't exist yet are written; what a file that exists lacks is printed, and so is every function that has another shape.
HEADERS is the folder of FMOD's own headers (fmod.h, fmod_dsp.h, fmod_codec.h); they are read for the parameters' types only."""
import os, re, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fmod

HEADERS = ''  # the folder of FMOD's headers, from the command line
PUBLIC = {'channel': 'Channel', 'sound': 'Sound', 'dsp': 'DSP', 'dsp_connection': 'DSPConnection', 'geometry': 'Geometry',
          'soundgroup': 'SoundGroup', 'reverb': 'Reverb', 'system': 'System'}
INTS = [4, 5, 6, 7, 8, 9, 10, 11]
original, rows = fmod.original_and_rows()
names = fmod.Names(original)


def demangle(symbols):
    symbols = sorted(set(symbols))
    r = subprocess.run((['wsl.exe', '-e'] if os.name == 'nt' else []) + ['c++filt'], input='\n'.join(symbols), capture_output=True, text=True)
    return dict(zip(symbols, r.stdout.split('\n')))


def split(text):
    parts, depth, current = [], 0, ''
    for c in text:
        depth += {'(': 1, ')': -1}.get(c, 0)
        if c == ',' and depth == 0:
            parts.append(current.strip())
            current = ''
        else:
            current += c
    return parts + [current.strip()] if current.strip() else parts


def method(demangled):
    m = re.match(r'(?:FMOD::)(\w+)::(~?\w+)\((.*)\)(?: const)?$', demangled)
    return (m.group(1), m.group(2), [p for p in split(m.group(3)) if p != 'void']) if m else None


def short(text):
    return text.replace('FMOD::', '')


def declare(kind, name):
    """a parameter of the demangled type"""
    kind = short(kind)
    if '(*)' in kind:
        return kind.replace('(*)', f'(*{name})', 1)
    base = kind.rstrip('*& ')
    return f'{base} {kind[len(base):].strip()}{name}'


def prototypes():
    text = ''.join(open(os.path.join(HEADERS, f), encoding='latin-1').read() for f in ('fmod.h', 'fmod_dsp.h', 'fmod_codec.h'))
    text = re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', '', text, flags=re.S))
    return {m.group(1): [re.findall(r'\w+', p.split('[')[0])[-1] for p in split(m.group(2))]
            for m in re.finditer(r'F_API\s+(FMOD_\w+)\s*\(([^)]*)\)\s*;', text)}


def trace(address, size, params, public):
    """follow the registers up to the call that does the work: (its target or vtable offset, registers) or None"""
    regs, floats, integer, single = {4: ('this',)}, {}, 1, 12
    for i, kind in enumerate(params):
        if kind == 'float':
            floats[single] = ('arg', i)
            single += 1
        elif integer < 8:
            regs[INTS[integer]] = ('arg', i)
            integer += 1
    calls, pending, table = 0, None, None
    for at in range(0, size, 4):
        x = original.word(address + at)
        op, rs, rt, rd, sa, fn = x >> 26, x >> 21 & 31, x >> 16 & 31, x >> 11 & 31, x >> 6 & 31, x & 63
        if op == 0 and fn in (0x21, 0x25, 0x2D) and rt == 0:
            regs[rd] = regs.get(rs, ('const', 0) if rs == 0 else None)
        elif op == 0 and fn == 0x2B and rs == 0:          # sltu rd, $zero, rt: a BOOL made a bool
            regs[rd] = regs.get(rt)
        elif op == 12 and x & 0xFFFF == 0xFF:
            regs[rt] = regs.get(rs)
        elif op == 9 and rs == 0:
            regs[rt] = ('const', fmod.link.signed(x))
        elif op == 13 and rs == 0:
            regs[rt] = ('const', x & 0xFFFF)
        elif op == 17 and rs == 16 and fn == 6:           # mov.s
            floats[sa] = floats.get(rd)
        elif op == 17 and rs == 4:                        # mtc1
            floats[rd] = ('const', 0) if rt == 0 else None
        elif op == 35 and rs == 29:
            regs[rt] = ('object',) if x & 0xFFFF == 0 else None
        elif op == 35 and regs.get(rs) == ('object',) and x & 0xFFFF == 0x10C:
            regs[rt] = None
            regs['ready'] = ('const', 1)
        elif op == 35:
            if regs.get(rs) in (('this',), ('object',)) and x & 0xFFFF == 0:
                regs[rt] = ('vtable',)
            elif regs.get(rs) == ('vtable',):
                regs[rt], table = ('function',), fmod.link.signed(x)
        if op in (40, 43, 57) and rt == 0 and (regs.get(rs) or ('',))[0] == 'arg' and public:
            regs.setdefault('zeroed', []).append((regs[rs][1], x & 0xFFFF))
        if pending is not None:
            calls += 1
            if not public or calls == 2:
                return pending, regs, floats
            for r in list(range(1, 16)) + [24, 25]:
                regs.pop(r, None)
            for r in range(20):
                floats.pop(r, None)
            pending = None
        if op == 3:
            pending = names(x << 2 & 0x0FFFFFFF)
        elif op == 2 and not address <= (x << 2 & 0x0FFFFFFF) < address + size:
            pending = names(x << 2 & 0x0FFFFFFF)
        elif op == 0 and fn == 9:
            pending = table
    return None


def arguments(found, wanted, params, given):
    """the C++ text of the call's arguments, or None"""
    _target, regs, floats = found
    integer, single, out = 1, 12, []
    for kind in wanted:
        if kind == 'float':
            value, single = floats.get(single), single + 1
        else:
            value, integer = regs.get(INTS[integer]) if integer < 8 else None, integer + 1
        if value is None:
            return None
        if value[0] == 'const':
            if kind == 'bool':
                out.append('true' if value[1] else 'false')
            elif '*' in kind:
                out.append('0')
            elif kind.startswith('FMOD_') and kind != 'float':
                out.append(f'({kind}){value[1]}')
            else:
                out.append(str(value[1]))
        elif value[0] == 'arg':
            have, name = params[value[1]], given[value[1]]
            if have != kind and have.startswith('FMOD_BOOL') and kind == 'bool':
                out.append(f'{name} != 0')
            elif have != kind and '*' in kind:
                out.append(f'({short(kind).replace("*", " *", 1)}){name}')
            else:
                out.append(name)
        else:
            return None
    return out


READY = '''    if ({obj}->mOpenState != 0)
    {{
        return FMOD_ERR_NOTREADY;
    }}
'''
VIRTUAL = {'SoundI', 'DSPI'}          # their methods are reached through their virtual tables
CHECKED = '''FMOD_RESULT {cls}::{name}({params})
{{
    {inner} *{obj};
    FMOD_RESULT result = {inner}::validate(this, &{obj});
    if (result != FMOD_OK)
    {{
{zero}        return result;
    }}
{ready}    return {obj}->{callee}({args});
}}
'''


def virtual_table(cls):
    """the demangled methods of the class's virtual table"""
    s = next(s for s in original.symbols if s.name == f'_ZTVN4FMOD{len(cls)}{cls}E')
    table = [names(original.word(s.value + 8 + 4 * i)) for i in range((s.size - 8) // 4)]
    d = demangle(table)
    return [d[t] for t in table]


def public_methods(demangled, public_names):
    """{file: text}, {class of the object: declarations}, {public class: declarations}, functions with another shape"""
    files, inner, outer, other = {}, {}, {}, []
    for stem, cls in PUBLIC.items():
        source, texts = f'../src/fmod_{stem}.cpp', []
        for r in sorted((r for r in rows if r['source'] == source), key=lambda r: int(r['address'], 16)):
            me = method(demangled[r['name']])
            if not me:
                other.append((r['name'], 'not a method'))
                continue
            _c, name, params = me
            key = f'FMOD_{cls}_{name[0].upper()}{name[1:]}'
            given = public_names.get(key, [])[1:]
            if len(given) != len(params):
                given = [f'a{i + 1}' for i in range(len(params))]
            outer.setdefault(cls, []).append(f'FMOD_RESULT {name}({short(", ".join(params))});')
            found = trace(int(r['address'], 16), int(r['size']), params, True)
            target = found and isinstance(found[0], str) and found[0]
            full = to = None
            if target and target.startswith('_ZN4FMOD'):
                full = demangled.get(target) or demangle([target])[target]
            elif found and isinstance(found[0], int) and cls + 'I' in VIRTUAL:
                full = virtual_table(cls + 'I')[found[0] // 4]
            to = full and method(full)
            args = arguments(found, to[2], params, given) if to else None
            if args is None:
                other.append((r['name'], 'another shape'))
                continue
            inner.setdefault(to[0], {})[full] = f'FMOD_RESULT {to[1]}({short(", ".join(to[2]))});'
            ready = READY.format(obj=to[0].lower()) if 'ready' in found[1] else ''
            cleared = sorted(set(found[1].get('zeroed', [])))
            if any(offset for _i, offset in cleared):
                other.append((r['name'], 'clears more than one value'))
                continue
            zero = ''.join(f'        if ({given[i]})\n        {{\n            *{given[i]} = 0;\n        }}\n' for i, _o in cleared)
            texts.append(CHECKED.format(zero=zero, ready=ready, cls=cls, name=name, params=', '.join(declare(k, n) for k, n in zip(params, given)), inner=to[0],
                                        obj=to[0].lower(), callee=to[1], args=', '.join(args)))
        head = {'System': 'fmod_systemi.h'}.get(cls, f'fmod_{cls.lower()}i.h')
        files[f'named/fmod/src/fmod_{stem}.cpp'] = (f'// The public {cls}: each method finds the object behind the handle and asks it.\n'
                                                    f'#include "{head}"\n\nusing namespace FMOD;\n\n' + '\n'.join(texts))
    return files, inner, outer, other


def parameter_name(method_name, kind, i, count):
    """our name: from the method's"""
    rest = re.sub(r'^(get|set)(Num)?', '', method_name)
    rest = rest[:1].lower() + rest[1:]
    if method_name.startswith('getNum') and kind == 'int*':
        return 'num' + rest[:1].lower() + rest[1:]
    if kind == 'int' and i == 0 and 'ByIndex' in method_name:
        return 'index'
    if kind == 'char const*':
        return 'name'
    if kind == 'void**' and 'UserData' in method_name:
        return 'userdata'
    if kind == 'void*' and 'UserData' in method_name:
        return 'userdata'
    if count == 1 and re.match(r'(get|set)[A-Z]', method_name) and 'ByIndex' not in method_name:
        return rest
    if '(*)' in kind:
        return 'callback'
    base = short(kind).rstrip('*& ').replace(' const', '')
    if base.startswith('FMOD_'):
        stem = base[5:].split('_')[-1].lower()
    else:
        stem = {'int': 'value', 'float': 'value', 'bool': 'flag', 'char': 'text', 'unsigned int': 'flags', 'void': 'data'}.get(base, base.lower())
    return f'{stem}{i + 1}' if count > 1 else stem


def event_functions(demangled):
    symbols = {s.name: s for s in original.symbols if s.name.startswith('_ZTVN4FMOD')}
    slots, texts, direct, other, types, values = {}, [], {}, [], set(), set()
    for cls in ('EventSystem', 'EventProject', 'EventGroup', 'EventCategory', 'Event', 'EventParameter', 'EventReverb', 'MusicSystem', 'MusicPrompt'):
        base = symbols.get(f'_ZTVN4FMOD{len(cls)}{cls}E')
        impl = symbols.get(f'_ZTVN4FMOD{len(cls) + 1}{cls}IE')
        if base and impl:
            table = [names(original.word(impl.value + 8 + 4 * i)) for i in range((base.size - 8) // 4)]
            d = demangle(table)
            slots[cls] = [method(d[t]) for t in table]
    source = '../src/fmod_event.cpp'
    for r in sorted((r for r in rows if r['source'] == source), key=lambda r: int(r['address'], 16)):
        m = re.match(r'FMOD_([A-Za-z]+)_(\w+)$', r['name'])
        address, size = int(r['address'], 16), int(r['size'])
        # the call first, to know its parameters, then the registers with them
        target = None
        vtable = None
        for at in range(0, size, 4):
            x = original.word(address + at)
            if x >> 26 in (2, 3) and not address <= (x << 2 & 0x0FFFFFFF) < address + size:
                target = names(x << 2 & 0x0FFFFFFF)
            elif x >> 26 == 35 and x >> 21 & 31 == 3 and x >> 16 & 31 == 2:
                vtable = fmod.link.signed(x)
        if not m:
            other.append((r['name'], 'name'))
            continue
        cls = m.group(1)
        free = False
        if target:
            if target.startswith('_ZN4FMOD'):
                d = demangle([target])[target]
                to = method(d)
                if not to:
                    f = re.match(r'FMOD::(\w+)\((.*)\)$', d)
                    to, free = (None, f.group(1), split(f.group(2))), True
            else:
                to = None
        else:
            to = slots.get(cls, [])[vtable // 4] if vtable is not None and cls in slots and vtable // 4 < len(slots[cls]) else None
        if not to:
            other.append((r['name'], 'no callee'))
            continue
        _c, name, wanted = to
        if free:      # a function that takes what the C function takes
            params = list(wanted[:1])
        else:
            params = [f'{cls}*'] + list(wanted)
        params = [p.replace('FMOD::', '') for p in params]
        wanted_short = [short(w) for w in wanted]
        # bool parameters of the method are FMOD_BOOL in C
        c_params = [('FMOD_BOOL*' if p == 'bool*' else 'FMOD_BOOL' if p == 'bool' else p) for p in params]
        given = [cls.lower()] + [parameter_name(name, k, i, len(params) - 1) for i, k in enumerate(params[1:])]
        values |= {w for w in wanted_short if re.fullmatch(r'FMOD_\w+', w)}
        types |= set(re.findall(r'FMOD_\w+', ' '.join(c_params + wanted_short)))
        head = f'extern "C" FMOD_RESULT {r["name"]}({", ".join(declare(k, n) for k, n in zip(c_params, given))})\n{{\n'
        # the object is the C function's first argument and the call's `this`
        if free:
            found = trace(address, size, c_params, False)
            args = None
            if found:
                _t, regs, floats = found
                regs = dict(regs)
                regs[5], regs[6] = regs.get(4) if regs.get(4) != ('this',) else None, regs.get(5)
                args = []
                for i, w in enumerate(wanted_short):
                    v = found[1].get(INTS[i])
                    if v == ('this',):
                        args.append(given[0])
                    elif v and v[0] == 'const':
                        args.append('0' if '*' in w else str(v[1]))
                    else:
                        args = None
                        break
            if args is None:
                other.append((r['name'], 'another shape'))
                continue
            direct.setdefault(None, set()).add(f'FMOD_RESULT {name}({", ".join(wanted_short)});')
            texts.append(head + f'    return {name}({", ".join(args)});\n}}\n')
            continue
        found = trace(address, size, c_params[1:], False)
        post = [(given[i + 1], given[i + 1] + 'Value') for i, w in enumerate(wanted_short) if w == 'bool*']
        call_args = None
        if found:
            stand_in, shown = list(c_params[1:]), list(given[1:])
            for i, w in enumerate(wanted_short):
                if w == 'bool*':
                    shown[i] = 'is' + given[i + 1][0].upper() + given[i + 1][1:]
            post = [(given[i + 1], shown[i]) for i, w in enumerate(wanted_short) if w == 'bool*']
            regs = dict(found[1])
            for i, w in enumerate(wanted_short):      # a local's address is passed for a BOOL result
                if w == 'bool*' and i + 1 < 8:
                    regs[INTS[i + 1]] = ('local', shown[i])
            locals_ = {k: v for k, v in regs.items() if v and v[0] == 'local'}
            for k in locals_:
                regs[k] = ('arg', -1 - k)
                stand_in_name = locals_[k][1]
                stand_in.append(None)
            full_params, full_given = list(c_params[1:]), list(shown)
            call_args = []
            integer, single = 1, 12
            for i, w in enumerate(wanted_short):
                if w == 'bool*':
                    call_args.append('&' + shown[i])
                    integer += 1
                    continue
                probe = dict(regs)
                one = arguments((found[0], {INTS[1]: probe.get(INTS[integer]) if integer < 8 else None}, {12: found[2].get(single)}),
                                [w], full_params, full_given)
                if w == 'float':
                    single += 1
                else:
                    integer += 1
                if one is None:
                    call_args = None
                    break
                call_args.append(one[0])
        if call_args is None:
            other.append((r['name'], 'another shape'))
            continue
        if target:
            direct.setdefault(cls, set()).add(f'FMOD_RESULT {name}({", ".join(wanted_short)});')
        call = f'(({cls} *){given[0]})->{name}({", ".join(call_args)})' if False else f'{given[0]}->{name}({", ".join(call_args)})'
        body = f'    if (!{given[0]})\n    {{\n        return FMOD_ERR_INVALID_PARAM;\n    }}\n'
        if post:
            body = ''.join(f'    bool {v};\n' for _a, v in post) + body + f'    FMOD_RESULT result = {call};\n'
            assign = ''.join(f'    if ({a})\n    {{\n        *{a} = {v} != 0;\n    }}\n' for a, v in post)
            checked = any(t.startswith(('bnez $v0', 'bnel $v0')) for _o, t in fmod.listing(original, names, address, size))
            if checked:
                body += '    if (result == FMOD_OK)\n    {\n' + ''.join('    ' + x + '\n' for x in assign.split('\n') if x) + '    }\n'
            else:
                body += assign
            body += '    return result;\n'
        else:
            body += f'    return {call};\n'
        texts.append(head + body + '}\n')
    return texts, slots, direct, types, values, other


def main():
    global HEADERS
    args = sys.argv[1:]
    if not args or args[0].startswith('--'):
        sys.exit('fmod_wrappers.py HEADERS [--out DIR]')
    HEADERS = args[0]
    out = args[2] if args[1:2] == ['--out'] else fmod.ROOT
    demangled = demangle([r['name'] for r in rows])
    files, inner, outer, other = public_methods(demangled, prototypes())
    for cls, declarations in inner.items():
        guard = f'FMOD_{cls.upper()}_H'
        public = cls[:-1]
        lines = [f'// The object behind a {public} handle.', f'#ifndef {guard}', f'#define {guard}', '', '#include "fmod.hpp"', '#include "fmod_plugin.h"', '', 'namespace FMOD', '{']
        used = sorted({x for d in declarations.values() for x in re.findall(r'\b(\w+I)\b', d)} - {cls})
        table = virtual_table(cls) if cls in VIRTUAL else []
        virtual = [method(d) for d in table]
        used = sorted((set(used) | {x for m in virtual if m for x in re.findall(r'\b(\w+I)\b', short(', '.join(m[2])))}) - {cls})
        lines += [f'class {x};' for x in used]
        lines += [f'struct {x};' for x in sorted(set(re.findall(r'FMOD::(FMOD_\w+)', ' '.join(table))))]
        base = {'SoundI': ' : public LinkedListNode', 'DSPI': ' : public Plugin'}.get(cls, '')
        lines += [f'class {cls}{base}', '{', 'public:', f'    static FMOD_RESULT validate({public} *{public.lower()}, {cls} **{cls.lower()});']
        for d, m in zip(table, virtual):
            if m and m[0] == cls:
                result = 'bool' if m[1] == 'isStream' else 'FMOD_RESULT'
                lines.append(f'    virtual {result} {m[1]}({short(", ".join(m[2]))});')
        lines += ['    ' + d for full, d in sorted(declarations.items(), key=lambda x: x[1]) if full not in table]
        if cls == 'SoundI':
            lines += ['', '    char mUnknown0C[0x10C - 0x0C];', '    int mOpenState; // our name; +0x10c']
        files[f'named/fmod/src/fmod_{cls.lower()}.h'] = '\n'.join(lines + ['};', '}', '', '#endif', ''])
    texts, slots, direct, types, values, event_other = event_functions(demangled)
    events = ['// FMOD Ex\'s event classes, in the order of their virtual tables.', '#ifndef FMOD_EVENT_HPP', '#define FMOD_EVENT_HPP', '',
              '#include "fmod.hpp"', '']
    known = open(os.path.join(fmod.ROOT, 'named/fmod/api/fmod.h'), encoding='utf-8').read()
    for t in sorted(types - set(re.findall(r'FMOD_\w+', known))):
        events.append(f'enum {t}\n{{\n    {t}_FIRST // our name\n}};' if t in values else f'struct {t};')
    events += ['', 'namespace FMOD', '{']
    classes = sorted(set(slots) | {c for c in direct if c})
    events += [f'class {c};' for c in classes]
    mentioned = set(re.findall(r'\b([A-Z]\w+)\b', short(' '.join(' '.join(m[2]) for s in slots.values() for m in s))))
    events += [f'class {c};' for c in sorted(mentioned - set(classes) - {c for c in mentioned if c.startswith('FMOD_')})]
    for c in classes:
        events += ['', f'class {c}', '{', 'public:']
        destroyed = False
        for m in slots.get(c, []):
            if not m[1].startswith('~'):
                events.append(f'    virtual FMOD_RESULT {m[1]}({short(", ".join(m[2]))});')
            elif not destroyed:          # two slots: the complete and the deleting destructor
                events.append(f'    virtual ~{c}();')
                destroyed = True
        events += ['    ' + d for d in sorted(direct.get(c, ()))]
        events.append('};')
    events += [''] + sorted(direct.get(None, ())) + ['}', '', '#endif', '']
    files['named/fmod/api/fmod_event.hpp'] = '\n'.join(events)
    files['named/fmod/src/fmod_event.cpp'] = ('// The C interface of the events: each function checks the pointer and calls the method of the object.\n'
                                              '// Parameter names are ours.\n#include "fmod_event.hpp"\n\nusing namespace FMOD;\n\n' + '\n'.join(texts))
    for name, text in files.items():
        path = os.path.join(out, name)
        if os.path.exists(path):
            print('exists, not written:', name)
            have = open(path, encoding='utf-8').read()
            if name.endswith('.h'):
                print(*[x for x in text.split('\n') if x.strip() and x not in have], sep='\n')
            continue
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
        print('wrote', name)
    have = open(os.path.join(fmod.ROOT, 'named/fmod/api/fmod.hpp'), encoding='utf-8').read()
    for cls, declarations in outer.items():
        m = re.search(r'class %s\n\{\npublic:\n(.*?)\n\};' % cls, have, re.S)
        lack = [d for d in declarations if not m or f' {d.split()[1].split("(")[0]}(' not in m.group(1)]
        if lack:
            print(f'fmod.hpp lacks in class {cls}:', *lack, sep='\n    ')
    for name, why in other + event_other:
        print('by hand:', why, name)


main()
