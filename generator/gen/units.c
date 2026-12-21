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
