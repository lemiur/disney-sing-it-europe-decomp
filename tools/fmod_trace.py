"""fmod_trace.py CLASS                what every function does with each offset of the class: the values stored there, and the calls made with it
fmod_trace.py CLASS::FUNCTION...  what the function stores and calls, in order (FUNCTION may be a regular expression)
fmod_trace.py --table CLASS...    the class's virtual functions, with their offsets from the pointer in the object, and its base classes

P1 is the first parameter after `this`, *P1 what it points at, `?` a value that was lost. It reads the instructions from top to bottom and
knows nothing of branches: take it for a map, and look at the listing (fmod.py --dis) before you believe a single line."""
import bisect, collections, glob, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fmod
import fmod_members as fm

o, rows = fmod.original_and_rows()
N = fmod.Names(o)
IA = ['a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3']
MEM = {}
for path in glob.glob(os.path.join(fmod.ROOT, fmod.SOURCE, 'src', '*.h')):
    cls = None
    for line in open(path, encoding='utf-8'):
        m = re.match(r'(?:class|struct) (\w+)(?![^/]*;)', line)
        cls = m.group(1) if m else cls
        m = re.match(r'    [A-Za-z_].*?\b(\w+)(?:\[.*?\])*;\s*//.*\+(0x[0-9a-fA-F]+)', line)
        if m and cls:
            MEM.setdefault(cls, {})[int(m.group(2), 16)] = m.group(1)


def nm(c, off):
    """the member at the offset, or the offset with the member before it"""
    d = MEM.get(c, {})
    if off in d:
        return d[off]
    before = [k for k in d if k < off]
    return f'{off:#x}' + (f'({d[max(before)]}+{off - max(before):#x})' if before else '')


def run(r,c,args):
    # values: ('c',n) | ('this',off) address | ('x',text)
    regs={'$a0':('this',0),'$zero':('c',0),'$0':('c',0)}; fi=12; i=1
    for k,a in enumerate(args):
        if a=='float': regs[f'$f{fi}']=('p',f'P{k+1}',0); fi+=1
        else:
            if i<8: regs['$'+IA[i]]=('p',f'P{k+1}',0)
            i+=1
    def T(v):
        if not v: return '?'
        if v[0]=='c': return hex(v[1])
        if v[0]=='this': return '&'+nm(c,v[1]) if v[1] else 'this'
        if v[0]=='p': return v[1]+(f'+{v[2]:#x}' if v[2] else '')
        return v[1]
    out=[]; st={}
    for at,t in fmod.listing(o,N,int(r['address'],16),int(r['size'])):
        m=re.match(r'(\S+)\s*(.*)',t); op,a=m.groups(); a=a.split(' ; ')[0].strip(); ar=[x.strip() for x in a.split(',')]
        m=re.match(r'(-?\w*)\((\$\w+)\)$',ar[-1]) if len(ar)==2 else None
        if m:
            off=int(m.group(1) or '0',0); b=regs.get(m.group(2)); w='' if op in('sw','swc1','lw','lwc1') else '/'+op
            if op[0]=='s':
                if m.group(2)=='$sp': st[off]=regs.get(ar[0]); continue
                v=T(regs.get(ar[0]))
                if b and b[0]=='this': out.append(f'{nm(c,b[1]+off)}{w}={v}')
                elif b and b[0]=='p': out.append(f'*{b[1]}{"+%#x"%(b[2]+off) if b[2]+off else ""}{w}={v}')
                elif b and b[0]=='x' and len(b[1])<50: out.append(f'({b[1]})->{off:#x}{w}={v}')
            else:
                if m.group(2)=='$sp': regs[ar[0]]=st.get(off)
                elif b and b[0]=='this': regs[ar[0]]=('x',nm(c,b[1]+off)+w)
                elif b and b[0]=='p': regs[ar[0]]=('x',f'{b[1]}->{b[2]+off:#x}{w}')
                elif b and b[0]=='x' and len(b[1])<50: regs[ar[0]]=('x',f'{b[1]}->{off:#x}{w}')
                else: regs[ar[0]]=None
            continue
        g=lambda x: ('c',int(x,0)) if re.match(r'-?(0x)?[0-9a-f]+$',x) else regs.get(x)
        if op in('jal','jalr','j'):
            if op=='jalr': out.append('CALL '+T(regs.get(ar[-1])))
            elif '_Z' in a or 'FMOD_' in a: out.append('call '+re.sub(r'^_ZNK?4FMOD','',a)[:34]+'('+','.join(T(regs.get('$'+x)) for x in IA[:4])+')')
            if op!='j':
                for x in 'v0 v1 t0 t1 t2 t3 a0 a1 a2 a3 t4 t5 t6 t7 t8 t9'.split(): regs.pop('$'+x,None)
            continue
        if not ar or not ar[0].startswith('$') or op[0]=='b' or op.startswith('c.'): continue
        v=[g(x) for x in ar[1:]]
        if op=='lui': regs[ar[0]]=('c',v[0][1]<<16) if v[0] else None
        elif op in('addiu','daddiu','addu','daddu','ori','or','li','move','mov.s','subu') and v:
            if op=='ori' and v[0] and v[0][0]=='c' and len(v)>1: regs[ar[0]]=('c',v[0][1]|v[1][1]); continue
            if len(v)==1: regs[ar[0]]=v[0]; continue
            x,y=v
            if y and x and x[0]=='c' and y[0]!='c': x,y=y,x
            if x and y and y[0]=='c' and op!='subu':
                n=y[1]
                regs[ar[0]]= ('c',x[1]+n) if x[0]=='c' else ((x[0],x[1]+n) if x[0]=='this' else ((x[0],x[1],x[2]+n) if x[0]=='p' else (x if not n else ('x',f'({x[1]}+{n:#x})'))))
            elif x and y: regs[ar[0]]=('x',f'({T(x)}{"-" if op=="subu" else "+"}{T(y)})') if len(T(x))+len(T(y))<60 else None
            else: regs[ar[0]]=None
        else:
            s=[T(x) for x in v if x and x!=('c',0)]
            regs[ar[0]]=('x',op+'('+','.join(s)+')') if s and len(' '.join(s))<60 else None
    return out


def functions(c):
    found = [r for r in rows if re.match(rf'_ZNK?4FMOD{len(c)}{c}([CD]\d|\d+\w)', r['name'])]
    names = fm.demangle([r['name'] for r in found]) if found else {}
    for r in found:
        m = re.match(r'FMOD::(\w+)::([~\w]+)\((.*)\)', names[r['name']])
        if m:
            yield r, m.group(2), m.group(3)


def table(c):
    symbols = {s.name: s for s in o.symbols if s.name}
    s = symbols.get(f'_ZTVN4FMOD{len(c)}{c}E')
    if not s:
        sys.exit(f'{c} has no table of virtual functions')
    words = [N(o.word(s.value + i)) for i in range(8, s.size, 4)]
    names = fm.demangle(words)
    info = symbols.get(f'_ZTIN4FMOD{len(c)}{c}E')
    bases = [N(o.word(info.value + i)) for i in range(8, max(info.size, 12), 4) if o.word(info.value + i) > 0x100000] if info else []
    print('==', c, 'bases:', ' '.join(b for b in bases if b.startswith('_ZTI')) or 'none')
    for i, w in enumerate(words):
        print(f'{4 * i:4x} {names.get(w, w)}')


def main():
    args = sys.argv[1:]
    if args[:1] == ['--table']:
        for c in args[1:]:
            table(c)
        return
    for a in args:
        c, _, wanted = a.partition('::')
        if wanted:
            for r, f, p in functions(c):
                if re.fullmatch(wanted, f):
                    print(f"== {c}::{f}({p})  {r['size']} bytes")
                    print('; '.join(dict.fromkeys(run(r, c, fm.split(p)))))
            continue
        facts = collections.defaultdict(dict)
        for r, f, p in functions(c):
            for e in run(r, c, fm.split(p)):
                for x in set(re.findall(r'(?<![\w>-])(0x[0-9a-f]+(?=\([a-zA-Z]\w*\+0x)|m[A-Z]\w*)', e)):
                    off = int(x, 16) if x.startswith('0x') else next((k for k, v in MEM.get(c, {}).items() if v == x), None)
                    if off is not None:
                        facts[off].setdefault(f, re.sub(r'\((m\w+)\+0x[0-9a-f]+\)', '', e)[:90])
        for off in sorted(facts):
            print(f'{off:#x} {nm(c, off)}: ' + ' | '.join(f'{f}: {e}' for f, e in list(facts[off].items())[:5]))


if __name__ == '__main__':
    main()
