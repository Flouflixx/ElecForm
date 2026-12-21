"""Unites au choix dans l'onglet Calcul (v1.8) : familles d'unites, avec leurs prefixes et quelques cas a part.

Chaque unite vaut m x 10^p unites de base de sa famille. Entre deux unites de meme m, la conversion est un
simple decalage de la virgule (fait sur le texte de la case, sans arrondi) ; sinon (min, h, tr/min, km/h,
Wh / J, rad / deg) c'est une multiplication.
L'unite de la fiche (celle des formules) doit etre dans sa famille, ecrite comme dans la fiche, sauf
"u" qui s'affiche "µ" (uF -> µF). gen.py emet la table C (un_tab) et les tests de conversion.
"""
from decimal import Decimal, getcontext
import math

getcontext().prec = 40

TR = 2 * math.pi / 60  # 1 tr/min en rad/s

FAM = [
    [("µV", 1, -6), ("mV", 1, -3), ("V", 1, 0), ("kV", 1, 3)],
    [("µA", 1, -6), ("mA", 1, -3), ("A", 1, 0), ("kA", 1, 3)],
    [("mOhm", 1, -3), ("Ohm", 1, 0), ("kOhm", 1, 3), ("MOhm", 1, 6)],
    [("µW", 1, -6), ("mW", 1, -3), ("W", 1, 0), ("kW", 1, 3), ("MW", 1, 6)],
    [("VA", 1, 0), ("kVA", 1, 3), ("MVA", 1, 6)],
    [("var", 1, 0), ("kvar", 1, 3), ("Mvar", 1, 6)],
    [("Hz", 1, 0), ("kHz", 1, 3), ("MHz", 1, 6)],
    [("µs", 1, -6), ("ms", 1, -3), ("s", 1, 0), ("min", 60, 0), ("h", 3600, 0)],
    [("nm", 1, -9), ("µm", 1, -6), ("mm", 1, -3), ("cm", 1, -2), ("m", 1, 0), ("km", 1, 3)],
    [("mm²", 1, -6), ("cm²", 1, -4), ("m²", 1, 0)],
    [("µH", 1, -6), ("mH", 1, -3), ("H", 1, 0)],
    [("pF", 1, -12), ("nF", 1, -9), ("µF", 1, -6), ("mF", 1, -3), ("F", 1, 0)],
    [("J", 1, 0), ("kJ", 1, 3), ("MJ", 1, 6), ("Wh", 3600, 0), ("kWh", 3600, 3), ("MWh", 3600, 6)],
    [("µC", 1, -6), ("mC", 1, -3), ("C", 1, 0)],
    [("mAh", 1, -3), ("Ah", 1, 0)],
    [("mN.m", 1, -3), ("N.m", 1, 0), ("kN.m", 1, 3)],
    [("mN", 1, -3), ("N", 1, 0), ("kN", 1, 3)],
    [("Pa", 1, 0), ("hPa", 1, 2), ("kPa", 1, 3), ("bar", 1, 5), ("MPa", 1, 6)],
    [("µWb", 1, -6), ("mWb", 1, -3), ("Wb", 1, 0)],
    [("µT", 1, -6), ("mT", 1, -3), ("T", 1, 0)],
    [("g", 1, -3), ("kg", 1, 0), ("t", 1, 3)],
    [("m/s", 1, 0), ("km/h", 1 / 3.6, 0)],
    [("rad/s", 1, 0), ("tr/min", TR, 0), ("tr/s", 2 * math.pi, 0)],
    [("deg", 1, 0), ("rad", 180 / math.pi, 0)],
    [("l/s", 1, -3), ("m3/h", 1 / 3600, 0), ("m3/s", 1, 0)],
    [("W/m²", 1, 0), ("kW/m²", 1, 3)],
    [("Ohm.mm²/m", 1, 0), ("µOhm.m", 1, 0), ("Ohm.m", 1, 6)],
    [("J/mol", 1, 0), ("kJ/mol", 1, 3)],
    [("J/kg", 1, 0), ("kJ/kg", 1, 3), ("MJ/kg", 1, 6)],
]


def norm(u):
    return u.replace("µ", "u")


def find(unit):
    """(famille, rang de l'unite de la fiche) ou (None, -1)"""
    for fam in FAM:
        for i, e in enumerate(fam):
            if norm(e[0]) == unit:
                return fam, i
    return None, -1


def factor(fam, sel, base):
    """facteur : valeur dans l'unite sel -> valeur dans l'unite de la fiche (base)"""
    ms, ps = fam[sel][1], fam[sel][2]
    mb, pb = fam[base][1], fam[base][2]
    return ms / mb * 10.0 ** (ps - pb)


def convert_text(s, fam, base, sel):
    """le nombre s (ecrit dans l'unite de la fiche) ecrit dans l'unite sel (pour les tests)"""
    ms, ps = fam[sel][1], fam[sel][2]
    mb, pb = fam[base][1], fam[base][2]
    if ms == mb:
        d = Decimal(s).scaleb(pb - ps)
        r = "%.10g" % float(d)
    else:
        r = "%.7g" % (float(s) * mb / ms * 10.0 ** (pb - ps))
    if "e" in r:
        m, e = r.split("e")
        r = m + "e" + str(int(e))
    return r


def flit(x):
    s = "%.9g" % x
    if not any(ch in s for ch in ".eE"):
        s += ".0"
    return s + "f"


def emit_c():
    """table C : un_tab (toutes les unites, familles separees par une entree vide)"""
    out = ["/* ---- unites au choix (v1.8) : familles emises par gen/units.py ----",
           " * chaque unite vaut m x 10^p unites de base de sa famille ; une entree {0} termine la famille */",
           "typedef struct {", "  const char *u;", "  float m;", "  signed char p;", "} unit_t;",
           "static const unit_t un_tab[] = {"]
    for fam in FAM:
        out.append("    " + " ".join('{"%s", %s, %d},' % (u, flit(m), p) for (u, m, p) in fam)
                   + " {0, 0, 0},")
    out.append("};")
    return "\n".join(out) + "\n"
