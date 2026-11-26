#!/usr/bin/env python3
"""ifjvm.py - minimal IFJcode26 interpreter for the compiler test suite.

Usage: ifjvm.py CODE_FILE < program_input
Prints the program output to stdout and exits with the IFJcode26 exit code.
Supports the instructions that codegen.c emits (stack and frame instructions).
Runtime errors use the standard interpreter codes (52-58)."""
import re
import sys


class VMExit(Exception):
    def __init__(self, code):
        self.code = code


UNDEF = object()


def parse_sym(tok):
    if tok.startswith(("GF@", "LF@", "TF@")):
        return ("var", tok)
    t, _, v = tok.partition("@")
    if t == "int":
        return ("c", int(v, 0) if not v.lstrip("+-").isdigit() else int(v))
    if t == "float":
        return ("c", float.fromhex(v) if "p" in v.lower() else float(v))
    if t == "bool":
        return ("c", v == "true")
    if t == "nil":
        return ("c", None)
    if t == "string":
        return ("c", re.sub(r"\\(\d{3})", lambda m: chr(int(m.group(1))), v))
    raise VMExit(32)


def ty(v):
    if v is None:
        return "nil"
    if isinstance(v, bool):
        return "bool"
    if isinstance(v, int):
        return "int"
    if isinstance(v, float):
        return "float"
    return "string"


def run(code, stdin_text, out):
    lines = [l for l in code.split("\n") if l.strip()]
    if not lines or lines[0].strip() != ".IFJcode26":
        raise VMExit(32)
    prog, labels = [], {}
    for l in lines[1:]:
        p = l.split(" ", 1)
        args = p[1].split(" ") if len(p) > 1 else []
        if p[0] == "LABEL":
            if args[0] in labels:
                raise VMExit(52)
            labels[args[0]] = len(prog)
        else:
            prog.append((p[0], args))
    GF, LFs, ds, calls = {}, [], [], []
    tf = [None]
    inp = iter(stdin_text.split("\n")[:-1] if stdin_text.endswith("\n")
               else (stdin_text.split("\n") if stdin_text else []))

    def frame(name):
        if name == "GF":
            return GF
        if name == "LF":
            if not LFs:
                raise VMExit(55)
            return LFs[-1]
        if tf[0] is None:
            raise VMExit(55)
        return tf[0]

    def getv(tok, init=True):
        fr, _, n = tok.partition("@")
        f = frame(fr)
        if n not in f:
            raise VMExit(54)
        if init and f[n] is UNDEF:
            raise VMExit(56)
        return f[n]

    def setv(tok, v):
        fr, _, n = tok.partition("@")
        f = frame(fr)
        if n not in f:
            raise VMExit(54)
        f[n] = v

    def val(tok):
        k, v = parse_sym(tok)
        return getv(v) if k == "var" else v

    def pop():
        if not ds:
            raise VMExit(56)
        return ds.pop()

    def arith(a, b, f):
        if ty(a) != ty(b) or ty(a) not in ("int", "float"):
            raise VMExit(53)
        return f(a, b)

    def cmp(a, b, f, eq=False):
        ta, tb = ty(a), ty(b)
        if eq:
            if ta != tb and "nil" not in (ta, tb):
                raise VMExit(53)
        elif ta != tb or ta == "nil":
            raise VMExit(53)
        return f(a, b)

    def idiv(a, b):
        if ty(a) != "int" or ty(b) != "int":
            raise VMExit(53)
        if b == 0:
            raise VMExit(57)
        q = abs(a) // abs(b)
        return q if (a < 0) == (b < 0) else -q

    def fdiv(a, b):
        if ty(a) != "float" or ty(b) != "float":
            raise VMExit(53)
        if b == 0:
            raise VMExit(57)
        return a / b

    ops2 = {"ADD": lambda p, q: p + q, "SUB": lambda p, q: p - q,
            "MUL": lambda p, q: p * q}
    pc, steps = 0, 0
    while pc < len(prog):
        steps += 1
        if steps > 5_000_000:
            raise VMExit(124)
        op, a = prog[pc]
        pc += 1
        if op == "DEFVAR":
            fr, _, n = a[0].partition("@")
            f = frame(fr)
            if n in f:
                raise VMExit(52)
            f[n] = UNDEF
        elif op == "MOVE":
            setv(a[0], val(a[1]))
        elif op == "CREATEFRAME":
            tf[0] = {}
        elif op == "PUSHFRAME":
            if tf[0] is None:
                raise VMExit(55)
            LFs.append(tf[0])
            tf[0] = None
        elif op == "POPFRAME":
            if not LFs:
                raise VMExit(55)
            tf[0] = LFs.pop()
        elif op == "JUMP":
            pc = labels[a[0]]
        elif op in ("JUMPIFEQ", "JUMPIFNEQ"):
            r = cmp(val(a[1]), val(a[2]), lambda p, q: p == q, True)
            if (op == "JUMPIFEQ") == r:
                pc = labels[a[0]]
        elif op in ("JUMPIFEQS", "JUMPIFNEQS"):
            y, x = pop(), pop()
            r = cmp(x, y, lambda p, q: p == q, True)
            if (op == "JUMPIFEQS") == r:
                pc = labels[a[0]]
        elif op == "CALL":
            calls.append(pc)
            pc = labels[a[0]]
        elif op == "RETURN":
            if not calls:
                raise VMExit(56)
            pc = calls.pop()
        elif op == "PUSHS":
            ds.append(val(a[0]))
        elif op == "POPS":
            setv(a[0], pop())
        elif op == "CLEARS":
            ds.clear()
        elif op in ("ADDS", "SUBS", "MULS"):
            y, x = pop(), pop()
            ds.append(arith(x, y, ops2[op[:-1]]))
        elif op == "DIVS":
            y, x = pop(), pop()
            ds.append(fdiv(x, y))
        elif op == "IDIVS":
            y, x = pop(), pop()
            ds.append(idiv(x, y))
        elif op == "LTS":
            y, x = pop(), pop()
            ds.append(cmp(x, y, lambda p, q: p < q))
        elif op == "GTS":
            y, x = pop(), pop()
            ds.append(cmp(x, y, lambda p, q: p > q))
        elif op == "EQS":
            y, x = pop(), pop()
            ds.append(cmp(x, y, lambda p, q: p == q, True))
        elif op in ("ANDS", "ORS"):
            y, x = pop(), pop()
            if ty(x) != "bool" or ty(y) != "bool":
                raise VMExit(53)
            ds.append((x and y) if op == "ANDS" else (x or y))
        elif op == "NOTS":
            x = pop()
            if ty(x) != "bool":
                raise VMExit(53)
            ds.append(not x)
        elif op == "INT2FLOATS":
            x = pop()
            if ty(x) != "int":
                raise VMExit(53)
            ds.append(float(x))
        elif op == "FLOAT2INTS":
            x = pop()
            if ty(x) != "float":
                raise VMExit(53)
            ds.append(int(x))
        elif op in ops2:
            setv(a[0], arith(val(a[1]), val(a[2]), ops2[op]))
        elif op == "IDIV":
            setv(a[0], idiv(val(a[1]), val(a[2])))
        elif op == "LT":
            setv(a[0], cmp(val(a[1]), val(a[2]), lambda p, q: p < q))
        elif op == "GT":
            setv(a[0], cmp(val(a[1]), val(a[2]), lambda p, q: p > q))
        elif op == "EQ":
            setv(a[0], cmp(val(a[1]), val(a[2]), lambda p, q: p == q, True))
        elif op == "TYPE":
            k, v = parse_sym(a[1])
            x = getv(v, init=False) if k == "var" else v
            setv(a[0], "" if x is UNDEF else ty(x))
        elif op == "WRITE":
            v = val(a[0])
            if v is None:
                out.append("")
            elif isinstance(v, bool):
                out.append("true" if v else "false")
            elif isinstance(v, float):
                out.append(v.hex())
            else:
                out.append(str(v))
        elif op == "READ":
            line = next(inp, None)
            v = None
            if line is not None:
                try:
                    if a[1] == "int":
                        v = int(line.strip())
                    elif a[1] == "float":
                        v = float(line.strip())
                    elif a[1] == "bool":
                        v = line.strip().lower() == "true"
                    else:
                        v = line
                except ValueError:
                    v = None
            setv(a[0], v)
        elif op == "STRLEN":
            s = val(a[1])
            if ty(s) != "string":
                raise VMExit(53)
            setv(a[0], len(s))
        elif op in ("GETCHAR", "STRI2INT"):
            s, i = val(a[1]), val(a[2])
            if ty(s) != "string" or ty(i) != "int":
                raise VMExit(53)
            if not 0 <= i < len(s):
                raise VMExit(58)
            setv(a[0], s[i] if op == "GETCHAR" else ord(s[i]))
        elif op == "CONCAT":
            x, y = val(a[1]), val(a[2])
            if ty(x) != "string" or ty(y) != "string":
                raise VMExit(53)
            setv(a[0], x + y)
        elif op == "INT2CHAR":
            x = val(a[1])
            if ty(x) != "int":
                raise VMExit(53)
            setv(a[0], chr(x))
        elif op == "INT2STR":
            setv(a[0], str(val(a[1])))
        elif op == "FLOAT2STR":
            setv(a[0], repr(val(a[1])))
        elif op == "EXIT":
            raise VMExit(val(a[0]))
        else:
            raise VMExit(32)


def main():
    if len(sys.argv) != 2:
        sys.stderr.write("usage: ifjvm.py CODE_FILE < input\n")
        return 99
    code = open(sys.argv[1]).read()
    out = []
    rc = 0
    try:
        run(code, sys.stdin.read(), out)
    except VMExit as e:
        rc = e.code
    sys.stdout.write("".join(out))
    return rc


if __name__ == "__main__":
    sys.exit(main())
