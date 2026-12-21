/* ElecForm : formules d'electrotechnique pour la NumWorks.
 *
 * Un menu de chapitres, une liste de formules, et pour chaque formule une fiche a deux onglets :
 *   "A quoi ca sert" (le texte) et "Calcul" (les valeurs : on laisse UNE case vide, c'est elle qui est calculee).
 * Certaines fiches ont un troisieme onglet, "Schema", apres "Calcul" (dessins dans schema.h, liste dans sch_table).
 * Tout est pilote par une table de donnees (la partie CORE) : pour ajouter une formule, on ajoute une entree.
 *
 * Basee sur le modele de NumPlay (GPL-3.0) : ce fichier est donc lui aussi sous GPL-3.0.
 * Pas de libc ni de double : uniquement des float (la calculatrice n'a pas de FPU double). */
#include <eadk.h>
#include "../../../launcher/src/gfx.h"
#include "../../../games/common/np_text.h"
#include "schema.h"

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
#define MAXV 8   /* variables par formule (6 lignes visibles, defilement au-dela) */
#define TXT 13   /* caracteres saisissables par valeur */

typedef struct {
  const char *sym;  /* symbole affiche ("Lmax") */
  const char *name; /* nom court ("Longueur max") */
  const char *unit; /* unite ("m", "Ohm", "mm²") */
  const char *def;  /* valeur par defaut a l'ouverture ("230"), ou 0 */
} var_t;

enum { E_NONE = 0, E_DIV = 1, E_RANGE = 2, E_NOINV = 3 };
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
  const char *const *steps; /* la formule ecrite pour chaque inconnue (0 : pas d'ecriture simple) */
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

#define SQRT(v) __builtin_sqrtf(v)
#define RNG(c) \
  do {         \
    if (c) return E_RANGE; \
  } while (0)

/* ---- solveurs generiques ---- */
/* x0 = k * prod x_i^e_i  (e[i] dans -2..2, e[0] inutilise) */
static int mono_f(int u, const float *x, float *o, float k, const signed char *e, int n) {
  float num = 1.0f, den = 1.0f;
  for (int i = 1; i < n; i++) {
    if (i == u) continue;
    float v = x[i];
    int p = e[i];
    if (p < 0) p = -p;
    float w = p == 2 ? v * v : v;
    if (e[i] > 0) num *= w;
    else den *= w;
  }
  if (u == 0) {
    NEED(den != 0);
    *o = k * num / den;
    return E_NONE;
  }
  /* x0 = k * num * xu^eu / den  =>  xu^eu = x0 * den / (k * num) */
  int eu = e[u];
  float t;
  if (eu > 0) {
    NEED(num != 0 && k != 0);
    t = x[0] * den / (k * num);
  } else {
    NEED(x[0] != 0 && den != 0);
    t = k * num / (x[0] * den);
    /* xu^|eu| = k*num/(x0*den) */
  }
  if (eu == 2 || eu == -2) {
    RNG(t < 0);
    t = SQRT(t);
  }
  *o = t;
  return E_NONE;
}
#define MONO(fn, k, ...) \
  static int fn(int u, const float *x, float *o) { \
    static const signed char e[] = {0, __VA_ARGS__}; \
    return mono_f(u, x, o, k, e, (int)sizeof e); \
  }

/* x0 = c0 + sum c_i x_i  (c[0] inutilise) */
static int lin_f(int u, const float *x, float *o, float c0, const float *c, int n) {
  float s = c0;
  for (int i = 1; i < n; i++)
    if (i != u) s += c[i] * x[i];
  if (u == 0) {
    *o = s;
    return E_NONE;
  }
  NEED(c[u] != 0);
  *o = (x[0] - s) / c[u];
  return E_NONE;
}
#define LIN(fn, c0, ...) \
  static int fn(int u, const float *x, float *o) { \
    static const float c[] = {0.0f, __VA_ARGS__}; \
    return lin_f(u, x, o, c0, c, (int)(sizeof c / sizeof c[0])); \
  }

/* x0^2 = sum s_i x_i^2  (s[0] inutilise) */
static int quad_f(int u, const float *x, float *o, const signed char *s, int n) {
  float t = 0;
  for (int i = 1; i < n; i++)
    if (i != u) t += (float)s[i] * x[i] * x[i];
  if (u == 0) {
    RNG(t < 0);
    *o = SQRT(t);
    return E_NONE;
  }
  NEED(s[u] != 0);
  float d = x[0] * x[0] - t;
  d = d / (float)s[u];
  RNG(d < 0);
  *o = SQRT(d);
  return E_NONE;
}
#define QUAD(fn, ...) \
  static int fn(int u, const float *x, float *o) { \
    static const signed char s[] = {0, __VA_ARGS__}; \
    return quad_f(u, x, o, s, (int)sizeof s); \
  }

/* ---- aides ---- */
static float tn(float c) { return SQRT(1.0f - c * c) / c; }
/* Q = k U I sqrt(1 - cos^2) ; cos est la 4e case */
static int qsin(int u, const float *x, float *o, float k) {
  float Q = x[0], U = x[1], I = x[2], c = x[3];
  if (u == 3) {
    float d = k * U * I;
    NEED(d != 0);
    float s = Q / d;
    RNG(s < 0 || s > 1.0f);
    *o = SQRT(1.0f - s * s);
    return E_NONE;
  }
  RNG(c < -1.0f || c > 1.0f);
  float s = SQRT(1.0f - c * c);
  switch (u) {
    case 0: *o = k * U * I * s; break;
    case 1: NEED(k * I * s != 0); *o = Q / (k * I * s); break;
    default: NEED(k * U * s != 0); *o = Q / (k * U * s); break;
  }
  return E_NONE;
}

/* ---- maths en float, ecrites a la main (pas de libm sur la calculatrice) ----
 * Angles en DEGRES. Precision environ 1e-6. */
typedef union {
  float f;
  uint32_t i;
} fbits_t;
static float m_abs(float x) { return x < 0 ? -x : x; }
static int m_round(float x) { return (int)(x + (x >= 0 ? 0.5f : -0.5f)); }

static float m_exp(float x) {
  if (x > 88.0f) x = 88.0f;
  if (x < -87.0f) return 0.0f;
  int n = m_round(x * 1.44269504f);
  float r = x - (float)n * 0.693359375f + (float)n * 2.12194440e-4f;
  float p = 1.0f + r * (1.0f + r * (0.5f + r * (0.16666667f + r * (0.041666667f + r * (0.0083333333f + r * 0.0013888889f)))));
  fbits_t s;
  s.i = (uint32_t)(n + 127) << 23;
  return p * s.f;
}

/* logarithme neperien, x > 0 */
static float m_log(float x) {
  fbits_t b;
  b.f = x;
  int e = (int)((b.i >> 23) & 255u) - 127;
  b.i = (b.i & 0x007FFFFFu) | 0x3F800000u;
  float m = b.f;
  if (m > 1.41421356f) m *= 0.5f, e++;
  float f = (m - 1.0f) / (m + 1.0f), f2 = f * f;
  float s = f * (2.0f + f2 * (0.66666667f + f2 * (0.4f + f2 * (0.28571429f + f2 * 0.22222222f))));
  return (float)e * 0.693147181f + s;
}
static float m_log10(float x) { return m_log(x) * 0.434294482f; }
static float m_pow10(float x) { return m_exp(x * 2.30258509f); }

/* sin(d) pour d dans [-90, 90] degres */
static float m_sin90(float d) {
  float x = d * 0.0174532925f, x2 = x * x;
  return x * (1.0f + x2 * (-0.16666667f + x2 * (0.0083333333f + x2 * (-1.98412698e-4f + x2 * (2.75573192e-6f + x2 * -2.50521084e-8f)))));
}
static float m_red(float d) { return d - 360.0f * (float)m_round(d * 0.00277777778f); } /* -> [-180, 180] */
static float m_sind(float d) {
  d = m_red(d);
  if (d > 90.0f) d = 180.0f - d;
  else if (d < -90.0f) d = -180.0f - d;
  return m_sin90(d);
}
static float m_cosd(float d) { return m_sin90(90.0f - m_abs(m_red(d))); }

static float m_atand(float x) {
  int neg = x < 0, inv;
  if (neg) x = -x;
  inv = x > 1.0f;
  if (inv) x = 1.0f / x;
  float off = 0.0f;
  if (x > 0.26794919f) {
    x = (x * 1.7320508f - 1.0f) / (1.7320508f + x);
    off = 30.0f;
  }
  float x2 = x * x;
  float a = x * (1.0f + x2 * (-0.33333333f + x2 * (0.2f + x2 * (-0.14285714f + x2 * (0.11111111f + x2 * (-0.09090909f + x2 * 0.07692308f))))));
  float r = off + a * 57.2957795f;
  if (inv) r = 90.0f - r;
  return neg ? -r : r;
}
/* |s| <= 1 */
static float m_asind(float s) {
  float c2 = (1.0f - s) * (1.0f + s);
  if (c2 <= 0) return s < 0 ? -90.0f : 90.0f;
  return m_atand(s / SQRT(c2));
}
static float m_acosd(float c) {
  float s2 = (1.0f - c) * (1.0f + c);
  if (s2 <= 0) return c > 0 ? 0.0f : 180.0f;
  if (c == 0) return 90.0f;
  float t = m_atand(SQRT(s2) / c);
  return c > 0 ? t : 180.0f + t;
}
/* tan en degrees (cos = 0 donne un tres grand nombre) */
static float m_tand(float d) {
  float c = m_cosd(d);
  return m_sind(d) / (c == 0 ? 1e-30f : c);
}

/* ---- aides trigo ---- */
/* x0 = k * x1 * cos(x2)   (x2 en degres) */
static int cosk(int u, const float *x, float *o, float k) {
  float c = m_cosd(x[2]);
  switch (u) {
    case 0: *o = k * x[1] * c; break;
    case 1: NEED(k * c != 0); *o = x[0] / (k * c); break;
    default: {
      NEED(k * x[1] != 0);
      float r = x[0] / (k * x[1]);
      RNG(r < -1.0f || r > 1.0f);
      *o = m_acosd(r);
    } break;
  }
  return E_NONE;
}
/* x0 = k * x1 * (1 + cos(x2)) */
static int cosk1(int u, const float *x, float *o, float k) {
  float c = 1.0f + m_cosd(x[2]);
  switch (u) {
    case 0: *o = k * x[1] * c; break;
    case 1: NEED(k * c != 0); *o = x[0] / (k * c); break;
    default: {
      NEED(k * x[1] != 0);
      float r = x[0] / (k * x[1]) - 1.0f;
      RNG(r < -1.0f || r > 1.0f);
      *o = m_acosd(r);
    } break;
  }
  return E_NONE;
}
/* x0 = k * x1 * sin(x2)  (x2 en degres, resultat de l'inverse entre 0 et 90) */
static int sink(int u, const float *x, float *o, float k) {
  float s = m_sind(x[2]);
  switch (u) {
    case 0: *o = k * x[1] * s; break;
    case 1: NEED(k * s != 0); *o = x[0] / (k * s); break;
    default: {
      NEED(k * x[1] != 0);
      float r = x[0] / (k * x[1]);
      RNG(r < -1.0f || r > 1.0f);
      *o = m_asind(r);
    } break;
  }
  return E_NONE;
}
/* gradateur monophasé, charge R : (Ueff/V)^2 en fonction de l'angle (degres) */
static float grad_f(float a) {
  float q = 1.0f - a * 0.00555555556f + m_sind(2.0f * a) * 0.159154943f;
  return q < 0 ? 0.0f : q;
}
static int gradat(int u, const float *x, float *o) {
  if (u == 0) {
    *o = x[1] * SQRT(grad_f(x[2]));
    return E_NONE;
  }
  if (u == 1) {
    float f = SQRT(grad_f(x[2]));
    NEED(f != 0);
    *o = x[0] / f;
    return E_NONE;
  }
  NEED(x[1] != 0);
  float r = x[0] / x[1];
  RNG(r < 0 || r > 1.0f);
  float t = r * r, lo = 0.0f, hi = 180.0f;
  for (int i = 0; i < 30; i++) {
    float mid = 0.5f * (lo + hi);
    if (grad_f(mid) > t) lo = mid;
    else hi = mid;
  }
  *o = 0.5f * (lo + hi);
  return E_NONE;
}
/* ---- unites au choix (v1.8) : familles emises par gen/units.py ----
 * chaque unite vaut m x 10^p unites de base de sa famille ; une entree {0} termine la famille */
typedef struct {
  const char *u;
  float m;
  signed char p;
} unit_t;
static const unit_t un_tab[] = {
    {"µV", 1.0f, -6}, {"mV", 1.0f, -3}, {"V", 1.0f, 0}, {"kV", 1.0f, 3}, {0, 0, 0},
    {"µA", 1.0f, -6}, {"mA", 1.0f, -3}, {"A", 1.0f, 0}, {"kA", 1.0f, 3}, {0, 0, 0},
    {"mOhm", 1.0f, -3}, {"Ohm", 1.0f, 0}, {"kOhm", 1.0f, 3}, {"MOhm", 1.0f, 6}, {0, 0, 0},
    {"µW", 1.0f, -6}, {"mW", 1.0f, -3}, {"W", 1.0f, 0}, {"kW", 1.0f, 3}, {"MW", 1.0f, 6}, {0, 0, 0},
    {"VA", 1.0f, 0}, {"kVA", 1.0f, 3}, {"MVA", 1.0f, 6}, {0, 0, 0},
    {"var", 1.0f, 0}, {"kvar", 1.0f, 3}, {"Mvar", 1.0f, 6}, {0, 0, 0},
    {"Hz", 1.0f, 0}, {"kHz", 1.0f, 3}, {"MHz", 1.0f, 6}, {0, 0, 0},
    {"µs", 1.0f, -6}, {"ms", 1.0f, -3}, {"s", 1.0f, 0}, {"min", 60.0f, 0}, {"h", 3600.0f, 0}, {0, 0, 0},
    {"nm", 1.0f, -9}, {"µm", 1.0f, -6}, {"mm", 1.0f, -3}, {"cm", 1.0f, -2}, {"m", 1.0f, 0}, {"km", 1.0f, 3}, {0, 0, 0},
    {"mm²", 1.0f, -6}, {"cm²", 1.0f, -4}, {"m²", 1.0f, 0}, {0, 0, 0},
    {"µH", 1.0f, -6}, {"mH", 1.0f, -3}, {"H", 1.0f, 0}, {0, 0, 0},
    {"pF", 1.0f, -12}, {"nF", 1.0f, -9}, {"µF", 1.0f, -6}, {"mF", 1.0f, -3}, {"F", 1.0f, 0}, {0, 0, 0},
    {"J", 1.0f, 0}, {"kJ", 1.0f, 3}, {"MJ", 1.0f, 6}, {"Wh", 3600.0f, 0}, {"kWh", 3600.0f, 3}, {"MWh", 3600.0f, 6}, {0, 0, 0},
    {"µC", 1.0f, -6}, {"mC", 1.0f, -3}, {"C", 1.0f, 0}, {0, 0, 0},
    {"mAh", 1.0f, -3}, {"Ah", 1.0f, 0}, {0, 0, 0},
    {"mN.m", 1.0f, -3}, {"N.m", 1.0f, 0}, {"kN.m", 1.0f, 3}, {0, 0, 0},
    {"mN", 1.0f, -3}, {"N", 1.0f, 0}, {"kN", 1.0f, 3}, {0, 0, 0},
    {"Pa", 1.0f, 0}, {"hPa", 1.0f, 2}, {"kPa", 1.0f, 3}, {"bar", 1.0f, 5}, {"MPa", 1.0f, 6}, {0, 0, 0},
    {"µWb", 1.0f, -6}, {"mWb", 1.0f, -3}, {"Wb", 1.0f, 0}, {0, 0, 0},
    {"µT", 1.0f, -6}, {"mT", 1.0f, -3}, {"T", 1.0f, 0}, {0, 0, 0},
    {"g", 1.0f, -3}, {"kg", 1.0f, 0}, {"t", 1.0f, 3}, {0, 0, 0},
    {"m/s", 1.0f, 0}, {"km/h", 0.277777778f, 0}, {0, 0, 0},
    {"rad/s", 1.0f, 0}, {"tr/min", 0.104719755f, 0}, {"tr/s", 6.28318531f, 0}, {0, 0, 0},
    {"deg", 1.0f, 0}, {"rad", 57.2957795f, 0}, {0, 0, 0},
    {"l/s", 1.0f, -3}, {"m3/h", 0.000277777778f, 0}, {"m3/s", 1.0f, 0}, {0, 0, 0},
    {"W/m²", 1.0f, 0}, {"kW/m²", 1.0f, 3}, {0, 0, 0},
    {"Ohm.mm²/m", 1.0f, 0}, {"µOhm.m", 1.0f, 0}, {"Ohm.m", 1.0f, 6}, {0, 0, 0},
    {"J/mol", 1.0f, 0}, {"kJ/mol", 1.0f, 3}, {0, 0, 0},
    {"J/kg", 1.0f, 0}, {"kJ/kg", 1.0f, 3}, {"MJ/kg", 1.0f, 6}, {0, 0, 0},
};
/* ---- unites au choix (v1.8) : valeur tapee dans l'unite choisie -> valeur dans l'unite de la fiche ---- */
static bool un_eq(const char *a, const char *f) { /* a : unite de la table ("µF"), f : unite de la fiche ("uF") */
  while (*a && *f) {
    if ((uint8_t)a[0] == 0xC2 && (uint8_t)a[1] == 0xB5) {
      if (*f != 'u') return false;
      a += 2, f++;
      continue;
    }
    if (*a != *f) return false;
    a++, f++;
  }
  return !*a && !*f;
}
#define UN_N ((int)(sizeof un_tab / sizeof un_tab[0]))
/* indice dans un_tab de l'unite de la fiche, ou -1 (pas d'autre unite possible) */
static int un_find(const char *unit) {
  if (!unit || !unit[0]) return -1;
  for (int i = 0; i < UN_N; i++)
    if (un_tab[i].u && un_eq(un_tab[i].u, unit)) return i;
  return -1;
}
/* l'unite suivante (d = 1) ou precedente (d = -1) de la meme famille, en boucle */
static int un_next(int i, int d) {
  int a = i, b = i;
  while (a > 0 && un_tab[a - 1].u) a--;
  while (un_tab[b + 1].u) b++;
  i += d;
  return i < a ? b : i > b ? a : i;
}
static float un_pow10(int e) {
  float r = 1.0f;
  for (; e > 0; e--) r *= 10.0f;
  for (; e < 0; e++) r /= 10.0f;
  return r;
}
/* facteur : 1 (unite s) = k (unite b) */
static float un_factor(int s, int b) {
  if (s < 0 || b < 0 || s == b) return 1.0f;
  return un_tab[s].m / un_tab[b].m * un_pow10(un_tab[s].p - un_tab[b].p);
}
/* le nombre t (tape dans l'unite s) ecrit dans l'unite b : decalage de la virgule sur le texte quand
 * c'est un prefixe (aucun arrondi), sinon multiplication (5 chiffres). o : 24 caracteres. */
#define STXT 24
static void un_text(const char *t, int s, int b, char *o) {
  int n = 0;
  if (s < 0 || b < 0 || s == b) {
    while (t[n] && n < STXT - 1) o[n] = t[n], n++;
    o[n] = 0;
    return;
  }
  if (un_tab[s].m != un_tab[b].m) {
    float v;
    if (!parse(t, &v)) v = 0;
    fmt(v * un_factor(s, b), o);
    return;
  }
  /* chiffres significatifs d[] et position de la virgule q : valeur = 0.d x 10^q */
  char d[16];
  int nd = 0, q = 0, ex = 0;
  bool dot = false, neg = false;
  const char *p = t;
  if (*p == '-') neg = true, p++;
  for (; *p && *p != 'e'; p++) {
    if (*p == '.') {
      dot = true;
      continue;
    }
    if (nd == 0 && *p == '0') { /* zero de tete */
      if (dot) q--;
      continue;
    }
    if (nd < 15) d[nd++] = *p;
    if (!dot) q++;
  }
  if (*p == 'e') {
    bool en = false;
    p++;
    if (*p == '-') en = true, p++;
    for (; *p >= '0' && *p <= '9'; p++) ex = ex * 10 + (*p - '0');
    if (en) ex = -ex;
  }
  while (nd > 0 && d[nd - 1] == '0') nd--; /* zeros de fin (la position q les garde) */
  if (!nd) {
    o[0] = '0', o[1] = 0;
    return;
  }
  q += ex + un_tab[s].p - un_tab[b].p;
  if (neg) o[n++] = '-';
  if (q > 6 || q < -3) { /* 4.7e-6 */
    o[n++] = d[0];
    if (nd > 1) {
      o[n++] = '.';
      for (int i = 1; i < nd; i++) o[n++] = d[i];
    }
    int e = q - 1;
    o[n++] = 'e';
    if (e < 0) o[n++] = '-', e = -e;
    if (e >= 10) o[n++] = (char)('0' + e / 10);
    o[n++] = (char)('0' + e % 10);
  } else if (q <= 0) { /* 0.0047 */
    o[n++] = '0', o[n++] = '.';
    for (int i = 0; i < -q; i++) o[n++] = '0';
    for (int i = 0; i < nd; i++) o[n++] = d[i];
  } else { /* 2200, 4.7 */
    for (int i = 0; i < q; i++) o[n++] = i < nd ? d[i] : '0';
    if (nd > q) {
      o[n++] = '.';
      for (int i = q; i < nd; i++) o[n++] = d[i];
    }
  }
  o[n] = 0;
}
/* ---- etapes du calcul (onglet Calcul) : la formule de l'inconnue avec les valeurs des cases ----
 * s : membre de droite de l'ecriture stockee (f->steps[u]) ; o recoit le meme texte, chaque symbole de case
 * remplace par sa valeur telle qu'elle est ecrite dans la case (b), passee dans l'unite de la fiche par un_text, pour ne rien arrondir. Memes regles que gen/steps.py (qui verifie toutes les ecritures) :
 * un mot suivi de "(" est une fonction, "x" entoure d'espaces est le signe multiplie, et pour la case
 * "cos" le " phi" qui suit part avec la valeur. */
static bool st_dig(char c) { return c >= '0' && c <= '9'; }
static bool st_word(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || st_dig(c) || c == '_' || c == '%' || c == '\'';
}
static void steps_line2(const formula_t *f, int u, const char *s, const char (*b)[STXT], char *o, int cap) {
  int n = 0;
  const char *s0 = s;
  while (*s && n < cap - 1) {
    if (st_dig(*s)) { /* nombre : recopie (1e-6 compris) */
      while ((st_dig(*s) || *s == '.') && n < cap - 1) o[n++] = *s++;
      if (*s == 'e' && (st_dig(s[1]) || s[1] == '-')) {
        o[n++] = *s++;
        if (*s == '-' && n < cap - 1) o[n++] = *s++;
        while (st_dig(*s) && n < cap - 1) o[n++] = *s++;
      }
      continue;
    }
    if (!st_word(*s)) {
      o[n++] = *s++;
      continue;
    }
    const char *e = s;
    while (st_word(*e)) e++;
    int len = (int)(e - s), k = -1;
    bool op = len == 1 && *s == 'x' && s > s0 && s[-1] == ' ' && *e == ' ';
    if (*e != '(' && !op)
      for (int i = 0; i < f->n && k < 0; i++) {
        const char *a = f->v[i].sym;
        int j = 0;
        while (j < len && a[j] == s[j]) j++;
        if (j == len && !a[j]) k = i;
      }
    if (k < 0 || k == u) {
      while (s < e && n < cap - 1) o[n++] = *s++;
      continue;
    }
    const char *t = b[k];
    bool neg = t[0] == '-';
    if (neg && n < cap - 1) o[n++] = '(';
    if ((t[neg] == '.') && n < cap - 1) o[n++] = '0'; /* ".5" s'ecrit 0.5 */
    for (const char *p = t; *p && n < cap - 1;) {
      if (p[0] == '-' && p > t && p[-1] != 'e') break;
      o[n++] = *p++;
    }
    if (neg && n < cap - 1) o[n++] = ')';
    if (len == 3 && s[0] == 'c' && s[1] == 'o' && s[2] == 's' && e[0] == ' ' && e[1] == 'p' && e[2] == 'h' &&
        e[3] == 'i' && !st_word(e[4]))
      e += 4;
    s = e;
  }
  o[n] = 0;
}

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
static int lmax_c(int u, const float *x, float *o, float c) {
  float L = x[0], u0 = x[1], sph = x[2], spe = x[3], rho = x[4], ia = x[5];
  switch (u) {
    case 0:
      NEED(rho != 0 && ia != 0 && spe != 0);
      *o = c * u0 * sph / (rho * (1.0f + sph / spe) * ia);
      break;
    case 1:
      NEED(sph != 0 && spe != 0);
      *o = L * rho * (1.0f + sph / spe) * ia / (c * sph);
      break;
    case 2: {
      NEED(spe != 0);
      float a = L * rho * ia, d = c * u0 - a / spe;
      if (d <= 0) return E_RANGE;
      *o = a / d;
      break;
    }
    case 3: {
      NEED(rho != 0 && L != 0 && ia != 0);
      float m = c * u0 * sph / (rho * L * ia) - 1.0f;
      if (m <= 0) return E_RANGE;
      *o = sph / m;
      break;
    }
    case 4:
      NEED(L != 0 && ia != 0 && spe != 0);
      *o = c * u0 * sph / ((1.0f + sph / spe) * L * ia);
      break;
    default:
      NEED(rho != 0 && L != 0 && spe != 0);
      *o = c * u0 * sph / (rho * (1.0f + sph / spe) * L);
      break;
  }
  return E_NONE;
}
static int s_lmax(int u, const float *x, float *o) { return lmax_c(u, x, o, 0.8f); }

/* @@ fiches generees par gen/gen.py : ne pas modifier a la main */

static const var_t v_ohm[] = {{"U", "Tension", "V", 0},
    {"R", "Résistance", "Ohm", 0},
    {"I", "Courant", "A", 0}};
static const var_t v_pcont[] = {{"P", "Puissance", "W", 0},
    {"U", "Tension", "V", 0},
    {"I", "Courant", "A", 0}};
static const var_t v_joule[] = {{"P", "Puissance", "W", 0},
    {"R", "Résistance", "Ohm", 0},
    {"I", "Courant", "A", 0}};
static const var_t v_div[] = {{"Us", "Tension sortie", "V", 0},
    {"Ue", "Tension entrée", "V", 0},
    {"R1", "Résistance 1", "Ohm", 0},
    {"R2", "Résistance 2", "Ohm", 0}};
static const var_t v_par[] = {{"Req", "Équivalente", "Ohm", 0},
    {"R1", "Résistance 1", "Ohm", 0},
    {"R2", "Résistance 2", "Ohm", 0}};
static const var_t v_cq[] = {{"Q", "Charge", "C", 0},
    {"C", "Capacité", "F", 0},
    {"U", "Tension", "V", 0}};
static const var_t v_cw[] = {{"W", "Énergie", "J", 0},
    {"C", "Capacité", "F", 0},
    {"U", "Tension", "V", 0}};
static const var_t v_lw[] = {{"W", "Énergie", "J", 0},
    {"L", "Inductance", "H", 0},
    {"I", "Courant", "A", 0}};
static const var_t v_trc[] = {{"tau", "Constante temps", "s", 0},
    {"R", "Résistance", "Ohm", 0},
    {"C", "Capacité", "F", 0}};
static const var_t v_trl[] = {{"tau", "Constante temps", "s", 0},
    {"L", "Inductance", "H", 0},
    {"R", "Résistance", "Ohm", 0}};
static const var_t v_thev[] = {{"I", "Courant", "A", 0},
    {"Eth", "Tension à vide", "V", 0},
    {"Rth", "Rés. interne", "Ohm", 0},
    {"R", "Charge", "Ohm", 0}};
static const var_t v_champe[] = {{"E", "Champ", "V/m", 0},
    {"U", "Tension", "V", 0},
    {"d", "Distance", "m", 0}};
static const var_t v_ueff[] = {{"Umax", "Valeur max", "V", 0},
    {"U", "Valeur efficace", "V", 0}};
static const var_t v_omega[] = {{"w", "Pulsation", "rad/s", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_freq[] = {{"f", "Fréquence", "Hz", 0},
    {"T", "Période", "s", 0}};
static const var_t v_dephi[] = {{"phi", "Déphasage", "deg", 0},
    {"d", "Décalage", "s", 0},
    {"T", "Période", "s", 0}};
static const var_t v_zohm[] = {{"Z", "Impédance", "Ohm", 0},
    {"U", "Tension eff.", "V", 0},
    {"I", "Courant eff.", "A", 0}};
static const var_t v_zl[] = {{"ZL", "Réactance", "Ohm", 0},
    {"L", "Inductance", "H", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_zc[] = {{"ZC", "Réactance", "Ohm", 0},
    {"C", "Capacité", "uF", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_zrx[] = {{"Z", "Impédance", "Ohm", 0},
    {"R", "Résistance", "Ohm", 0},
    {"X", "Réactance", "Ohm", 0}};
static const var_t v_xser[] = {{"X", "Réactance", "Ohm", 0},
    {"L", "Inductance", "H", 0},
    {"C", "Capacité", "uF", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_rl[] = {{"Z", "Impédance", "Ohm", 0},
    {"R", "Résistance", "Ohm", 0},
    {"L", "Inductance", "H", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_rc[] = {{"Z", "Impédance", "Ohm", 0},
    {"R", "Résistance", "Ohm", 0},
    {"C", "Capacité", "uF", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_f0[] = {{"f0", "Fréq. résonance", "Hz", 0},
    {"L", "Inductance", "H", 0},
    {"C", "Capacité", "uF", 0}};
static const var_t v_q0[] = {{"Q0", "Facteur qualité", "", 0},
    {"R", "Résistance", "Ohm", 0},
    {"L", "Inductance", "H", 0},
    {"C", "Capacité", "uF", 0}};
static const var_t v_joub[] = {{"Ls", "Inductance", "H", 0},
    {"U", "Tension eff.", "V", 0},
    {"I", "Courant eff.", "A", 0},
    {"Rs", "Résist. bobine", "Ohm", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_v3rs[] = {{"Rs", "Résist. bobine", "Ohm", 0},
    {"U", "Tension totale", "V", 0},
    {"UR", "Tension R1", "V", 0},
    {"UB", "Tension bobine", "V", 0},
    {"R1", "Résistance R1", "Ohm", 0}};
static const var_t v_v3ls[] = {{"Ls", "Inductance", "H", 0},
    {"U", "Tension totale", "V", 0},
    {"UR", "Tension R1", "V", 0},
    {"UB", "Tension bobine", "V", 0},
    {"R1", "Résistance R1", "Ohm", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_phicos[] = {{"cos", "cos phi", "", 0},
    {"phi", "Angle phi", "deg", 0}};
static const var_t v_uinst[] = {{"u", "Valeur instant.", "V", 0},
    {"Ueff", "Valeur eff.", "V", 0},
    {"f", "Fréquence", "Hz", "50"},
    {"t", "Instant", "s", 0},
    {"phi", "Phase origine", "deg", "0"}};
static const var_t v_phrl[] = {{"phi", "Déphasage", "deg", 0},
    {"R", "Résistance", "Ohm", 0},
    {"L", "Inductance", "mH", 0},
    {"f", "Fréquence", "Hz", "50"}};
static const var_t v_phrc[] = {{"phi", "Déphasage", "deg", 0},
    {"R", "Résistance", "Ohm", 0},
    {"C", "Capacité", "uF", 0},
    {"f", "Fréquence", "Hz", "50"}};
static const var_t v_phrlc[] = {{"phi", "Déphasage", "deg", 0},
    {"R", "Résistance", "Ohm", 0},
    {"L", "Inductance", "mH", 0},
    {"C", "Capacité", "uF", 0},
    {"f", "Fréquence", "Hz", "50"}};
static const var_t v_fforme[] = {{"F", "Facteur forme", "", 0},
    {"U", "Val. efficace", "V", 0},
    {"Um", "Val. moyenne", "V", 0}};
static const var_t v_ueffdc[] = {{"U", "Eff. AC+DC", "V", 0},
    {"Um", "Moyenne (DC)", "V", 0},
    {"Ua", "Eff. AC", "V", 0}};
static const var_t v_pmono[] = {{"P", "Puissance active", "W", 0},
    {"U", "Tension", "V", 0},
    {"I", "Courant", "A", 0},
    {"cos", "cos phi", "", 0}};
static const var_t v_smono[] = {{"S", "Puiss. apparente", "VA", 0},
    {"U", "Tension", "V", 0},
    {"I", "Courant", "A", 0}};
static const var_t v_ptri[] = {{"P", "Puissance active", "W", 0},
    {"U", "Entre phases", "V", 0},
    {"I", "Courant ligne", "A", 0},
    {"cos", "cos phi", "", 0}};
static const var_t v_stri[] = {{"S", "Puiss. apparente", "VA", 0},
    {"U", "Entre phases", "V", 0},
    {"I", "Courant ligne", "A", 0}};
static const var_t v_spq[] = {{"S", "Puiss. apparente", "VA", 0},
    {"P", "Puiss. active", "W", 0},
    {"Q", "Puiss. réactive", "var", 0},
    {"D", "P. déformante", "var", "0"}};
static const var_t v_qmono[] = {{"Q", "Puiss. réactive", "var", 0},
    {"U", "Tension", "V", 0},
    {"I", "Courant", "A", 0},
    {"cos", "cos phi", "", 0}};
static const var_t v_qtri[] = {{"Q", "Puiss. réactive", "var", 0},
    {"U", "Entre phases", "V", 0},
    {"I", "Courant ligne", "A", 0},
    {"cos", "cos phi", "", 0}};
static const var_t v_relev[] = {{"Qc", "Condensateurs", "kvar", 0},
    {"P", "Puiss. active", "kW", 0},
    {"cos", "cos phi actuel", "", 0},
    {"cos'", "cos phi visé", "", "0.93"}};
static const var_t v_ccond[] = {{"C", "Capacité", "uF", 0},
    {"Qc", "Condensateurs", "kvar", 0},
    {"f", "Fréquence", "Hz", "50"},
    {"U", "Entre phases", "V", "400"}};
static const var_t v_imot[] = {{"I", "Courant ligne", "A", 0},
    {"Pu", "Puiss. utile", "W", 0},
    {"U", "Entre phases", "V", 0},
    {"cos", "cos phi", "", 0},
    {"eta", "Rendement", "", 0}};
static const var_t v_uv[] = {{"U", "Entre phases", "V", 0},
    {"V", "Tension simple", "V", 0}};
static const var_t v_ij[] = {{"I", "Courant ligne", "A", 0},
    {"J", "Courant phase", "A", 0}};
static const var_t v_wat[] = {{"Q", "Puiss. réactive", "var", 0},
    {"P1", "Wattmètre 1", "W", 0},
    {"P2", "Wattmètre 2", "W", 0}};
static const var_t v_fp[] = {{"fp", "Facteur puiss.", "", 0},
    {"P", "P active", "W", 0},
    {"S", "P apparente", "VA", 0}};
static const var_t v_thd[] = {{"THD", "Taux distorsion", "%", 0},
    {"I1", "Fondamental", "A", 0},
    {"I3", "Harmonique 3", "A", "0"},
    {"I5", "Harmonique 5", "A", "0"},
    {"I7", "Harmonique 7", "A", "0"},
    {"I9", "Harmonique 9", "A", "0"}};
static const var_t v_irms[] = {{"Irms", "Courant efficace", "A", 0},
    {"I1", "Fondamental", "A", 0},
    {"THD", "Taux distorsion", "%", 0}};
static const var_t v_lam[] = {{"lam", "Facteur puiss.", "", 0},
    {"cos", "cos phi1", "", 0},
    {"THD", "Taux distorsion", "%", 0}};
static const var_t v_hop[] = {{"Phi", "Flux", "Wb", 0},
    {"N", "Nb de spires", "", 0},
    {"I", "Courant", "A", 0},
    {"R", "Réluctance", "A/Wb", 0}};
static const var_t v_relu[] = {{"R", "Réluctance", "A/Wb", 0},
    {"l", "Longueur", "m", 0},
    {"mur", "Perméab. rel.", "", 0},
    {"S", "Section", "cm²", 0}};
static const var_t v_bind[] = {{"B", "Induction", "T", 0},
    {"Phi", "Flux", "Wb", 0},
    {"S", "Section", "m²", 0}};
static const var_t v_hexc[] = {{"H", "Champ", "A/m", 0},
    {"N", "Nb de spires", "", 0},
    {"I", "Courant", "A", 0},
    {"l", "Longueur", "m", 0}};
static const var_t v_bouch[] = {{"U", "Tension eff.", "V", 0},
    {"N", "Nb de spires", "", 0},
    {"f", "Fréquence", "Hz", "50"},
    {"B", "Induction max", "T", 0},
    {"S", "Section", "cm²", 0}};
static const var_t v_faraday[] = {{"e", "F.é.m.", "V", 0},
    {"N", "Spires", "", 0},
    {"dPhi", "Variation flux", "Wb", 0},
    {"dt", "Durée", "s", 0}};
static const var_t v_blv[] = {{"e", "F.é.m.", "V", 0},
    {"B", "Champ", "T", 0},
    {"l", "Longueur", "m", 0},
    {"v", "Vitesse", "m/s", 0}};
static const var_t v_laplace[] = {{"F", "Force", "N", 0},
    {"B", "Champ", "T", 0},
    {"I", "Courant", "A", 0},
    {"l", "Longueur", "m", 0}};
static const var_t v_lnr[] = {{"L", "Inductance", "H", 0},
    {"N", "Spires", "", 0},
    {"Rm", "Réluctance", "A/Wb", 0}};
static const var_t v_rcc[] = {{"uc", "Tension condo", "V", 0},
    {"E", "Source", "V", 0},
    {"t", "Instant", "s", 0},
    {"R", "Résistance", "Ohm", 0},
    {"C", "Capacité", "uF", 0}};
static const var_t v_rcd[] = {{"uc", "Tension condo", "V", 0},
    {"E", "Tension initiale", "V", 0},
    {"t", "Instant", "s", 0},
    {"R", "Résistance", "Ohm", 0},
    {"C", "Capacité", "uF", 0}};
static const var_t v_rlmont[] = {{"i", "Courant", "A", 0},
    {"U", "Tension", "V", 0},
    {"R", "Résistance", "Ohm", 0},
    {"L", "Inductance", "mH", 0},
    {"t", "Instant", "s", 0}};
static const var_t v_ech1[] = {{"s", "Valeur à t", "", 0},
    {"sinf", "Valeur finale", "", 0},
    {"t", "Instant", "s", 0},
    {"tau", "Constante tau", "s", 0}};
static const var_t v_taurc[] = {{"tau", "Constante tau", "s", 0},
    {"R", "Résistance", "Ohm", 0},
    {"C", "Capacité", "uF", 0}};
static const var_t v_taurl[] = {{"tau", "Constante tau", "s", 0},
    {"L", "Inductance", "mH", 0},
    {"R", "Résistance", "Ohm", 0}};
static const var_t v_gdbv[] = {{"G", "Gain", "dB", 0},
    {"Vs", "Tension sortie", "V", 0},
    {"Ve", "Tension entrée", "V", 0}};
static const var_t v_gdbp[] = {{"G", "Gain", "dB", 0},
    {"Ps", "Puiss. sortie", "W", 0},
    {"Pe", "Puiss. entrée", "W", 0}};
static const var_t v_plg[] = {{"G", "Gain", "dB", 0},
    {"f", "Fréquence", "Hz", 0},
    {"fc", "Fréq. coupure", "Hz", 0}};
static const var_t v_plp[] = {{"phi", "Phase", "deg", 0},
    {"f", "Fréquence", "Hz", 0},
    {"fc", "Fréq. coupure", "Hz", 0}};
static const var_t v_fcrc[] = {{"fc", "Fréq. coupure", "Hz", 0},
    {"R", "Résistance", "Ohm", 0},
    {"C", "Capacité", "uF", 0}};
static const var_t v_fcrl[] = {{"fc", "Fréq. coupure", "Hz", 0},
    {"R", "Résistance", "Ohm", 0},
    {"L", "Inductance", "mH", 0}};
static const var_t v_mrlc[] = {{"m", "Amortissement", "", 0},
    {"R", "Résistance", "Ohm", 0},
    {"L", "Inductance", "H", 0},
    {"C", "Capacité", "uF", 0}};
static const var_t v_d2ord[] = {{"D", "Dépassement", "%", 0},
    {"m", "Amortissement", "", 0}};
static const var_t v_tp2ord[] = {{"Tp", "Pseudo-période", "s", 0},
    {"w0", "Pulsation propre", "rad/s", 0},
    {"m", "Amortissement", "", 0}};
static const var_t v_wp[] = {{"W", "Énergie", "J", 0},
    {"m", "Masse", "kg", 0},
    {"h", "Hauteur", "m", 0}};
static const var_t v_ec[] = {{"Ec", "Énergie", "J", 0},
    {"m", "Masse", "kg", 0},
    {"v", "Vitesse", "m/s", 0}};
static const var_t v_ecr[] = {{"Ec", "Énergie", "J", 0},
    {"J", "Inertie", "kg.m²", 0},
    {"w", "Vitesse angul.", "rad/s", 0}};
static const var_t v_wt[] = {{"W", "Énergie", "J", 0},
    {"T", "Couple", "N.m", 0},
    {"th", "Angle", "rad", 0}};
static const var_t v_pet[] = {{"P", "Puissance", "W", 0},
    {"E", "Énergie", "J", 0},
    {"t", "Durée", "s", 0}};
static const var_t v_pfv[] = {{"P", "Puissance", "W", 0},
    {"F", "Force", "N", 0},
    {"v", "Vitesse", "m/s", 0}};
static const var_t v_ptw[] = {{"P", "Puissance", "W", 0},
    {"T", "Couple", "N.m", 0},
    {"w", "Vitesse angul.", "rad/s", 0}};
static const var_t v_wn[] = {{"w", "Vitesse angul.", "rad/s", 0},
    {"N", "Vitesse", "tr/min", 0}};
static const var_t v_vwr[] = {{"v", "Vitesse", "m/s", 0},
    {"w", "Vitesse angul.", "rad/s", 0},
    {"R", "Rayon", "m", 0}};
static const var_t v_eta[] = {{"eta", "Rendement", "", 0},
    {"Pu", "Puiss. utile", "W", 0},
    {"Pa", "Puiss. absorbée", "W", 0}};
static const var_t v_lev[] = {{"P", "Puissance", "W", 0},
    {"m", "Masse", "kg", 0},
    {"V", "Vitesse", "m/s", 0},
    {"eta", "Rendement", "", "1"}};
static const var_t v_pomp[] = {{"P", "Puissance", "W", 0},
    {"q", "Débit", "l/s", 0},
    {"h", "Hauteur", "m", 0},
    {"eta", "Rendement", "", 0}};
static const var_t v_hyd[] = {{"P", "Puissance", "W", 0},
    {"Qv", "Débit", "m3/s", 0},
    {"p", "Pression", "Pa", 0}};
static const var_t v_fd[] = {{"F", "Force", "N", 0},
    {"Ec", "Énergie", "J", 0},
    {"d", "Distance", "m", 0}};
static const var_t v_red[] = {{"CC", "Couple sortie", "N.m", 0},
    {"eta", "Rendement", "", 0},
    {"CM", "Couple moteur", "N.m", 0},
    {"K", "Rapport K", "", 0}};
static const var_t v_jram[] = {{"J", "Inertie totale", "kg.m²", 0},
    {"JM", "Inertie moteur", "kg.m²", 0},
    {"JC", "Inertie charge", "kg.m²", 0},
    {"K", "Rapport K", "", 0}};
static const var_t v_tacc[] = {{"t", "Durée", "s", 0},
    {"J", "Inertie", "kg.m²", 0},
    {"w", "Vitesse finale", "rad/s", 0},
    {"Cm", "Couple moteur", "N.m", 0},
    {"Cr", "Couple résist.", "N.m", 0}};
static const var_t v_pfd[] = {{"F", "Force (somme)", "N", 0},
    {"m", "Masse", "kg", 0},
    {"a", "Accélération", "m/s²", 0}};
static const var_t v_mua_v[] = {{"v", "Vitesse finale", "m/s", 0},
    {"v0", "Vitesse départ", "m/s", "0"},
    {"a", "Accélération", "m/s²", 0},
    {"t", "Durée", "s", 0}};
static const var_t v_mua_d[] = {{"d", "Distance", "m", 0},
    {"a", "Accélération", "m/s²", 0},
    {"t", "Durée", "s", 0}};
static const var_t v_moment[] = {{"T", "Moment", "N.m", 0},
    {"F", "Force", "N", 0},
    {"d", "Bras de levier", "m", 0}};
static const var_t v_jcyl[] = {{"J", "Inertie", "kg.m²", 0},
    {"m", "Masse", "kg", 0},
    {"R", "Rayon", "m", 0}};
static const var_t v_cquad[] = {{"T2", "Couple à n2", "N.m", 0},
    {"T1", "Couple à n1", "N.m", 0},
    {"n2", "Vitesse 2", "tr/min", 0},
    {"n1", "Vitesse 1", "tr/min", 0}};
static const var_t v_fcharge[] = {{"Fc", "Facteur charge", "", 0},
    {"E", "Énergie produite", "kWh", 0},
    {"Pn", "Puiss. nominale", "kW", 0},
    {"t", "Durée", "h", "8760"}};
static const var_t v_kelvin[] = {{"T", "Absolue", "K", 0},
    {"theta", "Celsius", "degC", 0}};
static const var_t v_qmc[] = {{"Q", "Énergie", "J", 0},
    {"m", "Masse", "kg", 0},
    {"c", "Capacité massique", "J/kg/K", "4185"},
    {"dT", "Élévation", "K", 0}};
static const var_t v_qml[] = {{"Q", "Énergie", "J", 0},
    {"m", "Masse", "kg", 0},
    {"L", "Chaleur latente", "J/kg", "334000"}};
static const var_t v_tchauf[] = {{"t", "Durée", "s", 0},
    {"m", "Masse", "kg", 0},
    {"c", "Capacité massique", "J/kg/K", "4185"},
    {"dT", "Élévation", "K", 0},
    {"P", "Puissance", "W", 0}};
static const var_t v_rthp[] = {{"Rth", "Rés. thermique", "K/W", 0},
    {"e", "Épaisseur", "m", 0},
    {"lam", "Conductivité", "W/m/K", 0},
    {"S", "Surface", "m²", 0}};
static const var_t v_fluxth[] = {{"P", "Flux", "W", 0},
    {"dT", "Écart", "K", 0},
    {"Rth", "Rés. thermique", "K/W", 0}};
static const var_t v_tjonc[] = {{"th", "Température", "degC", 0},
    {"tha", "Ambiante", "degC", "40"},
    {"Rth", "Rés. thermique", "K/W", 0},
    {"P", "Puissance dissipée", "W", 0}};
static const var_t v_tauth[] = {{"tau", "Constante temps", "s", 0},
    {"Rth", "Rés. thermique", "K/W", 0},
    {"Cth", "Capacité therm.", "J/K", 0}};
static const var_t v_stefan[] = {{"P", "Puissance", "W", 0},
    {"eps", "Émissivité", "", "1"},
    {"S", "Surface", "m²", 0},
    {"T", "Température", "K", 0}};
static const var_t v_qv[] = {{"Qv", "Débit", "m3/s", 0},
    {"v", "Vitesse", "m/s", 0},
    {"S", "Section", "m²", 0}};
static const var_t v_qm[] = {{"Qm", "Débit massique", "kg/s", 0},
    {"rho", "Masse volumique", "kg/m3", "1000"},
    {"Qv", "Débit", "m3/s", 0}};
static const var_t v_pfs[] = {{"p", "Pression", "Pa", 0},
    {"F", "Force", "N", 0},
    {"S", "Surface", "m²", 0}};
static const var_t v_rhogh[] = {{"dp", "Écart pression", "Pa", 0},
    {"rho", "Masse volumique", "kg/m3", "1000"},
    {"h", "Hauteur", "m", 0}};
static const var_t v_torri[] = {{"v", "Vitesse", "m/s", 0},
    {"h", "Hauteur", "m", 0}};
static const var_t v_reyn[] = {{"Re", "Reynolds", "", 0},
    {"v", "Vitesse", "m/s", 0},
    {"d", "Diamètre", "m", 0},
    {"nu", "Viscosité cin.", "m²/s", "1e-6"}};
static const var_t v_turb[] = {{"P", "Puiss. électrique", "W", 0},
    {"eta", "Rendement", "", 0},
    {"rho", "Masse volumique", "kg/m3", "1000"},
    {"Qv", "Débit", "m3/s", 0},
    {"H", "Hauteur chute", "m", 0}};
static const var_t v_sbal[] = {{"S", "Surface", "m²", 0},
    {"D", "Diamètre rotor", "m", 0}};
static const var_t v_eol[] = {{"P", "Puissance", "W", 0},
    {"rho", "Masse vol. air", "kg/m3", "1.225"},
    {"S", "Surface", "m²", 0},
    {"v", "Vitesse vent", "m/s", 0},
    {"Cp", "Coefficient Cp", "", 0}};
static const var_t v_bq[] = {{"Q", "Capacité", "Ah", 0},
    {"I", "Courant", "A", 0},
    {"t", "Durée", "h", 0}};
static const var_t v_bw[] = {{"W", "Énergie", "Wh", 0},
    {"U", "Tension", "V", 0},
    {"Q", "Capacité", "Ah", 0}};
static const var_t v_bes[] = {{"Es", "Énergie spécif.", "Wh/kg", 0},
    {"U", "Tension", "V", 0},
    {"Q", "Capacité", "Ah", 0},
    {"m", "Masse", "kg", 0}};
static const var_t v_bu[] = {{"U", "Tension bornes", "V", 0},
    {"E", "F.é.m.", "V", 0},
    {"r", "Résist. interne", "Ohm", 0},
    {"I", "Courant", "A", 0}};
static const var_t v_brec[] = {{"t", "Durée", "h", 0},
    {"W", "Énergie", "Wh", 0},
    {"eta", "Rendement", "", 0},
    {"U", "Tension", "V", 0},
    {"I", "Courant", "A", 0}};
static const var_t v_bps[] = {{"Utot", "Tension du pack", "V", 0},
    {"n", "Nb d'éléments", "", 0},
    {"Ucel", "Tension élément", "V", 0}};
static const var_t v_bpp[] = {{"Qtot", "Capacité du pack", "Ah", 0},
    {"n", "Nb d'éléments", "", 0},
    {"Qcel", "Capacité élém.", "Ah", 0}};
static const var_t v_bfar[] = {{"Q", "Charge", "C", 0},
    {"n", "Électrons", "mol", 0},
    {"F", "Faraday", "C/mol", "96485"}};
static const var_t v_cqn[] = {{"Q", "Chaleur", "kJ", 0},
    {"n", "Quantité", "mol", 0},
    {"DcH", "Enthalpie comb.", "kJ/mol", 0}};
static const var_t v_cqm[] = {{"Q", "Chaleur", "MJ", 0},
    {"m", "Masse", "kg", 0},
    {"PCI", "Pouvoir calorif.", "MJ/kg", 0}};
static const var_t v_cdh[] = {{"DrH", "Enthalpie réact.", "kJ/mol", 0},
    {"Hp", "Somme produits", "kJ/mol", 0},
    {"Hr", "Somme réactifs", "kJ/mol", 0}};
static const var_t v_cpth[] = {{"P", "Puissance", "kW", 0},
    {"Q", "Chaleur", "MJ", 0},
    {"t", "Durée", "s", 0}};
static const var_t v_cetath[] = {{"eta", "Rendement", "", 0},
    {"Pm", "P. mécanique", "kW", 0},
    {"Pth", "Puiss. thermique", "kW", 0}};
static const var_t v_phot[] = {{"E", "Énergie", "eV", 0},
    {"lam", "Longueur d'onde", "nm", 0}};
static const var_t v_pvw[] = {{"W", "Production", "kWh/an", 0},
    {"Ens", "Ensoleillement", "kWh/m²/an", 0},
    {"S", "Surface", "m²", 0},
    {"eta", "Rendement", "", 0}};
static const var_t v_pveta[] = {{"eta", "Rendement", "", 0},
    {"P", "Puiss. électrique", "W", 0},
    {"E", "Éclairement", "W/m²", "1000"},
    {"S", "Surface", "m²", 0}};
static const var_t v_lux[] = {{"E", "Éclairement", "lux", 0},
    {"Phi", "Flux lumineux", "lm", 0},
    {"S", "Surface", "m²", 0}};
static const var_t v_d2[] = {{"E", "Éclairement", "lux", 0},
    {"I", "Intensité", "cd", 0},
    {"d", "Distance", "m", 0}};
static const var_t v_eff[] = {{"eta", "Efficacité", "lm/W", 0},
    {"Phi", "Flux lumineux", "lm", 0},
    {"P", "Puissance", "W", 0}};
static const var_t v_amort[] = {{"T", "Amortissement", "ans", 0},
    {"Cout", "Investissement", "EUR", 0},
    {"Gain", "Gain annuel", "EUR/an", 0}};
static const var_t v_pvinc[] = {{"E", "Éclair. du plan", "W/m²", 0},
    {"E0", "Éclair. normal", "W/m²", 0},
    {"alpha", "Angle rayons", "deg", 0}};
static const var_t v_lamf[] = {{"lam", "Longueur d'onde", "m", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_wien[] = {{"lmax", "Lambda max", "m", 0},
    {"T", "Température", "K", 0}};
static const var_t v_cable[] = {{"R", "Résistance", "Ohm", 0},
    {"rho", "Résistivité", "Ohm.mm²/m", "0.0225"},
    {"L", "Longueur", "m", 0},
    {"S", "Section", "mm²", 0}};
static const var_t v_tt[] = {{"IDn", "Sensibilité DDR", "mA", 0},
    {"UL", "Tension limite", "V", "50"},
    {"Ra", "Prise de terre", "Ohm", 0}};
static const var_t v_ttid[] = {{"Id", "Courant défaut", "A", 0},
    {"U0", "Tension simple", "V", "230"},
    {"Rn", "Terre neutre", "Ohm", 0},
    {"Ra", "Terre masses", "Ohm", 0},
    {"Rd", "Résist. défaut", "Ohm", "0"}};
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
static const var_t v_itid[] = {{"Id", "Courant défaut", "A", 0},
    {"U0", "Tension simple", "V", "230"},
    {"Z", "Imp. neutre", "Ohm", "1500"},
    {"Rn", "Terre neutre", "Ohm", "0"},
    {"Ra", "Terre masses", "Ohm", 0}};
static const var_t v_ibm[] = {{"Ib", "Courant d'emploi", "A", 0},
    {"P", "Puissance", "W", 0},
    {"U", "Tension", "V", "230"},
    {"cos", "cos phi", "", "1"}};
static const var_t v_ibt[] = {{"Ib", "Courant d'emploi", "A", 0},
    {"P", "Puissance", "W", 0},
    {"U", "Entre phases", "V", "400"},
    {"cos", "cos phi", "", 0}};
static const var_t v_ibs[] = {{"Ib", "Courant d'emploi", "A", 0},
    {"S", "Puiss. apparente", "VA", 0},
    {"U", "Entre phases", "V", "400"}};
static const var_t v_izf[] = {{"Iz'", "Courant fictif", "A", 0},
    {"In", "Calibre In", "A", 0},
    {"K", "Coefficient K", "", 0}};
static const var_t v_dum[] = {{"dU", "Chute de tension", "V", 0},
    {"rho", "Résistivité", "Ohm.mm²/m", "0.0225"},
    {"L", "Longueur", "m", 0},
    {"S", "Section", "mm²", 0},
    {"cos", "cos phi", "", 0},
    {"Ib", "Courant", "A", 0}};
static const var_t v_dut[] = {{"dU", "Chute de tension", "V", 0},
    {"rho", "Résistivité", "Ohm.mm²/m", "0.0225"},
    {"L", "Longueur", "m", 0},
    {"S", "Section", "mm²", 0},
    {"cos", "cos phi", "", 0},
    {"Ib", "Courant", "A", 0}};
static const var_t v_dup[] = {{"dU%", "Chute relative", "%", 0},
    {"dU", "Chute de tension", "V", 0},
    {"Un", "Tension nomin.", "V", 0}};
static const var_t v_icc3[] = {{"Icc", "Courant cc", "A", 0},
    {"U", "Entre phases", "V", "400"},
    {"Z", "Imp. amont", "Ohm", 0}};
static const var_t v_icc2[] = {{"Icc", "Courant cc", "A", 0},
    {"U", "Entre phases", "V", "400"},
    {"Z", "Imp. amont", "Ohm", 0}};
static const var_t v_icc1[] = {{"Icc", "Courant cc", "A", 0},
    {"V", "Tension simple", "V", "230"},
    {"Z", "Imp. phase", "Ohm", 0},
    {"ZN", "Imp. neutre", "Ohm", 0}};
static const var_t v_i2t[] = {{"S", "Section", "mm²", 0},
    {"I", "Courant cc", "A", 0},
    {"t", "Durée", "s", 0},
    {"k", "Coefficient k", "", "115"}};
static const var_t v_dufull[] = {{"dU", "Chute tension", "V", 0},
    {"b", "1 tri, 2 mono", "", 0},
    {"rho", "Résistivité", "Ohm.mm²/m", "0.0225"},
    {"L", "Longueur", "m", 0},
    {"S", "Section", "mm²", 0},
    {"cos", "cos phi", "", 0},
    {"Ib", "Courant", "A", 0},
    {"lam", "Réactance lin.", "mOhm/m", "0.08"}};
static const var_t v_mtr[] = {{"m", "Rapport", "", 0},
    {"U2", "Au secondaire", "V", 0},
    {"U1", "Au primaire", "V", 0}};
static const var_t v_i12[] = {{"I1", "Courant primaire", "A", 0},
    {"m", "Rapport", "", 0},
    {"I2", "Courant second.", "A", 0}};
static const var_t v_p10[] = {{"P10", "Puiss. à vide", "W", 0},
    {"U1", "Au primaire", "V", 0},
    {"I10", "Courant à vide", "A", 0},
    {"cos", "cos phi10", "", 0}};
static const var_t v_rfer[] = {{"Rf", "Résistance fer", "Ohm", 0},
    {"U1", "Au primaire", "V", 0},
    {"P10", "Pertes fer", "W", 0}};
static const var_t v_xm[] = {{"Xm", "Réact. magnét.", "Ohm", 0},
    {"U1", "Au primaire", "V", 0},
    {"Q10", "Puiss. réactive", "var", 0}};
static const var_t v_rscc[] = {{"Rs", "Résist. ramenée", "Ohm", 0},
    {"P1cc", "Puiss. court-circ.", "W", 0},
    {"I2cc", "Courant second.", "A", 0}};
static const var_t v_zscc[] = {{"Zs", "Imp. ramenée", "Ohm", 0},
    {"m", "Rapport", "", 0},
    {"U1cc", "Tension cc", "V", 0},
    {"I2cc", "Courant second.", "A", 0}};
static const var_t v_xs[] = {{"Xs", "Réactance fuites", "Ohm", 0},
    {"Zs", "Impédance", "Ohm", 0},
    {"Rs", "Résistance", "Ohm", 0}};
static const var_t v_du2[] = {{"dU2", "Chute de tension", "V", 0},
    {"I2", "Courant second.", "A", 0},
    {"Rs", "Résistance", "Ohm", 0},
    {"Xs", "Réactance", "Ohm", 0},
    {"cos", "cos phi charge", "", 0}};
static const var_t v_etatr[] = {{"eta", "Rendement", "", 0},
    {"P2", "Puiss. fournie", "W", 0},
    {"Pfer", "Pertes fer", "W", 0},
    {"Pj", "Pertes Joule", "W", 0}};
static const var_t v_intr[] = {{"In", "Courant nominal", "A", 0},
    {"Sn", "Puiss. apparente", "VA", 0},
    {"U20", "Tension second.", "V", 0}};
static const var_t v_ztr[] = {{"Zt", "Impédance", "Ohm", 0},
    {"ucc", "Tension cc", "", 0},
    {"U20", "Tension second.", "V", 0},
    {"Sn", "Puiss. apparente", "VA", 0}};
static const var_t v_rtr[] = {{"Rt", "Résistance", "Ohm", 0},
    {"Pcu", "Pertes cuivre", "W", 0},
    {"U20", "Tension second.", "V", 0},
    {"Sn", "Puiss. apparente", "VA", 0}};
static const var_t v_icctr[] = {{"Icc", "Courant cc", "A", 0},
    {"In", "Courant nominal", "A", 0},
    {"ucc", "Tension cc", "", 0}};
static const var_t v_snmono[] = {{"Sn", "P apparente", "VA", 0},
    {"U20", "Au secondaire", "V", 0},
    {"I2n", "Courant nominal", "A", 0}};
static const var_t v_mdy[] = {{"m", "Rapport U20/U1", "", 0},
    {"N2", "Spires second.", "", 0},
    {"N1", "Spires primaire", "", 0}};
static const var_t v_mcce[] = {{"E", "F.é.m.", "V", 0},
    {"kPhi", "Constante kPhi", "V.s/rad", 0},
    {"w", "Vitesse angul.", "rad/s", 0}};
static const var_t v_mcct[] = {{"Tem", "Couple", "N.m", 0},
    {"kPhi", "Constante kPhi", "V.s/rad", 0},
    {"I", "Courant induit", "A", 0}};
static const var_t v_mccp[] = {{"Pem", "P. électromag.", "W", 0},
    {"E", "F.é.m.", "V", 0},
    {"I", "Courant induit", "A", 0}};
static const var_t v_mccu[] = {{"U", "Tension induit", "V", 0},
    {"E", "F.é.m.", "V", 0},
    {"R", "Résist. induit", "Ohm", 0},
    {"I", "Courant induit", "A", 0}};
static const var_t v_mccw0[] = {{"w0", "Vitesse à vide", "rad/s", 0},
    {"U", "Tension induit", "V", 0},
    {"kPhi", "Constante kPhi", "V.s/rad", 0}};
static const var_t v_mccpt[] = {{"Tu", "Couple utile", "N.m", 0},
    {"Tem", "Couple Tem", "N.m", 0},
    {"Tp", "Couple de pertes", "N.m", 0}};
static const var_t v_mccet[] = {{"eta", "Rendement", "", 0},
    {"Pu", "Puiss. utile", "W", 0},
    {"U", "Tension induit", "V", 0},
    {"I", "Courant induit", "A", 0}};
static const var_t v_mccid[] = {{"Id", "Courant démar.", "A", 0},
    {"U", "Tension induit", "V", 0},
    {"R", "Résist. induit", "Ohm", 0}};
static const var_t v_mccgen[] = {{"U", "Tension induit", "V", 0},
    {"E", "F.é.m.", "V", 0},
    {"R", "Rés. induit", "Ohm", 0},
    {"I", "Courant", "A", 0}};
static const var_t v_mccser[] = {{"Tem", "Couple", "N.m", 0},
    {"k", "Constante", "N.m/A²", 0},
    {"I", "Courant", "A", 0}};
static const var_t v_mas_ns[] = {{"ns", "Synchronisme", "tr/min", 0},
    {"f", "Fréquence", "Hz", "50"},
    {"p", "Paires de pôles", "", 0}};
static const var_t v_mas_g[] = {{"g", "Glissement", "", 0},
    {"ns", "Synchronisme", "tr/min", 0},
    {"n", "Vitesse rotor", "tr/min", 0}};
static const var_t v_mas_pa[] = {{"Pa", "Puiss. absorbée", "W", 0},
    {"U", "Entre phases", "V", 0},
    {"I", "Courant ligne", "A", 0},
    {"cos", "cos phi", "", 0}};
static const var_t v_mas_ptr[] = {{"Ptr", "Puiss. transmise", "W", 0},
    {"Pa", "Puiss. absorbée", "W", 0},
    {"PJs", "Pertes Joule S", "W", 0},
    {"PFs", "Pertes fer S", "W", 0}};
static const var_t v_mas_pjr[] = {{"PJr", "Pertes Joule R", "W", 0},
    {"g", "Glissement", "", 0},
    {"Ptr", "Puiss. transmise", "W", 0}};
static const var_t v_mas_pm[] = {{"Pm", "P. mécanique", "W", 0},
    {"g", "Glissement", "", 0},
    {"Ptr", "Puiss. transmise", "W", 0}};
static const var_t v_mas_tem[] = {{"Tem", "Couple", "N.m", 0},
    {"Ptr", "Puiss. transmise", "W", 0},
    {"ws", "Synchronisme", "rad/s", 0}};
static const var_t v_mas_pu[] = {{"Pu", "Puiss. utile", "W", 0},
    {"Pm", "P. mécanique", "W", 0},
    {"Pp", "Pertes méca.", "W", 0}};
static const var_t v_mas_tu[] = {{"Tu", "Couple utile", "N.m", 0},
    {"Pu", "Puiss. utile", "W", 0},
    {"w", "Vitesse rotor", "rad/s", 0}};
static const var_t v_mas_eta[] = {{"eta", "Rendement", "", 0},
    {"Pu", "Puiss. utile", "W", 0},
    {"Pa", "Puiss. absorbée", "W", 0}};
static const var_t v_mas_yd[] = {{"Xy", "En étoile", "", 0},
    {"Xd", "En triangle", "", 0}};
static const var_t v_pjs32[] = {{"PJs", "Pertes Joule", "W", 0},
    {"R", "R entre bornes", "Ohm", 0},
    {"I", "Courant ligne", "A", 0}};
static const var_t v_uf[] = {{"U2", "Tension à f2", "V", 0},
    {"U1", "Tension à f1", "V", "400"},
    {"f2", "Fréquence 2", "Hz", 0},
    {"f1", "Fréquence 1", "Hz", "50"}};
static const var_t v_ms_f[] = {{"f", "Fréquence", "Hz", 0},
    {"p", "Paires de pôles", "", 0},
    {"n", "Vitesse", "tr/min", 0}};
static const var_t v_ms_e[] = {{"E", "F.é.m.", "V", 0},
    {"K", "Coeff. de Kapp", "", "2.22"},
    {"N", "Conducteurs", "", 0},
    {"f", "Fréquence", "Hz", "50"},
    {"Phi", "Flux par pôle", "Wb", 0}};
static const var_t v_ms_p[] = {{"P", "Puissance", "W", 0},
    {"V", "Tension simple", "V", 0},
    {"I", "Courant ligne", "A", 0},
    {"cos", "cos phi", "", 0}};
static const var_t v_ms_be[] = {{"E", "F.é.m. à vide", "V", 0},
    {"V", "Tension phase", "V", 0},
    {"I", "Courant", "A", 0},
    {"R", "Résistance", "Ohm", 0},
    {"X", "Réact. synchr.", "Ohm", 0},
    {"cos", "cos phi charge", "", 0}};
static const var_t v_ms_d[] = {{"P", "Puissance", "W", 0},
    {"E", "F.é.m. (phase)", "V", 0},
    {"V", "Tension simple", "V", 0},
    {"X", "Réact. synchr.", "Ohm", 0},
    {"delta", "Angle interne", "deg", 0}};
static const var_t v_ms_pm[] = {{"Pmax", "Puiss. maximale", "W", 0},
    {"E", "F.é.m. (phase)", "V", 0},
    {"V", "Tension simple", "V", 0},
    {"X", "Réact. synchr.", "Ohm", 0}};
static const var_t v_mszs[] = {{"Zs", "Imp. synchrone", "Ohm", 0},
    {"E", "F.é.m. à vide", "V", 0},
    {"Icc", "Courant c.-c.", "A", 0}};
static const var_t v_xsms[] = {{"Zs", "Imp. synchrone", "Ohm", 0},
    {"Xs", "Réact. synchr.", "Ohm", 0},
    {"r", "Résistance", "Ohm", 0}};
static const var_t v_qms[] = {{"Q", "P réactive", "var", 0},
    {"V", "Tension simple", "V", 0},
    {"E", "F.é.m.", "V", 0},
    {"d", "Angle interne", "deg", 0},
    {"X", "Réact. synchr.", "Ohm", 0}};
static const var_t v_alpha[] = {{"alpha", "Rapport cyclique", "", 0},
    {"Ton", "Durée fermé", "s", 0},
    {"T", "Période", "s", 0}};
static const var_t v_hser[] = {{"Um", "Tension moy.", "V", 0},
    {"alpha", "Rapport cyclique", "", 0},
    {"E", "Tension entrée", "V", 0}};
static const var_t v_hond[] = {{"dI", "Ondulation", "A", 0},
    {"alpha", "Rapport cyclique", "", 0},
    {"E", "Tension entrée", "V", 0},
    {"L", "Inductance", "H", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_hondmax[] = {{"dI", "Ondulation max", "A", 0},
    {"E", "Tension entrée", "V", 0},
    {"L", "Inductance", "H", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_h4q[] = {{"Um", "Tension moy.", "V", 0},
    {"alpha", "Rapport cyclique", "", 0},
    {"E", "Tension entrée", "V", 0}};
static const var_t v_hboost[] = {{"Vs", "Tension sortie", "V", 0},
    {"E", "Tension entrée", "V", 0},
    {"alpha", "Rapport cyclique", "", 0}};
static const var_t v_hbooi[] = {{"dI", "Ondulation", "A", 0},
    {"alpha", "Rapport cyclique", "", 0},
    {"E", "Tension entrée", "V", 0},
    {"L", "Inductance", "H", 0},
    {"f", "Fréquence", "Hz", 0}};
static const var_t v_hueff[] = {{"U", "Tension eff.", "V", 0},
    {"alpha", "Rapport cyclique", "", 0},
    {"E", "Tension source", "V", 0}};
static const var_t v_his[] = {{"Is", "Courant source", "A", 0},
    {"alpha", "Rapport cyclique", "", 0},
    {"I", "Courant charge", "A", 0}};
static const var_t v_rfrein[] = {{"R", "Résistance", "Ohm", 0},
    {"U", "Tension bus", "V", 0},
    {"P", "P freinage", "W", 0}};
static const var_t v_rp1[] = {{"Um", "Tension moy.", "V", 0},
    {"V", "Tension eff.", "V", 0}};
static const var_t v_rpd2[] = {{"Um", "Tension moy.", "V", 0},
    {"V", "Tension eff.", "V", 0}};
static const var_t v_rpd3[] = {{"Um", "Tension moy.", "V", 0},
    {"U", "Entre phases", "V", 0}};
static const var_t v_rp3[] = {{"Um", "Tension moy.", "V", 0},
    {"V", "Tension simple", "V", 0}};
static const var_t v_rcharge[] = {{"Um", "Tension moy.", "V", 0},
    {"E", "F.é.m.", "V", 0},
    {"R", "Résistance", "Ohm", 0},
    {"I", "Courant moyen", "A", 0}};
static const var_t v_ri[] = {{"I", "Courant moyen", "A", 0},
    {"Um", "Tension moy.", "V", 0},
    {"R", "Résistance", "Ohm", 0}};
static const var_t v_rpuls[] = {{"fu", "Fréq. redressée", "Hz", 0},
    {"p", "Indice pulsation", "", 0},
    {"f", "Fréq. réseau", "Hz", "50"}};
static const var_t v_rpd2c[] = {{"Um", "Tension moy.", "V", 0},
    {"V", "Tension eff.", "V", 0},
    {"alpha", "Angle de retard", "deg", 0}};
static const var_t v_rpd3c[] = {{"Um", "Tension moy.", "V", 0},
    {"U", "Entre phases", "V", 0},
    {"alpha", "Angle de retard", "deg", 0}};
static const var_t v_rp3c[] = {{"Um", "Tension moy.", "V", 0},
    {"V", "Tension simple", "V", 0},
    {"alpha", "Angle de retard", "deg", 0}};
static const var_t v_rmixte[] = {{"Um", "Tension moy.", "V", 0},
    {"V", "Tension eff.", "V", 0},
    {"alpha", "Angle de retard", "deg", 0}};
static const var_t v_rth1[] = {{"Um", "Tension moy.", "V", 0},
    {"V", "Tension eff.", "V", 0},
    {"alpha", "Angle de retard", "deg", 0}};
static const var_t v_grad[] = {{"Us", "Tension eff.", "V", 0},
    {"V", "Tension réseau", "V", 0},
    {"alpha", "Angle de retard", "deg", 0}};
static const var_t v_pd3iline[] = {{"I", "Eff. en ligne", "A", 0},
    {"Ic", "Courant charge", "A", 0}};
static const var_t v_pd3fp[] = {{"fp", "Facteur puiss.", "", 0},
    {"alpha", "Angle de retard", "deg", 0}};
static const var_t v_ondul[] = {{"t", "Taux d'ondulation", "", 0},
    {"Umax", "Maximum", "V", 0},
    {"Umin", "Minimum", "V", 0},
    {"Um", "Moyenne", "V", 0}};
static const var_t v_trainond[] = {{"P", "P moyenne", "W", 0},
    {"Pmax", "P pleine onde", "W", 0},
    {"n", "Périodes passées", "", 0},
    {"N", "Périodes cycle", "", 0}};
static const var_t v_ondpo[] = {{"V1", "Fondamental eff.", "V", 0},
    {"E", "Tension continue", "V", 0}};
static const var_t v_ondmli1[] = {{"V1", "Fondamental eff.", "V", 0},
    {"r", "Taux modulation", "", 0},
    {"E", "Tension continue", "V", 0}};
static const var_t v_ondmli3[] = {{"V1", "Simple eff.", "V", 0},
    {"r", "Taux modulation", "", 0},
    {"E", "Tension continue", "V", 0}};
static const var_t v_quantum[] = {{"q", "Quantum", "V", 0},
    {"PE", "Pleine échelle", "V", 0},
    {"n", "Nombre de bits", "", 0}};
static const var_t v_shannon[] = {{"fe", "fe minimale", "Hz", 0},
    {"fmax", "Fréquence max", "Hz", 0}};
static const var_t v_t420[] = {{"I", "Courant", "mA", 0},
    {"x", "Mesure", "", 0},
    {"xmin", "Bas d'échelle", "", "0"},
    {"xmax", "Haut d'échelle", "", 0}};
static const var_t v_pt100[] = {{"R", "Résistance", "Ohm", 0},
    {"R0", "R à 0 degrés", "Ohm", "100"},
    {"a", "Coefficient", "1/degC", "3.85e-3"},
    {"theta", "Température", "degC", 0}};
static const var_t v_codeur[] = {{"n", "Vitesse", "tr/min", 0},
    {"f", "Fréq. impulsions", "Hz", 0},
    {"N", "Points par tour", "", 0}};
static const var_t v_tr5[] = {{"tr", "Temps rép. 5%", "s", 0},
    {"tau", "Constante temps", "s", 0}};
static const var_t v_fc[] = {{"fc", "Fréq. coupure", "Hz", 0},
    {"tau", "Constante temps", "s", 0}};
static const var_t v_eps[] = {{"eps", "Erreur statique", "", 0},
    {"K", "Gain boucle ouv.", "", 0}};
static const var_t v_mphi[] = {{"Mphi", "Marge de phase", "deg", 0},
    {"phi", "Phase à 0 dB", "deg", 0}};
static const var_t v_kstat[] = {{"K", "Gain statique", "", 0},
    {"dS", "Variation sortie", "", 0},
    {"dE", "Variation entrée", "", 0}};
static const var_t v_brtau[] = {{"tau", "Constante temps", "s", 0},
    {"t2", "Instant à 40 %", "s", 0},
    {"t1", "Instant à 28 %", "s", 0}};
static const var_t v_brret[] = {{"T", "Retard", "s", 0},
    {"t1", "Instant à 28 %", "s", 0},
    {"t2", "Instant à 40 %", "s", 0}};
static const var_t v_depass[] = {{"D", "Dépassement", "%", 0},
    {"ymax", "Premier pic", "", 0},
    {"yf", "Valeur finale", "", 0}};

MONO(s_ohm, 1.0f, 1, 1)
MONO(s_pcont, 1.0f, 1, 1)
MONO(s_joule, 1.0f, 1, 2)
static int s_div(int u, const float *x, float *o) {
float us=x[0],ue=x[1],r1=x[2],r2=x[3];
switch(u){
 case 0: NEED(r1+r2!=0); *o=ue*r2/(r1+r2); break;
 case 1: NEED(r2!=0); *o=us*(r1+r2)/r2; break;
 case 2: NEED(us!=0); *o=r2*(ue/us-1.0f); break;
 default: NEED(ue-us!=0); *o=us*r1/(ue-us); break;}
return E_NONE;
}
static int s_par(int u, const float *x, float *o) {
float rq=x[0],a=x[1],b=x[2];
switch(u){
 case 0: NEED(a+b!=0); *o=a*b/(a+b); break;
 case 1: NEED(b-rq!=0); *o=rq*b/(b-rq); break;
 default: NEED(a-rq!=0); *o=rq*a/(a-rq); break;}
return E_NONE;
}
MONO(s_cq, 1.0f, 1, 1)
MONO(s_cw, 0.5f, 1, 2)
MONO(s_lw, 0.5f, 1, 2)
MONO(s_trc, 1.0f, 1, 1)
MONO(s_trl, 1.0f, 1, -1)
static int s_thev(int u, const float *x, float *o) {
switch(u){
 case 0: NEED(x[2]+x[3]!=0); *o=x[1]/(x[2]+x[3]); break;
 case 1: *o=x[0]*(x[2]+x[3]); break;
 case 2: NEED(x[0]!=0); *o=x[1]/x[0]-x[3]; break;
 default: NEED(x[0]!=0); *o=x[1]/x[0]-x[2]; break;}
return E_NONE;
}
MONO(s_champe, 1.0f, 1, -1)
MONO(s_ueff, 1.41421356f, 1)
MONO(s_omega, 6.28318531f, 1)
MONO(s_freq, 1.0f, -1)
MONO(s_dephi, 360.0f, 1, -1)
MONO(s_zohm, 1.0f, 1, -1)
MONO(s_zl, 6.28318531f, 1, 1)
MONO(s_zc, 159154.943f, -1, -1)
QUAD(s_zrx, 1, 1)
static int s_xser(int u, const float *x, float *o) {
float X=x[0],L=x[1],C=x[2],f=x[3],w=6.2831855f*f;
switch(u){
 case 0: NEED(C!=0&&w!=0); *o=L*w-1e6f/(C*w); break;
 case 1: NEED(C!=0&&w!=0); *o=(X+1e6f/(C*w))/w; break;
 case 2: {NEED(w!=0); float d=w*L-X; RNG(d<=0); *o=1e6f/(w*d);} break;
 default: {NEED(L!=0&&C!=0); float d=X*X+4.0f*L*1e6f/C; RNG(d<0); *o=(X+SQRT(d))/(2.0f*L)/6.2831855f;} break;}
return E_NONE;
}
static int s_rl(int u, const float *x, float *o) {
float Z=x[0],R=x[1],L=x[2],f=x[3],w=6.2831855f*f,xl=w*L;
switch(u){
 case 0: *o=SQRT(R*R+xl*xl); break;
 case 1: {float d=Z*Z-xl*xl; RNG(d<0); *o=SQRT(d);} break;
 case 2: {NEED(w!=0); float d=Z*Z-R*R; RNG(d<0); *o=SQRT(d)/w;} break;
 default: {NEED(L!=0); float d=Z*Z-R*R; RNG(d<0); *o=SQRT(d)/(6.2831855f*L);} break;}
return E_NONE;
}
static int s_rc(int u, const float *x, float *o) {
float Z=x[0],R=x[1],C=x[2],f=x[3],w=6.2831855f*f;
switch(u){
 case 0: {NEED(w*C!=0); float xc=1e6f/(w*C); *o=SQRT(R*R+xc*xc);} break;
 case 1: {NEED(w*C!=0); float xc=1e6f/(w*C),d=Z*Z-xc*xc; RNG(d<0); *o=SQRT(d);} break;
 case 2: {NEED(w!=0); float d=Z*Z-R*R; RNG(d<=0); *o=1e6f/(w*SQRT(d));} break;
 default: {NEED(C!=0); float d=Z*Z-R*R; RNG(d<=0); *o=1e6f/(6.2831855f*C*SQRT(d));} break;}
return E_NONE;
}
static int s_f0(int u, const float *x, float *o) {
float f0=x[0];
switch(u){
 case 0: {float p=x[1]*x[2]; NEED(p!=0); RNG(p<0); *o=1e3f/(6.2831855f*SQRT(p));} break;
 case 1: {NEED(f0!=0&&x[2]!=0); float a=1e3f/(6.2831855f*f0); *o=a*a/x[2];} break;
 default: {NEED(f0!=0&&x[1]!=0); float a=1e3f/(6.2831855f*f0); *o=a*a/x[1];} break;}
return E_NONE;
}
static int s_q0(int u, const float *x, float *o) {
switch(u){
 case 0: {NEED(x[1]!=0&&x[3]!=0); float t=x[2]/x[3]; RNG(t<0); *o=1e3f*SQRT(t)/x[1];} break;
 case 1: {NEED(x[0]!=0&&x[3]!=0); float t=x[2]/x[3]; RNG(t<0); *o=1e3f*SQRT(t)/x[0];} break;
 case 2: {NEED(x[0]!=0&&x[1]!=0); float a=x[0]*x[1]/1e3f; *o=a*a*x[3];} break;
 default: {NEED(x[0]!=0&&x[1]!=0); float a=x[0]*x[1]/1e3f; *o=x[2]/(a*a);} break;}
return E_NONE;
}
static int s_joub(int u, const float *x, float *o) {
float L=x[0],U=x[1],I=x[2],Rs=x[3],f=x[4],w=6.2831855f*f;
switch(u){
 case 0: {NEED(I!=0&&w!=0); float z=U/I,d=z*z-Rs*Rs; RNG(d<0); *o=SQRT(d)/w;} break;
 case 1: *o=I*SQRT(Rs*Rs+L*L*w*w); break;
 case 2: {float z=SQRT(Rs*Rs+L*L*w*w); NEED(z!=0); *o=U/z;} break;
 case 3: {NEED(I!=0); float z=U/I,d=z*z-L*L*w*w; RNG(d<0); *o=SQRT(d);} break;
 default: {NEED(L!=0&&I!=0); float z=U/I,d=z*z-Rs*Rs; RNG(d<0); *o=SQRT(d)/(6.2831855f*L);} break;}
return E_NONE;
}
static int s_v3rs(int u, const float *x, float *o) {
if(u) return E_NOINV;
NEED(x[2]!=0&&x[3]!=0&&x[4]!=0);
float c=(x[1]*x[1]-x[2]*x[2]-x[3]*x[3])/(2.0f*x[2]*x[3]);
RNG(c>1.0f||c<-1.0f);
*o=x[3]*c*x[4]/x[2];
return E_NONE;
}
static int s_v3ls(int u, const float *x, float *o) {
if(u) return E_NOINV;
NEED(x[2]!=0&&x[3]!=0&&x[4]!=0&&x[5]!=0);
float c=(x[1]*x[1]-x[2]*x[2]-x[3]*x[3])/(2.0f*x[2]*x[3]);
RNG(c>1.0f||c<-1.0f);
float s=SQRT(1.0f-c*c),i=x[2]/x[4];
*o=x[3]*s/(i*6.2831855f*x[5]);
return E_NONE;
}
static int s_phicos(int u, const float *x, float *o) {
if(u==0){*o=m_cosd(x[1]); return E_NONE;}
RNG(x[0]<-1.0f||x[0]>1.0f);
*o=m_acosd(x[0]);
return E_NONE;
}
static int s_uinst(int u, const float *x, float *o) {
if(u>=2) return E_NOINV;
float s=m_sind(360.0f*x[2]*x[3]+x[4]);
if(u==0){*o=1.41421356f*x[1]*s; return E_NONE;}
NEED(s!=0);
*o=x[0]/(1.41421356f*s);
return E_NONE;
}
static int s_phrl(int u, const float *x, float *o) {
if(u==0){NEED(x[1]!=0); *o=m_atand(6.2831855f*x[3]*x[2]*1e-3f/x[1]); return E_NONE;}
RNG(x[0]<=0.0f||x[0]>=90.0f);
float t=m_tand(x[0]);
switch(u){
 case 1: NEED(t!=0); *o=6.2831855f*x[3]*x[2]*1e-3f/t; break;
 case 2: NEED(x[3]!=0); *o=x[1]*t/(6.2831855f*x[3]*1e-3f); break;
 default: NEED(x[2]!=0); *o=x[1]*t/(6.2831855f*x[2]*1e-3f); break;}
return E_NONE;
}
static int s_phrc(int u, const float *x, float *o) {
if(u==0){float d=6.2831855f*x[1]*x[2]*x[3]*1e-6f; NEED(d!=0); *o=-m_atand(1.0f/d); return E_NONE;}
RNG(x[0]>=0.0f||x[0]<=-90.0f);
float t=m_tand(-x[0]);
NEED(t!=0);
float k=159154.943f/t;
switch(u){
 case 1: NEED(x[2]*x[3]!=0); *o=k/(x[2]*x[3]); break;
 case 2: NEED(x[1]*x[3]!=0); *o=k/(x[1]*x[3]); break;
 default: NEED(x[1]*x[2]!=0); *o=k/(x[1]*x[2]); break;}
return E_NONE;
}
static int s_phrlc(int u, const float *x, float *o) {
float w=6.2831855f*x[4];
switch(u){
 case 0: NEED(x[1]!=0&&x[3]!=0&&w!=0); *o=m_atand((w*x[2]*1e-3f-1e6f/(w*x[3]))/x[1]); break;
 case 1: {float t=m_tand(x[0]); NEED(t!=0&&w!=0&&x[3]!=0); *o=(w*x[2]*1e-3f-1e6f/(w*x[3]))/t; RNG(*o<0);} break;
 case 2: NEED(w!=0&&x[3]!=0); *o=(x[1]*m_tand(x[0])+1e6f/(w*x[3]))/w*1e3f; break;
 case 3: {NEED(w!=0); float d=w*x[2]*1e-3f-x[1]*m_tand(x[0]); RNG(d<=0); *o=1e6f/(w*d);} break;
 default: return E_NOINV;}
return E_NONE;
}
MONO(s_fforme, 1.0f, 1, -1)
QUAD(s_ueffdc, 1, 1)
MONO(s_pmono, 1.0f, 1, 1, 1)
MONO(s_smono, 1.0f, 1, 1)
MONO(s_ptri, 1.73205081f, 1, 1, 1)
MONO(s_stri, 1.73205081f, 1, 1)
QUAD(s_spq, 1, 1, 1)
static int s_qmono(int u, const float *x, float *o) {
return qsin(u,x,o,1.0f);
}
static int s_qtri(int u, const float *x, float *o) {
return qsin(u,x,o,1.7320508f);
}
static int s_relev(int u, const float *x, float *o) {
float Qc=x[0],P=x[1],c1=x[2],c2=x[3];
switch(u){
 case 0: RNG(c1<=0||c1>1||c2<=0||c2>1); *o=P*(tn(c1)-tn(c2)); break;
 case 1: {RNG(c1<=0||c1>1||c2<=0||c2>1); float d=tn(c1)-tn(c2); NEED(d!=0); *o=Qc/d;} break;
 case 2: {NEED(P!=0); RNG(c2<=0||c2>1); float t=tn(c2)+Qc/P; *o=1.0f/SQRT(1.0f+t*t);} break;
 default: {NEED(P!=0); RNG(c1<=0||c1>1); float t=tn(c1)-Qc/P; *o=1.0f/SQRT(1.0f+t*t);} break;}
return E_NONE;
}
MONO(s_ccond, 53051647.7f, 1, -1, -2)
MONO(s_imot, 0.577350269f, 1, -1, -1, -1)
MONO(s_uv, 1.73205081f, 1)
MONO(s_ij, 1.73205081f, 1)
LIN(s_wat, 0.0f, 1.73205081f, -1.73205081f)
MONO(s_fp, 1.0f, 1, -1)
static int s_thd(int u, const float *x, float *o) {
float s=0;
if(u==0){NEED(x[1]!=0); for(int i=2;i<6;i++) s+=x[i]*x[i]; *o=100.0f*SQRT(s)/x[1]; return E_NONE;}
if(u==1){NEED(x[0]!=0); for(int i=2;i<6;i++) s+=x[i]*x[i]; *o=100.0f*SQRT(s)/x[0]; return E_NONE;}
float t=x[0]*x[1]/100.0f;
s=t*t;
for(int i=2;i<6;i++) if(i!=u) s-=x[i]*x[i];
RNG(s<0);
*o=SQRT(s);
return E_NONE;
}
static int s_irms(int u, const float *x, float *o) {
switch(u){
 case 0: {float t=x[2]/100.0f; *o=x[1]*SQRT(1.0f+t*t);} break;
 case 1: {float t=x[2]/100.0f; *o=x[0]/SQRT(1.0f+t*t);} break;
 default: {NEED(x[1]!=0); float r=x[0]/x[1]; RNG(r<1.0f); *o=100.0f*SQRT(r*r-1.0f);} break;}
return E_NONE;
}
static int s_lam(int u, const float *x, float *o) {
switch(u){
 case 0: {float t=x[2]/100.0f; *o=x[1]/SQRT(1.0f+t*t);} break;
 case 1: {float t=x[2]/100.0f; *o=x[0]*SQRT(1.0f+t*t); RNG(*o>1.0f);} break;
 default: {NEED(x[0]!=0); float r=x[1]/x[0]; RNG(r<1.0f); *o=100.0f*SQRT(r*r-1.0f);} break;}
return E_NONE;
}
MONO(s_hop, 1.0f, 1, 1, -1)
MONO(s_relu, 7.95774715e+09f, 1, -1, -1)
MONO(s_bind, 1.0f, 1, -1)
MONO(s_hexc, 1.0f, 1, 1, -1)
MONO(s_bouch, 0.000444f, 1, 1, 1, 1)
MONO(s_faraday, 1.0f, 1, 1, -1)
MONO(s_blv, 1.0f, 1, 1, 1)
MONO(s_laplace, 1.0f, 1, 1, 1)
MONO(s_lnr, 1.0f, 2, -1)
static int s_rcc(int u, const float *x, float *o) {
float tau=x[3]*x[4]*1e-6f;
switch(u){
 case 0: NEED(tau!=0); *o=x[1]*(1.0f-m_exp(-x[2]/tau)); break;
 case 1: {NEED(tau!=0); float d=1.0f-m_exp(-x[2]/tau); NEED(d!=0); *o=x[0]/d;} break;
 case 2: {NEED(x[1]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); *o=-tau*m_log(1.0f-q);} break;
 case 3: {NEED(x[1]!=0&&x[4]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); float l=m_log(1.0f-q); NEED(l!=0); *o=-x[2]/(l*x[4]*1e-6f);} break;
 default: {NEED(x[1]!=0&&x[3]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); float l=m_log(1.0f-q); NEED(l!=0); *o=-x[2]/(l*x[3]*1e-6f);} break;}
return E_NONE;
}
static int s_rcd(int u, const float *x, float *o) {
float tau=x[3]*x[4]*1e-6f;
switch(u){
 case 0: NEED(tau!=0); *o=x[1]*m_exp(-x[2]/tau); break;
 case 1: {NEED(tau!=0); *o=x[0]/m_exp(-x[2]/tau);} break;
 case 2: {NEED(x[1]!=0); float q=x[0]/x[1]; RNG(q<=0||q>1.0f); *o=-tau*m_log(q);} break;
 case 3: {NEED(x[1]!=0&&x[4]!=0); float q=x[0]/x[1]; RNG(q<=0||q>1.0f); float l=m_log(q); NEED(l!=0); *o=-x[2]/(l*x[4]*1e-6f);} break;
 default: {NEED(x[1]!=0&&x[3]!=0); float q=x[0]/x[1]; RNG(q<=0||q>1.0f); float l=m_log(q); NEED(l!=0); *o=-x[2]/(l*x[3]*1e-6f);} break;}
return E_NONE;
}
static int s_rlmont(int u, const float *x, float *o) {
if(u==2) return E_NOINV;
switch(u){
 case 0: NEED(x[2]!=0&&x[3]!=0); *o=x[1]/x[2]*(1.0f-m_exp(-x[4]*x[2]/(x[3]*1e-3f))); break;
 case 1: {NEED(x[3]!=0); float d=1.0f-m_exp(-x[4]*x[2]/(x[3]*1e-3f)); NEED(d!=0); *o=x[0]*x[2]/d;} break;
 case 3: {NEED(x[1]!=0&&x[2]!=0); float q=x[0]*x[2]/x[1]; RNG(q<0||q>=1.0f); float l=m_log(1.0f-q); NEED(l!=0); *o=-x[4]*x[2]/(l*1e-3f);} break;
 default: {NEED(x[1]!=0&&x[2]!=0); float q=x[0]*x[2]/x[1]; RNG(q<0||q>=1.0f); *o=-(x[3]*1e-3f/x[2])*m_log(1.0f-q);} break;}
return E_NONE;
}
static int s_ech1(int u, const float *x, float *o) {
switch(u){
 case 0: NEED(x[3]!=0); *o=x[1]*(1.0f-m_exp(-x[2]/x[3])); break;
 case 1: {NEED(x[3]!=0); float d=1.0f-m_exp(-x[2]/x[3]); NEED(d!=0); *o=x[0]/d;} break;
 case 2: {NEED(x[1]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); *o=-x[3]*m_log(1.0f-q);} break;
 default: {NEED(x[1]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); float l=m_log(1.0f-q); NEED(l!=0); *o=-x[2]/l;} break;}
return E_NONE;
}
MONO(s_taurc, 1e-06f, 1, 1)
MONO(s_taurl, 0.001f, 1, -1)
static int s_gdbv(int u, const float *x, float *o) {
switch(u){
 case 0: {NEED(x[2]!=0); float q=x[1]/x[2]; RNG(q<=0); *o=20.0f*m_log10(q);} break;
 case 1: *o=x[2]*m_pow10(x[0]*0.05f); break;
 default: *o=x[1]/m_pow10(x[0]*0.05f); break;}
return E_NONE;
}
static int s_gdbp(int u, const float *x, float *o) {
switch(u){
 case 0: {NEED(x[2]!=0); float q=x[1]/x[2]; RNG(q<=0); *o=10.0f*m_log10(q);} break;
 case 1: *o=x[2]*m_pow10(x[0]*0.1f); break;
 default: *o=x[1]/m_pow10(x[0]*0.1f); break;}
return E_NONE;
}
static int s_plg(int u, const float *x, float *o) {
if(u==0){NEED(x[2]!=0); float r=x[1]/x[2]; *o=-10.0f*m_log10(1.0f+r*r); return E_NONE;}
float a=m_pow10(-x[0]*0.1f)-1.0f;
RNG(x[0]>0||a<0);
if(u==1){*o=x[2]*SQRT(a); return E_NONE;}
NEED(a>0);
*o=x[1]/SQRT(a);
return E_NONE;
}
static int s_plp(int u, const float *x, float *o) {
if(u==0){NEED(x[2]!=0); *o=-m_atand(x[1]/x[2]); return E_NONE;}
RNG(x[0]>0||x[0]<=-90.0f);
float t=m_tand(-x[0]);
if(u==1){*o=x[2]*t; return E_NONE;}
NEED(t!=0);
*o=x[1]/t;
return E_NONE;
}
MONO(s_fcrc, 159154.943f, -1, -1)
MONO(s_fcrl, 159.154943f, 1, -1)
static int s_mrlc(int u, const float *x, float *o) {
float c=x[3]*1e-6f;
switch(u){
 case 0: NEED(x[2]!=0); RNG(c/x[2]<0); *o=0.5f*x[1]*SQRT(c/x[2]); break;
 case 1: NEED(c!=0); RNG(x[2]/c<0); *o=2.0f*x[0]*SQRT(x[2]/c); break;
 case 2: NEED(x[0]!=0); *o=c*x[1]*x[1]/(4.0f*x[0]*x[0]); break;
 default: NEED(x[1]!=0); *o=1e6f*4.0f*x[0]*x[0]*x[2]/(x[1]*x[1]); break;}
return E_NONE;
}
static int s_d2ord(int u, const float *x, float *o) {
if(u==0){RNG(x[1]<0||x[1]>=1.0f); *o=100.0f*m_exp(-3.14159265f*x[1]/SQRT(1.0f-x[1]*x[1]));}
else {RNG(x[0]<=0||x[0]>=100.0f); float l=m_log(x[0]/100.0f); *o=-l/SQRT(9.8696044f+l*l);}
return E_NONE;
}
static int s_tp2ord(int u, const float *x, float *o) {
float k=1.0f-x[2]*x[2];
switch(u){
 case 0: RNG(k<=0); NEED(x[1]!=0); *o=6.28318531f/(x[1]*SQRT(k)); break;
 case 1: RNG(k<=0); NEED(x[0]!=0); *o=6.28318531f/(x[0]*SQRT(k)); break;
 default: {NEED(x[0]*x[1]!=0); float r=6.28318531f/(x[0]*x[1]); float q=1.0f-r*r; RNG(q<0); *o=SQRT(q);} break;}
return E_NONE;
}
MONO(s_wp, 9.81f, 1, 1)
MONO(s_ec, 0.5f, 1, 2)
MONO(s_ecr, 0.5f, 1, 2)
MONO(s_wt, 1.0f, 1, 1)
MONO(s_pet, 1.0f, 1, -1)
MONO(s_pfv, 1.0f, 1, 1)
MONO(s_ptw, 1.0f, 1, 1)
MONO(s_wn, 0.104719755f, 1)
MONO(s_vwr, 1.0f, 1, 1)
MONO(s_eta, 1.0f, 1, -1)
MONO(s_lev, 9.81f, 1, 1, -1)
MONO(s_pomp, 9.81f, 1, 1, -1)
MONO(s_hyd, 1.0f, 1, 1)
MONO(s_fd, 1.0f, 1, -1)
MONO(s_red, 1.0f, 1, 1, -1)
static int s_jram(int u, const float *x, float *o) {
switch(u){
 case 0: NEED(x[3]!=0); *o=x[1]+x[2]/(x[3]*x[3]); break;
 case 1: NEED(x[3]!=0); *o=x[0]-x[2]/(x[3]*x[3]); break;
 case 2: *o=(x[0]-x[1])*x[3]*x[3]; break;
 default: {float d=x[0]-x[1]; NEED(d!=0); d=x[2]/d; RNG(d<0); *o=SQRT(d);} break;}
return E_NONE;
}
static int s_tacc(int u, const float *x, float *o) {
switch(u){
 case 0: {float d=x[3]-x[4]; NEED(d!=0); *o=x[1]*x[2]/d;} break;
 case 1: NEED(x[2]!=0); *o=x[0]*(x[3]-x[4])/x[2]; break;
 case 2: NEED(x[1]!=0); *o=x[0]*(x[3]-x[4])/x[1]; break;
 case 3: NEED(x[0]!=0); *o=x[1]*x[2]/x[0]+x[4]; break;
 default: NEED(x[0]!=0); *o=x[3]-x[1]*x[2]/x[0]; break;}
return E_NONE;
}
MONO(s_pfd, 1.0f, 1, 1)
static int s_mua_v(int u, const float *x, float *o) {
switch(u){
 case 0: *o=x[1]+x[2]*x[3]; break;
 case 1: *o=x[0]-x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[0]-x[1])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[0]-x[1])/x[2]; break;}
return E_NONE;
}
MONO(s_mua_d, 0.5f, 1, 2)
MONO(s_moment, 1.0f, 1, 1)
MONO(s_jcyl, 0.5f, 1, 2)
MONO(s_cquad, 1.0f, 1, 2, -2)
MONO(s_fcharge, 1.0f, 1, -1, -1)
LIN(s_kelvin, 273.15f, 1.0f)
MONO(s_qmc, 1.0f, 1, 1, 1)
MONO(s_qml, 1.0f, 1, 1)
MONO(s_tchauf, 1.0f, 1, 1, 1, -1)
MONO(s_rthp, 1.0f, 1, -1, -1)
MONO(s_fluxth, 1.0f, 1, -1)
static int s_tjonc(int u, const float *x, float *o) {
switch(u){
 case 0: *o=x[1]+x[2]*x[3]; break;
 case 1: *o=x[0]-x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[0]-x[1])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[0]-x[1])/x[2]; break;}
return E_NONE;
}
MONO(s_tauth, 1.0f, 1, 1)
static int s_stefan(int u, const float *x, float *o) {
const float sg=5.670374e-8f; float t4=x[3]*x[3]*x[3]*x[3];
switch(u){
 case 0: *o=x[1]*sg*x[2]*t4; break;
 case 1: NEED(x[2]*t4!=0); *o=x[0]/(sg*x[2]*t4); break;
 case 2: NEED(x[1]*t4!=0); *o=x[0]/(sg*x[1]*t4); break;
 default: {NEED(x[1]*x[2]!=0); float q=x[0]/(sg*x[1]*x[2]); RNG(q<0); *o=SQRT(SQRT(q));} break;}
return E_NONE;
}
MONO(s_qv, 1.0f, 1, 1)
MONO(s_qm, 1.0f, 1, 1)
MONO(s_pfs, 1.0f, 1, -1)
MONO(s_rhogh, 9.81f, 1, 1)
static int s_torri(int u, const float *x, float *o) {
if(u==0){RNG(x[1]<0); *o=SQRT(2.0f*9.81f*x[1]);} else *o=x[0]*x[0]/(2.0f*9.81f);
return E_NONE;
}
MONO(s_reyn, 1.0f, 1, 1, -1)
MONO(s_turb, 9.81f, 1, 1, 1, 1)
MONO(s_sbal, 0.785398163f, 2)
static int s_eol(int u, const float *x, float *o) {
float v3=x[3]*x[3]*x[3];
switch(u){
 case 0: *o=0.5f*x[1]*x[2]*v3*x[4]; break;
 case 1: NEED(x[2]*v3*x[4]!=0); *o=x[0]/(0.5f*x[2]*v3*x[4]); break;
 case 2: NEED(x[1]*v3*x[4]!=0); *o=x[0]/(0.5f*x[1]*v3*x[4]); break;
 case 3: {NEED(x[1]*x[2]*x[4]!=0); float q=x[0]/(0.5f*x[1]*x[2]*x[4]); RNG(q<0); *o=q==0?0.0f:m_exp(m_log(q)/3.0f);} break;
 default: NEED(x[1]*x[2]*v3!=0); *o=x[0]/(0.5f*x[1]*x[2]*v3); break;}
return E_NONE;
}
MONO(s_bq, 1.0f, 1, 1)
MONO(s_bw, 1.0f, 1, 1)
MONO(s_bes, 1.0f, 1, 1, -1)
static int s_bu(int u, const float *x, float *o) {
switch(u){
 case 0: *o=x[1]-x[2]*x[3]; break;
 case 1: *o=x[0]+x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[1]-x[0])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[1]-x[0])/x[2]; break;}
return E_NONE;
}
MONO(s_brec, 1.0f, 1, -1, -1, -1)
MONO(s_bps, 1.0f, 1, 1)
MONO(s_bpp, 1.0f, 1, 1)
MONO(s_bfar, 1.0f, 1, 1)
MONO(s_cqn, 1.0f, 1, 1)
MONO(s_cqm, 1.0f, 1, 1)
LIN(s_cdh, 0.0f, 1.0f, -1.0f)
MONO(s_cpth, 1000.0f, 1, -1)
MONO(s_cetath, 1.0f, 1, -1)
MONO(s_phot, 1239.84198f, -1)
MONO(s_pvw, 1.0f, 1, 1, 1)
MONO(s_pveta, 1.0f, 1, -1, -1)
MONO(s_lux, 1.0f, 1, -1)
MONO(s_d2, 1.0f, 1, -2)
MONO(s_eff, 1.0f, 1, -1)
MONO(s_amort, 1.0f, 1, -1)
static int s_pvinc(int u, const float *x, float *o) {
return sink(u,x,o,1.0f);
}
MONO(s_lamf, 299792458.0f, -1)
MONO(s_wien, 0.002898f, -1)
static int s_ttid(int u, const float *x, float *o) {
float id=x[0],u0=x[1],rn=x[2],ra=x[3],rd=x[4],s=rn+ra+rd;
switch(u){
 case 0: NEED(s!=0); *o=u0/s; break;
 case 1: *o=id*s; break;
 case 2: NEED(id!=0); *o=u0/id-ra-rd; RNG(*o<0); break;
 case 3: NEED(id!=0); *o=u0/id-rn-rd; RNG(*o<0); break;
 default: NEED(id!=0); *o=u0/id-rn-ra; RNG(*o<0); break;}
return E_NONE;
}
static int s_itl1(int u, const float *x, float *o) {
return lmax_c(u,x,o,0.69282032f);
}
static int s_itl2(int u, const float *x, float *o) {
return lmax_c(u,x,o,0.4f);
}
MONO(s_ibm, 1.0f, 1, -1, -1)
MONO(s_ibt, 0.577350269f, 1, -1, -1)
MONO(s_ibs, 0.577350269f, 1, -1)
MONO(s_izf, 1.0f, 1, -1)
MONO(s_dum, 2.0f, 1, 1, -1, 1, 1)
MONO(s_dut, 1.73205081f, 1, 1, -1, 1, 1)
MONO(s_dup, 100.0f, 1, -1)
MONO(s_icc3, 0.577350269f, 1, -1)
MONO(s_icc2, 0.5f, 1, -1)
static int s_icc1(int u, const float *x, float *o) {
switch(u){
 case 0: {float d=x[2]+x[3]; NEED(d!=0); *o=x[1]/d;} break;
 case 1: *o=x[0]*(x[2]+x[3]); break;
 case 2: NEED(x[0]!=0); *o=x[1]/x[0]-x[3]; break;
 default: NEED(x[0]!=0); *o=x[1]/x[0]-x[2]; break;}
return E_NONE;
}
static int s_i2t(int u, const float *x, float *o) {
switch(u){
 case 0: NEED(x[3]!=0); RNG(x[2]<0); *o=x[1]*SQRT(x[2])/x[3]; break;
 case 1: NEED(x[2]>0); *o=x[0]*x[3]/SQRT(x[2]); break;
 case 2: {NEED(x[1]!=0); float r=x[0]*x[3]/x[1]; *o=r*r;} break;
 default: NEED(x[2]>0&&x[0]!=0); *o=x[1]*SQRT(x[2])/x[0]; break;}
return E_NONE;
}
static int s_dufull(int u, const float *x, float *o) {
RNG(x[5]<-1.0f||x[5]>1.0f);
if(u==5) return E_NOINV;
float c=x[5],s=SQRT(1.0f-c*c);
float b=x[1],rho=x[2],L=x[3],S=x[4],Ib=x[6],lam=x[7]*1e-3f;
if(u!=4) NEED(S!=0);
float g=u==4?0.0f:rho*c/S+lam*s;
switch(u){
 case 0: *o=b*Ib*L*g; break;
 case 1: NEED(Ib*L*g!=0); *o=x[0]/(Ib*L*g); break;
 case 2: {NEED(b*Ib*L!=0&&c!=0); float h=x[0]/(b*Ib*L)-lam*s; *o=h*S/c;} break;
 case 3: NEED(b*Ib*g!=0); *o=x[0]/(b*Ib*g); break;
 case 4: {NEED(b*Ib*L!=0); float h=x[0]/(b*Ib*L)-lam*s; NEED(h!=0); *o=rho*c/h; RNG(*o<0);} break;
 case 6: NEED(b*L*g!=0); *o=x[0]/(b*L*g); break;
 default: {NEED(b*Ib*L!=0&&s!=0); float h=x[0]/(b*Ib*L)-rho*c/S; *o=h/(1e-3f*s);} break;}
return E_NONE;
}
MONO(s_mtr, 1.0f, 1, -1)
MONO(s_i12, 1.0f, 1, 1)
MONO(s_p10, 1.0f, 1, 1, 1)
MONO(s_rfer, 1.0f, 2, -1)
MONO(s_xm, 1.0f, 2, -1)
MONO(s_rscc, 1.0f, 1, -2)
MONO(s_zscc, 1.0f, 1, 1, -1)
QUAD(s_xs, 1, -1)
static int s_du2(int u, const float *x, float *o) {
if(u==4) return E_NOINV;
float c=x[4];
RNG(c>1.0f||c<-1.0f);
float s=SQRT(1.0f-c*c);
switch(u){
 case 0: *o=x[1]*(x[2]*c+x[3]*s); break;
 case 1: {float d=x[2]*c+x[3]*s; NEED(d!=0); *o=x[0]/d;} break;
 case 2: NEED(c!=0&&x[1]!=0); *o=(x[0]/x[1]-x[3]*s)/c; break;
 default: NEED(s!=0&&x[1]!=0); *o=(x[0]/x[1]-x[2]*c)/s; break;}
return E_NONE;
}
static int s_etatr(int u, const float *x, float *o) {
switch(u){
 case 0: {float d=x[1]+x[2]+x[3]; NEED(d!=0); *o=x[1]/d;} break;
 case 1: {float d=1.0f-x[0]; NEED(d!=0); *o=x[0]*(x[2]+x[3])/d;} break;
 case 2: NEED(x[0]!=0); *o=x[1]/x[0]-x[1]-x[3]; break;
 default: NEED(x[0]!=0); *o=x[1]/x[0]-x[1]-x[2]; break;}
return E_NONE;
}
MONO(s_intr, 0.577350269f, 1, -1)
MONO(s_ztr, 1.0f, 1, 2, -1)
MONO(s_rtr, 1.0f, 1, 2, -2)
MONO(s_icctr, 1.0f, 1, -1)
MONO(s_snmono, 1.0f, 1, 1)
MONO(s_mdy, 1.73205081f, 1, -1)
MONO(s_mcce, 1.0f, 1, 1)
MONO(s_mcct, 1.0f, 1, 1)
MONO(s_mccp, 1.0f, 1, 1)
static int s_mccu(int u, const float *x, float *o) {
switch(u){
 case 0: *o=x[1]+x[2]*x[3]; break;
 case 1: *o=x[0]-x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[0]-x[1])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[0]-x[1])/x[2]; break;}
return E_NONE;
}
MONO(s_mccw0, 1.0f, 1, -1)
LIN(s_mccpt, 0.0f, 1.0f, -1.0f)
MONO(s_mccet, 1.0f, 1, -1, -1)
MONO(s_mccid, 1.0f, 1, -1)
static int s_mccgen(int u, const float *x, float *o) {
switch(u){
 case 0: *o=x[1]-x[2]*x[3]; break;
 case 1: *o=x[0]+x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[1]-x[0])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[1]-x[0])/x[2]; break;}
return E_NONE;
}
MONO(s_mccser, 1.0f, 1, 2)
MONO(s_mas_ns, 60.0f, 1, -1)
static int s_mas_g(int u, const float *x, float *o) {
switch(u){
 case 0: NEED(x[1]!=0); *o=(x[1]-x[2])/x[1]; break;
 case 1: {float d=1.0f-x[0]; NEED(d!=0); *o=x[2]/d;} break;
 default: *o=x[1]*(1.0f-x[0]); break;}
return E_NONE;
}
LIN(s_mas_ptr, 0.0f, 1.0f, -1.0f, -1.0f)
MONO(s_mas_pjr, 1.0f, 1, 1)
static int s_mas_pm(int u, const float *x, float *o) {
switch(u){
 case 0: *o=(1.0f-x[1])*x[2]; break;
 case 1: NEED(x[2]!=0); *o=1.0f-x[0]/x[2]; break;
 default: {float d=1.0f-x[1]; NEED(d!=0); *o=x[0]/d;} break;}
return E_NONE;
}
MONO(s_mas_tem, 1.0f, 1, -1)
LIN(s_mas_pu, 0.0f, 1.0f, -1.0f)
MONO(s_mas_tu, 1.0f, 1, -1)
MONO(s_mas_yd, 0.333333333f, 1)
MONO(s_pjs32, 1.5f, 1, 2)
MONO(s_uf, 1.0f, 1, 1, -1)
MONO(s_ms_f, 0.0166666667f, 1, 1)
MONO(s_ms_e, 1.0f, 1, 1, 1, 1)
MONO(s_ms_p, 3.0f, 1, 1, 1)
static int s_ms_be(int u, const float *x, float *o) {
if(u>=3) return E_NOINV;
float c=x[5];
RNG(c>1.0f||c<-1.0f);
float s=SQRT(1.0f-c*c),E=x[0],V=x[1],I=x[2],R=x[3],X=x[4];
switch(u){
 case 0: {float a=V*c+R*I,b=V*s+X*I; *o=SQRT(a*a+b*b);} break;
 case 1: {float B=I*(R*c+X*s),C=I*I*(R*R+X*X)-E*E,d=B*B-C; RNG(d<0); *o=-B+SQRT(d); RNG(*o<0);} break;
 default: {float A=R*R+X*X,B=V*(R*c+X*s),d=B*B-A*(V*V-E*E); NEED(A!=0); RNG(d<0); *o=(-B+SQRT(d))/A; RNG(*o<0);} break;}
return E_NONE;
}
static int s_ms_d(int u, const float *x, float *o) {
float s=m_sind(x[4]);
switch(u){
 case 0: NEED(x[3]!=0); *o=3.0f*x[1]*x[2]*s/x[3]; break;
 case 1: NEED(x[2]*s!=0); *o=x[0]*x[3]/(3.0f*x[2]*s); break;
 case 2: NEED(x[1]*s!=0); *o=x[0]*x[3]/(3.0f*x[1]*s); break;
 case 3: NEED(x[0]!=0); *o=3.0f*x[1]*x[2]*s/x[0]; break;
 default: {NEED(x[1]*x[2]!=0); float r=x[0]*x[3]/(3.0f*x[1]*x[2]); RNG(r<-1.0f||r>1.0f); *o=m_asind(r);} break;}
return E_NONE;
}
MONO(s_ms_pm, 3.0f, 1, 1, -1)
MONO(s_mszs, 1.0f, 1, -1)
QUAD(s_xsms, 1, 1)
static int s_qms(int u, const float *x, float *o) {
float v=x[1],e=x[2],cd=m_cosd(x[3]),xs=x[4];
switch(u){
 case 0: NEED(xs!=0); *o=3.0f*v*(e*cd-v)/xs; break;
 case 1: return E_NOINV;
 case 2: NEED(v*cd!=0); *o=(x[0]*xs/(3.0f*v)+v)/cd; break;
 case 3: {NEED(v*e!=0); float c=(x[0]*xs/(3.0f*v)+v)/e; RNG(c<-1.0f||c>1.0f); *o=m_acosd(c);} break;
 default: NEED(x[0]!=0); *o=3.0f*v*(e*cd-v)/x[0]; break;}
return E_NONE;
}
MONO(s_alpha, 1.0f, 1, -1)
MONO(s_hser, 1.0f, 1, 1)
static int s_hond(int u, const float *x, float *o) {
switch(u){
 case 0: NEED(x[3]*x[4]!=0); *o=x[1]*(1.0f-x[1])*x[2]/(x[3]*x[4]); break;
 case 1: {NEED(x[2]!=0); float k=x[0]*x[3]*x[4]/x[2]; RNG(k<0||k>0.25f); *o=(1.0f-SQRT(1.0f-4.0f*k))*0.5f;} break;
 case 2: {float a=x[1]*(1.0f-x[1]); NEED(a!=0); *o=x[0]*x[3]*x[4]/a;} break;
 case 3: {float a=x[1]*(1.0f-x[1]); NEED(a!=0&&x[0]*x[4]!=0); *o=a*x[2]/(x[0]*x[4]);} break;
 default: {float a=x[1]*(1.0f-x[1]); NEED(a!=0&&x[0]*x[3]!=0); *o=a*x[2]/(x[0]*x[3]);} break;}
return E_NONE;
}
MONO(s_hondmax, 0.25f, 1, -1, -1)
static int s_h4q(int u, const float *x, float *o) {
switch(u){
 case 0: *o=(2.0f*x[1]-1.0f)*x[2]; break;
 case 1: NEED(x[2]!=0); *o=(x[0]/x[2]+1.0f)*0.5f; break;
 default: {float d=2.0f*x[1]-1.0f; NEED(d!=0); *o=x[0]/d;} break;}
return E_NONE;
}
static int s_hboost(int u, const float *x, float *o) {
switch(u){
 case 0: {float d=1.0f-x[2]; NEED(d!=0); *o=x[1]/d;} break;
 case 1: *o=x[0]*(1.0f-x[2]); break;
 default: NEED(x[0]!=0); *o=1.0f-x[1]/x[0]; break;}
return E_NONE;
}
MONO(s_hbooi, 1.0f, 1, 1, -1, -1)
static int s_hueff(int u, const float *x, float *o) {
switch(u){
 case 0: RNG(x[1]<0); *o=SQRT(x[1])*x[2]; break;
 case 1: NEED(x[2]!=0); {float q=x[0]/x[2]; *o=q*q;} break;
 default: RNG(x[1]<=0); *o=x[0]/SQRT(x[1]); break;}
return E_NONE;
}
MONO(s_his, 1.0f, 1, 1)
MONO(s_rfrein, 1.0f, 2, -1)
MONO(s_rp1, 0.450158158f, 1)
MONO(s_rpd2, 0.900316316f, 1)
MONO(s_rpd3, 1.35047447f, 1)
MONO(s_rp3, 1.1695452f, 1)
MONO(s_ri, 1.0f, 1, -1)
MONO(s_rpuls, 1.0f, 1, 1)
static int s_rpd2c(int u, const float *x, float *o) {
return cosk(u,x,o,0.900316316f);
}
static int s_rpd3c(int u, const float *x, float *o) {
return cosk(u,x,o,1.35047447f);
}
static int s_rp3c(int u, const float *x, float *o) {
return cosk(u,x,o,1.1695452f);
}
static int s_rmixte(int u, const float *x, float *o) {
return cosk1(u,x,o,0.450158158f);
}
static int s_rth1(int u, const float *x, float *o) {
return cosk1(u,x,o,0.225079079f);
}
static int s_grad(int u, const float *x, float *o) {
return gradat(u,x,o);
}
MONO(s_pd3iline, 0.816496581f, 1)
static int s_pd3fp(int u, const float *x, float *o) {
if(u==0){*o=0.954929659f*m_cosd(x[1]);} else {float c=x[0]/0.954929659f; RNG(c<-1.0f||c>1.0f); *o=m_acosd(c);}
return E_NONE;
}
static int s_ondul(int u, const float *x, float *o) {
switch(u){
 case 0: NEED(x[3]!=0); *o=(x[1]-x[2])/x[3]; break;
 case 1: *o=x[2]+x[0]*x[3]; break;
 case 2: *o=x[1]-x[0]*x[3]; break;
 default: NEED(x[0]!=0); *o=(x[1]-x[2])/x[0]; break;}
return E_NONE;
}
MONO(s_trainond, 1.0f, 1, 1, -1)
MONO(s_ondpo, 0.900316316f, 1)
MONO(s_ondmli1, 0.707106781f, 1, 1)
MONO(s_ondmli3, 0.353553391f, 1, 1)
static int s_quantum(int u, const float *x, float *o) {
switch(u){
 case 0: *o=x[1]/m_exp(x[2]*0.693147181f); break;
 case 1: *o=x[0]*m_exp(x[2]*0.693147181f); break;
 default: {NEED(x[0]!=0); float r=x[1]/x[0]; RNG(r<=0); *o=m_log(r)*1.44269504f;} break;}
return E_NONE;
}
MONO(s_shannon, 2.0f, 1)
static int s_t420(int u, const float *x, float *o) {
float d=x[3]-x[2];
switch(u){
 case 0: NEED(d!=0); *o=4.0f+16.0f*(x[1]-x[2])/d; break;
 case 1: *o=x[2]+(x[0]-4.0f)*d/16.0f; break;
 case 2: {float k=(x[0]-4.0f)/16.0f; NEED(k!=1.0f); *o=(x[1]-k*x[3])/(1.0f-k);} break;
 default: {float k=(x[0]-4.0f)/16.0f; NEED(k!=0); *o=x[2]+(x[1]-x[2])/k;} break;}
return E_NONE;
}
static int s_pt100(int u, const float *x, float *o) {
float k=1.0f+x[2]*x[3];
switch(u){
 case 0: *o=x[1]*k; break;
 case 1: NEED(k!=0); *o=x[0]/k; break;
 case 2: NEED(x[1]*x[3]!=0); *o=(x[0]/x[1]-1.0f)/x[3]; break;
 default: NEED(x[1]*x[2]!=0); *o=(x[0]/x[1]-1.0f)/x[2]; break;}
return E_NONE;
}
MONO(s_codeur, 60.0f, 1, -1)
MONO(s_tr5, 3.0f, 1)
MONO(s_fc, 0.159154943f, -1)
static int s_eps(int u, const float *x, float *o) {
if(u==0){float d=1.0f+x[1]; NEED(d!=0); *o=1.0f/d; return E_NONE;}
NEED(x[0]!=0);
*o=1.0f/x[0]-1.0f;
return E_NONE;
}
LIN(s_mphi, 180.0f, 1.0f)
MONO(s_kstat, 1.0f, 1, -1)
LIN(s_brtau, 0.0f, 5.5f, -5.5f)
LIN(s_brret, 0.0f, 2.8f, -1.8f)
static int s_depass(int u, const float *x, float *o) {
switch(u){
 case 0: NEED(x[2]!=0); *o=100.0f*(x[1]-x[2])/x[2]; break;
 case 1: *o=x[2]*(1.0f+x[0]/100.0f); break;
 default: NEED(1.0f+x[0]/100.0f!=0); *o=x[1]/(1.0f+x[0]/100.0f); break;}
return E_NONE;
}
static float a_zrx(const float *x) { return x[0]!=0?x[1]/x[0]:0.0f; }
static float a_rl(const float *x) { return x[0]!=0?x[1]/x[0]:0.0f; }
static float a_rc(const float *x) { return x[0]!=0?x[1]/x[0]:0.0f; }
static float a_spq(const float *x) { return x[0]!=0?x[1]/x[0]:0.0f; }
static float a_wat(const float *x) { return x[1]+x[2]; }
static float a_rcc(const float *x) { return x[3]*x[4]*1e-6f; }
static float a_rcd(const float *x) { return x[3]*x[4]*1e-6f; }
static float a_rlmont(const float *x) { return x[2]!=0?x[3]*1e-3f/x[2]:0.0f; }
static float a_bu(const float *x) { return x[2]!=0?x[1]/x[2]:0.0f; }
static float a_ttid(const float *x) { return x[3]*x[0]; }
static float a_itid(const float *x) { return x[4]*x[0]; }

static const char *const st_ohm[] = {"U = R x I", "R = U / I", "I = U / R"};
static const char *const st_pcont[] = {"P = U x I", "U = P / I", "I = P / U"};
static const char *const st_joule[] = {"P = R x I²", "R = P / I²", "I = rac(P / R)"};
static const char *const st_div[] = {"Us = Ue x R2 / (R1 + R2)", "Ue = Us x (R1 + R2) / R2", "R1 = R2 x (Ue / Us - 1)", "R2 = Us x R1 / (Ue - Us)"};
static const char *const st_par[] = {"Req = R1 x R2 / (R1 + R2)", "R1 = Req x R2 / (R2 - Req)", "R2 = Req x R1 / (R1 - Req)"};
static const char *const st_cq[] = {"Q = C x U", "C = Q / U", "U = Q / C"};
static const char *const st_cw[] = {"W = 1/2 x C x U²", "C = 2 x W / U²", "U = rac(2 x W / C)"};
static const char *const st_lw[] = {"W = 1/2 x L x I²", "L = 2 x W / I²", "I = rac(2 x W / L)"};
static const char *const st_trc[] = {"tau = R x C", "R = tau / C", "C = tau / R"};
static const char *const st_trl[] = {"tau = L / R", "L = tau x R", "R = L / tau"};
static const char *const st_thev[] = {"I = Eth / (Rth + R)", "Eth = I x (Rth + R)", "Rth = Eth / I - R", "R = Eth / I - Rth"};
static const char *const st_champe[] = {"E = U / d", "U = E x d", "d = U / E"};
static const char *const st_ueff[] = {"Umax = U x rac(2)", "U = Umax / rac(2)"};
static const char *const st_omega[] = {"w = 2 x pi x f", "f = w / (2 x pi)"};
static const char *const st_freq[] = {"f = 1 / T", "T = 1 / f"};
static const char *const st_dephi[] = {"phi = 360 x d / T", "d = phi x T / 360", "T = 360 x d / phi"};
static const char *const st_zohm[] = {"Z = U / I", "U = Z x I", "I = U / Z"};
static const char *const st_zl[] = {"ZL = 2 x pi x f x L", "L = ZL / (2 x pi x f)", "f = ZL / (2 x pi x L)"};
static const char *const st_zc[] = {"ZC = 1 / (2 x pi x C x 1e-6 x f)", "C = 1 / (2 x pi x ZC x f x 1e-6)", "f = 1 / (2 x pi x ZC x C x 1e-6)"};
static const char *const st_zrx[] = {"Z = rac(R² + X²)", "R = rac(Z² - X²)", "X = rac(Z² - R²)"};
static const char *const st_xser[] = {"X = L x 2 x pi x f - 1 / (C x 1e-6 x 2 x pi x f)", "L = (X + 1 / (C x 1e-6 x 2 x pi x f)) / (2 x pi x f)", "C = 1 / (2 x pi x f x (2 x pi x f x L - X) x 1e-6)", "f = (X + rac(X² + 4 x L / (C x 1e-6))) / (4 x pi x L)"};
static const char *const st_rl[] = {"Z = rac(R² + (L x 2 x pi x f)²)", "R = rac(Z² - (L x 2 x pi x f)²)", "L = rac(Z² - R²) / (2 x pi x f)", "f = rac(Z² - R²) / (2 x pi x L)"};
static const char *const st_rc[] = {"Z = rac(R² + (1 / (2 x pi x f x C x 1e-6))²)", "R = rac(Z² - (1 / (2 x pi x f x C x 1e-6))²)", "C = 1 / (2 x pi x f x rac(Z² - R²) x 1e-6)", "f = 1 / (2 x pi x C x 1e-6 x rac(Z² - R²))"};
static const char *const st_f0[] = {"f0 = 1 / (2 x pi x rac(L x C x 1e-6))", "L = 1 / ((2 x pi x f0)² x C x 1e-6)", "C = 1 / ((2 x pi x f0)² x L x 1e-6)"};
static const char *const st_q0[] = {"Q0 = rac(L / (C x 1e-6)) / R", "R = rac(L / (C x 1e-6)) / Q0", "L = (Q0 x R)² x C x 1e-6", "C = L / ((Q0 x R)² x 1e-6)"};
static const char *const st_joub[] = {"Ls = rac((U / I)² - Rs²) / (2 x pi x f)", "U = I x rac(Rs² + (Ls x 2 x pi x f)²)", "I = U / rac(Rs² + (Ls x 2 x pi x f)²)", "Rs = rac((U / I)² - (Ls x 2 x pi x f)²)", "f = rac((U / I)² - Rs²) / (2 x pi x Ls)"};
static const char *const st_v3rs[] = {"Rs = R1 x (U² - UR² - UB²) / (2 x UR²)", 0, 0, 0, 0};
static const char *const st_v3ls[] = {"Ls = UB x rac(1 - ((U² - UR² - UB²) / (2 x UR x UB))²) x R1 / (UR x 2 x pi x f)", 0, 0, 0, 0, 0};
static const char *const st_phicos[] = {"cos phi = cos(phi)", "phi = arccos(cos phi)"};
static const char *const st_uinst[] = {"u = Ueff x rac(2) x sin(360 x f x t + phi)", "Ueff = u / (rac(2) x sin(360 x f x t + phi))", 0, 0, 0};
static const char *const st_phrl[] = {"phi = arctan(2 x pi x f x L x 1e-3 / R)", "R = 2 x pi x f x L x 1e-3 / tan(phi)", "L = R x tan(phi) / (2 x pi x f x 1e-3)", "f = R x tan(phi) / (2 x pi x L x 1e-3)"};
static const char *const st_phrc[] = {"phi = -arctan(1 / (2 x pi x f x R x C x 1e-6))", "R = 1 / (2 x pi x f x C x 1e-6 x tan(-phi))", "C = 1 / (2 x pi x f x R x tan(-phi) x 1e-6)", "f = 1 / (2 x pi x R x C x 1e-6 x tan(-phi))"};
static const char *const st_phrlc[] = {"phi = arctan((2 x pi x f x L x 1e-3 - 1 / (2 x pi x f x C x 1e-6)) / R)", "R = (2 x pi x f x L x 1e-3 - 1 / (2 x pi x f x C x 1e-6)) / tan(phi)", "L = (R x tan(phi) + 1 / (2 x pi x f x C x 1e-6)) / (2 x pi x f x 1e-3)", "C = 1 / (2 x pi x f x (2 x pi x f x L x 1e-3 - R x tan(phi)) x 1e-6)", 0};
static const char *const st_fforme[] = {"F = U / Um", "U = F x Um", "Um = U / F"};
static const char *const st_ueffdc[] = {"U = rac(Um² + Ua²)", "Um = rac(U² - Ua²)", "Ua = rac(U² - Um²)"};
static const char *const st_pmono[] = {"P = U x I x cos phi", "U = P / (I x cos phi)", "I = P / (U x cos phi)", "cos phi = P / (U x I)"};
static const char *const st_smono[] = {"S = U x I", "U = S / I", "I = S / U"};
static const char *const st_ptri[] = {"P = rac(3) x U x I x cos phi", "U = P / (rac(3) x I x cos phi)", "I = P / (rac(3) x U x cos phi)", "cos phi = P / (rac(3) x U x I)"};
static const char *const st_stri[] = {"S = rac(3) x U x I", "U = S / (rac(3) x I)", "I = S / (rac(3) x U)"};
static const char *const st_spq[] = {"S = rac(P² + Q² + D²)", "P = rac(S² - Q² - D²)", "Q = rac(S² - P² - D²)", "D = rac(S² - P² - Q²)"};
static const char *const st_qmono[] = {"Q = U x I x rac(1 - (cos phi)²)", "U = Q / (I x rac(1 - (cos phi)²))", "I = Q / (U x rac(1 - (cos phi)²))", "cos phi = rac(1 - (Q / (U x I))²)"};
static const char *const st_qtri[] = {"Q = rac(3) x U x I x rac(1 - (cos phi)²)", "U = Q / (rac(3) x I x rac(1 - (cos phi)²))", "I = Q / (rac(3) x U x rac(1 - (cos phi)²))", "cos phi = rac(1 - (Q / (rac(3) x U x I))²)"};
static const char *const st_relev[] = {"Qc = P x (tan(arccos(cos phi)) - tan(arccos(cos')))", "P = Qc / (tan(arccos(cos phi)) - tan(arccos(cos')))", "cos phi = cos(arctan(tan(arccos(cos')) + Qc / P))", "cos' = cos(arctan(tan(arccos(cos phi)) - Qc / P))"};
static const char *const st_ccond[] = {"C = Qc x 1e3 / (3 x 2 x pi x f x U² x 1e-6)", "Qc = 3 x 2 x pi x C x 1e-6 x f x U² / 1e3", "f = Qc x 1e3 / (3 x 2 x pi x C x 1e-6 x U²)", "U = rac(Qc x 1e3 / (3 x 2 x pi x C x 1e-6 x f))"};
static const char *const st_imot[] = {"I = Pu / (rac(3) x U x cos phi x eta)", "Pu = rac(3) x I x U x cos phi x eta", "U = Pu / (rac(3) x I x cos phi x eta)", "cos phi = Pu / (rac(3) x I x U x eta)", "eta = Pu / (rac(3) x I x U x cos phi)"};
static const char *const st_uv[] = {"U = rac(3) x V", "V = U / rac(3)"};
static const char *const st_ij[] = {"I = rac(3) x J", "J = I / rac(3)"};
static const char *const st_wat[] = {"Q = rac(3) x (P1 - P2)", "P1 = Q / rac(3) + P2", "P2 = P1 - Q / rac(3)"};
static const char *const st_fp[] = {"fp = P / S", "P = fp x S", "S = P / fp"};
static const char *const st_thd[] = {"THD = 100 x rac(I3² + I5² + I7² + I9²) / I1", "I1 = 100 x rac(I3² + I5² + I7² + I9²) / THD", "I3 = rac((THD x I1 / 100)² - I5² - I7² - I9²)", "I5 = rac((THD x I1 / 100)² - I3² - I7² - I9²)", "I7 = rac((THD x I1 / 100)² - I3² - I5² - I9²)", "I9 = rac((THD x I1 / 100)² - I3² - I5² - I7²)"};
static const char *const st_irms[] = {"Irms = I1 x rac(1 + (THD / 100)²)", "I1 = Irms / rac(1 + (THD / 100)²)", "THD = 100 x rac((Irms / I1)² - 1)"};
static const char *const st_lam[] = {"lam = cos phi / rac(1 + (THD / 100)²)", "cos phi = lam x rac(1 + (THD / 100)²)", "THD = 100 x rac((cos phi / lam)² - 1)"};
static const char *const st_hop[] = {"Phi = N x I / R", "N = Phi x R / I", "I = Phi x R / N", "R = N x I / Phi"};
static const char *const st_relu[] = {"R = l / (4 x pi x 1e-7 x mur x S x 1e-4)", "l = 4 x pi x 1e-7 x R x mur x S x 1e-4", "mur = l / (4 x pi x 1e-7 x R x S x 1e-4)", "S = l / (4 x pi x 1e-7 x R x mur x 1e-4)"};
static const char *const st_bind[] = {"B = Phi / S", "Phi = B x S", "S = Phi / B"};
static const char *const st_hexc[] = {"H = N x I / l", "N = H x l / I", "I = H x l / N", "l = N x I / H"};
static const char *const st_bouch[] = {"U = 4.44 x N x f x B x S x 1e-4", "N = U / (4.44 x f x B x S x 1e-4)", "f = U / (4.44 x N x B x S x 1e-4)", "B = U / (4.44 x N x f x S x 1e-4)", "S = U / (4.44 x N x f x B x 1e-4)"};
static const char *const st_faraday[] = {"e = N x dPhi / dt", "N = e x dt / dPhi", "dPhi = e x dt / N", "dt = N x dPhi / e"};
static const char *const st_blv[] = {"e = B x l x v", "B = e / (l x v)", "l = e / (B x v)", "v = e / (B x l)"};
static const char *const st_laplace[] = {"F = B x I x l", "B = F / (I x l)", "I = F / (B x l)", "l = F / (B x I)"};
static const char *const st_lnr[] = {"L = N² / Rm", "N = rac(L x Rm)", "Rm = N² / L"};
static const char *const st_rcc[] = {"uc = E x (1 - exp(-t / (R x C x 1e-6)))", "E = uc / (1 - exp(-t / (R x C x 1e-6)))", "t = -R x C x 1e-6 x ln(1 - uc / E)", "R = -t / (C x 1e-6 x ln(1 - uc / E))", "C = -t / (R x ln(1 - uc / E) x 1e-6)"};
static const char *const st_rcd[] = {"uc = E x exp(-t / (R x C x 1e-6))", "E = uc / exp(-t / (R x C x 1e-6))", "t = -R x C x 1e-6 x ln(uc / E)", "R = -t / (C x 1e-6 x ln(uc / E))", "C = -t / (R x ln(uc / E) x 1e-6)"};
static const char *const st_rlmont[] = {"i = U x (1 - exp(-t x R / (L x 1e-3))) / R", "U = i x R / (1 - exp(-t x R / (L x 1e-3)))", 0, "L = -t x R / (ln(1 - i x R / U) x 1e-3)", "t = -L x 1e-3 x ln(1 - i x R / U) / R"};
static const char *const st_ech1[] = {"s = sinf x (1 - exp(-t / tau))", "sinf = s / (1 - exp(-t / tau))", "t = -tau x ln(1 - s / sinf)", "tau = -t / ln(1 - s / sinf)"};
static const char *const st_taurc[] = {"tau = R x C x 1e-6", "R = tau / (C x 1e-6)", "C = tau / (R x 1e-6)"};
static const char *const st_taurl[] = {"tau = L x 1e-3 / R", "L = tau x R / 1e-3", "R = L x 1e-3 / tau"};
static const char *const st_gdbv[] = {"G = 20 x log(Vs / Ve)", "Vs = Ve x 10 puissance (G / 20)", "Ve = Vs / 10 puissance (G / 20)"};
static const char *const st_gdbp[] = {"G = 10 x log(Ps / Pe)", "Ps = Pe x 10 puissance (G / 10)", "Pe = Ps / 10 puissance (G / 10)"};
static const char *const st_plg[] = {"G = -10 x log(1 + (f / fc)²)", "f = fc x rac(10 puissance (-G / 10) - 1)", "fc = f / rac(10 puissance (-G / 10) - 1)"};
static const char *const st_plp[] = {"phi = -arctan(f / fc)", "f = fc x tan(-phi)", "fc = f / tan(-phi)"};
static const char *const st_fcrc[] = {"fc = 1 / (2 x pi x R x C x 1e-6)", "R = 1 / (2 x pi x fc x C x 1e-6)", "C = 1 / (2 x pi x fc x R x 1e-6)"};
static const char *const st_fcrl[] = {"fc = R / (2 x pi x L x 1e-3)", "R = 2 x pi x fc x L x 1e-3", "L = R / (2 x pi x fc x 1e-3)"};
static const char *const st_mrlc[] = {"m = R x rac(C x 1e-6 / L) / 2", "R = 2 x m x rac(L / (C x 1e-6))", "L = C x 1e-6 x R² / (4 x m²)", "C = 4 x m² x L / (R² x 1e-6)"};
static const char *const st_d2ord[] = {"D = 100 x exp(-pi x m / rac(1 - m²))", "m = -ln(D / 100) / rac(pi² + ln(D / 100)²)"};
static const char *const st_tp2ord[] = {"Tp = 2 x pi / (w0 x rac(1 - m²))", "w0 = 2 x pi / (Tp x rac(1 - m²))", "m = rac(1 - (2 x pi / (Tp x w0))²)"};
static const char *const st_wp[] = {"W = 9.81 x m x h", "m = W / (9.81 x h)", "h = W / (9.81 x m)"};
static const char *const st_ec[] = {"Ec = 1/2 x m x v²", "m = 2 x Ec / v²", "v = rac(2 x Ec / m)"};
static const char *const st_ecr[] = {"Ec = 1/2 x J x w²", "J = 2 x Ec / w²", "w = rac(2 x Ec / J)"};
static const char *const st_wt[] = {"W = T x th", "T = W / th", "th = W / T"};
static const char *const st_pet[] = {"P = E / t", "E = P x t", "t = E / P"};
static const char *const st_pfv[] = {"P = F x v", "F = P / v", "v = P / F"};
static const char *const st_ptw[] = {"P = T x w", "T = P / w", "w = P / T"};
static const char *const st_wn[] = {"w = 2 x pi x N / 60", "N = 60 x w / (2 x pi)"};
static const char *const st_vwr[] = {"v = w x R", "w = v / R", "R = v / w"};
static const char *const st_eta[] = {"eta = Pu / Pa", "Pu = eta x Pa", "Pa = Pu / eta"};
static const char *const st_lev[] = {"P = 9.81 x m x V / eta", "m = P x eta / (9.81 x V)", "V = P x eta / (9.81 x m)", "eta = 9.81 x m x V / P"};
static const char *const st_pomp[] = {"P = 9.81 x q x h / eta", "q = P x eta / (9.81 x h)", "h = P x eta / (9.81 x q)", "eta = 9.81 x q x h / P"};
static const char *const st_hyd[] = {"P = Qv x p", "Qv = P / p", "p = P / Qv"};
static const char *const st_fd[] = {"F = Ec / d", "Ec = F x d", "d = Ec / F"};
static const char *const st_red[] = {"CC = eta x CM / K", "eta = CC x K / CM", "CM = CC x K / eta", "K = eta x CM / CC"};
static const char *const st_jram[] = {"J = JM + JC / K²", "JM = J - JC / K²", "JC = (J - JM) x K²", "K = rac(JC / (J - JM))"};
static const char *const st_tacc[] = {"t = J x w / (Cm - Cr)", "J = t x (Cm - Cr) / w", "w = t x (Cm - Cr) / J", "Cm = J x w / t + Cr", "Cr = Cm - J x w / t"};
static const char *const st_pfd[] = {"F = m x a", "m = F / a", "a = F / m"};
static const char *const st_mua_v[] = {"v = v0 + a x t", "v0 = v - a x t", "a = (v - v0) / t", "t = (v - v0) / a"};
static const char *const st_mua_d[] = {"d = 1/2 x a x t²", "a = 2 x d / t²", "t = rac(2 x d / a)"};
static const char *const st_moment[] = {"T = F x d", "F = T / d", "d = T / F"};
static const char *const st_jcyl[] = {"J = 1/2 x m x R²", "m = 2 x J / R²", "R = rac(2 x J / m)"};
static const char *const st_cquad[] = {"T2 = T1 x (n2 / n1)²", "T1 = T2 x n1² / n2²", "n2 = rac(T2 x n1² / T1)", "n1 = rac(T1 x n2² / T2)"};
static const char *const st_fcharge[] = {"Fc = E / (Pn x t)", "E = Fc x Pn x t", "Pn = E / (Fc x t)", "t = E / (Fc x Pn)"};
static const char *const st_kelvin[] = {"T = theta + 273.15", "theta = T - 273.15"};
static const char *const st_qmc[] = {"Q = m x c x dT", "m = Q / (c x dT)", "c = Q / (m x dT)", "dT = Q / (m x c)"};
static const char *const st_qml[] = {"Q = m x L", "m = Q / L", "L = Q / m"};
static const char *const st_tchauf[] = {"t = m x c x dT / P", "m = t x P / (c x dT)", "c = t x P / (m x dT)", "dT = t x P / (m x c)", "P = m x c x dT / t"};
static const char *const st_rthp[] = {"Rth = e / (lam x S)", "e = Rth x lam x S", "lam = e / (Rth x S)", "S = e / (Rth x lam)"};
static const char *const st_fluxth[] = {"P = dT / Rth", "dT = P x Rth", "Rth = dT / P"};
static const char *const st_tjonc[] = {"th = tha + Rth x P", "tha = th - Rth x P", "Rth = (th - tha) / P", "P = (th - tha) / Rth"};
static const char *const st_tauth[] = {"tau = Rth x Cth", "Rth = tau / Cth", "Cth = tau / Rth"};
static const char *const st_stefan[] = {"P = eps x 5.6704e-8 x S x T puissance 4", "eps = P / (5.6704e-8 x S x T puissance 4)", "S = P / (5.6704e-8 x eps x T puissance 4)", "T = rac(rac(P / (5.6704e-8 x eps x S)))"};
static const char *const st_qv[] = {"Qv = v x S", "v = Qv / S", "S = Qv / v"};
static const char *const st_qm[] = {"Qm = rho x Qv", "rho = Qm / Qv", "Qv = Qm / rho"};
static const char *const st_pfs[] = {"p = F / S", "F = p x S", "S = F / p"};
static const char *const st_rhogh[] = {"dp = 9.81 x rho x h", "rho = dp / (9.81 x h)", "h = dp / (9.81 x rho)"};
static const char *const st_torri[] = {"v = rac(2 x 9.81 x h)", "h = v² / (2 x 9.81)"};
static const char *const st_reyn[] = {"Re = v x d / nu", "v = Re x nu / d", "d = Re x nu / v", "nu = v x d / Re"};
static const char *const st_turb[] = {"P = 9.81 x eta x rho x Qv x H", "eta = P / (9.81 x rho x Qv x H)", "rho = P / (9.81 x eta x Qv x H)", "Qv = P / (9.81 x eta x rho x H)", "H = P / (9.81 x eta x rho x Qv)"};
static const char *const st_sbal[] = {"S = pi x D² / 4", "D = rac(4 x S / pi)"};
static const char *const st_eol[] = {"P = 1/2 x rho x S x v³ x Cp", "rho = 2 x P / (S x v³ x Cp)", "S = 2 x P / (rho x v³ x Cp)", "v = (2 x P / (rho x S x Cp)) puissance (1/3)", "Cp = 2 x P / (rho x S x v³)"};
static const char *const st_bq[] = {"Q = I x t", "I = Q / t", "t = Q / I"};
static const char *const st_bw[] = {"W = U x Q", "U = W / Q", "Q = W / U"};
static const char *const st_bes[] = {"Es = U x Q / m", "U = Es x m / Q", "Q = Es x m / U", "m = U x Q / Es"};
static const char *const st_bu[] = {"U = E - r x I", "E = U + r x I", "r = (E - U) / I", "I = (E - U) / r"};
static const char *const st_brec[] = {"t = W / (eta x U x I)", "W = t x eta x U x I", "eta = W / (t x U x I)", "U = W / (t x eta x I)", "I = W / (t x eta x U)"};
static const char *const st_bps[] = {"Utot = n x Ucel", "n = Utot / Ucel", "Ucel = Utot / n"};
static const char *const st_bpp[] = {"Qtot = n x Qcel", "n = Qtot / Qcel", "Qcel = Qtot / n"};
static const char *const st_bfar[] = {"Q = n x F", "n = Q / F", "F = Q / n"};
static const char *const st_cqn[] = {"Q = n x DcH", "n = Q / DcH", "DcH = Q / n"};
static const char *const st_cqm[] = {"Q = m x PCI", "m = Q / PCI", "PCI = Q / m"};
static const char *const st_cdh[] = {"DrH = Hp - Hr", "Hp = DrH + Hr", "Hr = Hp - DrH"};
static const char *const st_cpth[] = {"P = 1000 x Q / t", "Q = P x t / 1000", "t = 1000 x Q / P"};
static const char *const st_cetath[] = {"eta = Pm / Pth", "Pm = eta x Pth", "Pth = Pm / eta"};
static const char *const st_phot[] = {"E = 1239.84 / lam", "lam = 1239.84 / E"};
static const char *const st_pvw[] = {"W = Ens x S x eta", "Ens = W / (S x eta)", "S = W / (Ens x eta)", "eta = W / (Ens x S)"};
static const char *const st_pveta[] = {"eta = P / (E x S)", "P = eta x E x S", "E = P / (eta x S)", "S = P / (eta x E)"};
static const char *const st_lux[] = {"E = Phi / S", "Phi = E x S", "S = Phi / E"};
static const char *const st_d2[] = {"E = I / d²", "I = E x d²", "d = rac(I / E)"};
static const char *const st_eff[] = {"eta = Phi / P", "Phi = eta x P", "P = Phi / eta"};
static const char *const st_amort[] = {"T = Cout / Gain", "Cout = T x Gain", "Gain = Cout / T"};
static const char *const st_pvinc[] = {"E = E0 x sin(alpha)", "E0 = E / sin(alpha)", "alpha = arcsin(E / E0)"};
static const char *const st_lamf[] = {"lam = 2.9979e8 / f", "f = 2.9979e8 / lam"};
static const char *const st_wien[] = {"lmax = 2.898e-3 / T", "T = 2.898e-3 / lmax"};
static const char *const st_cable[] = {"R = rho x L / S", "rho = R x S / L", "L = R x S / rho", "S = rho x L / R"};
static const char *const st_tt[] = {"IDn = 1000 x UL / Ra", "UL = IDn x Ra / 1000", "Ra = 1000 x UL / IDn"};
static const char *const st_ttid[] = {"Id = U0 / (Rn + Ra + Rd)", "U0 = Id x (Rn + Ra + Rd)", "Rn = U0 / Id - Ra - Rd", "Ra = U0 / Id - Rn - Rd", "Rd = U0 / Id - Rn - Ra"};
static const char *const st_tn[] = {"Id = 0.8 x U0 / (Rph + RPE)", "U0 = Id x (Rph + RPE) / 0.8", "Rph = 0.8 x U0 / Id - RPE", "RPE = 0.8 x U0 / Id - Rph"};
static const char *const st_lmax[] = {"Lmax = 0.8 x U0 x Sph / (rho x (1 + Sph / SPE) x Ia)", "U0 = Lmax x rho x (1 + Sph / SPE) x Ia / (0.8 x Sph)", "Sph = Lmax x rho x Ia / (0.8 x U0 - Lmax x rho x Ia / SPE)", "SPE = Sph / (0.8 x U0 x Sph / (rho x Lmax x Ia) - 1)", "rho = 0.8 x U0 x Sph / (Lmax x (1 + Sph / SPE) x Ia)", "Ia = 0.8 x U0 x Sph / (rho x (1 + Sph / SPE) x Lmax)"};
static const char *const st_itid[] = {"Id = U0 / (Z + Rn + Ra)", "U0 = Id x (Z + Rn + Ra)", "Z = U0 / Id - Rn - Ra", "Rn = U0 / Id - Z - Ra", "Ra = U0 / Id - Z - Rn"};
static const char *const st_itl1[] = {"Lmax = 0.8 x rac(3) x U0 x Sph / (2 x rho x (1 + Sph / SPE) x Ia)", "U0 = Lmax x rho x (1 + Sph / SPE) x Ia / (0.4 x rac(3) x Sph)", "Sph = Lmax x rho x Ia / (0.4 x rac(3) x U0 - Lmax x rho x Ia / SPE)", "SPE = Sph / (0.4 x rac(3) x U0 x Sph / (rho x Lmax x Ia) - 1)", "rho = 0.4 x rac(3) x U0 x Sph / (Lmax x (1 + Sph / SPE) x Ia)", "Ia = 0.4 x rac(3) x U0 x Sph / (rho x (1 + Sph / SPE) x Lmax)"};
static const char *const st_itl2[] = {"Lmax = 0.8 x U0 x Sph / (2 x rho x (1 + Sph / SPE) x Ia)", "U0 = Lmax x rho x (1 + Sph / SPE) x Ia / (0.4 x Sph)", "Sph = Lmax x rho x Ia / (0.4 x U0 - Lmax x rho x Ia / SPE)", "SPE = Sph / (0.4 x U0 x Sph / (rho x Lmax x Ia) - 1)", "rho = 0.4 x U0 x Sph / (Lmax x (1 + Sph / SPE) x Ia)", "Ia = 0.4 x U0 x Sph / (rho x (1 + Sph / SPE) x Lmax)"};
static const char *const st_ibm[] = {"Ib = P / (U x cos phi)", "P = Ib x U x cos phi", "U = P / (Ib x cos phi)", "cos phi = P / (Ib x U)"};
static const char *const st_ibt[] = {"Ib = P / (rac(3) x U x cos phi)", "P = rac(3) x Ib x U x cos phi", "U = P / (rac(3) x Ib x cos phi)", "cos phi = P / (rac(3) x Ib x U)"};
static const char *const st_ibs[] = {"Ib = S / (rac(3) x U)", "S = rac(3) x Ib x U", "U = S / (rac(3) x Ib)"};
static const char *const st_izf[] = {"Iz' = In / K", "In = Iz' x K", "K = In / Iz'"};
static const char *const st_dum[] = {"dU = 2 x rho x L x cos phi x Ib / S", "rho = dU x S / (2 x L x cos phi x Ib)", "L = dU x S / (2 x rho x cos phi x Ib)", "S = 2 x rho x L x cos phi x Ib / dU", "cos phi = dU x S / (2 x rho x L x Ib)", "Ib = dU x S / (2 x rho x L x cos phi)"};
static const char *const st_dut[] = {"dU = rac(3) x rho x L x cos phi x Ib / S", "rho = dU x S / (rac(3) x L x cos phi x Ib)", "L = dU x S / (rac(3) x rho x cos phi x Ib)", "S = rac(3) x rho x L x cos phi x Ib / dU", "cos phi = dU x S / (rac(3) x rho x L x Ib)", "Ib = dU x S / (rac(3) x rho x L x cos phi)"};
static const char *const st_dup[] = {"dU% = 100 x dU / Un", "dU = dU% x Un / 100", "Un = 100 x dU / dU%"};
static const char *const st_icc3[] = {"Icc = U / (rac(3) x Z)", "U = rac(3) x Icc x Z", "Z = U / (rac(3) x Icc)"};
static const char *const st_icc2[] = {"Icc = U / (2 x Z)", "U = 2 x Icc x Z", "Z = U / (2 x Icc)"};
static const char *const st_icc1[] = {"Icc = V / (Z + ZN)", "V = Icc x (Z + ZN)", "Z = V / Icc - ZN", "ZN = V / Icc - Z"};
static const char *const st_i2t[] = {"S = I x rac(t) / k", "I = S x k / rac(t)", "t = (S x k / I)²", "k = I x rac(t) / S"};
static const char *const st_dufull[] = {"dU = b x (rho x L x cos phi / S + lam x 1e-3 x L x rac(1 - (cos phi)²)) x Ib", "b = dU / (Ib x L x (rho x cos phi / S + lam x 1e-3 x rac(1 - (cos phi)²)))", "rho = (dU / (b x Ib x L) - lam x 1e-3 x rac(1 - (cos phi)²)) x S / cos phi", "L = dU / (b x Ib x (rho x cos phi / S + lam x 1e-3 x rac(1 - (cos phi)²)))", "S = rho x cos phi / (dU / (b x Ib x L) - lam x 1e-3 x rac(1 - (cos phi)²))", 0, "Ib = dU / (b x L x (rho x cos phi / S + lam x 1e-3 x rac(1 - (cos phi)²)))", "lam = (dU / (b x Ib x L) - rho x cos phi / S) / (1e-3 x rac(1 - (cos phi)²))"};
static const char *const st_mtr[] = {"m = U2 / U1", "U2 = m x U1", "U1 = U2 / m"};
static const char *const st_i12[] = {"I1 = m x I2", "m = I1 / I2", "I2 = I1 / m"};
static const char *const st_p10[] = {"P10 = U1 x I10 x cos phi", "U1 = P10 / (I10 x cos phi)", "I10 = P10 / (U1 x cos phi)", "cos phi = P10 / (U1 x I10)"};
static const char *const st_rfer[] = {"Rf = U1² / P10", "U1 = rac(Rf x P10)", "P10 = U1² / Rf"};
static const char *const st_xm[] = {"Xm = U1² / Q10", "U1 = rac(Xm x Q10)", "Q10 = U1² / Xm"};
static const char *const st_rscc[] = {"Rs = P1cc / I2cc²", "P1cc = Rs x I2cc²", "I2cc = rac(P1cc / Rs)"};
static const char *const st_zscc[] = {"Zs = m x U1cc / I2cc", "m = Zs x I2cc / U1cc", "U1cc = Zs x I2cc / m", "I2cc = m x U1cc / Zs"};
static const char *const st_xs[] = {"Xs = rac(Zs² - Rs²)", "Zs = rac(Xs² + Rs²)", "Rs = rac(Zs² - Xs²)"};
static const char *const st_du2[] = {"dU2 = I2 x (Rs x cos phi + Xs x rac(1 - (cos phi)²))", "I2 = dU2 / (Rs x cos phi + Xs x rac(1 - (cos phi)²))", "Rs = (dU2 / I2 - Xs x rac(1 - (cos phi)²)) / cos phi", "Xs = (dU2 / I2 - Rs x cos phi) / rac(1 - (cos phi)²)", 0};
static const char *const st_etatr[] = {"eta = P2 / (P2 + Pfer + Pj)", "P2 = eta x (Pfer + Pj) / (1 - eta)", "Pfer = P2 / eta - P2 - Pj", "Pj = P2 / eta - P2 - Pfer"};
static const char *const st_intr[] = {"In = Sn / (rac(3) x U20)", "Sn = rac(3) x In x U20", "U20 = Sn / (rac(3) x In)"};
static const char *const st_ztr[] = {"Zt = ucc x U20² / Sn", "ucc = Zt x Sn / U20²", "U20 = rac(Zt x Sn / ucc)", "Sn = ucc x U20² / Zt"};
static const char *const st_rtr[] = {"Rt = Pcu x U20² / Sn²", "Pcu = Rt x Sn² / U20²", "U20 = rac(Rt x Sn² / Pcu)", "Sn = rac(Pcu x U20² / Rt)"};
static const char *const st_icctr[] = {"Icc = In / ucc", "In = Icc x ucc", "ucc = In / Icc"};
static const char *const st_snmono[] = {"Sn = U20 x I2n", "U20 = Sn / I2n", "I2n = Sn / U20"};
static const char *const st_mdy[] = {"m = rac(3) x N2 / N1", "N2 = m x N1 / rac(3)", "N1 = rac(3) x N2 / m"};
static const char *const st_mcce[] = {"E = kPhi x w", "kPhi = E / w", "w = E / kPhi"};
static const char *const st_mcct[] = {"Tem = kPhi x I", "kPhi = Tem / I", "I = Tem / kPhi"};
static const char *const st_mccp[] = {"Pem = E x I", "E = Pem / I", "I = Pem / E"};
static const char *const st_mccu[] = {"U = E + R x I", "E = U - R x I", "R = (U - E) / I", "I = (U - E) / R"};
static const char *const st_mccw0[] = {"w0 = U / kPhi", "U = w0 x kPhi", "kPhi = U / w0"};
static const char *const st_mccpt[] = {"Tu = Tem - Tp", "Tem = Tu + Tp", "Tp = Tem - Tu"};
static const char *const st_mccet[] = {"eta = Pu / (U x I)", "Pu = eta x U x I", "U = Pu / (eta x I)", "I = Pu / (eta x U)"};
static const char *const st_mccid[] = {"Id = U / R", "U = Id x R", "R = U / Id"};
static const char *const st_mccgen[] = {"U = E - R x I", "E = U + R x I", "R = (E - U) / I", "I = (E - U) / R"};
static const char *const st_mccser[] = {"Tem = k x I²", "k = Tem / I²", "I = rac(Tem / k)"};
static const char *const st_mas_ns[] = {"ns = 60 x f / p", "f = ns x p / 60", "p = 60 x f / ns"};
static const char *const st_mas_g[] = {"g = (ns - n) / ns", "ns = n / (1 - g)", "n = ns x (1 - g)"};
static const char *const st_mas_pa[] = {"Pa = rac(3) x U x I x cos phi", "U = Pa / (rac(3) x I x cos phi)", "I = Pa / (rac(3) x U x cos phi)", "cos phi = Pa / (rac(3) x U x I)"};
static const char *const st_mas_ptr[] = {"Ptr = Pa - PJs - PFs", "Pa = Ptr + PJs + PFs", "PJs = Pa - Ptr - PFs", "PFs = Pa - Ptr - PJs"};
static const char *const st_mas_pjr[] = {"PJr = g x Ptr", "g = PJr / Ptr", "Ptr = PJr / g"};
static const char *const st_mas_pm[] = {"Pm = (1 - g) x Ptr", "g = 1 - Pm / Ptr", "Ptr = Pm / (1 - g)"};
static const char *const st_mas_tem[] = {"Tem = Ptr / ws", "Ptr = Tem x ws", "ws = Ptr / Tem"};
static const char *const st_mas_pu[] = {"Pu = Pm - Pp", "Pm = Pu + Pp", "Pp = Pm - Pu"};
static const char *const st_mas_tu[] = {"Tu = Pu / w", "Pu = Tu x w", "w = Pu / Tu"};
static const char *const st_mas_eta[] = {"eta = Pu / Pa", "Pu = eta x Pa", "Pa = Pu / eta"};
static const char *const st_mas_yd[] = {"Xy = Xd / 3", "Xd = 3 x Xy"};
static const char *const st_pjs32[] = {"PJs = 3/2 x R x I²", "R = 2 x PJs / (3 x I²)", "I = rac(2 x PJs / (3 x R))"};
static const char *const st_uf[] = {"U2 = U1 x f2 / f1", "U1 = U2 x f1 / f2", "f2 = U2 x f1 / U1", "f1 = U1 x f2 / U2"};
static const char *const st_ms_f[] = {"f = p x n / 60", "p = 60 x f / n", "n = 60 x f / p"};
static const char *const st_ms_e[] = {"E = K x N x f x Phi", "K = E / (N x f x Phi)", "N = E / (K x f x Phi)", "f = E / (K x N x Phi)", "Phi = E / (K x N x f)"};
static const char *const st_ms_p[] = {"P = 3 x V x I x cos phi", "V = P / (3 x I x cos phi)", "I = P / (3 x V x cos phi)", "cos phi = P / (3 x V x I)"};
static const char *const st_ms_be[] = {"E = rac((V x cos phi + R x I)² + (V x rac(1 - (cos phi)²) + X x I)²)", 0, 0, 0, 0, 0};
static const char *const st_ms_d[] = {"P = 3 x E x V x sin(delta) / X", "E = P x X / (3 x V x sin(delta))", "V = P x X / (3 x E x sin(delta))", "X = 3 x E x V x sin(delta) / P", "delta = arcsin(P x X / (3 x E x V))"};
static const char *const st_ms_pm[] = {"Pmax = 3 x E x V / X", "E = Pmax x X / (3 x V)", "V = Pmax x X / (3 x E)", "X = 3 x E x V / Pmax"};
static const char *const st_mszs[] = {"Zs = E / Icc", "E = Zs x Icc", "Icc = E / Zs"};
static const char *const st_xsms[] = {"Zs = rac(Xs² + r²)", "Xs = rac(Zs² - r²)", "r = rac(Zs² - Xs²)"};
static const char *const st_qms[] = {"Q = 3 x V x (E x cos(d) - V) / X", 0, "E = (Q x X / (3 x V) + V) / cos(d)", "d = arccos((Q x X / (3 x V) + V) / E)", "X = 3 x V x (E x cos(d) - V) / Q"};
static const char *const st_alpha[] = {"alpha = Ton / T", "Ton = alpha x T", "T = Ton / alpha"};
static const char *const st_hser[] = {"Um = alpha x E", "alpha = Um / E", "E = Um / alpha"};
static const char *const st_hond[] = {"dI = alpha x (1 - alpha) x E / (L x f)", "alpha = (1 - rac(1 - 4 x dI x L x f / E)) / 2", "E = dI x L x f / (alpha x (1 - alpha))", "L = alpha x (1 - alpha) x E / (dI x f)", "f = alpha x (1 - alpha) x E / (dI x L)"};
static const char *const st_hondmax[] = {"dI = E / (4 x L x f)", "E = 4 x dI x L x f", "L = E / (4 x dI x f)", "f = E / (4 x dI x L)"};
static const char *const st_h4q[] = {"Um = (2 x alpha - 1) x E", "alpha = (Um / E + 1) / 2", "E = Um / (2 x alpha - 1)"};
static const char *const st_hboost[] = {"Vs = E / (1 - alpha)", "E = Vs x (1 - alpha)", "alpha = 1 - E / Vs"};
static const char *const st_hbooi[] = {"dI = alpha x E / (L x f)", "alpha = dI x L x f / E", "E = dI x L x f / alpha", "L = alpha x E / (dI x f)", "f = alpha x E / (dI x L)"};
static const char *const st_hueff[] = {"U = rac(alpha) x E", "alpha = (U / E)²", "E = U / rac(alpha)"};
static const char *const st_his[] = {"Is = alpha x I", "alpha = Is / I", "I = Is / alpha"};
static const char *const st_rfrein[] = {"R = U² / P", "U = rac(R x P)", "P = U² / R"};
static const char *const st_rp1[] = {"Um = rac(2) x V / pi", "V = pi x Um / rac(2)"};
static const char *const st_rpd2[] = {"Um = 2 x rac(2) x V / pi", "V = pi x Um / (2 x rac(2))"};
static const char *const st_rpd3[] = {"Um = 3 x rac(2) x U / pi", "U = pi x Um / (3 x rac(2))"};
static const char *const st_rp3[] = {"Um = 3 x rac(6) x V / (2 x pi)", "V = 2 x pi x Um / (3 x rac(6))"};
static const char *const st_rcharge[] = {"Um = E + R x I", "E = Um - R x I", "R = (Um - E) / I", "I = (Um - E) / R"};
static const char *const st_ri[] = {"I = Um / R", "Um = I x R", "R = Um / I"};
static const char *const st_rpuls[] = {"fu = p x f", "p = fu / f", "f = fu / p"};
static const char *const st_rpd2c[] = {"Um = 2 x rac(2) / pi x V x cos(alpha)", "V = Um / (2 x rac(2) / pi x cos(alpha))", "alpha = arccos(Um / (2 x rac(2) / pi x V))"};
static const char *const st_rpd3c[] = {"Um = 3 x rac(2) / pi x U x cos(alpha)", "U = Um / (3 x rac(2) / pi x cos(alpha))", "alpha = arccos(Um / (3 x rac(2) / pi x U))"};
static const char *const st_rp3c[] = {"Um = 3 x rac(6) / (2 x pi) x V x cos(alpha)", "V = Um / (3 x rac(6) / (2 x pi) x cos(alpha))", "alpha = arccos(Um / (3 x rac(6) / (2 x pi) x V))"};
static const char *const st_rmixte[] = {"Um = rac(2) / pi x V x (1 + cos(alpha))", "V = Um / (rac(2) / pi x (1 + cos(alpha)))", "alpha = arccos(Um / (rac(2) / pi x V) - 1)"};
static const char *const st_rth1[] = {"Um = rac(2) / (2 x pi) x V x (1 + cos(alpha))", "V = Um / (rac(2) / (2 x pi) x (1 + cos(alpha)))", "alpha = arccos(Um / (rac(2) / (2 x pi) x V) - 1)"};
static const char *const st_grad[] = {"Us = V x rac(1 - alpha / 180 + sin(2 x alpha) / (2 x pi))", "V = Us / rac(1 - alpha / 180 + sin(2 x alpha) / (2 x pi))", 0};
static const char *const st_pd3iline[] = {"I = rac(2/3) x Ic", "Ic = I / rac(2/3)"};
static const char *const st_pd3fp[] = {"fp = 3 / pi x cos(alpha)", "alpha = arccos(fp x pi / 3)"};
static const char *const st_ondul[] = {"t = (Umax - Umin) / Um", "Umax = Umin + t x Um", "Umin = Umax - t x Um", "Um = (Umax - Umin) / t"};
static const char *const st_trainond[] = {"P = Pmax x n / N", "Pmax = P x N / n", "n = P x N / Pmax", "N = Pmax x n / P"};
static const char *const st_ondpo[] = {"V1 = 2 x rac(2) x E / pi", "E = pi x V1 / (2 x rac(2))"};
static const char *const st_ondmli1[] = {"V1 = r x E / rac(2)", "r = rac(2) x V1 / E", "E = rac(2) x V1 / r"};
static const char *const st_ondmli3[] = {"V1 = r x E / (2 x rac(2))", "r = 2 x rac(2) x V1 / E", "E = 2 x rac(2) x V1 / r"};
static const char *const st_quantum[] = {"q = PE / 2 puissance n", "PE = q x 2 puissance n", "n = ln(PE / q) / ln(2)"};
static const char *const st_shannon[] = {"fe = 2 x fmax", "fmax = fe / 2"};
static const char *const st_t420[] = {"I = 4 + 16 x (x - xmin) / (xmax - xmin)", "x = xmin + (I - 4) x (xmax - xmin) / 16", "xmin = (x - (I - 4) / 16 x xmax) / (1 - (I - 4) / 16)", "xmax = xmin + 16 x (x - xmin) / (I - 4)"};
static const char *const st_pt100[] = {"R = R0 x (1 + a x theta)", "R0 = R / (1 + a x theta)", "a = (R / R0 - 1) / theta", "theta = (R / R0 - 1) / a"};
static const char *const st_codeur[] = {"n = 60 x f / N", "f = n x N / 60", "N = 60 x f / n"};
static const char *const st_tr5[] = {"tr = 3 x tau", "tau = tr / 3"};
static const char *const st_fc[] = {"fc = 1 / (2 x pi x tau)", "tau = 1 / (2 x pi x fc)"};
static const char *const st_eps[] = {"eps = 1 / (1 + K)", "K = 1 / eps - 1"};
static const char *const st_mphi[] = {"Mphi = 180 + phi", "phi = Mphi - 180"};
static const char *const st_kstat[] = {"K = dS / dE", "dS = K x dE", "dE = dS / K"};
static const char *const st_brtau[] = {"tau = 5.5 x (t2 - t1)", "t2 = t1 + tau / 5.5", "t1 = t2 - tau / 5.5"};
static const char *const st_brret[] = {"T = 2.8 x t1 - 1.8 x t2", "t1 = (T + 1.8 x t2) / 2.8", "t2 = (2.8 x t1 - T) / 1.8"};
static const char *const st_depass[] = {"D = 100 x (ymax - yf) / yf", "ymax = yf x (1 + D / 100)", "yf = ymax / (1 + D / 100)"};

static const formula_t ch_0[] = {
    {"Loi d'Ohm", "U = R x I",
     "Relie la tension aux bornes d'une résistance au courant qui la traverse.\n"
     "Trois grandeurs, une seule inconnue.\n"
     "Ex : 230 V sur 46 Ohm : 5 A.",
     3, v_ohm, s_ohm, 0, 0, 0, st_ohm},
    {"Puissance : P = U x I", "P = U x I",
     "Puissance reçue ou fournie par un dipôle en continu (en alternatif : voir le chapitre Puissances).\n"
     "Ex : 12 V et 3 A : 36 W.",
     3, v_pcont, s_pcont, 0, 0, 0, st_pcont},
    {"Effet Joule", "P = R x I²",
     "Puissance perdue en chaleur dans une résistance.\n"
     "Sert aux pertes des câbles, des enroulements, des transformateurs.\n"
     "Ex : 0,5 Ohm et 20 A : 200 W.",
     3, v_joule, s_joule, 0, 0, 0, st_joule},
    {"Diviseur de tension", "Us = Ue x R2 / (R1 + R2)",
     "Deux résistances en série : la tension de sortie est prise aux bornes de R2.\n"
     "Sert à adapter une tension ou à choisir une résistance.\n"
     "Ex : Ue 12 V, R1 = R2 : Us = 6 V.",
     4, v_div, s_div, 0, 0, 0, st_div},
    {"Résistances en parallèle", "Req = R1 x R2 / (R1 + R2)",
     "Résistance équivalente de deux résistances en parallèle : elle est plus petite que la plus petite des deux.\n"
     "Même formule pour deux impédances en module si elles sont de même nature.\n"
     "Ex : 100 Ohm et 100 Ohm : 50 Ohm.",
     3, v_par, s_par, 0, 0, 0, st_par},
    {"Condensateur : charge", "Q = C x U",
     "Charge électrique stockée par un condensateur.\n"
     "Pour taper 4,7 uF : 4.7 puis la touche EE puis -6.\n"
     "Ex : 100 uF sous 12 V : 1,2e-3 C.",
     3, v_cq, s_cq, 0, 0, 0, st_cq},
    {"Condensateur : énergie", "W = 1/2 x C x U²",
     "Énergie stockée dans un condensateur.\n"
     "Elle augmente avec le carré de la tension.\n"
     "Ex : 1000 uF sous 400 V : 80 J.",
     3, v_cw, s_cw, 0, 0, 0, st_cw},
    {"Bobine : énergie", "W = 1/2 x L x I²",
     "Énergie magnétique stockée dans une bobine parcourue par un courant I.\n"
     "Ex : 0,1 H et 5 A : 1,25 J.",
     3, v_lw, s_lw, 0, 0, 0, st_lw},
    {"Constante de temps RC", "tau = R x C",
     "Durée caractéristique de charge d'un condensateur : à t = tau il atteint 63 % de sa valeur finale, et à 3 tau 95 %.\n"
     "Ex : 10 kOhm et 100 uF : 1 s.",
     3, v_trc, s_trc, 0, 0, 0, st_trc},
    {"Constante de temps RL", "tau = L / R",
     "Durée caractéristique de montée du courant dans une bobine : 63 % à tau, 95 % à 3 tau.\n"
     "Détermine la rapidité d'un circuit inductif.\n"
     "Ex : 0,1 H et 10 Ohm : 10 ms.",
     3, v_trl, s_trl, 0, 0, 0, st_trl},
    {"Générateur de Thévenin", "I = Eth / (Rth + R)",
     "Une source réelle (pile, batterie, alimentation, réseau vu d'un point) se modélise par une source parfaite Eth en série avec une résistance interne Rth.\n"
     "Branchée sur une charge R, elle donne ce courant : c'est le point de fonctionnement.\n"
     "La tension aux bornes de la charge vaut alors U = R x I.\n"
     "Ex : Eth = 12 V, Rth = 2 Ohm, R = 10 Ohm : I = 1 A (et U = 10 V).",
     4, v_thev, s_thev, 0, 0, 0, st_thev},
    {"Champ électrique", "E = U / d",
     "Champ électrique entre deux conducteurs séparés de d sous la tension U.\n"
     "Si E dépasse la rigidité diélectrique de l'isolant (air sec : environ 3 kV/mm, soit 3e6 V/m), un arc se forme : c'est la foudre ou l'arc électrique.\n"
     "Ex : 20 kV sur 1 cm : E = 2e6 V/m (pas d'arc dans l'air sec).",
     3, v_champe, s_champe, 0, 0, 0, st_champe},
};
static const formula_t ch_1[] = {
    {"Valeur max et efficace", "Umax = U x rac(2)",
     "À l'oscilloscope on lit la valeur maximale Umax ; le voltmètre donne la valeur efficace U.\n"
     "Même relation pour un courant.\n"
     "Ex : Umax = 340 V : U = 240,4 V.",
     2, v_ueff, s_ueff, 0, 0, 0, st_ueff},
    {"Pulsation et fréquence", "w = 2 x pi x f",
     "Passe de la fréquence f (Hz) à la pulsation w (rad/s), utilisée dans toutes les formules de réactance.\n"
     "Ex : 50 Hz : 314,16 rad/s.",
     2, v_omega, s_omega, 0, 0, 0, st_omega},
    {"Fréquence et période", "f = 1 / T",
     "La fréquence est le nombre de périodes par seconde.\n"
     "Ex : T = 20 ms : 50 Hz.",
     2, v_freq, s_freq, 0, 0, 0, st_freq},
    {"Déphasage et retard", "phi = 360 x d / T",
     "À l'oscilloscope, d est le décalage temporel entre deux courbes et T leur période. phi > 0 : le courant est en retard sur la tension (circuit inductif).\n"
     "Ex : d = 2 ms, T = 20 ms : 36 degrés.",
     3, v_dephi, s_dephi, 0, 0, 0, st_dephi},
    {"Impédance Z = U / I", "Z = U / I",
     "Loi d'Ohm en alternatif avec les valeurs efficaces.\n"
     "Z est le module de l'impédance ; le déphasage se mesure à part.\n"
     "Ex : 230 V et 0,665 A : 345,9 Ohm.",
     3, v_zohm, s_zohm, 0, 0, 0, st_zohm},
    {"Réactance d'une bobine", "ZL = 2 x pi x f x L",
     "Opposition d'une bobine au courant alternatif : elle croît avec la fréquence.\n"
     "Le courant est en retard de 90 degrés.\n"
     "Ex : 1,592 H à 50 Hz : 500 Ohm.",
     3, v_zl, s_zl, 0, 0, 0, st_zl},
    {"Réactance d'un condensateur", "ZC = 1 / (2 pi f C)",
     "Opposition d'un condensateur : elle diminue quand la fréquence augmente.\n"
     "Le courant est en avance de 90 degrés.\n"
     "Ici C est en uF.\n"
     "Ex : 6,367 uF à 50 Hz : 500 Ohm.",
     3, v_zc, s_zc, 0, 0, 0, st_zc},
    {"Impédance Z, R et X", "Z = rac(R² + X²)",
     "Module de l'impédance d'un circuit série dont R est la résistance et X la réactance (X = L w - 1/(C w)).\n"
     "Le cos phi du circuit R / Z s'affiche sous les cases.\n"
     "Ex : R 100 Ohm, X 100 Ohm : Z = 141,4 Ohm, cos phi = 0,707.",
     3, v_zrx, s_zrx, "cos phi", "", a_zrx, st_zrx},
    {"Réactance X d'un RLC série", "X = L w - 1 / (C w)",
     "Réactance totale d'un circuit RLC série.\n"
     "X > 0 : circuit inductif (courant en retard) ; X < 0 : capacitif.\n"
     "À la résonance X = 0.\n"
     "C en uF.\n"
     "Laisse f vide pour trouver la fréquence qui donne cette réactance.\n"
     "Ex : L = 0,5 H, C = 10 uF, 50 Hz : X = -161,2 Ohm.",
     4, v_xser, s_xser, 0, 0, 0, st_xser},
    {"RL série", "Z = rac(R² + (L w)²)",
     "Impédance d'une bobine réelle ou d'un récepteur inductif : résistance R en série avec l'inductance L.\n"
     "Le cos phi R / Z s'affiche sous les cases.\n"
     "Ex : R 10 Ohm, L 1,1 H, 50 Hz : Z = 345,7 Ohm (I = 0,665 A sous 230 V).",
     4, v_rl, s_rl, "cos phi", "", a_rl, st_rl},
    {"RC série", "Z = rac(R² + 1/(C w)²)",
     "Impédance d'une résistance R en série avec un condensateur C (en uF).\n"
     "Le cos phi R / Z s'affiche sous les cases.\n"
     "Ex : R 100 Ohm, C 10 uF, 50 Hz : Z = 333,6 Ohm.",
     4, v_rc, s_rc, "cos phi", "", a_rc, st_rc},
    {"Résonance d'un RLC série", "f0 = 1 / (2 pi rac(L C))",
     "À la fréquence de résonance f0, L w = 1/(C w) : l'impédance est minimale (Z = R), le courant est maximal et en phase avec la tension.\n"
     "C en uF.\n"
     "Ex : L = 1 H, C = 1 uF : f0 = 159,2 Hz.",
     3, v_f0, s_f0, 0, 0, 0, st_f0},
    {"Facteur de qualité Q0", "Q0 = (1/R) x rac(L / C)",
     "À la résonance, la tension aux bornes de L et de C vaut Q0 fois la tension d'alimentation : c'est la surtension.\n"
     "Q0 grand = résonance étroite.\n"
     "C en uF.\n"
     "Ex : L = 1 H, C = 1 uF, R = 22,6 Ohm : Q0 = 44,2.",
     4, v_q0, s_q0, 0, 0, 0, st_q0},
    {"Bobine réelle : Joubert", "Ls = rac((U/I)² - Rs²) / w",
     "Une bobine réelle = résistance Rs en série avec l'inductance Ls.\n"
     "En continu, Rs = U / I.\n"
     "En alternatif, Z = U / I puis Ls se déduit de Z et de Rs.\n"
     "Inutilisable avec un noyau de fer (pertes magnétiques).\n"
     "Ex : Rs = 12 Ohm, Ls = 1,4 H, 50 Hz : Z = 440 Ohm.",
     5, v_joub, s_joub, 0, 0, 0, st_joub},
    {"3 voltmètres : Rs", "cos = (U² - UR² - UB²) / (2 UR UB)",
     "Méthode des 3 voltmètres : on mesure U (total), UR (aux bornes de la résistance connue R1) et UB (aux bornes de la bobine).\n"
     "Le courant est I = UR / R1 et cos phi_B = (U² - UR² - UB²) / (2 UR UB).\n"
     "Alors Rs = UB x cos phi_B / I.\n"
     "Laisse seulement Rs vide.\n"
     "Ex : R1 = 440, UR = UB = 24 V, U = 34,4 V : Rs = 12 Ohm.",
     5, v_v3rs, s_v3rs, 0, 0, 0, st_v3rs},
    {"3 voltmètres : Ls", "Ls = UB x sin / (I x w)",
     "Même méthode que Rs : avec cos phi_B = (U² - UR² - UB²) / (2 UR UB), sin phi_B = rac(1 - cos²) et I = UR / R1, on a Ls = UB x sin phi_B / (I x w).\n"
     "Laisse seulement Ls vide.\n"
     "Ex : R1 = 440, UR = UB = 24 V, U = 34,4 V, 50 Hz : Ls = 1,4 H.",
     6, v_v3ls, s_v3ls, 0, 0, 0, st_v3ls},
    {"cos phi et angle phi", "cos phi = cos(phi)",
     "Passe du facteur de puissance cos phi à l'angle de déphasage phi entre la tension et le courant (en degrés), et inversement. cos phi = 0,8 correspond à 36,87 degrés ; cos phi = 0,93 à 21,6 degrés.\n"
     "Ex : phi = 60 degrés : cos phi = 0,5.",
     2, v_phicos, s_phicos, 0, 0, 0, st_phicos},
    {"Valeur instantanée", "u = Ueff x rac(2) x sin(w t + phi)",
     "Valeur d'une tension (ou d'un courant) sinusoïdale à l'instant t : valeur maximale rac(2) x Ueff, fréquence f et phase à l'origine phi (en degrés).\n"
     "On ne peut calculer ici que u ou Ueff.\n"
     "Ex : 230 V, 50 Hz, t = 2,5 ms, phi = 0 : u = 230 V.",
     5, v_uinst, s_uinst, 0, 0, 0, st_uinst},
    {"RL série : déphasage", "tan(phi) = L x w / R",
     "Déphasage de la tension sur le courant dans un circuit R + L série : positif, entre 0 et 90 degrés (le courant est en retard).\n"
     "L en mH.\n"
     "Pour trouver R, L ou f, phi doit être entre 0 et 90 degrés.\n"
     "Ex : R = 10 Ohm, L = 100 mH, 50 Hz : phi = 72,3 degrés.",
     4, v_phrl, s_phrl, 0, 0, 0, st_phrl},
    {"RC série : déphasage", "tan(phi) = -1 / (R C w)",
     "Déphasage de la tension sur le courant dans un circuit R + C série : négatif, entre -90 et 0 degrés (le courant est en avance).\n"
     "C en uF.\n"
     "Pour trouver R, C ou f, phi doit être entre -90 et 0 degrés.\n"
     "Ex : R = 100 Ohm, C = 10 uF, 50 Hz : phi = -72,5 degrés.",
     4, v_phrc, s_phrc, 0, 0, 0, st_phrc},
    {"RLC série : déphasage", "tan(phi) = (L w - 1/(C w)) / R",
     "Déphasage de la tension sur le courant dans un circuit R, L, C série.\n"
     "Positif : circuit inductif ; négatif : circuit capacitif ; nul : résonance.\n"
     "L en mH, C en uF.\n"
     "Pour trouver la fréquence, résous plutôt la résonance.\n"
     "Ex : R = 10 Ohm, L = 100 mH, C = 100 uF, 100 Hz : phi = 78 degrés.",
     5, v_phrlc, s_phrlc, 0, 0, 0, st_phrlc},
    {"Facteur de forme", "F = U / <u>",
     "Rapport entre la valeur efficace (U, voltmètre en AC+DC) et la valeur moyenne (<u>, voltmètre en DC).\n"
     "Sinus redressé double alternance : F = 1,11 ; tension continue parfaite : F = 1.\n"
     "Le taux d'ondulation vaut rac(F² - 1).\n"
     "Ex : U = 230 V, <u> = 207,1 V : F = 1,11.",
     3, v_fforme, s_fforme, 0, 0, 0, st_fforme},
    {"Efficace avec du continu", "U = rac(<u>² + Ua²)",
     "Un signal périodique = une partie continue (sa valeur moyenne <u>) + une partie alternative (efficace Ua).\n"
     "Sa valeur efficace totale (multimètre TRMS en AC+DC) se calcule ainsi.\n"
     "Avec des harmoniques : U = rac(<u>² + U1² + U2² + ...).\n"
     "Ex : <u> = 12 V et Ua = 5 V : U = 13 V.",
     3, v_ueffdc, s_ueffdc, 0, 0, 0, st_ueffdc},
};
static const formula_t ch_2[] = {
    {"Mono : P = U I cos phi", "P = U x I x cos phi",
     "Puissance active d'un récepteur monophasé, celle qui est réellement consommée et facturée.\n"
     "Ex : 230 V, 10 A, cos phi 0,8 : 1840 W.",
     4, v_pmono, s_pmono, 0, 0, 0, st_pmono},
    {"Mono : S = U I", "S = U x I",
     "Puissance apparente : ce que le réseau doit fournir.\n"
     "Elle sert à dimensionner les câbles et les transformateurs.\n"
     "Ex : 230 V, 10 A : 2300 VA.",
     3, v_smono, s_smono, 0, 0, 0, st_smono},
    {"Tri : P = rac(3) U I cos phi", "P = rac(3) x U x I x cos phi",
     "Puissance active d'un récepteur triphasé équilibré.\n"
     "U est la tension entre phases, I le courant de ligne.\n"
     "Ex : moteur 400 V, 13,53 A, cos phi 0,8 : 7,5 kW.",
     4, v_ptri, s_ptri, 0, 0, 0, st_ptri},
    {"Tri : S = rac(3) U I", "S = rac(3) x U x I",
     "Puissance apparente d'un système triphasé équilibré.\n"
     "Ex : 400 V, 100 A : 69,28 kVA.",
     3, v_stri, s_stri, 0, 0, 0, st_stri},
    {"Triangle des puissances", "S² = P² + Q² + D²",
     "Relie la puissance apparente S, active P, réactive Q et déformante D.\n"
     "En sinusoïdal D = 0.\n"
     "Le facteur de puissance P / S s'affiche sous les cases (c'est cos phi si D = 0).\n"
     "Ex : P 1000 W, Q 750 var : S = 1250 VA, P/S = 0,8.",
     4, v_spq, s_spq, "P/S", "", a_spq, st_spq},
    {"Mono : Q = U I sin phi", "Q = U x I x sin phi",
     "Puissance réactive d'un récepteur monophasé : elle circule sans être consommée et charge les câbles. sin phi se déduit de cos phi.\n"
     "Ex : 230 V, 10 A, cos phi 0,8 : Q = 1380 var.",
     4, v_qmono, s_qmono, 0, 0, 0, st_qmono},
    {"Tri : Q = rac(3) U I sin phi", "Q = rac(3) x U x I x sin phi",
     "Puissance réactive d'un récepteur triphasé équilibré. sin phi se déduit de cos phi.\n"
     "Ex : 400 V, 13,53 A, cos phi 0,8 : Q = 5,625 kvar.",
     4, v_qtri, s_qtri, 0, 0, 0, st_qtri},
    {"Relèvement du cos phi", "Qc = P x (tan phi - tan phi')",
     "Puissance réactive des condensateurs à installer pour passer d'un cos phi à un cos phi' plus élevé (souvent 0,93) et éviter les pénalités d'énergie réactive.\n"
     "P en kW, Qc en kvar.\n"
     "Ex : 50 kW, cos phi 0,7 vers 0,93 : Qc = 31,3 kvar.",
     4, v_relev, s_relev, 0, 0, 0, st_relev},
    {"Condensateurs en triangle", "C = Qc / (3 x w x U²)",
     "Capacité de chaque condensateur d'une batterie couplée en triangle sur un réseau triphasé.\n"
     "En étoile, il faut des condensateurs 3 fois plus gros.\n"
     "Qc en kvar, C en uF, U tension entre phases.\n"
     "Ex : 31,3 kvar, 400 V, 50 Hz : C = 207,8 uF.",
     4, v_ccond, s_ccond, 0, 0, 0, st_ccond},
    {"Courant d'un moteur tri", "I = Pu / (rac(3) U cos phi x eta)",
     "Courant de ligne absorbé par un moteur triphasé à partir de sa puissance utile Pu (plaque signalétique), de son cos phi et de son rendement eta.\n"
     "Ex : 7,5 kW, 400 V, cos phi 0,8, eta 0,9 : I = 15 A.",
     5, v_imot, s_imot, 0, 0, 0, st_imot},
    {"Tensions : U = rac(3) V", "U = rac(3) x V",
     "Relation entre la tension composée U (entre deux phases) et la tension simple V (phase-neutre) d'un réseau triphasé équilibré.\n"
     "Ex : V = 230 V : U = 398 V (réseau 400 V).",
     2, v_uv, s_uv, 0, 0, 0, st_uv},
    {"Courants : I = rac(3) J", "I = rac(3) x J",
     "En couplage triangle, le courant de ligne I vaut rac(3) fois le courant dans un enroulement J.\n"
     "En étoile, I = J.\n"
     "Ex : J = 10 A : I = 17,3 A.",
     2, v_ij, s_ij, 0, 0, 0, st_ij},
    {"Deux wattmètres", "Q = rac(3) x (P1 - P2)",
     "Mesure d'un système triphasé sans neutre avec deux wattmètres : P = P1 + P2 (s'affiche sous les cases) et Q = rac(3) x (P1 - P2).\n"
     "Ex : P1 = 3000 W, P2 = 1000 W : P = 4000 W, Q = 3464 var.",
     3, v_wat, s_wat, "P", "W", a_wat, st_wat},
    {"Facteur de puissance", "fp = P / S",
     "Définition générale, valable même avec des harmoniques.\n"
     "En sinusoïdal pur, fp = cos phi.\n"
     "Un fp faible oblige à surdimensionner les câbles et le transformateur (S plus grand pour la même puissance utile).\n"
     "Ex : P = 8 kW et S = 10 kVA : fp = 0,8.",
     3, v_fp, s_fp, 0, 0, 0, st_fp},
};
static const formula_t ch_3[] = {
    {"Taux de distorsion THD", "THD = rac(I3² + I5² + ...) / I1",
     "Mesure la déformation d'un courant : fondamental I1 et harmoniques de rang 3, 5, 7, 9 (mets 0 pour ceux qui n'existent pas).\n"
     "Résultat en %.\n"
     "Rangs produits : h = k x p +/- 1 pour un redresseur à p impulsions (PD3 : 5, 7, 11, 13) ; les rangs 3, 9 viennent des charges monophasées (alimentations, éclairage).\n"
     "Ex : I1 100 A, I3 30, I5 20, I7 10, I9 5 : THD = 37,7 %.",
     6, v_thd, s_thd, 0, 0, 0, st_thd},
    {"Courant efficace déformé", "Irms = I1 x rac(1 + THD²)",
     "Valeur efficace du courant total, harmoniques comprises : c'est elle qui échauffe les câbles et fait déclencher les protections.\n"
     "THD en %.\n"
     "Ex : I1 100 A, THD 40 % : Irms = 107,7 A.",
     3, v_irms, s_irms, 0, 0, 0, st_irms},
    {"Facteur de puissance", "lambda = cos phi1 / rac(1 + THD²)",
     "Avec des harmoniques, le facteur de puissance lambda = P / S est inférieur au cos phi du fondamental : la déformation s'ajoute au déphasage.\n"
     "THD en %.\n"
     "Ex : cos phi1 0,9, THD 40 % : lambda = 0,836.",
     3, v_lam, s_lam, 0, 0, 0, st_lam},
};
static const formula_t ch_4[] = {
    {"Loi d'Hopkinson", "N x I = R x Phi",
     "Équivalent magnétique de la loi d'Ohm : la force magnétomotrice N x I (en A.tr) crée le flux Phi à travers la réluctance R du circuit.\n"
     "Ex : 500 spires, 2 A, R = 2e5 A/Wb : Phi = 5 mWb.",
     4, v_hop, s_hop, 0, 0, 0, st_hop},
    {"Réluctance d'un tronçon", "R = l / (mu0 x mur x S)",
     "Réluctance d'une portion de circuit magnétique de longueur l et de section S (en cm²). mu0 = 4 pi 1e-7.\n"
     "Dans l'air (entrefer) mur = 1.\n"
     "Les réluctances en série s'additionnent.\n"
     "Ex : l = 0,5 m, mur = 2000, S = 10 cm² : R = 1,99e5 A/Wb.",
     4, v_relu, s_relu, 0, 0, 0, st_relu},
    {"Induction magnétique", "B = Phi / S",
     "Induction (densité de flux) dans une section S (en m²).\n"
     "Un fer saturé vers 1,5 à 1,8 T.\n"
     "Ex : 1,5 mWb sur 10 cm² (0,001 m²) : 1,5 T.",
     3, v_bind, s_bind, 0, 0, 0, st_bind},
    {"Champ d'excitation", "H = N x I / l",
     "Théorème d'Ampère sur un circuit de longueur moyenne l : le champ H (A/m) ne dépend que du bobinage, B = mu0 mur H.\n"
     "Ex : 500 spires, 2 A, 0,5 m : 2000 A/m.",
     4, v_hexc, s_hexc, 0, 0, 0, st_hexc},
    {"Formule de Boucherot", "U = 4,44 x N x f x B x S",
     "Relie la tension efficace d'une bobine ou d'un transformateur au nombre de spires N, à la fréquence f, à l'induction maximale B (en T) et à la section du circuit S (en cm²).\n"
     "Ex : 230 V, 50 Hz, 1,5 T, 10 cm² : N = 691 spires.",
     5, v_bouch, s_bouch, 0, 0, 0, st_bouch},
    {"Loi de Faraday", "e = N x dPhi / dt",
     "Force électromotrice induite dans une bobine de N spires quand le flux qui la traverse varie de dPhi pendant dt (valeur moyenne).\n"
     "Le courant induit s'oppose à la variation du flux (loi de Lenz).\n"
     "Ex : 200 spires, le flux varie de 0,01 Wb en 0,05 s : e = 40 V.",
     4, v_faraday, s_faraday, 0, 0, 0, st_faraday},
    {"Conducteur en mouvement", "e = B x l x v",
     "F.é.m. induite dans un conducteur de longueur l qui se déplace à la vitesse v perpendiculairement à un champ B.\n"
     "C'est le principe des génératrices et des alternateurs.\n"
     "Ex : B = 0,8 T, l = 0,5 m, v = 10 m/s : e = 4 V.",
     4, v_blv, s_blv, 0, 0, 0, st_blv},
    {"Force de Laplace", "F = B x I x l",
     "Force sur un conducteur de longueur l parcouru par le courant I, placé perpendiculairement à un champ B.\n"
     "C'est le principe des moteurs électriques.\n"
     "Sens : règle des trois doigts de la main droite.\n"
     "Ex : B = 0,8 T, I = 20 A, l = 0,3 m : F = 4,8 N.",
     4, v_laplace, s_laplace, 0, 0, 0, st_laplace},
    {"Inductance d'une bobine", "L = N² / R",
     "Inductance d'une bobine de N spires sur un circuit magnétique de réluctance R (fiche Réluctance).\n"
     "Un entrefer augmente R, donc diminue L.\n"
     "Aussi : L = N x Phi / I.\n"
     "Ex : 500 spires, R = 2e5 A/Wb : L = 1,25 H.",
     3, v_lnr, s_lnr, 0, 0, 0, st_lnr},
};
static const formula_t ch_5[] = {
    {"Charge d'un condensateur", "uc = E (1 - exp(-t / (R C)))",
     "Un condensateur initialement déchargé, branché sur une source E à travers R, se charge de façon exponentielle.\n"
     "Constante de temps tau = R x C (affichée sous les cases) : 63 % de E à t = tau, 95 % à 3 tau, 99 % à 5 tau.\n"
     "C en uF.\n"
     "Ex : E = 12 V, R = 1 kOhm, C = 10 uF, t = 10 ms : uc = 7,59 V.",
     5, v_rcc, s_rcc, "tau", "s", a_rcc, st_rcc},
    {"Décharge d'un condensateur", "uc = E x exp(-t / (R C))",
     "Un condensateur chargé sous E se décharge dans une résistance R : la tension décroît de façon exponentielle.\n"
     "À t = tau = R C il reste 37 % de E, à 3 tau 5 %, à 5 tau moins de 1 %.\n"
     "C en uF.\n"
     "Ex : E = 12 V, R = 1 kOhm, C = 10 uF, t = 10 ms : uc = 4,41 V.",
     5, v_rcd, s_rcd, "tau", "s", a_rcd, st_rcd},
    {"Courant dans une bobine", "i = (U/R) (1 - exp(-t R / L))",
     "Une bobine L en série avec R, branchée sur une tension continue U : le courant s'établit progressivement (on ne peut pas le changer instantanément).\n"
     "Constante de temps tau = L / R (sous les cases).\n"
     "Valeur finale U / R.\n"
     "L en mH.\n"
     "La résistance R ne se calcule pas ici (elle est dans l'exponentielle et en dehors).\n"
     "Ex : U = 24 V, R = 10 Ohm, L = 100 mH, t = 20 ms : i = 2,075 A.",
     5, v_rlmont, s_rlmont, "tau", "s", a_rlmont, st_rlmont},
    {"Échelon du 1er ordre", "s = sinf x (1 - exp(-t / tau))",
     "Réponse d'un système du premier ordre à un échelon : thermique, vitesse d'un moteur, circuit RC ou RL... sinf est la valeur finale, tau la constante de temps. 63 % de sinf à t = tau, 95 % à 3 tau.\n"
     "Ex : sinf = 10, tau = 10 ms, t = 30 ms : s = 9,50.",
     4, v_ech1, s_ech1, 0, 0, 0, st_ech1},
    {"Constante de temps RC", "tau = R x C",
     "Constante de temps d'un circuit R, C : durée de référence de la charge et de la décharge (C en uF).\n"
     "Ex : 1 kOhm et 10 uF : tau = 10 ms.",
     3, v_taurc, s_taurc, 0, 0, 0, st_taurc},
    {"Constante de temps RL", "tau = L / R",
     "Constante de temps d'un circuit R, L : durée caractéristique d'établissement du courant (L en mH).\n"
     "Ex : 100 mH et 10 Ohm : tau = 10 ms.",
     3, v_taurl, s_taurl, 0, 0, 0, st_taurl},
    {"Gain en dB (tensions)", "G = 20 log(Vs / Ve)",
     "Gain en décibels d'un système à partir des tensions (ou des courants). +20 dB : tension x 10 ; +6 dB : x 2 ; 0 dB : inchangé ; -3 dB : x 0,707 (fréquence de coupure) ; -20 dB : divisé par 10.\n"
     "Ex : Vs = 0,5 V, Ve = 5 V : G = -20 dB.",
     3, v_gdbv, s_gdbv, 0, 0, 0, st_gdbv},
    {"Gain en dB (puissances)", "G = 10 log(Ps / Pe)",
     "Gain en décibels à partir des puissances. +3 dB : puissance x 2 ; +10 dB : x 10 ; -3 dB : divisée par 2.\n"
     "Les décibels s'ajoutent quand on met des étages en série.\n"
     "Ex : Pe = 1 W, Ps = 100 W : G = 20 dB.",
     3, v_gdbp, s_gdbp, 0, 0, 0, st_gdbp},
    {"Passe-bas : gain", "G = -10 log(1 + (f / fc)²)",
     "Gain d'un filtre passe-bas du premier ordre à la fréquence f : -3 dB à f = fc, -20 dB par décade au-delà (c'est une pente de -20 dB/décade).\n"
     "Ex : f = 500 Hz, fc = 100 Hz : G = -14,15 dB.",
     3, v_plg, s_plg, 0, 0, 0, st_plg},
    {"Passe-bas : phase", "phi = -atan(f / fc)",
     "Phase de la sortie par rapport à l'entrée pour un filtre passe-bas du premier ordre : 0 degré en basse fréquence, -45 degrés à f = fc, tend vers -90 degrés en haute fréquence.\n"
     "Ex : f = 200 Hz, fc = 100 Hz : phi = -63,4 degrés.",
     3, v_plp, s_plp, 0, 0, 0, st_plp},
    {"Filtre RC : fc", "fc = 1 / (2 x pi x R x C)",
     "Fréquence de coupure à -3 dB d'un filtre RC (passe-bas si on prend la sortie aux bornes de C, passe-haut aux bornes de R).\n"
     "C en uF.\n"
     "Ex : R = 1 kOhm, C = 0,1 uF : fc = 1592 Hz.",
     3, v_fcrc, s_fcrc, 0, 0, 0, st_fcrc},
    {"Filtre RL : fc", "fc = R / (2 x pi x L)",
     "Fréquence de coupure à -3 dB d'un filtre RL (passe-bas si on prend la sortie aux bornes de R).\n"
     "L en mH.\n"
     "Ex : R = 100 Ohm, L = 10 mH : fc = 1592 Hz.",
     3, v_fcrl, s_fcrl, 0, 0, 0, st_fcrl},
    {"2e ordre : amortissement RLC", "m = (R / 2) x rac(C / L)",
     "Coefficient d'amortissement m d'un circuit RLC série. m < 1 : la réponse oscille avant de se stabiliser ; m = 1 : critique (le plus rapide sans dépassement) ; m > 1 : pas d'oscillation.\n"
     "Pulsation propre : w0 = 1 / rac(L C).\n"
     "C en uF.\n"
     "Ex : R = 100 Ohm, L = 0,1 H, C = 10 uF : m = 0,5.",
     4, v_mrlc, s_mrlc, 0, 0, 0, st_mrlc},
    {"2e ordre : dépassement", "D = 100 x exp(-pi m / rac(1 - m²))",
     "Premier dépassement (en %) de la réponse à un échelon d'un système du 2e ordre, d'après son amortissement m (seulement si m < 1). m = 0,7 : environ 5 % ; m = 0,5 : 16 %.\n"
     "On peut aussi chercher m à partir d'un dépassement mesuré.\n"
     "Ex : m = 0,5 : D = 16,3 %.",
     2, v_d2ord, s_d2ord, 0, 0, 0, st_d2ord},
    {"2e ordre : pseudo-période", "Tp = 2 pi / (w0 x rac(1 - m²))",
     "Durée entre deux pics des oscillations amorties (m < 1).\n"
     "On mesure Tp à l'oscilloscope pour retrouver w0 ; si m = 0, Tp = 2 pi / w0 (oscillations sans amortissement).\n"
     "Ex : w0 = 1000 rad/s et m = 0,5 : Tp = 7,255 ms.",
     3, v_tp2ord, s_tp2ord, 0, 0, 0, st_tp2ord},
};
static const formula_t ch_6[] = {
    {"Travail du poids", "W = m x g x h",
     "Énergie à fournir pour monter une masse m d'une hauteur h (g = 9,81).\n"
     "Ex : 120 kg sur 35 m : 41 202 J.",
     3, v_wp, s_wp, 0, 0, 0, st_wp},
    {"Énergie cinétique", "Ec = 1/2 x m x v²",
     "Énergie d'une masse en mouvement.\n"
     "Pour un freinage : F = Ec / d.\n"
     "Pense à convertir km/h en m/s (divise par 3,6).\n"
     "Ex : 350 t à 125 km/h (34,72 m/s) : 211 MJ.",
     3, v_ec, s_ec, 0, 0, 0, st_ec},
    {"Énergie cinétique rotation", "Ec = 1/2 x J x w²",
     "Énergie stockée dans une pièce qui tourne, de moment d'inertie J (volant, rotor).\n"
     "Ex : J = 0,5 kg.m², 100 rad/s : 2500 J.",
     3, v_ecr, s_ecr, 0, 0, 0, st_ecr},
    {"Travail d'un couple", "W = T x theta",
     "Énergie fournie par un moteur de couple T sur un angle theta (1 tour = 6,283 rad).\n"
     "Ex : 150 N.m sur 10,5 tours (65,97 rad) : 9896 J.",
     3, v_wt, s_wt, 0, 0, 0, st_wt},
    {"Puissance et énergie", "P = E / t",
     "Puissance moyenne = énergie échangée divisée par la durée.\n"
     "En Wh et h, on obtient des W.\n"
     "Ex : 12 kWh en 4 h : 3 kW.",
     3, v_pet, s_pet, 0, 0, 0, st_pet},
    {"Puissance : P = F x v", "P = F x v",
     "Puissance mécanique d'une force F qui déplace sa charge à la vitesse v.\n"
     "Ex : 117 kN à 34,7 m/s : 4,06 MW.",
     3, v_pfv, s_pfv, 0, 0, 0, st_pfv},
    {"Puissance : P = T x w", "P = T x w",
     "Puissance d'un arbre qui tourne : couple multiplié par la vitesse angulaire (en rad/s).\n"
     "Ex : 64,5 N.m à 155 rad/s : 10 kW.",
     3, v_ptw, s_ptw, 0, 0, 0, st_ptw},
    {"Vitesse angulaire", "w = 2 x pi x N / 60",
     "Convertit une vitesse en tr/min (plaque moteur) en rad/s (formules de puissance et de couple).\n"
     "Ex : 1480 tr/min : 155 rad/s.",
     2, v_wn, s_wn, 0, 0, 0, st_wn},
    {"Vitesse d'une roue", "v = w x R",
     "Vitesse d'avance d'un véhicule ou d'un tapis, déduite de la rotation de la roue de rayon R (en m).\n"
     "Ex : 20 rad/s, R = 0,3 m : 6 m/s (21,6 km/h).",
     3, v_vwr, s_vwr, 0, 0, 0, st_vwr},
    {"Rendement", "eta = Pu / Pa",
     "Rapport de la puissance utile à la puissance absorbée.\n"
     "Pour une chaîne, on multiplie les rendements de chaque élément.\n"
     "Ex : 7,5 kW utiles pour 8,33 kW absorbés : 0,9.",
     3, v_eta, s_eta, 0, 0, 0, st_eta},
    {"Levage", "P = m x g x V / eta",
     "Puissance du moteur d'un treuil ou d'un monte-charge qui monte la masse m à la vitesse V avec le rendement eta.\n"
     "Ex : 120 kg à 0,3684 m/s (35 m en 95 s), eta 1 : 433,7 W.",
     4, v_lev, s_lev, 0, 0, 0, st_lev},
    {"Pompage", "P = q x g x h / eta",
     "Puissance d'une pompe : q est le débit en litres par seconde (1 litre d'eau = 1 kg), h la hauteur de refoulement.\n"
     "Ex : 5 l/s sur 20 m, eta 0,7 : 1401 W.",
     4, v_pomp, s_pomp, 0, 0, 0, st_pomp},
    {"Puissance hydraulique", "P = Qv x p",
     "Puissance transportée par un fluide : débit volumique en m3/s multiplié par la pression en Pa (1 bar = 100 000 Pa).\n"
     "Ex : 0,01 m3/s sous 5 bar : 5000 W.",
     3, v_hyd, s_hyd, 0, 0, 0, st_hyd},
    {"Freinage : force", "F = Ec / d",
     "Force moyenne de freinage nécessaire pour dissiper l'énergie cinétique Ec sur la distance d.\n"
     "Ex : 211 MJ sur 1800 m : 117,2 kN.",
     3, v_fd, s_fd, 0, 0, 0, st_fd},
    {"Réducteur : couple", "CC = eta x CM / K",
     "Couple à la sortie d'un réducteur (ou d'un engrenage, d'une poulie).\n"
     "K = vitesse de sortie / vitesse du moteur : si le réducteur ralentit (K < 1), le couple augmente.\n"
     "Ex : CM = 10 N.m, K = 0,1, eta 0,9 : 90 N.m.",
     4, v_red, s_red, 0, 0, 0, st_red},
    {"Inertie ramenée au moteur", "J = JM + JC / K²",
     "Moment d'inertie total vu par l'arbre du moteur : celui du moteur plus celui de la charge ramené par le rapport de réduction K (vitesse charge / vitesse moteur).\n"
     "Ex : JM 0,02, JC 2, K 0,1 : J = 200,02 kg.m².",
     4, v_jram, s_jram, 0, 0, 0, st_jram},
    {"Temps d'accélération", "t = J x w / (Cm - Cr)",
     "Durée pour amener une inertie J à la vitesse w avec un couple moteur Cm constant, contre un couple résistant Cr.\n"
     "Vient de Cm - Cr = J x dw/dt.\n"
     "Ex : J 0,5, w 100 rad/s, Cm 20, Cr 10 : 5 s.",
     5, v_tacc, s_tacc, 0, 0, 0, st_tacc},
    {"PFD en translation", "F = m x a",
     "Principe fondamental de la dynamique : la somme des forces F (motrices moins résistantes) donne l'accélération a d'une masse m. a = 0 : vitesse constante ou arrêt.\n"
     "Ex : 1200 kg accélérés à 2 m/s² : F = 2400 N.",
     3, v_pfd, s_pfd, 0, 0, 0, st_pfd},
    {"Mouv. accéléré : vitesse", "v = v0 + a x t",
     "Vitesse après une durée t d'accélération constante a, en partant de la vitesse v0.\n"
     "Freinage : a négatif.\n"
     "En rotation, même formule avec w (rad/s) et l'accélération angulaire.\n"
     "Ex : départ arrêté, a = 2 m/s², t = 5 s : v = 10 m/s (36 km/h).",
     4, v_mua_v, s_mua_v, 0, 0, 0, st_mua_v},
    {"Mouv. accéléré : distance", "d = 1/2 x a x t²",
     "Distance parcourue en partant de l'arrêt avec une accélération constante a pendant t.\n"
     "Sert pour une phase d'accélération ou de freinage d'un convoyeur, d'un ascenseur, d'un véhicule.\n"
     "Ex : a = 2 m/s² pendant 5 s : d = 25 m.",
     3, v_mua_d, s_mua_d, 0, 0, 0, st_mua_d},
    {"Moment d'une force", "T = F x d",
     "Couple créé par une force F perpendiculaire au bras de levier de longueur d (distance entre l'axe et la droite d'action de la force).\n"
     "Treuil : d = rayon du tambour.\n"
     "Ex : 50 N au bout d'une manivelle de 0,3 m : T = 15 N.m.",
     3, v_moment, s_moment, 0, 0, 0, st_moment},
    {"Inertie d'un cylindre plein", "J = 1/2 x m x R²",
     "Moment d'inertie d'un cylindre plein (rotor, tambour, volant) tournant autour de son axe.\n"
     "Cylindre creux à paroi mince : J = m x R².\n"
     "Ex : 20 kg, rayon 0,1 m : J = 0,1 kg.m².",
     3, v_jcyl, s_jcyl, 0, 0, 0, st_jcyl},
    {"Charge quadratique", "T2 = T1 x (n2 / n1)²",
     "Pompe centrifuge, ventilateur : le couple résistant varie comme le carré de la vitesse (et la puissance comme le cube).\n"
     "Sert à trouver le point de fonctionnement à une autre vitesse, par exemple avec un variateur.\n"
     "Ex : 40 N.m à 1500 tr/min : à 1000 tr/min, T2 = 17,78 N.m.",
     4, v_cquad, s_cquad, 0, 0, 0, st_cquad},
    {"Facteur de charge", "Fc = E / (Pn x t)",
     "Énergie réellement produite par une installation divisée par celle qu'elle produirait à pleine puissance tout le temps.\n"
     "Ordres de grandeur : éolien terrestre 0,22 à 0,25 ; photovoltaïque 0,12 à 0,15 ; nucléaire 0,7 à 0,8.\n"
     "Sert à dimensionner : Pn = E / (Fc x t).\n"
     "Sur un an, t = 8760 h.\n"
     "Ex : éolienne de 2000 kW qui produit 4 400 000 kWh en un an : Fc = 0,251.",
     4, v_fcharge, s_fcharge, 0, 0, 0, st_fcharge},
};
static const formula_t ch_7[] = {
    {"Celsius et kelvin", "T = theta + 273,15",
     "Température absolue T (en kelvin) à partir de la température theta en degrés Celsius. 0 K = -273,15 degrés.\n"
     "Un écart de 1 degrés vaut un écart de 1 K.\n"
     "Obligatoire pour le rayonnement (loi de Stefan, loi de Wien).\n"
     "Ex : 25 degrés = 298,15 K.",
     2, v_kelvin, s_kelvin, 0, 0, 0, st_kelvin},
    {"Énergie pour chauffer", "Q = m x c x dT",
     "Énergie à apporter pour élever de dT la température d'une masse m (variation d'énergie interne). c : capacité thermique massique ; eau 4185, acier 460, cuivre 385, aluminium 900 J/(kg.K). 1 kWh = 3,6e6 J.\n"
     "Ex : 200 L d'eau chauffés de 50 degrés : Q = 41,85e6 J (11,6 kWh).",
     4, v_qmc, s_qmc, 0, 0, 0, st_qmc},
    {"Changement d'état", "Q = m x L",
     "Énergie pour faire fondre ou vaporiser une masse m sans changer sa température.\n"
     "L : chaleur latente ; fusion de la glace 334 000 J/kg, vaporisation de l'eau 2 260 000 J/kg.\n"
     "Ex : faire fondre 2 kg de glace : Q = 668 000 J.",
     3, v_qml, s_qml, 0, 0, 0, st_qml},
    {"Temps de chauffe", "t = m x c x dT / P",
     "Durée pour chauffer une masse m de dT avec une puissance de chauffe P, sans pertes.\n"
     "Avec des pertes, utilise la puissance réellement transmise (rendement x P).\n"
     "Ex : chauffe-eau 200 L, +50 degrés, 2200 W : t = 19 023 s (5 h 17).",
     5, v_tchauf, s_tchauf, 0, 0, 0, st_tchauf},
    {"Résistance thermique paroi", "Rth = e / (lambda x S)",
     "Résistance d'une paroi au passage de la chaleur par conduction. e : épaisseur ; lambda : conductivité thermique (cuivre 390, acier 50, brique 0,8, laine de verre 0,04 W/(m.K)) ; S : surface.\n"
     "Des parois l'une sur l'autre : les Rth s'ajoutent.\n"
     "Ex : mur de brique de 0,2 m, 10 m² : Rth = 0,025 K/W.",
     4, v_rthp, s_rthp, 0, 0, 0, st_rthp},
    {"Flux thermique", "P = dT / Rth",
     "Puissance thermique (flux) qui traverse une résistance thermique quand il y a l'écart de température dT entre ses deux faces.\n"
     "C'est la loi d'Ohm de la thermique : dT comme une tension, P comme un courant.\n"
     "Ex : 20 degrés d'écart à travers Rth = 0,025 K/W : P = 800 W.",
     3, v_fluxth, s_fluxth, 0, 0, 0, st_fluxth},
    {"Échauffement d'un composant", "theta = theta_a + Rth x P",
     "Température finale d'un composant (semi-conducteur et son dissipateur, enroulement de machine, câble) qui dissipe P dans une ambiance à theta_a.\n"
     "Rth : résistance thermique totale jusqu'à l'air ambiant.\n"
     "Ex : 30 W, Rth = 1,5 K/W, ambiance 40 degrés : theta = 85 degrés.",
     4, v_tjonc, s_tjonc, 0, 0, 0, st_tjonc},
    {"Constante de temps thermique", "tau = Rth x Cth",
     "Un corps qui chauffe suit une exponentielle (1er ordre) : 63 % de l'échauffement final à tau, 95 % à 3 tau.\n"
     "Cth = m x c est sa capacité thermique.\n"
     "Pour la courbe, voir la fiche Échelon du 1er ordre.\n"
     "Ex : Rth = 0,5 K/W et Cth = 2000 J/K : tau = 1000 s (16 min 40).",
     3, v_tauth, s_tauth, 0, 0, 0, st_tauth},
    {"Rayonnement (Stefan)", "P = eps x sigma x S x (T²)²",
     "Puissance rayonnée par une surface S à la température absolue T (en kelvin !), avec sigma = 5,67e-8 (unités SI).\n"
     "L'émissivité eps est entre 0 et 1 (corps noir : 1).\n"
     "La puissance rayonnée croît très vite avec la température.\n"
     "Ex : 1 m² à 100 degrés (373,15 K), eps = 0,9 : P = 989,5 W.",
     4, v_stefan, s_stefan, 0, 0, 0, st_stefan},
};
static const formula_t ch_8[] = {
    {"Débit volumique", "Qv = v x S",
     "Débit d'un fluide qui passe à la vitesse moyenne v dans une conduite de section S.\n"
     "Le débit se conserve : si la section diminue, la vitesse augmente (équation de continuité). 1 m3/h = 1/3600 m3/s.\n"
     "Ex : 2 m/s dans 0,01 m² : Qv = 0,02 m3/s (72 m3/h).",
     3, v_qv, s_qv, 0, 0, 0, st_qv},
    {"Débit massique", "Qm = rho x Qv",
     "Masse de fluide qui passe par seconde. rho : masse volumique (eau 1000 kg/m3, air 1,2 kg/m3).\n"
     "Ex : 0,02 m3/s d'eau : Qm = 20 kg/s.",
     3, v_qm, s_qm, 0, 0, 0, st_qm},
    {"Pression", "p = F / S",
     "Pression exercée par une force F répartie sur une surface S. 1 bar = 1e5 Pa ; 1 atm = 101 325 Pa.\n"
     "Pression absolue = pression relative (manomètre) + pression atmosphérique.\n"
     "Ex : 500 N sur 0,01 m² : p = 50 000 Pa (0,5 bar).",
     3, v_pfs, s_pfs, 0, 0, 0, st_pfs},
    {"Statique des fluides", "dp = rho x g x h",
     "Différence de pression entre deux points d'un fluide au repos séparés de la hauteur h (g = 9,81).\n"
     "Dans l'eau : environ 1 bar tous les 10 m.\n"
     "Ex : 10 m d'eau : dp = 98 100 Pa (0,98 bar).",
     3, v_rhogh, s_rhogh, 0, 0, 0, st_rhogh},
    {"Vitesse d'écoulement", "v = rac(2 x g x h)",
     "Théorème de Bernoulli appliqué à un réservoir qui se vide par le bas (formule de Torricelli) : vitesse de sortie du fluide sous une hauteur h, sans pertes (g = 9,81).\n"
     "C'est aussi la vitesse d'un objet qui tombe de h.\n"
     "Ex : h = 5 m : v = 9,90 m/s.",
     2, v_torri, s_torri, 0, 0, 0, st_torri},
    {"Nombre de Reynolds", "Re = v x d / nu",
     "Dit si l'écoulement dans une conduite de diamètre d est laminaire (Re < 2000) ou turbulent (Re > 3000). nu : viscosité cinématique (eau à 20 degrés : 1e-6 m²/s).\n"
     "Sert ensuite à calculer les pertes de charge.\n"
     "Ex : eau à 1 m/s dans 5 cm : Re = 50 000 (turbulent).",
     4, v_reyn, s_reyn, 0, 0, 0, st_reyn},
    {"Turbine hydraulique", "P = eta x rho x g x Qv x H",
     "Puissance fournie par une turbine (centrale hydraulique) sous une hauteur de chute H avec un débit Qv (g = 9,81).\n"
     "Pour une pompe, c'est l'inverse : P absorbée = rho g Qv H / eta (fiche Pompage).\n"
     "Ex : eta = 0,9, 2 m3/s d'eau, chute de 50 m : P = 882 900 W.",
     5, v_turb, s_turb, 0, 0, 0, st_turb},
    {"Surface balayée (éolienne)", "S = pi x D² / 4",
     "Surface du disque balayé par les pales d'une éolienne de diamètre D (D = 2 x longueur de pale).\n"
     "Ex : rotor de 80 m : S = 5026,5 m².",
     2, v_sbal, s_sbal, 0, 0, 0, st_sbal},
    {"Puissance d'une éolienne", "P = 1/2 x rho x S x v³ x Cp",
     "Puissance récupérée sur le vent de vitesse v.\n"
     "Elle varie comme le CUBE de la vitesse : 2 fois plus de vent = 8 fois plus de puissance.\n"
     "Loi de Betz : Cp ne peut pas dépasser 16/27 = 0,593 ; une bonne éolienne atteint 0,4 à 0,45. rho de l'air : 1,225 kg/m3.\n"
     "Ex : S = 5026,5 m², vent de 10 m/s, Cp = 0,4 : P = 1,23e6 W.",
     5, v_eol, s_eol, 0, 0, 0, st_eol},
};
static const formula_t ch_9[] = {
    {"Capacité : Q = I x t", "Q = I x t",
     "Charge fournie par une batterie, en ampères-heures (1 Ah = 3600 C).\n"
     "Sert à calculer l'autonomie.\n"
     "Ex : 2 A pendant 5 h : 10 Ah.",
     3, v_bq, s_bq, 0, 0, 0, st_bq},
    {"Énergie : W = U x Q", "W = U x Q",
     "Énergie stockée : tension nominale fois capacité (V x Ah = Wh).\n"
     "Ex : 3,7 V et 3 Ah : 11,1 Wh.",
     3, v_bw, s_bw, 0, 0, 0, st_bw},
    {"Énergie spécifique", "Es = U x Q / m",
     "Énergie stockée par kilogramme : sert à comparer les technologies (plomb 30 à 40 Wh/kg, lithium-ion 150 à 250 Wh/kg).\n"
     "Ex : 12 V, 60 Ah, 17 kg (plomb) : 42,4 Wh/kg.",
     4, v_bes, s_bes, 0, 0, 0, st_bes},
    {"Tension en charge", "U = E - r x I",
     "Une pile ou un accumulateur a une f.é.m.\n"
     "E et une résistance interne r : la tension aux bornes baisse quand le courant augmente.\n"
     "Le courant de court-circuit E / r s'affiche sous les cases.\n"
     "Ex : E 12,6 V, r 0,02 Ohm, 30 A : U = 12 V.",
     4, v_bu, s_bu, "Icc", "A", a_bu, st_bu},
    {"Temps de recharge", "t = W / (eta x U x I)",
     "Durée de recharge d'une batterie d'énergie W (en Wh) avec un chargeur de tension U et de courant I, de rendement eta.\n"
     "Ex : 12 kWh, eta 0,85, 230 V, 16 A : 3,84 h.",
     5, v_brec, s_brec, 0, 0, 0, st_brec},
    {"Pack en série", "Utot = n x Ucell",
     "Éléments en série : les tensions s'additionnent, la capacité reste celle d'un élément.\n"
     "Ex : 96 éléments de 3,75 V : 360 V.",
     3, v_bps, s_bps, 0, 0, 0, st_bps},
    {"Pack en parallèle", "Qtot = n x Qcell",
     "Éléments en parallèle : les capacités s'additionnent, la tension reste celle d'un élément.\n"
     "Ex : 3 éléments de 2,5 Ah : 7,5 Ah.",
     3, v_bpp, s_bpp, 0, 0, 0, st_bpp},
    {"Faraday : Q = n x F", "Q = n x F",
     "Charge transportée par n moles d'électrons échangés : F = 96485 C/mol.\n"
     "Fait le lien entre l'équation chimique et la capacité d'une pile.\n"
     "Ex : 2 mol d'électrons : 192 970 C (53,6 Ah).",
     3, v_bfar, s_bfar, 0, 0, 0, st_bfar},
};
static const formula_t ch_10[] = {
    {"Chaleur : Q = n x DcH", "Q = n x DcH",
     "Chaleur dégagée par la combustion de n moles, avec l'enthalpie de combustion molaire (en valeur absolue).\n"
     "Ex : 33 mol de pentadécane (10 000 kJ/mol) : 330 000 kJ.",
     3, v_cqn, s_cqn, 0, 0, 0, st_cqn},
    {"Chaleur : Q = m x PCI", "Q = m x PCI",
     "Chaleur dégagée par une masse de combustible : PCI (vapeur d'eau non condensée) ou PCS (condensée, un peu plus élevé).\n"
     "Pour un moteur, on utilise le PCI.\n"
     "Ex : 1 kg d'essence (43 MJ/kg) : 43 MJ.",
     3, v_cqm, s_cqm, 0, 0, 0, st_cqm},
    {"Enthalpie de réaction", "DrH = Hprod - Hreac",
     "Variation d'enthalpie d'une réaction : somme des enthalpies de formation des produits (x coefficients) moins celle des réactifs.\n"
     "Négative : la réaction dégage de la chaleur.\n"
     "Fais les sommes à part.\n"
     "Ex : CH4 + 2 O2 : produits -393,5 + 2 x (-241,8) = -877,1 ; réactif -74,8 : DrH = -802,3 kJ/mol.",
     3, v_cdh, s_cdh, 0, 0, 0, st_cdh},
    {"Puissance thermique", "P = Q / t",
     "Puissance libérée par la combustion : chaleur divisée par la durée.\n"
     "Avec Q en MJ et t en s, P est en MW ; ici le résultat est en kW.\n"
     "Ex : 330 MJ en 3600 s : 91,7 kW.",
     3, v_cpth, s_cpth, 0, 0, 0, st_cpth},
    {"Rendement thermique", "eta = Pm / Pth",
     "Rapport de la puissance mécanique fournie à la puissance thermique du combustible.\n"
     "Un moteur thermique atteint 25 à 40 %.\n"
     "Ex : 34 kW pour 91,7 kW : 0,37.",
     3, v_cetath, s_cetath, 0, 0, 0, st_cetath},
};
static const formula_t ch_11[] = {
    {"Photon : énergie et lambda", "E = h x c / lambda",
     "Énergie d'un photon (en eV) en fonction de sa longueur d'onde (en nm).\n"
     "Une cellule ne convertit que les photons dont l'énergie dépasse son gap Eg : lambda max = h c / Eg.\n"
     "Ex : silicium Eg = 1,12 eV : lambda max = 1107 nm.",
     2, v_phot, s_phot, 0, 0, 0, st_phot},
    {"Production annuelle", "W = Ens x S x eta",
     "Énergie produite par an par une installation : ensoleillement annuel (kWh/m²/an), surface de panneaux S et rendement.\n"
     "Ex : 1400 kWh/m²/an, 25 m², eta 0,15 : 5250 kWh/an.",
     4, v_pvw, s_pvw, 0, 0, 0, st_pvw},
    {"Rendement d'un panneau", "eta = P / (E x S)",
     "Puissance électrique fournie divisée par la puissance lumineuse reçue : éclairement E (1000 W/m² en conditions standard) fois surface S.\n"
     "Ex : 300 W sur 1,7 m² à 1000 W/m² : 0,176.",
     4, v_pveta, s_pveta, 0, 0, 0, st_pveta},
    {"Éclairement", "E = Phi / S",
     "Éclairement en lux : flux lumineux reçu par unité de surface.\n"
     "Le bureau demande environ 500 lux.\n"
     "Ex : 3000 lm sur 6 m² : 500 lux.",
     3, v_lux, s_lux, 0, 0, 0, st_lux},
    {"Loi en 1/d²", "E = I / d²",
     "Éclairement produit par une source ponctuelle d'intensité I (en candelas) à la distance d, perpendiculairement.\n"
     "Ex : 1000 cd à 2 m : 250 lux.",
     3, v_d2, s_d2, 0, 0, 0, st_d2},
    {"Efficacité lumineuse", "eta = Phi / P",
     "Flux lumineux obtenu par watt électrique : sert à comparer les lampes (incandescence 15, LED 100 à 150 lm/W).\n"
     "Ex : 1600 lm pour 15 W : 107 lm/W.",
     3, v_eff, s_eff, 0, 0, 0, st_eff},
    {"Temps d'amortissement", "T = Cout / Gain",
     "Nombre d'années pour que les économies annuelles remboursent l'investissement.\n"
     "Ex : 20 000 EUR et 805 EUR/an : 24,8 ans.",
     3, v_amort, s_amort, 0, 0, 0, st_amort},
    {"Éclairement sur un plan", "E = E0 x sin(alpha)",
     "Un plan reçoit moins de puissance quand les rayons sont rasants : E0 est l'éclairement mesuré perpendiculairement aux rayons et alpha l'angle (en degrés) entre les rayons et le plan.\n"
     "Plein sud, un panneau bien incliné vise alpha = 90 degrés à midi.\n"
     "Ex : E0 = 1000 W/m², alpha = 30 degrés : E = 500 W/m².",
     3, v_pvinc, s_pvinc, 0, 0, 0, st_pvinc},
    {"Longueur d'onde", "lambda = c / f",
     "Longueur d'onde d'une onde électromagnétique de fréquence f (c = 3e8 m/s).\n"
     "Visible : 400 nm (violet) à 800 nm (rouge) ; en dessous, UV ; au-dessus, infrarouge puis micro-ondes et ondes radio.\n"
     "Ex : f = 5e14 Hz : lambda = 6e-7 m (600 nm, orange).",
     2, v_lamf, s_lamf, 0, 0, 0, st_lamf},
    {"Loi de Wien", "lambda max = 2,898e-3 / T",
     "Longueur d'onde où un corps chaud émet le plus, selon sa température absolue T (en kelvin).\n"
     "C'est l'idée de la température de couleur : 2700 K = lumière chaude (jaune), 6500 K = lumière froide (bleutée).\n"
     "Ex : Soleil, 5800 K : lambda max = 4,997e-7 m (500 nm).",
     2, v_wien, s_wien, 0, 0, 0, st_wien},
};
static const formula_t ch_12[] = {
    {"Résistance d'un câble", "R = rho x L / S",
     "Résistance d'un conducteur.\n"
     "Sert à calculer la résistance de la boucle de défaut (phase + PE) avant de calculer le courant de défaut.\n"
     "rho : cuivre 0,0225 et aluminium 0,036 (Ohm.mm²/m, valeurs Schneider).\n"
     "Section au-dessus de 120 mm² : majorer R de 15 % (150 mm²), 20 % (185 mm²) ou 25 % (240 mm²).",
     4, v_cable, s_cable, 0, 0, 0, st_cable},
    {"TT : sensibilité du DDR", "IDn <= UL / Ra",
     "En schéma TT, le DDR doit couper avant que la tension de contact dépasse UL : 50 V, ou 25 V sur chantier et local agricole.\n"
     "Laisse IDn vide pour trouver la sensibilité maximale du DDR, ou Ra vide pour la prise de terre maximale.\n"
     "Ex : DDR 300 mA et UL 50 V donnent Ra max = 166,7 Ohm.",
     3, v_tt, s_tt, 0, 0, 0, st_tt},
    {"TT : courant et Uc", "Id = U0 / (Rn + Ra + Rd)",
     "Courant d'un défaut d'isolement en schéma TT : il passe par la prise de terre du neutre Rn, la prise de terre des masses Ra et la résistance du défaut Rd (0 pour un défaut franc).\n"
     "Uc = Ra x Id s'affiche sous les cases : si Uc dépasse 50 V, il faut un DDR.\n"
     "Ex : Rn 15, Ra 25, Rd 2 : Id = 5,476 A, Uc = 136,9 V (dangereux).",
     5, v_ttid, s_ttid, "Uc", "V", a_ttid, st_ttid},
    {"TN : courant de défaut", "Id = 0.8 x U0 / (Rph + RPE)",
     "Courant d'un défaut franc phase-masse en TN.\n"
     "Le disjoncteur doit déclencher : il faut Id >= Ia (seuil magnétique).\n"
     "Le 0,8 tient compte de la chute de tension en amont du circuit.\n"
     "La tension de contact Uc = RPE x Id s'affiche sous les cases.\n"
     "Temps de coupure maximal (circuits <= 32 A) : U0 de 120 à 230 V : TT 0,2 s, TN 0,4 s ; U0 de 230 à 400 V : TT 0,07 s, TN 0,2 s.\n"
     "Autres circuits : TT 1 s, TN 5 s.\n"
     "Ex : 35 mm², 60 m : Rph = RPE = 0,0386 Ohm, Id = 2385 A, Uc = 92 V.",
     4, v_tn, s_tn, "Uc", "V", a_tn, st_tn},
    {"TN : longueur maximale", "Lmax = 0.8 U0 Sph / (rho (1+m) Ia)",
     "Longueur maximale de câble protégée contre les contacts indirects : au-delà, un défaut en bout de ligne est trop faible pour faire déclencher le disjoncteur.\n"
     "m = Sph / SPE.\n"
     "Industriel : Ia = 1,2 x Im (tolérance 20 %).\n"
     "Domestique courbe C : Ia = Im = 10 x In.\n"
     "Ex : Im 1600 A (Ia 1920 A), 35 mm², m = 1 : Lmax = 74,5 m.",
     6, v_lmax, s_lmax, 0, 0, 0, st_lmax},
    {"IT : premier défaut", "Id = U0 / (Z + Rn + Ra)",
     "Au premier défaut en schéma IT, le courant est très faible car la boucle passe par l'impédance Z qui relie le neutre à la terre (souvent 1500 Ohm).\n"
     "Il n'y a pas de danger : on continue l'exploitation et un CPI signale le défaut.\n"
     "Condition : Uc = Ra x Id <= 50 V (s'affiche sous les cases).\n"
     "Si l'exercice donne une seule prise de terre Ru pour le neutre et les masses, mets Rn = 0 et Ra = Ru.\n"
     "Ex (TD SLT) : Z = 2000 Ohm, Ru = 20 Ohm : Id = 0,114 A et Uc = 2,3 V.",
     5, v_itid, s_ttid, "Uc", "V", a_itid, st_itid},
    {"IT : Lmax 2e défaut (N)", "Lmax = 0.8 U0 rac(3) Sph / (2 rho (1+m) Ia)",
     "Longueur maximale protégée au deuxième défaut en IT, neutre NON distribué (masses interconnectées) : la boucle de défaut traverse deux câbles, d'où le facteur 2, et la tension entre phases remplace la tension simple.\n"
     "m = Sph / SPE.\n"
     "Même Ia que pour le TN : 1,2 x Im en industriel.\n"
     "Même longueur que le TN multipliée par 0,866.",
     6, v_lmax, s_itl1, 0, 0, 0, st_itl1},
    {"IT : Lmax 2e défaut (avec N)", "Lmax = 0.8 U0 S1 / (2 rho (1+m) Ia)",
     "Longueur maximale protégée au deuxième défaut en IT, neutre distribué : on utilise la tension simple U0 et la section S1 (Sph si le neutre a la même section, sinon la section du neutre).\n"
     "Mets S1 dans la case Sph.\n"
     "m = Sph / SPE.\n"
     "Le facteur 2 vient des deux câbles dans la boucle de défaut.\n"
     "Même longueur que le TN divisée par 2.",
     6, v_lmax, s_itl2, 0, 0, 0, st_itl2},
};
static const formula_t ch_13[] = {
    {"Ib monophasé", "Ib = P / (U x cos phi)",
     "Courant d'emploi d'un circuit monophasé : point de départ du choix du câble et du calibre du disjoncteur.\n"
     "Ex : 3,5 kW, 230 V, cos phi 1 : 15,2 A.",
     4, v_ibm, s_ibm, 0, 0, 0, st_ibm},
    {"Ib triphasé", "Ib = P / (rac(3) x U x cos phi)",
     "Courant d'emploi d'un circuit triphasé équilibré.\n"
     "U est la tension entre phases.\n"
     "Ex : 15 kW, 400 V, cos phi 0,8 : 27,06 A.",
     4, v_ibt, s_ibt, 0, 0, 0, st_ibt},
    {"Ib à partir de S", "Ib = S / (rac(3) x U)",
     "Courant d'emploi quand on connaît la puissance apparente : départ d'un transformateur, d'un tableau.\n"
     "Ex : 100 kVA, 400 V : 144,3 A.",
     3, v_ibs, s_ibs, 0, 0, 0, st_ibs},
    {"Courant fictif I'z", "I'z = In / K",
     "Pour choisir la section, on divise le calibre In de la protection par le coefficient global K = Km x Kn x Kt (mode de pose, nombre de circuits, température) puis on cherche dans les tableaux une section dont Iz >= I'z.\n"
     "Conditions à respecter : Ib <= In <= Iz et I2 <= 1,45 x Iz (disjoncteur : I2 = 1,45 x In).\n"
     "Ex : In 32 A, K = 0,8 x 0,7 : I'z = 57,1 A.",
     3, v_izf, s_izf, 0, 0, 0, st_izf},
    {"Chute de tension mono", "dU = 2 x rho x L x cos phi x Ib / S",
     "Chute de tension en ligne monophasée (aller + retour), pour des sections jusqu'à 50 mm² où la réactance est négligeable.\n"
     "Limites NF C 15-100 : 3 % pour l'éclairage, 5 % pour les autres usages (depuis le réseau BT public).\n"
     "Ex : cuivre 10 mm², 50 m, 15 A, cos phi 0,9 : 2,03 V (0,88 %).",
     6, v_dum, s_dum, 0, 0, 0, st_dum},
    {"Chute de tension tri", "dU = rac(3) x rho x L x cos phi x Ib / S",
     "Chute de tension entre phases d'une ligne triphasée équilibrée, sections jusqu'à 50 mm² (réactance négligée).\n"
     "Même limites : 3 % éclairage, 5 % autres usages.\n"
     "Ex : cuivre 10 mm², 50 m, 27,06 A, cos phi 0,8 : 4,22 V (1,05 %).",
     6, v_dut, s_dut, 0, 0, 0, st_dut},
    {"Chute de tension en %", "dU% = 100 x dU / Un",
     "Chute de tension relative, à comparer à 3 % (éclairage) ou 5 % (autres usages).\n"
     "Ex : 4,33 V sur 400 V : 1,08 %.",
     3, v_dup, s_dup, 0, 0, 0, st_dup},
    {"Icc triphasé", "Icc = U / (rac(3) x Z)",
     "Courant de court-circuit triphasé en un point : U tension entre phases, Z impédance totale en amont (réseau, transformateur, câbles).\n"
     "Sert à choisir le pouvoir de coupure.\n"
     "Ex : 400 V, Z 8,4 mOhm : 27,5 kA.",
     3, v_icc3, s_icc3, 0, 0, 0, st_icc3},
    {"Icc biphasé", "Icc = U / (2 x Z)",
     "Court-circuit entre deux phases : plus faible que le triphasé (environ 87 %).\n"
     "Sert à vérifier le déclenchement magnétique.\n"
     "Ex : 400 V, Z 8,4 mOhm : 23,8 kA.",
     3, v_icc2, s_icc2, 0, 0, 0, st_icc2},
    {"Icc phase-neutre", "Icc = V / (Z + ZN)",
     "Court-circuit entre une phase et le neutre : V est la tension simple, Z l'impédance de la phase et ZN celle du neutre (plus élevée en général).\n"
     "C'est souvent le courant de court-circuit minimal.\n"
     "Ex : 230 V, Z 8,4 mOhm, ZN 12 mOhm : 11,3 kA.",
     4, v_icc1, s_icc1, 0, 0, 0, st_icc1},
    {"Contrainte thermique I²t", "S = I x rac(t) / k",
     "Section minimale pour qu'un conducteur supporte un court-circuit de courant I pendant le temps t : I²t <= k² x S².\n"
     "Sert aussi à dimensionner le conducteur de protection PE.\n"
     "k : cuivre 115 (PVC) ou 143 (PR/EPR) ; aluminium 76 (PVC) ou 94 (PR/EPR).\n"
     "Ex : 5000 A pendant 0,2 s, cuivre PVC : S = 19,4 mm².",
     4, v_i2t, s_i2t, 0, 0, 0, st_i2t},
    {"Chute de tension complète", "dU = b (rho L cos/S + lam L sin) Ib",
     "Formule de la NF C 15-100 avec la réactance de la ligne : b = 1 en triphasé équilibré, b = 2 en monophasé. rho = 0,0225 Ohm.mm²/m (cuivre), 0,036 (aluminium). lam est la réactance linéique, 0,08 mOhm/m en général (mets 0 pour une section inférieure ou égale à 50 mm²).\n"
     "L en m, S en mm². cos phi ne peut pas être calculé ici.\n"
     "dU est la chute simple (phase-neutre) : pour le %, divise par 230 V ; entre phases en triphasé, multiplie par rac(3).\n"
     "Ex : tri, cuivre 10 mm², 50 m, 27,06 A, cos phi 0,8 : dU = 2,50 V (1,09 % de 230 V).",
     8, v_dufull, s_dufull, 0, 0, 0, st_dufull},
};
static const formula_t ch_14[] = {
    {"Rapport de transformation", "m = U2 / U1",
     "Rapport des tensions à vide, égal au rapport des nombres de spires N2 / N1. m < 1 : abaisseur.\n"
     "Triphasé : couplage Yy ou Dd : m = N2 / N1 ; Dy : m = rac(3) x N2 / N1 ; Yd : m = N2 / (rac(3) x N1).\n"
     "Ici U1 et U2 sont les tensions entre phases.\n"
     "Ex : 2200 V vers 230 V : m = 0,1045.",
     3, v_mtr, s_mtr, 0, 0, 0, st_mtr},
    {"Courants (transfo parfait)", "I1 = m x I2",
     "Pour un transformateur parfait, les puissances apparentes sont égales : U1 I1 = U2 I2, donc I1 = m x I2.\n"
     "Un abaisseur a un courant secondaire plus grand.\n"
     "Ex : m = 0,1045, I2 = 200 A : I1 = 20,9 A.",
     3, v_i12, s_i12, 0, 0, 0, st_i12},
    {"Essai à vide : P10", "P10 = U1 x I10 x cos phi10",
     "À vide, la puissance absorbée est presque toute en pertes fer (les pertes Joule sont négligeables).\n"
     "Elle donne aussi le cos phi à vide.\n"
     "Ex : 2200 V, 0,5 A, cos phi 0,2 : P10 = 220 W.",
     4, v_p10, s_p10, 0, 0, 0, st_p10},
    {"Résistance des pertes fer", "Rf = U1² / P10",
     "Résistance placée en parallèle sur le primaire pour représenter les pertes fer mesurées à vide.\n"
     "Ex : 2200 V, 220 W : Rf = 22 000 Ohm.",
     3, v_rfer, s_rfer, 0, 0, 0, st_rfer},
    {"Réactance magnétisante", "Xm = U1² / Q10",
     "Réactance en parallèle représentant la magnétisation du circuit.\n"
     "Q10 = rac(S10² - P10²) à vide (triangle des puissances).\n"
     "Ex : 2200 V, Q10 = 1078 var : Xm = 4490 Ohm.",
     3, v_xm, s_xm, 0, 0, 0, st_xm},
    {"Essai en court-circuit : Rs", "Rs = P1cc / I2cc²",
     "En court-circuit sous tension réduite, la puissance absorbée représente les pertes Joule : elle donne la résistance Rs ramenée au secondaire.\n"
     "Ex : 1500 W, 200 A : Rs = 0,0375 Ohm.",
     3, v_rscc, s_rscc, 0, 0, 0, st_rscc},
    {"Essai en court-circuit : Zs", "Zs = m x U1cc / I2cc",
     "Impédance ramenée au secondaire, à partir de la tension primaire réduite U1cc qui fait circuler le courant nominal I2cc.\n"
     "Ex : m = 0,1045, 130 V, 200 A : Zs = 0,0680 Ohm.",
     4, v_zscc, s_zscc, 0, 0, 0, st_zscc},
    {"Réactance de fuites Xs", "Xs = rac(Zs² - Rs²)",
     "Réactance de fuites ramenée au secondaire.\n"
     "Avec Rs, elle complète le schéma équivalent de Kapp.\n"
     "Ex : Zs = 0,068 Ohm, Rs = 0,0375 Ohm : Xs = 0,0567 Ohm.",
     3, v_xs, s_xs, 0, 0, 0, st_xs},
    {"Chute de tension : dU2", "dU2 = I2 (Rs cos + Xs sin)",
     "Baisse de la tension secondaire entre le fonctionnement à vide et en charge (charge inductive).\n"
     "Elle dépend du cos phi de la charge.\n"
     "Laisse dU2, I2, Rs ou Xs vide.\n"
     "Ex : 200 A, Rs 0,0375, Xs 0,0567, cos phi 0,8 : dU2 = 12,8 V.",
     5, v_du2, s_du2, 0, 0, 0, st_du2},
    {"Rendement du transfo", "eta = P2 / (P2 + Pfer + Pj)",
     "Rendement à une charge donnée : P2 = U2 I2 cos phi2 est la puissance fournie, Pfer les pertes fer (essai à vide) et Pj les pertes Joule (Rs x I2²).\n"
     "Ex : P2 = 36,8 kW, Pfer 220 W, Pj 1500 W : eta = 0,955.",
     4, v_etatr, s_etatr, 0, 0, 0, st_etatr},
    {"Tri : courant nominal", "In = Sn / (rac(3) x U20)",
     "Courant nominal secondaire d'un transformateur triphasé de puissance apparente Sn, U20 étant la tension entre phases à vide du secondaire.\n"
     "Ex : 1000 kVA, 410 V : In = 1408 A.",
     3, v_intr, s_intr, 0, 0, 0, st_intr},
    {"Tri : impédance Zt", "Zt = ucc x U20² / Sn",
     "Impédance d'un transformateur triphasé ramenée au secondaire, à partir de sa tension de court-circuit ucc (en fraction : 5 % = 0,05).\n"
     "Sert au calcul des courants de court-circuit.\n"
     "Ex : ucc 0,05, 410 V, 1000 kVA : Zt = 8,4 mOhm.",
     4, v_ztr, s_ztr, 0, 0, 0, st_ztr},
    {"Tri : résistance Rt", "Rt = Pcu x U20² / Sn²",
     "Résistance d'un transformateur triphasé ramenée au secondaire, à partir de ses pertes cuivre (ou Joule) nominales Pcu.\n"
     "Ensuite Xt = rac(Zt² - Rt²).\n"
     "Ex : Pcu 10 kW, 410 V, 1000 kVA : Rt = 1,68 mOhm.",
     4, v_rtr, s_rtr, 0, 0, 0, st_rtr},
    {"Icc aux bornes du transfo", "Icc = In / ucc",
     "Courant de court-circuit triphasé juste en aval d'un transformateur (réseau amont supposé infiniment puissant). ucc en fraction.\n"
     "Ex : In 1408 A, ucc 0,05 : 28,2 kA.",
     3, v_icctr, s_icctr, 0, 0, 0, st_icctr},
    {"Mono : puissance apparente", "Sn = U20 x I2n",
     "Puissance apparente nominale d'un transformateur monophasé (plaque signalétique), en VA.\n"
     "Elle fixe le courant nominal au secondaire.\n"
     "Ex : 230 V et 21,7 A : Sn = 4991 VA (environ 5 kVA).",
     3, v_snmono, s_snmono, 0, 0, 0, st_snmono},
    {"Tri Dy : rapport", "m = rac(3) x N2 / N1",
     "Transformateur triphasé couplé triangle au primaire, étoile au secondaire (Dyn11, le plus courant en distribution).\n"
     "Le rapport des tensions entre phases n'est pas N2/N1.\n"
     "Yd : m = N2 / (rac(3) N1) ; Yy et Dd : m = N2 / N1.\n"
     "Ex : N1 = 1690, N2 = 20 : m = 0,0205 (20 kV donnent 410 V).",
     3, v_mdy, s_mdy, 0, 0, 0, st_mdy},
};
static const formula_t ch_15[] = {
    {"F.é.m. de la machine", "E = kPhi x w",
     "Force électromotrice induite : proportionnelle à la vitesse et au flux. kPhi (en V.s/rad) est constant pour un moteur à aimants ou à excitation constante.\n"
     "Ex : kPhi 1,4, 157 rad/s (1500 tr/min) : E = 220 V.",
     3, v_mcce, s_mcce, 0, 0, 0, st_mcce},
    {"Couple électromagnétique", "Tem = kPhi x I",
     "Couple développé : proportionnel au courant d'induit.\n"
     "Avec la même constante kPhi que pour la f.é.m. (en N.m/A).\n"
     "Ex : kPhi 1,4, I = 20 A : Tem = 28 N.m.",
     3, v_mcct, s_mcct, 0, 0, 0, st_mcct},
    {"Puiss. électromagnétique", "Pem = E x I",
     "Puissance convertie de l'électrique au mécanique dans l'induit : Pem = E x I = Tem x w.\n"
     "Ex : E 230 V, I 20 A : 4600 W.",
     3, v_mccp, s_mccp, 0, 0, 0, st_mccp},
    {"Induit : U = E + R I", "U = E + R x I",
     "Équation de l'induit d'un moteur : la tension appliquée compense la f.é.m. et la chute dans la résistance d'induit.\n"
     "Au démarrage E = 0 donc I = U / R : très élevé.\n"
     "Ex : E 230 V, R 0,5 Ohm, I 20 A : U = 240 V.",
     4, v_mccu, s_mccu, 0, 0, 0, st_mccu},
    {"Vitesse à vide", "w0 = U / kPhi",
     "Vitesse maximale du moteur à vide (I = 0, donc E = U).\n"
     "Elle se règle avec la tension d'induit.\n"
     "Ex : 240 V, kPhi 1,4 : 171,4 rad/s.",
     3, v_mccw0, s_mccw0, 0, 0, 0, st_mccw0},
    {"Couple utile", "Tu = Tem - Tp",
     "Le couple sur l'arbre est le couple électromagnétique diminué du couple de pertes (frottements, pertes fer, appelé pertes collectives).\n"
     "Ex : Tem 29,3 N.m, Tp 2 N.m : Tu = 27,3 N.m.",
     3, v_mccpt, s_mccpt, 0, 0, 0, st_mccpt},
    {"Rendement du moteur", "eta = Pu / (U x I)",
     "Rapport de la puissance utile à la puissance électrique absorbée par l'induit (ajoute l'excitation si elle est séparée : Pa = U I + ue ie).\n"
     "Ex : Pu 4200 W, 240 V, 20 A : eta = 0,875.",
     4, v_mccet, s_mccet, 0, 0, 0, st_mccet},
    {"Courant de démarrage", "Id = U / R",
     "Au démarrage, la vitesse est nulle et E = 0 : le courant n'est limité que par R.\n"
     "On démarre donc sous tension réduite (hacheur, redresseur commandé) pour garder Id inférieur à 1,5 In environ.\n"
     "Ex : 240 V, R 0,5 Ohm : 480 A.",
     3, v_mccid, s_mccid, 0, 0, 0, st_mccid},
    {"Génératrice : U = E - R I", "U = E - R x I",
     "En génératrice, la tension aux bornes de l'induit est plus petite que la f.é.m.\n"
     "E à cause de la chute de tension dans la résistance d'induit R (en moteur : U = E + R I).\n"
     "Ex : E = 230 V, R = 0,5 Ohm, I = 20 A : U = 220 V.",
     4, v_mccgen, s_mccgen, 0, 0, 0, st_mccgen},
    {"Moteur série : couple", "Tem = k x I²",
     "Dans un moteur à excitation série, le flux est créé par le courant d'induit : le couple varie comme le carré du courant.\n"
     "Très fort couple au démarrage (traction), mais il s'emballe à vide.\n"
     "Ex : k = 0,05 et I = 40 A : Tem = 80 N.m.",
     3, v_mccser, s_mccser, 0, 0, 0, st_mccser},
};
static const formula_t ch_16[] = {
    {"Vitesse de synchronisme", "ns = 60 x f / p",
     "Vitesse du champ tournant du stator, en tr/min : p est le nombre de paires de pôles.\n"
     "À 50 Hz : p = 1 donne 3000, p = 2 donne 1500, p = 3 donne 1000 tr/min.\n"
     "Laisse p vide pour le trouver.\n"
     "Ex : rotor à 965 tr/min : ns = 1000 donc p = 3.",
     3, v_mas_ns, s_mas_ns, 0, 0, 0, st_mas_ns},
    {"Glissement", "g = (ns - n) / ns",
     "Écart relatif entre la vitesse du champ tournant ns et celle du rotor n (en tr/min).\n"
     "Quelques % à pleine charge. g = 1 au démarrage, g = 0 au synchronisme.\n"
     "Résultat en fraction (0,035 = 3,5 %).\n"
     "Ex : ns 1000, n 965 : g = 0,035.",
     3, v_mas_g, s_mas_g, 0, 0, 0, st_mas_g},
    {"Puissance absorbée", "Pa = rac(3) x U x I x cos phi",
     "Puissance électrique active que le moteur prélève au réseau : U tension entre phases, I courant de ligne.\n"
     "Ex : 400 V, 15 A, cos phi 0,8 : 8,31 kW.",
     4, v_mas_pa, s_ptri, 0, 0, 0, st_mas_pa},
    {"Puissance transmise", "Ptr = Pa - PJs - PFs",
     "Puissance qui traverse l'entrefer jusqu'au rotor : on retire de Pa les pertes Joule du stator PJs et les pertes fer du stator PFs (les pertes fer du rotor sont négligeables).\n"
     "Ex : Pa 8,31 kW, PJs 400 W, PFs 150 W : Ptr = 7,76 kW.",
     4, v_mas_ptr, s_mas_ptr, 0, 0, 0, st_mas_ptr},
    {"Pertes Joule du rotor", "PJr = g x Ptr",
     "Les pertes Joule du rotor sont la fraction g de la puissance transmise : plus le glissement est grand, plus le rendement chute.\n"
     "C'est pourquoi un moteur à gros glissement chauffe.\n"
     "Ex : g 0,035, Ptr 7760 W : PJr = 271,6 W.",
     3, v_mas_pjr, s_mas_pjr, 0, 0, 0, st_mas_pjr},
    {"Puissance mécanique", "Pm = (1 - g) x Ptr",
     "Puissance mécanique développée par le rotor : ce qui reste de la puissance transmise après les pertes Joule du rotor.\n"
     "Ex : g 0,035, Ptr 7760 W : Pm = 7488 W.",
     3, v_mas_pm, s_mas_pm, 0, 0, 0, st_mas_pm},
    {"Couple électromagnétique", "Tem = Ptr / ws",
     "Couple développé : puissance transmise divisée par la vitesse de synchronisme ws en rad/s (ws = 2 pi ns / 60).\n"
     "Ex : Ptr 7760 W, ws 104,72 rad/s : 74,1 N.m.",
     3, v_mas_tem, s_mas_tem, 0, 0, 0, st_mas_tem},
    {"Puissance utile", "Pu = Pm - Pp",
     "Puissance disponible sur l'arbre : puissance mécanique moins les pertes mécaniques Pp (frottements, ventilation).\n"
     "Ex : Pm 7488 W, Pp 200 W : Pu = 7288 W.",
     3, v_mas_pu, s_mas_pu, 0, 0, 0, st_mas_pu},
    {"Couple utile", "Tu = Pu / w",
     "Couple sur l'arbre : puissance utile divisée par la vitesse du rotor en rad/s (w = 2 pi n / 60).\n"
     "Ex : Pu 7288 W, 965 tr/min (101,05 rad/s) : 72,1 N.m.",
     3, v_mas_tu, s_mas_tu, 0, 0, 0, st_mas_tu},
    {"Rendement", "eta = Pu / Pa",
     "Rapport de la puissance utile à la puissance absorbée.\n"
     "Ex : 7288 W utiles pour 8310 W absorbés : 0,877.",
     3, v_mas_eta, s_eta, 0, 0, 0, st_mas_eta},
    {"Démarrage étoile-triangle", "Iy = Id / 3",
     "Au démarrage en étoile, la tension sur chaque enroulement est divisée par rac(3) : le courant de ligne et le couple sont divisés par 3.\n"
     "Même formule pour le courant et pour le couple.\n"
     "Réservé aux moteurs 230/400 V sur réseau 400 V.\n"
     "Ex : appel direct de 120 A : 40 A en étoile.",
     2, v_mas_yd, s_mas_yd, 0, 0, 0, st_mas_yd},
    {"Pertes Joule au stator", "PJs = 3/2 x R x I²",
     "R est la résistance mesurée entre deux bornes du stator couplé (étoile ou triangle), I le courant en ligne.\n"
     "Formule valable pour les deux couplages.\n"
     "Ex : R = 0,8 Ohm entre bornes, I = 10 A : PJs = 120 W.",
     3, v_pjs32, s_pjs32, 0, 0, 0, st_pjs32},
    {"Commande U/f constant", "U2 = U1 x f2 / f1",
     "Un variateur garde U/f constant pour garder le même flux, donc le même couple maximal : il baisse la tension en même temps que la fréquence.\n"
     "La courbe de couple se décale (même forme) vers la nouvelle vitesse de synchronisme.\n"
     "Ex : 400 V à 50 Hz ; à 35 Hz : U2 = 280 V.",
     4, v_uf, s_uf, 0, 0, 0, st_uf},
};
static const formula_t ch_17[] = {
    {"Fréquence : f = p x n", "f = p x n / 60",
     "Fréquence des tensions produites par un alternateur à p paires de pôles tournant à n tr/min.\n"
     "Le rotor tourne toujours à la vitesse du champ (synchronisme).\n"
     "Ex : 2 paires, 1500 tr/min : 50 Hz.",
     3, v_ms_f, s_ms_f, 0, 0, 0, st_ms_f},
    {"F.é.m. à vide", "E = K x N x f x Phi",
     "F.é.m. efficace d'un enroulement : K coefficient de Kapp (environ 2,22), N nombre de conducteurs d'un enroulement, f fréquence, Phi flux sous un pôle.\n"
     "Ex : K 2,22, N 200, f 50 Hz, Phi 20 mWb : E = 444 V.",
     5, v_ms_e, s_ms_e, 0, 0, 0, st_ms_e},
    {"Alternateur : P", "P = 3 x V x I x cos phi",
     "Puissance active débitée par un alternateur triphasé : V tension simple, I courant de ligne.\n"
     "Ex : V 230 V, I 100 A, cos phi 0,8 : 55,2 kW.",
     4, v_ms_p, s_ms_p, 0, 0, 0, st_ms_p},
    {"Behn-Eschenburg", "E² = (V cos + R I)² + (V sin + X I)²",
     "Modèle d'une phase d'alternateur : E est la f.é.m. à vide, V la tension en charge (par phase), R et X la résistance et la réactance synchrone.\n"
     "Charge inductive.\n"
     "Laisse E, V ou I vide.\n"
     "Ex : V 230 V, I 20 A, R 0,5, X 3, cos phi 0,8 : E = 277,2 V.",
     6, v_ms_be, s_ms_be, 0, 0, 0, st_ms_be},
    {"Puissance et angle interne", "P = 3 x E x V x sin(delta) / X",
     "Puissance active échangée par une machine synchrone triphasée avec le réseau (modèle de Behn-Eschenburg, R négligée) : E f.é.m. à vide par phase, V tension simple, X réactance synchrone, delta angle interne (en degrés) entre E et V.\n"
     "P est maximale pour delta = 90 degrés (décrochage).\n"
     "Si tu cherches delta, tu obtiens la valeur inférieure à 90 (fonctionnement stable).\n"
     "Ex : E 250 V, V 230 V, X 2 Ohm, delta 20 degrés : P = 29,5 kW.",
     5, v_ms_d, s_ms_d, 0, 0, 0, st_ms_d},
    {"Puissance maximale", "Pmax = 3 x E x V / X",
     "Limite de stabilité d'une machine synchrone : au-delà de cette puissance (delta = 90 degrés) elle décroche.\n"
     "On garde une marge, delta reste inférieur à 30 à 40 degrés en service.\n"
     "Ex : E 250 V, V 230 V, X 2 Ohm : Pmax = 86,25 kW.",
     4, v_ms_pm, s_ms_pm, 0, 0, 0, st_ms_pm},
    {"Alternateur : Zs en c.-c.", "Zs = E / Icc",
     "Impédance synchrone : on prend la f.é.m. à vide E et le courant de court-circuit Icc pour le même courant d'excitation (mesures par phase).\n"
     "Ex : E = 230 V et Icc = 46 A : Zs = 5 Ohm.",
     3, v_mszs, s_mszs, 0, 0, 0, st_mszs},
    {"Réactance synchrone Xs", "Zs = rac(Xs² + r²)",
     "Une fois Zs connue (essai en court-circuit) et r mesurée en continu, on en tire la réactance synchrone Xs, souvent très proche de Zs car r est petite.\n"
     "Ex : Zs = 5 Ohm et r = 0,3 Ohm : Xs = 4,991 Ohm.",
     3, v_xsms, s_xsms, 0, 0, 0, st_xsms},
    {"Alternateur : réactif Q", "Q = 3 V (E cos d - V) / X",
     "Alternateur couplé au réseau : sur-excité (E cos d > V) il fournit du réactif (Q > 0), sous-excité il en absorbe. d : angle interne en degrés.\n"
     "Si tu cherches V, il y a deux solutions : la calculatrice ne la calcule pas.\n"
     "Ex : V = 230 V, E = 300 V, d = 20 degrés, X = 5 Ohm : Q = 7163 var.",
     5, v_qms, s_qms, 0, 0, 0, st_qms},
};
static const formula_t ch_18[] = {
    {"Rapport cyclique", "alpha = Ton / T",
     "Fraction de la période T pendant laquelle l'interrupteur est fermé.\n"
     "Entre 0 et 1.\n"
     "Ex : Ton = 30 us, T = 100 us (10 kHz) : 0,3.",
     3, v_alpha, s_alpha, 0, 0, 0, st_alpha},
    {"Hacheur série", "<u> = alpha x E",
     "Hacheur abaisseur : la tension moyenne aux bornes de la charge est le rapport cyclique fois la tension d'entrée.\n"
     "Sert à régler la vitesse d'un moteur à courant continu.\n"
     "Ex : alpha 0,5 et E 48 V : 24 V.",
     3, v_hser, s_hser, 0, 0, 0, st_hser},
    {"Ondulation du courant", "dI = alpha (1 - alpha) E / (L f)",
     "Ondulation crête à crête du courant dans la charge d'un hacheur série, pour une inductance L (H) et une fréquence de hachage f.\n"
     "Sert à choisir L pour limiter dI.\n"
     "Si alpha est inconnu, la calculatrice donne la valeur inférieure à 0,5 (il y en a deux).\n"
     "Ex : alpha 0,3, E 48 V, L 1 mH, 10 kHz : dI = 1,008 A.",
     5, v_hond, s_hond, 0, 0, 0, st_hond},
    {"Ondulation maximale", "dImax = E / (4 L f)",
     "L'ondulation est maximale pour alpha = 0,5.\n"
     "On dimensionne l'inductance de lissage pour ce cas le plus défavorable.\n"
     "Ex : E 48 V, L 1 mH, 10 kHz : dImax = 1,2 A.",
     4, v_hondmax, s_hondmax, 0, 0, 0, st_hondmax},
    {"Hacheur 4 quadrants", "<u> = (2 alpha - 1) x E",
     "Hacheur en pont : la tension moyenne change de signe avec alpha.\n"
     "Pour alpha > 0,5 elle est positive, en dessous elle est négative : le moteur tourne dans les deux sens et peut freiner en renvoyant de l'énergie.\n"
     "Ex : alpha 0,75, E 48 V : 24 V ; alpha 0,25 : -24 V.",
     3, v_h4q, s_h4q, 0, 0, 0, st_h4q},
    {"Hacheur élévateur", "Vs = E / (1 - alpha)",
     "Hacheur parallèle (boost) : la tension de sortie est supérieure à l'entrée.\n"
     "Plus alpha est proche de 1, plus la tension monte, mais le rendement chute.\n"
     "Ex : E 24 V, alpha 0,5 : Vs = 48 V.",
     3, v_hboost, s_hboost, 0, 0, 0, st_hboost},
    {"Élévateur : ondulation", "dI = alpha x E / (L x f)",
     "Ondulation du courant dans l'inductance d'un hacheur élévateur.\n"
     "Pendant la conduction (alpha x T) la tension E est appliquée à L.\n"
     "Ex : alpha 0,5, E 24 V, L 1 mH, 20 kHz : dI = 0,6 A.",
     5, v_hbooi, s_hbooi, 0, 0, 0, st_hbooi},
    {"Hacheur : tension efficace", "U = rac(alpha) x E",
     "Valeur efficace de la tension de sortie d'un hacheur série (créneaux entre 0 et E).\n"
     "À comparer à la valeur moyenne alpha x E.\n"
     "Ex : E = 48 V, alpha = 0,25 : U = 24 V (et <u> = 12 V).",
     3, v_hueff, s_hueff, 0, 0, 0, st_hueff},
    {"Hacheur : courant source", "<is> = alpha x I",
     "Courant moyen pris à la source par un hacheur série quand le courant de charge I est bien lissé.\n"
     "On retrouve la conservation de la puissance : E x <is> = <u> x I.\n"
     "Ex : alpha = 0,6 et I = 10 A : <is> = 6 A.",
     3, v_his, s_his, 0, 0, 0, st_his},
    {"Résistance de freinage", "R = U² / P",
     "Quand un moteur freine, il renvoie de l'énergie sur le bus continu du variateur ; une résistance de freinage la dissipe.\n"
     "U : tension de bus à laquelle elle s'enclenche ; P : puissance de freinage à dissiper.\n"
     "Ex : bus à 650 V et 5 kW de freinage : R = 84,5 Ohm.",
     3, v_rfrein, s_rfrein, 0, 0, 0, st_rfrein},
};
static const formula_t ch_19[] = {
    {"Une diode : P1", "<u> = V x rac(2) / pi",
     "Redressement simple alternance : seule l'alternance positive passe.\n"
     "V est la tension efficace de la source.\n"
     "Ex : 230 V : 103,5 V.",
     2, v_rp1, s_rp1, 0, 0, 0, st_rp1},
    {"Pont PD2 (Graetz)", "<u> = 2 x V x rac(2) / pi",
     "Redressement double alternance à 4 diodes : la tension moyenne est 0,9 fois la tension efficace de la source.\n"
     "La tension redressée a une fréquence double (100 Hz).\n"
     "Ex : 24 V : 21,6 V ; 230 V : 207 V.",
     2, v_rpd2, s_rpd2, 0, 0, 0, st_rpd2},
    {"Pont PD3 (6 diodes)", "<u> = 3 x U x rac(2) / pi",
     "Pont triphasé à 6 diodes : U est la tension entre phases.\n"
     "La tension moyenne vaut 1,35 U, avec une ondulation faible (fréquence 300 Hz).\n"
     "Ex : 400 V : 540 V.",
     2, v_rpd3, s_rpd3, 0, 0, 0, st_rpd3},
    {"Montage P3 (3 diodes)", "<u> = 3 x V x rac(6) / (2 pi)",
     "Redressement triphasé simple alternance : V est la tension simple efficace.\n"
     "La tension moyenne vaut 1,17 V.\n"
     "Ex : 230 V : 269 V.",
     2, v_rp3, s_rp3, 0, 0, 0, st_rp3},
    {"Charge R + E", "<u> = E + R x <i>",
     "Avec une bobine de lissage, la tension moyenne aux bornes de la bobine est nulle : elle se partage entre la f.é.m.\n"
     "E du récepteur (moteur, batterie) et la résistance R.\n"
     "Ex : E 100 V, R 2 Ohm, courant 10 A : 120 V.",
     4, v_rcharge, s_mccu, 0, 0, 0, st_rcharge},
    {"Courant moyen (charge R)", "<i> = <u> / R",
     "Sur une charge résistive, le courant moyen est la tension moyenne divisée par R.\n"
     "Ex : 21,6 V et 10 Ohm : 2,16 A.",
     3, v_ri, s_ri, 0, 0, 0, st_ri},
    {"Fréquence redressée", "fu = p x f",
     "La tension redressée se répète p fois par période du réseau : p = 1 (une diode), 2 (PD2), 3 (P3), 6 (PD3).\n"
     "Plus p est grand, plus l'ondulation est faible.\n"
     "Ex : PD3 sur 50 Hz : 300 Hz.",
     3, v_rpuls, s_rpuls, 0, 0, 0, st_rpuls},
    {"Pont PD2 commandé", "<u> = 0,9 x V x cos(alpha)",
     "Pont à 4 thyristors : la tension moyenne se règle avec l'angle de retard à l'amorçage alpha (en degrés). alpha = 0 : même tension qu'avec des diodes ; alpha = 90 : tension moyenne nulle ; alpha > 90 : tension négative, le pont fonctionne en onduleur assisté (la machine freine et renvoie de l'énergie au réseau).\n"
     "Ex : V = 230 V, alpha = 60 degrés : <u> = 103,5 V.",
     3, v_rpd2c, s_rpd2c, 0, 0, 0, st_rpd2c},
    {"Pont PD3 commandé", "<u> = 1,35 x U x cos(alpha)",
     "Pont triphasé à 6 thyristors : U est la tension entre phases.\n"
     "Même principe que le PD2 : alpha = 90 donne 0 V, alpha > 90 donne une tension négative (onduleur assisté).\n"
     "Ex : U = 400 V, alpha = 30 degrés : <u> = 467,8 V.",
     3, v_rpd3c, s_rpd3c, 0, 0, 0, st_rpd3c},
    {"Montage P3 commandé", "<u> = 1,17 x V x cos(alpha)",
     "Redressement triphasé simple alternance à 3 thyristors : V est la tension simple.\n"
     "Ex : V = 230 V, alpha = 60 degrés : <u> = 134,5 V.",
     3, v_rp3c, s_rp3c, 0, 0, 0, st_rp3c},
    {"Pont mixte PD2", "<u> = 0,45 x V x (1 + cos(alpha))",
     "Pont à 2 thyristors et 2 diodes : la tension moyenne ne peut pas devenir négative (pas de fonctionnement en onduleur). alpha varie de 0 à 180 degrés : 0,9 V (alpha = 0) jusqu'à 0 (alpha = 180).\n"
     "Ex : V = 230 V, alpha = 60 degrés : <u> = 155,3 V.",
     3, v_rmixte, s_rmixte, 0, 0, 0, st_rmixte},
    {"1 thyristor (charge R)", "<u> = 0,225 x V x (1 + cos(alpha))",
     "Redressement commandé simple alternance sur charge résistive : seule l'alternance positive passe, et seulement après l'amorçage à l'angle alpha.\n"
     "Ex : V = 230 V, alpha = 90 degrés : <u> = 51,8 V.",
     3, v_rth1, s_rth1, 0, 0, 0, st_rth1},
    {"Gradateur monophasé (R)", "Ueff = V rac(1 - a/pi + sin2a/2pi)",
     "Un gradateur règle la tension efficace d'une charge résistive (lampe, chauffage) en retardant l'amorçage de l'angle alpha (en degrés, de 0 à 180). alpha = 0 : tension complète ; alpha = 90 : 71 % de V ; alpha = 180 : tension nulle.\n"
     "Si tu cherches alpha, la calculatrice cherche par dichotomie.\n"
     "Ex : V = 230 V, alpha = 90 degrés : Ueff = 162,6 V.",
     3, v_grad, s_grad, 0, 0, 0, st_grad},
    {"PD3 : courant en ligne", "I = rac(2/3) x Ic",
     "Pont PD3 avec un courant de charge Ic bien lissé : chaque fil de ligne conduit 2/3 du temps, son courant efficace vaut 0,816 x Ic.\n"
     "Sert à choisir les câbles et le transformateur en amont.\n"
     "Ex : Ic = 100 A : I = 81,65 A.",
     2, v_pd3iline, s_pd3iline, 0, 0, 0, st_pd3iline},
    {"PD3 : facteur de puissance", "fp = 0,955 x cos(alpha)",
     "Facteur de puissance vu du réseau pour un pont PD3 (courant de charge lissé), avec alpha l'angle de retard (0 pour des diodes). 0,955 = 3/pi : même avec des diodes, le courant n'est pas sinusoïdal.\n"
     "Pour un PD2 : fp = 0,9 cos(alpha).\n"
     "Ex : alpha = 30 degrés : fp = 0,827.",
     2, v_pd3fp, s_pd3fp, 0, 0, 0, st_pd3fp},
    {"Taux d'ondulation", "t = (Umax - Umin) / <u>",
     "Mesure la qualité d'une tension redressée et filtrée : écart crête à crête divisé par la valeur moyenne.\n"
     "Plus le condensateur de filtrage est gros, plus il est faible.\n"
     "Ex : Umax = 14 V, Umin = 10 V, <u> = 12 V : t = 0,333 (33 %).",
     4, v_ondul, s_ondul, 0, 0, 0, st_ondul},
    {"Gradateur à train d'ondes", "P = Pmax x n / N",
     "Le gradateur laisse passer n périodes entières du réseau sur un cycle de N périodes : la puissance moyenne d'un chauffage résistif est réglée sans couper les sinusoïdes (peu de parasites).\n"
     "Ex : 3000 W, 3 périodes sur 10 : P = 900 W.",
     4, v_trainond, s_trainond, 0, 0, 0, st_trainond},
};
static const formula_t ch_20[] = {
    {"Onduleur pleine onde", "V1 = 0,9 x E",
     "Pont complet commandé en pleine onde : la sortie est un créneau +E / -E.\n"
     "Sa valeur efficace vaut E, mais celle du fondamental (la sinusoïde utile) vaut 2 rac(2) E / pi = 0,9 E.\n"
     "Le reste, ce sont des harmoniques (3, 5, 7...).\n"
     "Ex : E = 48 V : V1 = 43,2 V.",
     2, v_ondpo, s_ondpo, 0, 0, 0, st_ondpo},
    {"MLI, pont monophasé", "V1 = r x E / rac(2)",
     "Onduleur en pont complet à modulation de largeur d'impulsions (MLI sinus-triangle) : r est le taux (ou indice) de modulation, entre 0 et 1.\n"
     "On règle ainsi l'amplitude du fondamental, et les harmoniques sont rejetés vers la fréquence de découpage, faciles à filtrer.\n"
     "Ex : E = 400 V, r = 0,8 : V1 = 226,3 V.",
     3, v_ondmli1, s_ondmli1, 0, 0, 0, st_ondmli1},
    {"MLI, onduleur triphasé", "V1 = r x E / (2 rac(2))",
     "Onduleur triphasé (3 bras) en MLI sinus-triangle : V1 est la tension simple efficace du fondamental ; entre phases, U1 = rac(3) x V1 = 0,612 x r x E.\n"
     "C'est la structure des variateurs de vitesse.\n"
     "Ex : bus de 540 V, r = 0,9 : V1 = 171,8 V (U1 = 297,6 V).",
     3, v_ondmli3, s_ondmli3, 0, 0, 0, st_ondmli3},
};
static const formula_t ch_21[] = {
    {"CAN : quantum", "q = PE / (2 puissance n)",
     "Plus petite variation de tension que distingue un convertisseur analogique-numérique de n bits sur une pleine échelle PE.\n"
     "Plus il y a de bits, plus la mesure est fine.\n"
     "Ex : 10 V sur 12 bits : q = 2,441 mV.",
     3, v_quantum, s_quantum, 0, 0, 0, st_quantum},
    {"Échantillonnage (Shannon)", "fe = 2 x fmax",
     "Fréquence d'échantillonnage minimale pour numériser sans perte un signal dont la plus haute fréquence est fmax.\n"
     "En pratique on prend fe bien plus grande (5 à 10 fois fmax).\n"
     "Ex : fmax = 1 kHz : fe minimale = 2 kHz.",
     2, v_shannon, s_shannon, 0, 0, 0, st_shannon},
    {"Transmetteur 4-20 mA", "I = 4 + 16 x (x - xmin) / (xmax - xmin)",
     "Signal normalisé de l'instrumentation : 4 mA au bas de l'échelle, 20 mA en haut.\n"
     "Le 4 mA permet de détecter un fil coupé (0 mA).\n"
     "Sert à convertir une mesure en courant, ou un courant lu en mesure.\n"
     "Ex : capteur 0 à 100 degrés qui mesure 60 degrés : I = 13,6 mA.",
     4, v_t420, s_t420, 0, 0, 0, st_t420},
    {"Sonde Pt100", "R = R0 x (1 + a x theta)",
     "Capteur de température industriel : une résistance en platine qui vaut R0 = 100 Ohm à 0 degrés et augmente de a = 3,85e-3 par degrés (modèle linéaire, bon entre 0 et 100 degrés).\n"
     "Pt1000 : R0 = 1000 Ohm.\n"
     "Ex : à 50 degrés : R = 119,25 Ohm.",
     4, v_pt100, s_pt100, 0, 0, 0, st_pt100},
    {"Codeur incrémental", "n = 60 x f / N",
     "Vitesse de rotation mesurée par un codeur de N points (impulsions par tour) qui donne des impulsions à la fréquence f.\n"
     "Ex : codeur 1024 points, f = 25,6 kHz : n = 1500 tr/min.",
     3, v_codeur, s_codeur, 0, 0, 0, st_codeur},
};
static const formula_t ch_22[] = {
    {"Temps de réponse à 5 %", "tr = 3 x tau",
     "Pour un système du premier ordre H = K / (1 + tau p), la sortie atteint 95 % de sa valeur finale au bout de 3 tau (63 % à tau).\n"
     "Mesure la rapidité.\n"
     "Ex : tau = 0,2 s : tr = 0,6 s.",
     2, v_tr5, s_tr5, 0, 0, 0, st_tr5},
    {"Fréquence de coupure", "fc = 1 / (2 x pi x tau)",
     "Fréquence de coupure à -3 dB d'un système du premier ordre : c'est sa bande passante.\n"
     "Au-delà, la sortie est atténuée de 20 dB par décade.\n"
     "Ex : tau = 10 ms : fc = 15,9 Hz.",
     2, v_fc, s_fc, 0, 0, 0, st_fc},
    {"Erreur statique", "eps = 1 / (1 + K)",
     "Erreur en régime permanent d'un système de classe 0 (sans intégrateur), bouclé à retour unitaire, à un échelon : K est le gain statique en boucle ouverte.\n"
     "Pour l'annuler, il faut un intégrateur (correcteur PI).\n"
     "Ex : K = 9 : eps = 0,1 (10 %).",
     2, v_eps, s_eps, 0, 0, 0, st_eps},
    {"Marge de phase", "Mphi = 180 + phi",
     "Lue sur le diagramme de Bode, à la pulsation où le gain vaut 0 dB : phi est la phase (négative) en degrés.\n"
     "Le système bouclé est stable si Mphi > 0 ; on vise 45 degrés ou plus.\n"
     "Ex : phi = -125 degrés : Mphi = 55 degrés.",
     2, v_mphi, s_mphi, 0, 0, 0, st_mphi},
    {"Gain statique", "K = dS / dE",
     "Gain statique d'un procédé stable : variation finale de la sortie divisée par la variation de l'entrée (l'échelon appliqué), une fois le régime permanent atteint.\n"
     "Ex : la température monte de 40 degrés pour un échelon de 20 % : K = 2 degrés/%.",
     3, v_kstat, s_kstat, 0, 0, 0, st_kstat},
    {"Broïda : constante de temps", "tau = 5,5 x (t2 - t1)",
     "Méthode de Broïda (procédé stable avec retard) : sur la réponse à un échelon, t1 est l'instant où la sortie a fait 28 % de sa variation, t2 celui où elle a fait 40 % (instants comptés depuis l'échelon).\n"
     "Le retard est sur la fiche suivante.\n"
     "Ex : t1 = 11,6 s et t2 = 15,2 s : tau = 19,8 s.",
     3, v_brtau, s_brtau, 0, 0, 0, st_brtau},
    {"Broïda : retard", "T = 2,8 x t1 - 1,8 x t2",
     "Retard pur du modèle de Broïda (même t1 à 28 % et t2 à 40 % que la fiche précédente).\n"
     "Le modèle obtenu : gain K, retard T, constante de temps tau.\n"
     "Ex : t1 = 11,6 s et t2 = 15,2 s : T = 5,12 s.",
     3, v_brret, s_brret, 0, 0, 0, st_brret},
    {"Premier dépassement", "D = 100 x (ymax - yf) / yf",
     "Critère d'amortissement d'une boucle : de combien la sortie dépasse sa valeur finale yf au premier pic ymax, en %.\n"
     "Un dépassement de 0 à 20 % est souvent visé.\n"
     "Ex : ymax = 1,2 et yf = 1 : D = 20 %.",
     3, v_depass, s_depass, 0, 0, 0, st_depass},
};

static const chapter_t chapters[] = {
    {"Lois de base", "Ohm, Joule, diviseur, condensateur, bobine", ch_0, (int)(sizeof ch_0 / sizeof ch_0[0])},
    {"Sinusoïdal", "Valeurs, impédances, RLC, résonance, facteur de forme", ch_1, (int)(sizeof ch_1 / sizeof ch_1[0])},
    {"Puissances", "Mono, tri, S P Q, relèvement du cos phi", ch_2, (int)(sizeof ch_2 / sizeof ch_2[0])},
    {"Harmoniques", "THD, facteur de puissance, déformante", ch_3, (int)(sizeof ch_3 / sizeof ch_3[0])},
    {"Magnétisme", "Hopkinson, Boucherot, Faraday, Laplace", ch_4, (int)(sizeof ch_4 / sizeof ch_4[0])},
    {"Transitoires et Bode", "RC, RL, 1er et 2e ordre, décibels, filtres", ch_5, (int)(sizeof ch_5 / sizeof ch_5[0])},
    {"Énergie et mécanique", "Travail, énergie, couple, PFD, rendement", ch_6, (int)(sizeof ch_6 / sizeof ch_6[0])},
    {"Thermique", "Chaleur, paroi, échauffement, rayonnement", ch_7, (int)(sizeof ch_7 / sizeof ch_7[0])},
    {"Fluides et éolien", "Débit, pression, turbine, éolienne", ch_8, (int)(sizeof ch_8 / sizeof ch_8[0])},
    {"Piles et accus", "Capacité, énergie, pack, recharge", ch_9, (int)(sizeof ch_9 / sizeof ch_9[0])},
    {"Combustion", "Chaleur, PCI, rendement thermique", ch_10, (int)(sizeof ch_10 / sizeof ch_10[0])},
    {"Photovoltaïque, lumière", "Photon, production, éclairement", ch_11, (int)(sizeof ch_11 / sizeof ch_11[0])},
    {"SLT", "Schémas des liaisons à la terre : TT, TN, IT", ch_12, (int)(sizeof ch_12 / sizeof ch_12[0])},
    {"Câbles et protections", "Ib, chute de tension, Icc, I²t", ch_13, (int)(sizeof ch_13 / sizeof ch_13[0])},
    {"Transformateurs", "Mono et triphasé, essais, rendement", ch_14, (int)(sizeof ch_14 / sizeof ch_14[0])},
    {"Machine à courant continu", "f.é.m., couple, induit, rendement", ch_15, (int)(sizeof ch_15 / sizeof ch_15[0])},
    {"Machine asynchrone", "Glissement, bilan, démarrage, U/f", ch_16, (int)(sizeof ch_16 / sizeof ch_16[0])},
    {"Machine synchrone", "Fréquence, f.é.m., Behn-Eschenburg", ch_17, (int)(sizeof ch_17 / sizeof ch_17[0])},
    {"Hacheurs", "Série, 4 quadrants, élévateur, freinage", ch_18, (int)(sizeof ch_18 / sizeof ch_18[0])},
    {"Redresseurs", "Diodes, thyristors, gradateur", ch_19, (int)(sizeof ch_19 / sizeof ch_19[0])},
    {"Onduleurs", "Pleine onde, MLI, variateur", ch_20, (int)(sizeof ch_20 / sizeof ch_20[0])},
    {"Mesure et capteurs", "CAN, échantillonnage, 4-20 mA, Pt100", ch_21, (int)(sizeof ch_21 / sizeof ch_21[0])},
    {"Asservissements", "Temps de réponse, précision, Broïda, marges", ch_22, (int)(sizeof ch_22 / sizeof ch_22[0])},
};
#define NCHAP ((int)(sizeof chapters / sizeof chapters[0]))

/* matieres : le premier menu ; chaque matiere regroupe les chapitres first .. first + n - 1 */
typedef struct {
  const char *title, *sub;
  int first, n;
} matiere_t;
static const matiere_t matieres[] = {
    {"Physique-chimie", "Électricité, énergie, mécanique, chimie, lumière", 0, 12},
    {"STI génie électrique", "Installations, machines, convertisseurs, commande", 12, 11},
};
#define NMAT ((int)(sizeof matieres / sizeof matieres[0]))

/* ---- le calcul a partir des cases ---- */
enum { R_OK, R_NEED, R_NONE, R_BAD, R_DIV, R_RANGE, R_NOINV };
typedef struct {
  int state;   /* R_* */
  int u;       /* case calculee (R_OK) ou mauvaise case (R_BAD) */
  int count;   /* R_NEED : cases vides en trop + 1 */
  float res;   /* resultat */
  float aux;   /* resultat annexe */
  float disp;  /* resultat dans l'unite choisie pour sa case */
} calc_t;

static void compute(const formula_t *f, char b[][TXT + 1], const float *k, calc_t *c) {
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
    } else if (k) {
      x[i] *= k[i];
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
  else if (r == E_NOINV) c->state = R_NOINV;
  else if (r) c->state = R_RANGE;
  else {
    c->state = R_OK;
    c->disp = k ? c->res / k[u] : c->res;
    x[u] = c->res;
    if (f->aux) c->aux = f->aux(x);
  }
}
/* ====================================================================== CORE END ===== */

/* ---------------------------------------------------------------- interface */
#define C_BG HEX(0x000000)
#define C_HEAD HEX(0x0E0E0E)
#define C_SEL HEX(0x3A3300)
#define C_BOX HEX(0x161616)
#define C_BOXRES HEX(0x4A4000)
#define C_FORM HEX(0x2A2600)
#define C_GOLD HEX(0xFFDE00)
#define C_TXT HEX(0xF2F2F2)
#define C_DIM HEX(0x9C9C9C)
#define C_WM HEX(0x1D1A00)
#define C_RED HEX(0xFF8A8A)
#define C_VOLT HEX(0x7CC4FF) /* fleches de tension (schemas) */
#define C_SCHW HEX(0xC8C8C8) /* fils (schemas) */
#define C_FAINT HEX(0x3C3C3C) /* traits pales (schemas) */
#define C_HL HEX(0x5C4A00)    /* fond des grandeurs de la fiche (schemas) */

static color_t strip[SCREEN_W * STRIP_H];

enum { S_MAT, S_CHAP, S_LIST, S_FICHE, S_SPLASH };
static int scr = S_SPLASH, mat_sel, chap_sel, chap_top, cur_ch, list_sel, list_top, tab, row, vtop, wscroll, wmax;
/* chap_sel : rang du chapitre dans sa matiere ; cur_ch : son indice dans chapters[] */
static const formula_t *cur;
static int cur_sch; /* SCH_... de la fiche ouverte, SCH_NONE sans onglet Schema */
static char buf[MAXV][TXT + 1];
static calc_t cs;
/* v1.8 : unite de chaque case (indices dans un_tab, -1 : pas d'autre unite que celle de la fiche) */
static short ubase[MAXV], usel[MAXV];
static float ukf[MAXV]; /* 1 (unite choisie) = ukf (unite de la fiche) */
static int col;         /* onglet Calcul : 0 = la valeur, 1 = l'unite de la case choisie */
static const char *unit_of(int i) { return usel[i] >= 0 ? un_tab[usel[i]].u : cur->v[i].unit; }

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
    if (cp == 0xB5) { /* µ (absent de la police) : un u avec une queue a gauche */
      const np_glyph_t *g = &f->glyphs['u' - f->first];
      if (draw) {
        gfx_text(f, x, base, "u", c, 256);
        gfx_fill(x + g->x, base - 2, 1, f == &np_font_small ? 4 : 5, c);
      }
      x += gfx_text_width(f, "u");
      continue;
    }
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

static uint32_t anim_ms; /* temps de l'animation du schema (ms depuis l'ouverture de l'onglet) */
static int clip_t = -10000, clip_b = 10000; /* lignes de base dessinees par para() */
#define PARA_GAP 6 /* espace entre deux paragraphes, en pixels */

/* Paragraphe aligne a gauche, a la ligne aux mots ; \n = retour a la ligne.
 * y = ligne de base de la premiere ligne ; renvoie celle de la ligne suivante. */
static int para(const np_font_t *f, int x, int y, int w, int lh, const char *s, color_t c, bool draw) {
  int cx = 0;
  color_t c0 = c;
  if (s[0] == 'E' && s[1] == 'x' && (s[2] == ' ' || s[2] == '(')) c = C_GOLD; /* l'exemple chiffre, en couleur */
  while (*s) {
    if (*s == '\n') { /* nouveau paragraphe : une ligne + un petit espace */
      y += lh + PARA_GAP, cx = 0, s++;
      c = s[0] == 'E' && s[1] == 'x' && (s[2] == ' ' || s[2] == '(') ? C_GOLD : c0;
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

/* ---- onglet Schema : quelles fiches ont un schema (par titre de fiche) */
static const struct {
  const char *title;
  uint8_t sch;
  const char *formula; /* (si deux fiches ont le meme titre : debut de la formule) */
} sch_table[] = {
    {"Constante de temps RC", SCH_RC_CHARGE, 0},   {"Charge d'un condensateur", SCH_RC_CHARGE, 0},
    {"Décharge d'un condensateur", SCH_RC_DECHARGE, 0}, {"Constante de temps RL", SCH_RL, 0},
    {"Courant dans une bobine", SCH_RL, 0},         {"TT : sensibilité du DDR", SCH_TT, 0},
    {"TT : courant et Uc", SCH_TT, 0},
    {"TN : courant de défaut", SCH_TN, 0},         {"TN : longueur maximale", SCH_TN, 0},
    {"IT : premier défaut", SCH_IT, 0},            {"Valeur max et efficace", SCH_SINE, 0},
    {"Pulsation et fréquence", SCH_SINE, 0},       {"Fréquence et période", SCH_SINE, 0},
    {"Valeur instantanée", SCH_SINE, 0},           {"RL série", SCH_FRESNEL_RL, 0},
    {"RL série : déphasage", SCH_FRESNEL_RL, 0},   {"Bobine réelle : Joubert", SCH_FRESNEL_RL, 0},
    {"RC série", SCH_FRESNEL_RC, 0},               {"RC série : déphasage", SCH_FRESNEL_RC, 0},
    {"Rapport cyclique", SCH_HACHEUR, 0},          {"Hacheur série", SCH_HACHEUR, 0},
    {"Ondulation du courant", SCH_HACHEUR, 0},     {"Ondulation maximale", SCH_HACHEUR, 0},
    {"Hacheur : tension efficace", SCH_HACHEUR, 0},
    /* serie 1 */
    {"Hacheur : courant source", SCH_HACHEUR, 0},
    {"Impédance Z = U / I", SCH_FRESNEL_RLC, 0},   {"Impédance Z, R et X", SCH_FRESNEL_RLC, 0},
    {"Réactance X d'un RLC série", SCH_FRESNEL_RLC, 0}, {"RLC série : déphasage", SCH_FRESNEL_RLC, 0},
    {"Réactance d'une bobine", SCH_FRESNEL_RL, 0}, {"Réactance d'un condensateur", SCH_FRESNEL_RC, 0},
    {"Déphasage et retard", SCH_DEPHASAGE, 0},     {"cos phi et angle phi", SCH_DEPHASAGE, 0},
    {"Résonance d'un RLC série", SCH_RESONANCE, 0}, {"Facteur de qualité Q0", SCH_RESONANCE, 0},
    {"Mono : P = U I cos phi", SCH_PUISSANCES, 0}, {"Mono : S = U I", SCH_PUISSANCES, 0},
    {"Mono : Q = U I sin phi", SCH_PUISSANCES, 0}, {"Tri : P = rac(3) U I cos phi", SCH_PUISSANCES, 0},
    {"Tri : S = rac(3) U I", SCH_PUISSANCES, 0},   {"Tri : Q = rac(3) U I sin phi", SCH_PUISSANCES, 0},
    {"Triangle des puissances", SCH_PUISSANCES, 0}, {"Relèvement du cos phi", SCH_PUISSANCES, 0},
    {"Condensateurs en triangle", SCH_PUISSANCES, 0}, {"Facteur de puissance", SCH_PUISSANCES, "fp"},
    {"Tensions : U = rac(3) V", SCH_TRI, 0},       {"Courant d'un moteur tri", SCH_TRI, 0},
    {"Courants : I = rac(3) J", SCH_COUPLAGE, 0},  {"Deux wattmètres", SCH_2W, 0},
    /* serie 2 */
    {"Loi d'Hopkinson", SCH_MAG, 0},
    {"Réluctance d'un tronçon", SCH_MAG, 0},
    {"Induction magnétique", SCH_MAG, 0},
    {"Champ d'excitation", SCH_MAG, 0},
    {"Formule de Boucherot", SCH_MAG, 0},
    {"Loi de Faraday", SCH_MAG, 0},
    {"Inductance d'une bobine", SCH_MAG, 0},
    {"Rapport de transformation", SCH_TR_PARFAIT, 0},
    {"Courants (transfo parfait)", SCH_TR_PARFAIT, 0},
    {"Mono : puissance apparente", SCH_TR_PARFAIT, 0},
    {"Tri : courant nominal", SCH_TR_PARFAIT, 0},
    {"Tri Dy : rapport", SCH_TR_PARFAIT, 0},
    {"Essai à vide : P10", SCH_TR_EQ, 0},
    {"Résistance des pertes fer", SCH_TR_EQ, 0},
    {"Réactance magnétisante", SCH_TR_EQ, 0},
    {"Essai en court-circuit : Rs", SCH_TR_EQ, 0},
    {"Essai en court-circuit : Zs", SCH_TR_EQ, 0},
    {"Réactance de fuites Xs", SCH_TR_EQ, 0},
    {"Rendement du transfo", SCH_TR_EQ, 0},
    {"Tri : impédance Zt", SCH_TR_EQ, 0},
    {"Tri : résistance Rt", SCH_TR_EQ, 0},
    {"Icc aux bornes du transfo", SCH_TR_EQ, 0},
    {"Chute de tension : dU2", SCH_KAPP, 0},
    {"F.é.m. de la machine", SCH_MCC, 0},
    {"Couple électromagnétique", SCH_MCC, "Tem = kPhi"},
    {"Puiss. électromagnétique", SCH_MCC, 0},
    {"Induit : U = E + R I", SCH_MCC, 0},
    {"Vitesse à vide", SCH_MCC, 0},
    {"Couple utile", SCH_MCC, "Tu = Tem"},
    {"Rendement du moteur", SCH_MCC, 0},
    {"Courant de démarrage", SCH_MCC, 0},
    {"Moteur série : couple", SCH_MCC, 0},
    {"Génératrice : U = E - R I", SCH_MCC_GEN, 0},
    /* serie 3 */
    {"Une diode : P1", SCH_P1, 0},
    {"Pont PD2 (Graetz)", SCH_PD2, 0},
    {"Charge R + E", SCH_PD2, 0},
    {"Courant moyen (charge R)", SCH_PD2, 0},
    {"Fréquence redressée", SCH_PD2, 0},
    {"Taux d'ondulation", SCH_PD2, 0},
    {"Facteur de forme", SCH_PD2, 0},
    {"Montage P3 (3 diodes)", SCH_P3, 0},
    {"Pont PD3 (6 diodes)", SCH_PD3, 0},
    {"PD3 : courant en ligne", SCH_PD3, 0},
    {"Pont PD2 commandé", SCH_PD2C, 0},
    {"Montage P3 commandé", SCH_P3C, 0},
    {"Pont PD3 commandé", SCH_PD3C, 0},
    {"PD3 : facteur de puissance", SCH_PD3C, 0},
    {"Pont mixte PD2", SCH_MIXTE, 0},
    {"1 thyristor (charge R)", SCH_THY, 0},
    {"Gradateur monophasé (R)", SCH_GRAD, 0},
    {"Gradateur à train d'ondes", SCH_TRAIN, 0},
    {"Onduleur pleine onde", SCH_OND, 0},
    {"MLI, pont monophasé", SCH_MLI, 0},
    {"MLI, onduleur triphasé", SCH_MLI, 0},
    /* serie 4 */
    {"Puissance absorbée", SCH_MAS_BILAN, 0},
    {"Puissance transmise", SCH_MAS_BILAN, 0},
    {"Pertes Joule du rotor", SCH_MAS_BILAN, 0},
    {"Puissance mécanique", SCH_MAS_BILAN, 0},
    {"Puissance utile", SCH_MAS_BILAN, 0},
    {"Pertes Joule au stator", SCH_MAS_BILAN, 0},
    {"Couple électromagnétique", SCH_MAS_BILAN, "Tem = Ptr"},
    {"Vitesse de synchronisme", SCH_MAS_TN, 0},
    {"Glissement", SCH_MAS_TN, 0},
    {"Couple utile", SCH_MAS_TN, "Tu = Pu"},
    {"Commande U/f constant", SCH_MAS_UF, 0},
    {"Démarrage étoile-triangle", SCH_COUPLAGE, 0},
    {"Fréquence : f = p x n", SCH_MS, 0},
    {"F.é.m. à vide", SCH_MS, 0},
    {"Alternateur : P", SCH_MS, 0},
    {"Behn-Eschenburg", SCH_MS, 0},
    {"Alternateur : Zs en c.-c.", SCH_MS, 0},
    {"Réactance synchrone Xs", SCH_MS, 0},
    {"Alternateur : réactif Q", SCH_MS, 0},
    {"Puissance et angle interne", SCH_PDELTA, 0},
    {"Puissance maximale", SCH_PDELTA, 0},
    {"Taux de distorsion THD", SCH_HARMO, 0},
    {"Courant efficace déformé", SCH_HARMO, 0},
    {"Facteur de puissance", SCH_HARMO, "lambda"},
    {"IT : Lmax 2e défaut (N)", SCH_IT2, 0},
    {"IT : Lmax 2e défaut (avec N)", SCH_IT2, 0},
    /* serie 5 */
    {"Erreur statique", SCH_BOUCLE, 0},
    {"Gain statique", SCH_BOUCLE, 0},
    {"Temps de réponse à 5 %", SCH_STEP1, 0},
    {"Échelon du 1er ordre", SCH_STEP1, 0},
    {"Broïda : constante de temps", SCH_BROIDA, 0},
    {"Broïda : retard", SCH_BROIDA, 0},
    {"Premier dépassement", SCH_ORDRE2, 0},
    {"2e ordre : amortissement RLC", SCH_ORDRE2, 0},
    {"2e ordre : dépassement", SCH_ORDRE2, 0},
    {"2e ordre : pseudo-période", SCH_ORDRE2, 0},
    {"Gain en dB (tensions)", SCH_BODE, 0},
    {"Gain en dB (puissances)", SCH_BODE, 0},
    {"Passe-bas : gain", SCH_BODE, 0},
    {"Passe-bas : phase", SCH_BODE, 0},
    {"Filtre RC : fc", SCH_BODE, 0},
    {"Filtre RL : fc", SCH_BODE, 0},
    {"Fréquence de coupure", SCH_BODE, 0},
    {"Marge de phase", SCH_BODE, 0},
    {"Diviseur de tension", SCH_DIVISEUR, 0},
    {"Résistances en parallèle", SCH_PARALLELE, 0},
    {"Générateur de Thévenin", SCH_THEVENIN, 0},
    {"Tension en charge", SCH_PILE, 0},
    {"Loi d'Ohm", SCH_OHM, 0},
    {"Puissance : P = U x I", SCH_OHM, 0},
    {"Effet Joule", SCH_OHM, 0},
    {"Hacheur élévateur", SCH_BOOST, 0},
    {"Élévateur : ondulation", SCH_BOOST, 0},
    {"Condensateur : charge", SCH_RC_CHARGE, 0},
    {"Condensateur : énergie", SCH_RC_CHARGE, 0},
    {"Bobine : énergie", SCH_RL, 0},
    {"Champ électrique", SCH_CHAMP, 0},
    /* serie 6 */
    {"Travail du poids", SCH_TREUIL, 0},
    {"Levage", SCH_TREUIL, 0},
    {"Réducteur : couple", SCH_TREUIL, 0},
    {"Inertie ramenée au moteur", SCH_TREUIL, 0},
    {"Vitesse d'une roue", SCH_TREUIL, 0},
    {"Moment d'une force", SCH_TREUIL, 0},
    {"Travail d'un couple", SCH_TREUIL, 0},
    {"Vitesse angulaire", SCH_TREUIL, 0},
    {"Inertie d'un cylindre plein", SCH_TREUIL, 0},
    {"PFD en translation", SCH_VITESSE, 0},
    {"Mouv. accéléré : vitesse", SCH_VITESSE, 0},
    {"Mouv. accéléré : distance", SCH_VITESSE, 0},
    {"Temps d'accélération", SCH_VITESSE, 0},
    {"Freinage : force", SCH_VITESSE, 0},
    {"Énergie cinétique", SCH_VITESSE, 0},
    {"Puissance : P = F x v", SCH_VITESSE, 0},
    {"Charge quadratique", SCH_TN_QUAD, 0},
    {"Puissance : P = T x w", SCH_TN_QUAD, 0},
    {"Résistance thermique paroi", SCH_PAROI, 0},
    {"Flux thermique", SCH_PAROI, 0},
    {"Échauffement d'un composant", SCH_ECHAUF, 0},
    {"Constante de temps thermique", SCH_ECHAUF, 0},
    {"Énergie pour chauffer", SCH_CHAUFFE, 0},
    {"Temps de chauffe", SCH_CHAUFFE, 0},
    {"Changement d'état", SCH_CHAUFFE, 0},
    {"Puissance d'une éolienne", SCH_EOLE, 0},
    {"Surface balayée (éolienne)", SCH_EOLE, 0},
    /* serie 7 */
    {"Débit volumique", SCH_CONDUITE, 0},
    {"Débit massique", SCH_CONDUITE, 0},
    {"Pression", SCH_CONDUITE, 0},
    {"Statique des fluides", SCH_CONDUITE, 0},
    {"Vitesse d'écoulement", SCH_CONDUITE, 0},
    {"Turbine hydraulique", SCH_CONDUITE, 0},
    {"Pompage", SCH_CONDUITE, 0},
    {"Puissance hydraulique", SCH_CONDUITE, 0},
    {"Force de Laplace", SCH_LAPLACE, 0},
    {"Conducteur en mouvement", SCH_LAPLACE, 0},
    {"Transmetteur 4-20 mA", SCH_C420, 0},
    {"Sonde Pt100", SCH_PT100, 0},
    {"CAN : quantum", SCH_CAN, 0},
    {"Échantillonnage (Shannon)", SCH_SHANNON, 0},
    {"Codeur incrémental", SCH_CODEUR, 0},
    {"Pack en série", SCH_PACK, 0},
    {"Pack en parallèle", SCH_PACK, 0},
    {"Loi en 1/d²", SCH_LUM_D, 0},
    {"Éclairement", SCH_LUM_D, 0},
    {"Efficacité lumineuse", SCH_LUM_D, 0},
    {"Éclairement sur un plan", SCH_LUM_PLAN, 0},
    {"Rendement d'un panneau", SCH_LUM_PLAN, 0},
    {"Production annuelle", SCH_LUM_PLAN, 0},
    {"3 voltmètres : Rs", SCH_3V, 0},
    {"3 voltmètres : Ls", SCH_3V, 0},
    {"Loi de Wien", SCH_WIEN, 0},
    {"Longueur d'onde", SCH_WIEN, 0},
    {"Photon : énergie et lambda", SCH_WIEN, 0},
    {"Rayonnement (Stefan)", SCH_WIEN, 0},
};
static int sch_of(const formula_t *f) {
  for (unsigned i = 0; i < sizeof sch_table / sizeof sch_table[0]; i++) {
    const char *a = sch_table[i].title, *b = f->title;
    while (*a && *a == *b) a++, b++;
    if (*a || *b) continue;
    const char *fa = sch_table[i].formula, *fb = f->formula;
    while (fa && *fa && *fa == *fb) fa++, fb++;
    if (!fa || !*fa) return sch_table[i].sch;
  }
  return SCH_NONE;
}
static void sch_fill(int x, int y, int w, int h, uint16_t c) { gfx_fill(x, y, w, h, c); }
/* les grandeurs de la fiche sont mises en evidence sur le schema : un fond or fonce derriere leur nom,
 * et un fond or plein pour la grandeur cherchee (celle que la page Calcul a calculee, sinon le membre de
 * gauche de la formule). */
static int sch_target = -1;
#ifdef HOST
static uint32_t sch_seen; /* (verification sur PC : les grandeurs trouvees sur le dessin) */
#endif
/* noms ecrits sur les dessins qui designent une grandeur de la fiche sous un autre symbole */
static const char *const sch_alias[][2] = {
    {"<u>", "Um"},     {"lambda", "lam"}, {"lambda", "lmax"}, {"theta", "th"}, {"theta_a", "tha"}, {"Ucell", "Ucel"},
    {"Qcell", "Qcel"}, {"<is>", "Is"},    {"<i>", "I"},       {"uC", "uc"},    {"Ueff", "Us"},     {"delta", "d"},
    {"Qv", "q"},       {"Xs", "X"},       {"R", "r"},         {"v", "V"},
    {"R", "Rm"},       {"Iy", "Xy"},      {"Id", "Xd"},       {"dImax", "dI"}, {"S1", "Sph"},
};
static int sym_index(const char *t, int n) { /* t[0..n[ : le symbole d'une grandeur de la fiche ? */
  for (int i = 0; i < cur->n; i++) {
    const char *a = cur->v[i].sym;
    int k = 0;
    while (k < n && a[k] == t[k]) k++;
    if (k == n && !a[k]) return i;
  }
  return -1;
}
static int sch_has(const char *sym) {
  if (*sym == '~') { /* "~texte" : la formule de la fiche contient ce texte */
    sym++;
    for (const char *f = cur->formula; *f; f++) {
      int k = 0;
      while (sym[k] && f[k] == sym[k]) k++;
      if (!sym[k]) return 1;
    }
    return 0;
  }
  int n = 0;
  while (sym[n]) n++;
  return sym_index(sym, n) >= 0;
}
/* les lignes du cadre des etapes (et du resultat annexe), coupees a la largeur du cadre */
#define ST_W 292 /* largeur utile du texte dans le cadre */
#define ST_LH 16
#define ST_MAX 14
static struct {
  int n;
  char s[ST_MAX][72];
  const np_font_t *f[ST_MAX];
  color_t c[ST_MAX];
  uint8_t ind[ST_MAX]; /* retrait des lignes coupees (suite de la ligne d'avant) */
} st;
static void st_add(const char *s, color_t c) {
  /* police normale si la ligne tient, sinon petite, sinon coupee sur une espace */
  const np_font_t *f = put(&np_font_body, 0, 0, s, 0, false) <= ST_W ? &np_font_body : &np_font_small;
  int ind = 0;
  while (*s && st.n < ST_MAX) {
    char *d = st.s[st.n];
    int n = 0, cut = -1;
    while (s[n] && n < 71) {
      d[n] = s[n], d[n + 1] = 0;
      if (put(f, 0, 0, d, 0, false) > ST_W - ind) break;
      if (s[n] == ' ') cut = n;
      n++;
    }
    if (s[n] && cut > 0) n = cut;
    d[n] = 0;
    st.f[st.n] = f, st.c[st.n] = c, st.ind[st.n] = (uint8_t)ind, st.n++;
    ind = 12;
    s += n;
    while (*s == ' ') s++;
    /* (la suite d'une ligne coupee garde sa couleur) */
  }
}
static void steps_build(void) {
  st.n = 0;
  if (cs.state != R_OK) return;
  char t[24], s[200];
  int n;
  const char *w = cur->steps ? cur->steps[cs.u] : 0;
  /* v1.8 : les cases tapees dans une autre unite que celle de la formule, converties (texte exact) */
  static char bb[MAXV][STXT];
  for (int i = 0; i < cur->n; i++) {
    un_text(buf[i], usel[i], ubase[i], bb[i]);
    if (i == cs.u || usel[i] == ubase[i] || !buf[i][0]) continue;
    const char *part[8] = {cur->v[i].sym, " = ", buf[i], " ", un_tab[usel[i]].u, " = ", bb[i], " "};
    n = 0;
    for (int k = 0; k < 9; k++) /* "R = 2.2 kOhm = 2200 Ohm" */
      for (const char *p = k < 8 ? part[k] : un_tab[ubase[i]].u; *p && n < 190;) s[n++] = *p++;
    s[n] = 0;
    st_add(s, C_DIM);
  }
  if (w) { /* la formule ecrite pour l'inconnue, puis la meme avec les valeurs des cases */
    st_add(w, C_TXT);
    n = 0;
    while (w[n] && !(w[n] == '=' && w[n + 1] == ' ')) n++;
    if (w[n]) {
      int m = 0;
      for (int i = 0; i < n + 2 && m < 60; i++) s[m++] = w[i];
      steps_line2(cur, cs.u, w + n + 2, (const char (*)[STXT])bb, s + m, (int)sizeof s - m);
      st_add(s, C_TXT);
    }
  } else {
    st_add(cur->formula, C_TXT); /* pas d'ecriture simple (equation resolue par le calcul) : la formule de la fiche */
  }
  /* le resultat avec son unite */
  fmt(cs.res, t);
  n = 0;
  const char *sym = cur->v[cs.u].sym;
  if (sym[0] == 'c' && sym[1] == 'o' && sym[2] == 's' && !sym[3]) sym = "cos phi";
  for (const char *p = sym; *p && n < 40;) s[n++] = *p++;
  s[n++] = ' ', s[n++] = '=', s[n++] = ' ';
  for (const char *p = t; *p;) s[n++] = *p++;
  if (cur->v[cs.u].unit[0]) {
    s[n++] = ' ';
    for (const char *p = ubase[cs.u] >= 0 ? un_tab[ubase[cs.u]].u : cur->v[cs.u].unit; *p && n < 94;) s[n++] = *p++;
  }
  if (usel[cs.u] != ubase[cs.u]) { /* v1.8 : puis dans l'unite choisie pour la case */
    fmt(cs.disp, t);
    s[n++] = ' ', s[n++] = '=', s[n++] = ' ';
    for (const char *p = t; *p;) s[n++] = *p++;
    s[n++] = ' ';
    for (const char *p = un_tab[usel[cs.u]].u; *p && n < 150;) s[n++] = *p++;
  }
  s[n] = 0;
  st_add(s, C_GOLD);
  if (cur->aux) {
    fmt(cs.aux, t);
    n = 0;
    for (const char *p = cur->aux_name; *p && n < 40;) s[n++] = *p++;
    s[n++] = ' ', s[n++] = '=', s[n++] = ' ';
    for (const char *p = t; *p;) s[n++] = *p++;
    s[n++] = ' ';
    for (const char *p = cur->aux_unit; *p && n < 94;) s[n++] = *p++;
    s[n] = 0;
    st_add(s, C_GOLD);
  }
}
static int steps_h(void) { return st.n ? ST_LH * st.n + 6 : 0; } /* hauteur du cadre */

static int sch_index(const char *t) { /* indice de la grandeur designee par le mot t (ou -1) */
  int n = 0;
  if (*t == '(') t++;
  while (t[n]) n++;
  for (;;) { /* ponctuation et exposant (U², v³) en fin de mot */
    if (n && (t[n - 1] == ')' || t[n - 1] == ',' || t[n - 1] == ':' || t[n - 1] == '.')) n--;
    else if (n > 2 && (uint8_t)t[n - 2] == 0xC2 && ((uint8_t)t[n - 1] == 0xB2 || (uint8_t)t[n - 1] == 0xB3)) n -= 2;
    else break;
  }
  if (!n) return -1;
  int i = sym_index(t, n);
  for (unsigned a = 0; i < 0 && a < sizeof sch_alias / sizeof sch_alias[0]; a++) {
    const char *s = sch_alias[a][0];
    int k = 0;
    while (k < n && s[k] == t[k]) k++;
    if (k == n && !s[k]) i = sym_index(sch_alias[a][1], slen(sch_alias[a][1]));
  }
  return i;
}
#ifdef HOST
static int sch_rec, sch_notext, sch_ntb;
static struct { int x, y, w, h; char s[48]; } sch_tb[64];
#endif
static int sch_focus(const char *t) {
  int i = sch_index(t);
  if (i < 0) return 0;
#ifdef HOST
  if (sch_rec) sch_seen |= 1u << i;
#endif
  return i == sch_target ? 2 : 1;
}
static void sch_find_target(void) {
  if (cs.state == R_OK) {
    sch_target = cs.u;
    return;
  }
  char t[16];
  int n = 0;
  const char *p = cur->formula;
  while (p[n] && p[n] != ' ' && n < 15) t[n] = p[n], n++;
  t[n] = 0;
  sch_target = sch_index(t);
  for (int k = 0; sch_target < 0 && k < n; k++) /* tan(phi) = ... : la grandeur entre parentheses */
    if (t[k] == '(') sch_target = sch_index(t + k + 1);
  if (sch_target < 0) sch_target = 0; /* sinon la 1re grandeur de la fiche, celle que l'on cherche */
}
/* texte mot par mot, avec les grandeurs de la fiche mises en evidence */
static int hl_text(const np_font_t *f, int x, int base, const char *s, color_t c) {
  int hb = f == &np_font_small ? 9 : 13, hh = f == &np_font_small ? 12 : 17;
  char tok[40];
  while (*s) {
    int n = 0;
    while (*s && *s != ' ' && *s != '/' && *s != '(' && n < 39) tok[n++] = *s++;
    if (!n && (*s == '/' || *s == '(')) tok[n++] = *s++; /* "U/R", "tan(phi)" : chaque nom a part */
    tok[n] = 0;
    int k = sch_focus(tok);
    if (k) { /* le cadre entoure le nom seul, sans les parentheses ni la ponctuation autour */
      int a = tok[0] == '(', b = n;
      while (b > a && (tok[b - 1] == ')' || tok[b - 1] == ',' || tok[b - 1] == ':' || tok[b - 1] == '.')) b--;
      char tail[8];
      int m = 0;
      for (int i = b; i < n && m < 7; i++) tail[m++] = tok[i];
      tail[m] = 0, tok[b] = 0;
      if (a) x = put(f, x, base, "(", c, true);
      gfx_fill(x - 1, base - hb, put(f, 0, 0, tok + a, 0, false) + 2, hh, k == 2 ? C_GOLD : C_HL);
      x = put(f, x, base, tok + a, k == 2 ? C_BG : c, true);
      x = put(f, x, base, tail, c, true);
    } else
      x = put(f, x, base, tok, c, true);
    for (; *s == ' '; s++) x = put(f, x, base, " ", c, false);
  }
  return x;
}
static int sch_text(int x, int base, const char *s, uint16_t c, int small, int draw) {
  const np_font_t *f = small ? &np_font_small : &np_font_body;
  if (!draw) return put(f, x, base, s, c, false);
  if (base + 4 < gfx_y0 || base - 12 >= gfx_y1) return x; /* hors de la bande en cours */
#ifdef HOST
  if (sch_notext) { /* controle des chevauchements : on note la place du texte sans l'ecrire */
    int w = put(f, 0, 0, s, 0, false), hb = small ? 9 : 13, hh = small ? 12 : 17, k;
    for (k = 0; k < sch_ntb; k++)
      if (sch_tb[k].x == x && sch_tb[k].y == base - hb) break;
    if (k == sch_ntb && k < 64) {
      sch_tb[k].x = x, sch_tb[k].y = base - hb, sch_tb[k].w = w, sch_tb[k].h = hh;
      int n = 0;
      while (s[n] && n < 47) sch_tb[k].s[n] = s[n], n++;
      sch_tb[k].s[n] = 0, sch_ntb++;
    }
    return x + w;
  }
  sch_rec = 1;
  x = hl_text(f, x, base, s, c);
  sch_rec = 0;
  return x;
#else
  return hl_text(f, x, base, s, c);
#endif
}

#define WHY_Y 118 /* ligne de base de la 1re ligne du texte */
#define WHY_LH 16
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
  if (n > 5) { /* barre de defilement */
    gfx_fill(314, 46, 3, 177, C_HEAD);
    int h = 177 * 5 / n, y0 = 46 + (177 - h) * top / (n - 5);
    gfx_fill(314, y0, 3, h, C_DIM);
  }
  for (int i = top; i < n && i < top + 5; i++) {
    int y = 46 + (i - top) * 36;
    if (i == sel) gfx_rrect(8, y, 302, 33, 9, C_SEL, 256);
    put(&np_font_body, 18, y + 15, title(i), i == sel ? C_GOLD : C_TXT, true);
    put(&np_font_small, 18, y + 28, sub(i), C_DIM, true);
  }
}
static const char *t_mat(int i) { return matieres[i].title; }
static const char *s_mat(int i) { return matieres[i].sub; }
static const char *t_chap(int i) { return chapters[matieres[mat_sel].first + i].title; }
static const char *s_chap(int i) { return chapters[matieres[mat_sel].first + i].sub; }
static const char *t_form(int i) { return chapters[cur_ch].f[i].title; }
static const char *s_form(int i) { return chapters[cur_ch].f[i].formula; }

static void draw_row(int i, int y) {
  const var_t *v = &cur->v[i];
  bool sel = i == row, res = cs.state == R_OK && cs.u == i;
  if (sel) gfx_rrect(4, y, 312, 25, 8, C_SEL, 256);
  put(&np_font_body, 10, y + 17, v->sym, sel ? C_GOLD : C_TXT, true);
  put(&np_font_small, 52, y + 16, v->name, C_DIM, true);
  gfx_rrect(140, y + 2, 88, 21, 6, res ? C_BOXRES : C_BOX, 256);
  char t[24];
  if (res) {
    fmt(cs.disp, t);
  } else {
    int n = slen(buf[i]);
    for (int k = 0; k <= n; k++) t[k] = buf[i][k];
    if (sel) t[n] = '_', t[n + 1] = 0;
  }
  gfx_text_right(&np_font_body, 222, y + 17, t, res ? C_GOLD : C_TXT, 256);
  /* v1.8 : l'unite choisie ; sur la case choisie, un petit triangle dit qu'elle se change (Droite) */
  const char *un = unit_of(i);
  int uw = put(&np_font_small, 0, 0, un, 0, false);
  if (sel && col == 1) { /* unite en cours de choix : cadre dore et fleches haut/bas (si elles tiennent) */
    int aw = 231 + uw + 19 <= 318 ? 11 : 0, bx = 231 + uw + 8 + aw <= 318 ? 231 : 318 - uw - 8;
    gfx_rrect(bx, y + 3, uw + 8 + aw, 19, 5, C_GOLD, 256);
    put(&np_font_small, bx + 4, y + 16, un, C_BG, true);
    for (int k = 0; aw && k < 4; k++) { /* fleches haut et bas, a droite du cadre */
      gfx_fill(bx + uw + 8 + 3 - k, y + 5 + k, 2 * k + 1, 1, C_BG);
      gfx_fill(bx + uw + 8 + 3 - k, y + 19 - k, 2 * k + 1, 1, C_BG);
    }
  } else {
    put(&np_font_small, 234, y + 16, un, usel[i] != ubase[i] ? C_TXT : C_DIM, true);
    if (sel && ubase[i] >= 0 && col == 0)
      for (int k = 0; k < 4; k++) gfx_fill(238 + uw + k, y + 9 + k, 1, 7 - 2 * k, C_GOLD); /* triangle vers la droite */
  }
}

/* eclair (decor) : polygone rempli ligne par ligne, h = hauteur en pixels */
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

/* QR code du questionnaire (premier menu) : https://forms.gle/3c4vW5Jz1ZNtFG8q9
 * Version 3, correction M, 29 x 29 modules ; une ligne par entier, bit 28 = module de gauche.
 * Si le lien change, il faut regenerer ce tableau. */
#define QR_N 29
#define QR_PX 3 /* pixels par module */
#define QR_M 8  /* marge blanche, indispensable pour le scan sur fond noir */
static const uint32_t qr_avis[QR_N] = {
    0x1FC8A17F, 0x1047E841, 0x175AA35D, 0x175C6D5D, 0x1751235D, 0x105E3041,
    0x1FD5557F, 0x00176100, 0x17C6117C, 0x14BACE71, 0x1566FDB0, 0x19A7A66A,
    0x0456788C, 0x01991BF1, 0x06F72D4C, 0x0A9766D2, 0x01D11D2C, 0x171CC2F5,
    0x114FF524, 0x14229362, 0x106A63F7, 0x0012391F, 0x1FC02F5C, 0x105D5511,
    0x175021F6, 0x1752FE0F, 0x175BEAFE, 0x1043754A, 0x1FDCBAB4};
static void draw_qr(int x, int y) {
  int side = QR_N * QR_PX + 2 * QR_M;
  gfx_fill(x, y, side, side, HEX(0xFFFFFF));
  for (int r = 0; r < QR_N; r++)
    for (int c = 0; c < QR_N; c++)
      if (qr_avis[r] >> (QR_N - 1 - c) & 1) gfx_fill(x + QR_M + c * QR_PX, y + QR_M + r * QR_PX, QR_PX, QR_PX, HEX(0x000000));
}

/* onglets dans l'ordre : 0 = A quoi ca sert, 1 = Calcul, 2 = Schema (s'il existe) */
static int tab_at(int p) { return p; }
static int tab_pos(void) { return tab; }

/* onglet Calcul : hauteur du contenu (cases + cadre des etapes) et defilement */
static int yoff;
static int calc_h(void) { return cur->n * 26 + (st.n ? 1 + steps_h() : 0); }
static void calc_update(void) {
  for (int i = 0; i < cur->n; i++) ukf[i] = un_factor(usel[i], ubase[i]);
  compute(cur, buf, ukf, &cs);
  steps_build();
  int maxoff = calc_h() - 160, t = row * 26;
  if (maxoff < 0) maxoff = 0;
  yoff = t < maxoff ? t : maxoff; /* le plus bas possible, la case choisie restant visible */
}

static void scene(void *ctx) {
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
  if (!(scr == S_FICHE && tab == 2)) bolt(160, 44, 180, C_WM); /* (pas derriere un schema) */
  if (scr == S_MAT) {
    menu_rows(NMAT, 0, mat_sel, t_mat, s_mat);
    draw_qr(207, 117);
    put(&np_font_body, 18, 150, "Ton avis compte !", C_GOLD, true);
    put(&np_font_small, 18, 170, "Scanne ce code avec", C_TXT, true);
    put(&np_font_small, 18, 184, "ton téléphone.", C_TXT, true);
    put(&np_font_small, 18, 204, "Anonyme, 2 minutes.", C_DIM, true);
    header("ElecForm", "formules d'électrotechnique");
    footer("Haut/Bas : choisir   OK : ouvrir   Retour : quitter", C_DIM);
    return;
  }
  if (scr == S_CHAP) {
    menu_rows(matieres[mat_sel].n, chap_top, chap_sel, t_chap, s_chap);
    header(matieres[mat_sel].title, 0);
    footer("Haut/Bas : choisir   OK : ouvrir   Retour : matières", C_DIM);
    return;
  }
  if (scr == S_LIST) {
    menu_rows(chapters[cur_ch].n, list_top, list_sel, t_form, s_form);
    header(chapters[cur_ch].title, 0);
    footer("Haut/Bas : choisir   OK : ouvrir   Retour : chapitres", C_DIM);
    return;
  }
  /* la fiche */
  if (tab == 2) sch_find_target();
  if (tab == 0) {
    clip_t = 110, clip_b = WHY_BOTTOM;
    para(&np_font_body, 12, WHY_Y - wscroll * WHY_LH, 296, WHY_LH, cur->why, C_TXT, true);
    clip_t = -10000, clip_b = 10000;
    gfx_fill(0, 0, SCREEN_W, 102, C_BG);
    gfx_rrect(10, 66, 300, 28, 8, C_FORM, 256);
    int w = put(&np_font_body, 0, 0, cur->formula, 0, false);
    put(&np_font_body, 160 - w / 2, 85, cur->formula, C_GOLD, true);
  } else if (tab == 2) {
    static sch_ctx_t g = {sch_fill, sch_text, sch_has, C_BG, C_SCHW, C_GOLD, C_VOLT, C_RED, C_GOLD, C_DIM, C_FAINT, 0};
    g.t = anim_ms;
    sch_draw(&g, cur_sch);
  } else {
    /* les cases puis le cadre des etapes, decales de yoff pixels (seules les lignes entieres sont dessinees) */
    for (int i = 0; i < cur->n; i++) {
      int y = 62 + i * 26 - yoff;
      if (y >= 62 && y + 26 <= 222) draw_row(i, y);
    }
    if (st.n) {
      int by = 62 + cur->n * 26 + 1 - yoff, bh = steps_h();
      int top = by < 62 ? 62 : by, bot = by + bh > 222 ? 222 : by + bh;
      if (bot > top) gfx_rrect(10, top, 300, bot - top, 8, C_FORM, 256);
      for (int k = 0; k < st.n; k++) {
        int base = by + 15 + k * ST_LH;
        if (base - 13 >= 62 && base + 3 <= 222) put(st.f[k], 18 + st.ind[k], base, st.s[k], st.c[k], true);
      }
    }
    int H = calc_h();
    if (H > 160) { /* barre de defilement */
      gfx_fill(317, 62, 3, 160, C_HEAD);
      int h = 160 * 160 / H, y0 = 62 + (160 - h) * yoff / (H - 160);
      gfx_fill(317, y0, 3, h, C_DIM);
    }
  }
  if (tab == 2) { /* onglet Schema : le titre en petit et la formule, grandeurs en evidence */
    gfx_fill(0, 0, SCREEN_W, 40, C_HEAD);
    put(&np_font_small, 10, 13, cur->title, C_DIM, true);
    hl_text(&np_font_body, 10, 33, cur->formula, C_GOLD);
  } else {
    header(cur->title, 0);
  }
  gfx_fill(0, 40, SCREEN_W, 22, C_HEAD);
  { /* onglets : 2, ou 3 avec le schema a droite */
    static const char *const tname[3] = {"À quoi ça sert", "Calcul", "Schéma"};
    int nt = cur_sch ? 3 : 2, tw = SCREEN_W / nt;
    for (int p = 0; p < nt; p++) {
      int t = tab_at(p), cx = tw * p + tw / 2, w = put(&np_font_body, 0, 0, tname[t], 0, false);
      put(&np_font_body, cx - w / 2, 56, tname[t], tab == t ? C_GOLD : C_DIM, true);
      if (tab == t) gfx_fill(cx - (tw - 40) / 2, 59, tw - 40, 3, C_GOLD);
    }
  }
  if (tab == 2) {
    footer("Gauche/Droite : onglet   Retour : liste", C_DIM);
  } else if (tab == 0) {
    footer(wmax ? "Haut/Bas : défiler   Gauche/Droite : onglet   Retour : liste"
                : "Gauche/Droite : onglet   Retour : liste",
           C_DIM);
  } else if (col == 1) {
    footer("Haut/Bas : changer l'unité   OK ou Gauche : valeur", C_DIM);
  } else if (cs.state == R_NEED) {
    footer("Laisse une seule case vide : c'est elle qui est calculée", C_DIM);
  } else if (cs.state == R_NONE) {
    footer("Efface une case (flèche arrière) pour la calculer", C_DIM);
  } else if (cs.state == R_BAD) {
    footer("Valeur incorrecte dans la case marquée", C_RED);
  } else if (cs.state == R_DIV) {
    footer("Calcul impossible : division par zéro", C_RED);
  } else if (cs.state == R_NOINV) {
    footer("Cette case ne se calcule pas ici : remplis-la", C_RED);
  } else if (cs.state == R_RANGE) {
    footer("Calcul impossible avec ces valeurs", C_RED);
  } else {
    footer(ubase[row] >= 0 ? "OK : garder le résultat   Droite : unité   Haut/Bas : case"
                           : "OK : garder le résultat   Haut/Bas : case   Retour : liste",
           C_DIM);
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
  cur = f, tab = 0, row = 0, vtop = 0, wscroll = 0, cur_sch = sch_of(f), col = 0;
  for (int i = 0; i < MAXV; i++) {
    buf[i][0] = 0;
    ubase[i] = usel[i] = (short)(i < f->n ? un_find(f->v[i].unit) : -1);
    if (i < f->n && f->v[i].def) {
      int n = 0;
      for (const char *p = f->v[i].def; *p && n < TXT;) buf[i][n++] = *p++;
      buf[i][n] = 0;
    }
  }
  measure_why();
  calc_update();
}

/* renvoie -1 pour quitter, 1 pour redessiner */
static int handle(uint64_t hit) {
  bool ok = hit & (KEY(eadk_key_ok) | KEY(eadk_key_exe)), back = hit & KEY(eadk_key_back);
  bool up = hit & KEY(eadk_key_up), dn = hit & KEY(eadk_key_down), lf = hit & KEY(eadk_key_left), rt = hit & KEY(eadk_key_right);
  if (scr == S_SPLASH) {
    if (back) return -1;
    scr = S_MAT;
    return 1;
  }
  if (scr == S_MAT) {
    if (back) return -1;
    if (up) mat_sel = (mat_sel + NMAT - 1) % NMAT;
    if (dn) mat_sel = (mat_sel + 1) % NMAT;
    if (ok) scr = S_CHAP, chap_sel = chap_top = 0;
    return 1;
  }
  if (scr == S_CHAP) {
    int n = matieres[mat_sel].n;
    if (back) scr = S_MAT;
    if (up) chap_sel = (chap_sel + n - 1) % n;
    if (dn) chap_sel = (chap_sel + 1) % n;
    if (chap_sel < chap_top) chap_top = chap_sel;
    if (chap_sel > chap_top + 4) chap_top = chap_sel - 4;
    if (ok) scr = S_LIST, cur_ch = matieres[mat_sel].first + chap_sel, list_sel = list_top = 0;
    return 1;
  }
  if (scr == S_LIST) {
    int n = chapters[cur_ch].n;
    if (back) scr = S_CHAP;
    if (up) list_sel = (list_sel + n - 1) % n;
    if (dn) list_sel = (list_sel + 1) % n;
    if (list_sel < list_top) list_top = list_sel;
    if (list_sel > list_top + 4) list_top = list_sel - 4;
    if (ok) scr = S_FICHE, open_fiche(&chapters[cur_ch].f[list_sel]);
    return 1;
  }
  if (back) {
    scr = S_LIST;
    return 1;
  }
  {
    int p = tab_pos(), last = cur_sch ? 2 : 1;
    if (tab == 1) { /* v1.8 : Droite passe de la valeur a son unite (si elle se change), Gauche revient */
      if (col == 0 && rt && ubase[row] >= 0) col = 1, rt = false;
      else if (col == 1 && lf) col = 0, lf = false;
    }
    if (lf && p > 0) tab = tab_at(p - 1), col = 0;
    if (rt && p < last) tab = tab_at(p + 1), col = 0;
  }
  if (tab == 2) return 1;
  if (tab == 0) {
    if (up && wscroll > 0) wscroll--;
    if (dn && wscroll < wmax) wscroll++;
    return 1;
  }
  if (col == 1) { /* choix de l'unite : Haut = unite plus grande, Bas = plus petite ; OK, un chiffre ou l'effacement : retour a la valeur */
    if (up) usel[row] = (short)un_next(usel[row], 1);
    if (dn) usel[row] = (short)un_next(usel[row], -1);
    bool other = ok || (hit & KEY(eadk_key_backspace));
    for (unsigned i = 0; i < sizeof keymap / sizeof keymap[0]; i++) other |= (hit & KEY(keymap[i].key)) != 0;
    if (!other) {
      calc_update();
      return 1;
    }
    col = 0;
    if (ok) {
      calc_update();
      return 1;
    }
    up = dn = false;
  }
  if (up) row = (row + cur->n - 1) % cur->n;
  if (dn) row = (row + 1) % cur->n;
  for (unsigned i = 0; i < sizeof keymap / sizeof keymap[0]; i++)
    if (hit & KEY(keymap[i].key)) insert_char(keymap[i].ch);
  if (hit & KEY(eadk_key_backspace)) {
    int n = slen(buf[row]);
    if (n) buf[row][n - 1] = 0;
  }
  if (ok && cs.state == R_OK && cs.u == row) fmt(cs.disp, buf[row]);
  calc_update();
  return 1;
}

int main(void) {
  np_app_begin();
  color_t *their_strip = gfx_buf; /* (dans NumPlay, celui du lanceur : rendu a la fin) */
  gfx_buf = strip;
  uint64_t held = eadk_keyboard_scan(); /* touches encore enfoncees depuis le lanceur */
  uint32_t rep_at = 0, t0 = (uint32_t)eadk_timing_millis();
  bool dirty = true, was_anim = false;
  uint32_t anim_t0 = 0, anim_at = 0;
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
    if (scr == S_SPLASH && (int32_t)(now - t0) > 1600) scr = S_MAT, dirty = true;
    { /* onglet Schema anime : on redessine sa zone toutes les 40 ms (25 images par seconde) */
      bool anim = scr == S_FICHE && tab == 2 && sch_anim(cur_sch);
      if (anim && !was_anim) anim_t0 = now, anim_at = now;
      was_anim = anim;
      anim_ms = now - anim_t0;
      if (anim && !dirty && (int32_t)(now - anim_at) >= 0) {
        gfx_render(scene, 0, 62, 222);
        anim_at = now + 40;
      }
    }
    if (dirty) gfx_render(scene, 0, 0, SCREEN_H), dirty = false;
    eadk_timing_msleep(20);
  }
  gfx_buf = their_strip;
  return np_app_end();
}
