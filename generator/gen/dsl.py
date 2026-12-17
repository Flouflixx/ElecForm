"""Mini langage pour decrire les fiches ; gen.py en tire le C et les tests."""
import math, re

SQ3 = math.sqrt(3)
SQ2 = math.sqrt(2)
TWOPI = 2 * math.pi
PI = math.pi

CHAPTERS = []   # liste de dict(title, sub, f=[fiche...])
_ids = set()


def chapter(title, sub):
    c = dict(title=title, sub=sub, f=[])
    CHAPTERS.append(c)
    return c


def V(sym, name, unit, default=None):
    return (sym, name, unit, default)


def _add(ch, d):
    assert d["id"] not in _ids, d["id"]
    _ids.add(d["id"])
    ch["f"].append(d)
    return d


def mono(ch, id, title, formula, why, vars, k, e, sample, **kw):
    """x0 = k * prod x_i^e_i  (e_i dans -2..2)"""
    assert len(e) == len(vars) - 1, id
    def ref(v):
        r = k
        for i, p in enumerate(e):
            r *= v[i + 1] ** p
        return r
    return _add(ch, dict(id=id, title=title, formula=formula, why=why, vars=vars, kind="mono", k=k, e=e,
                         ref=ref, sample=sample, **kw))


def lin(ch, id, title, formula, why, vars, c0, c, sample, **kw):
    """x0 = c0 + sum c_i x_i"""
    assert len(c) == len(vars) - 1, id
    def ref(v):
        return c0 + sum(ci * v[i + 1] for i, ci in enumerate(c))
    return _add(ch, dict(id=id, title=title, formula=formula, why=why, vars=vars, kind="lin", c0=c0, c=c,
                         ref=ref, sample=sample, **kw))


def quad(ch, id, title, formula, why, vars, s, sample, **kw):
    """x0^2 = sum s_i x_i^2"""
    assert len(s) == len(vars) - 1, id
    def ref(v):
        return math.sqrt(sum(si * v[i + 1] ** 2 for i, si in enumerate(s)))
    return _add(ch, dict(id=id, title=title, formula=formula, why=why, vars=vars, kind="quad", s=s,
                         ref=ref, sample=sample, **kw))


def cust(ch, id, title, formula, why, vars, code, ref, sample, **kw):
    """solveur C ecrit a la main : code = corps de s_<id>(int u,const float*x,float*o)"""
    return _add(ch, dict(id=id, title=title, formula=formula, why=why, vars=vars, kind="cust", code=code,
                         ref=ref, sample=sample, **kw))


def reuse(ch, id, title, formula, why, src, **kw):
    """meme variables et meme solveur qu'une autre fiche (src = id)"""
    return _add(ch, dict(id=id, title=title, formula=formula, why=why, kind="reuse", src=src, **kw))
