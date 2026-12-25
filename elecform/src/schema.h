/* schema.h : les schemas de l'onglet "Schema" d'ElecForm.
 *
 * Tout est dessine avec un seul outil : remplir un rectangle de couleur (fill). Sur la calculatrice, ce
 * rectangle peut etre eadk_display_push_rect_uniform() de l'API officielle NumWorks, ou la fonction de
 * remplissage de l'appli. Le texte passe par une deuxieme fonction (text) fournie par l'appli, pour garder
 * sa police et ses accents. Ce fichier ne depend de rien d'autre : ni libc, ni double (que des int et float).
 *
 * Pour ajouter un schema : une valeur dans l'enum, une fonction de dessin, une ligne dans sch_draw(),
 * et le titre des fiches concernees dans sch_table (main.c). Coordonnees : ecran 320 x 240, zone libre de
 * la fiche entre y = 62 (sous les onglets) et y = 221 (au-dessus du bas de page).
 *
 * Animation : l'appli redessine la zone du schema 25 fois par seconde quand sch_anim(id) vaut 1,
 * avec g->t = le temps ecoule. Chaque image est dessinee en entier (rien n'est garde d'une image a l'autre). */
#ifndef ELECFORM_SCHEMA_H
#define ELECFORM_SCHEMA_H
#include <stdint.h>

enum { SCH_NONE = 0, SCH_RC_CHARGE, SCH_RC_DECHARGE, SCH_RL, SCH_TT, SCH_TN, SCH_IT, SCH_SINE, SCH_FRESNEL_RL,
       SCH_FRESNEL_RC, SCH_HACHEUR,
       /* serie 1 */ SCH_FRESNEL_RLC, SCH_DEPHASAGE, SCH_RESONANCE, SCH_PUISSANCES, SCH_TRI, SCH_COUPLAGE, SCH_2W,
       /* serie 2 */ SCH_MAG, SCH_TR_PARFAIT, SCH_TR_EQ, SCH_KAPP, SCH_MCC, SCH_MCC_GEN,
       /* serie 3 */ SCH_P1, SCH_PD2, SCH_P3, SCH_PD3, SCH_PD2C, SCH_P3C, SCH_PD3C, SCH_MIXTE, SCH_THY, SCH_GRAD, SCH_TRAIN, SCH_OND, SCH_MLI,
       /* serie 4 */ SCH_MAS_BILAN, SCH_MAS_TN, SCH_MAS_UF, SCH_MS, SCH_PDELTA, SCH_HARMO, SCH_IT2,
       /* serie 5 */ SCH_BOUCLE, SCH_STEP1, SCH_BROIDA, SCH_ORDRE2, SCH_BODE, SCH_DIVISEUR, SCH_PARALLELE, SCH_THEVENIN, SCH_PILE, SCH_OHM, SCH_BOOST, SCH_CHAMP,
       /* serie 6 */ SCH_TREUIL, SCH_VITESSE, SCH_TN_QUAD, SCH_PAROI, SCH_ECHAUF, SCH_CHAUFFE, SCH_EOLE,
       /* serie 7 */ SCH_CONDUITE, SCH_LAPLACE, SCH_C420, SCH_PT100, SCH_CAN, SCH_SHANNON, SCH_CODEUR, SCH_PACK, SCH_LUM_D, SCH_LUM_PLAN, SCH_3V, SCH_WIEN,
       SCH_COUNT };

typedef struct {
  void (*fill)(int x, int y, int w, int h, uint16_t c);
  /* ecrit s (UTF-8) avec sa ligne de base en y ; small : petite police ; draw = 0 : mesure seulement.
   * Renvoie le x de fin. */
  int (*text)(int x, int base, const char *s, uint16_t c, int small, int draw);
  /* 1 si la fiche affichee a cette grandeur (pour adapter le dessin a la fiche) ; "~texte" : 1 si sa formule
   * contient ce texte */
  int (*has)(const char *sym);
  uint16_t bg, wire, part, volt, amp, curve, dim, faint;
  uint32_t t; /* temps de l'animation, en ms depuis l'ouverture de l'onglet */
} sch_ctx_t;

/* ---------------------------------------------------------------- outils de base */
static const sch_ctx_t *sg;

static int s_has(const char *sym) { return sg->has && sg->has(sym); }
/* le nom a ecrire : sym si la fiche a cette grandeur, sinon def */
static const char *s_alt(const char *def, const char *sym) { return s_has(sym) ? sym : def; }
static void s_box(int x, int y, int w, int h, uint16_t c) {
  if (w > 0 && h > 0) sg->fill(x, y, w, h, c);
}
static void s_h(int x0, int x1, int y, uint16_t c) { /* trait horizontal epais de 2 */
  if (x1 < x0) { int t = x0; x0 = x1, x1 = t; }
  s_box(x0, y - 1, x1 - x0 + 1, 2, c);
}
static void s_v(int x, int y0, int y1, uint16_t c) { /* trait vertical epais de 2 */
  if (y1 < y0) { int t = y0; y0 = y1, y1 = t; }
  s_box(x - 1, y0, 2, y1 - y0 + 1, c);
}
static void s_hdash(int x0, int x1, int y, uint16_t c) { /* pointilles fins */
  for (int x = x0; x <= x1; x += 6) s_box(x, y, x + 3 <= x1 ? 3 : x1 - x + 1, 1, c);
}
static void s_vdash(int x, int y0, int y1, uint16_t c) {
  for (int y = y0; y <= y1; y += 6) s_box(x, y, 1, y + 3 <= y1 ? 3 : y1 - y + 1, c);
}
/* segment quelconque (Bresenham), crayon carre de t pixels */
static void s_line(int x0, int y0, int x1, int y1, int t, uint16_t c) {
  int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
  int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) {
    s_box(x0 - t / 2, y0 - t / 2, t, t, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * e;
    if (e2 >= dy) e += dy, x0 += sx;
    if (e2 <= dx) e += dx, y0 += sy;
  }
}
/* cercle (contour epais de 2), ou seulement la moitie droite (half = 1) pour les spires d'une bobine */
static void s_circle(int cx, int cy, int r, int half, uint16_t c) {
  for (int k = 0; k < 2; k++, r--) {
    int x = r, y = 0, e = 1 - r;
    while (x >= y) {
      int px[8] = {x, y, -y, -x, -x, -y, y, x}, py[8] = {y, x, x, y, -y, -x, -x, -y};
      for (int i = 0; i < 8; i++)
        if (!half || px[i] >= 0) s_box(cx + px[i], cy + py[i], 1, 1, c);
      y++;
      if (e < 0) e += 2 * y + 1;
      else x--, e += 2 * (y - x) + 1;
    }
  }
}
/* pointe de fleche pleine, sommet en (x, y) ; dir : 0 droite, 1 gauche, 2 haut, 3 bas */
static void s_head(int x, int y, int dir, uint16_t c) {
  for (int k = 0; k < 7; k++) {
    int w = 2 * k + 1;
    if (dir == 0) s_box(x - k, y - k, 1, w, c);
    if (dir == 1) s_box(x + k, y - k, 1, w, c);
    if (dir == 2) s_box(x - k, y + k, w, 1, c);
    if (dir == 3) s_box(x - k, y - k, w, 1, c);
  }
}
/* fleche de tension (trait fin), du point (x0, y0) vers la pointe (x1, y1), horizontale ou verticale */
static void s_arrow(int x0, int y0, int x1, int y1, uint16_t c) {
  if (y0 == y1) {
    s_box(x0 < x1 ? x0 : x1, y0, (x1 > x0 ? x1 - x0 : x0 - x1) + 1, 1, c);
    s_head(x1, y1, x1 > x0 ? 0 : 1, c);
  } else {
    s_box(x0, y0 < y1 ? y0 : y1, 1, (y1 > y0 ? y1 - y0 : y0 - y1) + 1, c);
    s_head(x1, y1, y1 < y0 ? 2 : 3, c);
  }
}
/* texte : align 0 gauche, 1 centre, 2 droite ; plate = 1 : efface le fond sous le texte */
#ifdef HOST
static int s_noplate; /* controle des chevauchements (simulation PC) : fonds des textes non effaces */
#endif
static void s_label(int x, int base, const char *s, uint16_t c, int align, int plate) {
  int w = sg->text(0, 0, s, c, 1, 0);
  if (align == 1) x -= w / 2;
  if (align == 2) x -= w;
#ifdef HOST
  if (s_noplate) plate = 0;
#endif
  if (plate) s_box(x - 2, base - 9, w + 4, 12, sg->bg);
  sg->text(x, base, s, c, 1, 1);
}
/* petite note (relation de la fiche ecrite sur le dessin) */
static void s_note(int x, int base, const char *s) { s_label(x, base, s, sg->dim, 0, 0); }

/* rectangle vide (contour epais de 2), fond efface */
static void s_rect(int x, int y, int w, int h, uint16_t c) {
  s_box(x, y, w, h, sg->bg);
  s_box(x, y, w, 2, c), s_box(x, y + h - 2, w, 2, c), s_box(x, y, 2, h, c), s_box(x + w - 2, y, 2, h, c);
}
/* boite avec un nom au centre (appareil, recepteur...) */
static void s_boxlab(int cx, int cy, int w, int h, const char *s, uint16_t c) {
  s_rect(cx - w / 2, cy - h / 2, w, h, c);
  s_label(cx, cy + 4, s, c, 1, 0);
}
/* double fleche horizontale de x0 a x1 (cote), avec un texte au-dessus */
static void s_cote(int x0, int x1, int y, const char *s, uint16_t c) {
  s_box(x0 + 1, y, x1 - x0 - 1, 1, c);
  s_head(x0 + 1, y, 1, c), s_head(x1 - 1, y, 0, c);
  if (s) s_label((x0 + x1) / 2, y - 4, s, c, 1, 1);
}

/* double fleche verticale de y0 a y1 (cote), avec un texte a droite */
static void s_vcote(int x, int y0, int y1, const char *s, uint16_t c) {
  s_box(x, y0 + 1, 1, y1 - y0 - 1, c);
  s_head(x, y0 + 1, 2, c), s_head(x, y1 - 1, 3, c);
  if (s) s_label(x + 5, (y0 + y1) / 2 + 4, s, c, 0, 0);
}

/* ---------------------------------------------------------------- composants (normes NF / CEI) */
/* resistance : rectangle horizontal (vert = 0) ou vertical (vert = 1) de longueur len, centre (cx, cy) */
static void s_res(int cx, int cy, int vert, int len, uint16_t c) {
  int w = vert ? 14 : len, h = vert ? len : 14, x = cx - w / 2, y = cy - h / 2;
  s_box(x, y, w, h, sg->bg);
  s_box(x, y, w, 2, c), s_box(x, y + h - 2, w, 2, c), s_box(x, y, 2, h, c), s_box(x + w - 2, y, 2, h, c);
}
/* condensateur sur une branche verticale : deux armatures, centre (cx, cy) */
static void s_cap(int cx, int cy, uint16_t c) {
  s_box(cx - 14, cy - 3, 29, 1, sg->bg), s_box(cx - 1, cy - 3, 2, 7, sg->bg);
  s_box(cx - 14, cy - 5, 29, 3, c);
  s_box(cx - 14, cy + 3, 29, 3, c);
}
/* bobine sur une branche verticale : 4 spires (demi-cercles), de y0 a y0 + 32 */
static void s_coil(int x, int y0, uint16_t c) {
  s_box(x - 1, y0, 2, 33, sg->bg);
  for (int i = 0; i < 4; i++) s_circle(x, y0 + 4 + 8 * i, 4, 1, c);
}
/* interrupteur ouvert entre (x0, y) et (x1, y) */
static void s_switch(int x0, int x1, int y, uint16_t c) {
  s_circle(x0, y, 2, 0, c), s_circle(x1, y, 2, 0, c);
  s_line(x0 + 2, y - 1, x1 - 1, y - 11, 2, c);
}
/* source de tension continue (cercle traverse par le fil), centre (cx, cy) */
static void s_source(int cx, int cy, uint16_t c) {
  for (int r = 11; r > 0; r--) s_circle(cx, cy, r, 0, sg->bg);
  s_circle(cx, cy, 13, 0, c);
  s_v(cx, cy - 12, cy + 12, c);
}
/* prise de terre : trois barres, le haut en (x, y) */
static void s_earth(int x, int y, uint16_t c) {
  s_box(x - 9, y, 19, 2, c), s_box(x - 6, y + 4, 13, 2, c), s_box(x - 3, y + 8, 7, 2, c);
}
static void s_dot(int x, int y, uint16_t c) { s_box(x - 2, y - 2, 5, 5, c); }

/* ---------------------------------------------------------------- courbe exponentielle (1er ordre) */
/* axes en (ox, oy), 5 tau sur 90 pixels (tau = 18 px), amplitude 86 px.
 * rise = 1 : s = 1 - exp(-t / tau) (charge) ; rise = 0 : s = exp(-t / tau) (decharge) */
static void s_curve(int ox, int oy, int rise, const char *ylab, const char *top, const char *pct) {
  const sch_ctx_t *g = sg;
  int amp = 86, tau = 18, top_y = oy - amp;
  s_box(ox, top_y - 12, 1, amp + 13, g->dim), s_head(ox, top_y - 16, 2, g->dim); /* axe vertical */
  s_box(ox, oy, 100, 1, g->dim), s_head(ox + 104, oy, 0, g->dim);              /* axe du temps */
  s_label(ox + 6, top_y - 9, ylab, g->curve, 0, 0);
  s_label(ox + 108, oy + 4, "t", g->dim, 0, 0);
  s_hdash(ox + 2, ox + 98, top_y, g->dim); /* valeur finale (ou de depart) */
  s_label(ox - 4, top_y + 4, top, g->dim, 2, 0);
  /* point a t = tau : 63 % (charge) ou 37 % (decharge) */
  int y_tau = oy - (rise ? 54 : 32); /* 0,632 x 86 = 54 ; 0,368 x 86 = 32 */
  s_hdash(ox + 2, ox + tau, y_tau, g->part);
  s_vdash(ox + tau, y_tau, oy - 1, g->part);
  s_label(ox + tau + 6, rise ? y_tau + 14 : y_tau - 6, pct, g->part, 0, 0);
  s_label(ox + tau, oy + 12, "tau", g->part, 1, 0);
  s_box(ox + 5 * tau, oy - 2, 1, 5, g->dim);
  s_label(ox + 5 * tau - 4, oy + 15, "5 tau", g->dim, 1, 0);
  /* la courbe : e = exp(-t / tau), un point par pixel, avec exp(-1/18) en constante */
  float e = 1.0f;
  const float step = 0.945959469f; /* exp(-1 / 18) */
  int px = ox, py = rise ? oy : top_y;
  for (int i = 1; i <= 98; i++) {
    e *= step;
    int y = oy - (int)((float)amp * (rise ? 1.0f - e : e) + 0.5f);
    s_line(px, py, ox + i, y, 2, g->curve);
    px = ox + i, py = y;
  }
  s_dot(ox + tau, y_tau, g->part);
}

/* ---------------------------------------------------------------- circuits RC et RL */
/* maille : gauche x = 36, droite x = 142, haut y = 92, bas y = 196 */
#define SX_L 36
#define SX_R 142
#define SY_T 92
#define SY_B 196
/* source = 0 : pas de generateur (decharge : le courant tourne dans l'autre sens) ; coil = 1 : bobine */
static void s_loop(int source, int coil) {
  const sch_ctx_t *g = sg;
  s_v(SX_L, SY_T, SY_B, g->wire), s_v(SX_R, SY_T, SY_B, g->wire), s_h(SX_L, SX_R, SY_B, g->wire);
  s_h(SX_L, 50, SY_T, g->wire), s_h(78, SX_R, SY_T, g->wire);
  /* interrupteur K */
  s_switch(52, 76, SY_T, g->part);
  s_label(64, SY_T - 14, "K", g->part, 1, 0);
  /* generateur E : fleche dans le sens du courant (convention generateur) */
  if (source) {
    s_source(SX_L, 144, g->part);
    s_arrow(18, 160, 18, 128, g->volt);
    s_label(13, 148, s_alt("E", "U"), g->volt, 2, 0);
  }
  /* resistance R et sa tension uR (convention recepteur : fleche opposee a i) */
  s_res(100, SY_T, 0, 34, g->part);
  s_label(100, SY_T - 11, "R", g->part, 1, 0);
  if (source) s_arrow(116, 110, 84, 110, g->volt), s_head(131, SY_T, 0, g->amp);
  else s_arrow(84, 110, 116, 110, g->volt), s_head(124, SY_T, 1, g->amp);
  s_label(100, 124, "uR", g->volt, 1, 0);
  s_label(128, SY_T - 9, "i", g->amp, 1, 0);
  /* condensateur C ou bobine L, et sa tension */
  if (coil) s_coil(SX_R, 128, g->part);
  else s_cap(SX_R, 144, g->part);
  s_label(SX_R - (coil ? 6 : 18), 149, coil ? "L" : "C", g->part, 2, 0);
  s_arrow(163, 162, 163, 126, g->volt);
  s_label(168, 148, coil ? "uL" : s_has("U") && !s_has("uc") ? "U" : "uC", g->volt, 0, 0);
  if (!coil && s_has("Q")) s_label(SX_R - 18, 135, "+ Q", g->part, 2, 0), s_label(SX_R - 18, 165, "- Q", g->part, 2, 0);
  if (s_has("W")) s_note(160, 78, coil ? "W = 1/2 L I²" : "W = 1/2 C U²");
  if (s_has("Q")) s_note(160, 78, "Q = C x U");
  if (s_has("tau")) s_note(160, 78, coil ? "tau = L / R" : "tau = R x C");
}

static void sch_rc_charge(void) {
  s_loop(1, 0);
  s_curve(204, 196, 1, "uC", s_alt("E", "U"), "63%");
}
static void sch_rc_decharge(void) {
  s_loop(0, 0);
  s_label(SX_L + 8, 148, "C chargé", sg->dim, 0, 0);
  s_label(SX_L + 8, 160, "à E", sg->dim, 0, 0);
  s_curve(204, 196, 0, "uC", "E", "37%");
}
static void sch_rl(void) {
  s_loop(1, 1);
  s_curve(204, 196, 1, "i", s_has("I") ? "I" : s_has("U") ? "U/R" : "E/R", "63%");
}

/* ---------------------------------------------------------------- schema TT */
static void sch_tt(void) {
  const sch_ctx_t *g = sg;
  static const int ly[4] = {78, 90, 102, 114};
  static const char *const ln[4] = {"L1", "L2", "L3", "N"};
  static const int tap[4] = {234, 246, 258, 270};
  /* transformateur (secondaire) et les 4 conducteurs */
  s_box(6, 70, 20, 52, g->part), s_box(8, 72, 16, 48, g->bg);
  s_label(1, 134, "Transfo", g->dim, 0, 0);
  for (int i = 0; i < 4; i++) {
    s_h(26, 294, ly[i], g->wire);
    s_label(298, ly[i] + 4, ln[i], g->dim, 0, 0);
    s_dot(tap[i], ly[i], g->wire);
    s_v(tap[i], ly[i], i == 0 ? 134 : 130, g->wire);
  }
  /* neutre relie a la terre par Rn */
  s_dot(50, ly[3], g->wire);
  s_v(50, ly[3], 198, g->wire);
  s_res(50, 162, 1, 26, g->part);
  s_label(60, 166, "Rn", g->part, 0, 0);
  s_earth(50, 198, g->part);
  /* DDR : cadre en pointilles autour des 4 conducteurs */
  s_hdash(104, 136, 70, g->part), s_hdash(104, 136, 122, g->part);
  s_vdash(104, 70, 122, g->part), s_vdash(136, 70, 122, g->part);
  s_label(120, 134, s_has("IDn") ? "DDR IDn" : "DDR", g->part, 1, 0);
  if (s_has("IDn")) s_note(84, 154, "UL = 50 V (limite)"), s_note(84, 168, "Ra x IDn <= UL");
  /* U0 : tension simple, entre phase et neutre */
  s_arrow(80, 113, 80, 80, g->volt);
  s_label(80, 128, "U0", g->volt, 1, 0);
  /* recepteur : sa masse metallique */
  s_box(222, 124, 60, 2, g->part), s_box(222, 156, 60, 2, g->part);
  s_box(222, 124, 2, 34, g->part), s_box(280, 124, 2, 34, g->part);
  s_label(262, 151, "masse", g->dim, 1, 0);
  /* defaut d'isolement : L1 touche la masse a travers Rd */
  s_res(234, 145, 1, 22, g->amp);
  s_label(217, 150, "Rd", g->amp, 2, 0);
  /* conducteur de protection PE et prise de terre des masses Ra */
  s_v(270, 158, 198, g->wire);
  s_label(262, 170, "PE", g->dim, 2, 0);
  s_res(270, 183, 1, 22, g->part);
  s_label(262, 190, "Ra", g->part, 2, 0);
  s_earth(270, 198, g->part);
  /* le sol, par ou le courant de defaut revient au neutre */
  s_hdash(62, 258, 212, g->dim);
  s_label(140, 207, "terre", g->dim, 1, 0);
  /* chemin du courant de defaut Id : L1, Rd, masse, PE, Ra, terre, Rn, neutre */
  s_head(176, ly[0], 0, g->amp);
  s_label(176, ly[0] - 5, "Id", g->amp, 1, 0);
  s_head(270, 168, 3, g->amp);
  s_head(196, 212, 1, g->amp);
  s_head(50, 134, 2, g->amp);
  /* tension de contact Uc : entre la masse et la terre (Uc = Ra x Id) */
  s_arrow(294, 198, 294, 162, g->volt);
  s_label(299, 184, "Uc", g->volt, 0, 0);
}

/* ---------------------------------------------------------------- outils pour les animations */
#define S_PI 3.14159265f
/* sinus approche (erreur < 0,001), x en radians, sans libm */
static float s_sin(float x) {
  float k = x / (2.0f * S_PI);
  int n = (int)(k >= 0.0f ? k + 0.5f : k - 0.5f);
  x -= (float)n * 2.0f * S_PI; /* x dans [-pi, pi] */
  float ax = x < 0.0f ? -x : x;
  float y = 1.27323954f * x - 0.405284735f * x * ax;
  float ay = y < 0.0f ? -y : y;
  return 0.225f * (y * ay - y) + y;
}
static float s_cos(float x) { return s_sin(x + 0.5f * S_PI); }
static float s_sqrt(float v) {
  if (v <= 0.0f) return 0.0f;
  float r = v > 1.0f ? v : 1.0f;
  for (int i = 0; i < 20; i++) r = 0.5f * (r + v / r);
  return r;
}
static int s_round(float v) { return (int)(v >= 0.0f ? v + 0.5f : v - 0.5f); }

/* vecteur (trait epais + pointe pleine) de (x0, y0) vers (x1, y1), dans n'importe quelle direction */
static void s_vec(int x0, int y0, int x1, int y1, uint16_t c) {
  float dx = (float)(x1 - x0), dy = (float)(y1 - y0), l = s_sqrt(dx * dx + dy * dy);
  if (l < 1.0f) return;
  float ux = dx / l, uy = dy / l, hl = l < 14.0f ? l * 0.6f : 9.0f;
  int bx = s_round((float)x1 - ux * hl), by = s_round((float)y1 - uy * hl);
  s_line(x0, y0, bx, by, 2, c);
  for (int k = -5; k <= 5; k++) /* pointe : des traits du sommet vers la base */
    s_line(x1, y1, s_round((float)bx - uy * (float)k), s_round((float)by + ux * (float)k), 1, c);
}
/* arc de cercle (pointille fin) de l'angle a0 a l'angle a1 (radians, sens trigo, y vers le haut) */
static void s_arc(int cx, int cy, int r, float a0, float a1, uint16_t c) {
  int n = (int)((a1 > a0 ? a1 - a0 : a0 - a1) * (float)r / 3.0f) + 1;
  for (int i = 0; i <= n; i++) {
    float a = a0 + (a1 - a0) * (float)i / (float)n;
    s_box(cx + s_round((float)r * s_cos(a)) - 1, cy - s_round((float)r * s_sin(a)) - 1, 2, 2, c);
  }
}
/* courant qui circule : des points qui avancent le long d'un chemin (segments horizontaux ou verticaux).
 * pts = x0, y0, x1, y1... ; speed en pixels par seconde ; gap = ecart entre deux points */
static void s_flow(const short *pts, int n, int speed, int gap, uint16_t c) {
  int off = (int)((sg->t * (uint32_t)speed / 1000u) % (uint32_t)gap), pos = 0;
  for (int i = 0; i + 1 < n; i++) {
    int x0 = pts[2 * i], y0 = pts[2 * i + 1], x1 = pts[2 * i + 2], y1 = pts[2 * i + 3];
    int len = (x1 > x0 ? x1 - x0 : x0 - x1) + (y1 > y0 ? y1 - y0 : y0 - y1);
    /* premier point de ce segment : le prochain multiple de gap (decale de off) apres pos */
    int d = (off - pos) % gap;
    if (d < 0) d += gap;
    for (; d < len; d += gap) {
      int x = x0 + (x1 > x0 ? d : x1 < x0 ? -d : 0), y = y0 + (y1 > y0 ? d : y1 < y0 ? -d : 0);
      s_box(x - 2, y - 2, 5, 5, c);
    }
    pos += len;
  }
}
/* le reseau d'un schema de liaison a la terre : transformateur et conducteurs aux ordonnees ly[0..n-1] */
static void s_net(const int *ly, const char *const *ln, int n, int x_end) {
  const sch_ctx_t *g = sg;
  s_box(6, ly[0] - 8, 20, ly[3] - ly[0] + 16, g->part), s_box(8, ly[0] - 6, 16, ly[3] - ly[0] + 12, g->bg);
  for (int i = 0; i < n; i++) {
    s_h(i < 4 ? 26 : 44, x_end, ly[i], g->wire);
    s_label(x_end + 4, ly[i] + 4, ln[i], g->dim, 0, 0);
  }
}

/* ---------------------------------------------------------------- schema TN (TN-S) */
static void sch_tn(void) {
  const sch_ctx_t *g = sg;
  static const int ly[5] = {74, 86, 98, 110, 124};
  static const char *const ln[5] = {"L1", "L2", "L3", "N", "PE"};
  s_net(ly, ln, 5, 294);
  /* neutre relie a la terre, et le PE relie au neutre a la source */
  s_dot(44, ly[3], g->wire), s_dot(44, ly[4], g->wire);
  s_v(44, ly[3], 198, g->wire);
  s_res(44, 170, 1, 22, g->part);
  s_label(34, 175, "Rn", g->part, 2, 0);
  s_earth(44, 198, g->part);
  /* disjoncteur */
  s_hdash(100, 132, 66, g->part), s_hdash(100, 132, 116, g->part);
  s_vdash(100, 66, 116, g->part), s_vdash(132, 66, 116, g->part);
  s_label(116, 140, s_has("Ia") ? "Disj. Ia" : "Disj.", g->part, 1, 0);
  if (s_has("U0")) s_arrow(80, 109, 80, 77, g->volt), s_label(80, 138, "U0", g->volt, 1, 0);
  /* masse du recepteur, reliee au PE */
  s_box(214, 150, 68, 2, g->part), s_box(214, 180, 68, 2, g->part);
  s_box(214, 150, 2, 32, g->part), s_box(280, 150, 2, 32, g->part);
  s_label(256, 171, "masse", g->dim, 1, 0);
  s_dot(281, ly[4], g->wire), s_v(281, ly[4], 150, g->wire);
  for (int i = 1; i < 4; i++) s_dot(228 + 12 * i, ly[i], g->wire), s_v(228 + 12 * i, ly[i], 150, g->wire);
  /* defaut franc : L1 touche la masse */
  s_dot(228, ly[0], g->wire), s_v(228, ly[0], 166, g->wire), s_v(228, 166, 181, g->amp);
  s_label(228, 196, "défaut", g->amp, 1, 0);
  /* resistances de la boucle : la phase (Rph) et le PE (RPE) */
  s_label(172, ly[0] - 4, "Rph", g->part, 1, 0);
  s_label(172, ly[4] + 13, "RPE", g->part, 1, 0);
  /* le courant de defaut : L1, masse, PE, neutre */
  static const short path[] = {26, 74, 228, 74, 228, 181, 281, 181, 281, 124, 44, 124, 44, 110, 26, 110};
  s_flow(path, 8, 60, 16, g->amp);
  s_label(150, ly[0] - 4, "Id", g->amp, 1, 0);
  if (s_has("Lmax")) { /* longueur maximale : la ligne entre le disjoncteur et le recepteur */
    s_cote(132, 228, 158, "Lmax", g->part);
    s_label(200, ly[0] - 6, "Sph", g->part, 1, 0), s_label(200, ly[4] + 13, "SPE", g->part, 1, 0);
    s_note(56, 174, "m = Sph / SPE");
    s_note(56, 187, "rho = 0,0225 (cuivre)");
    s_note(56, 200, "Id >= Ia : ça coupe");
    return;
  }
  s_label(62, 160, "Id revient par le PE,", g->dim, 0, 0);
  s_label(62, 172, "sans passer par la terre :", g->dim, 0, 0);
  s_label(62, 184, "il est fort, le disjoncteur", g->dim, 0, 0);
  s_label(62, 196, "coupe tout de suite.", g->dim, 0, 0);
}

/* ---------------------------------------------------------------- schema IT, premier defaut */
static void sch_it(void) {
  const sch_ctx_t *g = sg;
  static const int ly[4] = {78, 90, 102, 114};
  static const char *const ln[4] = {"L1", "L2", "L3", "N"};
  static const int tap[4] = {234, 246, 258, 270};
  s_net(ly, ln, 4, 294);
  for (int i = 1; i < 4; i++) s_dot(tap[i], ly[i], g->wire), s_v(tap[i], ly[i], 124, g->wire);
  /* neutre relie a la terre par une impedance Z, surveille par le CPI */
  s_dot(50, ly[3], g->wire), s_v(50, ly[3], 198, g->wire);
  s_res(50, 141, 1, 22, g->part);
  s_label(57, 145, "Z", g->part, 0, 0);
  s_dot(50, 124, g->wire), s_dot(50, 158, g->wire);
  s_h(50, 85, 124, g->wire), s_h(50, 85, 158, g->wire);
  s_v(85, 124, 132, g->wire), s_v(85, 150, 158, g->wire);
  s_res(85, 141, 0, 34, g->part);
  s_label(85, 144, "CPI", g->part, 1, 0);
  s_res(50, 178, 1, 20, g->part);
  s_label(57, 182, "Rn", g->part, 0, 0);
  s_earth(50, 198, g->part);
  /* masse du recepteur, defaut franc de L1 */
  s_box(222, 124, 60, 2, g->part), s_box(222, 156, 60, 2, g->part);
  s_box(222, 124, 2, 34, g->part), s_box(280, 124, 2, 34, g->part);
  s_label(262, 151, "masse", g->dim, 1, 0);
  s_dot(tap[0], ly[0], g->wire), s_v(tap[0], ly[0], 136, g->wire), s_v(tap[0], 136, 157, g->amp);
  s_label(217, 150, "défaut", g->amp, 2, 0);
  /* PE et prise de terre des masses Ra */
  s_v(270, 158, 198, g->wire);
  s_label(262, 170, "PE", g->dim, 2, 0);
  s_res(270, 183, 1, 22, g->part);
  s_label(262, 190, "Ra", g->part, 2, 0);
  s_earth(270, 198, g->part);
  s_hdash(62, 258, 212, g->dim);
  /* courant de defaut : il traverse Z, donc il est tres faible (points lents et espaces) */
  static const short path[] = {26, 78, 234, 78, 234, 157, 270, 157, 270, 212, 50, 212, 50, 114, 26, 114};
  s_flow(path, 8, 14, 34, g->amp);
  s_label(176, ly[0] - 5, "Id", g->amp, 1, 0);
  if (s_has("U0")) s_arrow(120, 113, 120, 81, g->volt), s_label(120, 128, "U0", g->volt, 1, 0);
  s_label(140, 207, "terre", g->dim, 1, 0);
  s_label(104, 152, "Id très faible :", g->dim, 0, 0);
  s_label(104, 164, "pas de danger,", g->dim, 0, 0);
  s_label(104, 176, "on ne coupe pas,", g->dim, 0, 0);
  s_label(104, 188, "le CPI signale.", g->dim, 0, 0);
  /* tension de contact Uc = Ra x Id */
  s_arrow(294, 198, 294, 162, g->volt);
  s_label(299, 184, "Uc", g->volt, 0, 0);
}

/* ---------------------------------------------------------------- sinusoide et vecteur tournant */
static void sch_sine(void) {
  const sch_ctx_t *g = sg;
  const int cx = 58, cy = 140, r = 42, x0 = 124, per = 176; /* une periode sur 176 pixels */
  float th = 2.0f * S_PI * (float)(g->t % 4000u) / 4000.0f; /* un tour en 4 s */
  /* axes */
  s_box(x0, cy - r - 14, 1, 2 * r + 24, g->dim), s_head(x0, cy - r - 18, 2, g->dim);
  s_box(x0, cy, per + 8, 1, g->dim), s_head(x0 + per + 12, cy, 0, g->dim);
  s_label(x0 + 6, cy - r - 9, "u", g->curve, 0, 0);
  s_label(x0 + per + 4, cy + 13, "t", g->dim, 0, 0);
  /* Umax et Ueff */
  int ye = cy - s_round((float)r * 0.70710678f);
  s_hdash(x0 + 2, x0 + per, cy - r, g->dim);
  s_hdash(x0 + 2, x0 + per, ye, g->volt);
  s_label(x0 + per, cy - r - 3, "Umax", g->dim, 2, 0);
  int u = s_has("U") && !s_has("Ueff"); /* fiche ou la valeur efficace s'appelle U */
  s_label(x0 + per, ye + 12, u ? "U (efficace)" : "Ueff", g->volt, 2, 0);
  s_label(4, cy + r + 32, u ? "Umax = U x rac(2)" : "Ueff = Umax / rac(2)", g->volt, 0, 0);
  /* la periode T */
  s_box(x0 + per, cy - 3, 1, 7, g->dim);
  s_box(x0 + 1, cy + r + 18, per - 2, 1, g->dim);
  s_head(x0 + 1, cy + r + 18, 1, g->dim), s_head(x0 + per - 1, cy + r + 18, 0, g->dim);
  s_label(x0 + per / 2, cy + r + 32, "T = 1 / f", g->dim, 1, 1);
  /* la courbe : en pale, puis en couleur jusqu'au point courant */
  int cur = (int)(th / (2.0f * S_PI) * (float)per);
  int py = cy;
  for (int i = 1; i <= per; i++) {
    int y = cy - s_round((float)r * s_sin(2.0f * S_PI * (float)i / (float)per));
    s_line(x0 + i - 1, py, x0 + i, y, 2, i <= cur ? g->curve : g->faint);
    py = y;
  }
  /* le cercle et le vecteur tournant de longueur Umax */
  s_circle(cx, cy, r, 0, g->faint);
  s_box(cx - r - 4, cy, 2 * r + 9, 1, g->faint), s_box(cx, cy - r - 4, 1, 2 * r + 9, g->faint);
  int px = cx + s_round((float)r * s_cos(th)), pyy = cy - s_round((float)r * s_sin(th));
  int qx = x0 + cur;
  s_hdash(px < qx ? px : qx, px < qx ? qx : px, pyy, g->dim);
  s_vec(cx, cy, px, pyy, g->volt);
  s_dot(qx, pyy, g->amp);
  s_label(cx, cy + r + 16, "w = 2 pi f", g->volt, 1, 0);
  s_label(x0 + 14, 76, s_has("phi") ? "u = Ueff rac(2) sin(w t + phi)" : "u = Umax x sin(w t)", g->curve, 0, 0);
}

/* courbes u(t) et i(t) a droite d'un diagramme de Fresnel : i(t) decale de phi_i (radians) sur u(t).
 * Tracees peu a peu pendant les 3,6 premieres secondes de l'animation. */
static void s_ui(float phi_i, uint32_t t, const char *txt) {
  const sch_ctx_t *g = sg;
  const int x0 = 176, cy = 142, per = 108, au = 40, ai = 26;
  s_box(x0, cy - 50, 1, 100, g->dim), s_head(x0, cy - 54, 2, g->dim);
  s_box(x0, cy, 128, 1, g->dim), s_head(x0 + 132, cy, 0, g->dim);
  s_label(x0 + 128, cy + 13, "t", g->dim, 0, 0);
  int n = s_round(128.0f * (t < 3600 ? (float)t / 3600.0f : 1.0f));
  int pu = cy, pi = cy - s_round((float)ai * s_sin(phi_i));
  for (int i = 1; i <= n; i++) {
    float a = 2.0f * S_PI * (float)i / (float)per;
    int yu = cy - s_round((float)au * s_sin(a)), yi = cy - s_round((float)ai * s_sin(a + phi_i));
    s_line(x0 + i - 1, pu, x0 + i, yu, 2, g->curve);
    s_line(x0 + i - 1, pi, x0 + i, yi, 2, g->amp);
    pu = yu, pi = yi;
  }
  s_label(x0 + 6, cy - 46, "u", g->curve, 0, 0);
  s_label(x0 + 18, cy - 46, "i", g->amp, 0, 0);
  s_label(x0 + 66, 210, txt, g->dim, 1, 1);
}

/* ---------------------------------------------------------------- Fresnel RL et RC serie */
/* rc = 0 : RL (UL en avance de 90 degres sur I) ; rc = 1 : RC (UC en retard de 90 degres) */
static void sch_fresnel(int rc) {
  const sch_ctx_t *g = sg;
  uint32_t t = g->t % 6500u;
  const int ox = 28, oy = rc ? 88 : 172, ur = 84, ux = 78, s = rc ? 1 : -1; /* s : sens de l'axe vertical */
  float k1 = t < 800 ? (float)t / 800.0f : 1.0f;                                     /* I */
  float k2 = t < 800 ? 0.0f : t < 1800 ? (float)(t - 800) / 1000.0f : 1.0f;            /* UR */
  float k3 = t < 1800 ? 0.0f : t < 2800 ? (float)(t - 1800) / 1000.0f : 1.0f;          /* UL ou UC */
  float k4 = t < 2800 ? 0.0f : t < 3600 ? (float)(t - 2800) / 800.0f : 1.0f;           /* U et phi */
  const char *xl = rc ? "UC" : "UL";
  /* axe de reference (celui du courant) */
  s_hdash(ox, ox + 124, oy, g->faint);
  /* I : sur l'axe de reference, decale pour rester lisible */
  int iy = oy - 10 * s;
  if (k1 > 0.0f) s_vec(ox, iy, ox + s_round(46.0f * k1), iy, g->amp);
  if (k1 >= 1.0f) s_label(ox + 50, iy + 4, "I", g->amp, 0, 0);
  if (k2 > 0.0f) s_vec(ox, oy, ox + s_round((float)ur * k2), oy, g->volt);
  if (k2 >= 1.0f) s_label(ox + ur - 12, oy + (rc ? 14 : -6), "UR", g->volt, 1, 0);
  if (k3 > 0.0f) s_vec(ox + ur, oy, ox + ur, oy + s * s_round((float)ux * k3), g->part);
  if (k3 >= 1.0f) s_label(ox + ur + 6, oy + s * ux / 2 + 4, xl, g->part, 0, 0);
  if (k4 > 0.0f) {
    int tx = ox + s_round((float)ur * k4), ty = oy + s * s_round((float)ux * k4);
    s_vec(ox, oy, tx, ty, g->curve);
    /* phi : l'angle entre I et U, trace en meme temps */
    float phi = 0.7487f; /* atan(78 / 84) */
    s_arc(ox, oy, 32, 0.0f, -(float)s * phi * k4, g->curve);
  }
  if (k4 >= 1.0f) {
    s_label(ox + ur / 2 - 16, oy + s * ux / 2 - (rc ? 2 : -6), "U", g->curve, 2, 0);
    s_label(ox + 38, oy + (rc ? 16 : -6), "phi", g->curve, 0, 0);
  }
  /* sous le diagramme : les relations de la fiche */
  int ph = s_has("phi");
  if (rc) {
    s_note(4, 198, "UR = R I   UC = ZC I");
    s_note(4, 211, ph ? "tan(phi) = -1 / (R C w)" : "ZC = 1 / (C w)   Z = U / I");
  } else if (s_has("Rs")) {
    s_note(4, 198, "URs = Rs I   UL = Ls w I");
    s_note(4, 211, "Z = U / I   w = 2 pi f");
  } else {
    s_note(4, 198, "UR = R I   UL = ZL I");
    s_note(4, 211, ph ? "tan(phi) = L w / R" : "ZL = L w   Z = U / I");
  }
  /* a droite : u(t) et i(t), traces au fil de la construction (RL : i en retard ; RC : i en avance) */
  s_ui(rc ? 0.7487f : -0.7487f, t, rc ? "u en retard sur i" : "u en avance sur i");
  s_note(262, 82, "w = 2 pi f");
}

/* ---------------------------------------------------------------- hacheur serie */
static void sch_hacheur(void) {
  const sch_ctx_t *g = sg;
  const int yt = 96, yb = 196, xs = 32, xd = 96, xl = 146;
  /* courbes : 2 periodes de 48 pixels, alpha = 0,6 */
  const int x0 = 196, per = 48, ton = 29, uy = 128, ue = 92, iy0 = 196, iy1 = 166;
  int cur = (int)((g->t * 16u / 1000u) % 96u); /* le curseur avance de 16 pixels par seconde */
  int on = cur % per < ton;
  /* --- le montage */
  s_v(xs, yt, yb, g->wire), s_h(xs, 46, yt, g->wire), s_h(74, xl, yt, g->wire);
  s_h(xs, xl, yb, g->wire), s_v(xl, yt, yb, g->wire);
  s_source(xs, 146, g->part);
  s_arrow(14, 162, 14, 130, g->volt);
  s_label(10, 150, "E", g->volt, 2, 0);
  if (on) { /* K ferme */
    s_circle(48, yt, 2, 0, g->part), s_circle(72, yt, 2, 0, g->part);
    s_h(50, 70, yt - 1, g->part);
  } else {
    s_switch(48, 72, yt, g->part);
  }
  s_label(60, yt - 14, "K", g->part, 1, 0);
  /* diode de roue libre D (cathode en haut) */
  s_dot(xd, yt, g->wire), s_dot(xd, yb, g->wire);
  s_v(xd, yt, yb, g->wire);
  for (int k = 0; k < 9; k++) s_box(xd - 8 + k, 140 + 8 - k, 17 - 2 * k, 1, g->part); /* triangle vers le haut */
  s_box(xd - 8, 138, 17, 2, g->part);
  s_label(xd - 12, 150, "D", g->part, 2, 0);
  /* charge : L et R */
  s_coil(xl, 106, g->part);
  s_label(xl - 8, 126, "L", g->part, 2, 0);
  s_res(xl, 168, 1, 24, g->part);
  s_label(xl - 10, 172, "R", g->part, 2, 0);
  s_arrow(164, 186, 164, 106, g->volt);
  s_label(168, 150, "u", g->volt, 0, 0);
  s_head(124, yt, 0, g->amp);
  s_label(116, yt - 6, s_has("Is") ? "i = I" : "i", g->amp, 1, 0);
  /* le courant : par E et K quand K est ferme, par la diode quand K est ouvert */
  static const short p_on[] = {32, 96, 146, 96, 146, 196, 32, 196, 32, 96};
  static const short p_off[] = {96, 96, 146, 96, 146, 196, 96, 196, 96, 96};
  s_flow(on ? p_on : p_off, 5, 40, 16, g->amp);
  s_label(4, 214, on ? "K fermé : E alimente la charge" : "K ouvert : i passe par la diode D", g->dim, 0, 0);
  /* --- u(t) */
  s_box(x0, ue - 10, 1, uy - ue + 11, g->dim), s_head(x0, ue - 14, 2, g->dim);
  s_box(x0, uy, 100, 1, g->dim);
  s_label(x0 + 5, ue - 4, "u", g->volt, 0, 0);
  s_label(x0 - 4, ue + 4, "E", g->volt, 2, 0);
  for (int p = 0; p < 2; p++) {
    int a = x0 + p * per;
    s_h(a, a + ton, ue, g->volt), s_v(a + ton, ue, uy, g->volt);
    s_h(a + ton, a + per, uy - 1, g->volt), s_v(a + per, ue, uy, g->volt);
  }
  int ym = uy - s_round(0.6f * (float)(uy - ue)); /* valeur moyenne alpha E */
  s_hdash(x0 + 2, x0 + 2 * per, ym, g->curve);
  s_label(x0 + 2 * per + 4, ym + 4, "<u>", g->curve, 0, 0);
  s_box(x0 + 1, uy + 6, ton - 1, 1, g->dim);
  s_head(x0 + 1, uy + 6, 1, g->dim), s_head(x0 + ton - 1, uy + 6, 0, g->dim);
  s_label(x0 + ton / 2 + 4, uy + 21, s_has("Ton") ? "Ton" : "alpha T", g->dim, 1, 0);
  if (s_has("U")) { /* valeur efficace : U = rac(alpha) x E */
    int yu = uy - s_round(0.7746f * (float)(uy - ue));
    s_hdash(x0 + 2, x0 + 2 * per, yu, g->volt);
    s_label(x0 + 2 * per + 4, yu - 1, "U", g->volt, 0, 0);
  }
  if (s_has("Ton")) s_note(232, 80, "Ton = alpha x T");
  else if (s_has("f") || s_has("T")) s_note(232, 80, "T = 1 / f");
  if (s_has("Is")) { /* courant de la source : il ne passe que quand K est ferme */
    s_head(xs, 116, 2, g->amp), s_label(xs + 6, 122, "is", g->amp, 0, 0);
    s_note(232, 80, "<is> = alpha x I");
  }
  /* --- i(t) : monte quand K est ferme, descend quand la diode conduit */
  s_box(x0, iy1 - 10, 1, 50, g->dim), s_box(x0, 206, 100, 1, g->dim);
  s_label(x0 + 5, iy1 - 4, "i", g->amp, 0, 0);
  for (int p = 0; p < 2; p++) {
    int a = x0 + p * per;
    s_line(a, iy0, a + ton, iy1, 2, g->amp);
    s_line(a + ton, iy1, a + per, iy0, 2, g->amp);
  }
  s_arrow(x0 + 2 * per + 8, iy1 + 14, x0 + 2 * per + 8, iy1, g->dim);
  s_arrow(x0 + 2 * per + 8, iy0 - 14, x0 + 2 * per + 8, iy0, g->dim);
  s_label(x0 + 2 * per + 10, (iy0 + iy1) / 2 + 4, "dI", g->dim, 0, 0);
  /* --- le curseur du temps */
  int xc = x0 + cur;
  for (int y = ue - 1; y <= uy; y += 4) s_box(xc, y, 1, 2, g->wire); /* le curseur, dans chaque graphe (sans couper les noms) */
  for (int y = iy1 - 2; y <= 206; y += 4) s_box(xc, y, 1, 2, g->wire);
  int ph = cur % per, yi = ph < ton ? iy0 - (iy0 - iy1) * ph / ton : iy1 + (iy0 - iy1) * (ph - ton) / (per - ton);
  s_dot(xc, on ? ue : uy, g->volt);
  s_dot(xc, yi, g->amp);
}

/* ================================================================ serie 1 : alternatif et puissances */

/* ---------------------------------------------------------------- Fresnel RLC serie */
static void sch_fresnel_rlc(void) {
  const sch_ctx_t *g = sg;
  uint32_t t = g->t % 7000u;
  const int ox = 24, oy = 168, ur = 84, ul = 96, uc = 52;
  float k[5];
  for (int i = 0; i < 5; i++) { /* I, UR, UL, UC, U : un vecteur toutes les 0,8 s */
    int a = 800 * i;
    k[i] = t < (uint32_t)a ? 0.0f : t < (uint32_t)(a + 800) ? (float)((int)t - a) / 800.0f : 1.0f;
  }
  s_hdash(ox, ox + 124, oy, g->faint);
  if (k[0] > 0.0f) s_vec(ox, oy + 10, ox + s_round(46.0f * k[0]), oy + 10, g->amp);
  if (k[0] >= 1.0f) s_label(ox + 50, oy + 14, "I", g->amp, 0, 0);
  if (k[1] > 0.0f) s_vec(ox, oy, ox + s_round((float)ur * k[1]), oy, g->volt);
  if (k[1] >= 1.0f) s_label(ox + ur - 14, oy - 6, "UR", g->volt, 1, 0);
  if (k[2] > 0.0f) s_vec(ox + ur, oy, ox + ur, oy - s_round((float)ul * k[2]), g->part);
  if (k[2] >= 1.0f) s_label(ox + ur - 5, oy - 64, "UL", g->part, 2, 0);
  /* UC part du bout de UL (decale de 10 pixels pour rester visible) */
  if (k[3] > 0.0f) {
    s_hdash(ox + ur, ox + ur + 10, oy - ul, g->dim);
    s_vec(ox + ur + 10, oy - ul, ox + ur + 10, oy - ul + s_round((float)uc * k[3]), g->amp);
  }
  if (k[3] >= 1.0f) s_label(ox + ur + 16, oy - ul + 30, "UC", g->amp, 0, 0);
  if (k[4] > 0.0f) {
    int dy = ul - uc;
    s_hdash(ox + ur, ox + ur + 10, oy - dy, g->dim);
    s_vec(ox, oy, ox + s_round((float)ur * k[4]), oy - s_round((float)dy * k[4]), g->curve);
    s_arc(ox, oy, 36, 0.0f, 0.4826f * k[4], g->curve); /* atan(44 / 84) */
  }
  if (k[4] >= 1.0f) {
    s_label(ox + 34, oy - 26, "U", g->curve, 2, 0);
    s_label(ox + 42, oy - 7, "phi", g->curve, 0, 0);
    s_label(4, 82, "X = UL - UC", g->dim, 0, 0);
  }
  s_note(4, 198, "X = L w - 1 / (C w)");
  s_note(4, 211, s_has("phi") ? "tan(phi) = X / R" : "Z = U / I = rac(R² + X²)");
  s_ui(-0.4826f, t, "u en avance si L w > 1/(C w)");
  s_note(262, 82, "w = 2 pi f");
}

/* ---------------------------------------------------------------- dephasage et retard */
static void sch_dephasage(void) {
  const sch_ctx_t *g = sg;
  const int x0 = 24, cy = 136, per = 150, a1 = 50, a2 = 38, d = 25; /* d = T / 6 : phi = 60 degres */
  s_box(x0, cy - a1 - 12, 1, 2 * a1 + 24, g->dim), s_head(x0, cy - a1 - 16, 2, g->dim);
  s_box(x0, cy, 276, 1, g->dim), s_head(x0 + 280, cy, 0, g->dim);
  s_label(x0 + 276, cy + 13, "t", g->dim, 0, 0);
  int p1 = cy, p2 = cy + s_round((float)a2 * 0.8660254f);
  for (int i = 1; i <= 276; i++) {
    float a = 2.0f * S_PI * (float)i / (float)per;
    int y1 = cy - s_round((float)a1 * s_sin(a)), y2 = cy - s_round((float)a2 * s_sin(a - 2.0f * S_PI / 6.0f));
    s_line(x0 + i - 1, p1, x0 + i, y1, 2, g->curve);
    s_line(x0 + i - 1, p2, x0 + i, y2, 2, g->volt);
    p1 = y1, p2 = y2;
  }
  s_label(x0 + 6, cy - a1 - 6, "u1", g->curve, 0, 0);
  s_label(x0 + 26, cy - a1 - 6, "u2", g->volt, 0, 0);
  /* T entre deux maximums de u1, d entre le maximum de u1 et celui de u2 */
  int m1 = x0 + per / 4, m2 = m1 + per;
  s_vdash(m1, cy - a1, cy + a1 + 8, g->dim), s_vdash(m2, cy - a1, cy + a1 + 8, g->dim);
  s_cote(m1, m2, cy + a1 + 16, "T", g->dim);
  s_vdash(m1 + d, cy - a2, cy - 2, g->volt);
  s_cote(m1, m1 + d, cy - a1 - 6, 0, g->amp);
  s_label(m1 + d + 4, cy - a1 - 2, "d", g->amp, 0, 0);
  s_label(160, 216, s_has("cos") ? "phi = 360 x d / T   puis cos phi" : "phi = 360 x d / T   (u2 en retard sur u1)", g->dim, 1, 0);
}

/* ---------------------------------------------------------------- resonance d'un RLC serie */
static void sch_resonance(void) {
  const sch_ctx_t *g = sg;
  const int x0 = 30, y0 = 196, w = 270, h = 110, xf0 = x0 + 90; /* f0 a 90 pixels, f jusqu'a 3 f0 */
  s_box(x0, y0 - h - 18, 1, h + 18, g->dim), s_head(x0, y0 - h - 22, 2, g->dim);
  s_box(x0, y0, w, 1, g->dim), s_head(x0 + w + 4, y0, 0, g->dim);
  s_label(x0 + 6, y0 - h - 12, "I", g->curve, 0, 0);
  s_label(x0 + w, y0 + 13, "f", g->dim, 0, 0);
  /* deux facteurs de qualite : Q0 = 4 (pointu) et Q0 = 1,2 (plat) */
  static const float q[2] = {4.0f, 1.2f};
  int fb[2] = {0, 0};
  for (int c = 0; c < 2; c++) {
    int py = y0;
    for (int i = 1; i <= w; i++) {
      float x = (float)i / 90.0f, e = q[c] * (x - 1.0f / x);
      int y = y0 - s_round((float)h / s_sqrt(1.0f + e * e));
      if (i > 1) s_line(x0 + i - 1, py, x0 + i, y, 2, c ? g->dim : g->curve);
      py = y;
    }
  }
  /* f0, I0 = U / R, la bande passante a I0 / rac(2) pour Q0 = 4 : f2 - f1 = f0 / Q0 */
  s_vdash(xf0, y0 - h, y0, g->part);
  s_label(xf0, y0 + 12, "f0", g->part, 1, 0);
  s_hdash(x0 + 2, xf0, y0 - h, g->dim);
  s_label(x0 + 4, y0 - h + 12, "I0 = U / R", g->dim, 0, 0);
  int yb = y0 - s_round((float)h * 0.70710678f);
  /* x - 1/x = +-1/Q0 : x = (rac(1 + 4 Q0^2) +- 1) / (2 Q0) */
  float r = s_sqrt(1.0f + 4.0f * 16.0f);
  fb[0] = x0 + s_round(90.0f * (r - 1.0f) / 8.0f), fb[1] = x0 + s_round(90.0f * (r + 1.0f) / 8.0f);
  s_hdash(fb[0], fb[1], yb, g->volt);
  s_vdash(fb[0], yb, y0, g->volt), s_vdash(fb[1], yb, y0, g->volt);
  s_hdash(x0 + 2, fb[0], yb, g->volt), s_label(x0 + 4, yb - 3, "I0 / rac(2)", g->volt, 0, 0);
  s_label(fb[0] - 2, y0 + 12, "f1", g->volt, 2, 0);
  s_label(fb[1] + 2, y0 + 12, "f2", g->volt, 0, 0);
  s_label(312, y0 - h - 6, "Q0 grand : pointu", g->curve, 2, 0);
  s_label(312, y0 - h + 6, "Q0 petit : plat", g->dim, 2, 0);
  s_label(312, y0 - h + 18, "B = f2 - f1 = f0 / Q0", g->volt, 2, 0);
  s_label(312, y0 - h + 30, s_has("R") ? "Q0 = (1/R) x rac(L / C)" : "f0 = 1 / (2 pi rac(L C))", g->curve, 2, 0);
}

/* ---------------------------------------------------------------- triangle des puissances et relevement */
static void sch_puissances(void) {
  const sch_ctx_t *g = sg;
  uint32_t t = g->t % 7000u;
  const int ox = 28, oy = 196, p = 200, q = 116, q2 = 40;
  /* 0 a 3 s : P, Q, S ; 3 a 4,5 s : on ajoute les condensateurs, Q diminue ; puis on garde */
  float k = t < 3000 ? 0.0f : t < 4500 ? (float)(t - 3000) / 1500.0f : 1.0f;
  if (!s_has("Qc")) k = 0.0f; /* le relevement du cos phi : seulement sur les fiches des condensateurs */
  int qn = q - s_round((float)(q - q2) * k);
  s_vec(ox, oy, ox + p, oy, g->volt);
  s_label(ox + p / 2, oy + 13, "P (W)", g->volt, 1, 0);
  s_vec(ox + p, oy, ox + p, oy - q, k > 0.0f ? g->faint : g->part);
  s_vec(ox, oy, ox + p, oy - q, k > 0.0f ? g->faint : g->curve);
  s_arc(ox, oy, 44, 0.0f, 0.5254f, k > 0.0f ? g->faint : g->curve); /* atan(116 / 200) */
  if (k == 0.0f) {
    s_label(ox + p + 6, oy - q / 2, "Q (var)", g->part, 0, 0);
    s_label(ox + p / 2 - 8, oy - q / 2 - 10, "S (VA)", g->curve, 2, 0);
    s_label(ox + 50, oy - 10, "phi", g->curve, 0, 0);
    s_label(6, 78, s_has("fp") ? "fp = P / S  (= cos phi en sinus)" : s_has("D") ? "S² = P² + Q² + D²  (D : déformant)"
                                                                         : "cos phi = P / S       S² = P² + Q²", g->dim, 0, 0);
  } else {
    /* les condensateurs fournissent Qc : Q devient Q', S devient S', phi devient phi' */
    s_vec(ox + p + 12, oy - q, ox + p + 12, oy - qn, g->amp);
    s_label(ox + p + 18, oy - q + 20, "Qc", g->amp, 0, 0);
    s_vec(ox + p, oy, ox + p, oy - qn, g->part);
    s_vec(ox, oy, ox + p, oy - qn, g->curve);
    float a = 0.5254f - (0.5254f - 0.1974f) * k; /* atan(40 / 200) = 0,1974 */
    s_arc(ox, oy, 56, 0.0f, a, g->curve);
    if (k >= 1.0f) {
      s_label(ox + p - 6, oy - 14, "Q'", g->part, 2, 0);
      s_label(ox + p / 2, oy - q2 / 2 - 10, "S'", g->curve, 1, 0);
      s_label(ox + 90, oy - 6, "phi'", g->curve, 0, 0);
      s_label(6, 78, "Qc = P (tan phi - tan phi')", g->amp, 0, 0);
    }
  }
  if (s_has("U") && s_has("I")) { /* fiches P, Q, S : avec la tension et le courant */
    s_note(6, 94, s_has("~rac(3)") ? "S = rac(3) x U x I" : "S = U x I");
    s_note(6, 108, "P = S cos phi   Q = S sin phi");
  }
  if (s_has("C")) s_note(6, 94, "Qc = 3 x C x w x U²   (w = 2 pi f)");
  if (s_has("cos'")) s_note(6, 94, "cos' = cos phi' visé");
}

/* ---------------------------------------------------------------- triphase : V, U et la rotation */
static void sch_tri(void) {
  const sch_ctx_t *g = sg;
  const int cx = 78, cy = 132, r = 48;
  float th = 2.0f * S_PI * (float)(g->t % 8000u) / 8000.0f; /* un tour en 8 s */
  int vx[3], vy[3];
  static const char *const vn[3] = {"V1", "V2", "V3"};
  for (int i = 0; i < 3; i++) {
    float a = th + S_PI / 2.0f - 2.0f * S_PI / 3.0f * (float)i;
    vx[i] = cx + s_round((float)r * s_cos(a)), vy[i] = cy - s_round((float)r * s_sin(a));
  }
  s_circle(cx, cy, r, 0, g->faint);
  for (int i = 0; i < 3; i++) {
    s_vec(cx, cy, vx[i], vy[i], g->volt);
    int lx = cx + (vx[i] - cx) * 21 / 16, ly = cy + (vy[i] - cy) * 21 / 16;
    s_label(lx, ly + 4, vn[i], g->volt, 1, 0);
  }
  /* U12 = V1 - V2 : de la pointe de V2 a celle de V1 */
  s_vec(vx[1], vy[1], vx[0], vy[0], g->curve);
  s_label(cx, 216, "U12 = V1 - V2", g->curve, 1, 0);
  /* a droite : le reseau, une tension simple V et une tension composee U */
  static const int ly[4] = {88, 112, 136, 172};
  static const char *const ln[4] = {"L1", "L2", "L3", "N"};
  for (int i = 0; i < 4; i++) s_h(170, 300, ly[i], g->wire), s_label(304, ly[i] + 4, ln[i], g->dim, 0, 0);
  s_dot(220, ly[0], g->wire), s_dot(220, ly[3], g->wire), s_dot(262, ly[0], g->wire), s_dot(262, ly[1], g->wire);
  s_arrow(220, ly[3] - 2, 220, ly[0] + 2, g->volt), s_label(214, 150, "V", g->volt, 2, 1);
  s_arrow(262, ly[1] - 2, 262, ly[0] + 2, g->curve), s_label(268, 104, "U", g->curve, 0, 1);
  if (s_has("Pu")) { /* moteur : le courant en ligne I */
    s_head(196, ly[0], 0, g->amp), s_label(184, ly[0] - 6, "I", g->amp, 1, 0);
    s_label(236, 196, "Pa = rac(3) U I cos phi", g->curve, 1, 0);
    s_label(236, 210, "Pu = eta x Pa", g->dim, 1, 0);
    return;
  }
  s_label(236, 196, "U = rac(3) x V", g->curve, 1, 0);
  s_label(236, 210, "400 V = rac(3) x 230 V", g->dim, 1, 0);
}

/* ---------------------------------------------------------------- couplage etoile et triangle */
static void s_zbox(int cx, int cy) { s_boxlab(cx, cy, 18, 14, "Z", sg->part); }
static void sch_couplage(void) {
  const sch_ctx_t *g = sg;
  /* etoile : trois branches vers le point neutre */
  const int ex = 74, ey = 146;
  static const short ep[3][2] = {{30, 92}, {118, 92}, {74, 200}};
  static const char *const ln[3] = {"L1", "L2", "L3"};
  for (int i = 0; i < 3; i++) {
    s_line(ep[i][0], ep[i][1], ex, ey, 2, g->wire);
    s_zbox((ep[i][0] + ex) / 2, (ep[i][1] + ey) / 2);
    s_dot(ep[i][0], ep[i][1], g->wire);
  }
  s_label(22, 90, ln[0], g->dim, 2, 0), s_label(126, 90, ln[1], g->dim, 0, 0), s_label(82, 210, ln[2], g->dim, 0, 0);
  s_dot(ex, ey, g->wire);
  int xy = s_has("Xy"); /* demarrage etoile-triangle */
  s_label(74, 76, xy ? "Étoile : Xy" : "Étoile : I = J", g->curve, 1, 0);
  if (xy) s_label(156, 216, "Xy = Xd / 3", g->curve, 1, 0);
  s_label(10, 178, "Z sous V", g->dim, 0, 0);
  /* triangle : une Z entre chaque paire de fils */
  static const short tp[3][2] = {{238, 96}, {190, 184}, {286, 184}};
  for (int i = 0; i < 3; i++) {
    int j = (i + 1) % 3;
    s_line(tp[i][0], tp[i][1], tp[j][0], tp[j][1], 2, g->wire);
  }
  for (int i = 0; i < 3; i++) {
    int j = (i + 1) % 3;
    s_zbox((tp[i][0] + tp[j][0]) / 2, (tp[i][1] + tp[j][1]) / 2);
    s_dot(tp[i][0], tp[i][1], g->wire);
  }
  /* courant en ligne I et courant dans une branche J */
  s_v(238, 82, 96, g->wire), s_head(238, 90, 3, g->amp);
  s_label(244, 90, "I", g->amp, 0, 0);
  s_label(238, 76, xy ? "Triangle : Xd" : "Triangle : I = rac(3) J", g->curve, 1, 0);
  s_vec(205, 150, 218, 127, g->amp);
  s_label(200, 136, "J", g->amp, 2, 0);
  s_label(238, 206, "Z sous U", g->dim, 1, 0);
}

/* ---------------------------------------------------------------- methode des deux wattmetres */
static void sch_2w(void) {
  const sch_ctx_t *g = sg;
  static const int ly[3] = {92, 128, 164};
  static const char *const ln[3] = {"L1", "L2", "L3"};
  for (int i = 0; i < 3; i++) s_h(30, 230, ly[i], g->wire), s_label(24, ly[i] + 4, ln[i], g->dim, 2, 0);
  /* recepteur triphase */
  s_rect(230, 80, 60, 96, g->part);
  s_label(260, 124, "Récep.", g->part, 1, 0), s_label(260, 138, "tri", g->part, 1, 0);
  /* W1 sur L1 et W2 sur L2 ; leurs bornes de tension vont sur L3 */
  for (int i = 0; i < 2; i++) {
    int x = 90 + 60 * i;
    s_boxlab(x, ly[i], 34, 18, i ? "W2" : "W1", g->volt);
    s_vdash(x, ly[i] + 9, ly[2], g->volt);
    s_dot(x, ly[2], g->volt);
  }
  s_head(70, ly[0], 0, g->amp), s_head(130, ly[1], 0, g->amp);
  s_label(6, 196, "P = P1 + P2", g->curve, 0, 0);
  s_label(6, 210, "Q = rac(3) x (P1 - P2)", g->curve, 0, 0);
  s_label(314, 210, "fils de tension sur L3", g->dim, 2, 0);
}

/* ================================================================ serie 2 : magnetisme, transformateur, MCC */

/* demi-cercle : 0 tout, 1 droite, 2 gauche, 3 haut */
static void s_half(int cx, int cy, int r, int side, uint16_t c) {
  for (int k = 0; k < 2; k++, r--) {
    int x = r, y = 0, e = 1 - r;
    while (x >= y) {
      int px[8] = {x, y, -y, -x, -x, -y, y, x}, py[8] = {y, x, x, y, -y, -x, -x, -y};
      for (int i = 0; i < 8; i++)
        if (side == 0 || (side == 1 && px[i] >= 0) || (side == 2 && px[i] <= 0) || (side == 3 && py[i] <= 0))
          s_box(cx + px[i], cy + py[i], 1, 1, c);
      y++;
      if (e < 0) e += 2 * y + 1;
      else x--, e += 2 * (y - x) + 1;
    }
  }
}
/* bobine verticale de 4 spires (y0 a y0 + 32), bosses a gauche (left = 1) ou a droite */
static void s_coilv(int x, int y0, int left, uint16_t c) {
  s_box(x - 1, y0, 2, 33, sg->bg);
  for (int i = 0; i < 4; i++) s_half(x, y0 + 4 + 8 * i, 4, left ? 2 : 1, c);
}
/* bobine horizontale de 4 spires (x0 a x0 + 32), bosses vers le haut */
static void s_coilh(int x0, int y, uint16_t c) {
  s_box(x0, y - 1, 33, 2, sg->bg);
  for (int i = 0; i < 4; i++) s_half(x0 + 4 + 8 * i, y, 4, 3, c);
}

/* ---------------------------------------------------------------- circuit magnetique */
static void sch_mag(void) {
  const sch_ctx_t *g = sg;
  const int x0 = 120, y0 = 72, x1 = 262, y1 = 190, e = 22; /* noyau : cadre exterieur et epaisseur */
  s_box(x0, y0, x1 - x0, y1 - y0, g->faint);
  s_box(x0 + e, y0 + e, x1 - x0 - 2 * e, y1 - y0 - 2 * e, g->bg);
  s_box(x1 - e, 128, e, 6, g->bg); /* entrefer */
  s_label(x1 + 4, 135, "entrefer", g->dim, 0, 0);
  /* bobine de N spires sur la colonne de gauche */
  for (int y = 104; y <= 158; y += 6) s_h(x0 - 6, x0 + e + 6, y, g->part);
  s_h(60, x0 - 6, 104, g->wire), s_h(60, x0 - 6, 158, g->wire);
  s_v(60, 104, 158, g->wire);
  s_source(60, 131, g->part);
  s_head(96, 104, 0, g->amp);
  s_label(92, 98, "I", g->amp, 1, 0);
  s_label(x0 - 10, 176, "N spires", g->part, 2, 0);
  /* section S et longueur moyenne l */
  s_cote(x0, x0 + e, y0 - 4, 0, g->dim);
  s_label(x0 + e + 4, y0 + 2, "S", g->dim, 0, 0);
  /* le flux Phi tourne dans le noyau (sens horaire, regle du tire-bouchon) */
  static const short path[] = {131, 83, 251, 83, 251, 179, 131, 179, 131, 83};
  s_flow(path, 5, 30, 14, g->curve);
  s_label(191, 112, "Phi", g->curve, 1, 0);
  s_label(191, 128, "l : ligne", g->dim, 1, 0);
  s_label(191, 140, "moyenne", g->dim, 1, 0);
  if (s_has("f")) s_label(44, 135, "U, f", g->volt, 2, 0);
  s_label(6, 214, s_has("mur") ? "R = l / (mu0 x mur x S)     N I = R x Phi"
                  : s_has("dPhi") ? "e = N x dPhi / dt   (Phi varie)"
                  : s_has("Rm") ? "L = N² / R     N I = R x Phi"
                  : s_has("f") ? "U = 4,44 x N x f x B x S"
                  : "N I = R x Phi     B = Phi / S     H = N I / l", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- transformateur parfait */
static void sch_trparfait(void) {
  const sch_ctx_t *g = sg;
  const int yt = 96, yb = 188;
  /* le courant d'abord : les composants et les noms passent par-dessus */
  static const short p1[] = {44, 96, 128, 96, 128, 188, 44, 188, 44, 96};
  static const short p2[] = {170, 96, 270, 96, 270, 188, 170, 188, 170, 96};
  s_flow(p1, 5, 30, 16, g->amp), s_flow(p2, 5, 30, 16, g->amp);
  /* primaire */
  s_h(44, 128, yt, g->wire), s_h(44, 128, yb, g->wire);
  s_v(128, yt, 126, g->wire), s_v(128, 158, yb, g->wire);
  s_coilv(128, 126, 0, g->part);
  s_v(44, yt, yb, g->wire), s_source(44, 142, g->part);
  s_arrow(24, 160, 24, 124, g->volt), s_label(20, 146, "U1", g->volt, 2, 0);
  s_head(90, yt, 0, g->amp), s_label(90, yt - 6, "I1", g->amp, 1, 0);
  s_label(116, 146, "N1", g->part, 2, 0);
  /* noyau */
  s_box(146, 112, 2, 60, g->dim), s_box(152, 112, 2, 60, g->dim);
  /* secondaire et charge */
  s_coilv(170, 126, 1, g->part);
  s_v(170, yt, 126, g->wire), s_v(170, 158, yb, g->wire);
  s_h(170, 270, yt, g->wire), s_h(170, 270, yb, g->wire);
  s_v(270, yt, 124, g->wire), s_v(270, 160, yb, g->wire);
  s_boxlab(270, 142, 22, 36, "Z", g->part);
  s_arrow(240, 170, 240, 114, g->volt), s_label(234, 146, s_alt("U2", "U20"), g->volt, 2, 0);
  s_head(212, yt, 0, g->amp), s_label(212, yt - 6, s_has("I2n") ? "I2n" : s_alt("I2", "In"), g->amp, 1, 0);
  s_label(182, 146, "N2", g->part, 0, 0);
  s_label(6, 78, s_has("~rac(3) x N2") ? "Dy : m = rac(3) x N2 / N1 (U2 / U1 composées)" : "m = U2 / U1 = N2 / N1", g->curve, 0, 0);
  s_label(6, 210, s_has("I2n") ? "Sn = U20 x I2n   (valeurs nominales)"
                  : s_has("In") ? "Sn = rac(3) x U20 x In   (tri)"
                  : "I1 = m x I2      S = U1 I1 = U2 I2", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- transformateur reel : schema equivalent */
static void sch_treq(void) {
  const sch_ctx_t *g = sg;
  const int yt = 100, yb = 184;
  s_h(16, 130, yt, g->wire), s_h(16, 130, yb, g->wire);
  s_dot(16, yt, g->wire), s_dot(16, yb, g->wire);
  s_arrow(10, 174, 10, 110, g->volt), s_label(14, 146, "U1", g->volt, 0, 0);
  /* branche des pertes fer (Rf) et magnetisante (Xm) */
  s_dot(52, yt, g->wire), s_dot(52, yb, g->wire), s_v(52, yt, yb, g->wire);
  s_res(52, 142, 1, 30, g->part), s_label(62, 146, "Rf", g->part, 0, 0);
  s_dot(92, yt, g->wire), s_dot(92, yb, g->wire), s_v(92, yt, yb, g->wire);
  s_coil(92, 126, g->part), s_label(102, 146, "Xm", g->part, 0, 0);
  /* transformateur parfait m */
  s_v(130, yt, 126, g->wire), s_v(130, 158, yb, g->wire), s_coilv(130, 126, 0, g->part);
  s_box(140, 120, 2, 44, g->dim), s_box(145, 120, 2, 44, g->dim);
  s_v(156, yt, 126, g->wire), s_v(156, 158, yb, g->wire), s_coilv(156, 126, 1, g->part);
  s_label(143, 114, "m", g->part, 1, 0);
  /* impedance ramenee au secondaire : Rs et Xs */
  s_h(156, 290, yt, g->wire), s_h(156, 290, yb, g->wire);
  int tri = s_has("Zt") || s_has("Rt"); /* fiches du transfo triphase : impedance Zt ramenee au secondaire */
  s_res(194, yt, 0, 30, g->part), s_label(194, yt - 11, tri ? "Rt" : "Rs", g->part, 1, 0);
  s_coilh(228, yt, g->part), s_label(244, yt - 11, tri ? "Xt" : "Xs", g->part, 1, 0);
  if (tri || s_has("Zs")) s_cote(184, 262, yt - 26, tri ? "Zt" : "Zs", g->part);
  s_dot(290, yt, g->wire), s_dot(290, yb, g->wire);
  s_arrow(300, 174, 300, 110, g->volt), s_label(296, 146, s_alt("U2", "U20"), g->volt, 2, 0);
  s_head(272, yt, 0, g->amp), s_label(272, yt - 6, s_has("I2cc") ? "I2cc" : s_has("Icc") ? "Icc" : s_alt("I2", "In"), g->amp, 1, 0);
  s_label(72, 200, "essai à vide", g->dim, 1, 0);
  s_label(72, 212, "Rf, Xm, P10 = Pfer", g->dim, 1, 0);
  s_label(230, 200, "essai en court-circuit", g->dim, 1, 0);
  s_label(230, 212, "Rs, Xs, Zs, P1cc = Pj", g->dim, 1, 0);
  s_label(6, 80, s_has("I10") ? "à vide : P10 = U1 x I10 x cos phi10"
                 : s_has("Q10") ? "à vide : Xm = U1² / Q10"
                 : s_has("U1cc") ? "c.-c. : Zs = m x U1cc / I2cc"
                 : s_has("I2cc") ? "c.-c. sous U1cc : P1cc = Rs x I2cc²"
                 : s_has("ucc") && s_has("Icc") ? "Icc = In / ucc"
                 : s_has("ucc") ? "Zt = ucc x U20² / Sn"
                 : s_has("Pcu") ? "Rt = Pcu x U20² / Sn²"
                 : s_has("Rf") ? "à vide : Rf = U1² / P10"
                 : s_has("Zs") ? "Xs = rac(Zs² - Rs²)"
                 : "eta = P2 / (P2 + Pfer + Pj)", g->curve, 0, 0);
  if (s_has("Icc")) s_label(230, 146, "en court-circuit", g->amp, 1, 0);
}

/* ---------------------------------------------------------------- diagramme de Kapp */
static void sch_kapp(void) {
  const sch_ctx_t *g = sg;
  uint32_t t = g->t % 6500u;
  const int ox = 20, oy = 168, v2 = 190;
  /* V2 ; I2 en retard de phi2 = 30 degres ; Rs I2 parallele a I2 ; Xs I2 en avance de 90 degres sur I2 */
  int ax = ox + v2, ay = oy, bx = ax + 26, by = ay + 15, cx = bx + 30, cy = by - 52;
  float k[5];
  for (int i = 0; i < 5; i++) {
    int a = 800 * i;
    k[i] = t < (uint32_t)a ? 0.0f : t < (uint32_t)(a + 800) ? (float)((int)t - a) / 800.0f : 1.0f;
  }
  if (k[0] > 0.0f) s_vec(ox, oy, ox + s_round((float)v2 * k[0]), oy, g->volt);
  if (k[0] >= 1.0f) s_label(ox + 120, oy + 14, "V2", g->volt, 1, 0);
  if (k[1] > 0.0f) s_vec(ox, oy, ox + s_round(69.0f * k[1]), oy + s_round(40.0f * k[1]), g->amp);
  if (k[1] >= 1.0f) s_label(ox + 76, oy + 44, "I2", g->amp, 0, 0), s_arc(ox, oy, 40, -0.5236f, 0.0f, g->amp),
                    s_label(ox + 46, oy + 14, "phi2", g->amp, 0, 0);
  if (k[2] > 0.0f) s_vec(ax, ay, ax + s_round(26.0f * k[2]), ay + s_round(15.0f * k[2]), g->part);
  if (k[2] >= 1.0f) s_label(ax - 2, ay + 22, "Rs I2", g->part, 2, 0);
  if (k[3] > 0.0f) s_vec(bx, by, bx + s_round(30.0f * k[3]), by - s_round(52.0f * k[3]), g->part);
  if (k[3] >= 1.0f) s_label(bx + 34, by - 38, "Xs I2", g->part, 0, 0);
  if (k[4] > 0.0f) s_vec(ox, oy, ox + s_round((float)(cx - ox) * k[4]), oy + s_round((float)(cy - oy) * k[4]), g->curve);
  if (k[4] >= 1.0f) {
    s_label(140, 138, "V20", g->curve, 1, 0);
    /* V20 ramene sur l'axe de V2 : la chute de tension dU2 */
    s_arc(ox, oy, 249, 0.0f, 0.1494f, g->dim);
    s_cote(ax, ox + 249, oy - 8, 0, g->curve);
    s_label(ox + 253, oy - 4, "dU2", g->curve, 0, 0);
    s_label(6, 80, "dU2 = I2 (Rs cos phi2 + Xs sin phi2)", g->curve, 0, 0);
  }
}

/* ---------------------------------------------------------------- machine a courant continu */
/* gen = 0 : moteur (U = E + R I) ; gen = 1 : generatrice (U = E - R I) */
static void sch_mcc(int gen) {
  const sch_ctx_t *g = sg;
  const int yt = 100, yb = 184, xm = 150;
  s_h(24, xm, yt, g->wire), s_h(24, xm, yb, g->wire);
  s_v(xm, yt, 122, g->wire), s_v(xm, 162, yb, g->wire);
  s_dot(24, yt, g->wire), s_dot(24, yb, g->wire);
  s_arrow(14, 174, 14, 110, g->volt), s_label(10, 146, "U", g->volt, 2, 0);
  static const short pm[] = {24, 100, 150, 100, 150, 184, 24, 184, 24, 100};
  static const short pg[] = {24, 100, 24, 184, 150, 184, 150, 100, 24, 100};
  s_flow(gen ? pg : pm, 5, 40, 16, g->amp);
  s_res(80, yt, 0, 34, g->part), s_label(80, yt - 11, "R", g->part, 1, 0);
  /* l'induit : un cercle et un trait qui tourne */
  for (int r = 18; r > 0; r--) s_circle(xm, 142, r, 0, g->bg);
  s_circle(xm, 142, 20, 0, g->part);
  float th = 2.0f * S_PI * (float)(g->t % 1500u) / 1500.0f;
  int dx = s_round(15.0f * s_cos(th)), dy = s_round(15.0f * s_sin(th));
  s_line(xm - dx, 142 + dy, xm + dx, 142 - dy, 2, g->dim);
  s_label(xm - 24, 162, gen ? "G" : "M", g->part, 2, 0);
  if (s_has("Tem")) s_label(xm - 24, 126, "Tem", g->curve, 2, 0);
  s_arrow(xm + 30, 164, xm + 30, 120, g->volt), s_label(xm + 35, 146, "E", g->volt, 0, 0);
  s_head(gen ? 46 : 52, yt, gen ? 1 : 0, g->amp), s_label(50, yt - 6, "I", g->amp, 1, 0);
  s_label(80, 214, gen ? "U = E - R x I" : "U = E + R x I", g->curve, 1, 0);
  s_label(80, 80, s_has("w0") ? "w0 = U / kPhi  (à vide)"
                  : s_has("Id") ? "Id = U / R  (démarrage, E = 0)"
                  : s_has("Tem") && s_has("kPhi") ? "Tem = kPhi x I"
                  : s_has("Tem") && s_has("k") ? "Tem = k x I²  (série)"
                  : "E = kPhi x w", g->dim, 1, 0);
  /* bilan des puissances */
  const int bx = 262;
  const char *mot[3] = {"Pa = U x I", s_has("Tp") ? "Pem = Tem x w" : "Pem = E x I", "Pu = Tu x w"};
  static const char *const gen_[3] = {"Pa = T x w", "Pem = E x I", "Pu = U x I"};
  static const char *const lo_m[2] = {"R I²", "Pc"}, *const lo_g[2] = {"Pc", "R I²"};
  for (int i = 0; i < 3; i++) s_label(bx, 88 + 46 * i, gen ? gen_[i] : mot[i], g->curve, 1, 0);
  for (int i = 0; i < 2; i++) {
    int y = 96 + 46 * i;
    s_v(bx - 30, y, y + 26, g->curve), s_head(bx - 30, y + 30, 3, g->curve);
    s_h(bx - 30, bx + 8, y + 13, g->amp), s_head(bx + 12, y + 13, 0, g->amp);
    s_label(bx + 18, y + 17, gen ? lo_g[i] : lo_m[i], g->amp, 0, 0);
  }
  s_label(bx, 214, s_has("Tp") ? "Tu = Tem - Tp" : "eta = Pu / Pa", g->dim, 1, 0);
}

/* ================================================================ serie 3 : redresseurs, gradateurs, onduleurs */

/* x ramene dans [0, m[ */
static float s_mod(float x, float m) {
  int n = (int)(x / m);
  x -= (float)n * m;
  return x < 0.0f ? x + m : x;
}
/* une forme d'onde : convertisseur (kind), nombre de pulsations p, textes de l'icone */
enum { W_DIODES, W_CMD, W_MIXTE, W_THY, W_P1, W_GRAD, W_TRAIN, W_OND, W_MLI };
typedef struct {
  const char *src, *conv, *load, *txt;
  uint8_t kind, p;
} wave_t;
/* tension de sortie normalisee (amplitude 1) a l'angle th, pour un angle de retard al */
static float w_u(const wave_t *w, float th, float al) {
  const float T = 2.0f * S_PI;
  int p = w->p;
  switch (w->kind) {
  case W_DIODES:
  case W_CMD: { /* la tension la plus grande conduit ; commande : la meme, retardee de alpha */
    float ref = w->kind == W_CMD ? th - al : th, best = -2.0f;
    int kb = 0;
    for (int k = 0; k < p; k++) {
      float v = s_sin(ref - T * (float)k / (float)p);
      if (v > best) best = v, kb = k;
    }
    return s_sin(th - T * (float)kb / (float)p);
  }
  case W_MIXTE: { float v = s_sin(th); return s_mod(th, S_PI) >= al ? (v < 0.0f ? -v : v) : 0.0f; }
  case W_THY: { float m = s_mod(th, T); return m >= al && m < S_PI ? s_sin(th) : 0.0f; }
  case W_P1: { float v = s_sin(th); return v > 0.0f ? v : 0.0f; }
  case W_GRAD: return s_mod(th, S_PI) >= al ? s_sin(th) : 0.0f;
  case W_TRAIN: return (int)(th / T) % 5 < 3 ? s_sin(th) : 0.0f;
  case W_OND: return s_mod(th, T) < S_PI ? 0.8f : -0.8f;
  default: { /* MLI : la reference sinusoidale comparee a une porteuse triangulaire (8 fois plus rapide) */
    float c = s_mod(th * 8.0f / T, 1.0f), tri = c < 0.5f ? 4.0f * c - 1.0f : 3.0f - 4.0f * c;
    return 0.8f * s_sin(th) > tri ? 0.8f : -0.8f;
  }
  }
}
static void sch_wave(const wave_t *w) {
  const sch_ctx_t *g = sg;
  const float T = 2.0f * S_PI;
  int bip = w->kind >= W_GRAD || w->kind == W_CMD; /* tension qui peut etre negative */
  const int x0 = 20, wd = 272, ay = bip ? 156 : 194, amp = bip ? (w->kind == W_TRAIN ? 40 : 46) : 86;
  int per = w->kind == W_TRAIN ? 56 : w->p == 6 ? 280 : 140;
  int ctrl = w->kind == W_CMD || w->kind == W_MIXTE || w->kind == W_THY || w->kind == W_GRAD;
  /* alpha varie doucement de 30 a 120 degres et revient (un aller-retour en 8 s) */
  float al = ctrl ? (30.0f + 90.0f * (0.5f - 0.5f * s_cos(T * (float)(g->t % 8000u) / 8000.0f))) * S_PI / 180.0f : 0.0f;
  /* icone : source, convertisseur, charge */
  s_h(58, 82, 84, g->wire), s_h(138, 164, 84, g->wire);
  char sb[8]; /* la source avec le nom de sa tension : 1~ V, 3~ U */
  int sn = 0;
  for (const char *q = w->src; *q; q++) sb[sn++] = *q;
  if (w->kind != W_OND && w->kind != W_MLI && !s_has("F") && (s_has("V") || s_has("U"))) sb[sn++] = ' ', sb[sn++] = s_has("V") ? 'V' : 'U';
  sb[sn] = 0;
  const char *ld = s_has("~R x") ? "R E" : w->load;
  s_boxlab(40, 84, 36, 22, sb, g->dim), s_boxlab(110, 84, 56, 22, w->conv, g->part), s_boxlab(180, 84, 32, 22, ld, g->dim);
  if (s_has("Ic")) s_label(70, 79, "I", g->amp, 1, 0), s_label(151, 79, "Ic", g->amp, 1, 0);
  if (ctrl) {
    char t[24] = "alpha = ";
    int a = s_round(al * 180.0f / S_PI), n = 8;
    if (a >= 100) t[n++] = (char)('0' + a / 100);
    t[n++] = (char)('0' + a / 10 % 10), t[n++] = (char)('0' + a % 10), t[n] = 0;
    s_label(206, 88, t, g->amp, 0, 0);
  } else {
    s_label(206, 88, s_has("F") ? "F = U / <u>" : s_has("~R x") ? "<u> = E + R <i>" : s_has("~<i>") ? "<i> = <u> / R"
                    : s_has("Umax") ? "t = (Umax - Umin)" : s_has("Ic") ? "I = rac(2/3) x Ic"
                    : s_has("Pmax") ? "P = Pmax x n / N" : w->txt, g->dim, 0, 0);
  }
  /* axes */
  s_box(x0, ay - amp - 8, 1, bip ? 2 * amp + 16 : amp + 9, g->dim), s_head(x0, ay - amp - 12, 2, g->dim);
  s_box(x0, ay, wd, 1, g->dim), s_head(x0 + wd + 4, ay, 0, g->dim);
  s_label(x0 - 4, ay - amp - 2, "u", g->curve, 2, 0);
  /* les ordonnees des courbes : calculees une fois par image (l'appli dessine l'ecran en plusieurs bandes) */
  static int16_t cy[7][285];
  static const wave_t *cw;
  static uint32_t ct = 0xFFFFFFFFu;
  static float sum, umin, sq;
  int nk = w->kind <= W_CMD ? w->p : 1;
  if (cw != w || ct != g->t) {
    cw = w, ct = g->t, sum = 0.0f, umin = 2.0f, sq = 0.0f;
    for (int i = 0; i <= wd; i++) {
      float th = T * (float)i / (float)per, u = w_u(w, th, al);
      cy[0][i] = (int16_t)(ay - s_round((float)amp * u));
      if (i < per) sum += u, sq += u * u;
      if (i >= per / 2 && u < umin) umin = u;
      for (int k = 0; k < nk; k++) {
        float v = s_sin(th - T * (float)k / (float)nk);
        if (w->kind == W_OND) v *= 1.0186f; /* fondamental : 4/pi x 0,8 */
        if (w->kind == W_MLI) v *= 0.8f;
        cy[1 + k][i] = (int16_t)(ay - s_round((float)amp * v));
      }
    }
  }
  /* en pale : les tensions du reseau (ou la reference de l'onduleur) ; puis la tension de sortie */
  for (int k = 0; k < nk; k++)
    for (int i = 1; i <= wd; i++) s_line(x0 + i - 1, cy[1 + k][i - 1], x0 + i, cy[1 + k][i], 1, w->kind >= W_OND ? g->volt : g->faint);
  for (int i = 1; i <= wd; i++) s_line(x0 + i - 1, cy[0][i - 1], x0 + i, cy[0][i], 2, g->curve);
  if (w->kind <= W_THY || w->kind == W_P1) {
    int ym = ay - s_round((float)amp * sum / (float)per);
    s_hdash(x0 + 2, x0 + wd, ym, g->volt);
    s_label(318, ym + 10, "<u>", g->volt, 2, 0);
  }
  if (s_has("F") || s_has("Us")) { /* valeur efficace de la tension de sortie */
    int ye = ay - s_round((float)amp * s_sqrt(sq / (float)per));
    s_hdash(x0 + 2, x0 + wd, ye, g->amp);
    s_label(318, ye - 3, s_has("Us") ? "Ueff" : "U", g->amp, 2, 0);
  }
  if (s_has("Umax")) {
    s_label(214, 97, "/ <u>", g->dim, 0, 0);
    s_hdash(x0 + 2, x0 + wd, ay - amp, g->dim);
    s_label(x0 + 40, ay - amp - 3, "Umax", g->dim, 1, 1), s_label(x0 + 40, ay - 3, "Umin", g->dim, 1, 1);
  }
  if (s_has("fp")) s_label(x0 + wd, 216, "fp = 0,955 x cos(alpha)", g->curve, 2, 0);
  if (w->kind == W_DIODES) { /* periode de la tension redressee et ondulation */
    float th0 = S_PI / 2.0f - S_PI / (float)w->p + S_PI; /* une commutation, au milieu du dessin */
    int xa = x0 + s_round(th0 / T * (float)per), xb = x0 + s_round((th0 + T / (float)w->p) / T * (float)per);
    s_vdash(xa, ay - amp, ay + 14, g->dim), s_vdash(xb, ay - amp, ay + 14, g->dim);
    s_cote(xa, xb, 210, 0, g->dim);
    s_label(xb + 6, 214, "T / p", g->dim, 0, 0);
    if (umin > 0.05f) s_hdash(x0 + 2, x0 + wd, ay - s_round((float)amp * umin), g->dim);
  }
  if (ctrl) { /* l'angle de retard, compte depuis la commutation naturelle */
    float th0 = w->kind == W_CMD ? S_PI / 2.0f - S_PI / (float)w->p : 0.0f;
    int xa = x0 + s_round((th0 + al) / T * (float)per), xc = x0 + s_round(th0 / T * (float)per);
    s_vdash(xa, ay - amp, ay + (bip ? amp : 0), g->amp);
    if (xa - xc > 6) s_cote(xc, xa, ay - amp - 6, 0, g->amp);
  }
  if (w->kind == W_TRAIN) {
    s_cote(x0, x0 + 3 * per, ay + amp + 14, "n = 3", g->curve);
    s_cote(x0, x0 + 5 * per, ay - amp - 8, "N = 5", g->dim);
  }
  if (w->kind == W_OND) s_label(x0 + wd, ay + amp + 14, "en bleu : le fondamental V1", g->volt, 2, 0);
  if (w->kind == W_MLI) s_label(x0 + wd, ay + amp + 14, s_has("V1") ? "en bleu : V1, le fondamental (r = 0,8)" : "en bleu : la référence (r = 0,8)", g->volt, 2, 0);
}
static const wave_t waves[] = {
    {"1~", "1 diode", "R", "p = 1", W_P1, 1},           {"1~", "PD2", "R", "p = 2 : fu = 2 f", W_DIODES, 2},
    {"3~", "P3", "R", "p = 3 : fu = 3 f", W_DIODES, 3}, {"3~", "PD3", "R", "p = 6 : fu = 6 f", W_DIODES, 6},
    {"1~", "PD2 com.", "R L", "", W_CMD, 2},           {"3~", "P3 com.", "R L", "", W_CMD, 3},
    {"3~", "PD3 com.", "R L", "", W_CMD, 6},           {"1~", "mixte", "R L", "", W_MIXTE, 2},
    {"1~", "1 thyr.", "R", "", W_THY, 1},               {"1~", "gradat.", "R", "", W_GRAD, 1},
    {"1~", "train", "R", "3 périodes sur 5", W_TRAIN, 1}, {"E", "onduleur", "R L", "pleine onde", W_OND, 1},
    {"E", "MLI", "R L", "", W_MLI, 1},
};

/* ================================================================ serie 4 : machines alternatives, harmoniques, IT */

/* compte a rebours en pas : k[i] passe de 0 a 1 entre i x dt et (i + 1) x dt */
static void s_steps(float *k, int n, uint32_t t, int dt) {
  for (int i = 0; i < n; i++) {
    int a = dt * i;
    k[i] = t < (uint32_t)a ? 0.0f : t < (uint32_t)(a + dt) ? (float)((int)t - a) / (float)dt : 1.0f;
  }
}
/* fleche verticale epaisse vers le bas, de y0 a y1 */
static void s_down(int x, int y0, int y1, uint16_t c) {
  s_v(x, y0, y1 - 6, c), s_head(x, y1, 3, c);
}

/* ---------------------------------------------------------------- machine asynchrone : bilan des puissances */
static void sch_mas_bilan(void) {
  const sch_ctx_t *g = sg;
  /* la bande des puissances, de plus en plus fine a chaque perte */
  static const short seg[5][3] = {{10, 60, 36}, {60, 92, 31}, {92, 160, 28}, {160, 230, 24}, {230, 300, 20}};
  const int cy = 116;
  for (int i = 0; i < 5; i++) {
    int h = seg[i][2];
    s_box(seg[i][0], cy - h / 2, seg[i][1] - seg[i][0], h, g->faint);
    s_box(seg[i][0], cy - h / 2, seg[i][1] - seg[i][0], 2, g->curve);
    s_box(seg[i][0], cy + h / 2 - 2, seg[i][1] - seg[i][0], 2, g->curve);
  }
  s_head(306, cy, 0, g->curve);
  static const short pp[] = {10, 116, 300, 116};
  s_flow(pp, 2, 40, 18, g->curve);
  static const char *const pn[4] = {"Pa", "Ptr", "Pm", "Pu"};
  static const short px[4] = {34, 126, 195, 265};
  for (int i = 0; i < 4; i++) s_label(px[i], 92, pn[i], g->curve, 1, 0);
  /* les pertes */
  static const char *const ln[4] = {"PJs", "PFs", "PJr", "Pp"};
  static const short lx[4] = {60, 92, 160, 230};
  for (int i = 0; i < 4; i++) {
    int y0 = cy + seg[i][2] / 2;
    s_down(lx[i], y0, 164, g->amp);
    s_label(lx[i], 178, ln[i], g->amp, 1, 0);
  }
  s_label(6, 82, "stator", g->dim, 0, 0), s_label(160, 82, "entrefer", g->dim, 1, 0), s_label(300, 82, "rotor", g->dim, 2, 0);
  if (s_has("U") && s_has("I")) s_label(6, 200, "Pa = rac(3) x U x I x cos phi", g->dim, 0, 0);
  else if (s_has("R") && s_has("I")) s_label(6, 200, "PJs = 3/2 x R x I²  (R entre 2 bornes)", g->dim, 0, 0);
  else s_label(6, 200, "Ptr = Tem x ws      PJr = g x Ptr", g->dim, 0, 0);
  s_label(6, 214, "Pm = (1 - g) Ptr     eta = Pu / Pa", g->dim, 0, 0);
}

/* ---------------------------------------------------------------- machine asynchrone : couple T(n) */
static void sch_mas_tn(int uf) {
  const sch_ctx_t *g = sg;
  const int x0 = 30, y0 = 192, ns0 = 230, h = 96;
  s_box(x0, y0 - h - 18, 1, h + 18, g->dim), s_head(x0, y0 - h - 22, 2, g->dim);
  s_box(x0, y0, 266, 1, g->dim), s_head(x0 + 270, y0, 0, g->dim);
  s_label(x0 + 6, y0 - h - 12, s_alt("T", "Tu"), g->curve, 0, 0);
  s_label(x0 + 262, y0 + 13, "n", g->dim, 0, 0);
  /* U/f constant : la frequence passe de 50 a 25 Hz et revient, la courbe glisse sans changer de forme */
  float fr = uf == 1 ? 0.75f + 0.25f * s_cos(2.0f * S_PI * (float)(g->t % 8000u) / 8000.0f) : 1.0f;
  int ns = s_round((float)ns0 * fr), tr = 34; /* couple resistant constant */
  int py = 0, xo = 0;
  for (int i = 0; i <= ns; i++) {
    float gg = (float)(ns - i) / (float)ns0, gm = 0.22f; /* glissement (rapporte a ns0 : meme forme a toute frequence) */
    float tm = gg <= 0.0f ? 0.0f : 2.0f / (gg / gm + gm / gg);
    int y = y0 - s_round((float)h * tm);
    if (i) s_line(x0 + i - 1, py, x0 + i, y, 2, g->curve);
    int tri = uf == 2 ? 70 * i * i / (ns0 * ns0) : tr; /* couple resistant (quadratique : pompe, ventilateur) */
    if (!xo && i > ns / 2 && y0 - y <= tri) xo = x0 + i, tr = tri; /* point de fonctionnement */
    py = y;
  }
  if (uf == 2) {
    int pq = y0;
    for (int i = 1; i <= 262; i++) {
      int y = y0 - 70 * i * i / (ns0 * ns0);
      s_line(x0 + i - 1, pq, x0 + i, y, 1, g->amp);
      pq = y;
    }
    s_label(x0 + 150, y0 - 10, "Tr = k n²", g->amp, 1, 0);
  } else {
    s_hdash(x0 + 2, x0 + 262, y0 - 34, g->amp);
    s_label(x0 + 264, y0 - 38, "Tr", g->amp, 2, 0);
  }
  s_vdash(x0 + ns, y0 - h, y0, g->dim);
  s_label(x0 + ns, y0 + 12, "ns", g->dim, 1, 0);
  if (xo) {
    s_dot(xo, y0 - tr, g->amp);
    s_vdash(xo, y0 - tr, y0, g->amp);
    s_label(xo - 2, y0 + 12, "n", g->amp, 2, 0);
    s_cote(xo, x0 + ns, y0 - tr - 14, 0, g->dim);
  }
  s_label(x0 + 40, 80, "Tem (moteur)", g->curve, 0, 0);
  if (uf == 2) {
    s_label(6, 214, s_has("w") ? "P = T x w      w = 2 pi n / 60" : "pompe, ventilateur : T2 = T1 (n2 / n1)²", g->dim, 0, 0);
  } else if (uf) {
    char t[16] = "f = ";
    int f = s_round(50.0f * fr);
    t[4] = (char)('0' + f / 10), t[5] = (char)('0' + f % 10), t[6] = ' ', t[7] = 'H', t[8] = 'z', t[9] = 0;
    s_label(310, 82, t, g->part, 2, 0);
    s_label(6, 214, s_has("U2") ? "U / f constant : U2 / f2 = U1 / f1" : "U / f constant : même couple, ns suit f", g->dim, 0, 0);
  } else if (s_has("Tu")) {
    s_label(6, 214, "Tu = Pu / w      w = 2 pi n / 60", g->dim, 0, 0);
  } else {
    s_label(6, 214, "g = (ns - n) / ns      ns = 60 f / p", g->dim, 0, 0);
  }
}

/* ---------------------------------------------------------------- machine synchrone : Behn-Eschenburg */
static void sch_ms(void) {
  const sch_ctx_t *g = sg;
  /* schema d'une phase : E, Xs, R, V */
  const int yt = 100, yb = 184;
  s_v(20, yt, yb, g->wire), s_h(20, 120, yt, g->wire), s_h(20, 120, yb, g->wire);
  s_source(20, 142, g->part);
  s_label(38, 146, "E", g->part, 0, 0);
  s_coilh(34, yt, g->part), s_label(50, yt - 11, "Xs", g->part, 1, 0);
  s_res(90, yt, 0, 24, g->part), s_label(90, yt - 11, "R", g->part, 1, 0);
  s_dot(120, yt, g->wire), s_dot(120, yb, g->wire);
  s_arrow(126, 176, 126, 108, g->volt), s_label(122, 146, "V", g->volt, 2, 0);
  s_head(110, yt, 0, g->amp);
  /* Fresnel : V, I (retard phi), R I, Xs I, E (delta) */
  float k[5];
  s_steps(k, 5, g->t % 6000u, 700);
  const int ox = 140, oy = 182, ax = 240, ay = 182, bx = 249, by = 187, cx = 284, cy = 126;
  if (k[0] > 0.0f) s_vec(ox, oy, ox + s_round(100.0f * k[0]), oy, g->volt);
  if (k[0] >= 1.0f) s_label(190, oy + 14, "V", g->volt, 1, 0);
  if (k[1] > 0.0f) s_vec(ox, oy, ox + s_round(43.0f * k[1]), oy + s_round(25.0f * k[1]), g->amp);
  if (k[1] >= 1.0f) s_label(ox + 46, oy + 34, "I", g->amp, 0, 0);
  if (k[2] > 0.0f) s_vec(ax, ay, ax + s_round(9.0f * k[2]), ay + s_round(5.0f * k[2]), g->part);
  if (k[3] > 0.0f) s_vec(bx, by, bx + s_round((float)(cx - bx) * k[3]), by + s_round((float)(cy - by) * k[3]), g->part);
  if (k[3] >= 1.0f) s_label(274, 166, "Xs I", g->part, 0, 0), s_label(250, 200, "R I", g->part, 1, 0);
  if (k[4] > 0.0f) s_vec(ox, oy, ox + s_round((float)(cx - ox) * k[4]), oy + s_round((float)(cy - oy) * k[4]), g->curve);
  if (k[4] >= 1.0f) {
    s_label(212, 142, "E", g->curve, 2, 0);
    s_arc(ox, oy, 54, 0.0f, 0.3709f, g->curve); /* delta = atan(56 / 144) */
    s_label(ox + 58, oy - 8, "delta", g->curve, 0, 0);
  }
  s_label(6, 214, "E = V + R I + j Xs I", g->curve, 0, 0);
  s_label(6, 76, s_has("K") ? "E = K x N x f x Phi  (à vide)"
                 : s_has("Icc") ? "court-circuit : Zs = E / Icc"
                 : s_has("Zs") ? "Zs = rac(Xs² + R²)"
                 : s_has("Q") ? "Q = 3 V (E cos delta - V) / Xs"
                 : s_has("P") ? "P = 3 x V x I x cos phi"
                 : s_has("cos") ? "E² = (V cos phi + R I)² + (V sin phi + Xs I)²"
                 : "f = p x n / 60", g->dim, 0, 0);
}

/* ---------------------------------------------------------------- machine synchrone : P(delta) */
static void sch_pdelta(void) {
  const sch_ctx_t *g = sg;
  const int x0 = 30, y0 = 190, w = 250, h = 100; /* delta de 0 a 180 degres sur 250 pixels */
  s_box(x0, y0 - h - 18, 1, h + 18, g->dim), s_head(x0, y0 - h - 22, 2, g->dim);
  s_box(x0, y0, w + 10, 1, g->dim), s_head(x0 + w + 14, y0, 0, g->dim);
  s_label(x0 + 6, y0 - h - 12, "P", g->curve, 0, 0);
  s_label(x0 + w + 10, y0 + 13, "delta", g->dim, 2, 0);
  int py = y0;
  for (int i = 1; i <= w; i++) {
    int y = y0 - s_round((float)h * s_sin(S_PI * (float)i / (float)w));
    s_line(x0 + i - 1, py, x0 + i, y, 2, i <= w / 2 ? g->curve : g->faint);
    py = y;
  }
  s_hdash(x0 + 2, x0 + w / 2, y0 - h, g->dim), s_vdash(x0 + w / 2, y0 - h, y0, g->dim);
  s_label(x0 + w / 2 + 6, y0 - h - 3, "Pmax = 3 E V / X", g->dim, 0, 0);
  s_label(x0 + w / 2, y0 + 12, "90", g->dim, 1, 0);
  /* le point de fonctionnement : la charge varie, delta suit */
  float d = 0.35f + 0.5f * (0.5f - 0.5f * s_cos(2.0f * S_PI * (float)(g->t % 6000u) / 6000.0f)); /* 20 a 49 degres */
  int xd = x0 + s_round((float)w * d / S_PI), yd = y0 - s_round((float)h * s_sin(d));
  s_vdash(xd, yd, y0, g->amp), s_hdash(x0 + 2, xd, yd, g->amp);
  s_dot(xd, yd, g->amp);
  s_label(x0 + 56, 214, "stable : delta < 90", g->curve, 1, 0);
  s_label(x0 + w / 2 + 50, 214, "décrochage", g->dim, 1, 0);
}

/* ---------------------------------------------------------------- harmoniques */
static void sch_harmo(void) {
  const sch_ctx_t *g = sg;
  const int x0 = 16, cy = 140, per = 150, a = 44;
  s_box(x0, cy - 56, 1, 112, g->dim), s_box(x0, cy, 170, 1, g->dim), s_head(x0 + 174, cy, 0, g->dim);
  int p1 = cy, p2 = cy;
  for (int i = 1; i <= 168; i++) {
    float th = 2.0f * S_PI * (float)i / (float)per;
    float v = s_sin(th) + 0.3f * s_sin(3.0f * th) + 0.18f * s_sin(5.0f * th) + 0.1f * s_sin(7.0f * th);
    int y1 = cy - s_round((float)a * s_sin(th)), y2 = cy - s_round((float)a * v);
    s_line(x0 + i - 1, p1, x0 + i, y1, 1, g->volt);
    s_line(x0 + i - 1, p2, x0 + i, y2, 2, g->curve);
    p1 = y1, p2 = y2;
  }
  s_label(x0 + 6, cy - 50, "i déformé", g->curve, 0, 0);
  s_label(x0 + 6, cy + 54, "en bleu : le fondamental I1", g->volt, 0, 0);
  /* le spectre */
  const int bx = 212, by = 190;
  static const char *const rn[5] = {"I1", "I3", "I5", "I7", "I9"};
  static const short bh[5] = {90, 27, 16, 9, 5};
  s_box(bx - 6, by, 106, 1, g->dim);
  for (int i = 0; i < 5; i++) {
    s_box(bx + 20 * i, by - bh[i], 14, bh[i], i ? g->amp : g->volt);
    s_label(bx + 20 * i + 7, by + 12, rn[i], g->dim, 1, 0);
  }
  s_label(bx + 48, 84, "spectre de i", g->dim, 1, 0);
  s_label(bx + 48, by + 26, "rang", g->dim, 1, 0);
  s_label(6, 216, s_has("Irms") ? "Irms = I1 x rac(1 + THD²)" : s_has("lam") ? "lambda = cos phi1 / rac(1 + THD²)"
                                                             : "THD = rac(I3² + I5² + ...) / I1", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- IT : deuxieme defaut */
static void sch_it2(void) {
  const sch_ctx_t *g = sg;
  static const int ly[4] = {78, 90, 102, 114};
  static const char *const ln[4] = {"L1", "L2", "L3", "N"};
  s_net(ly, ln, 4, 294);
  s_dot(50, ly[3], g->wire), s_v(50, ly[3], 198, g->wire);
  s_res(50, 150, 1, 22, g->part), s_label(57, 154, "Z", g->part, 0, 0);
  s_earth(50, 198, g->part);
  /* deux recepteurs, masses reliees par le PE */
  static const short mx[2] = {150, 236};
  for (int i = 0; i < 2; i++) {
    int x = mx[i];
    s_box(x, 140, 52, 2, g->part), s_box(x, 170, 52, 2, g->part), s_box(x, 140, 2, 32, g->part), s_box(x + 50, 140, 2, 32, g->part);
    s_label(x + 30, 160, "masse", g->dim, 1, 0);
    s_v(x + 42, 172, 192, g->wire);
  }
  s_h(192, 278, 192, g->wire), s_label(235, 205, "PE", g->dim, 1, 0);
  /* defaut 1 : L1 sur la masse A ; defaut 2 : L2 sur la masse B */
  s_dot(160, ly[0], g->wire), s_v(160, ly[0], 146, g->wire), s_v(160, 146, 171, g->amp);
  s_dot(246, ly[1], g->wire), s_v(246, ly[1], 146, g->wire), s_v(246, 146, 171, g->amp);
  s_label(146, 160, "1er", g->amp, 2, 0), s_label(146, 172, "défaut", g->amp, 2, 0);
  s_label(300, 132, "2e défaut", g->amp, 2, 0);
  static const short path[] = {26, 78, 160, 78, 160, 171, 192, 171, 192, 192, 278, 192, 278, 171, 246, 171, 246, 90, 26, 90};
  s_flow(path, 10, 60, 16, g->amp);
  if (s_has("Lmax")) {
    if (s_has("~rac(3)")) s_arrow(70, 89, 70, 79, g->volt), s_label(78, 74, "U0 rac(3)", g->volt, 0, 1);
    else s_arrow(80, 113, 80, 79, g->volt), s_label(80, 128, "U0", g->volt, 1, 0);
    s_hdash(132, 154, 70, g->part), s_hdash(132, 154, 120, g->part), s_vdash(132, 70, 120, g->part), s_vdash(154, 70, 120, g->part);
    s_label(143, 132, "Ia", g->part, 1, 0);
    s_cote(166, 236, 130, "Lmax", g->part);
    s_label(200, ly[0] - 6, "Sph", g->part, 1, 0), s_label(278, 205, "SPE", g->part, 2, 0);
    s_note(70, 214, "m = Sph / SPE   rho = 0,0225 (Cu)");
    return;
  }
  s_label(70, 214, "Id fort, comme en TN :", g->dim, 0, 0);
  s_label(186, 214, "il faut couper.", g->dim, 0, 0);
}

/* ================================================================ serie 5 : asservissement, Bode, circuits de base */

/* exp(x) approche, sans libm : (1 + x / 1024) puissance 1024 */
static float s_exp(float x) {
  if (x < -30.0f) return 0.0f;
  float r = 1.0f + x / 1024.0f;
  for (int i = 0; i < 10; i++) r *= r;
  return r;
}
static float s_atan(float x) { /* erreur < 0,005 rad */
  float a = x < 0.0f ? -x : x, r = a <= 1.0f ? a / (1.0f + 0.28f * a * a) : S_PI / 2.0f - a / (a * a + 0.28f);
  return x < 0.0f ? -r : r;
}
/* trace progressif : fraction de la courbe a dessiner (2,5 s pour tout tracer, puis on garde 2,5 s) */
static float s_trace(void) {
  uint32_t t = sg->t % 5000u;
  return t < 2500u ? (float)t / 2500.0f : 1.0f;
}

/* ---------------------------------------------------------------- boucle d'asservissement */
static void sch_boucle(void) {
  const sch_ctx_t *g = sg;
  const int y = 112, yr = 170;
  s_label(8, y - 8, "E", g->volt, 0, 0);
  s_h(8, 44, y, g->wire), s_head(44, y, 0, g->wire);
  s_circle(56, y, 10, 0, g->part);
  s_label(40, y - 8, "+", g->part, 1, 0), s_label(48, y + 22, "-", g->part, 1, 0);
  s_h(66, 112, y, g->wire), s_head(112, y, 0, g->wire);
  s_label(88, y - 8, "eps", g->amp, 1, 0);
  s_h(204, 290, y, g->wire), s_head(294, y, 0, g->wire);
  s_label(298, y + 4, "S", g->curve, 0, 0);
  s_dot(250, y, g->wire), s_v(250, y, yr, g->wire), s_h(56, 250, yr, g->wire), s_v(56, 124, yr, g->wire);
  s_head(56, 124, 2, g->wire);
  static const short pa[] = {8, 112, 46, 112}, pb[] = {66, 112, 290, 112}, pc[] = {250, 112, 250, 170, 56, 170, 56, 124};
  s_flow(pa, 2, 30, 14, g->volt), s_flow(pb, 2, 30, 14, g->curve), s_flow(pc, 4, 30, 14, g->curve);
  s_boxlab(158, y, 92, 30, "système K", g->part);
  s_boxlab(150, yr, 70, 22, "capteur", g->dim);
  s_label(8, 84, "eps = E - S : l'écart que la boucle corrige", g->dim, 0, 0);
  s_label(8, 200, "Erreur statique : eps = 1 / (1 + K)", g->curve, 0, 0);
  s_label(8, 214, "Gain statique : K = dS / dE", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- reponses indicielles */
/* mode 0 : 1er ordre (tr a 5 %) ; 1 : methode de Broida (28 % et 40 %) ; 2 : 2e ordre avec depassement */
static float s_resp(int mode, float t) { /* t en pixels */
  if (t <= 0.0f) return 0.0f;
  if (mode == 0) return 1.0f - s_exp(-t / 40.0f);
  if (mode == 1) return 1.0f - (40.0f * s_exp(-t / 40.0f) - 14.0f * s_exp(-t / 14.0f)) / 26.0f;
  const float m = 0.3f, wd = 2.0f * S_PI / 90.0f, w0 = wd / 0.9539392f; /* rac(1 - m²) = 0,954 */
  return 1.0f - s_exp(-m * w0 * t) / 0.9539392f * s_sin(wd * t + 1.2661037f); /* acos(0,3) */
}
static void sch_step(int mode) {
  const sch_ctx_t *g = sg;
  const int x0 = 30, y0 = 190, h = mode == 2 ? 76 : 96, w = 268;
  s_box(x0, y0 - 118, 1, 118, g->dim), s_head(x0, y0 - 122, 2, g->dim);
  s_box(x0, y0, w, 1, g->dim), s_head(x0 + w + 4, y0, 0, g->dim);
  s_label(x0 + 6, y0 - 112, "s(t)", g->curve, 0, 0);
  s_label(x0 + w, y0 + 13, "t", g->dim, 0, 0);
  s_hdash(x0 + 2, x0 + w, y0 - h, g->volt);
  s_label(x0 + w, y0 - h - 6, s_has("sinf") ? "sinf : valeur finale" : "valeur finale", g->volt, 2, 0);
  int n = s_round((float)w * s_trace()), py = y0;
  for (int i = 1; i <= n; i++) {
    int y = y0 - s_round((float)h * s_resp(mode, (float)i));
    s_line(x0 + i - 1, py, x0 + i, y, 2, g->curve);
    py = y;
  }
  if (n < w) return; /* les reperes, une fois la courbe tracee */
  if (mode == 0) {
    int y95 = y0 - s_round((float)h * 0.95f), y63 = y0 - s_round((float)h * 0.632f);
    s_hdash(x0 + 2, x0 + 120, y95, g->amp), s_vdash(x0 + 120, y95, y0, g->amp);
    s_label(x0 + 124, y95 + 14, "95 %", g->amp, 0, 0);
    s_label(x0 + 120, y0 + 12, "tr = 3 tau", g->amp, 1, 0);
    s_hdash(x0 + 2, x0 + 40, y63, g->part), s_vdash(x0 + 40, y63, y0, g->part);
    s_label(x0 + 40, y0 + 12, "tau", g->part, 1, 0), s_label(x0 + 44, y63 + 12, "63 %", g->part, 0, 0);
  } else if (mode == 1) {
    int t1 = 0, t2 = 0;
    for (int i = 1; i < w && !t2; i++) {
      float v = s_resp(1, (float)i);
      if (!t1 && v >= 0.28f) t1 = i;
      if (v >= 0.40f) t2 = i;
    }
    int y28 = y0 - s_round((float)h * 0.28f), y40 = y0 - s_round((float)h * 0.40f);
    s_hdash(x0 + 2, x0 + t1, y28, g->amp), s_vdash(x0 + t1, y28, y0, g->amp);
    s_hdash(x0 + 2, x0 + t2, y40, g->part), s_vdash(x0 + t2, y40, y0, g->part);
    s_label(x0 - 3, y28 + 4, "28", g->amp, 2, 0), s_label(x0 - 3, y40 + 4, "40", g->part, 2, 0);
    s_label(x0 + t1 - 2, y0 + 12, "t1", g->amp, 2, 0), s_label(x0 + t2 + 2, y0 + 12, "t2", g->part, 0, 0);
    s_label(x0 + 100, y0 - 40, "tau = 5,5 (t2 - t1)", g->dim, 0, 0);
    s_label(x0 + 100, y0 - 26, "T = 2,8 t1 - 1,8 t2", g->dim, 0, 0);
  } else {
    /* premier maximum a Tp / 2, le suivant a 3 Tp / 2 */
    int xm = x0 + 45, xm2 = x0 + 135, ym = y0 - s_round((float)h * s_resp(2, 45.0f));
    s_hdash(xm, xm + 40, ym, g->amp);
    s_box(xm + 30, ym + 1, 1, y0 - h - ym - 1, g->amp), s_head(xm + 30, ym + 1, 2, g->amp), s_head(xm + 30, y0 - h - 1, 3, g->amp);
    s_label(xm + 36, ym + 12, "D", g->amp, 0, 0);
    s_vdash(xm, ym, y0 + 4, g->part), s_vdash(xm2, y0 - h - 6, y0 + 4, g->part);
    s_cote(xm, xm2, y0 + 10, 0, g->part);
    s_label(xm2 + 6, y0 + 14, "Tp", g->part, 0, 0);
    s_label(x0 + 150, y0 - 30, "D = 100 (ymax - yf) / yf", g->dim, 0, 0);
    if (s_has("R")) s_label(x0 + 140, y0 - 16, "m = (R / 2) x rac(C / L)", g->curve, 0, 0);
    else if (s_has("w0")) s_label(x0 + 140, y0 - 16, "Tp = 2 pi / (w0 rac(1 - m²))", g->curve, 0, 0);
    else if (s_has("m")) s_label(x0 + 140, y0 - 16, "D = 100 exp(-pi m / q)", g->curve, 0, 0),
                         s_label(x0 + 140, y0 - 4, "q = rac(1 - m²)", g->curve, 0, 0);
  }
}

/* ---------------------------------------------------------------- diagramme de Bode d'un passe-bas */
static void sch_bode(void) {
  const sch_ctx_t *g = sg;
  const int x0 = 40, xc = 170, dec = 64, gy = 80, py = 156; /* fc au milieu, 64 pixels par decade */
  s_box(x0, gy - 8, 1, 68, g->dim), s_box(x0, gy, 268, 1, g->dim);
  s_box(x0, py - 4, 1, 60, g->dim), s_box(x0, py, 268, 1, g->dim);
  s_label(x0 - 4, gy + 4, "0", g->dim, 2, 0), s_label(x0 - 4, gy + 50, "-40", g->dim, 2, 0);
  s_label(x0 - 4, py + 4, "0", g->dim, 2, 0), s_label(x0 - 4, py + 52, "-90", g->dim, 2, 0);
  s_label(x0 + 6, gy - 5, "G (dB)", g->curve, 0, 0), s_label(x0 + 6, py + 52, "phi", g->volt, 0, 0);
  /* asymptotes : 0 dB puis -20 dB par decade */
  s_hdash(x0, xc, gy, g->dim);
  s_line(xc, gy, xc + 2 * dec, gy + 48, 1, g->dim);
  s_label(xc + 10, gy + 57, "-20 dB / décade", g->dim, 0, 0);
  int pg = 0, pp = 0;
  for (int i = 0; i <= 266; i++) {
    float r = s_exp((float)(x0 + i - xc) / (float)dec * 2.3025851f); /* f / fc */
    /* G = -10 log(1 + r²) = -10 ln(1 + r²) / ln(10) ; 1,2 pixel par dB */
    float l = 1.0f + r * r, ln = 0.0f;
    while (l > 2.0f) l *= 0.5f, ln += 0.6931472f;
    ln += (l - 1.0f) - (l - 1.0f) * (l - 1.0f) / 2.0f + (l - 1.0f) * (l - 1.0f) * (l - 1.0f) / 3.0f;
    int yg = gy + s_round(1.2f * 10.0f * ln / 2.3025851f), yp = py + s_round(48.0f * s_atan(r) / (S_PI / 2.0f));
    if (yg > gy + 56) yg = gy + 56;
    if (i) s_line(x0 + i - 1, pg, x0 + i, yg, 2, g->curve), s_line(x0 + i - 1, pp, x0 + i, yp, 2, g->volt);
    pg = yg, pp = yp;
  }
  s_vdash(xc, gy, py + 48, g->amp);
  s_label(xc - 4, gy + 15, "-3 dB", g->amp, 2, 0);
  s_label(xc - 4, py + 34, "-45", g->amp, 2, 0);
  s_label(xc, 214, "fc", g->amp, 1, 0);
  s_label(x0 + 266, 214, "f (log)", g->dim, 2, 0);
  s_label(312, 148, s_has("Vs") ? "G = 20 log(Vs / Ve)" : s_has("Ps") ? "G = 10 log(Ps / Pe)"
                  : s_has("L") ? "fc = R / (2 pi L)" : s_has("tau") ? "fc = 1 / (2 pi tau)"
                  : s_has("Mphi") ? "Mphi = 180 + phi" : s_has("~atan") ? "phi = -atan(f / fc)"
                  : s_has("~log(1") ? "G = -10 log(1 + (f / fc)²)" : "fc = 1 / (2 pi R C)", g->dim, 2, 0);
}

/* ---------------------------------------------------------------- circuits de base */
/* une source de tension continue a gauche (x = 24), fils en haut (yt) et en bas (yb) */
static void s_src_left(int yt, int yb, const char *name) {
  const sch_ctx_t *g = sg;
  s_v(24, yt, yb, g->wire), s_source(24, (yt + yb) / 2, g->part);
  s_arrow(8, (yt + yb) / 2 + 16, 8, (yt + yb) / 2 - 16, g->volt);
  s_label(2, (yt + yb) / 2 - 22, name, g->volt, 0, 0);
}
static void sch_diviseur(void) {
  const sch_ctx_t *g = sg;
  const int yt = 84, yb = 200, x = 130;
  s_src_left(yt, yb, "Ue");
  s_h(24, 220, yt, g->wire), s_h(24, 220, yb, g->wire), s_v(x, yt, yb, g->wire);
  s_res(x, 116, 1, 30, g->part), s_label(x + 12, 120, "R1", g->part, 0, 0);
  s_res(x, 168, 1, 30, g->part), s_label(x + 12, 172, "R2", g->part, 0, 0);
  s_dot(x, 142, g->wire), s_h(x, 220, 142, g->wire), s_dot(220, 142, g->wire), s_dot(220, yb, g->wire);
  s_arrow(232, 194, 232, 148, g->volt), s_label(238, 176, "Us", g->volt, 0, 0);
  s_label(312, 100, "Us = Ue R2 / (R1 + R2)", g->curve, 2, 0);
  s_label(312, 214, "(sans charge sur Us)", g->dim, 2, 0);
}
static void sch_parallele(void) {
  const sch_ctx_t *g = sg;
  const int y1 = 110, y2 = 160, xa = 40, xb = 160;
  s_h(16, xa, 135, g->wire), s_h(xb, 184, 135, g->wire);
  s_v(xa, y1, y2, g->wire), s_v(xb, y1, y2, g->wire);
  s_h(xa, xb, y1, g->wire), s_h(xa, xb, y2, g->wire);
  s_res(100, y1, 0, 34, g->part), s_label(100, y1 - 11, "R1", g->part, 1, 0);
  s_res(100, y2, 0, 34, g->part), s_label(100, y2 - 11, "R2", g->part, 1, 0);
  s_dot(xa, 135, g->wire), s_dot(xb, 135, g->wire);
  s_label(200, 140, "=", g->curve, 1, 0);
  s_h(214, 300, 135, g->wire), s_res(257, 135, 0, 34, g->curve), s_label(257, 124, "Req", g->curve, 1, 0);
  s_label(160, 204, "1 / Req = 1 / R1 + 1 / R2", g->curve, 1, 0);
  s_label(160, 216, "Req est plus petite que R1 et que R2", g->dim, 1, 0);
}
/* generateur reel (Thevenin ou pile) et sa caracteristique U(I) */
static void sch_thevenin(int pile) {
  const sch_ctx_t *g = sg;
  const int yt = 96, yb = 192;
  s_src_left(yt, yb, pile ? "E" : "Eth");
  s_h(24, 130, yt, g->wire), s_h(24, 130, yb, g->wire);
  s_res(66, yt, 0, 30, g->part), s_label(66, yt - 11, pile ? "r" : "Rth", g->part, 1, 0);
  s_dot(104, yt, g->wire), s_dot(104, yb, g->wire);
  s_v(130, yt, yb, g->wire), s_res(130, 144, 1, 30, g->dim), s_label(142, 148, "R", g->dim, 0, 0);
  s_arrow(110, 184, 110, 104, g->volt), s_label(114, 128, "U", g->volt, 0, 1);
  s_head(96, yt, 0, g->amp), s_label(92, yt - 6, "I", g->amp, 1, 0);
  /* U(I) : droite qui part de E et descend avec la pente -r */
  const int x0 = 180, y0 = 192;
  s_box(x0, 84, 1, 108, g->dim), s_box(x0, y0, 130, 1, g->dim);
  s_label(x0 + 5, 92, "U", g->volt, 0, 0), s_label(x0 + 126, y0 + 13, "I", g->amp, 2, 0);
  s_line(x0, 104, x0 + 120, y0, 2, g->curve);
  s_label(x0 - 3, 108, pile ? "E" : "Eth", g->curve, 2, 0);
  s_dot(x0 + 50, 104 + 37, g->amp);
  s_hdash(x0 + 2, x0 + 50, 141, g->amp), s_vdash(x0 + 50, 141, y0, g->amp);
  s_label(312, 214, pile ? "U = E - r x I" : "I = Eth / (Rth + R)", g->curve, 2, 0);
}
static void sch_ohm(void) {
  const sch_ctx_t *g = sg;
  const int yt = 96, yb = 192;
  s_src_left(yt, yb, "U");
  s_h(24, 120, yt, g->wire), s_h(24, 120, yb, g->wire), s_v(120, yt, yb, g->wire);
  s_res(120, 144, 1, 34, g->part), s_label(132, 148, "R", g->part, 0, 0);
  s_head(76, yt, 0, g->amp), s_label(76, yt - 6, "I", g->amp, 1, 0);
  static const short p[] = {24, 96, 120, 96, 120, 192, 24, 192, 24, 96};
  s_flow(p, 5, 30, 16, g->amp);
  /* U(I) : une droite qui passe par 0 ; la puissance P = U I = l'aire du rectangle */
  const int x0 = 176, y0 = 192;
  s_box(x0 + 1, 124, 70, y0 - 124, g->faint);
  s_box(x0, 82, 1, 110, g->dim), s_box(x0, y0, 130, 1, g->dim);
  s_label(x0 + 5, 90, "U", g->volt, 0, 0), s_label(x0 + 126, y0 + 13, "I", g->amp, 2, 0);
  s_line(x0, y0, x0 + 116, 80, 2, g->curve);
  s_dot(x0 + 70, 124, g->amp);
  s_label(x0 + 50, 180, "P = U I", g->curve, 1, 0);
  s_label(x0 + 96, 120, "pente R", g->dim, 0, 0);
  s_label(6, 216, "U = R I      P = R I²", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- hacheur elevateur (boost) */
static void sch_boost(void) {
  const sch_ctx_t *g = sg;
  const int yt = 100, yb = 192, xk = 110, xc = 190, xr = 236;
  int on = g->t % 2500u < 1500u; /* alpha = 0,6 */
  s_src_left(yt, yb, "E");
  s_h(24, 48, yt, g->wire), s_coilh(48, yt, g->part), s_h(82, 140, yt, g->wire);
  s_label(64, yt - 11, "L", g->part, 1, 0);
  s_h(24, xr, yb, g->wire);
  /* interrupteur K vers la masse */
  s_dot(xk, yt, g->wire), s_dot(xk, yb, g->wire);
  s_v(xk, yt, 136, g->wire), s_v(xk, 160, yb, g->wire);
  s_circle(xk, 138, 2, 0, g->part), s_circle(xk, 158, 2, 0, g->part);
  if (on) s_v(xk, 140, 156, g->part);
  else s_line(xk, 156, xk - 10, 140, 2, g->part);
  s_label(xk - 14, 152, "K", g->part, 2, 0);
  /* diode D vers la sortie (pointe vers la droite) */
  for (int k = 0; k < 9; k++) s_box(144 + k, yt - 8 + k, 1, 17 - 2 * k, g->part);
  s_box(153, yt - 8, 2, 17, g->part);
  s_label(150, yt - 12, "D", g->part, 1, 0);
  s_h(156, xr, yt, g->wire);
  /* C et R en sortie */
  s_dot(xc, yt, g->wire), s_dot(xc, yb, g->wire), s_v(xc, yt, yb, g->wire), s_cap(xc, 146, g->part);
  s_label(xc - 18, 150, "C", g->part, 2, 0);
  s_v(xr, yt, yb, g->wire), s_res(xr, 146, 1, 30, g->dim), s_label(xr + 10, 150, "R", g->dim, 0, 0);
  s_arrow(262, 184, 262, 108, g->volt), s_label(268, 150, s_alt("Us", "Vs"), g->volt, 0, 0);
  static const short p_on[] = {24, 100, 110, 100, 110, 192, 24, 192, 24, 100};
  static const short p_off[] = {24, 100, 236, 100, 236, 192, 24, 192, 24, 100};
  static const short p_c[] = {190, 100, 236, 100, 236, 192, 190, 192, 190, 100};
  s_flow(on ? p_on : p_off, 5, 40, 16, g->amp);
  if (on) s_flow(p_c, 5, 25, 16, g->volt);
  s_label(6, 214, on ? "K fermé : L stocke, C alimente R" : "K ouvert : L et E alimentent la sortie", g->dim, 0, 0);
  s_label(312, 82, s_has("dI") ? "dI = alpha x E / (L x f)" : s_has("Vs") ? "Vs = E / (1 - alpha)" : "Us = E / (1 - alpha)", g->curve, 2, 0);
}

/* ---------------------------------------------------------------- champ electrique entre deux plaques */
static void sch_champ(void) {
  const sch_ctx_t *g = sg;
  const int xa = 100, xb = 220;
  s_box(xa - 4, 86, 6, 104, g->amp), s_box(xb - 2, 86, 6, 104, g->volt);
  s_label(xa - 1, 82, "+", g->amp, 1, 0), s_label(xb + 1, 82, "-", g->volt, 1, 0);
  for (int y = 98; y <= 178; y += 20) s_h(xa + 4, xb - 10, y, g->curve), s_head(xb - 6, y, 0, g->curve);
  s_label(160, 112 - 4 + 2, "E", g->curve, 1, 1);
  s_cote(xa, xb, 204, "d", g->dim);
  s_v(xa, 190, 196, g->wire), s_v(xb, 190, 196, g->wire);
  s_label(312, 214, "E = U / d (V/m)", g->curve, 2, 0);
  s_label(8, 140, "U entre", g->dim, 0, 0), s_label(8, 152, "les plaques", g->dim, 0, 0);
}

/* ================================================================ serie 6 : mecanique, thermique, eolienne */

/* rayons qui tournent dans un cercle (tambour, roue, rotor) */
static void s_spokes(int cx, int cy, int r, int n, float a, uint16_t c) {
  for (int i = 0; i < n; i++) {
    float b = a + 2.0f * S_PI * (float)i / (float)n;
    s_line(cx, cy, cx + s_round((float)r * s_cos(b)), cy - s_round((float)r * s_sin(b)), 2, c);
  }
}

/* ---------------------------------------------------------------- treuil : moteur, reducteur, tambour, charge */
static void sch_treuil(void) {
  const sch_ctx_t *g = sg;
  /* la charge monte pendant 3 s puis redescend */
  float u = 0.5f - 0.5f * s_cos(2.0f * S_PI * (float)(g->t % 6000u) / 6000.0f);
  int up = (g->t % 6000u) < 3000u, ym = 186 - s_round(44.0f * u);
  float a = (float)(186 - ym) / 22.0f; /* angle du tambour = longueur enroulee / R */
  s_rect(21, 95, 38, 30, g->part); /* le moteur : ses rayons tournent */
  s_spokes(40, 110, 9, 2, 3.0f * a, g->dim);
  s_h(59, 100, 110, g->wire);
  s_boxlab(126, 110, 52, 30, "K", g->part);
  s_label(126, 140, "réducteur", g->dim, 1, 0);
  s_h(152, 188, 110, g->wire);
  s_circle(210, 110, 22, 0, g->part);
  s_spokes(210, 110, 20, 3, a, g->part);
  s_label(210, 77, "tambour", g->dim, 1, 0);
  s_line(210, 110, 231, 110, 1, g->dim), s_label(238, 104, s_has("d") ? "d" : "R", g->dim, 0, 0);
  /* le cable et la masse */
  s_v(232, 110, ym - 12, g->wire);
  s_boxlab(232, ym, 30, 24, "m", g->curve);
  s_down(262, ym - 6, ym + 22, g->amp), s_label(268, ym + 14, "P = m g", g->amp, 0, 0);
  if (up) s_arrow(286, ym + 4, 286, ym - 16, g->volt), s_label(292, ym - 2, "v", g->volt, 0, 0);
  s_label(40, 82, s_has("N") ? "w moteur, N" : "w moteur", g->dim, 1, 0);
  if (s_has("h")) s_vcote(200, 142, 186, "h", g->curve);
  if (s_has("th")) s_arc(210, 110, 28, 0.0f, a, g->curve), s_label(240, 86, "theta", g->curve, 0, 0);
  if (s_has("CM")) s_label(80, 104, "CM", g->part, 1, 0), s_label(170, 104, "CC", g->part, 1, 0);
  if (s_has("JM")) s_label(40, 140, "JM", g->part, 1, 0), s_label(210, 146, "JC", g->part, 1, 0);
  if (s_has("J") && s_has("m")) s_label(180, 146, "J", g->part, 1, 0);
  const char *l1 = s_has("h") ? "W = m x g x h  (montée de h)" : s_has("th") ? "W = T x theta  (theta en rad)"
                 : s_has("N") ? "w = 2 x pi x N / 60  (N en tr/min)" : s_has("CM") ? "CC = eta x CM / K"
                 : s_has("JM") ? "J = JM + JC / K²  (ramené au moteur)" : s_has("J") ? "J = 1/2 x m x R²  (tambour plein)"
                 : s_has("d") ? "T = F x d  (d : bras de levier)" : "w tambour = w moteur / K    v = w R";
  s_label(6, 200, l1, g->curve, 0, 0);
  s_label(6, 214, s_has("d") ? "ici, d = R : le rayon du tambour" : "T = F x R      P = m g v / eta", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- profil de vitesse */
static void sch_vitesse(void) {
  const sch_ctx_t *g = sg;
  const int x0 = 30, y0 = 196, h = 76, t1 = 70, t2 = 190, t3 = 240;
  /* surface sous v(t) = distance parcourue */
  for (int i = 0; i < t3; i++) {
    int v = i < t1 ? h * i / t1 : i < t2 ? h : h * (t3 - i) / (t3 - t2);
    s_box(x0 + i, y0 - v, 1, v, g->faint);
  }
  s_box(x0, y0 - h - 18, 1, h + 18, g->dim), s_head(x0, y0 - h - 22, 2, g->dim);
  s_box(x0, y0, 262, 1, g->dim), s_head(x0 + 266, y0, 0, g->dim);
  s_label(x0 + 6, y0 - h - 12, "v", g->curve, 0, 0), s_label(x0 + 258, y0 + 13, "t", g->dim, 0, 0);
  s_line(x0, y0, x0 + t1, y0 - h, 2, g->curve), s_h(x0 + t1, x0 + t2, y0 - h, g->curve);
  s_line(x0 + t2, y0 - h, x0 + t3, y0, 2, g->curve);
  s_label(x0 + 6, y0 - 76, "a = dv / dt", g->part, 0, 0);
  s_label(x0 + t1 + 50, y0 - h + 14, "vitesse constante", g->dim, 1, 0);
  s_label(x0 + (t1 + t2) / 2, y0 - 14, "aire = distance", g->dim, 1, 0);
  s_label(x0 + t2 + 30, y0 - h - 6, "freinage", g->amp, 1, 0);
  /* le chariot avance au rythme de v(t) */
  float tt = (float)(g->t % 6000u) / 6000.0f * (float)(t3 + 20); /* 20 pixels d'arret a la fin */
  if (tt > (float)t3) tt = (float)t3;
  float s, stot = 0.5f * (float)(t1 * h) + (float)((t2 - t1) * h) + 0.5f * (float)((t3 - t2) * h);
  if (tt < (float)t1) s = 0.5f * (float)h / (float)t1 * tt * tt;
  else if (tt < (float)t2) s = 0.5f * (float)(t1 * h) + (float)h * (tt - (float)t1);
  else {
    float r = (float)t3 - tt;
    s = stot - 0.5f * (float)h / (float)(t3 - t2) * r * r;
  }
  int xc = 40 + s_round(220.0f * s / stot);
  s_h(30, 290, 90, g->dim);
  s_rect(xc - 12, 76, 24, 10, g->curve);
  s_circle(xc - 6, 88, 2, 0, g->curve), s_circle(xc + 6, 88, 2, 0, g->curve);
  int xt = x0 + s_round(tt);
  int vt = tt < (float)t1 ? s_round((float)h * tt / (float)t1) : tt < (float)t2 ? h : s_round((float)h * ((float)t3 - tt) / (float)(t3 - t2));
  s_dot(xt, y0 - vt, g->volt); /* le point de fonctionnement, au rythme du chariot */
  s_label(40, 214, s_has("~Ec / d") ? "F = Ec / d  (d : distance de freinage)" : s_has("Ec") ? "Ec = 1/2 x m x v²"
                  : s_has("~F x v") ? "P = F x v" : s_has("Cm") ? "t = J x w / (Cm - Cr)" : s_has("v0") ? "v = v0 + a x t"
                  : "F = m a     d = 1/2 a t²", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- paroi : temperatures et flux */
static void sch_paroi(void) {
  const sch_ctx_t *g = sg;
  const int xa = 130, xb = 180;
  s_box(xa, 76, xb - xa, 120, g->faint);
  for (int y = 80; y < 196; y += 10) s_line(xa + 2, y + 8, xa + 10, y, 1, g->dim), s_line(xb - 10, y + 8, xb - 2, y, 1, g->dim);
  s_label(60, 92, "theta int", g->amp, 1, 0), s_label(250, 92, "theta ext", g->volt, 1, 0);
  /* profil de temperature : constant dans l'air, droit dans la paroi */
  s_h(20, xa, 110, g->curve), s_line(xa, 110, xb, 170, 2, g->curve), s_h(xb, 300, 170, g->curve);
  /* le flux de chaleur traverse la paroi, du chaud vers le froid */
  static const short f1[] = {20, 140, 300, 140}, f2[] = {20, 186, 300, 186};
  s_flow(f1, 2, 30, 20, g->amp), s_flow(f2, 2, 30, 20, g->amp);
  s_head(306, 140, 0, g->amp), s_label(310, 134 - 4, "P", g->amp, 2, 0);
  s_cote(xa, xb, 202, "e", g->dim);
  s_label(xa + 25, 72 + 2, "lambda, S", g->dim, 1, 0);
  s_label(6, 218, "Rth = e / (lambda S)", g->curve, 0, 0);
  s_label(312, 218, s_has("dT") ? "P = dT / Rth  (dT : écart)" : "P = (theta int - theta ext) / Rth", g->curve, 2, 0);
}

/* ---------------------------------------------------------------- echauffement d'un composant */
static void sch_echauf(void) {
  const sch_ctx_t *g = sg;
  /* le modele : la puissance P traverse Rth, comme un courant dans une resistance */
  s_boxlab(46, 94, 60, 22, "composant", g->part);
  s_h(76, 120, 94, g->wire), s_res(140, 94, 0, 40, g->part), s_label(140, 84 - 2, "Rth", g->part, 1, 0);
  s_h(160, 200, 94, g->wire), s_label(206, 98, "air (theta_a)", g->volt, 0, 0);
  s_head(104, 94, 0, g->amp), s_label(104, 88 - 2, "P", g->amp, 1, 0);
  s_label(46, 82 - 2, "theta", g->amp, 1, 0);
  /* theta(t) : monte de theta a jusqu'a theta a + Rth P, avec la constante de temps tau = Rth Cth */
  const int x0 = 40, y0 = 196, h = 64, tau = 36;
  s_box(x0, y0 - h - 12, 1, h + 12, g->dim), s_box(x0, y0, 262, 1, g->dim), s_head(x0 + 266, y0, 0, g->dim);
  s_label(x0 + 258, y0 + 13, "t", g->dim, 0, 0);
  s_hdash(x0 + 2, x0 + 260, y0 - h, g->amp), s_label(x0 + 258, y0 - h - 3, "theta_a + Rth P", g->amp, 2, 0);
  s_label(x0, y0 + 12, "theta_a", g->volt, 1, 0);
  int n = s_round(256.0f * s_trace()), py = y0;
  for (int i = 1; i <= n; i++) {
    int y = y0 - s_round((float)h * (1.0f - s_exp(-(float)i / (float)tau)));
    s_line(x0 + i - 1, py, x0 + i, y, 2, g->curve);
    py = y;
  }
  int y63 = y0 - s_round((float)h * 0.632f);
  s_vdash(x0 + tau, y63, y0, g->part), s_label(x0 + tau, y0 + 12, "tau", g->part, 1, 0);
  s_label(120, 216, "tau = Rth x Cth", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- chauffer de l'eau, avec un changement d'etat */
static void sch_chauffe(void) {
  const sch_ctx_t *g = sg;
  const int x0 = 30, y0 = 196, t1 = 90, t2 = 180, t3 = 240, yp = 120;
  s_box(x0, 74, 1, y0 - 74, g->dim), s_head(x0, 72, 2, g->dim);
  s_box(x0, y0, 266, 1, g->dim), s_head(x0 + 270, y0, 0, g->dim);
  s_label(x0 + 6, 84, "theta", g->curve, 0, 0), s_label(x0 + 262, y0 + 13, "t", g->dim, 0, 0);
  int n = s_round((float)t3 * s_trace());
  /* chauffe (Q = m c dT), palier du changement d'etat (Q = m L), puis la vapeur chauffe */
  for (int i = 1; i <= n; i++) {
    int ya = i - 1 < t1 ? 180 - (180 - yp) * (i - 1) / t1 : i - 1 < t2 ? yp : yp - (i - 1 - t2) * 30 / (t3 - t2);
    int yb = i < t1 ? 180 - (180 - yp) * i / t1 : i < t2 ? yp : yp - (i - t2) * 30 / (t3 - t2);
    s_line(x0 + i - 1, ya, x0 + i, yb, 2, g->curve);
  }
  s_label(x0 + 40, 166, "Q = m c dT", g->part, 0, 0);
  s_label(x0 + (t1 + t2) / 2, yp - 8, "palier : Q = m L", g->amp, 1, 0);
  s_hdash(x0 + 2, x0 + t1, yp, g->dim), s_label(x0 - 3, yp + 4, "100", g->dim, 2, 0);
  s_label(x0 + t1 + 6, yp + 16, "l'eau bout, theta ne bouge plus", g->dim, 0, 0);
  s_label(40, 216, "t = m c dT / P", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- eolienne */
static void sch_eole(void) {
  const sch_ctx_t *g = sg;
  const int cx = 86, cy = 116, r = 40;
  /* vent et surface balayee */
  static const short w1[] = {6, 96, 40, 96}, w2[] = {6, 116, 40, 116}, w3[] = {6, 136, 40, 136};
  s_flow(w1, 2, 40, 10, g->volt), s_flow(w2, 2, 40, 10, g->volt), s_flow(w3, 2, 40, 10, g->volt);
  s_label(14, 160, "vent v", g->volt, 0, 0);
  for (int k = 0; k < 64; k += 2) { /* cercle balaye en pointilles */
    float a = 2.0f * S_PI * (float)k / 64.0f;
    s_box(cx + s_round((float)(r + 2) * s_cos(a)) - 1, cy - s_round((float)(r + 2) * s_sin(a)) - 1, 2, 2, g->dim);
  }
  s_v(cx, cy, 204, g->wire);
  s_spokes(cx, cy, r, 3, 2.0f * S_PI * (float)(g->t % 2000u) / 2000.0f, g->part);
  s_dot(cx, cy, g->part);
  s_label(6, 190, "S = pi D² / 4", g->dim, 0, 0);
  /* P(v) : en v au cube */
  const int x0 = 170, y0 = 196;
  s_box(x0, 84, 1, 112, g->dim), s_box(x0, y0, 136, 1, g->dim), s_head(x0 + 140, y0, 0, g->dim);
  s_label(x0 + 5, 92, "P", g->curve, 0, 0), s_label(x0 + 132, y0 + 13, "v", g->dim, 0, 0);
  int py = y0;
  for (int i = 1; i <= 120; i++) {
    float v = (float)i / 120.0f;
    int y = y0 - s_round(104.0f * v * v * v);
    s_line(x0 + i - 1, py, x0 + i, y, 2, g->curve);
    py = y;
  }
  s_vdash(x0 + 60, y0 - 13, y0, g->amp), s_vdash(x0 + 120, y0 - 104, y0, g->amp);
  s_label(x0 + 60, y0 + 12, "v", g->amp, 1, 0), s_label(x0 + 120, y0 + 12, "2 v", g->amp, 1, 0);
  s_label(x0 + 70, y0 - 50, "x 8", g->amp, 1, 0);
  s_label(312, 78, "Cp < 16/27 (Betz)", g->dim, 2, 0);
  s_label(6, 216, "P = 1/2 rho S v³ Cp", g->curve, 0, 0);
}

/* ================================================================ serie 7 : fluides, Laplace, capteurs, piles, lumiere */

#define S_RGB(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

/* fleche de cote verticale (double) de y0 a y1, avec un texte a droite */

/* ---------------------------------------------------------------- conduite forcee et turbine */
static void sch_conduite(void) {
  const sch_ctx_t *g = sg;
  /* reservoir */
  s_box(16, 92, 80, 58, g->faint);
  s_h(16, 96, 92, g->volt);
  s_v(16, 80, 150, g->wire), s_h(16, 96, 150, g->wire), s_v(96, 80, 140, g->wire);
  s_label(56, 116, "eau", g->volt, 1, 0);
  /* conduite : horizontale puis verticale jusqu'a la turbine */
  s_h(96, 226, 140, g->wire), s_h(96, 214, 152, g->wire);
  s_v(226, 140, 180, g->wire), s_v(214, 152, 180, g->wire);
  static const short p[] = {96, 146, 220, 146, 220, 180};
  s_flow(p, 3, 40, 12, g->volt);
  s_arrow(130, 132, 160, 132, g->volt), s_label(145, 126, "v", g->volt, 1, 0);
  s_v(176, 136, 156, g->part), s_label(176, 168, "S", g->part, 1, 0);
  /* turbine */
  s_circle(220, 192, 12, 0, g->part);
  s_spokes(220, 192, 10, 3, 2.0f * S_PI * (float)(g->t % 1500u) / 1500.0f, g->part);
  s_h(232, 252, 192, g->amp), s_head(256, 192, 0, g->amp), s_label(260, 196, "P", g->amp, 0, 0);
  /* hauteur de chute */
  s_hdash(96, 296, 92, g->dim);
  s_vcote(290, 92, 192, "H", g->dim);
  s_vcote(104, 92, 150, 0, g->dim), s_label(110, 108, "h", g->dim, 0, 0);
  s_label(6, 172, s_has("F") ? "p = F / S" : s_has("dp") ? "dp = rho x g x h" : "p = rho g h", g->dim, 0, 0);
  s_label(6, 200, "Qv = v x S      Qm = rho x Qv", g->curve, 0, 0);
  s_label(6, 214, "P = eta x rho x g x Qv x H", g->curve, 0, 0);
}

/* ---------------------------------------------------------------- Laplace et conducteur en mouvement */
static void sch_laplace(void) {
  const sch_ctx_t *g = sg;
  /* champ B entrant (croix) */
  for (int y = 112; y <= 160; y += 24)
    for (int x = 72; x <= 252; x += 30) s_line(x - 3, y - 3, x + 3, y + 3, 1, g->dim), s_line(x - 3, y + 3, x + 3, y - 3, 1, g->dim);
  s_label(300, 140, "B", g->dim, 2, 0);
  /* rails et generateur */
  s_h(30, 280, 96, g->wire), s_h(30, 280, 180, g->wire);
  s_v(30, 96, 180, g->wire), s_source(30, 138, g->part);
  /* la barre avance (v) sous l'effet de la force F = B I l */
  float u = 0.5f - 0.5f * s_cos(2.0f * S_PI * (float)(g->t % 5000u) / 5000.0f);
  int xb = 110 + s_round(120.0f * u);
  s_box(xb - 2, 92, 5, 92, g->curve);
  s_head(xb, 128, 3, g->amp), s_label(xb - 6, 126, "I", g->amp, 2, 0);
  s_h(xb + 4, xb + 26, 150, g->part), s_head(xb + 30, 150, 0, g->part);
  s_label(xb + 16, 175, s_has("v") ? "v" : "F", g->part, 1, 0);
  if (s_has("v")) s_label(xb + 30, 126, "e", g->volt, 0, 0); /* la f.e.m. induite dans la barre */
  s_vcote(xb - 22, 96, 180, 0, g->dim), s_label(xb - 22, 194, "l", g->dim, 1, 0);
  s_label(6, 214, "F = B x I x l", g->part, 0, 0);
  s_label(312, 214, "barre qui bouge : e = B x l x v", g->curve, 2, 0);
}

/* ---------------------------------------------------------------- capteurs et numerique */
static void s_axes(int x0, int y0, int w, int h, const char *xl, const char *yl) {
  const sch_ctx_t *g = sg;
  s_box(x0, y0 - h, 1, h, g->dim), s_head(x0, y0 - h - 4, 2, g->dim);
  s_box(x0, y0, w, 1, g->dim), s_head(x0 + w + 4, y0, 0, g->dim);
  s_label(x0 + 7, y0 - h + 6, yl, g->curve, 0, 0);
  s_label(x0 + w, y0 + 14, xl, g->dim, 2, 0);
}
static void sch_capteur(int mode) {
  const sch_ctx_t *g = sg;
  const int x0 = 40, y0 = 188;
  if (mode == 0) { /* transmetteur 4-20 mA */
    s_axes(x0, y0, 250, 110, "grandeur x", "I (mA)");
    int y4 = y0 - 20, y20 = y0 - 100, xa = x0 + 30, xb = x0 + 180;
    s_line(xa, y4, xb, y20, 2, g->curve);
    s_hdash(x0, xa, y4, g->dim), s_hdash(x0, xb, y20, g->dim), s_vdash(xa, y4, y0, g->dim), s_vdash(xb, y20, y0, g->dim);
    s_label(x0 - 3, y4 + 4, "4", g->dim, 2, 0), s_label(x0 - 3, y20 + 4, "20", g->dim, 2, 0);
    s_label(xa, y0 + 12, "xmin", g->dim, 1, 0), s_label(xb, y0 + 12, "xmax", g->dim, 1, 0);
    s_label(xb + 6, 150, "0 mA : fil coupé", g->amp, 0, 0);
  } else if (mode == 1) { /* sonde Pt100 */
    s_axes(x0, y0, 250, 110, "theta", "R (ohm)");
    int x0c = x0 + 60, x100 = x0 + 200;
    s_line(x0, y0 - 46, x0 + 240, y0 - 112, 2, g->curve);
    int y100 = y0 - 46 - 66 * 60 / 240, y138 = y0 - 46 - 66 * 200 / 240;
    s_vdash(x0c, y100, y0, g->dim), s_vdash(x100, y138, y0, g->dim);
    s_hdash(x0, x0c, y100, g->dim), s_hdash(x0, x100, y138, g->dim);
    s_label(x0 - 3, y100 + 4, "100", g->dim, 2, 0), s_label(x0 - 3, y138 + 4, "138", g->dim, 2, 0);
    s_label(x0c, y0 + 12, "0", g->dim, 1, 0), s_label(x100, y0 + 12, "100", g->dim, 1, 0);
    s_label(x0 + 70, 214, "R = R0 (1 + a theta), R0 = 100 ohm", g->dim, 0, 0);
  } else if (mode == 2) { /* CAN 3 bits : 8 marches de hauteur q */
    s_axes(x0, y0, 250, 110, "tension Ue", "code N");
    s_line(x0, y0, x0 + 240, y0 - 105, 1, g->volt);
    for (int k = 0; k < 8; k++) {
      int xa = x0 + 30 * k, y = y0 - 13 * k;
      s_h(xa, xa + 30, y, g->curve);
      if (k) s_v(xa, y + 13, y, g->curve);
    }
    s_cote(x0 + 90, x0 + 120, y0 - 30, 0, g->amp);
    s_label(x0 + 105, y0 - 52, "q", g->amp, 1, 0);
    s_label(x0 + 6, 96, "q = PE / 2 puissance n  (ici n = 3)", g->dim, 0, 0);
  } else { /* echantillonnage */
    s_axes(x0 - 20, 140, 270, 60, "t", "u");
    s_box(x0 - 20, 140, 1, 56, g->dim);
    int py = 140;
    for (int i = 1; i <= 260; i++) {
      int y = 140 - s_round(48.0f * s_sin(2.0f * S_PI * (float)i / 100.0f));
      s_line(x0 - 20 + i - 1, py, x0 - 20 + i, y, 1, g->dim);
      py = y;
    }
    for (int i = 0; i <= 260; i += 20) { /* 5 echantillons par periode : fe = 5 f */
      int y = 140 - s_round(48.0f * s_sin(2.0f * S_PI * (float)i / 100.0f));
      s_v(x0 - 20 + i, y, 140, g->volt), s_dot(x0 - 20 + i, y, g->curve);
    }
    s_cote(x0, x0 + 20, 204, 0, g->volt), s_label(x0 + 26, 208, "Te = 1 / fe", g->volt, 0, 0);
    s_label(312, 214, "fe >= 2 x fmax", g->curve, 2, 0);
  }
}
/* codeur incremental : disque a fentes et impulsions */
static void sch_codeur(void) {
  const sch_ctx_t *g = sg;
  const int cx = 70, cy = 140, r = 46, n = 12;
  float a0 = 2.0f * S_PI * (float)(g->t % 6000u) / 6000.0f;
  s_circle(cx, cy, r, 0, g->part);
  for (int i = 0; i < n; i++) {
    float a = a0 + 2.0f * S_PI * (float)i / (float)n;
    s_line(cx + s_round(36.0f * s_cos(a)), cy - s_round(36.0f * s_sin(a)), cx + s_round(44.0f * s_cos(a)),
           cy - s_round(44.0f * s_sin(a)), 3, g->curve);
  }
  s_dot(cx, cy, g->part);
  s_boxlab(cx, cy - r - 12, 22, 12, "", g->amp); /* la fourche optique */
  s_label(cx + 30, 82, "N fentes", g->curve, 0, 0);
  /* les impulsions : une par fente */
  const int x0 = 150, yb = 160;
  s_h(x0, 306, yb, g->dim);
  int sh = (int)((g->t % 6000u) * 12u * 13u / 6000u) % 26;
  for (int x = x0 - sh; x < 306; x += 26) {
    int xa = x < x0 ? x0 : x, xe = x + 13 > 306 ? 306 : x + 13;
    if (xe > xa) s_h(xa, xe, yb - 30, g->amp);
    if (x >= x0) s_v(x, yb - 30, yb, g->amp);
    if (x + 13 >= x0 && x + 13 < 306) s_v(x + 13, yb - 30, yb, g->amp);
  }
  s_label(x0, 118, "signal du codeur (f)", g->amp, 0, 0);
  s_label(312, 214, "n = 60 x f / N (tr/min)", g->curve, 2, 0);
}

/* ---------------------------------------------------------------- packs de batteries */
/* un element : grande plaque (+) fine, petite plaque (-) epaisse, en (x, y), horizontal */
static void s_cell(int x, int y) {
  const sch_ctx_t *g = sg;
  s_box(x - 3, y - 4, 10, 9, g->bg);
  s_box(x - 3, y - 10, 2, 21, g->part), s_box(x + 3, y - 5, 4, 11, g->part);
}
static void sch_pack(void) {
  const sch_ctx_t *g = sg;
  /* en serie : les tensions s'ajoutent */
  s_label(6, 82, "En série : Utot = n x Ucell", g->curve, 0, 0);
  s_h(30, 270, 112, g->wire);
  for (int i = 0; i < 4; i++) s_cell(70 + 50 * i, 112);
  s_dot(30, 112, g->wire), s_dot(270, 112, g->wire);
  s_arrow(266, 126, 34, 126, g->volt), s_label(150, 138, "Utot", g->volt, 1, 0);
  /* en parallele : les capacites (Ah) s'ajoutent */
  s_label(6, 156, "En parallèle : Qtot = n x Qcell", g->curve, 0, 0);
  s_h(90, 230, 172, g->wire), s_h(90, 230, 206, g->wire);
  for (int i = 0; i < 3; i++) {
    int x = 120 + 40 * i;
    s_v(x, 172, 206, g->wire);
    s_box(x - 10, 186, 21, 2, g->part), s_box(x - 5, 192, 11, 4, g->part), s_box(x - 1, 188, 2, 4, g->bg);
  }
  s_dot(90, 172, g->wire), s_dot(90, 206, g->wire);
  s_label(250, 192, "U = Ucell", g->dim, 0, 0);
}

/* ---------------------------------------------------------------- lumiere : distance et inclinaison */
static void s_sun(int cx, int cy) {
  const sch_ctx_t *g = sg;
  for (int r = 9; r > 0; r--) s_circle(cx, cy, r, 0, g->curve);
  for (int i = 0; i < 8; i++) {
    float a = 2.0f * S_PI * (float)i / 8.0f;
    s_line(cx + s_round(13.0f * s_cos(a)), cy - s_round(13.0f * s_sin(a)), cx + s_round(18.0f * s_cos(a)),
           cy - s_round(18.0f * s_sin(a)), 1, g->curve);
  }
}
static void sch_lumiere(int plan) {
  const sch_ctx_t *g = sg;
  if (!plan) { /* source ponctuelle : a 2 d, la meme lumiere couvre 4 fois plus de surface */
    s_sun(34, 140);
    s_line(34, 140, 260, 82, 1, g->dim), s_line(34, 140, 260, 198, 1, g->dim);
    s_v(147, 111, 169, g->part), s_v(260, 82, 198, g->part);
    s_label(147, 182, "E", g->part, 1, 0), s_label(276, 144, "E / 4", g->part, 1, 0);
    s_cote(34, 147, 196, "d", g->dim);
    s_cote(34, 260, 216, "2 d", g->dim);
    s_label(6, 82, "E = I / d²", g->curve, 0, 0);
    s_label(6, 96, s_has("eta") ? "eta = Phi / P  (lm/W)" : "E = Phi / S (lux)", g->dim, 0, 0);
    return;
  }
  /* plan eclaire sous l'angle alpha : le soleil monte puis redescend */
  float al = (25.0f + 60.0f * (0.5f - 0.5f * s_cos(2.0f * S_PI * (float)(g->t % 8000u) / 8000.0f))) * S_PI / 180.0f;
  const int py = 186;
  s_h(40, 290, py, g->part), s_label(40, py + 14, "panneau", g->part, 0, 0);
  float ca = s_cos(al), sa = s_sin(al);
  for (int i = 0; i < 5; i++) {
    int xe = 90 + 40 * i, xs = xe - s_round(86.0f * ca / sa), ys = py - 86;
    if (xs < 0) { ys = py - s_round((float)xe * sa / ca); xs = 0; }
    s_line(xs, ys, xe, py - 2, 1, g->curve), s_head(xe, py - 2, 3, g->curve);
  }
  s_arc(250, py, 26, S_PI - al, S_PI, g->amp);
  s_label(236, py + 14, "alpha", g->amp, 1, 0);
  char t[20] = "alpha = ";
  int a = s_round(al * 180.0f / S_PI);
  t[8] = (char)('0' + a / 10), t[9] = (char)('0' + a % 10), t[10] = 0;
  s_label(312, 82, t, g->amp, 2, 0);
  s_label(6, 82, "E = E0 x sin(alpha)", g->curve, 0, 0);
  s_label(6, 214, s_has("Ens") ? "W = Ens x S x eta  (Ens : kWh/m² par an)" : "P = eta x E x S", g->dim, 0, 0);
}

/* ---------------------------------------------------------------- methode des 3 voltmetres */
static void sch_3v(void) {
  const sch_ctx_t *g = sg;
  const int yt = 110, yb = 186;
  s_v(20, yt, yb, g->wire), s_source(20, 148, g->part), s_label(20, 152, "~", g->part, 1, 0);
  s_h(20, 190, yt, g->wire), s_h(20, 190, yb, g->wire), s_v(190, yt, yb, g->wire);
  s_res(62, yt, 0, 30, g->part), s_label(62, yt + 20, s_alt("R", "R1"), g->part, 1, 0);
  s_hdash(96, 168, yt - 12, g->dim), s_hdash(96, 168, yt + 12, g->dim);
  s_vdash(96, yt - 12, yt + 12, g->dim), s_vdash(168, yt - 12, yt + 12, g->dim);
  s_res(116, yt, 0, 22, g->part), s_coilh(132, yt, g->part);
  s_label(132, yt + 24, "bobine Rs, Ls", g->dim, 1, 0);
  /* les 3 voltmetres */
  static const short vx[3][2] = {{46, 78}, {96, 168}, {30, 180}};
  static const short vy[3] = {84, 84, 160};
  static const char *const vn[3] = {"UR", "UB", "U"};
  for (int i = 0; i < 3; i++) {
    int xm = (vx[i][0] + vx[i][1]) / 2, y = vy[i];
    s_vdash(vx[i][0], y, i == 2 ? yb : yt, g->volt), s_vdash(vx[i][1], y, i == 2 ? yb : yt, g->volt);
    s_hdash(vx[i][0], vx[i][1], y, g->volt);
    s_circle(xm, y, 8, 0, g->volt), s_box(xm - 6, y - 6, 13, 13, g->bg), s_circle(xm, y, 8, 0, g->volt);
    s_label(xm, y + 4, "V", g->volt, 1, 0);
    s_label(xm + 12, y - 4, vn[i], g->volt, 0, 0);
  }
  /* triangle des tensions : UR, UB, U */
  const int ox = 206, oy = 190;
  s_vec(ox, oy, ox + 50, oy, g->part), s_label(ox + 25, oy + 13, "UR", g->part, 1, 0);
  s_vec(ox + 50, oy, ox + 96, oy - 70, g->part), s_label(ox + 80, oy - 26, "UB", g->part, 0, 0);
  s_vec(ox, oy, ox + 96, oy - 70, g->curve), s_label(ox + 40, oy - 44, "U", g->curve, 2, 0);
  s_arc(ox + 50, oy, 16, 0.0f, 0.9898f, g->amp), s_label(ox + 70, oy - 4, "phi B", g->amp, 0, 0);
  if (s_has("R1")) s_label(6, 200, "I = UR / R1", g->dim, 0, 0);
  s_label(6, 214, s_has("f") ? "Ls = UB sin(phi B) / (I w)    w = 2 pi f" : "Rs = UB cos(phi B) / I     Ls w = UB sin(phi B) / I", g->dim, 0, 0);
}

/* ---------------------------------------------------------------- loi de Wien et spectre */
static uint16_t s_spectre(float l) { /* couleur d'une longueur d'onde (en micrometres), approchee */
  float r = 0, gg = 0, b = 0;
  if (l < 0.44f) r = (0.44f - l) / 0.06f, b = 1;
  else if (l < 0.49f) gg = (l - 0.44f) / 0.05f, b = 1;
  else if (l < 0.51f) gg = 1, b = (0.51f - l) / 0.02f;
  else if (l < 0.58f) r = (l - 0.51f) / 0.07f, gg = 1;
  else if (l < 0.645f) r = 1, gg = (0.645f - l) / 0.065f;
  else r = 1;
  int R = (int)(r * 255.0f), G = (int)(gg * 255.0f), B = (int)(b * 255.0f);
  return S_RGB(R, G, B);
}
static void sch_wien(void) {
  const sch_ctx_t *g = sg;
  const int x0 = 30, y0 = 186, w = 270, h = 96; /* lambda de 0 a 3 micrometres */
  /* la temperature du corps chaud monte de 3000 a 6000 K, et redescend */
  float T = 3000.0f + 3000.0f * (0.5f - 0.5f * s_cos(2.0f * S_PI * (float)(g->t % 8000u) / 8000.0f));
  for (int i = 0; i < w; i++) { /* le spectre visible, de 0,38 a 0,78 micrometre */
    float l = 3.0f * (float)i / (float)w;
    if (l >= 0.38f && l <= 0.78f) s_box(x0 + i, y0 + 3, 1, 8, s_spectre(l));
  }
  s_axes(x0, y0, w, h + 12, "lambda (um)", "");
  s_label(312, 96, "courbe : rayonnement", g->curve, 2, 0);
  s_label(x0 + 26, y0 + 22, "visible", g->dim, 1, 0);
  /* loi de Planck, ramenee a son maximum : x^5 e^-x / (1 - e^-x), x = 14388 / (lambda T) */
  int py = y0;
  for (int i = 1; i < w; i++) {
    float l = 3.0f * (float)i / (float)w, x = 14388.0f / (l * T), e = s_exp(-x);
    float v = x > 60.0f ? 0.0f : x * x * x * x * x * e / (1.0f - e) / 21.2f;
    int y = y0 - s_round((float)h * v);
    s_line(x0 + i - 1, py, x0 + i, y, 2, g->curve);
    py = y;
  }
  float lm = 2898.0f / T;
  int xm = x0 + s_round(lm / 3.0f * (float)w);
  s_vdash(xm, y0 - h - 12, y0, g->amp);
  s_label(xm + 4, y0 - h - 6, "lambda max", g->amp, 0, 0);
  char t[16];
  int k = s_round(T);
  t[0] = 'T', t[1] = ' ', t[2] = '=', t[3] = ' ';
  t[4] = (char)('0' + k / 1000), t[5] = (char)('0' + k / 100 % 10), t[6] = '0', t[7] = '0', t[8] = ' ', t[9] = 'K', t[10] = 0;
  s_label(312, 82, t, g->curve, 2, 0);
  s_label(312, 214, s_has("eps") ? "P = eps x sigma x S x (T²)²" : s_has("~h x c") ? "E = h x c / lambda  (un photon)"
                  : s_has("f") ? "lambda = c / f  (c = 3e8 m/s)" : "lambda max = 2898 / T (um)", g->curve, 2, 0);
}

/* le courant de defaut du schema TT */
static void sch_tt_flow(void) {
  static const short path[] = {26, 78, 234, 78, 234, 158, 270, 158, 270, 212, 50, 212, 50, 114, 26, 114};
  s_flow(path, 8, 40, 18, sg->amp);
}

/* 1 si le schema est anime (l'appli doit alors le redessiner regulierement) */
static int sch_anim(int id) {
  static const uint8_t a[] = {SCH_TT, SCH_TN, SCH_IT, SCH_SINE, SCH_FRESNEL_RL, SCH_FRESNEL_RC, SCH_HACHEUR,
                              SCH_FRESNEL_RLC, SCH_PUISSANCES, SCH_TRI,
                              SCH_MAG, SCH_TR_PARFAIT, SCH_KAPP, SCH_MCC, SCH_MCC_GEN,
                              SCH_PD2C, SCH_P3C, SCH_PD3C, SCH_MIXTE, SCH_THY, SCH_GRAD,
                              SCH_MAS_BILAN, SCH_MAS_UF, SCH_MS, SCH_PDELTA, SCH_IT2,
                              SCH_BOUCLE, SCH_STEP1, SCH_BROIDA, SCH_ORDRE2, SCH_OHM, SCH_BOOST,
                              SCH_TREUIL, SCH_VITESSE, SCH_PAROI, SCH_ECHAUF, SCH_CHAUFFE, SCH_EOLE,
                              SCH_CONDUITE, SCH_LAPLACE, SCH_CODEUR, SCH_LUM_PLAN, SCH_WIEN};
  for (unsigned i = 0; i < sizeof a; i++)
    if (a[i] == id) return 1;
  return 0;
}

/* dessine le schema id (SCH_...) dans la zone de la fiche */
static void sch_draw(const sch_ctx_t *g, int id) {
  sg = g;
  if (id == SCH_RC_CHARGE) sch_rc_charge();
  if (id == SCH_RC_DECHARGE) sch_rc_decharge();
  if (id == SCH_RL) sch_rl();
  if (id == SCH_TT) sch_tt(), sch_tt_flow();
  if (id == SCH_TN) sch_tn();
  if (id == SCH_IT) sch_it();
  if (id == SCH_SINE) sch_sine();
  if (id == SCH_FRESNEL_RL) sch_fresnel(0);
  if (id == SCH_FRESNEL_RC) sch_fresnel(1);
  if (id == SCH_HACHEUR) sch_hacheur();
  if (id == SCH_FRESNEL_RLC) sch_fresnel_rlc();
  if (id == SCH_DEPHASAGE) sch_dephasage();
  if (id == SCH_RESONANCE) sch_resonance();
  if (id == SCH_PUISSANCES) sch_puissances();
  if (id == SCH_TRI) sch_tri();
  if (id == SCH_COUPLAGE) sch_couplage();
  if (id == SCH_2W) sch_2w();
  if (id == SCH_MAG) sch_mag();
  if (id == SCH_TR_PARFAIT) sch_trparfait();
  if (id == SCH_TR_EQ) sch_treq();
  if (id == SCH_KAPP) sch_kapp();
  if (id == SCH_MCC) sch_mcc(0);
  if (id == SCH_MCC_GEN) sch_mcc(1);
  if (id == SCH_P1) sch_wave(&waves[0]);
  if (id == SCH_PD2) sch_wave(&waves[1]);
  if (id == SCH_P3) sch_wave(&waves[2]);
  if (id == SCH_PD3) sch_wave(&waves[3]);
  if (id == SCH_PD2C) sch_wave(&waves[4]);
  if (id == SCH_P3C) sch_wave(&waves[5]);
  if (id == SCH_PD3C) sch_wave(&waves[6]);
  if (id == SCH_MIXTE) sch_wave(&waves[7]);
  if (id == SCH_THY) sch_wave(&waves[8]);
  if (id == SCH_GRAD) sch_wave(&waves[9]);
  if (id == SCH_TRAIN) sch_wave(&waves[10]);
  if (id == SCH_OND) sch_wave(&waves[11]);
  if (id == SCH_MLI) sch_wave(&waves[12]);
  if (id == SCH_MAS_BILAN) sch_mas_bilan();
  if (id == SCH_MAS_TN) sch_mas_tn(0);
  if (id == SCH_MAS_UF) sch_mas_tn(1);
  if (id == SCH_MS) sch_ms();
  if (id == SCH_PDELTA) sch_pdelta();
  if (id == SCH_HARMO) sch_harmo();
  if (id == SCH_IT2) sch_it2();
  if (id == SCH_BOUCLE) sch_boucle();
  if (id == SCH_STEP1) sch_step(0);
  if (id == SCH_BROIDA) sch_step(1);
  if (id == SCH_ORDRE2) sch_step(2);
  if (id == SCH_BODE) sch_bode();
  if (id == SCH_DIVISEUR) sch_diviseur();
  if (id == SCH_PARALLELE) sch_parallele();
  if (id == SCH_THEVENIN) sch_thevenin(0);
  if (id == SCH_PILE) sch_thevenin(1);
  if (id == SCH_OHM) sch_ohm();
  if (id == SCH_BOOST) sch_boost();
  if (id == SCH_CHAMP) sch_champ();
  if (id == SCH_TREUIL) sch_treuil();
  if (id == SCH_VITESSE) sch_vitesse();
  if (id == SCH_TN_QUAD) sch_mas_tn(2);
  if (id == SCH_PAROI) sch_paroi();
  if (id == SCH_ECHAUF) sch_echauf();
  if (id == SCH_CHAUFFE) sch_chauffe();
  if (id == SCH_EOLE) sch_eole();
  if (id == SCH_CONDUITE) sch_conduite();
  if (id == SCH_LAPLACE) sch_laplace();
  if (id == SCH_C420) sch_capteur(0);
  if (id == SCH_PT100) sch_capteur(1);
  if (id == SCH_CAN) sch_capteur(2);
  if (id == SCH_SHANNON) sch_capteur(3);
  if (id == SCH_CODEUR) sch_codeur();
  if (id == SCH_PACK) sch_pack();
  if (id == SCH_LUM_D) sch_lumiere(0);
  if (id == SCH_LUM_PLAN) sch_lumiere(1);
  if (id == SCH_3V) sch_3v();
  if (id == SCH_WIEN) sch_wien();
}
#endif
