"""fmod_layout.py: asks the compiler where FMOD's members stand and compares with the offsets written beside them

Every member of a class in named/fmod that has "+0xNN" at the end of its comment is checked, and the sizes in SIZES."""
import glob, os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fmod

SIZES = {'SystemI': 0x9D30, 'ChannelI': 0x1B8, 'SoundI': 0x130, 'Codec': 0xE8, 'ChannelReal': 0x94, 'ChannelGroupI': 0x5C, 'SoundGroupI': 0x38, 'Listener': 0x70, 'DSPI': 0x10C, 'EventSystemI': 0xE0, 'EventGroupI': 0x5C, 'EventI': 0x1A8}
UNIT = fmod.SOURCE + '/src/fmod_layout_check.cpp'


def main():
    headers, checks = [], []
    for path in sorted(glob.glob(os.path.join(fmod.ROOT, fmod.SOURCE, 'src', '*.h'))):
        cls, text = None, open(path, encoding='utf-8').read()
        before = len(checks)
        for line in text.split('\n'):
            m = re.match(r'(?:class|struct) (\w+)(?![^/]*;)', line)
            if m:
                cls = m.group(1)
            m = re.match(r'    [A-Za-z_].*?\b(\w+)(?:\[[^\]]*\])*;\s*//.*\+(0x[0-9a-fA-F]+)\s*$', line)
            if m and cls:
                checks.append((cls, m.group(1), int(m.group(2), 16)))
        if len(checks) > before:
            headers.append(os.path.basename(path))
    checks += [(c, None, n) for c, n in SIZES.items()]
    terms = [f'(unsigned int)&(((FMOD::{c} *)64)->{m}) - 64' if m else f'sizeof(FMOD::{c})' for c, m, _n in checks]
    path = os.path.join(fmod.ROOT, UNIT)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(''.join(f'#include "{h}"\n' for h in headers) + ''.join(f'unsigned int gLayout{i}[2] = {{0x4c61794f, {t}}};\n' for i, t in enumerate(terms)))
    try:
        objects, messages = fmod.compile_all([UNIT])
        if UNIT not in objects:
            sys.exit('\n'.join(messages)[-2000:])
        with open(os.path.join(fmod.ROOT, 'build', UNIT + '.o'), 'rb') as f:
            data = f.read()
    finally:
        os.remove(path)
    found = [struct.unpack_from('<I', data, m.end())[0] for m in re.finditer(struct.pack('<I', 0x4C61794F), data)]
    if len(found) != len(checks):
        sys.exit(f'{len(found)} values for {len(checks)} checks')
    wrong = [f'{c}::{m or "sizeof"} is {got:#x}, written {n:#x}' for (c, m, n), got in zip(checks, found) if got != n]
    print(*wrong, sep='\n', end='\n' * bool(wrong))
    print(f'{len(checks) - len(wrong)} of {len(checks)} offsets and sizes agree')
    return bool(wrong)


if __name__ == '__main__':
    sys.exit(main())
