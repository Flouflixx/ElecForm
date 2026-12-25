/* Faux eadk.h pour tourner sur PC (banc d'essai NumBase) : l'ecran est un tableau de pixels, le clavier est un
 * scenario (variable NB_KEYS) et une capture d'ecran est enregistree avant chaque touche. Voir tools/host.py.
 * N'est PAS l'API officielle : sur la calculatrice, c'est eadk.h de nwlink qui est utilise. */
#ifndef EADK_HOST_H
#define EADK_HOST_H
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EADK_SCREEN_WIDTH 320
#define EADK_SCREEN_HEIGHT 240
typedef uint16_t eadk_color_t;
typedef struct { uint16_t x, y, width, height; } eadk_rect_t;
typedef enum {
  eadk_key_left = 0, eadk_key_up = 1, eadk_key_down = 2, eadk_key_right = 3, eadk_key_ok = 4, eadk_key_back = 5,
  eadk_key_home = 6, eadk_key_on_off = 8, eadk_key_shift = 12, eadk_key_alpha = 13, eadk_key_xnt = 14,
  eadk_key_var = 15, eadk_key_toolbox = 16, eadk_key_backspace = 17, eadk_key_exp = 18, eadk_key_ln = 19,
  eadk_key_log = 20, eadk_key_imaginary = 21, eadk_key_comma = 22, eadk_key_power = 23, eadk_key_sine = 24,
  eadk_key_cosine = 25, eadk_key_tangent = 26, eadk_key_pi = 27, eadk_key_sqrt = 28, eadk_key_square = 29,
  eadk_key_seven = 30, eadk_key_eight = 31, eadk_key_nine = 32, eadk_key_left_parenthesis = 33,
  eadk_key_right_parenthesis = 34, eadk_key_four = 36, eadk_key_five = 37, eadk_key_six = 38,
  eadk_key_multiplication = 39, eadk_key_division = 40, eadk_key_one = 42, eadk_key_two = 43, eadk_key_three = 44,
  eadk_key_plus = 45, eadk_key_minus = 46, eadk_key_zero = 48, eadk_key_dot = 49, eadk_key_ee = 50,
  eadk_key_ans = 51, eadk_key_exe = 52
} eadk_key_t;

static eadk_color_t host_fb[EADK_SCREEN_WIDTH * EADK_SCREEN_HEIGHT];
static uint64_t host_now;
static int host_shot, host_phase;
static const char *host_script;

static inline void eadk_display_push_rect_uniform(eadk_rect_t r, eadk_color_t c) {
  for (int y = r.y; y < r.y + r.height && y < EADK_SCREEN_HEIGHT; y++)
    for (int x = r.x; x < r.x + r.width && x < EADK_SCREEN_WIDTH; x++) host_fb[y * EADK_SCREEN_WIDTH + x] = c;
}
static inline void eadk_display_push_rect(eadk_rect_t r, const eadk_color_t *px) {
  for (int y = 0; y < r.height; y++)
    for (int x = 0; x < r.width; x++)
      if (r.x + x < EADK_SCREEN_WIDTH && r.y + y < EADK_SCREEN_HEIGHT)
        host_fb[(r.y + y) * EADK_SCREEN_WIDTH + r.x + x] = px[y * r.width + x];
}
static inline void eadk_timing_msleep(uint32_t ms) { host_now += ms; }
static inline uint64_t eadk_timing_millis(void) { return host_now; }

static inline void host_save(void) { /* capture au format PPM dans $NB_SHOTS/NNN.ppm */
  const char *dir = getenv("NB_SHOTS");
  if (!dir) return;
  char name[300];
  snprintf(name, sizeof name, "%s/%03d.ppm", dir, host_shot++);
  FILE *f = fopen(name, "wb");
  if (!f) return;
  fprintf(f, "P6\n%d %d\n255\n", EADK_SCREEN_WIDTH, EADK_SCREEN_HEIGHT);
  for (int i = 0; i < EADK_SCREEN_WIDTH * EADK_SCREEN_HEIGHT; i++) {
    eadk_color_t c = host_fb[i];
    unsigned char rgb[3] = {(unsigned char)(((c >> 11) & 31) * 255 / 31), (unsigned char)(((c >> 5) & 63) * 255 / 63),
                            (unsigned char)((c & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}

static const struct { const char *n; int k; } HOST_KEYS[] = {
    {"left", 0}, {"up", 1}, {"down", 2}, {"right", 3}, {"ok", 4}, {"back", 5}, {"home", 6}, {"backspace", 17},
    {"7", 30}, {"8", 31}, {"9", 32}, {"4", 36}, {"5", 37}, {"6", 38}, {"1", 42}, {"2", 43}, {"3", 44}, {"0", 48},
    {"dot", 49}, {"exe", 52}, {"minus", 46}, {"plus", 45}, {"ee", 50}, {"shift", 12}, {"alpha", 13},
    {"var", 15}, {"toolbox", 16}, {"comma", 22}};

/* Un appel sur deux renvoie la touche suivante du scenario (separees par des espaces), l'autre "rien enfonce". */
static inline uint64_t eadk_keyboard_scan(void) {
  if (!host_script) host_script = getenv("NB_KEYS") ? getenv("NB_KEYS") : "";
  if (host_phase++ % 2 == 0) return 0;
  while (*host_script == ' ') host_script++;
  host_save();
  if (!*host_script) exit(0);
  for (unsigned i = 0; i < sizeof HOST_KEYS / sizeof HOST_KEYS[0]; i++) {
    size_t l = strlen(HOST_KEYS[i].n);
    if (!strncmp(host_script, HOST_KEYS[i].n, l) && (host_script[l] == ' ' || !host_script[l])) {
      host_script += l;
      return (uint64_t)1 << HOST_KEYS[i].k;
    }
  }
  fprintf(stderr, "touche inconnue : %s\n", host_script);
  exit(2);
}
#endif
