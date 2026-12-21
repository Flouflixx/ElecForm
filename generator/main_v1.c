/* ElecForm : formules d'electrotechnique pour la NumWorks.
 *
 * Un menu de chapitres, une liste de formules, et pour chaque formule une fiche a deux onglets :
 *   "A quoi ca sert" (le texte) et "Calcul" (les valeurs : on laisse UNE case vide, c'est elle qui est calculee).
 * Tout est pilote par une table de donnees (la partie CORE) : pour ajouter une formule, on ajoute une entree.
 *
 * Basee sur le modele de NumPlay (GPL-3.0) : ce fichier est donc lui aussi sous GPL-3.0.
 * Pas de libc ni de double : uniquement des float (la calculatrice n'a pas de FPU double). */
#include <eadk.h>
#include "../../../launcher/src/gfx.h"
#include "../../../games/common/np_text.h"

#if NP_MODULE
#define np_app_begin()
#define np_app_end() 0
#else
#include "../../../games/common/epsilon_app.h"
#include "../../../games/common/epsilon_files.h"
#ifndef HOST /* (a computer build has no app header) */
const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "ElecForm";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;
#endif
void np_push(int x, int y, int w, int h, const color_t *px) {
  eadk_display_push_rect((eadk_rect_t){(uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h}, px);
}
#endif

#define KEY(k) (1ull << (k))

/* ===================================================================== CORE BEGIN ===== */
#define MAXV 6   /* variables par formule (6 lignes a l'ecran) */
#define TXT 13   /* caracteres saisissables par valeur */

typedef struct {
  const char *sym;  /* symbole affiche ("Lmax") */
  const char *name; /* nom court ("Longueur max") */
  const char *unit; /* unite ("m", "Ohm", "mm²") */
  const char *def;  /* valeur par defaut a l'ouverture ("230"), ou 0 */
} var_t;

enum { E_NONE = 0, E_DIV = 1, E_RANGE = 2 };
/* calcule la variable u a partir des autres (x[] a toutes les valeurs, x[u] est ignoree) ; 0 si ok */
typedef int (*solve_fn)(int u, const float *x, float *out);
typedef float (*aux_fn)(const float *x);

typedef struct {
  const char *title, *formula, *why;
  int n;
  const var_t *v;
  solve_fn solve;
  const char *aux_name, *aux_unit; /* resultat annexe affiche sous les cases (ou 0) */
  aux_fn aux;
} formula_t;

typedef struct {
  const char *title, *sub;
  const formula_t *f;
  int n;
} chapter_t;

static int slen(const char *s) {
  int n = 0;
  while (s[n]) n++;
  return n;
}

/* "12", "0.0225", "-5", "1e-6", "2.5e3" : false si vide ou incorrect */
static bool parse(const char *s, float *out) {
  bool neg = false, dot = false, any = false;
  uint32_t m = 0;
  int digits = 0, dec = 0, ex = 0;
  if (*s == '-') neg = true, s++;
  for (; *s && *s != 'e'; s++) {
    if (*s == '.') {
      if (dot) return false;
      dot = true;
      continue;
    }
    if (*s < '0' || *s > '9') return false;
    any = true;
    if (digits < 9) {
      m = m * 10 + (uint32_t)(*s - '0');
      if (m) digits++;
      if (dot) dec++;
    } else if (!dot) {
      dec--; /* chiffre entier de trop : on garde l'ordre de grandeur */
    }
  }
  if (!any) return false;
  if (*s == 'e') {
    bool eneg = false;
    int nd = 0;
    s++;
    if (*s == '-') eneg = true, s++;
    for (; *s; s++) {
      if (*s < '0' || *s > '9') return false;
      if (nd < 3) ex = ex * 10 + (*s - '0');
      nd++;
    }
    if (!nd) return false;
    if (eneg) ex = -ex;
  }
  int e = ex - dec;
  if (e > 38 || e < -38) return false;
  float v = (float)m;
  if (e < 0) {
    float p = 1.0f;
    for (int i = 0; i < -e; i++) p *= 10.0f;
    v /= p;
  } else {
    for (int i = 0; i < e; i++) v *= 10.0f;
  }
  *out = neg ? -v : v;
  return true;
}

/* 5 chiffres significatifs, sans zeros inutiles : 74.537, 2385.2, 0.0225, 1e-6, 1.2346e6 (o: 16 caracteres) */
static void fmt(float v, char *o) {
  int n = 0;
  if (v != v || v > 3.0e38f || v < -3.0e38f) {
    o[0] = 'E', o[1] = 'r', o[2] = 'r', o[3] = 0;
    return;
  }
  if (v == 0) {
    o[0] = '0', o[1] = 0;
    return;
  }
  if (v < 0) o[n++] = '-', v = -v;
  int e = 0;
  while (v >= 10.0f) v /= 10.0f, e++;
  while (v < 1.0f) v *= 10.0f, e--;
  uint32_t r = (uint32_t)(v * 10000.0f + 0.5f); /* 10000..100000 */
  if (r >= 100000u) r = 10000u, e++;
  char d[5];
  for (int i = 4; i >= 0; i--) d[i] = (char)('0' + r % 10), r /= 10;
  int nd = 5;
  while (nd > 1 && d[nd - 1] == '0') nd--; /* chiffres utiles */
  if (e >= -3 && e <= 5) {
    if (e < 0) {
      o[n++] = '0', o[n++] = '.';
      for (int i = 0; i < -e - 1; i++) o[n++] = '0';
      for (int i = 0; i < nd; i++) o[n++] = d[i];
    } else {
      for (int i = 0; i <= e; i++) o[n++] = i < 5 ? d[i] : '0';
      if (nd > e + 1) {
        o[n++] = '.';
        for (int i = e + 1; i < nd; i++) o[n++] = d[i];
      }
    }
  } else {
    o[n++] = d[0];
    if (nd > 1) {
      o[n++] = '.';
      for (int i = 1; i < nd; i++) o[n++] = d[i];
    }
    o[n++] = 'e';
    if (e < 0) o[n++] = '-', e = -e;
    if (e >= 10) o[n++] = (char)('0' + e / 10);
    o[n++] = (char)('0' + e % 10);
  }
  o[n] = 0;
}

#define NEED(c) \
  do {          \
    if (!(c)) return E_DIV; \
  } while (0)

/* ---- R = rho L / S */
static int s_cable(int u, const float *x, float *o) {
  float R = x[0], rho = x[1], L = x[2], S = x[3];
  switch (u) {
    case 0: NEED(S != 0); *o = rho * L / S; break;
    case 1: NEED(L != 0); *o = R * S / L; break;
    case 2: NEED(rho != 0); *o = R * S / rho; break;
    default: NEED(R != 0); *o = rho * L / R; break;
  }
  return E_NONE;
}

/* ---- TT : IDn (mA) <= UL / Ra */
static int s_tt(int u, const float *x, float *o) {
  float idn = x[0], ul = x[1], ra = x[2];
  switch (u) {
    case 0: NEED(ra != 0); *o = 1000.0f * ul / ra; break;
    case 1: *o = idn * ra / 1000.0f; break;
    default: NEED(idn != 0); *o = 1000.0f * ul / idn; break;
  }
  return E_NONE;
}

/* ---- TN : Id = 0.8 U0 / (Rph + RPE) */
static int s_tn(int u, const float *x, float *o) {
  float id = x[0], u0 = x[1], rph = x[2], rpe = x[3];
  switch (u) {
    case 0: NEED(rph + rpe != 0); *o = 0.8f * u0 / (rph + rpe); break;
    case 1: *o = id * (rph + rpe) / 0.8f; break;
    case 2:
      NEED(id != 0);
      *o = 0.8f * u0 / id - rpe;
      if (*o < 0) return E_RANGE;
      break;
    default:
      NEED(id != 0);
      *o = 0.8f * u0 / id - rph;
      if (*o < 0) return E_RANGE;
      break;
  }
  return E_NONE;
}
static float a_tn(const float *x) { return x[3] * x[0]; } /* Uc = RPE x Id */

/* ---- TN : Lmax = 0.8 U0 Sph / (rho (1 + Sph/SPE) Ia) */
static int s_lmax(int u, const float *x, float *o) {
  float L = x[0], u0 = x[1], sph = x[2], spe = x[3], rho = x[4], ia = x[5];
  switch (u) {
    case 0:
      NEED(rho != 0 && ia != 0 && spe != 0);
      *o = 0.8f * u0 * sph / (rho * (1.0f + sph / spe) * ia);
      break;
    case 1:
      NEED(sph != 0 && spe != 0);
      *o = L * rho * (1.0f + sph / spe) * ia / (0.8f * sph);
      break;
    case 2: {
      NEED(spe != 0);
      float a = L * rho * ia, d = 0.8f * u0 - a / spe;
      if (d <= 0) return E_RANGE;
      *o = a / d;
      break;
    }
    case 3: {
      NEED(rho != 0 && L != 0 && ia != 0);
      float m = 0.8f * u0 * sph / (rho * L * ia) - 1.0f;
      if (m <= 0) return E_RANGE;
      *o = sph / m;
      break;
    }
    case 4:
      NEED(L != 0 && ia != 0 && spe != 0);
      *o = 0.8f * u0 * sph / ((1.0f + sph / spe) * L * ia);
      break;
    default:
      NEED(rho != 0 && L != 0 && spe != 0);
      *o = 0.8f * u0 * sph / (rho * (1.0f + sph / spe) * L);
      break;
  }
  return E_NONE;
}

/* ============================ Les fiches ============================
 * Texte en UTF-8 (accents ok). Pas de lettres grecques ni de racine : "rho", "Ohm", "rac(". */
static const var_t v_cable[] = {{"R", "Résistance", "Ohm", 0},
                                {"rho", "Résistivité", "Ohm.mm²/m", "0.0225"},
                                {"L", "Longueur", "m", 0},
                                {"S", "Section", "mm²", 0}};
static const var_t v_tt[] = {{"IDn", "Sensibilité DDR", "mA", 0}, {"UL", "Tension limite", "V", "50"}, {"RA", "Prise de terre", "Ohm", 0}};
static const var_t v_tn[] = {{"Id", "Courant défaut", "A", 0},
                             {"U0", "Tension simple", "V", "230"},
                             {"Rph", "Résist. phase", "Ohm", 0},
                             {"RPE", "Résist. PE", "Ohm", 0}};
static const var_t v_lmax[] = {{"Lmax", "Longueur max", "m", 0},
                               {"U0", "Tension simple", "V", "230"},
                               {"Sph", "Section phase", "mm²", 0},
                               {"SPE", "Section PE", "mm²", 0},
                               {"rho", "Résistivité", "Ohm.mm²/m", "0.0225"},
                               {"Ia", "Courant Ia", "A", 0}};

static const formula_t slt[] = {
    {"Résistance d'un câble", "R = rho x L / S",
     "Résistance d'un conducteur. Sert à calculer la résistance de la boucle de défaut (phase + PE) avant de calculer le "
     "courant de défaut.\n"
     "rho : cuivre 0,0225 et aluminium 0,036 (Ohm.mm²/m, valeurs Schneider).\n"
     "Section au-dessus de 120 mm² : majorer R de 15 % (150 mm²), 20 % (185 mm²) ou 25 % (240 mm²).",
     4, v_cable, s_cable, 0, 0, 0},
    {"TT : sensibilité du DDR", "IDn <= UL / RA",
     "En schéma TT, le DDR doit couper avant que la tension de contact dépasse UL : 50 V, ou 25 V sur chantier et local "
     "agricole.\n"
     "Laisse IDn vide pour trouver la sensibilité maximale du DDR, ou RA vide pour la prise de terre maximale.\n"
     "Ex : DDR 300 mA et UL 50 V donnent RA max = 166,7 Ohm.",
     3, v_tt, s_tt, 0, 0, 0},
    {"TN : courant de défaut", "Id = 0.8 x U0 / (Rph + RPE)",
     "Courant d'un défaut franc phase-masse en TN. Le disjoncteur doit déclencher : il faut Id >= Ia (seuil magnétique).\n"
     "Le 0,8 tient compte de la chute de tension en amont du circuit.\n"
     "La tension de contact Uc = RPE x Id s'affiche sous les cases.\n"
     "Ex : 35 mm², 60 m : Rph = RPE = 0,0386 Ohm, Id = 2385 A, Uc = 92 V.",
     4, v_tn, s_tn, "Uc", "V", a_tn},
    {"TN : longueur maximale", "Lmax = 0.8 U0 Sph / (rho (1+m) Ia)",
     "Longueur maximale de câble protégée contre les contacts indirects : au-delà, un défaut en bout de ligne est trop faible "
     "pour faire déclencher le disjoncteur.\n"
     "m = Sph / SPE. Industriel : Ia = 1,2 x Im (tolérance 20 %). Domestique courbe C : Ia = Im = 10 x In.\n"
     "Ex : Im 1600 A (Ia 1920 A), 35 mm², m = 1 : Lmax = 74,5 m.",
     6, v_lmax, s_lmax, 0, 0, 0},
};

static const chapter_t chapters[] = {
    {"SLT", "Schémas des liaisons à la terre : TT, TN, IT", slt, (int)(sizeof slt / sizeof slt[0])},
};
#define NCHAP ((int)(sizeof chapters / sizeof chapters[0]))

/* ---- le calcul a partir des cases ---- */
enum { R_OK, R_NEED, R_NONE, R_BAD, R_DIV, R_RANGE };
typedef struct {
  int state;   /* R_* */
  int u;       /* case calculee (R_OK) ou mauvaise case (R_BAD) */
  int count;   /* R_NEED : cases vides en trop + 1 */
  float res;   /* resultat */
  float aux;   /* resultat annexe */
} calc_t;

static void compute(const formula_t *f, char b[][TXT + 1], calc_t *c) {
  float x[MAXV];
  int empty = 0, u = -1;
  c->state = R_NONE, c->u = -1, c->count = 0;
  for (int i = 0; i < f->n; i++) {
    x[i] = 0;
    if (!b[i][0]) {
      empty++, u = i;
    } else if (!parse(b[i], &x[i])) {
      c->state = R_BAD, c->u = i;
      return;
    }
  }
  if (empty == 0) return;
  if (empty > 1) {
    c->state = R_NEED, c->count = empty - 1;
    return;
  }
  int r = f->solve(u, x, &c->res);
  c->u = u;
  if (r == E_DIV) c->state = R_DIV;
  else if (r) c->state = R_RANGE;
  else {
    c->state = R_OK;
    x[u] = c->res;
    if (f->aux) c->aux = f->aux(x);
  }
}
/* ====================================================================== CORE END ===== */

/* ---------------------------------------------------------------- interface */
#define C_BG HEX(0x0F1A3F)
#define C_HEAD HEX(0x0A1130)
#define C_SEL HEX(0x2A3F85)
#define C_BOX HEX(0x0A1233)
#define C_BOXRES HEX(0x3A3210)
#define C_FORM HEX(0x1F2F6B)
#define C_GOLD HEX(0xFFD34E)
#define C_TXT HEX(0xE8ECFF)
#define C_DIM HEX(0x8D98C4)
#define C_RED HEX(0xFF8A8A)

static color_t strip[SCREEN_W * STRIP_H];

enum { S_CHAP, S_LIST, S_FICHE };
static int scr = S_CHAP, chap_sel, list_sel, list_top, tab, row, wscroll, wmax;
static const formula_t *cur;
static char buf[MAXV][TXT + 1];
static calc_t cs;

static void plot_px(int x, int y, void *ctx) { gfx_fill(x, y, 1, 1, *(color_t *)ctx); }

/* Texte UTF-8 : lettres accentuees (e, a, c...) dessinees avec leur accent, ² et ³ en petit.
 * draw = false : mesure seulement. Renvoie le x de fin. */
static int put(const np_font_t *f, int x, int base, const char *s, color_t c, bool draw) {
  while (*s) {
    if ((uint8_t)*s < 0x80) {
      char t[40];
      int n = 0;
      while (*s && (uint8_t)*s < 0x80 && n < 39) t[n++] = *s++;
      t[n] = 0;
      x = draw ? gfx_text(f, x, base, t, c, 256) : x + gfx_text_width(f, t);
      continue;
    }
    uint32_t cp = np_utf8(&s);
    if (cp == 0xB2 || cp == 0xB3) {
      char t[2] = {cp == 0xB2 ? '2' : '3', 0};
      if (draw) gfx_text(&np_font_small, x + 1, base - 4, t, c, 256);
      x += gfx_text_width(&np_font_small, t) + 1;
      continue;
    }
    char b, b2;
    int acc = np_latin(cp, &b, &b2);
    if (!b || (uint8_t)b < f->first || (uint8_t)b >= f->first + f->count) b = '?', b2 = 0, acc = 0;
    char t[3] = {b, b2, 0};
    if (draw) {
      const np_glyph_t *g = &f->glyphs[(uint8_t)b - f->first];
      gfx_text(f, x, base, t, c, 256);
      if (acc) np_accent(acc, x + g->x + (g->w - 5) / 2, acc == NP_ACC_CEDIL ? base : base + g->y - 3, 1, plot_px, &c);
    }
    x += gfx_text_width(f, t);
  }
  return x;
}

static int clip_t = -10000, clip_b = 10000; /* lignes de base dessinees par para() */

/* Paragraphe aligne a gauche, a la ligne aux mots ; \n = retour a la ligne.
 * y = ligne de base de la premiere ligne ; renvoie celle de la ligne suivante. */
static int para(const np_font_t *f, int x, int y, int w, int lh, const char *s, color_t c, bool draw) {
  int cx = 0;
  while (*s) {
    if (*s == '\n') {
      y += lh, cx = 0, s++;
      continue;
    }
    char wd[48];
    int n = 0;
    const char *p = s;
    while (*p && *p != ' ' && *p != '\n' && n < 47) wd[n++] = *p++;
    wd[n] = 0;
    int ww = put(f, 0, 0, wd, 0, false);
    int sp = cx ? put(f, 0, 0, " ", 0, false) : 0;
    if (cx && cx + sp + ww > w) y += lh, cx = 0, sp = 0;
    if (draw && y >= clip_t && y <= clip_b) put(f, x + cx + sp, y, wd, c, true);
    cx += sp + ww;
    s = p;
    while (*s == ' ') s++;
  }
  return y + lh;
}

#define WHY_Y 118 /* ligne de base de la 1re ligne du texte */
#define WHY_LH 15
#define WHY_BOTTOM 216

static void measure_why(void) {
  int end = para(&np_font_body, 12, WHY_Y, 296, WHY_LH, cur->why, C_TXT, false);
  int over = end - WHY_LH - WHY_BOTTOM;
  wmax = over > 0 ? (over + WHY_LH - 1) / WHY_LH : 0;
  if (wscroll > wmax) wscroll = wmax;
}

static void header(const char *title, const char *sub) {
  gfx_fill(0, 0, SCREEN_W, 40, C_HEAD);
  put(&np_font_title, 10, 27, title, C_GOLD, true);
  if (sub) put(&np_font_small, 312 - put(&np_font_small, 0, 0, sub, 0, false), 25, sub, C_DIM, true);
}

static void footer(const char *msg, color_t c) {
  gfx_fill(0, 222, SCREEN_W, 18, C_HEAD);
  put(&np_font_small, 8, 235, msg, c, true);
}

static void menu_rows(int n, int top, int sel, const char *(*title)(int), const char *(*sub)(int)) {
  for (int i = top; i < n && i < top + 5; i++) {
    int y = 46 + (i - top) * 36;
    if (i == sel) gfx_rrect(8, y, 304, 33, 9, C_SEL, 256);
    put(&np_font_body, 18, y + 15, title(i), i == sel ? C_GOLD : C_TXT, true);
    put(&np_font_small, 18, y + 28, sub(i), C_DIM, true);
  }
}
static const char *t_chap(int i) { return chapters[i].title; }
static const char *s_chap(int i) { return chapters[i].sub; }
static const char *t_form(int i) { return chapters[chap_sel].f[i].title; }
static const char *s_form(int i) { return chapters[chap_sel].f[i].formula; }

static void draw_row(int i, int y) {
  const var_t *v = &cur->v[i];
  bool sel = i == row, res = cs.state == R_OK && cs.u == i;
  if (sel) gfx_rrect(4, y, 312, 25, 8, C_SEL, 256);
  put(&np_font_body, 10, y + 17, v->sym, sel ? C_GOLD : C_TXT, true);
  put(&np_font_small, 52, y + 16, v->name, C_DIM, true);
  gfx_rrect(140, y + 2, 88, 21, 6, res ? C_BOXRES : C_BOX, 256);
  char t[24];
  if (res) {
    fmt(cs.res, t);
  } else {
    int n = slen(buf[i]);
    for (int k = 0; k <= n; k++) t[k] = buf[i][k];
    if (sel) t[n] = '_', t[n + 1] = 0;
  }
  gfx_text_right(&np_font_body, 222, y + 17, t, res ? C_GOLD : C_TXT, 256);
  put(&np_font_small, 234, y + 16, v->unit, C_DIM, true);
}

static void scene(void *ctx) {
  (void)ctx;
  gfx_fill(0, 0, SCREEN_W, SCREEN_H, C_BG);
  if (scr == S_CHAP) {
    menu_rows(NCHAP, 0, chap_sel, t_chap, s_chap);
    header("ElecForm", "formules d'électrotechnique");
    footer("Haut/Bas : choisir   OK : ouvrir   Retour : quitter", C_DIM);
    return;
  }
  if (scr == S_LIST) {
    menu_rows(chapters[chap_sel].n, list_top, list_sel, t_form, s_form);
    header(chapters[chap_sel].title, 0);
    footer("Haut/Bas : choisir   OK : ouvrir   Retour : chapitres", C_DIM);
    return;
  }
  /* la fiche */
  if (tab == 0) {
    clip_t = 110, clip_b = WHY_BOTTOM;
    para(&np_font_body, 12, WHY_Y - wscroll * WHY_LH, 296, WHY_LH, cur->why, C_TXT, true);
    clip_t = -10000, clip_b = 10000;
    gfx_fill(0, 0, SCREEN_W, 102, C_BG);
    gfx_rrect(10, 66, 300, 28, 8, C_FORM, 256);
    int w = put(&np_font_body, 0, 0, cur->formula, 0, false);
    put(&np_font_body, 160 - w / 2, 85, cur->formula, C_GOLD, true);
  } else {
    for (int i = 0; i < cur->n; i++) draw_row(i, 62 + i * 26);
    if (cs.state == R_OK && cur->aux) {
      char t[24], s[48];
      fmt(cs.aux, t);
      int n = 0;
      for (const char *p = cur->aux_name; *p;) s[n++] = *p++;
      s[n++] = ' ', s[n++] = '=', s[n++] = ' ';
      for (const char *p = t; *p;) s[n++] = *p++;
      s[n++] = ' ';
      for (const char *p = cur->aux_unit; *p;) s[n++] = *p++;
      s[n] = 0;
      put(&np_font_body, 12, 62 + cur->n * 26 + 22, s, C_GOLD, true);
    }
  }
  header(cur->title, 0);
  gfx_fill(0, 40, SCREEN_W, 22, C_HEAD);
  put(&np_font_body, 80 - put(&np_font_body, 0, 0, "À quoi ça sert", 0, false) / 2, 56, "À quoi ça sert", tab == 0 ? C_GOLD : C_DIM, true);
  put(&np_font_body, 240 - put(&np_font_body, 0, 0, "Calcul", 0, false) / 2, 56, "Calcul", tab == 1 ? C_GOLD : C_DIM, true);
  gfx_fill(tab == 0 ? 20 : 180, 59, 120, 3, C_GOLD);
  if (tab == 0) {
    footer(wmax ? "Haut/Bas : défiler   Gauche/Droite : onglet   Retour : liste"
                : "Gauche/Droite : onglet   Retour : liste",
           C_DIM);
  } else if (cs.state == R_NEED) {
    footer("Laisse une seule case vide : c'est elle qui est calculée", C_DIM);
  } else if (cs.state == R_NONE) {
    footer("Efface une case (flèche arrière) pour la calculer", C_DIM);
  } else if (cs.state == R_BAD) {
    footer("Valeur incorrecte dans la case marquée", C_RED);
  } else if (cs.state == R_DIV) {
    footer("Calcul impossible : division par zéro", C_RED);
  } else if (cs.state == R_RANGE) {
    footer("Calcul impossible avec ces valeurs", C_RED);
  } else {
    footer("OK : garder le résultat   Haut/Bas : case   Retour : liste", C_DIM);
  }
}

/* ---- touches ---- */
static const struct {
  uint8_t key;
  char ch;
} keymap[] = {{eadk_key_zero, '0'}, {eadk_key_one, '1'},   {eadk_key_two, '2'}, {eadk_key_three, '3'}, {eadk_key_four, '4'},
              {eadk_key_five, '5'}, {eadk_key_six, '6'},   {eadk_key_seven, '7'}, {eadk_key_eight, '8'}, {eadk_key_nine, '9'},
              {eadk_key_dot, '.'},  {eadk_key_minus, '-'}, {eadk_key_ee, 'e'}};

static void insert_char(char ch) {
  char *b = buf[row];
  int n = slen(b);
  bool has_e = false, has_dot = false;
  for (int i = 0; i < n; i++) has_e |= b[i] == 'e', has_dot |= b[i] == '.';
  if (n >= TXT) return;
  if (ch == '-') {
    if (!(n == 0 || b[n - 1] == 'e')) return;
  } else if (ch == '.') {
    if (has_dot || has_e) return;
  } else if (ch == 'e') {
    if (has_e || n == 0 || b[n - 1] == '-' || b[n - 1] == '.') return;
  }
  b[n] = ch, b[n + 1] = 0;
}

static void open_fiche(const formula_t *f) {
  cur = f, tab = 0, row = 0, wscroll = 0;
  for (int i = 0; i < MAXV; i++) {
    buf[i][0] = 0;
    if (i < f->n && f->v[i].def) {
      int n = 0;
      for (const char *p = f->v[i].def; *p && n < TXT;) buf[i][n++] = *p++;
      buf[i][n] = 0;
    }
  }
  measure_why();
  compute(cur, buf, &cs);
}

/* renvoie -1 pour quitter, 1 pour redessiner */
static int handle(uint64_t hit) {
  bool ok = hit & (KEY(eadk_key_ok) | KEY(eadk_key_exe)), back = hit & KEY(eadk_key_back);
  bool up = hit & KEY(eadk_key_up), dn = hit & KEY(eadk_key_down), lf = hit & KEY(eadk_key_left), rt = hit & KEY(eadk_key_right);
  if (scr == S_CHAP) {
    if (back) return -1;
    if (up) chap_sel = (chap_sel + NCHAP - 1) % NCHAP;
    if (dn) chap_sel = (chap_sel + 1) % NCHAP;
    if (ok) scr = S_LIST, list_sel = list_top = 0;
    return 1;
  }
  if (scr == S_LIST) {
    int n = chapters[chap_sel].n;
    if (back) scr = S_CHAP;
    if (up) list_sel = (list_sel + n - 1) % n;
    if (dn) list_sel = (list_sel + 1) % n;
    if (list_sel < list_top) list_top = list_sel;
    if (list_sel > list_top + 4) list_top = list_sel - 4;
    if (ok) scr = S_FICHE, open_fiche(&chapters[chap_sel].f[list_sel]);
    return 1;
  }
  if (back) {
    scr = S_LIST;
    return 1;
  }
  if (lf) tab = 0;
  if (rt) tab = 1;
  if (tab == 0) {
    if (up && wscroll > 0) wscroll--;
    if (dn && wscroll < wmax) wscroll++;
    return 1;
  }
  if (up) row = (row + cur->n - 1) % cur->n;
  if (dn) row = (row + 1) % cur->n;
  for (unsigned i = 0; i < sizeof keymap / sizeof keymap[0]; i++)
    if (hit & KEY(keymap[i].key)) insert_char(keymap[i].ch);
  if (hit & KEY(eadk_key_backspace)) {
    int n = slen(buf[row]);
    if (n) buf[row][n - 1] = 0;
  }
  if (ok && cs.state == R_OK && cs.u == row) fmt(cs.res, buf[row]);
  compute(cur, buf, &cs);
  return 1;
}

int main(void) {
  np_app_begin();
  color_t *their_strip = gfx_buf; /* (dans NumPlay, celui du lanceur : rendu a la fin) */
  gfx_buf = strip;
  uint64_t held = eadk_keyboard_scan(); /* touches encore enfoncees depuis le lanceur */
  uint32_t rep_at = 0;
  bool dirty = true;
  const uint64_t RK = KEY(eadk_key_up) | KEY(eadk_key_down) | KEY(eadk_key_backspace);
  for (;;) {
    uint64_t k = eadk_keyboard_scan(), hit = k & ~held;
    uint32_t now = (uint32_t)eadk_timing_millis();
    if (k & RK) { /* repetition des fleches et de l'effacement */
      if (hit & RK) rep_at = now + 350;
      else if ((int32_t)(now - rep_at) >= 0) hit |= k & RK, rep_at = now + 70;
    }
    held = k;
    if (k & KEY(eadk_key_home)) break;
    if (hit) {
      int r = handle(hit);
      if (r < 0) break;
      dirty = true;
    }
    if (dirty) gfx_render(scene, 0, 0, SCREEN_H), dirty = false;
    eadk_timing_msleep(20);
  }
  gfx_buf = their_strip;
  return np_app_end();
}
