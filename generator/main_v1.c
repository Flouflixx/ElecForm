/* Partie CORE d'ElecForm (la table des fiches et le calcul), point de depart de gen/gen.py.
 * gen.py y ajoute les fiches generees, puis test.sh en extrait src/core.h. Rien a modifier ici a la main
 * pour ajouter une formule : voir generator/gen/fiches_*.py. */
#include <eadk.h>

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
