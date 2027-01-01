"""draft.py FILE|NAME...: a first version of functions of the game, written out of their instructions and debug records.

The game was compiled without optimisation, so each statement's instructions stand together, in the order of the source. The draft follows them with a value for
each register, puts names and types to the addresses, and finds the branches' shapes again. `??` marks what it couldn't tell.
The file that tools/drafts.py kept is printed when there is one; DRAFT="" in the environment makes it anew.
draft(name, options) gives the text of one function, whole_file(file) that of a file."""
import bisect
import json
import collections
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import code as program
import compare
import names
import world
from ctypes_ import BOOL, CHAR, DOUBLE, FLOAT, INT, UINT, VOID, Env, spell

signed = program.signed
A0, V0, FP, SP, GP = 4, 2, 30, 29, 28
F0, F12 = 100, 112
P_COMMA, P_ASSIGN, P_COND, P_OR, P_AND, P_BOR, P_XOR, P_BAND, P_EQ, P_REL, P_SHIFT, P_ADD, P_MUL, P_UNARY, P_POST = range(15)


class Give(Exception):
    pass


class V:
    """A value. kind: num (n), text, addr (lv, off, idx), lv (an object), scaled (inner, factor), hi (n), cmp (op, a, b), new"""

    def __init__(self, kind, t=INT, text="", p=P_POST, seq=0, **more):
        self.kind, self.t, self.text, self.p, self.seq = kind, t, text, p, seq
        self.deref = None                                    # an object that a pointer points to: the pointer
        self.call = None                                     # the statement that goes when the value is used
        self.__dict__.update(more)


class Call:
    def __init__(self, v):
        self.v, self.used = v, False


def num(n, t=INT, seq=0):
    return V("num", t, seq=seq, n=n)


def par(v, p):
    return f"({v[0]})" if v[1] < p else v[0]


def number_text(x):
    s = repr(struct.unpack("<f", struct.pack("<I", x))[0])
    f = struct.unpack("<f", struct.pack("<I", x))[0]
    for digits in range(1, 10):                              # the shortest text that gives the same float
        s = f"{f:.{digits}g}"
        if struct.pack("<f", float(s)) == struct.pack("<I", x):
            break
    if "e" in s:
        e = f"{f:.10f}".rstrip("0")
        s = e if struct.pack("<f", float(e)) == struct.pack("<I", x) and len(e) < 14 else s
    return (s if "." in s or "e" in s or "n" in s else s + ".0") + ("" if s.endswith(".") is False else "0") + "f"


class Draft:
    def __init__(self, orig, w, env, f, options=()):
        self.orig, self.w, self.env, self.f, self.options = orig, w, env, f, set(options)
        self.symbol = next((s for s in f.symbols if s[2] == f.name), f.symbols[0])
        d1 = [s for s in f.symbols if "D2E" in s[2]] or [s for s in f.symbols if "D1E" in s[2]]
        if d1:
            self.symbol = d1[0]
        self.address, self.size = self.symbol[0], self.symbol[1]
        self.words = orig.words(self.address, self.size)
        self.refs = program.references(orig, self.address, self.words)
        text = w.text.get(f.name, f.name)
        self.scope, self.last, self.params, self.const = names.parts(text)
        self.ctor = bool(re.search(r"C[12]E", f.name)) and self.last == names.split_top(self.scope, "::")[-1]
        self.dtor = self.last.startswith("~")
        self.this = ("class", names.short(self.scope)) if f.record.params and f.record.params[0].name == "this" else None
        self.ret = env.node(f.unit, f.record.ret)
        self.vars, self.used_names = [], set()
        self.frame = 0
        self.inits, self.unknown = [], 0
        self.layout()

    # ---------------------------------------------------------------- the frame and the lines

    def layout(self):
        i, w = 0, self.words
        self.saved = set()
        while i < len(w) and w[i] != 0x03A0F02D:
            if w[i] >> 16 == 0x27BD:
                self.frame -= signed(w[i] & 0xFFFF)
            i += 1
        self.body = i + 1
        f = self.f.record
        for v in f.params:
            if v.where == "stack":
                t = self.env.node(self.f.unit, v.type)
                t = ("ref", t) if t[0] == "class" and self.env.nontrivial(t) else t      # passed by its address
                self.vars.append([v.place + self.frame, v.name, t, 0, self.size, True, self.w.spell(self.f.unit, v.type, v.name), v])

        def block(b, depth):
            for v in b.vars:
                if v.where in ("stack", "register"):
                    place = v.place + self.frame if v.where == "stack" else ("r", v.place if v.place < 32 else v.place + 68)
                    self.vars.append([place, v.name, self.env.node(self.f.unit, v.type), b.start, b.end, False, self.w.spell(self.f.unit, v.type, v.name), v])
            for c in b.blocks:
                block(c, depth + 1)
        block(f.block, 0)
        self.statics = {v.place: v for v in self.all_vars(f.block) if v.where == "function"}
        self.line = [0] * (len(w) + 1)
        at = dict()
        for o, line, _file in f.lines:
            at[o // 4] = line
        now = 0
        for k in range(len(w)):
            now = at.get(k, now)
            self.line[k] = now
        # what can't be reached is the clean-up for exceptions
        reach, stack = set(), [0]
        self.tables = {}
        while stack:
            k = stack.pop()
            while 0 <= k < len(w) and k not in reach:
                reach.add(k)
                x = w[k]
                op = x >> 26
                t = self.target(k)
                if t is not None:
                    reach.add(k + 1)
                    stack.append(t)
                    if op == 4 and x >> 16 & 0x3FF == 0:
                        break
                    k += 2
                    continue
                if op == 0 and x & 63 == 8:
                    reach.add(k + 1)
                    if x >> 21 & 31 != 31:
                        self.tables[k] = self.table(k)
                        stack += self.tables[k]
                    break
                k += 1
        self.code = sorted(reach)
        self.index = {k: j for j, k in enumerate(self.code)}
        self.end = next((k for k in range(len(w) - 1, -1, -1) if w[k] == 0x03C0E82D), len(w))      # move sp, fp
        self.result_slot = None                              # with several returns the result goes through a slot
        x = w[self.end - 1]
        if x >> 26 in program.LOADS and x >> 21 & 31 == FP and x >> 16 & 31 == (0 if x >> 26 in (49, 53) else V0) and self.variable(signed(x & 0xFFFF), self.end - 1) is None \
                and any(self.target(k) == self.end - 1 for k in self.code):
            self.result_slot = signed(x & 0xFFFF)
            self.end -= 1

    def all_vars(self, b):
        out = list(b.vars)
        for c in b.blocks:
            out += self.all_vars(c)
        return out

    def target(self, k):
        x = self.words[k]
        op = x >> 26
        if op in (1, 4, 5, 6, 7, 20, 21, 22, 23) or op == 17 and x >> 21 & 31 == 8:
            return k + 1 + signed(x & 0xFFFF)
        return None

    def table(self, k):
        """the targets of a jump through a table"""
        for j in range(k - 1, max(0, k - 12), -1):
            if j in self.refs and self.words[j] >> 26 == 9:
                a, out = self.refs[j][0], []
                limit = next((self.words[i] & 0xFFFF for i in range(j - 1, max(0, j - 14), -1) if self.words[i] >> 26 == 11), 512)
                while len(out) < limit:
                    t, = struct.unpack("<I", self.orig.read(a + 4 * len(out), 4))
                    if not self.address <= t < self.address + self.size:
                        break
                    out.append((t - self.address) // 4)
                return out
        return []

    # ---------------------------------------------------------------- places and their names

    def variable(self, place, k):
        """the variable in a stack slot or a register, at instruction k"""
        best = None
        for v in self.vars:
            if v[3] <= 4 * k <= v[4] and (v[0] == place or isinstance(place, int) and isinstance(v[0], int) and v[0] <= place < v[0] + max(1, self.env.size(v[2]))):
                if best is None or v[3] >= best[3]:
                    best = v
        return best

    def var_value(self, v, k):
        t = v[2]
        if t[0] == "ref":                                    # a reference is a pointer that nobody sees
            lv = V("lv", t[1], v[1], seq=k)
            return V("addr", ("ptr", t[1]), seq=k, lv=lv, off=0, idx=[])
        return V("text", t, v[1], seq=k)

    def object(self, p):
        """the object that a pointer value points to"""
        if p.kind == "addr":
            return p
        t = p.t[1] if p.t[0] in ("ptr", "array") else VOID
        lv = V("lv", t, seq=p.seq)
        lv.deref = p
        return V("addr", ("ptr", t), seq=p.seq, lv=lv, off=0, idx=[], call=p.call)

    def step(self, base, steps):
        """(text, precedence) of a part of an object; base: V of kind lv"""
        d = base.deref
        if d is None:
            text, p = base.text, base.p
        else:
            inner = self.rv(d)
            if steps and steps[0][0] == ".":
                if inner[0] == "this":
                    text, p, steps = steps[0][1], P_POST, steps[1:]
                else:
                    text, p, steps = par(inner, P_POST) + "->" + steps[0][1], P_POST, steps[1:]
            elif steps and steps[0][0] == "[]" and steps[0][2]:
                text, p, steps = par(inner, P_POST) + f"[{steps[0][1]}]", P_POST, steps[1:]
            else:
                text, p = "*" + par(inner, P_UNARY), P_UNARY
        for s in steps:
            text = f"({text})" if p < P_POST else text
            p = P_POST
            text += "." + s[1] if s[0] == "." else f"[{s[1]}]"
        return text, p

    def walk(self, t, off, idx, size, want, pointer=False):
        """[steps], type of the part of an object of type t at `off` plus the indices, `size` bytes large (0: the largest there)"""
        env = self.env
        if pointer:                                          # what a pointer points to may be the first of many
            n = env.size(t)
            for j, (inner, f) in enumerate(idx):
                if n and f == n:
                    got = self.walk(t, off % n, idx[:j] + idx[j + 1:], size, want)
                    if got:
                        return [("[]", self.plus(inner, off // n), True)] + got[0], got[1]
            if n and (off >= n or off < 0) and not idx and t != VOID:
                got = self.walk(t, off % n, idx, size, want)
                if got:
                    return [("[]", str(off // n), True)] + got[0], got[1]
        if off == 0 and not idx:
            if want is not None and (want == t or want[0] == "class" and env.derived(t, want) == 0):
                return [], t
            if want is None and size and t[0] not in ("array", "class", "record", "anonymous") and env.size(t) == size:
                return [], t
            if want is None and (not size or size == 16 and t[0] == "class" and env.size(t) == 16):
                return [], t
        if t[0] == "array":
            n = env.size(t[2])
            for j, (inner, f) in enumerate(idx):
                if f == n:
                    got = self.walk(t[2], off % n, idx[:j] + idx[j + 1:], size, want)
                    if got:
                        return [("[]", self.plus(inner, off // n), False)] + got[0], got[1]
            if n and off >= 0 and (off < t[1] * n or not t[1]):
                got = self.walk(t[2], off % n, idx, size, want)
                if got:
                    return [("[]", str(off // n), False)] + got[0], got[1]
            return None
        rec, unit = env.record(t)
        if rec is None:
            return None
        for f in rec.fields:
            if f.offset is None or f.offset % 8:
                continue
            ft = env.node(unit, f.type)
            at, n = f.offset // 8, env.size(ft)
            if at <= off < at + max(n, 1):
                got = self.walk(ft, off - at, idx, size, want)
                if got:
                    return [(".", f.name)] + got[0], got[1]
        for b in rec.bases:
            bt = env.node(unit, b.type)
            at = b.offset // 8
            if at <= off < at + env.size(bt):
                got = self.walk(bt, off - at, idx, size, want)
                if got:
                    return got
        return None

    def plus(self, inner, n):
        text = self.rv(inner)
        return text[0] if not n else f"{par(text, P_ADD)} {'+' if n > 0 else '-'} {abs(n)}"

    def part(self, a, size, want=None):
        """((text, precedence), type) of the object at an address value"""
        got = self.walk(a.lv.t, a.off, a.idx, size, want, a.lv.deref is not None)
        if got is None and want is not None:
            got = self.walk(a.lv.t, a.off, a.idx, 0, None, a.lv.deref is not None)
            if got and want[0] in ("class",) and got[1][0] == "class" and self.env.derived(got[1], want) is None and want[1] in self.env.by_short and not want[1].startswith("std::"):
                pass
        if got is None:
            self.unknown += 1
            base = self.rv(a)[0] if False else (self.rv(a.lv.deref)[0] if a.lv.deref is not None else "&" + a.lv.text)
            more = "".join(f" + {self.rv(i)[0]} * {f}" for i, f in a.idx)
            return (f"*(?? *) ((char *) {base} + 0x{a.off & 0xFFFFFFFF:X}{more})", P_UNARY), want or (INT if size == 4 else VOID)
        return self.step(a.lv, got[0]), got[1]

    # ---------------------------------------------------------------- values as text

    def use(self, v):
        if v.call is not None:
            v.call.used = True
        return v

    def rv(self, v, want=None):
        """(text, precedence) of a value where a value of type `want` is needed"""
        k = v.kind
        if k == "num":
            if want == BOOL and v.n in (0, 1):
                return ("true" if v.n else "false"), P_POST
            if want and want[0] == "ptr" and v.n == 0:
                return "NULL", P_POST
            if want == FLOAT:
                return number_text(v.n & 0xFFFFFFFF), P_POST
            t = want if want and want[0] == "enum" else v.t
            if t[0] == "enum":
                for name, n in self.env.enum_names.get(t[1], ()):
                    if n == v.n:
                        scope = "::".join(names.split_top(t[1], "::")[:-1])
                        return (scope + "::" if scope and not self.inside(scope) else "") + name, P_POST
                if want and want[0] == "enum":
                    return f"({t[1]}) {v.n}", P_UNARY
            n = v.n
            if want == UINT and n < 0:
                n &= 0xFFFFFFFF
                return (f"0x{n:X}"), P_POST
            if want == CHAR and 32 <= n < 127:
                return "'" + chr(n).replace("\\", "\\\\").replace("'", "\\'") + "'", P_POST
            return str(n), P_UNARY if n < 0 else P_POST
        if k == "float":
            return v.text, P_POST
        if k == "scaled":
            return f"{par(self.rv(v.inner), P_MUL)} * {v.factor}", P_MUL
        if k == "cmp":
            a, b = v.a, v.b
            ta, tb = a.t, b.t
            x, y = self.rv(a, tb if a.kind == "num" and tb[0] != "text" else None), self.rv(b, ta if b.kind == "num" else None)
            if ta == BOOL and b.kind == "num" and b.n in (0, 1) and v.op in ("==", "!="):
                return (("!" + par(x, P_UNARY)), P_UNARY) if (b.n == 0) == (v.op == "==") else x
            p = P_EQ if v.op in ("==", "!=") else P_REL
            return f"{par(x, p + (1 if p == P_EQ else 0))} {v.op} {par(y, p + 1)}", p
        if k == "hi":
            return str(v.n), P_POST
        if k == "addr":
            if want and want[0] == "ref":
                (text, p), _t = self.part(v, 0, want[1])
                return text, p
            target = want[1] if want and want[0] == "ptr" else None
            if v.lv.deref is not None and v.off == 0 and not v.idx and (target is None or target == VOID or self.same(v.lv.t, target)):
                return self.rv(v.lv.deref, want)
            (text, p), t = self.part(v, 0, target if target != VOID else None)
            if t[0] == "array" and (target is None or target != t):
                return text, p
            if text.endswith("[0]") and target is not None and "address" not in self.options and not v.idx:
                return text[:-3], P_POST
            return "&" + par((text, p), P_UNARY), P_UNARY
        if want and v.t != want and want[0] in ("ptr", "enum") and v.kind == "text" and want != ("ptr", VOID):
            if want[0] == "enum" and v.t[0] == "prim" or want[0] == "ptr" and v.t[0] == "ptr" and (v.t[1] == VOID or want[1][0] == "prim" and v.t[1][0] == "prim" and want[1] != CHAR) \
                    and v.t[1][0] != "func":
                return f"({spell(want)}) {par((v.text, v.p), P_UNARY)}", P_UNARY
            if want[0] == "ptr" and v.t[0] == "ptr" and v.t[1][0] == want[1][0] == "class" and self.env.derived(v.t[1], want[1]) is None and v.t[1][1] in self.env.by_short:
                return f"({spell(want)}) {par((v.text, v.p), P_UNARY)}", P_UNARY
            if want[0] == "ptr" and v.t[0] == "prim":
                return f"({spell(want)}) {par((v.text, v.p), P_UNARY)}", P_UNARY
            if want[0] == "ptr" and v.t[0] == "ptr" and v.t[1][0] == want[1][0] == "class" and v.t[1] != want[1] and v.t[1][1] not in self.env.by_short and not self.env.above(v.t[1][1], want[1][1]):
                return f"({spell(want)}) {par((v.text, v.p), P_UNARY)}", P_UNARY
        if want and want[0] == "prim" and v.t[0] == "ptr" and want not in (BOOL, VOID):
            return f"({want[1]}) {par((v.text, v.p), P_UNARY)}", P_UNARY
        return v.text, v.p

    def same(self, a, b):
        return a == b or a[0] == b[0] == "class" and self.env.derived(a, b) == 0

    def inside(self, scope):
        return self.scope == scope or self.scope.startswith(scope + "::")

    def lvalue(self, a, t=None):
        return self.part(a, 0, t)[0]

    def truth(self, v, yes=True):
        """a condition; yes: the value itself, otherwise its opposite"""
        if v.kind == "cmp":
            op = v.op if yes else {"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">"}[v.op]
            if not yes and v.a.t in (FLOAT, DOUBLE) and v.op not in ("==", "!="):
                return f"!({self.rv(v)[0]})", P_UNARY
            return self.rv(V("cmp", BOOL, op=op, a=v.a, b=v.b))
        if v.kind == "logic":
            if yes:
                return v.text, v.p
            return f"!({v.text})", P_UNARY
        if v.kind == "num":
            return ("true" if bool(v.n) == yes else "false"), P_POST
        text = self.rv(v)
        if v.t[0] in ("ptr",) or v.t[0] == "prim" and v.t != BOOL:
            zero = "NULL" if v.t[0] == "ptr" else "0"
            return f"{par(text, P_REL)} {'!=' if yes else '=='} {zero}", P_EQ
        return text if yes else ("!" + par(text, P_UNARY), P_UNARY)

    # ---------------------------------------------------------------- instructions

    def binary(self, op, p, a, b, t, k):
        first, second = (a, b)
        if a.kind == b.kind == "num" and op in "&|^+-*":
            return num(signed32({"&": a.n & b.n, "|": a.n | b.n, "^": a.n ^ b.n, "+": a.n + b.n, "-": a.n - b.n, "*": a.n * b.n}[op]), seq=a.seq)
        if op in ("+", "*", "&", "|", "^") and b.seq < a.seq and "noswap" not in self.options and (not self.simple(a) or "swap" in self.options):
            first, second = b, a
        x, y = self.rv(first), self.rv(second)
        if op == "+" and second.kind == "num" and second.n < 0:
            return V("text", t, f"{par(x, p)} - {-second.n}", p, min(a.seq, b.seq))
        return V("text", t, f"{par(x, p)} {op} {par(y, p + 1)}", p, min(a.seq, b.seq))

    def simple(self, v):
        """a variable of the function, which is loaded last"""
        return v.kind == "text" and re.fullmatch(r"\w+", v.text) is not None and any(v.text == x[1] for x in self.vars)

    def add(self, a, b, k):
        for x, y in ((a, b), (b, a)):
            pointer = x.kind == "addr" or x.t[0] in ("ptr", "array") and x.kind not in ("num", "scaled")
            if pointer and y.kind in ("num", "scaled", "text", "cmp", "sum") and not (y.t[0] == "ptr"):
                o = self.object(x)
                new = V("addr", o.t, seq=min(a.seq, b.seq), lv=o.lv, off=o.off, idx=list(o.idx))
                if y.kind == "num":
                    new.off += y.n
                elif y.kind == "scaled":
                    new.idx.append((y.inner, y.factor))
                elif y.kind == "sum":
                    new.idx += y.items
                else:
                    new.idx.append((y, 1))
                return new
        if a.kind == b.kind == "num":
            return num(signed32(a.n + b.n), seq=a.seq)
        for x, y, sign in ((a, b, 1), (b, a, 1)):
            if x.kind == "scaled" and (y.kind == "scaled" and self.rv(x.inner) == self.rv(y.inner) or y is x.inner or self.rv(y) == self.rv(x.inner) and x.factor in (2, 4, 8, 16, 32)):
                return V("scaled", INT, seq=min(a.seq, b.seq), inner=x.inner, factor=x.factor + (y.factor if y.kind == "scaled" else 1))
        r = self.binary("+", P_ADD, a, b, self.arith(a, b), k)
        if "scaled" in (a.kind, b.kind) or "sum" in (a.kind, b.kind):      # several indices of one array
            r.kind, r.items = "sum", []
            for x in (a, b):
                r.items += [(x.inner, x.factor)] if x.kind == "scaled" else x.items if x.kind == "sum" else [(x, 1)]
        return r

    def arith(self, a, b):
        for v in (a, b):
            if v.t in (FLOAT, DOUBLE):
                return v.t
        return UINT if UINT in (a.t, b.t) else INT

    def load(self, base, off, width, k, unsigned=False):
        a = self.object(base)
        a = V("addr", a.t, seq=base.seq, lv=a.lv, off=a.off + off, idx=a.idx)
        if a.lv.deref is not None and a.lv.deref.kind == "vtable":
            return V("vtable", INT, seq=a.seq, slot=a.off // 4, of=a.lv.deref.of)
        if a.lv.kind == "vtable":
            return V("slot", INT, seq=a.seq, slot=a.off // 4, of=a.lv.of)
        rec = self.env.record(self.type_at(a))[0] if width == 4 else None
        if rec is not None and self.vptr_at(self.type_at(a)) or width == 4 and rec is None and not a.off and not a.idx and self.env.vtable(self.type_at(a)):
            lv = V("vtable", VOID, of=a, seq=a.seq)
            return V("addr", ("ptr", VOID), seq=a.seq, lv=lv, off=0, idx=[])
        (text, p), t = self.part(a, width)
        if t[0] == "ref":
            lv = V("lv", t[1], text, p, seq=a.seq)
            return V("addr", ("ptr", t[1]), seq=a.seq, lv=lv, off=0, idx=[])
        return V("text", t, text, p, a.seq, source=(a, width))

    def type_at(self, a):
        """the class at an address, when it is one"""
        t = a.lv.t
        got = self.walk(t, a.off, a.idx, 0, None, a.lv.deref is not None)
        return got[1] if got else VOID

    def vptr_at(self, t):
        rec, unit = self.env.record(t)
        while rec is not None:
            if rec.vptr == 0:
                return True
            if not rec.bases or rec.bases[0].offset:
                return False
            rec, unit = self.env.record(self.env.node(unit, rec.bases[0].type))
        return False

    def emit(self, text):
        self.out.append(text)

    def assign(self, a, v, width, k):
        """store a value in memory"""
        a = self.object(a)
        if a.lv.kind == "slot":
            self.slots[a.lv.place + a.off] = v
            return
        if v.kind == "table_address":
            return
        got = self.walk(a.lv.t, a.off, a.idx, 0, v.t, a.lv.deref is not None) if v.t[0] == "class" else None
        (text, p), t = self.part(a, width) if got is None else (self.step(a.lv, got[0]), got[1])
        if t[0] == "ref" and self.init_line is not None:
            self.inits.append(f"{text}({self.argument(v, t, k)})")
            return
        if t[0] == "ref":
            self.emit(f"{text} = &{self.rv(v, t)[0]};   // ?? a reference")
            return
        if getattr(v, "source", None) and self.copy(a, v, width):
            return
        value = self.rv(v, t)[0]
        if v.kind == "new" and t[0] == "ptr" and not v.done:
            value = self.new_text(v, t[1])
        self.use(v)
        if self.init_line is not None and self.line[k] == self.init_line and a.lv.deref is not None and self.rv(a.lv.deref)[0] == "this" and re.fullmatch(r"\w+", text):
            self.inits.append(f"{text}({value})")
            return
        self.emit(self.assignment(text, value, t, v))

    def copy(self, a, v, width):
        """an object that is copied word by word: when the last word comes, the assignments become one"""
        s, _w = v.source
        key = self.step(a.lv, []), [(self.rv(i), f) for i, f in a.idx], self.step(s.lv, []), [(self.rv(i), f) for i, f in s.idx], a.off - s.off
        run = self.copies
        if not (run and run["key"] == key and run["next"] == a.off and run["at"] == len(self.out)):
            run = {"key": key, "next": a.off, "at": len(self.out), "first": len(self.out), "a": a, "s": s, "size": 0}
        run["next"] += width
        run["size"] += width
        self.copies = run
        x, y = run["a"], run["s"]
        tx, ty = self.walk(x.lv.t, x.off, x.idx, 0, None, x.lv.deref is not None), self.walk(y.lv.t, y.off, y.idx, 0, None, y.lv.deref is not None)
        whole = [None, None]
        for n, (z, got) in enumerate(((x, tx), (y, ty))):
            if got and got[1][0] == "class" and self.env.size(got[1]) == run["size"] and run["size"] > 4:
                whole[n] = got
        if whole[0] and whole[1] and whole[0][1] == whole[1][1]:
            del self.out[run["first"]:]
            self.emit(f"{self.step(x.lv, whole[0][0])[0]} = {self.step(y.lv, whole[1][0])[0]};")
            self.copies = None
            return True
        run["at"] += 1
        return False

    def new_text(self, v, t):
        if not v.array:
            return f"new {spell(t)}"
        n, s = max(1, self.env.size(t)), v.size
        if s.kind == "num":
            count = str(s.n // n)
        elif s.kind == "scaled" and s.factor % n == 0:
            count = self.rv(s.inner)[0] if s.factor == n else f"{par(self.rv(s.inner), P_MUL)} * {s.factor // n}"
        else:
            count = self.rv(s)[0] if n == 1 else f"{par(self.rv(s), P_MUL)} / {n}"
        return f"new {spell(t, f'[{count}]').replace(' [', '[')}"

    def assignment(self, text, value, t, v):
        m = re.fullmatch(re.escape(text) + r" ([-+*/&|^]|<<|>>) (.+)", value)
        if m and "plain" not in self.options and (m[1] not in "-+" or not re.search(r"(?<![\w(\[.]) [-+] ", " " + m[2]) or True):
            simple = not re.search(r" [-+] ", re.sub(r"\([^()]*\)|\[[^\[\]]*\]", "", m[2])) or m[1] not in ("-", "*", "/")
            if m[2] == "1" and m[1] in "+-":
                return f"{text}{m[1] * 2};"
            if simple:
                return f"{text} {m[1]}= {m[2]};"
        return f"{text} = {value};"

    def store_var(self, v, value, k):
        t = v[2]
        self.use(value)
        text = self.rv(value, t)[0]
        if value.kind == "new" and t[0] == "ptr" and not value.done:
            text = self.new_text(value, t[1])
        if not v[5]:
            v[5] = True
            self.emit(("decl", v, f"{v[6]} = {text};"))
        else:
            self.emit(self.assignment(v[1], text, t, value))

    def stack(self, off, k):
        v = self.variable(off, k)
        if v and off in self.over and not v[5]:
            v = None
        if v:
            t = v[2]
            if t[0] == "ref" and off == v[0]:
                return V("addr", ("ptr", t), seq=k, lv=V("lv", t, v[1], var=v), off=0, idx=[])
            return V("addr", ("ptr", t), seq=k, lv=V("lv", t, v[1], var=v), off=off - v[0], idx=[])
        return V("addr", ("ptr", VOID), seq=k, lv=V("slot", VOID, place=off), off=0, idx=[])

    def global_value(self, a, k):
        orig, w = self.orig, self.w
        s = GLOBALS.around(a, self.f.unit)
        if s is not None:
            t, name = GLOBALS.types[s]
            return V("addr", ("ptr", t), seq=k, lv=V("lv", t, name), off=a - s, idx=[])
        n = orig.name(a)
        if n.startswith("0x"):
            s = orig.string(a)
            if s is not None:
                return V("text", ("ptr", CHAR), '"' + s.decode("latin-1").replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\t", "\\t").replace("\r", "\\r") + '"', seq=k, string=s)
            return V("text", INT, f"?? 0x{a:X}", seq=k)
        base, _p, off = n.partition("+")
        if base.startswith("_ZZ") and not off:                # a static of this function, whose record has no address
            last = names.split_top(w.text.get(base, base), "::")[-1]
            s = next((v for v in all_vars(self.f.record.block) if v.name == last), None)
            if s is not None:
                t = self.env.node(self.f.unit, s.type)
                self.statics.setdefault(a, s)
                return V("addr", ("ptr", t), seq=k, lv=V("lv", t, last), off=0, idx=[])
        if base.startswith("_ZTI"):
            return V("text", INT, "?? type_info", seq=k, info=w.text[base][13:])
        if base.startswith("_ZTV"):
            return V("table_address", VOID, seq=k)
        if a in self.env.functions and False:
            pass
        f = self.env.functions.get(base)
        plain = names.plain(w.text.get(base, base))
        if f is not None or base in GLOBALS.functions:
            return V("text", ("ptr", ("func", VOID)), names.short(plain), seq=k)
        t, name = GLOBALS.types.get(orig.starts and a - int(off or 0), (None, None))
        return V("addr", ("ptr", t or VOID), seq=k, lv=V("lv", t or VOID, name or names.short(plain)), off=int(off or 0), idx=[])

    def run(self, i, end):
        """follow the instructions from position i of the reachable ones up to instruction `end`"""
        while i < len(self.code) and self.code[i] < end:
            k = self.code[i]
            if k in self.heads and k not in self.open:
                i = self.loop(k)
                continue
            if k >= self.end:
                return i
            x = self.words[k]
            op = x >> 26
            t = self.target(k)
            if t is not None or op == 0 and x & 63 == 8:
                i = self.branch(i, end)
                continue
            self.instruction(k, x)
            i += 1
        return i

    def reg(self, n, k=0):
        if n == 0:
            return num(0, seq=k)
        if n == FP:
            return self.stack(0, k)
        v = self.variable(("r", n), k) if n not in (V0, F0) else None
        if v:
            return self.var_value(v, k)
        if n not in self.regs:
            return V("text", INT, f"?? r{n}", seq=k)
        v = self.regs[n]
        return self.use(v)

    def set(self, n, v, k):
        var = self.variable(("r", n), k) if n not in (V0, F0) else None
        if var:
            self.store_var(var, v, k)
        else:
            self.regs[n] = v

    def instruction(self, k, x):
        op, rs, rt, rd, sa, fn, imm = x >> 26, x >> 21 & 31, x >> 16 & 31, x >> 11 & 31, x >> 6 & 31, x & 63, x & 0xFFFF
        if x == 0:
            return
        if op == 3:
            self.call(k, (x & 0x3FFFFFF) << 2, None)
            return
        if op == 0:
            if fn == 9:
                self.call(k, None, self.regs.get(rs))
                return
            a, b = (self.reg(rs, k), self.reg(rt, k)) if fn not in (0, 2, 3, 56, 58, 59, 60, 62, 63, 16, 18) else (None, None)
            if fn in (45, 33, 37) and rt == 0:               # move
                self.set(rd, a, k)
            elif fn in (45, 33):
                self.set(rd, self.add(a, b, k), k)
            elif fn in (35, 47):
                if rs == 0:
                    v = self.rv(b)
                    self.set(rd, V("text", b.t, "-" + par(v, P_UNARY), P_UNARY, b.seq), k)
                elif b.kind == "scaled" and getattr(b.inner, "half", None) == (self.rv(a)[0], b.factor):
                    self.set(rd, V("text", INT, f"{par(self.rv(a), P_MUL)} % {b.factor}", P_MUL, a.seq), k)
                elif a.kind == "scaled" and (b is a.inner or self.rv(b) == self.rv(a.inner)):
                    self.set(rd, V("scaled", INT, seq=a.seq, inner=a.inner, factor=a.factor - 1), k)
                elif a.kind == b.kind == "scaled" and self.rv(a.inner) == self.rv(b.inner):
                    self.set(rd, V("scaled", INT, seq=a.seq, inner=a.inner, factor=a.factor - b.factor), k)
                else:
                    self.set(rd, self.binary("-", P_ADD, a, b, self.arith(a, b), k), k)
            elif fn in (42, 43):
                if fn == 43 and rs == 0 and getattr(b, "xor", None):
                    self.set(rd, V("cmp", BOOL, op="!=", a=b.xor[0], b=b.xor[1], seq=b.seq), k)
                elif fn == 43 and rs == 0:
                    self.set(rd, V("cmp", BOOL, op="!=", a=b, b=num(0), seq=b.seq), k)
                elif b.seq < a.seq and (not self.simple(a) or "swap" in self.options) or "swap" in self.options and self.simple(b):
                    self.set(rd, V("cmp", BOOL, op=">", a=b, b=a, seq=min(a.seq, b.seq)), k)
                else:
                    self.set(rd, V("cmp", BOOL, op="<", a=a, b=b, seq=a.seq), k)
            elif fn in (36, 37, 38):
                self.set(rd, self.binary({36: "&", 37: "|", 38: "^"}[fn], {36: P_BAND, 37: P_BOR, 38: P_XOR}[fn], a, b, self.arith(a, b), k), k)
                if fn == 38:
                    self.regs[rd].xor = a, b
            elif fn == 39 and rt == 0:
                self.set(rd, V("text", a.t, "~" + par(self.rv(a), P_UNARY), P_UNARY, a.seq), k)
            elif fn in (0, 2, 3, 56, 58, 59, 60, 62, 63):
                self.shift(k, fn, self.reg(rt, k), sa + (32 if fn >= 60 else 0), rd)
            elif fn in (4, 6, 7, 20, 22, 23):
                self.set(rd, V("text", b.t, f"{par(self.rv(b), P_SHIFT)} {'<<' if fn in (4, 20) else '>>'} {par(self.rv(a), P_ADD)}", P_SHIFT, min(a.seq, b.seq)), k)
            elif fn in (24, 25):
                if b.kind == "num" or a.kind == "num":
                    c, v = (b, a) if b.kind == "num" else (a, b)
                    r = V("scaled", INT, seq=min(a.seq, b.seq), inner=v, factor=c.n)
                else:
                    r = self.binary("*", P_MUL, a, b, self.arith(a, b), k)
                self.lo = r
                if rd:
                    self.set(rd, r, k)
            elif fn in (26, 27):
                self.lo, self.hi = self.binary("/", P_MUL, a, b, UINT if fn == 27 else INT, k), self.binary("%", P_MUL, a, b, UINT if fn == 27 else INT, k)
            elif fn in (16, 18):
                self.set(rd, self.hi if fn == 16 else self.lo, k)
            elif fn in (10, 11, 13, 15, 52):
                pass
            else:
                self.odd(k)
            return
        if op in (9, 25):
            if rs == 0:
                self.set(rt, num(signed(imm), seq=k), k)
            elif rs == FP:
                self.set(rt, self.stack(signed(imm), k), k)
            elif k in self.refs and (rs == GP or self.regs.get(rs) is not None and self.regs[rs].kind == "hi"):
                self.set(rt, self.global_value(self.refs[k][0], k), k)
            elif self.regs.get(rs) is not None and self.regs[rs].kind == "hi":
                self.set(rt, num(signed32(self.regs[rs].n + signed(imm)), seq=k), k)
            else:
                self.set(rt, self.add(self.reg(rs, k), num(signed(imm), seq=k), k), k)
            return
        if op == 15:
            self.regs[rt] = V("hi", INT, n=signed32(imm << 16), seq=k)
            return
        if op == 13:
            v = self.regs.get(rs) if rs else None
            if rs == 0:
                self.set(rt, num(imm, seq=k), k)
            elif v is not None and v.kind == "hi":
                self.set(rt, num(signed32(v.n | imm), seq=k), k)
            else:
                self.set(rt, self.binary("|", P_BOR, self.reg(rs, k), num(imm, seq=k), self.reg(rs, k).t, k), k)
            return
        if op in (10, 11, 12, 14):
            a = self.reg(rs, k)
            if op == 12:
                if a.kind == "num":
                    self.set(rt, num(a.n & imm, seq=a.seq), k)
                elif imm == 0xFF and (a.t in (BOOL, ("prim", "unsigned char")) or a.kind in ("cmp", "logic")):
                    self.set(rt, a, k)
                elif imm == 0xFFFF and a.t == ("prim", "unsigned short"):
                    self.set(rt, a, k)
                elif imm in (0xFF, 0xFFFF) and "mask" not in self.options:
                    self.set(rt, V("text", ("prim", "unsigned char" if imm == 0xFF else "unsigned short"), f"(unsigned {'char' if imm == 0xFF else 'short'}) {par(self.rv(a), P_UNARY)}", P_UNARY, a.seq, inner=a), k)
                else:
                    self.set(rt, self.binary("&", P_BAND, a, num(imm, seq=k), a.t, k), k)
            elif op == 14:
                if imm == 1 and (a.t == BOOL or a.kind in ("cmp", "logic")):
                    text = self.truth(a, False)
                    self.set(rt, V("cmp", BOOL, op={"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">"}[a.op], a=a.a, b=a.b, seq=a.seq) if a.kind == "cmp" and a.a.t != FLOAT
                             else V("logic", BOOL, text[0], text[1], a.seq), k)
                else:
                    self.set(rt, self.binary("^", P_XOR, a, num(imm, seq=k), a.t, k), k)
                    self.regs[rt].xor = a, num(imm, seq=k)
            elif op == 11 and signed(imm) == 1:
                x2 = getattr(a, "xor", None)
                self.set(rt, V("cmp", BOOL, op="==", a=x2[0], b=x2[1], seq=a.seq) if x2 else V("cmp", BOOL, op="==", a=a, b=num(0), seq=a.seq), k)
            else:
                n = signed(imm)
                self.set(rt, V("cmp", BOOL, op="<", a=a, b=num(n, seq=k), seq=a.seq), k)
            return
        if op in program.LOADS and op != 54:
            width = program.LOADS[op]
            to = rt + (100 if op in (49, 53) else 0)
            if rs == FP:
                off = signed(imm)
                v = self.variable(off, k)
                if v is None:
                    got = self.slots.get(off)
                    self.set(to, got if got is not None else V("text", INT, f"?? stack {off}", seq=k), k)
                elif off == v[0] and v[2][0] not in ("class", "record", "anonymous", "array"):
                    self.set(to, self.var_value(v, k), k)
                else:
                    self.set(to, self.load(self.stack(off, k), 0, width, k), k)
                return
            if k in self.refs:
                a = self.refs[k][0]
                if op == 49 and self.orig.name(a).startswith("0x"):
                    self.set(to, V("float", FLOAT, number_text(struct.unpack("<I", self.orig.read(a, 4))[0]), seq=k), k)
                    return
                if op == 55 and self.orig.name(a).startswith("0x"):
                    self.set(to, V("float", DOUBLE, repr(struct.unpack("<d", self.orig.read(a, 8))[0]), seq=k), k)
                    return
                self.set(to, self.load(self.global_value(a, k), 0, width, k), k)
                return
            base = self.reg(rs, k)
            self.set(to, self.load(base, signed(imm), width, k), k)
            return
        if op in program.STORES and op != 62:
            width = program.STORES[op]
            v = self.reg(rt + (100 if op in (57, 61) else 0), k)
            if op == 57 and v.kind == "num" and v.n == 0:
                v = V("float", FLOAT, "0.0f", seq=v.seq)
            if rs == FP:
                off = signed(imm)
                var = self.variable(off, k)
                if var is None and off == self.result_slot:
                    self.use(v)
                    self.emit(f"return {self.argument(v, self.ret, k) if self.ret[0] == 'ref' else self.rv(v, self.ret)[0]};")
                elif var is None:
                    self.slots[off] = v
                elif var[7] in self.f.record.params and k < self.first:
                    pass
                elif off == var[0] and var[2][0] not in ("class", "record", "anonymous", "array"):
                    self.store_var(var, v, k)
                else:
                    self.assign(self.stack(off, k), v, width, k)
                return
            base = self.global_value(self.refs[k][0], k) if k in self.refs else self.reg(rs, k)
            if k not in self.refs:
                base = self.add(base, num(signed(imm)), k) if imm else base
            self.assign(base, v, width, k)
            return
        if op == 17:
            self.floats(k, x, rs, rt, rd, sa, fn)
            return
        if op == 28 and fn in (24, 25):
            self.lo = self.binary("*", P_MUL, self.reg(rs, k), self.reg(rt, k), INT, k)
            if rd:
                self.set(rd, self.lo, k)
            return
        self.odd(k)

    def odd(self, k):
        self.unknown += 1
        self.emit(f"// ?? an instruction that C++ doesn't give: 0x{self.words[k]:08X}")

    def shift(self, k, fn, a, n, rd):
        if fn in (0, 56):                                    # to the left
            if a.kind == "num":
                self.set(rd, num(signed32(a.n << n), seq=a.seq), k)
            elif n in (24, 16) and fn == 0:
                self.set(rd, V("half", a.t, seq=a.seq, inner=a, n=n), k)
            elif a.kind == "scaled":
                self.set(rd, V("scaled", INT, seq=a.seq, inner=a.inner, factor=a.factor << n), k)
            elif a.kind == "sum":
                self.set(rd, V("sum", a.t, f"({a.text}) * {1 << n}", P_MUL, a.seq, items=[(x, f << n) for x, f in a.items]), k)
            else:
                self.set(rd, V("scaled", a.t if a.t == UINT else INT, seq=a.seq, inner=a, factor=1 << n), k)
            return
        if fn == 60:
            self.set(rd, V("half", a.t, seq=a.seq, inner=a, n=n), k)
            return
        if a.kind == "half" and a.n == n:                    # there and back: a conversion
            t = {(24, 3): ("prim", "char"), (16, 3): ("prim", "short"), (24, 2): ("prim", "unsigned char"), (16, 2): ("prim", "unsigned short")}.get((n, fn))
            if t is None or a.inner.t == t:
                self.set(rd, a.inner, k)
            else:
                self.set(rd, V("text", t, f"({t[1]}) {par(self.rv(a.inner), P_UNARY)}", P_UNARY, a.seq), k)
            return
        text = self.rv(a)[0]
        m = re.fullmatch(r"(.+) \+ \((.+) >> 31 >> (\d+)\)", text) or re.fullmatch(r"\(?(.+) >> 31 >> (\d+)\)? \+ (.+)", text)
        if fn == 3 and m:                                     # how a signed number is divided by a power of two
            x, y, bits = (m[1], m[2], m[3]) if re.fullmatch(r"\d+", m[3]) else (m[3], m[1], m[2])
            if x == y and int(bits) in (32 - n, 31 - n + 1):
                x = f"({x})" if " " in x else x
                self.set(rd, V("text", INT, f"{x} / {1 << n}", P_MUL, a.seq, half=(x, 1 << n)), k)
                return
        m = re.fullmatch(r"(.+) \+ (.+) >> 31", text)
        self.set(rd, V("text", a.t, f"{par(self.rv(a), P_SHIFT)} >> {n}", P_SHIFT, a.seq), k)

    def floats(self, k, x, rs, rt, rd, sa, fn):
        R = lambda n: self.float_reg(n, k)
        if rs == 4:                                          # mtc1
            a = self.reg(rt, k)
            if a.kind in ("num", "hi"):
                a = V("num", FLOAT, seq=a.seq, n=a.n, raw=True)
            self.set(100 + rd, a, k)
        elif rs == 0:
            self.set(rt, self.reg(100 + rd, k), k)
        elif rs == 20 and fn == 32:
            a = self.reg(100 + rd, k)
            if a.kind == "num":
                self.set(100 + sa, V("text", FLOAT, f"(float) {a.n}", P_UNARY, a.seq), k)
            else:
                self.set(100 + sa, V("text", FLOAT, f"(float) {par(self.rv(a), P_UNARY)}", P_UNARY, a.seq, inner=a), k)
        elif rs == 16:
            if fn in (0, 1, 2, 3):
                self.set(100 + sa, self.binary("+-*/"[fn], P_ADD if fn < 2 else P_MUL, R(rd), R(rt), FLOAT, k), k)
            elif fn == 6:
                self.set(100 + sa, self.reg(100 + rd, k), k)
            elif fn == 7:
                self.set(100 + sa, V("text", FLOAT, "-" + par(self.rv(R(rd)), P_UNARY), P_UNARY, R(rd).seq), k)
            elif fn == 5:
                self.set(100 + sa, V("text", FLOAT, f"fabsf({self.rv(R(rd))[0]})", P_POST, R(rd).seq), k)
            elif fn == 4:
                self.set(100 + sa, V("text", FLOAT, f"sqrtf({self.rv(R(rt))[0]})", P_POST, R(rt).seq), k)
            elif fn in (13, 36):
                self.set(100 + sa, V("text", INT, f"(int) {par(self.rv(R(rd)), P_UNARY)}", P_UNARY, R(rd).seq), k)
            elif fn in (50, 52, 54, 60, 62):
                a, b = R(rd), R(rt)
                op = {50: "==", 52: "<", 54: "<=", 60: "<", 62: "<="}[fn]
                if b.seq < a.seq and op != "==" and (not self.simple(a) or "swap" in self.options) or "swap" in self.options and self.simple(b) and op != "==":
                    a, b, op = b, a, {"<": ">", "<=": ">="}[op]
                self.flag = V("cmp", BOOL, op=op, a=a, b=b, seq=min(a.seq, b.seq))
            else:
                self.odd(k)
        else:
            self.odd(k)

    def float_reg(self, n, k):
        v = self.reg(100 + n, k)
        if v.kind == "num":
            v = V("float", FLOAT, number_text(v.n & 0xFFFFFFFF), seq=v.seq)
        return v

    # ---------------------------------------------------------------- calls

    FROM_FLOAT = {"fptoui": UINT, "__fixunssfsi": UINT, "fptoli": INT, "fptodp": DOUBLE, "__extendsfdf2": DOUBLE, "__fixsfdi": ("prim", "long"), "fptoul": ("prim", "unsigned long")}
    CONVERT = {"__floatdisf": FLOAT, "ultofp": FLOAT, "ltofp": FLOAT, **FROM_FLOAT, "__extendsfdf2": DOUBLE, "fptodp": DOUBLE, "__truncdfsf2": FLOAT, "dptofp": FLOAT, "__floatsidf": DOUBLE, "litodp": DOUBLE, "__fixdfsi": INT, "dptoli": INT}
    SOFT = {"__adddf3": "+", "dpadd": "+", "__subdf3": "-", "dpsub": "-", "__muldf3": "*", "dpmul": "*", "__divdf3": "/", "dpdiv": "/"}

    def signature(self, mangled):
        """(parameter types with their own names, return type, is there a `this`: its class or None, is it static)"""
        env, text = self.env, self.w.text.get(mangled, mangled)
        scope, last, params, _const = names.parts(text)
        kinds = [env.text(p) for p in params] if params is not None else None
        ret, this = None, None
        if mangled in env.records:
            i, f = env.records[mangled]
            ret = env.node(i, f.ret)
            if f.params and f.params[0].name == "this":
                this = env.text(names.short(scope))
            if kinds is None:
                kinds = [env.node(i, p.type) for p in f.params]
        elif mangled in env.methods:
            c, m = env.methods[mangled]
            u = self.w.units[c.unit]
            node = m.type
            while node[0] == "ref":
                node = u.types.t[node[1]]
            ret = env.node(c.unit, node[2] if node[0] == "method" else node[1])
            if node[0] == "method" and node[3] is not None and not m.static:
                this = env.text(names.short(scope))
        elif mangled in LIBRARY:
            ret, kinds, this = LIBRARY[mangled]
        if ret is None and scope.startswith("std"):
            this = env.text(names.short(scope))
        if last.startswith("operator new") or last.startswith("operator delete"):
            this = None
        return kinds, ret, this, scope, last

    def std_return(self, this, last, kinds, text):
        t = this[1]
        base, args = names.arguments(t)
        if t == "std::string":
            return {"c_str": ("ptr", CHAR), "data": ("ptr", CHAR), "size": UINT, "length": UINT, "empty": BOOL, "substr": this, "begin": ("class", "std::string::iterator"),
                    "end": ("class", "std::string::iterator"), "operator[]": ("ref", CHAR), "at": ("ref", CHAR), "compare": INT, "clear": VOID}.get(
                        last, UINT if last.startswith("find") or last.startswith("rfind") else ("ref", this))
        if "iterator" in t.split("::")[-1]:
            inner = t.rsplit("::", 1)[0]
            _b, a = names.arguments(inner)
            item = CHAR if inner == "std::string" else ("class", f"std::pair<{a[0]} const, {a[1]}{' ' if a[1].endswith('>') else ''}>") if inner.startswith("std::map") else self.env.text(a[0])
            return {"operator*": ("ref", item), "operator->": ("ptr", item), "operator++": ("ref", this) if not kinds else this, "operator--": ("ref", this) if not kinds else this,
                    "operator+": this, "operator-": this, "operator==": BOOL, "operator!=": BOOL}.get(last, ("ref", this))
        if base in ("std::vector", "std::list", "std::map"):
            item = self.env.text(args[1] if base == "std::map" else args[0])
            it = ("class", t + "::iterator")
            return {"operator[]": ("ref", item), "at": ("ref", item), "front": ("ref", item), "back": ("ref", item), "begin": it, "end": it, "find": it, "erase": it, "size": UINT,
                    "capacity": UINT, "empty": BOOL, "operator=": ("ref", this)}.get(last, VOID)
        return BOOL if last in ("operator==", "operator!=") else VOID

    def temp(self, a):
        """the frame offset of an unnamed object, or None"""
        return a.lv.place + a.off if a.kind == "addr" and a.lv.kind == "slot" else None

    def argument(self, v, t, k):
        """a value as the argument for a parameter of type t"""
        off = self.temp(v)
        self.use(v)
        if off is not None:
            if off in self.slots:
                s = self.slots[off]
                self.use(s)
                if t and t[0] == "ref":
                    return self.rv(s, t[1])[0] if s.kind != "addr" else self.rv(s, t)[0]
                if t and t[0] == "class":
                    return self.rv(s)[0]
                return "&" + self.rv(s)[0]
            self.unknown += 1
            return f"?? stack {off}"
        if t and t[0] == "ref":
            if v.kind == "addr":
                return self.rv(v, t)[0]
            if v.kind == "num":
                return "?? " + str(v.n)
            return self.rv(self.object(v), t)[0]
        if t and t[0] == "class" and v.kind == "addr":       # passed by its address
            return self.lvalue(v, t)[0]
        return self.rv(v, t)[0]

    def call(self, k, target, through):
        delay = self.words[k + 1]
        if delay:
            self.instruction(k + 1, delay)
        slot = None
        if target is not None:
            mangled = next((n for n in self.orig.at.get(target, []) if n.startswith("_Z")), self.orig.name(target))
            kinds, ret, this, scope, last = self.signature(mangled)
        else:
            slot = through
            mangled, kinds, ret, this, scope, last = "", None, INT, None, "", ""
            if slot is not None and slot.kind == "slot":
                a = slot.of
                t = self.type_at(a)
                got = self.env.virtual(t, slot.slot)
                if not got:
                    raise Give(f"virtual slot {slot.slot} of {t}")
                cls, m, _unit = got
                mangled = m if isinstance(m, str) else m.mangled
                kinds, ret, this, scope, last = self.signature(mangled)
                if this is None:
                    this = ("class", cls)
            elif slot is not None:
                self.pointer_call(k, slot)
                return
            else:
                raise Give("a call through nothing")
        text = self.w.text.get(mangled, mangled)
        for r in (V0, F0):
            self.regs.pop(r, None)
        regs = {r: self.regs.get(r) for r in range(4, 12)}
        if mangled in self.CONVERT:
            a = regs[4] if mangled not in self.FROM_FLOAT else self.regs.get(F12)
            t = self.CONVERT[mangled]
            self.use(a)
            v = V("text", t, f"({t[1]}) {par(self.rv(a), P_UNARY)}", P_UNARY, a.seq)
            self.regs[F0 if t == FLOAT else V0] = v
            return
        if mangled == "__dynamic_cast":
            goal = names.short(getattr(regs[6], "info", "??"))
            a = self.use(regs[4])
            v = V("text", ("ptr", ("class", goal)), f"dynamic_cast<{goal} *>({self.rv(a)[0]})", P_POST, a.seq, cast=True)
            self.regs[V0] = v
            return
        if mangled in self.SOFT:
            self.regs[V0] = self.binary(self.SOFT[mangled], P_MUL if self.SOFT[mangled] in "*/" else P_ADD, self.use(regs[4]), self.use(regs[5]), DOUBLE, k)
            return
        if last in ("operator new", "operator new[]") and mangled.startswith("_Zn"):
            size = regs[4]
            v = V("new", ("ptr", VOID), f"operator new({self.rv(size)[0]})", seq=k, size=size, array=last.endswith("[]"), done=False)
            v.call = Call(v)
            self.out.append(v.call)
            self.regs[V0] = v
            return
        template = this is None and scope in ("std", "") and "<" in last or scope == "std"
        if template and ret is None:
            ret, kinds = self.template(text, last, kinds)
        if ret is None and this is not None:
            ret = self.std_return(this, last, kinds, text) if this[1].startswith("std::") else VOID
        ctor = last == names.split_top(scope, "::")[-1].split("<")[0] or scope.endswith("basic_string<char, std::char_traits<char>, std::allocator<char> >") and last == "basic_string"
        ctor = ctor or bool(re.search(r"C[12]E", mangled)) and this is not None and not last.startswith("~") and last.split("<")[0] in scope
        dtor = last.startswith("~")
        ret = ret or VOID
        hidden = None
        ri, fi = 4, 12
        if not ctor and not dtor and self.env.in_memory(ret):
            hidden = self.regs.get(ri)
            ri += 1
        me = None
        if this is not None or ctor or dtor:
            me = self.regs.get(ri)
            this = this or self.env.text(names.short(scope))
            ri += 1
        args, raw = [], []
        variadic = bool(params_open(text)) or mangled in VARIADIC
        for t in kinds or []:
            if t == ("class", "..."):
                continue
            if t in (FLOAT,):
                v = self.regs.get(100 + fi)
                fi += 1
                if v is not None and v.kind == "num":
                    v = V("float", FLOAT, number_text(v.n & 0xFFFFFFFF), seq=v.seq)
            else:
                v = self.regs.get(ri)
                ri += 1
            if v is None:
                raise Give(f"no value for a parameter of {text}")
            raw.append(v)
            args.append(self.argument(v, t, k))
        if variadic:
            while ri < 12 and regs.get(ri) is not None and regs[ri].seq > self.last_call:
                args.append(self.argument(regs[ri], None, k))
                ri += 1
        self.last_call = k
        for r in list(range(4, 12)) + list(range(112, 120)):
            self.regs.pop(r, None)
        if mangled == "__assert":
            text = self.use(raw[2])
            s = getattr(raw[2], "string", b"??").decode("latin-1")
            self.emit(("assert", f"ASSERT({raw[1].n if raw[1].kind == 'num' else '??'}, {s});"))
            return
        if dtor:
            if me.kind == "addr" and (self.temp(me) is not None or me.lv.kind == "lv" and me.lv.deref is None and me.lv.__dict__.get("var")):
                return
            if self.dtor and me.kind in ("addr", "text"):
                o = self.object(me)
                if o.lv.deref is not None and self.rv(o.lv.deref)[0] == "this":
                    return
            self.emit(("destroy", me, f"{self.rv(self.object(me).lv.deref)[0] if self.object(me).lv.deref is not None else self.rv(me)[0]}->{last}();"))
            return
        if last.startswith("operator delete"):
            self.emit(("free", raw[0], f"{last}({args[0]});"))
            return
        if ctor:
            self.construct(k, me, this, args, raw, kinds)
            return
        # the text of the call
        if last.startswith("operator") and not last.startswith("operator ") and "<" not in last[8:9] or re.match(r"operator(<|<<|<=)(<.*>)?$", last):
            v = self.operator(re.sub(r"(?<=.)<.*>$", "", last[8:]) if this is None else last[8:], me, this, args, raw, ret, k, kinds)
        else:
            name = names.short(last) if not last.startswith("operator") else last
            if this is not None:
                o = self.object(me)
                lv = o.lv
                if self.temp(o) is not None:
                    s = self.slots.get(self.temp(o))
                    head = (par(self.rv(self.use(s)), P_POST) if s else f"?? stack {self.temp(o)}") + "."
                elif lv.deref is not None and not o.off and not o.idx and (self.same(lv.t, this) or lv.t == VOID or self.env.record(lv.t)[0] is None):
                    p = self.rv(lv.deref)
                    head = "" if p[0] == "this" else par(p, P_POST) + "->"
                    if p[0] == "this" and self.this and target is not None and self.this != this:
                        rec = self.env.virtual(self.this, -1)
                        if any(m.mangled == mangled and m.index is not None for m in (self.env.by_short[this[1]].record.methods if this[1] in self.env.by_short else [])):
                            head = this[1] + "::"
                    elif p[0] == "this" and target is not None and any(m.mangled == mangled and m.index is not None for m in (self.env.by_short[this[1]].record.methods if this[1] in self.env.by_short else [])):
                        head = this[1] + "::"
                else:
                    (text2, p), _t = self.part(o, 0, this)
                    head = (f"({text2})" if p < P_POST else text2) + "."
            else:
                head = names.short(scope) + "::" if scope else ""
            v = V("text", ret, f"{head}{name}({', '.join(args)})", P_POST, k)
        v.effect = True
        if ret != VOID or v.p != P_POST or True:
            v.call = Call(v)
            self.out.append(v.call)
        self.result(ret, v, hidden, k)

    def result(self, ret, v, hidden, k):
        if hidden is not None:
            off = self.temp(hidden)
            if off is not None:
                self.slots[off] = v
            elif hidden.kind == "addr" and hidden.lv.__dict__.get("var") and not hidden.lv.var[5] and hidden.lv.var[2] != ret:
                self.over.add(hidden.lv.var[0])
                self.slots[hidden.lv.var[0]] = v
            elif hidden.kind == "addr" and hidden.lv.__dict__.get("var"):
                var = hidden.lv.var
                v.call.used = True
                if not var[5]:
                    var[5] = True
                    self.emit(("decl", var, f"{var[6]} = {v.text};"))
                else:
                    self.emit(f"{var[1]} = {v.text};")
            else:                                            # the function's own result
                v.call.used = True
                self.emit(f"return {v.text};")
                self.returned = True
            self.regs[V0] = hidden
            return
        if ret[0] == "ref":
            lv = V("lv", ret[1], v.text, v.p, seq=k)
            r = V("addr", ("ptr", ret[1]), seq=k, lv=lv, off=0, idx=[])
            r.call = v.call
            self.regs[V0] = r
        elif ret == FLOAT:
            self.regs[F0] = v
        elif ret != VOID:
            self.regs[V0] = v

    def template(self, text, last, kinds):
        """return and parameter types of a function template of std"""
        name = last.split("<")[0] if not last.startswith("operator") else re.match(r"operator(?:==|!=|<=|>=|<|>|\+|-)", last)[0]
        if name in ("min", "max"):
            t = kinds[0]
            return (t if t[0] == "ref" else ("ref", t)), kinds
        if name == "operator+":
            return ("class", "std::string"), kinds
        if name in ("operator==", "operator!=", "operator<"):
            return BOOL, kinds
        if name == "make_pair":
            return self.env.text(names.split_top(text, " ")[0] if False else text[:text.index(" std::make_pair")]), kinds
        return VOID, kinds

    def operator(self, op, me, this, args, raw, ret, k, kinds):
        if this is not None:
            o = self.object(me)
            if self.temp(o) is not None:
                s = self.slots.get(self.temp(o))
                left = self.rv(self.use(s)) if s is not None else (f"?? stack {self.temp(o)}", P_POST)
            else:
                left = self.lvalue(o, this)
            if op == "[]":
                return V("text", ret, f"{par(left, P_POST)}[{args[0]}]", P_POST, k)
            if op == "()":
                return V("text", ret, f"{par(left, P_POST)}({', '.join(args)})", P_POST, k)
            if op == "->":
                v = V("text", ret, par(left, P_POST), P_POST, k)
                v.arrow = True
                return v
            if not args:
                return V("text", ret, op + par(left, P_UNARY), P_UNARY, k)
            if op in ("++", "--"):
                return V("text", ret, par(left, P_POST) + op, P_POST, k)
            args = [left[0]] + args
            if left[1] < P_UNARY and op not in ("=", "+=", "-="):
                args[0] = f"({args[0]})"
        p = {"=": P_ASSIGN, "+=": P_ASSIGN, "-=": P_ASSIGN, "*=": P_ASSIGN, "==": P_EQ, "!=": P_EQ, "<": P_REL, "+": P_ADD, "-": P_ADD, "*": P_MUL, "/": P_MUL}.get(op, P_UNARY)
        if len(args) == 1:
            return V("text", ret, op + args[0], P_UNARY, k)
        if p != P_ASSIGN and re.search(r" [-+=!<>&|?]+ ", re.sub(r"\([^()]*\)|\"[^\"]*\"", "", args[1])):
            args[1] = f"({args[1]})"
        return V("text", ret, f"{args[0]} {op} {args[1]}", p, k)

    def pointer_call(self, k, slot):
        args = [self.rv(self.use(self.regs[r]))[0] for r in range(4, 12) if self.regs.get(r) is not None and self.regs[r].seq > self.last_call]
        args += [self.rv(self.use(self.regs[r]))[0] for r in range(112, 120) if self.regs.get(r) is not None and self.regs[r].seq > self.last_call]
        t = slot.t[1] if slot.t[0] == "ptr" else slot.t
        ret = t[1] if t[0] == "func" else INT
        self.last_call = k
        v = V("text", ret, f"{par(self.rv(slot), P_POST)}({', '.join(args)})", P_POST, k)
        v.call = Call(v)
        for r in list(range(4, 12)) + list(range(112, 120)) + [V0, F0]:
            self.regs.pop(r, None)
        self.out.append(v.call)
        self.result(ret, v, None, k)

    def construct(self, k, me, this, args, raw, kinds):
        name = this[1]
        # an argument that is only the allocator which the class makes itself
        if args and re.fullmatch(r"std::allocator<.*>(\(\))?", args[-1]):
            args = args[:-1]
        if args and this[1].startswith(("std::vector", "std::list")) and "allocator" in args[-1]:
            args = args[:-1]
        inside = ", ".join(args)
        self.regs[V0] = me
        if me.kind == "new":
            me.text, me.t, me.done = f"new {name}" + (f"({inside})" if inside else ""), ("ptr", this), True
            return
        if me.kind == "addr" and me.lv.deref is not None and me.lv.deref.kind == "new":
            n = me.lv.deref
            n.text, n.t, n.done = f"new {name}" + (f"({inside})" if inside else ""), ("ptr", this), True
            return
        off = self.temp(me)
        if off is not None:
            if this == ("class", "std::string") and len(raw) and kinds and kinds[0] == ("ptr", CHAR) and "wrap" not in self.options:
                v = V("text", this, inside, P_POST if inside.startswith('"') else P_COND, k, bare=True)
            else:
                v = V("text", this, f"{name}({inside})", P_POST, k)
            self.slots[off] = v
            return
        if me.kind == "addr" and me.lv.__dict__.get("var") and not me.off and not me.lv.var[5] and me.lv.var[2] != this:
            off = me.lv.var[0]
            self.over.add(off)
            self.slots[off] = V("text", this, inside if this == ("class", "std::string") and kinds and kinds[0] == ("ptr", CHAR) else f"{name}({inside})", P_POST, k)
            return
        if me.kind == "addr" and me.lv.__dict__.get("var") and not me.off:
            v = me.lv.var
            v[5] = True
            self.emit(("decl", v, f"{v[6]}{f'({inside})' if inside else ''};"))
            return
        o = self.object(me)
        if o.lv.deref is None and o.lv.text in [s.name for s in self.statics.values()]:
            self.emit(("static", o.lv.text, inside))
            return
        if o.lv.deref is not None and self.rv(o.lv.deref)[0] == "this" and self.ctor:
            base = self.env.derived(self.this, this)
            if not o.off and base == 0 or base == o.off and base:
                if inside:
                    self.inits.append(f"{name.split('::')[-1] if '<' not in name else name}({inside})")
                return
            (text, _p), _t = self.part(o, 0, this)
            if inside:
                self.inits.append(f"{text}({inside})")
            return
        if o.lv.deref is not None and o.lv.deref.kind == "result":
            self.emit(f"return {inside if len(args) == 1 else name + '(' + inside + ')'};")
            self.returned = True
            return
        self.emit(f"?? {name} at {self.rv(me)[0]}({inside});")
        self.unknown += 1

    # ---------------------------------------------------------------- branches

    def condition(self, k):
        """the value that is true when the branch at k is taken"""
        x = self.words[k]
        op, rs, rt = x >> 26, x >> 21 & 31, x >> 16 & 31
        if op == 17:
            return self.flag, bool(rt & 1)
        a = self.reg(rs, k)
        if op in (4, 5, 20, 21):
            if rt == 0:
                return a, op in (5, 21)
            b = self.reg(rt, k)
            if b.seq < a.seq:
                a, b = b, a
            return V("cmp", BOOL, op="==", a=a, b=b, seq=a.seq), op in (4, 20)
        if op == 1:
            return V("cmp", BOOL, op="<" if not rt & 1 else ">=", a=a, b=num(0), seq=a.seq), True
        return V("cmp", BOOL, op="<=" if op in (6, 22) else ">", a=a, b=num(0), seq=a.seq), True

    def fork(self, k):
        """a conditional branch: (value, taken when, target, where it goes on). A branch over a `b` is the opposite branch to where that one goes"""
        v, yes = self.condition(k)
        t, n = self.target(k), k + 2
        if self.hops(k):
            return v, not yes, self.target(n), t
        return v, yes, t, n

    def hops(self, k):
        n = k + 2
        over = self.target(n) if n in self.index else None
        if over is not None and over > 4 and self.words[over - 2] >> 26 == 3 and "__assert" in self.orig.at.get((self.words[over - 2] & 0x3FFFFFF) << 2, ()) and over - k < 16:
            return self.target(k) == k + 4
        if self.words[k] >> 26 != 17 and n in self.index and self.target(n) is not None and (self.back(self.target(n)) or self.target(n) == self.brk or self.target(n) in self.cont):
            return False                                      # a statement: return, break or continue
        return self.target(k) == k + 4 and n in self.index and self.words[n] >> 26 == 4 and self.words[n] >> 16 & 0x3FF == 0 and self.target(n) > n

    def same_end(self, end):
        """the places that mean the same as the end of a part: a jump there goes on"""
        out = {end}
        while end in self.index and self.words[end] >> 26 == 4 and self.words[end] >> 16 & 0x3FF == 0 and self.target(end) not in out:
            end = self.target(end)
            out.add(end)
        return out

    def back(self, k):
        """is k the start of the function's end?"""
        return k >= self.end

    def branch(self, i, end):
        k = self.code[i]
        x = self.words[k]
        op = x >> 26
        if op == 0:
            raise Give("a jump through a table outside of a switch")
        t = self.target(k)
        after = self.index.get(k + 2, i + 2)
        always = op == 4 and x >> 16 & 0x3FF == 0
        if always:
            nxt = self.code[after] if after < len(self.code) else len(self.words)
            if t == nxt:                                     # over the clean-up code, or to the next statement
                return after
            if t == self.brk:
                self.emit("break;")
            elif t in self.cont:
                self.emit("continue;")
            elif t in self.same_end(end) and not (self.back(t) and self.ret == VOID and not self.words[end] == 0 and self.code[i] == self.part_start):
                return self.index_at(end)
            elif self.back(t) or self.returns(t):
                self.go_back(t)
            else:
                raise Give(f"at +0x{4 * k:X} a jump to +0x{4 * t:X}")
            return after
        if self.is_switch(k):
            return self.switch(i, end)
        # a chain of conditions: branches with nothing between them but values
        chain, j, kk = [], i, k
        base = len(self.out)
        while True:
            v, yes, goal, onward = self.fork(kk)
            self.use(v)
            chain.append((v, yes, goal))
            start = self.index.get(onward, j + 2)
            targets = {c[2] for c in chain}
            j = start
            m = self.next_branch(j, min(end, max(targets) if max(targets) > kk else end))
            if m is None or self.is_switch(self.code[m]) or self.target(self.code[m]) <= self.code[m]:
                break
            t2 = self.target(self.code[m])
            here = self.code[m] + 2
            if self.hops(self.code[m]):
                t2, here = self.target(here), t2
            if not (t2 in targets or any(c == here for c in targets)):
                break
            keep = dict(self.regs), dict(self.slots), len(self.out)
            flags = [x[5] for x in self.vars]
            self.run(j, self.code[m])
            if any(not isinstance(o, Call) for o in self.out[keep[2]:]):
                self.regs, self.slots = keep[0], keep[1]
                del self.out[keep[2]:]
                for x, y in zip(self.vars, flags):
                    x[5] = y
                break
            fresh = [o for o in self.out[keep[2]:]]
            kk = self.code[m]
            v2 = self.condition(kk)[0]
            self.rv(v2) if v2.kind != "logic" else None
            if any(not o.used for o in fresh):
                self.regs, self.slots = keep[0], keep[1]
                del self.out[keep[2]:]
                break
        here = self.code[j] if j < len(self.code) else len(self.words)
        v = chain[0][0]
        if self.dtor and len(chain) == 1 and v.kind == "cmp" and v.b.kind == "num" and v.b.n < 0 and self.rv(v.a)[0] == "this":
            return self.index_at(chain[0][2])                 # the compiler's own loop over a member that is an array
        if (self.ctor or self.dtor) and len(chain) == 1 and v.kind == "cmp" and v.a.kind == v.b.kind == "num" and chain[0][2] > k:
            return self.index_at(chain[0][2])                 # the compiler's own loop over a member that is an array
        if len(chain) == 1 and chain[0][0].kind == "num":     # known beforehand: the test for `delete` in a destructor
            v, yes, t = chain[0]
            if bool(v.n) == yes and self.back(t):
                return self.index_at(t)
            if bool(v.n) != yes:
                out, self.out = self.out, []
                done = self.run(j, min(t, end))
                self.out = out
                return done
            return self.index_at(t)
        cond, false = self.join(chain, here)
        return self.if_(cond, j, false, end, chain)

    def next_branch(self, j, end):
        while j < len(self.code) and self.code[j] < end:
            k = self.code[j]
            if self.target(k) is not None:
                x = self.words[k]
                return None if x >> 26 == 4 and x >> 16 & 0x3FF == 0 else j
            if self.words[k] >> 26 == 0 and self.words[k] & 63 == 8 or k in self.heads:
                return None
            j += 1
        return None

    def join(self, chain, here):
        """one condition out of a chain; here: where it goes on when it is true"""
        falses = [c[2] for c in chain if c[2] != here]
        if not falses:
            raise Give("a condition without an end")
        false = falses[-1]

        def build(items, yes_at, no_at):
            v, taken_when, t = items[-1]
            if len(items) == 1:
                return self.truth(v, not taken_when)
            # the last operator outside brackets: split where everything before goes to one side only
            v, taken_when, t = items[0]
            rest = items[1:]
            if t == no_at:
                r = build(rest, yes_at, no_at)
                a = self.truth(v, not taken_when)
                return f"{par(a, P_AND)} && {par(r, P_AND)}", P_AND
            if t == yes_at:
                r = build(rest, yes_at, no_at)
                a = self.truth(v, taken_when)
                return f"{par(a, P_OR)} || {par(r, P_OR)}", P_OR
            raise Give("a condition of several groups")
        return build(chain, here, false), false

    def nested(self, i, end, out):
        """run a part with a list of statements of its own"""
        keep, self.out = self.out, out
        self.part_start = self.code[i] if i < len(self.code) else None
        try:
            return self.run(i, end)
        finally:
            self.out = keep

    def if_(self, cond, i, false, end, chain):
        limit = min(false, end) if false > self.code[i - 1] else end
        if false <= self.code[i - 1]:
            raise Give(f"a condition that goes back to +0x{4 * false:X}")
        slots, regs = dict(self.slots), dict(self.regs)
        then, other = [], []
        ends = self.same_end(end)
        if false in ends:
            false = end
        limit = min(false, end)
        exits = false == self.brk or false in self.cont or self.back(false) or false > end
        if exits and false > end or false == self.brk and end <= false:
            limit = end
        last = self.index_before(limit)
        skip = None
        if last is not None and (self.code[last] > self.code[i] or self.code[last] == self.code[i] and not self.words[self.code[last]] >> 26 == 4) if i < len(self.code) else False:
            k = self.code[last]
            x = self.words[k]
            if x >> 26 == 4 and x >> 16 & 0x3FF == 0 and self.target(k) > false and (self.target(k) in ends or not (self.target(k) == self.brk or self.target(k) in self.cont)) and false < end:
                skip = end if self.target(k) in ends else self.target(k)
                if skip != end and self.back(skip) and end < skip or self.returns(skip) and skip != end or skip > end:
                    skip = None
        if skip is not None:
            self.nested(i, self.code[last], then)
            a = self.slots
            r1 = self.regs
            self.slots, self.regs = dict(slots), dict(regs)
            self.nested(self.index_at(false), skip, other)
            b = self.slots
            done = self.index_at(skip)
        else:
            self.nested(i, limit, then)
            a, b = self.slots, slots
            done = self.index_at(limit)
        self.regs = dict(regs)
        # a value that depends on the condition
        changed = [o for o in set(a) | set(b) if a.get(o) is not b.get(o)]
        self.slots = dict(b)
        silent = not [o for o in then + other if not isinstance(o, Call)] and all(o.used or o.v is a.get(c) or o.v is b.get(c) for o in then + other for c in changed or [None])
        if silent and changed and all(o in a and o in b for o in changed):
            for o in changed:
                x, y = a[o], b[o]
                self.use(x), self.use(y)
                if getattr(x, "cast", False) and y.kind == "num" or getattr(y, "cast", False) and x.kind == "num":
                    self.slots[o] = x if y.kind == "num" else y   # dynamic_cast has the test for NULL in it
                    continue
                if x.kind == y.kind == "num" and {x.n, y.n} == {0, 1}:
                    if x.n == 1:
                        self.slots[o] = V("logic", BOOL, cond[0], cond[1], chain[0][0].seq)
                    else:
                        self.slots[o] = V("logic", BOOL, "!" + par(cond, P_UNARY), P_UNARY, chain[0][0].seq)
                else:
                    t = x.t if x.kind != "num" else y.t
                    c0 = chain[0][0]
                    if len(chain) == 1 and c0.kind == "cmp" and c0.op in ("<", ">=") and c0.b.kind == "num" and c0.b.n == 0 and any(
                            getattr(q, "inner", None) is not None and self.rv(q.inner) == self.rv(c0.a) for q in (x, y)):
                        self.slots[o] = next(q for q in (x, y) if getattr(q, "inner", None) is not None and self.rv(q.inner) == self.rv(c0.a))
                        continue                              # the way to turn an unsigned number into a float
                    self.slots[o] = V("text", t, f"{par(cond, P_OR)} ? {par(self.rv(x, y.t if x.kind == 'num' else None), P_COND)} : {par(self.rv(y, x.t if y.kind == 'num' else None), P_COND)}",
                                      P_COND, chain[0][0].seq)
            return done
        for o in changed:
            if o in a and o not in b:
                self.slots[o] = a[o]
        if "_ZGVZ" in cond[0]:                               # the first call builds the static variables
            for s in then:
                if isinstance(s, tuple) and s[0] == "static":
                    self.built[s[1]] = s[2]
                elif isinstance(s, tuple) and s[0] == "if":
                    self.built.update((x[1], x[2]) for x in s[2] if isinstance(x, tuple) and x[0] == "static")
            return done
        self.out.append(("if", cond[0], then, other, chain[0][0]))
        return done

    def index_at(self, k):
        while k not in self.index and k < len(self.words):
            k += 1
        return self.index.get(k, len(self.code))

    def index_before(self, k):
        """the last instruction with an effect in front of k"""
        j = self.index_at(k) - 1
        if j >= 1 and self.words[self.code[j]] == 0 and self.target(self.code[j - 1]) is not None:
            return j - 1
        return j if j >= 0 else None

    def returns(self, k):
        """does the code from k on only load the result out of a slot without a name?"""
        j = self.index_at(k)
        n = 0
        while j < len(self.code) and self.code[j] < self.end:
            q = self.code[j]
            x = self.words[q]
            n += 1
            if x == 0:
                j += 1
            elif x >> 26 == 4 and x >> 16 & 0x3FF == 0 and n < 8:
                j = self.index_at(self.target(q))
            elif x >> 26 in program.LOADS and x >> 21 & 31 == FP and self.variable(signed(x & 0xFFFF), q) is None:
                j += 1
            else:
                return False
        return True

    def go_back(self, t):
        if t < self.end:                                     # the common end loads the result out of its slot
            regs = dict(self.regs)
            j = self.index_at(t)
            while j < len(self.code) and self.code[j] < self.end:
                if self.target(self.code[j]) is None:
                    self.instruction(self.code[j], self.words[self.code[j]])
                j += 1
            self.return_()
            self.regs = regs
        else:
            self.return_()

    def return_(self):
        if self.result_slot is not None:
            return
        if self.ret == VOID or self.ctor or self.dtor:
            self.emit("return;")
            return
        if self.env.in_memory(self.ret):
            if not (self.out and isinstance(self.out[-1], str) and self.out[-1].startswith("return")):
                self.emit("return ??;")
            return
        v = self.regs.get(F0 if self.ret == FLOAT else V0)
        if v is None:
            self.emit("return ??;")
            self.unknown += 1
            return
        self.use(v)
        if self.ret[0] == "ref":
            self.emit(f"return {self.argument(v, self.ret, 0)};")
        else:
            self.emit(f"return {self.rv(v, self.ret)[0]};")

    def loop(self, h):
        """a loop that starts at instruction h"""
        j = self.heads[h]
        self.open.add(h)
        if self.ctor and self.line[h] == self.init_line:      # the compiler's own loop over a member that is an array
            return self.index_at(j + 2)
        x = self.words[j]
        always = x >> 26 == 4 and x >> 16 & 0x3FF == 0
        exit_ = j + 2
        keep = self.brk, self.cont
        i = self.index[h]
        body = []
        if not always:                                       # do ... while
            self.brk, self.cont = exit_, set(self.cont_of(h, j))
            c = next(iter(self.cont), None)
            if c is not None and all(self.words[q] >> 26 not in program.STORES or self.words[q] >> 21 & 31 == FP and self.variable(signed(self.words[q] & 0xFFFF), q) is None
                                     for q in self.code if c <= q < j) and not any(self.target(q) is not None for q in self.code if c <= q < j):
                self.nested(i, c, body)
                self.nested(self.index_at(c), j, body)
            else:
                self.nested(i, j, body)
            keep2, self.out = self.out, body
            v, yes = self.condition(j)
            self.use(v)
            self.out = keep2
            cond = self.truth(v, yes)
            self.out.append(("do", cond[0], body))
            self.brk, self.cont = keep
            return self.index_at(exit_)
        # while and for: the condition first
        m = i
        cond, start = None, i
        scan = self.scan_condition(i, exit_, j)
        if scan is not None:
            outer = self.out
            self.out = body
            keep3 = dict(self.regs), dict(self.slots)
            flags = [x[5] for x in self.vars]
            first = self.index_at(h)
            self.run(first, self.code[scan[0]])
            chain, at = [], scan[0]
            ok = not any(not isinstance(o, Call) for o in body)
            if ok:
                v, yes = self.condition(self.code[at])
                self.use(v)
                chain.append((v, yes, self.target(self.code[at])))
                for nxt in scan[1:]:
                    self.run(self.index.get(self.code[at] + 2, at + 2), self.code[nxt])
                    v, yes = self.condition(self.code[nxt])
                    self.use(v)
                    chain.append((v, yes, self.target(self.code[nxt])))
                    at = nxt
                ok = all(o.used for o in body if isinstance(o, Call)) and not any(not isinstance(o, Call) for o in body)
            self.out = outer
            if ok:
                inside = chain[-1][2] if chain[-1][2] != exit_ else self.code[self.index_at(self.code[at] + 2)]
                chain = [(v, not yes, exit_) if t == inside and n == len(chain) - 1 else (v, yes, t) for n, (v, yes, t) in enumerate(chain)]
                chain = [(v, yes, inside if t == inside else exit_) for v, yes, t in chain]
                cond, _f = self.join(chain, inside)
                start = self.index_at(inside)
            else:
                self.regs, self.slots = keep3
                for x, y in zip(self.vars, flags):
                    x[5] = y
                body = []
        body = []
        head_line = self.line[h]
        step = None
        records = [(o // 4, line) for o, line, _f in self.f.record.lines if h < o // 4 <= j and o // 4 >= self.code[start]]
        if records and "while" not in self.options:
            o, line = records[-1]
            jumps = [q for q in self.code if self.target(q) == o]
            if line == head_line or line <= min((ln for oo, ln in records[:-1]), default=line) and len(records) > 1 and line <= head_line:
                step = o
        self.brk, self.cont = exit_, {step if step is not None else h}
        if step is not None:
            self.nested(start, step, body)
            steps = []
            self.nested(self.index_at(step), j, steps)
            parts = self.flat(steps)
            if parts is None:
                body += steps
                self.out.append(("while", cond[0] if cond else "true", body))
            else:
                init = ""
                self.out.append(("for", init, cond[0] if cond else "", ", ".join(parts), body, head_line, h))
        else:
            self.nested(start, j, body)
            self.out.append(("while", cond[0] if cond else "true", body))
        self.brk, self.cont = keep
        return self.index_at(exit_)

    def flat(self, steps):
        out = []
        for s in steps:
            if isinstance(s, Call):
                if not s.used:
                    out.append(self.rv(s.v)[0])
            elif isinstance(s, str) and s.endswith(";"):
                out.append(s[:-1])
            else:
                return None
        return out

    def cont_of(self, h, j):
        records = [o // 4 for o, line, _f in self.f.record.lines if h < o // 4 <= j]
        return records[-1:]

    def scan_condition(self, i, exit_, j):
        """the conditional branches at a loop's head, when its condition stands there: up to `bnez x, body; b exit`"""
        out, first, direct = [], i, False
        while i < len(self.code) and self.code[i] < j:
            k = self.code[i]
            t = self.target(k)
            if direct and self.line[k] != self.line[self.code[first]]:
                return out
            if t is not None:
                x = self.words[k]
                if x >> 26 == 4 and x >> 16 & 0x3FF == 0:
                    if t == exit_ and out and self.target(self.code[out[-1]]) == self.code[self.index_at(k + 2)]:
                        return out
                    return None
                if t <= k:
                    return None
                if t == exit_ and self.line[k] == self.line[self.code[first]]:      # while (a && b): each one leaves the loop itself
                    out.append(i)
                    i = self.index.get(k + 2, i + 2)
                    direct = True
                    continue
                if direct:
                    return out
                out.append(i)
                i = self.index.get(k + 2, i + 2)
                continue
            i += 1
        return None

    def is_switch(self, k):
        """is the branch at k the first test of a switch?"""
        return self.switch_slot(k) is not None

    def goes_on(self, q):
        """behind `beq x, 1`: do the tests end in a jump to the default? `x == 1 || x == 2` ends in a bne"""
        goals = {self.target(q - 2)}
        for _ in range(80):
            y = self.words[q]
            op = y >> 26
            if op == 4 and y >> 16 & 0x3FF == 0:
                return goals != {q + 2}                       # `if (x == 1 || x == 2)` jumps just behind that
            if op == 4:
                goals.add(self.target(q))
            if op in (5, 17, 3) or op in program.STORES:
                return False
            if op in (1, 6, 7) or op == 4 and not y >> 16 & 31:
                return True
            q += 2 if op == 4 else 1
        return False

    def switch_slot(self, k):
        """(the slot of the switched value, the first instruction of the tests), or None"""
        x = self.words[k]
        op, rs, rt = x >> 26, x >> 21 & 31, x >> 16 & 31
        if op not in (4, 5, 1, 6, 7):
            return None
        load = next((j for j in range(k - 1, max(self.body, k - 5) - 1, -1) if self.words[j] >> 26 == 35 and self.words[j] >> 21 & 31 == FP), None)
        if load is None or any(self.target(j) is not None or self.words[j] >> 26 not in (0, 9, 10, 11, 13, 15) for j in range(load + 1, k)):
            return None
        off = signed(self.words[load] & 0xFFFF)
        table = next((q for q in range(k + 2, min(k + 14, len(self.words))) if q in self.tables), None)
        between = self.words[load + 1:k]
        if table is not None and any(y >> 26 == 11 for y in between):
            return off, load
        number = any(y >> 26 in (9, 13) and y >> 21 & 31 == 0 for y in between)
        if op == 4 and rt and rs and number and self.goes_on(k + 2):
            return off, load
        if self.variable(off, k) is None and any(self.words[q] >> 26 == 43 and self.words[q] >> 21 & 31 == FP and signed(self.words[q] & 0xFFFF) == off
                                                 for q in range(max(self.body, load - 3), load)):
            return (off, load) if self.tests_again(k + 2, off) else None
        if op == 4 and not rt and not between:                # case 0 of a variable: the next test is a beq with a number
            y = self.words[k + 2:k + 6]
            if len(y) == 4 and y[0] == self.words[load] and y[1] >> 26 == 9 and y[1] >> 21 & 31 == 0 and y[2] >> 26 == 4 and y[2] >> 16 & 31:
                return off, load
        return None

    def tests_again(self, k, off):
        """a switch goes on with another test of the same slot, or a jump to its default"""
        x = self.words[k]
        if self.target(k) is not None:
            return x >> 26 == 4 and x >> 16 & 0x3FF == 0 and self.slots.get(off) is not None and self.slots[off].kind != "new" and self.target(k) != self.brk
        if x >> 26 != 35 or x >> 21 & 31 != FP or signed(x & 0xFFFF) != off:
            return False
        r = x >> 16 & 31
        for q in range(k + 1, k + 5):
            y = self.words[q]
            if y >> 26 == 0 and y & 63 == 0 and y and y >> 16 & 31 == r:
                return True                                   # the number goes into a table of jumps
            if self.target(q) is not None:
                return y >> 21 & 31 == r or y >> 16 & 31 == r or self.words[q - 1] >> 26 in (10, 11) and self.words[q - 1] >> 21 & 31 == r
            if y and y >> 26 not in (9, 10, 11, 13, 15):
                return False
        return False

    def switch(self, i, end):
        off, start = self.switch_slot(self.code[i])
        if off in self.slots and self.slots[off].kind == "num" and self.variable(off, self.code[i]) is None:
            raise Give("a switch of a number")
        var = self.variable(off, self.code[i])
        value = self.var_value(var, self.code[i]) if var else self.slots[off]
        self.use(value)
        cases, default = collections.OrderedDict(), None
        seen, stack = set(), [(self.code[i], None, None)]
        first_target = len(self.words)
        k0 = self.code[i]
        # follow the tree of tests with a concrete number for each case
        numbers = set()
        tests, todo = set(), [k0]
        leaves = set()

        def follow(n):
            """where the tests send the value n"""
            regs, k, count = {0: 0}, start, 0
            while count < 400:
                count += 1
                x = self.words[k]
                op, rs, rt, rd, imm = x >> 26, x >> 21 & 31, x >> 16 & 31, x >> 11 & 31, signed(x & 0xFFFF)
                tests.add(k)
                if x == 0:
                    pass
                elif op == 35 and rs == FP:
                    if imm != off:
                        return k
                    regs[rt] = n
                elif op == 9:
                    if k in self.refs and rs not in regs:
                        regs[rt] = self.refs[k][0]
                    elif rs in regs:
                        regs[rt] = signed32(regs[rs] + imm) if not (k in self.refs) else self.refs[k][0]
                    else:
                        return k
                    if rs == 0:
                        numbers.update((imm, imm + 1, imm - 1))
                elif op == 15:
                    regs[rt] = signed32(imm << 16)
                elif op == 13 and rs in regs:
                    regs[rt] = regs[rs] | (x & 0xFFFF)
                    numbers.update((regs[rt], regs[rt] + 1, regs[rt] - 1))
                elif op in (10, 11) and rs in regs:
                    numbers.update((imm, imm + 1, imm - 1))
                    regs[rt] = int(regs[rs] < imm) if op == 10 else int(regs[rs] & 0xFFFFFFFF < imm & 0xFFFFFFFF)
                elif op == 0 and x & 63 in (42, 43) and rs in regs and rt in regs:
                    regs[rd] = int(regs[rs] < regs[rt]) if x & 63 == 42 else int(regs[rs] & 0xFFFFFFFF < regs[rt] & 0xFFFFFFFF)
                elif op == 0 and x & 63 in (33, 45) and rs in regs and rt in regs:
                    regs[rd] = signed32(regs[rs] + regs[rt])
                elif op == 0 and x & 63 == 0 and rt in regs:
                    regs[rd] = signed32(regs[rt] << (x >> 6 & 31))
                elif op == 35 and rs in regs and k > start:
                    b = self.orig.read((regs[rs] + imm) & 0xFFFFFFFF, 4)
                    if b is None:
                        return k
                    regs[rt], = struct.unpack("<i", b)
                    if not self.address <= regs[rt] < self.address + self.size:
                        return k
                elif op == 0 and x & 63 == 8 and rs in regs and rs != 31:
                    table = self.tables.get(k, [])
                    numbers.update(range(-1, 300) if len(table) > 40 else range(-40, 60 + len(table)))
                    return (regs[rs] - self.address) // 4
                elif op in (4, 5, 20, 21) and rs in regs and rt in regs:
                    taken = (regs[rs] == regs[rt]) == (op in (4, 20))
                    k = self.target(k) if taken else k + 2
                    if op == 4 and rs == rt == 0 and k not in tests and self.words[k] >> 26 != 35:
                        return k
                    continue
                elif op == 1 and rs in regs:
                    taken = (regs[rs] >= 0) == bool(rt & 1)
                    k = self.target(k) if taken else k + 2
                    continue
                elif op in (6, 7) and rs in regs:
                    taken = regs[rs] <= 0 if op == 6 else regs[rs] > 0
                    k = self.target(k) if taken else k + 2
                    continue
                else:
                    tests.discard(k)
                    return k
                k += 1
            raise Give("a switch that doesn't end")
        default = follow(0x7FFFFF01)
        done = set()
        while numbers - done:
            n = min(numbers - done)
            done.add(n)
            t = follow(n)
            if t != default:
                cases.setdefault(t, []).append(n)
        order = sorted(cases)
        if not order:
            raise Give("a switch without cases")
        # the end of the switch: where the jumps out of the bodies go
        last = max(order + [default])
        jumps = collections.Counter()
        for k in self.code:
            if order[0] <= k and self.words[k] >> 26 == 4 and self.words[k] >> 16 & 0x3FF == 0 and k not in tests:
                t = self.target(k)
                if t > last or t == last == default:
                    jumps[t] += 1
        inner = [t for t in jumps if t <= end or t == self.end]
        out = min((t for t in inner if t >= last), default=None)
        if out is None:
            out = default if default >= last else end
        if self.returns(out) and not self.back(out):          # every case returns a value
            self.brk_none = True
        starts = sorted(set(order) | ({default} if default < out else set()))
        t = value.t
        text = self.rv(value)[0]
        groups = []
        keep = self.brk
        self.brk = None if self.returns(out) and not self.back(out) else out
        regs, slots = dict(self.regs), dict(self.slots)
        for a, b in zip(starts, starts[1:] + [out]):
            labels = [self.rv(num(n), t)[0] if t[0] == "enum" or t == CHAR else str(n) for n in sorted(cases.get(a, []))]
            body = []
            self.regs, self.slots = dict(regs), dict(slots)
            self.nested(self.index_at(a), b, body)
            groups.append((labels, a == default, body))
        self.brk = keep
        self.regs = regs
        if groups and not groups[-1][2]:
            groups[-1][2].append("break;")
        self.out.append(("switch", text, groups))
        return self.index_at(out)

    # ---------------------------------------------------------------- the text

    def tidy(self, items):
        """statements as text lines, with their depth; the forms that belong together are joined"""
        out = []
        items = [x for x in items if not (isinstance(x, Call) and x.used)]
        n = 0
        while n < len(items):
            s = items[n]
            n += 1
            if isinstance(s, Call):
                out.append((0, self.rv(s.v)[0] + ";"))
            elif isinstance(s, str):
                out.append((0, s))
            elif s[0] == "static":
                pass
            elif s[0] == "decl":
                out.append((0, s[2]))
            elif s[0] == "assert":
                out.append((0, s[1]))
            elif s[0] in ("destroy", "free"):
                out.append((0, s[2] if s[0] == "destroy" else f"delete {self.rv(s[1])[0]};" if False else s[2]))
            elif s[0] == "if":
                out += self.if_text(s)
            elif s[0] == "do":
                out += [(0, "do"), (0, "{")] + self.deeper(self.tidy(s[2])) + [(0, f"}} while ({s[1]});")]
            elif s[0] == "while":
                out += [(0, f"while ({s[1]})"), (0, "{")] + self.deeper(self.tidy(s[2])) + [(0, "}")]
            elif s[0] == "for":
                init = ""
                if out and out[-1][0] == 0 and re.match(r"[^;{}]*[^=!<>]=[^=][^;]*;$", out[-1][1]) and s[3]:
                    var = re.match(r"(?:.*[ *&])?(\w+) = ", out[-1][1])
                    if var and re.search(r"\b" + var[1] + r"\b", s[2] + s[3]):
                        init = out.pop()[1][:-1]
                out += [(0, f"for ({init}; {s[2]}; {s[3]})"), (0, "{")] + self.deeper(self.tidy(s[4])) + [(0, "}")]
            elif s[0] == "switch":
                out += [(0, f"switch ({s[1]})"), (0, "{")]
                for labels, default, body in s[2]:
                    out += [(0, f"case {x}:") for x in labels] + ([(0, "default:")] if default else [])
                    lines = self.tidy(body)
                    if any(d == 0 and re.match(r"(?!return|break|delete|else|case)[\w:<>, *&]+ [*&]?\w+( = .*|\(.*\))?;$", x) for d, x in lines):
                        lines = [(0, "{")] + self.deeper(lines) + [(0, "}")]
                    out += self.deeper(lines)
                out.append((0, "}"))
        return out

    def deeper(self, lines):
        return [(d + 1, x) for d, x in lines]

    def if_text(self, s):
        _k, cond, then, other, first = s
        then_items = [x for x in then if not (isinstance(x, Call) and x.used)]
        other_items = [x for x in other if not (isinstance(x, Call) and x.used)]
        for side in (then_items, other_items):
            if len(side) == 1 and isinstance(side[0], tuple) and side[0][0] == "assert" and len(then_items) + len(other_items) == 1:
                return [(0, side[0][1])]
        # delete p: if (p != NULL) { p->~T(); operator delete(p); }, or the deleting destructor through the virtual table
        m = re.match(r"(.*) != NULL$", cond)
        if m and not other_items and then_items:
            texts = [x[1] for x in self.tidy(then_items)]
            p = m[1]
            if len(texts) == 1 and re.search(r"(->|\.)~\w+\(\);$|^operator delete\(", texts[0]):
                return [(0, f"delete {p};")]
            if len(texts) == 2 and "~" in texts[0] and texts[1].startswith("operator delete("):
                return [(0, f"delete {p};")]
            if len(texts) == 1 and texts[0].startswith("operator delete[]("):
                return [(0, f"delete[] {p};")]
        a, b = self.tidy(then_items), self.tidy(other_items)
        if not a and b:
            cond, a, b = f"!({cond})", b, []
        out = [(0, f"if ({cond})"), (0, "{")] + self.deeper(a) + [(0, "}")]
        if b:
            if len(other_items) == 1 and isinstance(other_items[0], tuple) and other_items[0][0] == "if" and b[0][1].startswith("if"):
                out += [(0, "else " + b[0][1])] + b[1:]
            else:
                out += [(0, "else"), (0, "{")] + self.deeper(b) + [(0, "}")]
        return out

    def text(self):
        self.regs, self.slots, self.out, self.over, self.built, self.copies = {}, {}, [], set(), {}, None
        self.lo = self.hi = self.flag = num(0)
        self.part_start = None
        self.brk, self.cont, self.open, self.last_call, self.returned = None, set(), set(), -1, False
        self.heads = {}
        for k in self.code:
            t = self.target(k)
            if t is not None and t <= k:
                self.heads[t] = max(k, self.heads.get(t, 0))
        lines = self.f.record.lines
        self.first = next((o // 4 for o, _l, _f in lines if o // 4 >= self.body), None) or self.after_parameters()
        self.init_line = None
        if self.ctor:
            self.init_line = next((line for o, line, _f in lines if o // 4 >= self.first), None)
            later = [line for o, line, _f in lines if o // 4 > self.first]
            if not later:
                self.init_line = -1 if "body" in self.options else self.init_line
        for v in self.f.record.params:
            if v.where == "register":
                t = self.env.node(self.f.unit, v.type)
                byref = t[0] == "class" and self.env.nontrivial(t)
                self.vars.append([("r", v.place if v.place < 32 else v.place + 68), v.name, ("ref", t) if byref else t, 0, self.size, True, "", v])
        n = 4
        if not self.ctor and not self.dtor and self.env.in_memory(self.ret):
            self.regs[n] = V("result", ("ptr", self.ret), "result")
        i = self.index_at(self.first)
        for k in range(self.body, self.first):                # the parameters go to their places; a hidden one to a slot without a name
            x = self.words[k]
            if x >> 26 == 43 and x >> 16 & 31 == 4 and self.regs.get(4) is not None and self.regs[4].kind == "result":
                self.slots[signed(x & 0xFFFF)] = self.regs[4]
        self.run(i, self.end)
        if not (self.ret == VOID or self.ctor or self.dtor) and not self.returned:
            self.return_()
        body = self.tidy(self.out)
        if body and body[-1][1] == "return;":
            body.pop()
        # what is declared without a value stands at the start of its block
        missing = [v for v in self.vars if not v[5]]
        missing.sort(key=lambda v: (v[3], v[0] if isinstance(v[0], int) else 0))
        for a, s in sorted(self.statics.items(), reverse=True):
            decl = f"static {self.w.spell(self.f.unit, s.type, s.name)}"
            if s.name in self.built:
                body.insert(0, (0, decl + (f"({self.built[s.name]});" if self.built[s.name] else ";")))
            else:
                value = first_value(self.orig, self.env, self.env.node(self.f.unit, s.type), a)
                body.insert(0, (0, decl + (f" = {value};" if value else ";")))
        for v in reversed(missing):
            at = next((n for n, (_d, x) in enumerate(body) if re.search(r"\b" + re.escape(v[1]) + r"\b", x)), None)
            if isinstance(v[0], int):                         # its place in the frame shows what was declared behind it
                later = [z[6] for z in self.vars if z[5] and isinstance(z[0], int) and z[0] > v[0] and v[3] <= z[3] and z[4] <= v[4]]
                other = next((n for n, (_d, x) in enumerate(body) if any(x.startswith((z + " = ", z + ";", z + "(")) or x.startswith("for (" + z + " = ") for z in later)), None)
                at = min((q for q in (at, other) if q is not None), default=None)
            if at is None:
                body.insert(0, (0, v[6] + ";"))
            else:
                d = body[at][0]
                while at > 0 and (body[at][1] == "{" or body[at][0] > d or body[at - 1][1].startswith(("case ", "default:")) and False):
                    at -= 1
                body.insert(at, (body[at][0], v[6] + ";"))
        head = self.head()
        text = [head] + ([f"    : {', '.join(self.inits)}"] if self.inits else []) + ["{"] + ["    " * (d + 1) + x for d, x in body] + ["}"]
        ns = self.namespace()
        return ns, [names.inside(ns, x) if ns and "ASSERT(" not in x else x for x in text]

    def after_parameters(self):
        """a function on one line: its code starts where the parameters are stored"""
        k, moved = self.body, set()
        while k < self.end:
            x = self.words[k]
            op, rs, rt, rd = x >> 26, x >> 21 & 31, x >> 16 & 31, x >> 11 & 31
            if op in (40, 41, 43, 63) and rs == FP and (4 <= rt < 12 or rt in moved) or op in (57, 61) and rs == FP and 12 <= rt < 20:
                k += 1
            elif op == 0 and x & 63 in (45, 33, 37) and rt == 0 and 4 <= rs < 12 and self.words[k + 1] >> 26 in (40, 41) and self.words[k + 1] >> 16 & 31 == rd:
                moved.add(rd)
                k += 1
            else:
                break
        return k

    def namespace(self):
        bits = names.split_top(self.scope, "::") if self.scope else []
        while bits and ("::".join(bits) in self.w.classes or "::".join(bits) in GLOBALS.classes):
            bits.pop()
        return "::".join(bits)

    def head(self):
        f = self.f
        own = [p for p in f.record.params if p.name != "this"]
        texts = [self.w.spell(f.unit, p.type, p.name) for p in own]
        if self.params and len(self.params) == len(own):      # the records don't say what a pointer to a function takes, the mangled name does
            texts = [names.declare(q, p.name) if "(*)" in q else x for q, p, x in zip(self.params, own, texts)]
        inside = ", ".join(texts + (["..."] if f.name in VARIADIC else []))
        scope = names.short(self.scope) + "::" if self.scope else ""
        line = f"{scope}{self.last}({inside})" + (" const" if self.const else "")
        if not (self.ctor or self.dtor):
            m = re.match(r"operator (.*)", self.last)
            line = self.w.spell(f.unit, f.record.ret, line) if not m or m[1].startswith(("new", "delete")) else line
        return ("static " if f.record.static else "") + ("inline " if f.kind == "inline" else "") + line


def params_open(text):
    return (names.parts(text)[2] or [""])[-1] == "..."


def signed32(n):
    n &= 0xFFFFFFFF
    return n - (1 << 32) if n >> 31 else n


VARIADIC = {"zoePrintf", "printf", "sprintf", "scePrintf"}
LIBRARY = {}


class Globals:
    """variables by address, and the functions and classes that have no record"""

    def __init__(self, orig, w, env):
        self.types, self.functions, self.classes = {}, set(), set()
        for i, u in enumerate(w.units):
            for v in u.variables:
                a = w.address.get(v.name) if v.where == "global" else v.place
                if a and not v.name.startswith("_ZT"):
                    self.types.setdefault(a, (env.node(i, v.type), names.short(names.plain(w.text.get(v.name, v.name)))))
            for f in u.funcs:
                for v in Draft.all_vars(None, f.block) if False else all_vars(f.block):
                    if v.where == "function":
                        self.types.setdefault(v.place, (env.node(i, v.type), v.name))
        for c in w.classes.values():                         # static members
            for m in c.record.fields:
                if m.offset is None and m.bits in w.address:
                    self.types.setdefault(w.address[m.bits], (env.node(c.unit, m.type), names.short(c.name) + "::" + m.name))
        self.starts = sorted(self.types)
        self.sizes = {a: env.size(t[0]) for a, t in self.types.items()}
        for a, z, n, func, _g in w.symbols:
            if func:
                self.functions.add(n)
        for header in ("library.h", "engine.h"):
            with open(os.path.join(names.ROOT, "include", header), encoding="utf-8") as f:
                text = re.sub(r"//[^\n]*", "", f.read())
            self.read_library(text, w, env)
        for x in w.simple.values():
            for n in x:
                last = names.split_top(n, "::")[-1]
                if any(names.parts(t)[1] in (last, "~" + last) and names.parts(t)[0] == n for t in ()) or f"class {last}" in text or n in ("glScene::Resource",):
                    self.classes.add(n)

    def around(self, a, unit):
        """the start of the variable that has the address in it"""
        k = bisect.bisect_right(self.starts, a) - 1
        s = self.starts[k] if k >= 0 else None
        return s if s is not None and s <= a < s + max(1, self.sizes[s]) else None

    def read_library(self, text, w, env):
        """return types out of the hand-made header"""
        stack = []
        by_plain = collections.defaultdict(list)
        for a, z, n, func, _g in w.symbols:
            if func:
                by_plain[names.short(names.plain(w.text.get(n, n)))].append(n)
        for line in text.split("\n"):
            m = re.match(r"\s*(namespace|class|struct) (\w+)[^;]*$", line)
            if m:
                stack.append(m[2])
                continue
            if line.startswith('extern "C"'):
                stack.append("")
                continue
            if line.startswith("}") and stack:
                stack.pop()
                continue
            m = re.match(r"\s*(?:static |virtual )?(.*?[\s*&])(\w+)\((.*)\)( const| throw\(\))*;", line)
            if m:
                full = "::".join([s for s in stack if s] + [m[2]])
                scope = "::".join(s for s in stack if s)
                ret = self.qualify(m[1].strip(), scope, w, env)
                params = [env.text(re.sub(r"\b\w+$", "", p.strip()).strip() if re.search(r"[\s*&]\w+$", p.strip()) and not p.strip() in ("unsigned int",) else p.strip())
                          for p in names.split_top(m[3], ",") if p.strip() and p.strip() != "..."] if full.find("::") < 0 else None
                for n in by_plain.get(full, []):
                    kinds = [env.text(p) for p in names.parts(w.text[n])[2] or []] if n.startswith("_Z") else [("ptr", t[2]) if t[0] == "array" else t for t in params or []]
                    this = env.text(scope) if scope and scope in [names.short(names.parts(w.text.get(n, n))[0])] and re.search(r"(class|struct) " + stack[-1] + r"\b", text) and not line.strip().startswith("static") else None
                    LIBRARY[n] = ret, kinds, this

    def qualify(self, t, scope, w, env):
        base = re.sub(r"^const |[ *&]+$", "", t)
        if scope and "::" not in base and base in w.simple:
            for full in w.simple[base]:
                if full.startswith(scope.split("::")[0] + "::"):
                    t = t.replace(base, full)
                    break
        return env.text(t)


def all_vars(b):
    out = list(b.vars)
    for c in b.blocks:
        out += all_vars(c)
    return out


def first_value(orig, env, t, a, depth=0):
    """what a variable holds at the start, as an initialiser; None when it is zero or unknown"""
    if orig.zeroed(a) and not depth:
        return None
    k, n = t[0], env.size(t)
    b = orig.read(a, n) or bytes(n)
    if k == "array":
        if t[2] == CHAR and b"\0" in b:
            return '"' + b.split(b"\0")[0].decode("latin-1").replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'
        if t[1] > 4096 or t[2][0] == "class" and first_value(orig, env, t[2], a, 1) is None:
            return None
        return "{ " + ", ".join(first_value(orig, env, t[2], a + j * env.size(t[2]), 1) or "0" for j in range(t[1])) + " }"
    if k == "prim":
        if t == FLOAT:
            return number_text(struct.unpack("<I", b)[0])
        if t == DOUBLE:
            return repr(struct.unpack("<d", b)[0])
        if t == BOOL:
            return "true" if b[0] else "false"
        v = int.from_bytes(b, "little", signed="unsigned" not in t[1] and t[1] != "char")
        return f"0x{v:08X}" if t == UINT and v > 0xFFFFFF else str(v)
    if k == "enum":
        v = int.from_bytes(b, "little", signed=True)
        scope = "::".join(names.split_top(t[1], "::")[:-1])
        return next(((scope + "::" if scope else "") + x for x, y in env.enum_names.get(t[1], ()) if y == v), f"({t[1]}) {v}")
    if k == "ptr":
        p, = struct.unpack("<I", b)
        if not p:
            return "NULL"
        s = orig.string(p) if t[1] == CHAR else None
        if s is not None:
            return '"' + s.decode("latin-1").replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'
        return "&" + names.short(names.plain(env.w.text.get(orig.name(p), orig.name(p))))
    rec, unit = env.record(t)
    if rec is not None and not rec.bases and rec.vptr is None and not any("ctor" in m.name and names.parts(env.w.text.get(m.mangled, ""))[2] == [] for m in rec.methods):
        return "{ " + ", ".join(first_value(orig, env, env.node(unit, f.type), a + f.offset // 8, 1) or "0" for f in rec.fields if f.offset is not None) + " }"
    return None


GLOBALS = None
PROTOTYPES = {}
_ready = None


def ready():
    global GLOBALS, _ready
    if _ready is None:
        sys.setrecursionlimit(5000)
        orig, w = compare.load(), world.load()
        env = Env(w)
        GLOBALS = Globals(orig, w, env)
        with open(os.path.join(names.ROOT, "config", "fixes.json"), encoding="utf-8") as f:
            fixes = json.load(f)
        env.bare(fixes["members"], fixes["sizes"])
        _ready = orig, w, env
        PROTOTYPES.update((r["name"], r["prototype"]) for r in orig.rows)
    return _ready


def draft(f, options=()):
    """(namespace, lines, None or what went wrong)"""
    orig, w, env = ready()
    d = Draft(orig, w, env, f, options)
    try:
        ns, lines = d.text()
        return ns, lines, f"{sum(x.count('??') for x in lines)} places are open" if any("??" in x for x in lines) else None
    except (Give, KeyError, IndexError, AttributeError, TypeError, ValueError, RecursionError, struct.error) as e:
        ns = d.namespace()
        head = [names.inside(ns, d.head()) if ns else d.head(), "{", f"    // ?? the draft gave up: {type(e).__name__ if not isinstance(e, Give) else ''} {e}".rstrip()]
        return ns, head + ["}"], f"{type(e).__name__}: {e}"


def common():
    """the names in include/constants.h and in the header of the engine that it includes"""
    global _common
    if _common is None:
        text = ""
        for path in (os.path.join(names.ROOT, "include", "constants.h"), os.path.join(names.ROOT, "engine", "include", "ZoeSoundConstants.h")):
            if os.path.exists(path):
                text += open(path, encoding="utf-8").read()
        _common, ns = set(), []
        for line in text.split("\n"):
            m = re.match(r"namespace (\w+)$", line)
            if m:
                ns.append(m[1])
            elif line == "}" and ns:
                ns.pop()
            m = re.match(r"static [^=]*?(\w+)(?:\[\d+\])* =", line)
            if m:
                _common.add("::".join(ns + [m[1]]))
    return _common


_common = None


def whole_file(file):
    """the draft of a file: its variables with their first values, and every function whose draft compiles (tools/drafts.py has tried them)"""
    import csv
    import constants
    import drafts
    orig, w, env = ready()
    with open(os.path.join(names.ROOT, "build", "drafts", "results.csv"), encoding="utf-8", newline="") as f:
        state = {r["name"]: r["state"] for r in csv.DictReader(f)}
    text = [f"// {file.split('/')[-1]} -- draft", "", '#include "game.h"' if not file.endswith(".c") else '#include "base.h"', ""]
    header = file.endswith(".h")
    mine = [r for r in orig.rows if (r["header"] == file if header else r["file"] == file and not r["header"]) and r["kind"] != "generated"]
    built = {}
    for f in w.functions:                                    # what the program runs at its start: constructors of the variables
        if f.name.startswith("_Z41__static_init") and w.units[f.unit].file == file:
            _ns, lines, _why = draft(f)
            for x in lines:
                m = re.match(r"\s*\?\? (.+) at &?([\w:]+)\((.*)\);", x)
                if m:
                    built[m[2].split("::")[-1]] = m[3]
    blocks = []                                               # (namespace, lines)
    for i, u in enumerate(w.units):
        if u.file != file or header:
            continue
        rows, seen = [], set()
        for v in u.variables:
            if v.name.startswith(("_ZT", "__ti", "_ZGV")) or v.name == "__ioinit" or v.where == "function" or v.name in seen:
                continue
            seen.add(v.name)
            if v.where == "file" and names.plain(w.text.get(v.name, v.name)) in common():
                continue
            a = w.address.get(v.name) if v.where == "global" else v.place
            plain = names.plain(w.text.get(v.name, v.name))
            scope, name = names.parts(plain)[:2]
            if "<" in scope or scope.startswith("std"):
                continue
            t = env.node(i, v.type)
            member = scope in w.classes
            decl = w.spell(i, v.type, names.short(plain) if member else name)
            if "[0]" in decl and w.size.get(v.name) and t[0] == "array":
                t = ("array", w.size[v.name] // max(1, env.size(t[2])), t[2])
                decl = decl.replace("[0]", f"[{t[1]}]", 1)
            if member and t[0] == "prim" and t not in (FLOAT, DOUBLE) and decl.startswith("const "):
                first = ""                                    # the class has the value
            elif name in built:
                first = f"({built[name]})" if built[name] else ""
            else:
                value = first_value(orig, env, t, a) if a and env.size(t) < 20000 else None
                first = f" = {value}" if value is not None else ""
                if value is None and env.size(t) >= 20000 and not orig.zeroed(a):
                    rows.append((a or 0, "", f"// ?? {names.short(plain)}: {env.size(t)} bytes at 0x{a or 0:X} are still to be taken out of the executable"))
                    continue
            if "const " in decl and not first and not member:
                first = " = 0" if t[0] in ("prim", "enum") else first
            rows.append((a or 0, scope if not member else "::".join(scope.split("::")[:-1]), ("static " if v.where == "file" else "") + decl + first + ";"))
        for _a, scope, line in sorted(rows):
            blocks.append((scope, constants.wrap(names.inside(scope, line) if scope else line)))
        for f in w.functions:
            if f.unit == i and f.record.static and f.kind == "function" and not (f.record.params and f.record.params[0].name == "this"):
                scope, last, _p, _c = names.parts(w.text.get(f.name, f.name))
                own = Draft(orig, w, env, f)
                line = (names.inside(scope, own.head()) if scope else own.head()) + ";"
                if state.get(f.name) not in ("match", "differs"):
                    line = line.replace("static ", "", 1) + "   // ?? static, and not written yet"
                blocks.append((scope, [line]))
    for r in sorted(mine, key=lambda r: (int(r["line"]), int(r["address"], 16))):
        if state.get(r["name"]) not in ("match", "differs"):
            continue
        with open(os.path.join(names.ROOT, "build", "drafts", file, r["name"][:150] + ".cpp"), encoding="utf-8") as f:
            lines = f.read().split("\n")[1:]
        ns = []
        while lines and lines[0].startswith("namespace "):
            ns.append(lines[0].split()[1])
            lines = lines[2:]
        lines = [x for x in lines if x or True]
        while lines and not lines[-1]:
            lines.pop()
        lines = lines[:len(lines) - len(ns)]
        plain = names.plain(w.text.get(r["name"], r["name"]))
        ns = "::".join(ns)
        title = plain[len(ns) + 2:] if ns and plain.startswith(ns + "::") else plain
        blocks.append((ns, ["/*", "================", title, "================", "*/"] + lines, 1))
    k = 0
    while k < len(blocks):
        ns, body = blocks[k][0], []
        while k < len(blocks) and blocks[k][0] == ns:
            if body and (len(blocks[k]) > 2 or len(blocks[k - 1]) > 2):
                body.append("")
            body += blocks[k][1]
            k += 1
        text += drafts.within(ns, body) + [""]
    return "\n".join(text)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace", newline="\n")
    import show
    orig, w, env = ready()
    for a in sys.argv[1:]:
        if a.endswith((".cpp", ".c", ".h")):
            print(whole_file(a), end="")
            continue
        rows = show.find(orig, w, a)
        for r in rows:
            kept = os.path.join(names.ROOT, "build", "drafts", r["header"] or r["file"], r["name"][:150] + ".cpp")
            if os.path.exists(kept) and "DRAFT" not in os.environ:      # the best of the ways that drafts.py has tried
                with open(kept, encoding="utf-8") as f:
                    print(f.read())
                continue
            ns, lines, why = draft(show.record(w, r["name"]), os.environ.get("DRAFT", "").split())
            print("\n".join(lines) + "\n")
