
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
