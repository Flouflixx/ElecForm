"""Version 1.2 : classement des chapitres par matiere, nettoyage des textes (majuscules, conseils "demande a ton prof")
et descriptions aerees : une phrase par paragraphe. Passe sur toutes les fiches deja declarees."""
import re
import dsl

# ------------------------------------------------------------ texte de la fiche IT (plus de "a confirmer avec ton prof")
for ch in dsl.CHAPTERS:
    for f in ch["f"]:
        if f["id"] == "itid":
            old = "Formule à confirmer avec ton prof (Rn présent ou non dans la boucle) ; mets Rn = 0 si elle n'y est pas."
            assert old in f["why"]
            f["why"] = f["why"].replace(old, "Si l'exercice donne une seule prise de terre Ru pour le neutre et les masses, mets "
                                        "Rn = 0 et Ra = Ru.\nEx (TD SLT) : Z = 2000 Ohm, Ru = 20 Ohm : Id = 0,114 A et Uc = 2,3 V.")

# ------------------------------------------------------------ majuscules des indices : Ra (pas RA), Rs et Ls (pas RS, LS)
CAPS = [(r"\bRA\b", "Ra"), (r"\bRS\b", "Rs"), (r"\bLS\b", "Ls")]


def fix(s):
    if not isinstance(s, str):
        return s
    for a, b in CAPS:
        s = re.sub(a, b, s)
    return s


# ------------------------------------------------------------ une phrase par paragraphe (l'appli espace les paragraphes)
UP = "A-ZÀÂÄÉÈÊËÎÏÔÖÙÛÜÇ"


def airy(s):
    s = re.sub(r"\. (?=[%s])" % UP, ".\n", s)
    s = re.sub(r"\n+", "\n", s)
    return s


for ch in dsl.CHAPTERS:
    ch["title"], ch["sub"] = fix(ch["title"]), fix(ch["sub"])
    for f in ch["f"]:
        for k in ("title", "formula"):
            f[k] = fix(f[k])
        f["why"] = airy(fix(f["why"]))
        for k in ("vars", "vnames"):
            if f.get(k):
                f[k] = [tuple(fix(t) for t in v) for v in f[k]]
        if f.get("aux"):
            a = list(f["aux"])
            a[0] = fix(a[0])
            f["aux"] = tuple(a)

# ------------------------------------------------------------ matieres : ordre des chapitres et premier menu
MATIERES = [
    ("Physique-chimie", "Électricité, énergie, mécanique, chimie, lumière",
     ["Lois de base", "Sinusoïdal", "Puissances", "Harmoniques", "Magnétisme", "Transitoires et Bode",
      "Énergie et mécanique", "Thermique", "Fluides et éolien", "Piles et accus", "Combustion", "Photovoltaïque, lumière"]),
    ("STI génie électrique", "Installations, machines, convertisseurs, commande",
     ["SLT", "Câbles et protections", "Transformateurs", "Machine à courant continu", "Machine asynchrone",
      "Machine synchrone", "Hacheurs", "Redresseurs", "Onduleurs", "Mesure et capteurs", "Asservissements"]),
]
_by = {c["title"]: c for c in dsl.CHAPTERS}
_order = [t for m in MATIERES for t in m[2]]
assert sorted(_order) == sorted(_by), (set(_by) ^ set(_order))
dsl.CHAPTERS[:] = [_by[t] for t in _order]
dsl.MATIERES = []
_i = 0
for title, sub, chs in MATIERES:
    dsl.MATIERES.append((title, sub, _i, len(chs)))
    _i += len(chs)
