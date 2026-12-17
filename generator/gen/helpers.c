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
