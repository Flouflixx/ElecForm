/* NumBase : dessin par bandes, a la maniere d'un petit moteur 2D.
 *
 * L'ecran (320 x 240) est dessine bande par bande (NBG_STRIP_H lignes) : nbg_render() appelle la fonction
 * "scene" une fois par bande, et la scene dessine TOUT l'ecran avec nbg_fill / nbg_rrect / nbg_text, qui ne
 * gardent que ce qui tombe dans la bande en cours. Ainsi une image complete ne demande qu'une petite memoire
 * (une bande) et ne clignote pas : chaque bande est envoyee d'un coup a l'ecran.
 *
 * Le texte utilise les polices proportionnelles de nb/font_prop.h (Liberation Sans, accents compris).
 * Code ecrit pour NumBase, sans rien de NumPlay. Seul eadk.h (API officielle NumWorks) est utilise. */
#ifndef NUMBASE_NB_GFX_H
#define NUMBASE_NB_GFX_H
#include <eadk.h>
#include <stdbool.h>
#include <stdint.h>
#include "font_prop.h"

typedef eadk_color_t color_t;
#define HEX(h) ((color_t)((((h) >> 8) & 0xF800) | (((h) >> 5) & 0x07E0) | (((h) >> 3) & 0x001F)))
#define SCREEN_W EADK_SCREEN_WIDTH
#define SCREEN_H EADK_SCREEN_HEIGHT
#define NBG_STRIP_H 24
#define STRIP_H NBG_STRIP_H

static color_t *nbg_buf;      /* la bande (SCREEN_W x NBG_STRIP_H pixels), a fournir avant nbg_render */
static int nbg_y0, nbg_y1;    /* lignes de l'ecran couvertes par la bande en cours : y0 inclus, y1 exclu */

static void nbg_fill(int x, int y, int w, int h, color_t c) {
  if (x < 0) w += x, x = 0;
  if (x + w > SCREEN_W) w = SCREEN_W - x;
  if (y < nbg_y0) h -= nbg_y0 - y, y = nbg_y0;
  if (y + h > nbg_y1) h = nbg_y1 - y;
  if (w <= 0 || h <= 0) return;
  for (int j = 0; j < h; j++) {
    color_t *p = nbg_buf + (y + j - nbg_y0) * SCREEN_W + x;
    for (int i = 0; i < w; i++) p[i] = c;
  }
}

/* Melange de la couleur fg sur bg : a de 0 (tout bg) a 15 (tout fg). */
static color_t nbg_mix(color_t fg, color_t bg, int a) {
  int r = (((fg >> 11) & 31) * a + ((bg >> 11) & 31) * (15 - a) + 7) / 15;
  int g = (((fg >> 5) & 63) * a + ((bg >> 5) & 63) * (15 - a) + 7) / 15;
  int b = ((fg & 31) * a + (bg & 31) * (15 - a) + 7) / 15;
  return (color_t)((r << 11) | (g << 5) | b);
}

/* Rectangle arrondi (rayon r, au plus la moitie du petit cote). alpha : 256 = opaque. */
static void nbg_rrect(int x, int y, int w, int h, int r, color_t c, int alpha) {
  (void)alpha;
  if (r * 2 > h) r = h / 2;
  if (r * 2 > w) r = w / 2;
  for (int j = 0; j < h; j++) {
    int d = j < r ? r - j : (j >= h - r ? j - (h - 1 - r) : 0), inset = 0;
    if (d > 0) { /* plus petit inset tel que (r-inset)^2 + d^2 <= r^2 */
      while (inset < r && (r - inset) * (r - inset) + d * d > r * r + r) inset++;
    }
    nbg_fill(x + inset, y + j, w - 2 * inset, 1, c);
  }
}

static uint32_t nbg_utf8(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  uint32_t c = *p++;
  if (c >= 0xF0) c = ((c & 7) << 18) | ((p[0] & 63u) << 12) | ((p[1] & 63u) << 6) | (p[2] & 63u), p += 3;
  else if (c >= 0xE0) c = ((c & 15) << 12) | ((p[0] & 63u) << 6) | (p[1] & 63u), p += 2;
  else if (c >= 0xC0) c = ((c & 31) << 6) | (p[0] & 63u), p += 1;
  *s = (const char *)p;
  return c;
}

static const nbg_glyph_t *nbg_glyph(const nbg_font_t *f, uint32_t code) {
  for (int pass = 0; pass < 2; pass++) { /* recherche par dichotomie, puis '?' si le signe n'existe pas */
    int lo = 0, hi = f->n - 1;
    while (lo <= hi) {
      int mid = (lo + hi) / 2;
      if (f->g[mid].code == code) return &f->g[mid];
      if (f->g[mid].code < code) lo = mid + 1;
      else hi = mid - 1;
    }
    code = '?';
  }
  return &f->g[0];
}

/* Largeur du texte UTF-8 en pixels. */
static int nbg_text_width(const nbg_font_t *f, const char *s) {
  int w = 0;
  while (*s) w += nbg_glyph(f, nbg_utf8(&s))->adv;
  return w;
}

/* Ecrit le texte UTF-8 : x = bord gauche, base = ligne de base. alpha 256 = opaque. Renvoie le x de fin. */
static int nbg_text(const nbg_font_t *f, int x, int base, const char *s, color_t c, int alpha) {
  (void)alpha;
  bool visible = base - f->ascent < nbg_y1 && base + (f->height - f->ascent) > nbg_y0;
  while (*s) {
    const nbg_glyph_t *g = nbg_glyph(f, nbg_utf8(&s));
    int gy = base + g->oy;
    if (visible && g->w && gy < nbg_y1 && gy + g->h > nbg_y0) {
      for (int j = 0; j < g->h; j++) {
        int py = gy + j;
        if (py < nbg_y0 || py >= nbg_y1) continue;
        color_t *row = nbg_buf + (py - nbg_y0) * SCREEN_W;
        for (int i = 0; i < g->w; i++) {
          int px = x + g->ox + i;
          if (px < 0 || px >= SCREEN_W) continue;
          int k = j * g->w + i;
          int a = (f->data[g->off + (k >> 1)] >> ((k & 1) ? 0 : 4)) & 15;
          if (a) row[px] = a == 15 ? c : nbg_mix(c, row[px], a);
        }
      }
    }
    x += g->adv;
  }
  return x;
}

static int nbg_text_right(const nbg_font_t *f, int xr, int base, const char *s, color_t c, int alpha) {
  return nbg_text(f, xr - nbg_text_width(f, s), base, s, c, alpha);
}

/* Dessine les lignes y0 a y1 (exclu) de l'ecran : scene(ctx) est appelee une fois par bande. */
static void nbg_render(void (*scene)(void *), void *ctx, int y0, int y1) {
  for (int y = y0; y < y1; y += NBG_STRIP_H) {
    nbg_y0 = y;
    nbg_y1 = y + NBG_STRIP_H < y1 ? y + NBG_STRIP_H : y1;
    scene(ctx);
    eadk_display_push_rect((eadk_rect_t){0, (uint16_t)nbg_y0, SCREEN_W, (uint16_t)(nbg_y1 - nbg_y0)}, nbg_buf);
  }
}
#endif
