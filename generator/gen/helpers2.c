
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
