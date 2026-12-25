/* ElecForm : formules d'electrotechnique pour la NumWorks.
 *
 * Un menu de chapitres, une liste de formules, et pour chaque formule une fiche a deux onglets :
 *   "A quoi ca sert" (le texte) et "Calcul" (les valeurs : on laisse UNE case vide, c'est elle qui est calculee).
 * Certaines fiches ont un troisieme onglet, "Schema", apres "Calcul" (dessins dans schema.h, liste dans sch_table).
 * Tout est pilote par une table de donnees (la partie CORE) : pour ajouter une formule, on ajoute une entree.
 *
 * Dessin, texte et police : NumBase (nb/nb_gfx.h), au-dessus de l'API officielle NumWorks (eadk.h).
 * Licence MIT (voir LICENSE). Pas de libc ni de double : uniquement des float. */
#include <eadk.h>
#include "nb_gfx.h"
#include "schema.h"

#ifndef HOST /* (une version pour ordinateur n'a pas d'en-tete d'application) */
const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "ElecForm";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;
#endif

#define KEY(k) (1ull << (k))

/* La table des fiches et le calcul : fabriques par generator/test.sh (ne pas modifier a la main). */
#include "core.h"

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

/* Texte UTF-8 (accents, ², ³, µ : tout est dans la police). draw = false : mesure seulement. Renvoie le x de fin. */
static int put(const nbg_font_t *f, int x, int base, const char *s, color_t c, bool draw) {
  return draw ? nbg_text(f, x, base, s, c, 256) : x + nbg_text_width(f, s);
}

static uint32_t anim_ms; /* temps de l'animation du schema (ms depuis l'ouverture de l'onglet) */
static int clip_t = -10000, clip_b = 10000; /* lignes de base dessinees par para() */
#define PARA_GAP 6 /* espace entre deux paragraphes, en pixels */

/* Paragraphe aligne a gauche, a la ligne aux mots ; \n = retour a la ligne.
 * y = ligne de base de la premiere ligne ; renvoie celle de la ligne suivante. */
static int para(const nbg_font_t *f, int x, int y, int w, int lh, const char *s, color_t c, bool draw) {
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
static void sch_fill(int x, int y, int w, int h, uint16_t c) { nbg_fill(x, y, w, h, c); }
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
  const nbg_font_t *f[ST_MAX];
  color_t c[ST_MAX];
  uint8_t ind[ST_MAX]; /* retrait des lignes coupees (suite de la ligne d'avant) */
} st;
static void st_add(const char *s, color_t c) {
  /* police normale si la ligne tient, sinon petite, sinon coupee sur une espace */
  const nbg_font_t *f = put(&nbg_font_body, 0, 0, s, 0, false) <= ST_W ? &nbg_font_body : &nbg_font_small;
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
static int hl_text(const nbg_font_t *f, int x, int base, const char *s, color_t c) {
  int hb = f == &nbg_font_small ? 8 : 10, hh = f == &nbg_font_small ? 11 : 14;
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
      nbg_fill(x - 1, base - hb, put(f, 0, 0, tok + a, 0, false) + 2, hh, k == 2 ? C_GOLD : C_HL);
      x = put(f, x, base, tok + a, k == 2 ? C_BG : c, true);
      x = put(f, x, base, tail, c, true);
    } else
      x = put(f, x, base, tok, c, true);
    for (; *s == ' '; s++) x = put(f, x, base, " ", c, false);
  }
  return x;
}
static int sch_text(int x, int base, const char *s, uint16_t c, int small, int draw) {
  const nbg_font_t *f = small ? &nbg_font_small : &nbg_font_body;
  if (!draw) return put(f, x, base, s, c, false);
  if (base + 4 < nbg_y0 || base - 12 >= nbg_y1) return x; /* hors de la bande en cours */
#ifdef HOST
  if (sch_notext) { /* controle des chevauchements : on note la place du texte sans l'ecrire */
    int w = put(f, 0, 0, s, 0, false), hb = small ? 8 : 10, hh = small ? 11 : 14, k;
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
  int end = para(&nbg_font_body, 12, WHY_Y, 296, WHY_LH, cur->why, C_TXT, false);
  int over = end - WHY_LH - WHY_BOTTOM;
  wmax = over > 0 ? (over + WHY_LH - 1) / WHY_LH : 0;
  if (wscroll > wmax) wscroll = wmax;
}

static void header(const char *title, const char *sub) {
  nbg_fill(0, 0, SCREEN_W, 40, C_HEAD);
  put(&nbg_font_title, 10, 27, title, C_GOLD, true);
  if (sub) put(&nbg_font_small, 312 - put(&nbg_font_small, 0, 0, sub, 0, false), 25, sub, C_DIM, true);
}

static void footer(const char *msg, color_t c) {
  nbg_fill(0, 222, SCREEN_W, 18, C_HEAD);
  put(&nbg_font_small, 8, 235, msg, c, true);
}

static void menu_rows(int n, int top, int sel, const char *(*title)(int), const char *(*sub)(int)) {
  if (n > 5) { /* barre de defilement */
    nbg_fill(314, 46, 3, 177, C_HEAD);
    int h = 177 * 5 / n, y0 = 46 + (177 - h) * top / (n - 5);
    nbg_fill(314, y0, 3, h, C_DIM);
  }
  for (int i = top; i < n && i < top + 5; i++) {
    int y = 46 + (i - top) * 36;
    if (i == sel) nbg_rrect(8, y, 302, 33, 9, C_SEL, 256);
    put(&nbg_font_body, 18, y + 15, title(i), i == sel ? C_GOLD : C_TXT, true);
    put(&nbg_font_small, 18, y + 28, sub(i), C_DIM, true);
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
  if (sel) nbg_rrect(4, y, 312, 25, 8, C_SEL, 256);
  put(&nbg_font_body, 10, y + 17, v->sym, sel ? C_GOLD : C_TXT, true);
  put(&nbg_font_small, 52, y + 16, v->name, C_DIM, true);
  nbg_rrect(140, y + 2, 88, 21, 6, res ? C_BOXRES : C_BOX, 256);
  char t[24];
  if (res) {
    fmt(cs.disp, t);
  } else {
    int n = slen(buf[i]);
    for (int k = 0; k <= n; k++) t[k] = buf[i][k];
    if (sel) t[n] = '_', t[n + 1] = 0;
  }
  nbg_text_right(nbg_text_width(&nbg_font_body, t) > 80 ? &nbg_font_small : &nbg_font_body, 222, y + 17, t, res ? C_GOLD : C_TXT, 256); /* 13 chiffres : police plus petite pour rester dans la case */
  /* v1.8 : l'unite choisie ; sur la case choisie, un petit triangle dit qu'elle se change (Droite) */
  const char *un = unit_of(i);
  int uw = put(&nbg_font_small, 0, 0, un, 0, false);
  if (sel && col == 1) { /* unite en cours de choix : cadre dore et fleches haut/bas (si elles tiennent) */
    int aw = 231 + uw + 19 <= 318 ? 11 : 0, bx = 231 + uw + 8 + aw <= 318 ? 231 : 318 - uw - 8;
    nbg_rrect(bx, y + 3, uw + 8 + aw, 19, 5, C_GOLD, 256);
    put(&nbg_font_small, bx + 4, y + 16, un, C_BG, true);
    for (int k = 0; aw && k < 4; k++) { /* fleches haut et bas, a droite du cadre */
      nbg_fill(bx + uw + 8 + 3 - k, y + 5 + k, 2 * k + 1, 1, C_BG);
      nbg_fill(bx + uw + 8 + 3 - k, y + 19 - k, 2 * k + 1, 1, C_BG);
    }
  } else {
    put(&nbg_font_small, 234, y + 16, un, usel[i] != ubase[i] ? C_TXT : C_DIM, true);
    if (sel && ubase[i] >= 0 && col == 0)
      for (int k = 0; k < 4; k++) nbg_fill(238 + uw + k, y + 9 + k, 1, 7 - 2 * k, C_GOLD); /* triangle vers la droite */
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
      nbg_fill(x0, top + r, x1 - x0 + 1, 1, c);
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
  nbg_fill(x, y, side, side, HEX(0xFFFFFF));
  for (int r = 0; r < QR_N; r++)
    for (int c = 0; c < QR_N; c++)
      if (qr_avis[r] >> (QR_N - 1 - c) & 1) nbg_fill(x + QR_M + c * QR_PX, y + QR_M + r * QR_PX, QR_PX, QR_PX, HEX(0x000000));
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
  nbg_fill(0, 0, SCREEN_W, SCREEN_H, C_BG);
  if (scr == S_SPLASH) {
    bolt(160, 12, 160, C_GOLD);
    int w = put(&nbg_font_title, 0, 0, "ElecForm", 0, false);
    put(&nbg_font_title, 160 - w / 2, 204, "ElecForm", C_GOLD, true);
    const char *sb = "formules d'électrotechnique";
    put(&nbg_font_small, 160 - put(&nbg_font_small, 0, 0, sb, 0, false) / 2, 226, sb, C_DIM, true);
    return;
  }
  if (!(scr == S_FICHE && tab == 2)) bolt(160, 44, 180, C_WM); /* (pas derriere un schema) */
  if (scr == S_MAT) {
    menu_rows(NMAT, 0, mat_sel, t_mat, s_mat);
    draw_qr(207, 117);
    put(&nbg_font_body, 18, 150, "Ton avis compte !", C_GOLD, true);
    put(&nbg_font_small, 18, 170, "Scanne ce code avec", C_TXT, true);
    put(&nbg_font_small, 18, 184, "ton téléphone.", C_TXT, true);
    put(&nbg_font_small, 18, 204, "Anonyme, 2 minutes.", C_DIM, true);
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
    para(&nbg_font_body, 12, WHY_Y - wscroll * WHY_LH, 296, WHY_LH, cur->why, C_TXT, true);
    clip_t = -10000, clip_b = 10000;
    nbg_fill(0, 0, SCREEN_W, 102, C_BG);
    nbg_rrect(10, 66, 300, 28, 8, C_FORM, 256);
    int w = put(&nbg_font_body, 0, 0, cur->formula, 0, false);
    put(&nbg_font_body, 160 - w / 2, 85, cur->formula, C_GOLD, true);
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
      if (bot > top) nbg_rrect(10, top, 300, bot - top, 8, C_FORM, 256);
      for (int k = 0; k < st.n; k++) {
        int base = by + 15 + k * ST_LH;
        if (base - 13 >= 62 && base + 3 <= 222) put(st.f[k], 18 + st.ind[k], base, st.s[k], st.c[k], true);
      }
    }
    int H = calc_h();
    if (H > 160) { /* barre de defilement */
      nbg_fill(317, 62, 3, 160, C_HEAD);
      int h = 160 * 160 / H, y0 = 62 + (160 - h) * yoff / (H - 160);
      nbg_fill(317, y0, 3, h, C_DIM);
    }
  }
  if (tab == 2) { /* onglet Schema : le titre en petit et la formule, grandeurs en evidence */
    nbg_fill(0, 0, SCREEN_W, 40, C_HEAD);
    put(&nbg_font_small, 10, 13, cur->title, C_DIM, true);
    hl_text(&nbg_font_body, 10, 33, cur->formula, C_GOLD);
  } else {
    header(cur->title, 0);
  }
  nbg_fill(0, 40, SCREEN_W, 22, C_HEAD);
  { /* onglets : 2, ou 3 avec le schema a droite */
    static const char *const tname[3] = {"À quoi ça sert", "Calcul", "Schéma"};
    int nt = cur_sch ? 3 : 2, tw = SCREEN_W / nt;
    for (int p = 0; p < nt; p++) {
      int t = tab_at(p), cx = tw * p + tw / 2, w = put(&nbg_font_body, 0, 0, tname[t], 0, false);
      put(&nbg_font_body, cx - w / 2, 56, tname[t], tab == t ? C_GOLD : C_DIM, true);
      if (tab == t) nbg_fill(cx - (tw - 40) / 2, 59, tw - 40, 3, C_GOLD);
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
  nbg_buf = strip;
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
        nbg_render(scene, 0, 62, 222);
        anim_at = now + 40;
      }
    }
    if (dirty) nbg_render(scene, 0, 0, SCREEN_H), dirty = false;
    eadk_timing_msleep(20);
  }
  return 0;
}
