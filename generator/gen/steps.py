"""Etapes du calcul : ecritures par inconnue (steps_data.py ou generees ici) et verification numerique.

Les memes regles que steps_line2() en C (main.c) :
- mot = lettres, chiffres, _ % ' (commence par une lettre) ; un mot suivi de "(" est une fonction ;
- "x" entoure d'espaces est le signe multiplie ;
- un mot egal au symbole d'une case est remplace par sa valeur (entre parentheses si negative) ;
  pour la case "cos", le " phi" qui suit part avec la valeur.
"""
import math, re
import steps_data

KNOWN_K = [  # (valeur, facteurs constants)
    (1.0, []), (2.0, [("2", 1)]), (3.0, [("3", 1)]), (4.0, [("4", 1)]), (60.0, [("60", 1)]), (100.0, [("100", 1)]),
    (360.0, [("360", 1)]), (1000.0, [("1000", 1)]), (9.81, [("9.81", 1)]),
    (0.5, [("2", -1)]), (0.25, [("4", -1)]), (1 / 3, [("3", -1)]), (1 / 60, [("60", -1)]), (1.5, [("3", 1), ("2", -1)]),
    (math.sqrt(3), [("rac(3)", 1)]), (1 / math.sqrt(3), [("rac(3)", -1)]), (math.sqrt(2), [("rac(2)", 1)]),
    (1 / math.sqrt(2), [("rac(2)", -1)]), (1 / (2 * math.sqrt(2)), [("2", -1), ("rac(2)", -1)]),
    (2 * math.pi, [("2", 1), ("pi", 1)]), (1 / (2 * math.pi), [("2", -1), ("pi", -1)]),
    (2 * math.pi / 60, [("2", 1), ("pi", 1), ("60", -1)]), (math.pi / 4, [("pi", 1), ("4", -1)]),
    (math.sqrt(2) / math.pi, [("rac(2)", 1), ("pi", -1)]), (2 * math.sqrt(2) / math.pi, [("2", 1), ("rac(2)", 1), ("pi", -1)]),
    (3 * math.sqrt(2) / math.pi, [("3", 1), ("rac(2)", 1), ("pi", -1)]),
    (3 * math.sqrt(6) / (2 * math.pi), [("3", 1), ("rac(6)", 1), ("2", -1), ("pi", -1)]),
    (math.sqrt(2 / 3), [("rac(2/3)", 1)]),
]
FUNCS = {"rac": "sqrt", "exp": "exp", "ln": "log", "log": "log10", "sin": "sind", "cos": "cosd", "tan": "tand",
         "arcsin": "asind", "arccos": "acosd", "arctan": "atand"}
NS = {"sqrt": math.sqrt, "exp": math.exp, "log": math.log, "log10": math.log10, "pi": math.pi,
      "sind": lambda d: math.sin(math.radians(d)), "cosd": lambda d: math.cos(math.radians(d)),
      "tand": lambda d: math.tan(math.radians(d)), "asind": lambda s: math.degrees(math.asin(s)),
      "acosd": lambda c: math.degrees(math.acos(c)), "atand": lambda t: math.degrees(math.atan(t))}


def dig(c):
    return c in "0123456789"


def is_w(c):
    return c.isascii() and (c.isalpha() or dig(c) or c in "_%'")


def tokens(s):
    """liste de (genre, texte) : num, word, func, op ('x' compris), sp, other"""
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if dig(c):
            j = i
            while j < len(s) and (dig(s[j]) or s[j] == "."):
                j += 1
            if j < len(s) and s[j] == "e" and j + 1 < len(s) and (dig(s[j + 1]) or s[j + 1] == "-"):
                j += 2
                while j < len(s) and dig(s[j]):
                    j += 1
            out.append(("num", s[i:j]))
            i = j
        elif is_w(c):
            j = i
            while j < len(s) and is_w(s[j]):
                j += 1
            w = s[i:j]
            if j < len(s) and s[j] == "(":
                out.append(("func", w))
            elif w == "x" and i > 0 and s[i - 1] == " " and j < len(s) and s[j] == " ":
                out.append(("op", "x"))
            else:
                out.append(("word", w))
            i = j
        elif c == " ":
            out.append(("sp", c))
            i += 1
        else:
            out.append(("other", c))
            i += 1
    return out


def fmt(v):
    """comme fmt() en C : 5 chiffres utiles"""
    if v != v or abs(v) > 3e38:
        return "Err"
    if v == 0:
        return "0"
    neg = v < 0
    v = abs(v)
    e = 0
    while v >= 10.0:
        v /= 10.0
        e += 1
    while v < 1.0:
        v *= 10.0
        e -= 1
    r = int(v * 10000.0 + 0.5)
    if r >= 100000:
        r, e = 10000, e + 1
    d = "%05d" % r
    nd = 5
    while nd > 1 and d[nd - 1] == "0":
        nd -= 1
    o = "-" if neg else ""
    if -3 <= e <= 5:
        if e < 0:
            o += "0." + "0" * (-e - 1) + d[:nd]
        else:
            o += "".join(d[i] if i < 5 else "0" for i in range(e + 1))
            if nd > e + 1:
                o += "." + d[e + 1:nd]
    else:
        o += d[0] + ("." + d[1:nd] if nd > 1 else "") + "e" + str(e)
    return o


def substitute(rhs, syms, u, vals, exact=False):
    """ligne 2 : les symboles des cases remplaces par leur valeur (exact : valeurs completes, pour la verif)"""
    tk = tokens(rhs)
    out, i = [], 0
    while i < len(tk):
        k, t = tk[i]
        if k == "word" and t in syms and syms.index(t) != u:
            v = vals[syms.index(t)]
            s = repr(float(v)) if exact else fmt(v)
            out.append("(" + s + ")" if s.startswith("-") else s)
            if t == "cos" and i + 2 < len(tk) and tk[i + 1] == ("sp", " ") and tk[i + 2] == ("word", "phi"):
                i += 2
            i += 1
            continue
        out.append(t)
        i += 1
    return "".join(out)


def evaluate(s):
    """valeur d'une expression ecrite (apres substitution) ; leve une erreur si un mot reste inconnu"""
    py = []
    for k, t in tokens(s.replace(",", ".")):
        if k == "num":
            py.append(t)
        elif k == "op":
            py.append("*")
        elif k == "func":
            if t not in FUNCS:
                raise ValueError("fonction inconnue " + t)
            py.append(FUNCS[t])
        elif k == "word":
            if t == "pi":
                py.append("pi")
            elif t == "puissance":
                py.append("**")
            else:
                raise ValueError("mot inconnu " + t)
        elif k == "sp":
            py.append(" ")
        elif t == "²":
            py.append("**2")
        elif t == "³":
            py.append("**3")
        elif t in "+-/()":
            py.append(t)
        else:
            raise ValueError("signe inconnu %r" % t)
    return eval("".join(py), {"__builtins__": {}}, NS)


# ------------------------------------------------------------------ ecritures generees (formules produit)
def disp(sym):
    return "cos phi" if sym == "cos" else sym


def atom(t):
    if " " not in t:
        return True
    if t.startswith("("):
        d = 0
        for i, c in enumerate(t):
            d += c == "("
            d -= c == ")"
            if d == 0:
                return t[i + 1:] in ("", "²")
    return False


def frac(num, den):
    n = " x ".join(num) if num else "1"
    if not den:
        return n
    d = den[0] if len(den) == 1 and atom(den[0]) else "(" + " x ".join(den) + ")"
    return n + " / " + d


def power(t, p):
    if p == 1:
        return t
    return (t if atom(t) and not t.endswith("²") else "(" + t + ")") + "²"


def mono_steps(f, syms):
    kt, sc = steps_data.KT.get(f["id"], (None, {}))
    if kt is None:
        for val, fac in KNOWN_K:
            if abs(val - f["k"]) <= 1e-6 * abs(val):
                kt = fac
                break
        else:
            raise ValueError("%s : constante %g sans ecriture (steps_data.KT)" % (f["id"], f["k"]))
    n = len(syms)

    def vtext(i):
        t = disp(syms[i])
        return t + " x " + sc[i] if i in sc else t

    facs = [(t, e, None) for t, e in kt] + [(vtext(i), f["e"][i - 1], i) for i in range(1, n)]
    res = []
    for u in range(n):
        if u == 0:
            num = [power(t, e) for t, e, _ in facs if e > 0]
            den = [power(t, -e) for t, e, _ in facs if e < 0]
            if 0 in sc:
                den.append(sc[0])
            rhs = frac(num, den)
        else:
            eu = f["e"][u - 1]
            others = [x for x in facs if x[2] != u]
            x0 = vtext(0)
            # constantes d'abord, puis la case calculee d'habitude, puis les autres cases
            pos = [power(t, e) for t, e, i in others if e > 0 and i is None] + \
                [power(t, e) for t, e, i in others if e > 0 and i is not None]
            negc = [power(t, -e) for t, e, i in others if e < 0 and i is None]
            negv = [power(t, -e) for t, e, i in others if e < 0 and i is not None]
            num, den = (negc + [x0] + negv, pos) if eu > 0 else (pos, negc + [x0] + negv)
            if abs(eu) == 1:
                if u in sc:
                    den.append(sc[u])
                rhs = frac(num, den)
            else:
                rhs = "rac(" + frac(num, den) + ")"
                if u in sc:
                    rhs += " / " + sc[u]
        res.append(disp(syms[u]) + " = " + rhs)
    return res


def rename(t, old, new):
    out = []
    for k, w in tokens(t):
        out.append(new[old.index(w)] if k == "word" and w in old else w)
    return "".join(out)


def build(f, syms, src=None, src_syms=None):
    """les ecritures d'une fiche (liste de n textes ou None)"""
    if f["kind"] == "reuse":
        b = build(src, src_syms)
        return [rename(t, src_syms, syms) if t else None for t in b]
    if f["id"] in steps_data.MAN:
        r = list(steps_data.MAN[f["id"]])
    elif f["kind"] == "mono":
        r = mono_steps(f, syms)
        # 1re ligne : la formule de la fiche si elle est juste et ecrite proprement
        own = f["formula"]
        if own.split(" = ")[0] == disp(syms[0]) and not re.search(r"\d,\d", own):
            try:
                v = test_values(f, syms)
                if v and abs(evaluate(substitute(own.split(" = ", 1)[1], syms, 0, v, True)) - v[0]) <= 1e-6 * abs(v[0]):
                    r[0] = own
            except Exception:
                pass
    else:
        raise ValueError("%s : pas d'ecriture (steps_data.MAN)" % f["id"])
    if len(r) != len(syms):
        raise ValueError("%s : %d ecritures pour %d cases" % (f["id"], len(r), len(syms)))
    return r


_vals = {}


def test_values(f, syms):
    return _vals.get(f["id"])
