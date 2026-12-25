/* Controles des schemas sur PC (ElecForm) :
 *   --report   les grandeurs de chaque fiche qui n'apparaissent pas sur son schema
 *   --overlap  les textes qui tombent sur un trait, une courbe ou une animation (toutes les 200 ms)
 *   --shots d  ecrit dans le dossier d une image PPM par schema (premiere image)
 * Compiler avec tools/check.sh. */
#define HOST 1
#define main app_main
#include "../elecform/src/main.c"
#undef main

static int hist[65536];
static int run_one(const formula_t *f, int mode, int t, int verbose) {
  scr = S_FICHE;
  open_fiche(f);
  tab = 2;
  if (!cur_sch) return 0;
  anim_ms = (uint32_t)t;
  nbg_buf = strip;
  int bad = 0;
  if (mode == 0) { /* grandeurs absentes */
    sch_seen = 0, sch_notext = 0;
    for (int tt = 0; tt <= (sch_anim(cur_sch) ? 8000 : 0); tt += 200) { /* les grandeurs d'une animation apparaissent au fil du temps */
      anim_ms = (uint32_t)tt;
      nbg_render(scene, 0, 62, 222);
    }
    for (int i = 0; i < f->n; i++)
      if (!(sch_seen >> i & 1)) {
        if (verbose) printf("ABSENT %s : %s (%s)\n", f->title, f->v[i].sym, f->formula);
        bad++;
      }
  } else { /* textes sur les traits : image sans texte (A) contre image avec texte (B) */
    static color_t A[SCREEN_W * SCREEN_H];
    sch_notext = 1, sch_ntb = 0;
    nbg_render(scene, 0, 62, 222);
    sch_notext = 0;
    memcpy(A, host_fb, sizeof A);
    nbg_render(scene, 0, 62, 222);
    int x0 = 999, x1 = -1, y0 = 999, y1 = -1;
    for (int y = 62; y < 222; y++)
      for (int x = 0; x < SCREEN_W; x++) {
        int p = y * SCREEN_W + x;
        if (A[p] != C_BG && A[p] != C_FAINT && host_fb[p] != A[p]) {
          bad++; if (getenv("HIST")) hist[A[p]]++;
          if (x < x0) x0 = x;
          if (x > x1) x1 = x;
          if (y < y0) y0 = y;
          if (y > y1) y1 = y;
        }
      }
    if (bad && verbose) {
      int n = 0;
      char what[200] = "";
      for (int k = 0; k < sch_ntb; k++)
        if (sch_tb[k].x <= x1 + 1 && sch_tb[k].x + sch_tb[k].w >= x0 - 1 && sch_tb[k].y <= y1 && sch_tb[k].y + sch_tb[k].h >= y0 && n < 3)
          n++, strcat(what, " \""), strcat(what, sch_tb[k].s), strcat(what, "\"");
      printf("CHEVAUCHE %s t=%d : %d px a (%d,%d)-(%d,%d) :%s\n", f->title, t, bad, x0, y0, x1, y1, what);
    }
  }
  return bad;
}

/* --fit : les textes qui depassent de leur place (ecran des menus, fiche, cases) */
static int fit(void) {
  int bad = 0;
#define CHK(txt, font, maxw, what) do { int w_ = nbg_text_width(font, txt); if (w_ > (maxw)) { printf("TROP LARGE (%d > %d) %s : %s\n", w_, maxw, what, txt); bad++; } } while (0)
  for (int m = 0; m < NMAT; m++) { CHK(matieres[m].title, &nbg_font_body, 290, "matiere"); CHK(s_mat(m), &nbg_font_small, 290, "matiere sous-titre"); }
  for (int c = 0; c < NCHAP; c++) {
    CHK(chapters[c].title, &nbg_font_body, 290, "chapitre");
    CHK(chapters[c].sub, &nbg_font_small, 290, "chapitre sous-titre");
    CHK(chapters[c].title, &nbg_font_title, 296, "titre d'ecran (chapitre)");
    for (int i = 0; i < chapters[c].n; i++) {
      const formula_t *f = &chapters[c].f[i];
      CHK(f->title, &nbg_font_body, 290, "fiche");
      CHK(f->formula, &nbg_font_small, 290, "formule (liste)");
      CHK(f->title, &nbg_font_title, 296, "titre d'ecran (fiche)");
      CHK(f->formula, &nbg_font_body, 288, "formule (cadre)");
      for (int k = 0; k < f->n; k++) {
        CHK(f->v[k].sym, &nbg_font_body, 40, "symbole");
        CHK(f->v[k].name, &nbg_font_small, 84, "nom de grandeur");
        CHK(f->v[k].unit, &nbg_font_small, 72, "unite");
      }
    }
  }
  int w13 = nbg_text_width(&nbg_font_body, "0000000000000");
  printf("13 chiffres = %d px (case : 80 px)\n", w13);
  printf("%d textes trop larges\n", bad);
  return bad;
}

/* --frames SCH dossier n pas : n images (une toutes les "pas" ms) de l'ecran de la 1re fiche dont le schema est SCH */
static void ppm(const char *dir, int n) {
  char name[300];
  snprintf(name, sizeof name, "%s/%03d.ppm", dir, n);
  FILE *fp = fopen(name, "wb");
  fprintf(fp, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
  for (int p = 0; p < SCREEN_W * SCREEN_H; p++) {
    color_t cc = host_fb[p];
    unsigned char rgb[3] = {(unsigned char)(((cc >> 11) & 31) * 255 / 31), (unsigned char)(((cc >> 5) & 63) * 255 / 63), (unsigned char)((cc & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, fp);
  }
  fclose(fp);
}
static int frames(int sch, const char *dir, int n, int step) {
  for (int c = 0; c < NCHAP; c++)
    for (int i = 0; i < chapters[c].n; i++) {
      const formula_t *f = &chapters[c].f[i];
      if (sch_of(f) != sch) continue;
      scr = S_FICHE, open_fiche(f), tab = 2;
      nbg_buf = strip;
      for (int k = 0; k < n; k++) {
        anim_ms = (uint32_t)(k * step);
        nbg_render(scene, 0, 0, SCREEN_H);
        ppm(dir, k);
      }
      printf("%s\n", f->title);
      return 0;
    }
  return 1;
}

int main(int argc, char **argv) {
  if (argc > 5 && !strcmp(argv[1], "--frames")) return frames(atoi(argv[2]), argv[3], atoi(argv[4]), atoi(argv[5]));
  if (argc > 1 && !strcmp(argv[1], "--fit")) return fit() != 0;
  int mode = argc > 1 && !strcmp(argv[1], "--overlap");
  int shots = argc > 2 && !strcmp(argv[1], "--shots");
  int total = 0, nsch = 0;
  for (int c = 0; c < NCHAP; c++)
    for (int i = 0; i < chapters[c].n; i++) {
      const formula_t *f = &chapters[c].f[i];
      scr = S_FICHE, open_fiche(f), tab = 2;
      if (!cur_sch) continue;
      nsch++;
      if (shots) {
        run_one(f, 0, 600, 0); printf("%03d %s\n", nsch, f->title);
        char name[300];
        snprintf(name, sizeof name, "%s/%03d.ppm", argv[2], nsch);
        FILE *fp = fopen(name, "wb");
        fprintf(fp, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
        for (int p = 0; p < SCREEN_W * SCREEN_H; p++) {
          color_t cc = host_fb[p];
          unsigned char rgb[3] = {(unsigned char)(((cc >> 11) & 31) * 255 / 31), (unsigned char)(((cc >> 5) & 63) * 255 / 63), (unsigned char)((cc & 31) * 255 / 31)};
          fwrite(rgb, 1, 3, fp);
        }
        fclose(fp);
        continue;
      }
      if (!mode) total += run_one(f, 0, 600, 1);
      else {
        int tmax = sch_anim(cur_sch) ? 8000 : 0;
        for (int t = 0; t <= tmax; t += 200) total += run_one(f, 1, t, 1);
      }
    }
  if (getenv("HIST")) for (int i = 0; i < 65536; i++) if (hist[i]) printf("couleur %04X : %d\n", i, hist[i]);
  printf("%d fiches avec schema, %d %s\n", nsch, total, mode ? "chevauchements" : "grandeurs absentes");
  return 0;
}
