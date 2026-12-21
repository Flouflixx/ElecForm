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
