#!/usr/bin/env python3
"""Genere main.c (a partir de main_v1.c + fiches) et le programme de test."""
import re, sys, math, os
sys.path.insert(0, os.path.dirname(__file__))
import dsl
import fiches_a, fiches_b   # noqa  (remplissent dsl.CHAPTERS)
import fiches_c   # noqa
import fiches_d   # noqa  (ajouts de la version 1.1)
import fiches_e   # noqa  (v1.2 : matieres, textes)
import units      # v1.8 : unites au choix

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CH = dsl.CHAPTERS
errors = []


def err(m):
    errors.append(m)


def flit(x):
    s = "%.9g" % x
    if not any(ch in s for ch in ".eEn"):
        s += ".0"
    return s + "f"


OKCH = set(range(0x20, 0x7F)) | set(range(0xC0, 0x100)) | {0xB2, 0xB3}
BADASCII = set("^~|{}`\\[]")


def lint_text(where, s):
    for ch in s:
        o = ord(ch)
        if ch == "\n":
            continue
        if o not in OKCH or ch in BADASCII:
            err("%s : caractere non affichable %r" % (where, ch))


def lint_code(where, code):
    if "double" in code:
        err(where + " : double")
    for m in re.finditer(r"(?<![\w.])(\d+\.\d*(?:e[+-]?\d+)?|\d+e[+-]?\d+|\.\d+)(f?)(?![\w.])", code):
        if m.group(2) != "f":
            err("%s : litteral sans f : %s" % (where, m.group(0)))


def cstr(s):
    s = s.replace("\\", "\\\\").replace('"', '\\"')
    parts = s.split("\n")
    out = []
    for i, p in enumerate(parts):
        out.append('"' + p + ("\\n" if i < len(parts) - 1 else "") + '"')
    return "\n     ".join(out)



NAMEMAP = {"Tension composée": "Entre phases", "Tension secondaire": "Au secondaire", "Tension primaire": "Au primaire",
           "Impédance ramenée": "Imp. ramenée", "Couple électromag.": "Couple Tem", "Courant démarrage": "Courant démar.",
           "Puiss. électromag.": "P. électromag.", "Tension moyenne": "Tension moy.", "Puiss. mécanique": "P. mécanique",
           "Valeur en étoile": "En étoile", "Valeur en triangle": "En triangle", "Réactance synchr.": "Réact. synchr.",
           "Calibre protection": "Calibre In", "Tension nominale": "Tension nomin.", "Impédance amont": "Imp. amont",
           "Impédance neutre": "Imp. neutre", "Temps réponse 5%": "Temps rép. 5%", "Puiss. déformante": "P. déformante", "Impédance phase": "Imp. phase"}
TITLEMAP = {"Chute de tension au secondaire": "Chute de tension : dU2", "Rendement d'un transformateur": "Rendement du transfo",
            "Puissance électromagnétique": "Puiss. électromagnétique", "Chute de tension monophasée": "Chute de tension mono",
            "Chute de tension triphasée": "Chute de tension tri"}
for _ch in CH:
    for _f in _ch["f"]:
        _f["title"] = TITLEMAP.get(_f["title"], _f["title"])
        if _f.get("vars"):
            _f["vars"] = [(v[0], NAMEMAP.get(v[1], v[1]), v[2], v[3]) for v in _f["vars"]]
        if _f.get("vnames"):
            _f["vnames"] = [(v[0], NAMEMAP.get(v[1], v[1]), v[2], v[3]) for v in _f["vnames"]]

# ------------------------------------------------------------ resolution
byid = {}
for ch in CH:
    for f in ch["f"]:
        byid[f["id"]] = f


def vars_of(f):
    if f["kind"] == "reuse":
        return f.get("vnames") or byid[f["src"]]["vars"]
    if f.get("vars") is None:
        return byid[f["vars_from"]]["vars"]
    return f["vars"]


out = []
w = out.append
w("/* @@ fiches generees par gen/gen.py : ne pas modifier a la main */")

ids = []
for ci, ch in enumerate(CH):
    for f in ch["f"]:
        vs = vars_of(f)
        n = len(vs)
        f["_n"] = n
        where = "%s/%s" % (ch["title"], f["id"])
        if n > 8:
            err(where + " : plus de 8 variables")
        lint_text(where + " titre", f["title"])
        lint_text(where + " formule", f["formula"])
        lint_text(where + " why", f["why"])
        for v in vs:
            for t in v[:3]:
                lint_text(where + " var", t)
            if len(v[0]) > 6:
                err(where + " sym long : " + v[0])
            if len(v[1]) > 30:
                err(where + " nom long : " + v[1])
            if len(v[2]) > 10:
                err(where + " unite longue : " + v[2])
        if len(f["title"]) > 28:
            err(where + " titre long (%d)" % len(f["title"]))
        if len(f["formula"]) > 60:
            err(where + " formule longue (%d)" % len(f["formula"]))
        if f.get("aux") and n > 5:
            err(where + " aux avec 6 variables")
        if f["kind"] == "cust":
            if f["code"]:
                lint_code(where, f["code"])
        if f.get("aux"):
            lint_code(where + " aux", f["aux"][2])
    lint_text(ch["title"], ch["title"])
    lint_text(ch["title"], ch["sub"])

# ------------------------------------------------------------ variables, solveurs
w("")
for ch in CH:
    for f in ch["f"]:
        if f["kind"] == "reuse" and not f.get("vnames"):
            continue
        if f.get("vars") is None and f["kind"] == "cust":
            continue
        vs = vars_of(f)
        rows = []
        for v in vs:
            d = '"%s"' % v[3] if v[3] is not None else "0"
            rows.append('{"%s", "%s", "%s", %s}' % (v[0], v[1], v[2], d))
        w("static const var_t v_%s[] = {%s};" % (f["id"], ",\n    ".join(rows)))

w("")
solver_of = {}
for ch in CH:
    for f in ch["f"]:
        k = f["kind"]
        i = f["id"]
        if k == "legacy":
            solver_of[i] = f["solver"]
        elif k == "mono":
            w("MONO(s_%s, %s, %s)" % (i, flit(f["k"]), ", ".join(str(e) for e in f["e"])))
            solver_of[i] = "s_" + i
        elif k == "lin":
            w("LIN(s_%s, %s, %s)" % (i, flit(f["c0"]), ", ".join(flit(c) for c in f["c"])))
            solver_of[i] = "s_" + i
        elif k == "quad":
            w("QUAD(s_%s, %s)" % (i, ", ".join(str(s) for s in f["s"])))
            solver_of[i] = "s_" + i
        elif k == "cust":
            if f["code"] is None:
                solver_of[i] = f["solver"]
            else:
                w("static int s_%s(int u, const float *x, float *o) {\n%s\n}" % (i, f["code"]))
                solver_of[i] = "s_" + i
        elif k == "reuse":
            pass
for ch in CH:
    for f in ch["f"]:
        if f["kind"] == "reuse":
            solver_of[f["id"]] = solver_of[f["src"]]

aux_of = {}
for ch in CH:
    for f in ch["f"]:
        a = f.get("aux")
        if a:
            if len(a) == 4:
                aux_of[f["id"]] = a[3]
            else:
                w("static float a_%s(const float *x) { return %s; }" % (f["id"], a[2]))
                aux_of[f["id"]] = "a_" + f["id"]

# ------------------------------------------------------------ etapes du calcul (onglet Calcul)
import steps, steps_data


def full_vals(f):
    src = byid[f["src"]] if f["kind"] == "reuse" else f
    if src["id"] in steps_data.LEGACY:
        fn, smp = steps_data.LEGACY[src["id"]]
        v = [0.0] + list(smp)
        v[0] = fn(v)
        return v
    if "ref" not in src or "sample" not in src:
        return None
    v = [0.0] + list(src["sample"])
    v[0] = src["ref"](v)
    return v


w("")
for ch in CH:
    for f in ch["f"]:
        vs = vars_of(f)
        syms = [v[0] for v in vs]
        steps._vals[f["id"]] = full_vals(f)
        src = byid[f["src"]] if f["kind"] == "reuse" else None
        if src is not None:
            steps._vals[src["id"]] = full_vals(src)
        try:
            st = steps.build(f, syms, src, [v[0] for v in vars_of(src)] if src else None)
        except ValueError as e:
            err(str(e))
            st = [None] * len(syms)
        f["_steps"] = st
        val = full_vals(f)
        noinv = (src or f).get("noinv", [])
        for u, t in enumerate(st):
            where = "%s/%s etape %d" % (ch["title"], f["id"], u)
            if t is None:
                continue
            lint_text(where, t)
            if u in noinv:
                err(where + " : case non calculable, ecriture en trop")
            lhs, rhs = t.split(" = ", 1)
            if lhs != steps.disp(syms[u]):
                err(where + " : membre de gauche %r" % lhs)
            for k, wd in steps.tokens(rhs):
                if k == "word" and wd not in syms and wd not in ("pi", "phi", "puissance"):
                    err(where + " : mot inconnu %r" % wd)
            if val is None:
                err(where + " : pas de valeurs d'essai")
                continue
            try:
                r = steps.evaluate(steps.substitute(rhs, syms, u, val, True))
            except Exception as e:
                err(where + " : %s" % e)
                continue
            if abs(r - val[u]) > 1e-5 * max(abs(val[u]), 1e-9) and abs(r - val[u]) > 1e-9:
                err(where + " : %.7g au lieu de %.7g  [%s]" % (r, val[u], t))
        w("static const char *const st_%s[] = {%s};" % (f["id"], ", ".join(
            '"%s"' % t if t else "0" for t in st)))

# ------------------------------------------------------------ fiches
w("")
for ch in CH:
    w("static const formula_t ch_%d[] = {" % CH.index(ch))
    for f in ch["f"]:
        vs = vars_of(f)
        if f["kind"] == "reuse" and not f.get("vnames"):
            vname = "v_" + f["src"]
        elif f.get("vars") is None and f["kind"] == "cust":
            vname = "v_" + f["vars_from"]
        else:
            vname = "v_" + f["id"]
        a = f.get("aux")
        if a:
            ax = '"%s", "%s", %s' % (a[0], a[1], aux_of[f["id"]])
        else:
            ax = "0, 0, 0"
        w('    {"%s", "%s",\n     %s,\n     %d, %s, %s, %s, st_%s},' % (f["title"], f["formula"], cstr(f["why"]), len(vs), vname,
                                                                   solver_of[f["id"]], ax, f["id"]))
    w("};")
w("")
w("static const chapter_t chapters[] = {")
for ci, ch in enumerate(CH):
    w('    {"%s", "%s", ch_%d, (int)(sizeof ch_%d / sizeof ch_%d[0])},' % (ch["title"], ch["sub"], ci, ci, ci))
w("};")
w("#define NCHAP ((int)(sizeof chapters / sizeof chapters[0]))")
w("")
w("/* matieres : le premier menu ; chaque matiere regroupe les chapitres first .. first + n - 1 */")
w("typedef struct {")
w("  const char *title, *sub;")
w("  int first, n;")
w("} matiere_t;")
w("static const matiere_t matieres[] = {")
for _m in dsl.MATIERES:
    w('    {"%s", "%s", %d, %d},' % _m)
w("};")
w("#define NMAT ((int)(sizeof matieres / sizeof matieres[0]))")
gen_c = "\n".join(out) + "\n"

# ------------------------------------------------------------ assemblage de main.c
src = open(os.path.join(ROOT, "main_v1.c"), encoding="utf-8").read()
a = src.index("/* ============================ Les fiches")
b = src.index("/* ---- le calcul a partir des cases ---- */")
head, tail = src[:a], src[b:]

# en-tete : enum, helpers, lmax_c
assert "  aux_fn aux;\n} formula_t;" in head
head = head.replace("  aux_fn aux;\n} formula_t;", "  aux_fn aux;\n  const char *const *steps; /* la formule ecrite pour chaque inconnue (0 : pas d'ecriture simple) */\n} formula_t;")
head = head.replace("enum { E_NONE = 0, E_DIV = 1, E_RANGE = 2 };", "enum { E_NONE = 0, E_DIV = 1, E_RANGE = 2, E_NOINV = 3 };")
helpers = "".join(open(os.path.join(ROOT, "gen", n), encoding="utf-8").read() for n in ("helpers.c", "mathf.c", "helpers2.c"))
helpers += units.emit_c() + "".join(open(os.path.join(ROOT, "gen", n), encoding="utf-8").read() for n in ("units.c", "steps.c"))
head = head.replace("/* ---- R = rho L / S */", helpers + "\n/* ---- R = rho L / S */", 1)
# lmax : version a coefficient
old_l = head[head.index("/* ---- TN : Lmax"):]
new_l = old_l.replace("static int s_lmax(int u, const float *x, float *o) {", "static int lmax_c(int u, const float *x, float *o, float c) {")
new_l = new_l.replace("0.8f * u0", "c * u0").replace("0.8f * sph", "c * sph")
new_l = new_l.rstrip() + "\nstatic int s_lmax(int u, const float *x, float *o) { return lmax_c(u, x, o, 0.8f); }\n\n"
head = head.replace(old_l, new_l)

# v1.8 : unites au choix. k[i] : 1 (unite choisie) = k[i] (unite de la fiche) ; k = 0 : unites de la fiche
tail = tail.replace("  float aux;   /* resultat annexe */\n} calc_t;",
                    "  float aux;   /* resultat annexe */\n  float disp;  /* resultat dans l'unite choisie pour sa case */\n} calc_t;")
tail = tail.replace("static void compute(const formula_t *f, char b[][TXT + 1], calc_t *c) {",
                    "static void compute(const formula_t *f, char b[][TXT + 1], const float *k, calc_t *c) {")
tail = tail.replace("""      c->state = R_BAD, c->u = i;
      return;
    }
  }""", """      c->state = R_BAD, c->u = i;
      return;
    } else if (k) {
      x[i] *= k[i];
    }
  }""")
tail = tail.replace("""    c->state = R_OK;
    x[u] = c->res;""", """    c->state = R_OK;
    c->disp = k ? c->res / k[u] : c->res;
    x[u] = c->res;""")
tail = tail.replace("enum { R_OK, R_NEED, R_NONE, R_BAD, R_DIV, R_RANGE };", "enum { R_OK, R_NEED, R_NONE, R_BAD, R_DIV, R_RANGE, R_NOINV };")
tail = tail.replace("  if (r == E_DIV) c->state = R_DIV;\n  else if (r) c->state = R_RANGE;",
                    "  if (r == E_DIV) c->state = R_DIV;\n  else if (r == E_NOINV) c->state = R_NOINV;\n  else if (r) c->state = R_RANGE;")
tail = tail.replace('''  } else if (cs.state == R_RANGE) {
    footer("Calcul impossible avec ces valeurs", C_RED);''', '''  } else if (cs.state == R_NOINV) {
    footer("Cette case ne se calcule pas ici : remplis-la", C_RED);
  } else if (cs.state == R_RANGE) {
    footer("Calcul impossible avec ces valeurs", C_RED);''')
# defilement des chapitres + barre
tail = tail.replace("static int scr = S_CHAP, chap_sel, list_sel, list_top, tab, row, wscroll, wmax;",
                    "static int scr = S_CHAP, chap_sel, chap_top, list_sel, list_top, tab, row, wscroll, wmax;")
tail = tail.replace("    menu_rows(NCHAP, 0, chap_sel, t_chap, s_chap);", "    menu_rows(NCHAP, chap_top, chap_sel, t_chap, s_chap);")
tail = tail.replace('''    if (up) chap_sel = (chap_sel + NCHAP - 1) % NCHAP;
    if (dn) chap_sel = (chap_sel + 1) % NCHAP;''', '''    if (up) chap_sel = (chap_sel + NCHAP - 1) % NCHAP;
    if (dn) chap_sel = (chap_sel + 1) % NCHAP;
    if (chap_sel < chap_top) chap_top = chap_sel;
    if (chap_sel > chap_top + 4) chap_top = chap_sel - 4;''')
open(os.path.join(ROOT, "gen", "tail_check.txt"), "w").write("")


BOLT_C = r"""/* eclair (decor) : polygone rempli ligne par ligne, h = hauteur en pixels */
static void bolt(int cx, int top, int h, color_t c) {
  static const signed char px[7] = {62, 20, 45, 33, 82, 55, 74}, py[7] = {0, 50, 50, 96, 36, 36, 0};
  float sc = (float)h / 96.0f;
  int ox = cx - (int)(50.0f * sc);
  for (int r = 0; r < h; r++) {
    float yy = ((float)r + 0.5f) / sc, xs[8];
    int n = 0;
    for (int i = 0; i < 7; i++) {
      int j = i == 6 ? 0 : i + 1, y1 = py[i], y2 = py[j];
      if (y1 == y2) continue;
      float lo = (float)(y1 < y2 ? y1 : y2), hi = (float)(y1 < y2 ? y2 : y1);
      if (yy >= lo && yy < hi) xs[n++] = (float)px[i] + (yy - (float)y1) * (float)(px[j] - px[i]) / (float)(y2 - y1);
    }
    for (int a = 1; a < n; a++)
      for (int b = a; b > 0 && xs[b] < xs[b - 1]; b--) {
        float t = xs[b];
        xs[b] = xs[b - 1], xs[b - 1] = t;
      }
    for (int a = 0; a + 1 < n; a += 2) {
      int x0 = ox + (int)(xs[a] * sc), x1 = ox + (int)(xs[a + 1] * sc);
      gfx_fill(x0, top + r, x1 - x0 + 1, 1, c);
    }
  }
}

"""

def rep(text, old, new):
    if old not in text and new in text:
        return text  # deja fait (main_v1.c renomme ElecForm)
    assert old in text, old[:60]
    return text.replace(old, new, 1)


head = rep(head, "#define MAXV 6   /* variables par formule (6 lignes a l'ecran) */",
           "#define MAXV 8   /* variables par formule (6 lignes visibles, defilement au-dela) */")
tail = rep(tail, "list_top, tab, row, wscroll, wmax;", "list_top, tab, row, vtop, wscroll, wmax;")
tail = rep(tail, "    for (int i = 0; i < cur->n; i++) draw_row(i, 62 + i * 26);\n",
           """    for (int i = vtop; i < cur->n && i < vtop + 6; i++) draw_row(i, 62 + (i - vtop) * 26);
    if (cur->n > 6) { /* barre de defilement */
      gfx_fill(317, 62, 3, 156, C_HEAD);
      int h = 156 * 6 / cur->n, y0 = 62 + (156 - h) * vtop / (cur->n - 6);
      gfx_fill(317, y0, 3, h, C_DIM);
    }
""")
tail = rep(tail, "if (cs.state == R_OK && cur->aux) {", "if (cs.state == R_OK && cur->aux && cur->n - vtop <= 5) {")
tail = rep(tail, "put(&np_font_body, 12, 62 + cur->n * 26 + 22, s, C_GOLD, true);", "put(&np_font_body, 12, 62 + (cur->n - vtop) * 26 + 22, s, C_GOLD, true);")
tail = rep(tail, "cur = f, tab = 0, row = 0, wscroll = 0;", "cur = f, tab = 0, row = 0, vtop = 0, wscroll = 0;")
tail = rep(tail, "  if (dn) row = (row + 1) % cur->n;\n", """  if (dn) row = (row + 1) % cur->n;
  if (row < vtop) vtop = row;
  if (row > vtop + 5) vtop = row - 5;
""")

menu_old = '''static void menu_rows(int n, int top, int sel, const char *(*title)(int), const char *(*sub)(int)) {
  for (int i = top; i < n && i < top + 5; i++) {'''
menu_new = '''static void menu_rows(int n, int top, int sel, const char *(*title)(int), const char *(*sub)(int)) {
  if (n > 5) { /* barre de defilement */
    gfx_fill(314, 46, 3, 177, C_HEAD);
    int h = 177 * 5 / n, y0 = 46 + (177 - h) * top / (n - 5);
    gfx_fill(314, y0, 3, h, C_DIM);
  }
  for (int i = top; i < n && i < top + 5; i++) {'''
assert menu_old in tail
tail = tail.replace(menu_old, menu_new)
tail = tail.replace("gfx_rrect(8, y, 304, 33, 9, C_SEL, 256);", "gfx_rrect(8, y, 302, 33, 9, C_SEL, 256);")

main_c = head + gen_c + "\n" + tail

# ---- theme noir / jaune, nom, ecran d'accueil, eclair en filigrane
for old, new in [("#define C_BG HEX(0x0F1A3F)", "#define C_BG HEX(0x000000)"),
                 ("#define C_HEAD HEX(0x0A1130)", "#define C_HEAD HEX(0x0E0E0E)"),
                 ("#define C_SEL HEX(0x2A3F85)", "#define C_SEL HEX(0x3A3300)"),
                 ("#define C_BOX HEX(0x0A1233)", "#define C_BOX HEX(0x161616)"),
                 ("#define C_BOXRES HEX(0x3A3210)", "#define C_BOXRES HEX(0x4A4000)"),
                 ("#define C_FORM HEX(0x1F2F6B)", "#define C_FORM HEX(0x2A2600)"),
                 ("#define C_GOLD HEX(0xFFD34E)", "#define C_GOLD HEX(0xFFDE00)"),
                 ("#define C_TXT HEX(0xE8ECFF)", "#define C_TXT HEX(0xF2F2F2)"),
                 ("#define C_DIM HEX(0x8D98C4)", "#define C_DIM HEX(0x9C9C9C)"),
                 ('eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "ElecForm";',
                  'eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "ElecForm";'),
                 ('header("ElecCalc", "formules d\'électrotechnique");', 'header("ElecForm", "formules d\'électrotechnique");'),
                 ("enum { S_CHAP, S_LIST, S_FICHE };", "enum { S_CHAP, S_LIST, S_FICHE, S_SPLASH };"),
                 ("static int scr = S_CHAP,", "static int scr = S_SPLASH,"),
                 ("static void scene(void *ctx) {\n  (void)ctx;\n  gfx_fill(0, 0, SCREEN_W, SCREEN_H, C_BG);\n",
                  BOLT_C + """static void scene(void *ctx) {
  (void)ctx;
  gfx_fill(0, 0, SCREEN_W, SCREEN_H, C_BG);
  if (scr == S_SPLASH) {
    bolt(160, 12, 160, C_GOLD);
    int w = put(&np_font_title, 0, 0, "ElecForm", 0, false);
    put(&np_font_title, 160 - w / 2, 204, "ElecForm", C_GOLD, true);
    const char *sb = "formules d'électrotechnique";
    put(&np_font_small, 160 - put(&np_font_small, 0, 0, sb, 0, false) / 2, 226, sb, C_DIM, true);
    return;
  }
  bolt(160, 44, 180, C_WM);
"""),
                 ("  if (scr == S_CHAP) {\n    if (back) return -1;",
                  "  if (scr == S_SPLASH) {\n    if (back) return -1;\n    scr = S_CHAP;\n    return 1;\n  }\n  if (scr == S_CHAP) {\n    if (back) return -1;"),
                 ("  uint32_t rep_at = 0;\n", "  uint32_t rep_at = 0, t0 = (uint32_t)eadk_timing_millis();\n"),
                 ("    if (dirty) gfx_render(", "    if (scr == S_SPLASH && (int32_t)(now - t0) > 1600) scr = S_CHAP, dirty = true;\n    if (dirty) gfx_render(")]:
    main_c = rep(main_c, old, new)
main_c = rep(main_c, "#define C_RED", "#define C_WM HEX(0x1D1A00)\n#define C_RED")
open(os.path.join(ROOT, "main.c"), "w", encoding="utf-8").write(main_c)

# ------------------------------------------------------------ tests
T = []
t = T.append


def fmtv(x):
    r = "%.7g" % x
    if "e" in r:
        m, e = r.split("e")
        r = m + "e" + str(int(e))
    return r


def full(f, vs):
    """valeurs pour une fiche (liste v[0..n-1]) a partir de ref+sample, ou None"""
    src = f
    if f["kind"] == "reuse":
        src = byid[f["src"]]
    if "ref" not in src or "sample" not in src:
        return None
    v = [0.0] + list(src["sample"])
    v[0] = src["ref"](v)
    return v


NUT = [0]


def unit_test(tid, ci, fi, u, vs, strs, exp, tol):
    """v1.8 : le meme test avec d'autres unites que celles de la fiche (cases tapees et resultat)"""
    sel, conv, k_u = [], [], 1.0
    for i, var in enumerate(vs):
        fam, base = units.find(var[2])
        if fam is None or len(fam) < 2:
            sel.append(""), conv.append(strs[i])
            continue
        j = (base + 1 + (ci + fi + i + u) % (len(fam) - 1)) % len(fam)  # une autre unite de la famille
        sel.append(fam[j][0])
        if i == u:
            conv.append("")
            k_u = units.factor(fam, j, base)
        else:
            conv.append(units.convert_text(strs[i], fam, base, j))
    if not any(sel) or exp == 0:  # (resultat nul : reste d'une soustraction, sans unite qui compte)
        return
    NUT[0] += 1
    t('  run("%s", %d, %d, %d, (const char *[]){%s}, (const char *[]){%s}, %s, %s, 0);' % (
        tid, ci, fi, u, ", ".join('"%s"' % s for s in conv), ", ".join('"%s"' % s for s in sel),
        repr(float(exp / k_u)), repr(float(max(tol, 1e-5)))))


for ci, ch in enumerate(CH):
    for fi, f in enumerate(ch["f"]):
        vs = vars_of(f)
        n = len(vs)
        src = byid[f["src"]] if f["kind"] == "reuse" else f
        v = full(f, vs)
        noinv = src.get("noinv", [])
        if v is not None and len(v) == n:
            for u in range(n):
                strs = ["" if i == u else fmtv(v[i]) for i in range(n)]
                exp = v[u]
                t('  run("%s", %d, %d, %d, (const char *[]){%s}, 0, %s, %s, %d);' % (
                    f["id"] + "/rt", ci, fi, u, ", ".join('"%s"' % s for s in strs), repr(float(exp)), "2e-3",
                    1 if u in noinv else 0))
                if u not in noinv:
                    unit_test(f["id"] + "/rtu", ci, fi, u, vs, strs, exp, 2e-3)
        elif f["kind"] != "legacy":
            err("%s : pas de ref/sample" % f["id"])
        for (given, u, exp, tol) in f.get("anchors", []):
            strs = []
            for i in range(n):
                if i == u:
                    strs.append("")
                elif i in given:
                    strs.append(fmtv(given[i]))
                elif vs[i][3] is not None:
                    strs.append(vs[i][3])
                else:
                    err("%s : ancre incomplete (case %d)" % (f["id"], i))
                    strs.append("1")
            t('  run("%s", %d, %d, %d, (const char *[]){%s}, 0, %s, %s, 0);' % (
                f["id"] + "/ex", ci, fi, u, ", ".join('"%s"' % s for s in strs), repr(float(exp)), repr(float(tol))))
            unit_test(f["id"] + "/exu", ci, fi, u, vs, strs, exp, tol)

test_c = '''#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "core.h"
static int fails, tests;
static FILE *l2;
static int sel_of(const char *name) { /* indice dans un_tab d'une unite (nom affiche), -1 si "" */
  if (!name[0]) return -1;
  for (int i = 0; i < UN_N; i++)
    if (un_tab[i].u && !strcmp(un_tab[i].u, name)) return i;
  printf("unite inconnue %s\\n", name);
  fails++;
  return -1;
}
/* units : 0 (unites de la fiche) ou l'unite choisie pour chaque case ("" : celle de la fiche) */
static void run(const char *id, int ci, int fi, int u, const char **vals, const char **units, double expect, double tol, int noinv) {
  const formula_t *f = &chapters[ci].f[fi];
  char b[MAXV][TXT + 1], bb[MAXV][STXT];
  float k[MAXV];
  for (int i = 0; i < f->n; i++) {
    const char *s = i == u ? "" : vals[i];
    int n = 0;
    if (slen(s) > TXT) { printf("FAIL %s : case %d trop longue (%s)\\n", id, i, s); fails++; }
    while (s[n] && n < TXT) b[i][n] = s[n], n++;
    b[i][n] = 0;
    int sel = units ? sel_of(units[i]) : -1, base = un_find(f->v[i].unit);
    if (sel < 0) sel = base;
    if (units && units[i][0] && base < 0) { printf("FAIL %s : %s n'a pas d'autre unite\\n", id, f->v[i].unit); fails++; }
    k[i] = un_factor(sel, base);
    un_text(b[i], sel, base, bb[i]);
  }
  calc_t cs;
  compute(f, b, units ? k : 0, &cs);
  tests++;
  if (noinv) {
    if (cs.state != R_NOINV) { printf("FAIL %s u=%d : etat %d au lieu de R_NOINV\\n", id, u, cs.state); fails++; }
    return;
  }
  if (cs.state != R_OK) { printf("FAIL %s u=%d : etat %d (attendu %g)\\n", id, u, cs.state, expect); fails++; return; }
  if (l2 && f->steps && f->steps[u]) { /* ligne 2 des etapes, verifiee par gen/check_steps.py */
    const char *r = f->steps[u];
    while (*r && !(r[0] == '=' && r[1] == ' ')) r++;
    char o[200];
    steps_line2(f, u, r + 2, (const char (*)[STXT])bb, o, (int)sizeof o);
    fprintf(l2, "%s\\t%d\\t%.9g\\t%s\\n", id, u, (double)cs.res, o);
  }
  double err = fabs((double)cs.disp - expect), sc = fabs(expect);
  if (sc < 1e-12) sc = 1e-12;
  if (err / sc > tol && err > 1e-9) { printf("FAIL %s u=%d : %.7g au lieu de %.7g\\n", id, u, (double)cs.disp, expect); fails++; }
}
int main(void) {
  l2 = fopen("gen/line2.txt", "w");
@@TESTS@@
  fclose(l2);
  printf("%d tests (dont @@NUT@@ avec d'autres unites), %d echecs\\n", tests, fails);
  return fails != 0;
}
'''.replace("@@TESTS@@", "\n".join(T)).replace("@@NUT@@", str(NUT[0]))
open(os.path.join(ROOT, "gen", "test_all.c"), "w").write(test_c)

# liste des textes pour la mesure de largeur
lst = open(os.path.join(ROOT, "gen", "texts.txt"), "w", encoding="utf-8")
for ch in CH:
    lst.write("C\t%s\t%s\n" % (ch["title"], ch["sub"]))
    for f in ch["f"]:
        lst.write("F\t%s\t%s\n" % (f["title"], f["formula"]))
        for v in vars_of(f):
            lst.write("V\t%s\t%s\t%s\n" % (v[0], v[1], v[2]))
lst.close()

nf = sum(len(ch["f"]) for ch in CH)
print("%d chapitres, %d fiches, %d tests" % (len(CH), nf, len(T)))
if errors:
    print("\n".join(errors))
    sys.exit(1)
