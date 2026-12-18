from dsl import *
import dsl, math

SQ3, SQ2, TWOPI, PI = dsl.SQ3, dsl.SQ2, dsl.TWOPI, dsl.PI


def legacy(ch, id, title, formula, why, vars, solver, aux=None, **kw):
    return dsl._add(ch, dict(id=id, title=title, formula=formula, why=why, vars=vars, kind="legacy",
                             solver=solver, aux=aux, **kw))


# =============================================================== SLT
c = chapter("SLT", "Schémas des liaisons à la terre : TT, TN, IT")

legacy(c, "cable", "Résistance d'un câble", "R = rho x L / S",
       "Résistance d'un conducteur. Sert à calculer la résistance de la boucle de défaut (phase + PE) avant de calculer le "
       "courant de défaut.\n"
       "rho : cuivre 0,0225 et aluminium 0,036 (Ohm.mm²/m, valeurs Schneider).\n"
       "Section au-dessus de 120 mm² : majorer R de 15 % (150 mm²), 20 % (185 mm²) ou 25 % (240 mm²).",
       [V("R", "Résistance", "Ohm"), V("rho", "Résistivité", "Ohm.mm²/m", "0.0225"), V("L", "Longueur", "m"),
        V("S", "Section", "mm²")], "s_cable",
       anchors=[({1: 0.0225, 2: 60, 3: 35}, 0, 0.038571, 1e-3)])

legacy(c, "tt", "TT : sensibilité du DDR", "IDn <= UL / RA",
       "En schéma TT, le DDR doit couper avant que la tension de contact dépasse UL : 50 V, ou 25 V sur chantier et local "
       "agricole.\n"
       "Laisse IDn vide pour trouver la sensibilité maximale du DDR, ou RA vide pour la prise de terre maximale.\n"
       "Ex : DDR 300 mA et UL 50 V donnent RA max = 166,7 Ohm.",
       [V("IDn", "Sensibilité DDR", "mA"), V("UL", "Tension limite", "V", "50"), V("RA", "Prise de terre", "Ohm")],
       "s_tt", anchors=[({0: 300, 1: 50}, 2, 166.667, 1e-3), ({1: 25, 2: 80}, 0, 312.5, 1e-3)])

cust(c, "ttid", "TT : courant et Uc", "Id = U0 / (Rn + RA + Rd)",
     "Courant d'un défaut d'isolement en schéma TT : il passe par la prise de terre du neutre Rn, la prise de terre des "
     "masses RA et la résistance du défaut Rd (0 pour un défaut franc).\n"
     "Uc = RA x Id s'affiche sous les cases : si Uc dépasse 50 V, il faut un DDR.\n"
     "Ex : Rn 15, RA 25, Rd 2 : Id = 5,476 A, Uc = 136,9 V (dangereux).",
     [V("Id", "Courant défaut", "A"), V("U0", "Tension simple", "V", "230"), V("Rn", "Terre neutre", "Ohm"),
      V("RA", "Terre masses", "Ohm"), V("Rd", "Résist. défaut", "Ohm", "0")],
     """float id=x[0],u0=x[1],rn=x[2],ra=x[3],rd=x[4],s=rn+ra+rd;
switch(u){
 case 0: NEED(s!=0); *o=u0/s; break;
 case 1: *o=id*s; break;
 case 2: NEED(id!=0); *o=u0/id-ra-rd; RNG(*o<0); break;
 case 3: NEED(id!=0); *o=u0/id-rn-rd; RNG(*o<0); break;
 default: NEED(id!=0); *o=u0/id-rn-ra; RNG(*o<0); break;}
return E_NONE;""",
     lambda v: v[1] / (v[2] + v[3] + v[4]), [230, 15, 25, 2],
     aux=("Uc", "V", "x[3]*x[0]"),
     anchors=[({1: 230, 2: 15, 3: 25, 4: 2}, 0, 5.4762, 1e-3)])

legacy(c, "tn", "TN : courant de défaut", "Id = 0.8 x U0 / (Rph + RPE)",
       "Courant d'un défaut franc phase-masse en TN. Le disjoncteur doit déclencher : il faut Id >= Ia (seuil magnétique).\n"
       "Le 0,8 tient compte de la chute de tension en amont du circuit.\n"
       "La tension de contact Uc = RPE x Id s'affiche sous les cases.\n"
       "Temps de coupure maximal (circuits <= 32 A) : U0 de 120 à 230 V : TT 0,2 s, TN 0,4 s ; U0 de 230 à 400 V : TT 0,07 s, "
       "TN 0,2 s. Autres circuits : TT 1 s, TN 5 s.\n"
       "Ex : 35 mm², 60 m : Rph = RPE = 0,0386 Ohm, Id = 2385 A, Uc = 92 V.",
       [V("Id", "Courant défaut", "A"), V("U0", "Tension simple", "V", "230"), V("Rph", "Résist. phase", "Ohm"),
        V("RPE", "Résist. PE", "Ohm")], "s_tn", aux=("Uc", "V", "x[3]*x[0]", "a_tn"),
       anchors=[({1: 230, 2: 0.038571, 3: 0.038571}, 0, 2385.2, 2e-3)])

legacy(c, "lmax", "TN : longueur maximale", "Lmax = 0.8 U0 Sph / (rho (1+m) Ia)",
       "Longueur maximale de câble protégée contre les contacts indirects : au-delà, un défaut en bout de ligne est trop faible "
       "pour faire déclencher le disjoncteur.\n"
       "m = Sph / SPE. Industriel : Ia = 1,2 x Im (tolérance 20 %). Domestique courbe C : Ia = Im = 10 x In.\n"
       "Ex : Im 1600 A (Ia 1920 A), 35 mm², m = 1 : Lmax = 74,5 m.",
       [V("Lmax", "Longueur max", "m"), V("U0", "Tension simple", "V", "230"), V("Sph", "Section phase", "mm²"),
        V("SPE", "Section PE", "mm²"), V("rho", "Résistivité", "Ohm.mm²/m", "0.0225"), V("Ia", "Courant Ia", "A")],
       "s_lmax", anchors=[({1: 230, 2: 35, 3: 35, 4: 0.0225, 5: 1920}, 0, 74.537, 1e-3)])

cust(c, "itid", "IT : premier défaut", "Id = U0 / (Z + Rn + RA)",
     "Au premier défaut en schéma IT, le courant est très faible car la boucle passe par l'impédance Z qui relie le neutre à "
     "la terre (souvent 1500 Ohm). Il n'y a pas de danger : on continue l'exploitation et un CPI signale le défaut.\n"
     "Condition : Uc = RA x Id <= 50 V (s'affiche sous les cases).\n"
     "Formule à confirmer avec ton prof (Rn présent ou non dans la boucle) ; mets Rn = 0 si elle n'y est pas.",
     [V("Id", "Courant défaut", "A"), V("U0", "Tension simple", "V", "230"), V("Z", "Impédance neutre", "Ohm", "1500"),
      V("Rn", "Terre neutre", "Ohm", "0"), V("RA", "Terre masses", "Ohm")],
     None, lambda v: v[1] / (v[2] + v[3] + v[4]), [230, 1500, 0, 20], solver="s_ttid",
     aux=("Uc", "V", "x[4]*x[0]"), anchors=[({1: 230, 2: 2000, 3: 0, 4: 20}, 0, 0.11386, 1e-3)])

cust(c, "itl1", "IT : Lmax 2e défaut (N)", "Lmax = 0.8 U0 rac(3) Sph / (2 rho (1+m) Ia)",
     "Longueur maximale protégée au deuxième défaut en IT, neutre NON distribué (masses interconnectées) : la boucle de "
     "défaut traverse deux câbles, d'où le facteur 2, et la tension entre phases remplace la tension simple.\n"
     "m = Sph / SPE. Même Ia que pour le TN : 1,2 x Im en industriel.\n"
     "Même longueur que le TN multipliée par 0,866.",
     None, "return lmax_c(u,x,o,0.69282032f);",
     lambda v: 0.8 * SQ3 / 2 * v[1] * v[2] / (v[4] * (1 + v[2] / v[3]) * v[5]), [230, 35, 35, 0.0225, 1920],
     vars_from="lmax", anchors=[({1: 230, 2: 35, 3: 35, 4: 0.0225, 5: 1920}, 0, 64.553, 1e-3)])

cust(c, "itl2", "IT : Lmax 2e défaut (avec N)", "Lmax = 0.8 U0 S1 / (2 rho (1+m) Ia)",
     "Longueur maximale protégée au deuxième défaut en IT, neutre distribué : on utilise la tension simple U0 et la "
     "section S1 (Sph si le neutre a la même section, sinon la section du neutre). Mets S1 dans la case Sph.\n"
     "m = Sph / SPE. Le facteur 2 vient des deux câbles dans la boucle de défaut.\n"
     "Même longueur que le TN divisée par 2.",
     None, "return lmax_c(u,x,o,0.4f);",
     lambda v: 0.4 * v[1] * v[2] / (v[4] * (1 + v[2] / v[3]) * v[5]), [230, 35, 35, 0.0225, 1920],
     vars_from="lmax", anchors=[({1: 230, 2: 35, 3: 35, 4: 0.0225, 5: 1920}, 0, 37.269, 1e-3)])

# =============================================================== Lois de base
c = chapter("Lois de base", "Ohm, Joule, diviseur, condensateur, bobine")

mono(c, "ohm", "Loi d'Ohm", "U = R x I",
     "Relie la tension aux bornes d'une résistance au courant qui la traverse. Trois grandeurs, une seule inconnue.\n"
     "Ex : 230 V sur 46 Ohm : 5 A.",
     [V("U", "Tension", "V"), V("R", "Résistance", "Ohm"), V("I", "Courant", "A")], 1, [1, 1], [46, 5],
     anchors=[({1: 46, 2: 5}, 0, 230, 1e-4)])
mono(c, "pcont", "Puissance : P = U x I", "P = U x I",
     "Puissance reçue ou fournie par un dipôle en continu (en alternatif : voir le chapitre Puissances).\n"
     "Ex : 12 V et 3 A : 36 W.",
     [V("P", "Puissance", "W"), V("U", "Tension", "V"), V("I", "Courant", "A")], 1, [1, 1], [12, 3],
     anchors=[({1: 12, 2: 3}, 0, 36, 1e-4)])
mono(c, "joule", "Effet Joule", "P = R x I²",
     "Puissance perdue en chaleur dans une résistance. Sert aux pertes des câbles, des enroulements, des transformateurs.\n"
     "Ex : 0,5 Ohm et 20 A : 200 W.",
     [V("P", "Puissance", "W"), V("R", "Résistance", "Ohm"), V("I", "Courant", "A")], 1, [1, 2], [0.5, 20],
     anchors=[({1: 0.5, 2: 20}, 0, 200, 1e-4)])
cust(c, "div", "Diviseur de tension", "Us = Ue x R2 / (R1 + R2)",
     "Deux résistances en série : la tension de sortie est prise aux bornes de R2. Sert à adapter une tension ou à "
     "choisir une résistance.\n"
     "Ex : Ue 12 V, R1 = R2 : Us = 6 V.",
     [V("Us", "Tension sortie", "V"), V("Ue", "Tension entrée", "V"), V("R1", "Résistance 1", "Ohm"),
      V("R2", "Résistance 2", "Ohm")],
     """float us=x[0],ue=x[1],r1=x[2],r2=x[3];
switch(u){
 case 0: NEED(r1+r2!=0); *o=ue*r2/(r1+r2); break;
 case 1: NEED(r2!=0); *o=us*(r1+r2)/r2; break;
 case 2: NEED(us!=0); *o=r2*(ue/us-1.0f); break;
 default: NEED(ue-us!=0); *o=us*r1/(ue-us); break;}
return E_NONE;""", lambda v: v[1] * v[3] / (v[2] + v[3]), [12, 1000, 3000],
     anchors=[({1: 12, 2: 1000, 3: 1000}, 0, 6, 1e-4)])
cust(c, "par", "Résistances en parallèle", "Req = R1 x R2 / (R1 + R2)",
     "Résistance équivalente de deux résistances en parallèle : elle est plus petite que la plus petite des deux. Même "
     "formule pour deux impédances en module si elles sont de même nature.\n"
     "Ex : 100 Ohm et 100 Ohm : 50 Ohm.",
     [V("Req", "Équivalente", "Ohm"), V("R1", "Résistance 1", "Ohm"), V("R2", "Résistance 2", "Ohm")],
     """float rq=x[0],a=x[1],b=x[2];
switch(u){
 case 0: NEED(a+b!=0); *o=a*b/(a+b); break;
 case 1: NEED(b-rq!=0); *o=rq*b/(b-rq); break;
 default: NEED(a-rq!=0); *o=rq*a/(a-rq); break;}
return E_NONE;""", lambda v: v[1] * v[2] / (v[1] + v[2]), [100, 300], anchors=[({1: 100, 2: 100}, 0, 50, 1e-4)])
mono(c, "cq", "Condensateur : charge", "Q = C x U",
     "Charge électrique stockée par un condensateur. Pour taper 4,7 uF : 4.7 puis la touche EE puis -6.\n"
     "Ex : 100 uF sous 12 V : 1,2e-3 C.",
     [V("Q", "Charge", "C"), V("C", "Capacité", "F"), V("U", "Tension", "V")], 1, [1, 1], [100e-6, 12],
     anchors=[({1: 100e-6, 2: 12}, 0, 1.2e-3, 1e-4)])
mono(c, "cw", "Condensateur : énergie", "W = 1/2 x C x U²",
     "Énergie stockée dans un condensateur. Elle augmente avec le carré de la tension.\n"
     "Ex : 1000 uF sous 400 V : 80 J.",
     [V("W", "Énergie", "J"), V("C", "Capacité", "F"), V("U", "Tension", "V")], 0.5, [1, 2], [1e-3, 400],
     anchors=[({1: 1e-3, 2: 400}, 0, 80, 1e-4)])
mono(c, "lw", "Bobine : énergie", "W = 1/2 x L x I²",
     "Énergie magnétique stockée dans une bobine parcourue par un courant I.\n"
     "Ex : 0,1 H et 5 A : 1,25 J.",
     [V("W", "Énergie", "J"), V("L", "Inductance", "H"), V("I", "Courant", "A")], 0.5, [1, 2], [0.1, 5],
     anchors=[({1: 0.1, 2: 5}, 0, 1.25, 1e-4)])
mono(c, "trc", "Constante de temps RC", "tau = R x C",
     "Durée caractéristique de charge d'un condensateur : à t = tau il atteint 63 % de sa valeur finale, et à 3 tau 95 %.\n"
     "Ex : 10 kOhm et 100 uF : 1 s.",
     [V("tau", "Constante temps", "s"), V("R", "Résistance", "Ohm"), V("C", "Capacité", "F")], 1, [1, 1], [10000, 100e-6],
     anchors=[({1: 10000, 2: 100e-6}, 0, 1, 1e-4)])
mono(c, "trl", "Constante de temps RL", "tau = L / R",
     "Durée caractéristique de montée du courant dans une bobine : 63 % à tau, 95 % à 3 tau. Détermine la rapidité d'un "
     "circuit inductif.\n"
     "Ex : 0,1 H et 10 Ohm : 10 ms.",
     [V("tau", "Constante temps", "s"), V("L", "Inductance", "H"), V("R", "Résistance", "Ohm")], 1, [1, -1], [0.1, 10],
     anchors=[({1: 0.1, 2: 10}, 0, 0.01, 1e-4)])

# =============================================================== Sinusoidal
c = chapter("Sinusoïdal", "Valeurs, impédances, RLC, résonance, bobines")

mono(c, "ueff", "Valeur max et efficace", "Umax = U x rac(2)",
     "À l'oscilloscope on lit la valeur maximale Umax ; le voltmètre donne la valeur efficace U. Même relation pour un "
     "courant.\n"
     "Ex : Umax = 340 V : U = 240,4 V.",
     [V("Umax", "Valeur max", "V"), V("U", "Valeur efficace", "V")], SQ2, [1], [230],
     anchors=[({0: 340}, 1, 240.416, 1e-3)])
mono(c, "omega", "Pulsation et fréquence", "w = 2 x pi x f",
     "Passe de la fréquence f (Hz) à la pulsation w (rad/s), utilisée dans toutes les formules de réactance.\n"
     "Ex : 50 Hz : 314,16 rad/s.",
     [V("w", "Pulsation", "rad/s"), V("f", "Fréquence", "Hz")], TWOPI, [1], [50],
     anchors=[({1: 50}, 0, 314.159, 1e-4)])
mono(c, "freq", "Fréquence et période", "f = 1 / T",
     "La fréquence est le nombre de périodes par seconde.\n"
     "Ex : T = 20 ms : 50 Hz.",
     [V("f", "Fréquence", "Hz"), V("T", "Période", "s")], 1, [-1], [0.02],
     anchors=[({1: 0.02}, 0, 50, 1e-4)])
mono(c, "dephi", "Déphasage et retard", "phi = 360 x d / T",
     "À l'oscilloscope, d est le décalage temporel entre deux courbes et T leur période. phi > 0 : le courant est en retard "
     "sur la tension (circuit inductif).\n"
     "Ex : d = 2 ms, T = 20 ms : 36 degrés.",
     [V("phi", "Déphasage", "deg"), V("d", "Décalage", "s"), V("T", "Période", "s")], 360, [1, -1], [0.002, 0.02],
     anchors=[({1: 0.002, 2: 0.02}, 0, 36, 1e-4)])
mono(c, "zohm", "Impédance Z = U / I", "Z = U / I",
     "Loi d'Ohm en alternatif avec les valeurs efficaces. Z est le module de l'impédance ; le déphasage se mesure à part.\n"
     "Ex : 230 V et 0,665 A : 345,9 Ohm.",
     [V("Z", "Impédance", "Ohm"), V("U", "Tension eff.", "V"), V("I", "Courant eff.", "A")], 1, [1, -1], [230, 0.665],
     anchors=[({1: 230, 2: 0.665}, 0, 345.86, 1e-3)])
mono(c, "zl", "Réactance d'une bobine", "ZL = 2 x pi x f x L",
     "Opposition d'une bobine au courant alternatif : elle croît avec la fréquence. Le courant est en retard de 90 degrés.\n"
     "Ex : 1,592 H à 50 Hz : 500 Ohm.",
     [V("ZL", "Réactance", "Ohm"), V("L", "Inductance", "H"), V("f", "Fréquence", "Hz")], TWOPI, [1, 1], [1.592, 50],
     anchors=[({1: 1.592, 2: 50}, 0, 500.1, 1e-3)])
mono(c, "zc", "Réactance d'un condensateur", "ZC = 1 / (2 pi f C)",
     "Opposition d'un condensateur : elle diminue quand la fréquence augmente. Le courant est en avance de 90 degrés.\n"
     "Ici C est en uF.\n"
     "Ex : 6,367 uF à 50 Hz : 500 Ohm.",
     [V("ZC", "Réactance", "Ohm"), V("C", "Capacité", "uF"), V("f", "Fréquence", "Hz")], 1e6 / TWOPI, [-1, -1], [6.367, 50],
     anchors=[({1: 6.367, 2: 50}, 0, 500.0, 2e-3)])
quad(c, "zrx", "Impédance Z, R et X", "Z = rac(R² + X²)",
     "Module de l'impédance d'un circuit série dont R est la résistance et X la réactance (X = L w - 1/(C w)). Le cos phi du "
     "circuit R / Z s'affiche sous les cases.\n"
     "Ex : R 100 Ohm, X 100 Ohm : Z = 141,4 Ohm, cos phi = 0,707.",
     [V("Z", "Impédance", "Ohm"), V("R", "Résistance", "Ohm"), V("X", "Réactance", "Ohm")], [1, 1], [100, 100],
     aux=("cos phi", "", "x[0]!=0?x[1]/x[0]:0.0f"), anchors=[({1: 100, 2: 100}, 0, 141.42, 1e-3)])
cust(c, "xser", "Réactance X d'un RLC série", "X = L w - 1 / (C w)",
     "Réactance totale d'un circuit RLC série. X > 0 : circuit inductif (courant en retard) ; X < 0 : capacitif. À la "
     "résonance X = 0.\n"
     "C en uF. Laisse f vide pour trouver la fréquence qui donne cette réactance.\n"
     "Ex : L = 0,5 H, C = 10 uF, 50 Hz : X = -161,2 Ohm.",
     [V("X", "Réactance", "Ohm"), V("L", "Inductance", "H"), V("C", "Capacité", "uF"), V("f", "Fréquence", "Hz")],
     """float X=x[0],L=x[1],C=x[2],f=x[3],w=6.2831855f*f;
switch(u){
 case 0: NEED(C!=0&&w!=0); *o=L*w-1e6f/(C*w); break;
 case 1: NEED(C!=0&&w!=0); *o=(X+1e6f/(C*w))/w; break;
 case 2: {NEED(w!=0); float d=w*L-X; RNG(d<=0); *o=1e6f/(w*d);} break;
 default: {NEED(L!=0&&C!=0); float d=X*X+4.0f*L*1e6f/C; RNG(d<0); *o=(X+SQRT(d))/(2.0f*L)/6.2831855f;} break;}
return E_NONE;""",
     lambda v: v[1] * TWOPI * v[3] - 1e6 / (v[2] * TWOPI * v[3]), [0.5, 10, 50],
     anchors=[({1: 0.5, 2: 10, 3: 50}, 0, -161.23, 1e-3)])
cust(c, "rl", "RL série", "Z = rac(R² + (L w)²)",
     "Impédance d'une bobine réelle ou d'un récepteur inductif : résistance R en série avec l'inductance L. Le cos phi "
     "R / Z s'affiche sous les cases.\n"
     "Ex : R 10 Ohm, L 1,1 H, 50 Hz : Z = 345,7 Ohm (I = 0,665 A sous 230 V).",
     [V("Z", "Impédance", "Ohm"), V("R", "Résistance", "Ohm"), V("L", "Inductance", "H"), V("f", "Fréquence", "Hz")],
     """float Z=x[0],R=x[1],L=x[2],f=x[3],w=6.2831855f*f,xl=w*L;
switch(u){
 case 0: *o=SQRT(R*R+xl*xl); break;
 case 1: {float d=Z*Z-xl*xl; RNG(d<0); *o=SQRT(d);} break;
 case 2: {NEED(w!=0); float d=Z*Z-R*R; RNG(d<0); *o=SQRT(d)/w;} break;
 default: {NEED(L!=0); float d=Z*Z-R*R; RNG(d<0); *o=SQRT(d)/(6.2831855f*L);} break;}
return E_NONE;""", lambda v: math.sqrt(v[1] ** 2 + (TWOPI * v[3] * v[2]) ** 2), [10, 1.1, 50],
     aux=("cos phi", "", "x[0]!=0?x[1]/x[0]:0.0f"), anchors=[({1: 10, 2: 1.1, 3: 50}, 0, 345.7, 1e-3)])
cust(c, "rc", "RC série", "Z = rac(R² + 1/(C w)²)",
     "Impédance d'une résistance R en série avec un condensateur C (en uF). Le cos phi R / Z s'affiche sous les cases.\n"
     "Ex : R 100 Ohm, C 10 uF, 50 Hz : Z = 333,6 Ohm.",
     [V("Z", "Impédance", "Ohm"), V("R", "Résistance", "Ohm"), V("C", "Capacité", "uF"), V("f", "Fréquence", "Hz")],
     """float Z=x[0],R=x[1],C=x[2],f=x[3],w=6.2831855f*f;
switch(u){
 case 0: {NEED(w*C!=0); float xc=1e6f/(w*C); *o=SQRT(R*R+xc*xc);} break;
 case 1: {NEED(w*C!=0); float xc=1e6f/(w*C),d=Z*Z-xc*xc; RNG(d<0); *o=SQRT(d);} break;
 case 2: {NEED(w!=0); float d=Z*Z-R*R; RNG(d<=0); *o=1e6f/(w*SQRT(d));} break;
 default: {NEED(C!=0); float d=Z*Z-R*R; RNG(d<=0); *o=1e6f/(6.2831855f*C*SQRT(d));} break;}
return E_NONE;""", lambda v: math.sqrt(v[1] ** 2 + (1e6 / (TWOPI * v[3] * v[2])) ** 2), [100, 10, 50],
     aux=("cos phi", "", "x[0]!=0?x[1]/x[0]:0.0f"), anchors=[({1: 100, 2: 10, 3: 50}, 0, 333.6, 1e-3)])
cust(c, "f0", "Résonance d'un RLC série", "f0 = 1 / (2 pi rac(L C))",
     "À la fréquence de résonance f0, L w = 1/(C w) : l'impédance est minimale (Z = R), le courant est maximal et en phase "
     "avec la tension.\n"
     "C en uF.\n"
     "Ex : L = 1 H, C = 1 uF : f0 = 159,2 Hz.",
     [V("f0", "Fréq. résonance", "Hz"), V("L", "Inductance", "H"), V("C", "Capacité", "uF")],
     """float f0=x[0];
switch(u){
 case 0: {float p=x[1]*x[2]; NEED(p!=0); RNG(p<0); *o=1e3f/(6.2831855f*SQRT(p));} break;
 case 1: {NEED(f0!=0&&x[2]!=0); float a=1e3f/(6.2831855f*f0); *o=a*a/x[2];} break;
 default: {NEED(f0!=0&&x[1]!=0); float a=1e3f/(6.2831855f*f0); *o=a*a/x[1];} break;}
return E_NONE;""", lambda v: 1e3 / (TWOPI * math.sqrt(v[1] * v[2])), [1, 1],
     anchors=[({1: 1, 2: 1}, 0, 159.155, 1e-3)])
cust(c, "q0", "Facteur de qualité Q0", "Q0 = (1/R) x rac(L / C)",
     "À la résonance, la tension aux bornes de L et de C vaut Q0 fois la tension d'alimentation : c'est la surtension. Q0 "
     "grand = résonance étroite.\n"
     "C en uF.\n"
     "Ex : L = 1 H, C = 1 uF, R = 22,6 Ohm : Q0 = 44,2.",
     [V("Q0", "Facteur qualité", ""), V("R", "Résistance", "Ohm"), V("L", "Inductance", "H"), V("C", "Capacité", "uF")],
     """switch(u){
 case 0: {NEED(x[1]!=0&&x[3]!=0); float t=x[2]/x[3]; RNG(t<0); *o=1e3f*SQRT(t)/x[1];} break;
 case 1: {NEED(x[0]!=0&&x[3]!=0); float t=x[2]/x[3]; RNG(t<0); *o=1e3f*SQRT(t)/x[0];} break;
 case 2: {NEED(x[0]!=0&&x[1]!=0); float a=x[0]*x[1]/1e3f; *o=a*a*x[3];} break;
 default: {NEED(x[0]!=0&&x[1]!=0); float a=x[0]*x[1]/1e3f; *o=x[2]/(a*a);} break;}
return E_NONE;""", lambda v: 1e3 / v[1] * math.sqrt(v[2] / v[3]), [22.6, 1, 1],
     anchors=[({1: 22.6, 2: 1, 3: 1}, 0, 44.248, 1e-3)])
cust(c, "joub", "Bobine réelle : Joubert", "Ls = rac((U/I)² - Rs²) / w",
     "Une bobine réelle = résistance Rs en série avec l'inductance Ls. En continu, Rs = U / I. En alternatif, Z = U / I "
     "puis Ls se déduit de Z et de Rs.\n"
     "Inutilisable avec un noyau de fer (pertes magnétiques).\n"
     "Ex : Rs = 12 Ohm, Ls = 1,4 H, 50 Hz : Z = 440 Ohm.",
     [V("Ls", "Inductance", "H"), V("U", "Tension eff.", "V"), V("I", "Courant eff.", "A"), V("Rs", "Résist. bobine", "Ohm"),
      V("f", "Fréquence", "Hz")],
     """float L=x[0],U=x[1],I=x[2],Rs=x[3],f=x[4],w=6.2831855f*f;
switch(u){
 case 0: {NEED(I!=0&&w!=0); float z=U/I,d=z*z-Rs*Rs; RNG(d<0); *o=SQRT(d)/w;} break;
 case 1: *o=I*SQRT(Rs*Rs+L*L*w*w); break;
 case 2: {float z=SQRT(Rs*Rs+L*L*w*w); NEED(z!=0); *o=U/z;} break;
 case 3: {NEED(I!=0); float z=U/I,d=z*z-L*L*w*w; RNG(d<0); *o=SQRT(d);} break;
 default: {NEED(L!=0&&I!=0); float z=U/I,d=z*z-Rs*Rs; RNG(d<0); *o=SQRT(d)/(6.2831855f*L);} break;}
return E_NONE;""", lambda v: math.sqrt((v[1] / v[2]) ** 2 - v[3] ** 2) / (TWOPI * v[4]), [230, 0.5227, 12, 50],
     anchors=[({1: 230, 2: 0.5227, 3: 12, 4: 50}, 0, 1.3995, 5e-3)])
cust(c, "v3rs", "3 voltmètres : RS", "cos = (U² - UR² - UB²) / (2 UR UB)",
     "Méthode des 3 voltmètres : on mesure U (total), UR (aux bornes de la résistance connue R1) et UB (aux bornes de la "
     "bobine). Le courant est I = UR / R1 et cos phi_B = (U² - UR² - UB²) / (2 UR UB). Alors RS = UB x cos phi_B / I.\n"
     "Laisse seulement RS vide.\n"
     "Ex : R1 = 440, UR = UB = 24 V, U = 34,4 V : RS = 12 Ohm.",
     [V("Rs", "Résist. bobine", "Ohm"), V("U", "Tension totale", "V"), V("UR", "Tension R1", "V"),
      V("UB", "Tension bobine", "V"), V("R1", "Résistance R1", "Ohm")],
     """if(u) return E_NOINV;
NEED(x[2]!=0&&x[3]!=0&&x[4]!=0);
float c=(x[1]*x[1]-x[2]*x[2]-x[3]*x[3])/(2.0f*x[2]*x[3]);
RNG(c>1.0f||c<-1.0f);
*o=x[3]*c*x[4]/x[2];
return E_NONE;""",
     lambda v: v[3] * ((v[1] ** 2 - v[2] ** 2 - v[3] ** 2) / (2 * v[2] * v[3])) * v[4] / v[2], [34.4, 24, 24, 440],
     noinv=[1, 2, 3, 4], anchors=[({1: 34.4, 2: 24, 3: 24, 4: 440}, 0, 11.98, 5e-3)])
cust(c, "v3ls", "3 voltmètres : LS", "Ls = UB x sin / (I x w)",
     "Même méthode que RS : avec cos phi_B = (U² - UR² - UB²) / (2 UR UB), sin phi_B = rac(1 - cos²) et I = UR / R1, on a "
     "Ls = UB x sin phi_B / (I x w).\n"
     "Laisse seulement Ls vide.\n"
     "Ex : R1 = 440, UR = UB = 24 V, U = 34,4 V, 50 Hz : Ls = 1,4 H.",
     [V("Ls", "Inductance", "H"), V("U", "Tension totale", "V"), V("UR", "Tension R1", "V"), V("UB", "Tension bobine", "V"),
      V("R1", "Résistance R1", "Ohm"), V("f", "Fréquence", "Hz")],
     """if(u) return E_NOINV;
NEED(x[2]!=0&&x[3]!=0&&x[4]!=0&&x[5]!=0);
float c=(x[1]*x[1]-x[2]*x[2]-x[3]*x[3])/(2.0f*x[2]*x[3]);
RNG(c>1.0f||c<-1.0f);
float s=SQRT(1.0f-c*c),i=x[2]/x[4];
*o=x[3]*s/(i*6.2831855f*x[5]);
return E_NONE;""",
     lambda v: v[3] * math.sqrt(1 - ((v[1] ** 2 - v[2] ** 2 - v[3] ** 2) / (2 * v[2] * v[3])) ** 2) / (v[2] / v[4] * TWOPI * v[5]),
     [34.4, 24, 24, 440, 50], noinv=[1, 2, 3, 4, 5], anchors=[({1: 34.4, 2: 24, 3: 24, 4: 440, 5: 50}, 0, 1.3999, 5e-3)])

# =============================================================== Puissances
c = chapter("Puissances", "Mono, tri, S P Q, relèvement du cos phi")

mono(c, "pmono", "Mono : P = U I cos phi", "P = U x I x cos phi",
     "Puissance active d'un récepteur monophasé, celle qui est réellement consommée et facturée.\n"
     "Ex : 230 V, 10 A, cos phi 0,8 : 1840 W.",
     [V("P", "Puissance active", "W"), V("U", "Tension", "V"), V("I", "Courant", "A"), V("cos", "cos phi", "")], 1,
     [1, 1, 1], [230, 10, 0.8], anchors=[({1: 230, 2: 10, 3: 0.8}, 0, 1840, 1e-4)])
mono(c, "smono", "Mono : S = U I", "S = U x I",
     "Puissance apparente : ce que le réseau doit fournir. Elle sert à dimensionner les câbles et les transformateurs.\n"
     "Ex : 230 V, 10 A : 2300 VA.",
     [V("S", "Puiss. apparente", "VA"), V("U", "Tension", "V"), V("I", "Courant", "A")], 1, [1, 1], [230, 10],
     anchors=[({1: 230, 2: 10}, 0, 2300, 1e-4)])
mono(c, "ptri", "Tri : P = rac(3) U I cos phi", "P = rac(3) x U x I x cos phi",
     "Puissance active d'un récepteur triphasé équilibré. U est la tension entre phases, I le courant de ligne.\n"
     "Ex : moteur 400 V, 13,53 A, cos phi 0,8 : 7,5 kW.",
     [V("P", "Puissance active", "W"), V("U", "Tension composée", "V"), V("I", "Courant ligne", "A"), V("cos", "cos phi", "")],
     SQ3, [1, 1, 1], [400, 13.53, 0.8], anchors=[({1: 400, 2: 13.53, 3: 0.8}, 0, 7500, 2e-3)])
mono(c, "stri", "Tri : S = rac(3) U I", "S = rac(3) x U x I",
     "Puissance apparente d'un système triphasé équilibré.\n"
     "Ex : 400 V, 100 A : 69,28 kVA.",
     [V("S", "Puiss. apparente", "VA"), V("U", "Tension composée", "V"), V("I", "Courant ligne", "A")], SQ3, [1, 1],
     [400, 100], anchors=[({1: 400, 2: 100}, 0, 69282, 1e-3)])
quad(c, "spq", "Triangle des puissances", "S² = P² + Q² + D²",
     "Relie la puissance apparente S, active P, réactive Q et déformante D. En sinusoïdal D = 0. Le facteur de puissance "
     "P / S s'affiche sous les cases (c'est cos phi si D = 0).\n"
     "Ex : P 1000 W, Q 750 var : S = 1250 VA, P/S = 0,8.",
     [V("S", "Puiss. apparente", "VA"), V("P", "Puiss. active", "W"), V("Q", "Puiss. réactive", "var"),
      V("D", "Puiss. déformante", "var", "0")], [1, 1, 1], [1000, 750, 100],
     aux=("P/S", "", "x[0]!=0?x[1]/x[0]:0.0f"), anchors=[({1: 1000, 2: 750, 3: 0}, 0, 1250, 1e-4)])
cust(c, "qmono", "Mono : Q = U I sin phi", "Q = U x I x sin phi",
     "Puissance réactive d'un récepteur monophasé : elle circule sans être consommée et charge les câbles. sin phi se "
     "déduit de cos phi.\n"
     "Ex : 230 V, 10 A, cos phi 0,8 : Q = 1380 var.",
     [V("Q", "Puiss. réactive", "var"), V("U", "Tension", "V"), V("I", "Courant", "A"), V("cos", "cos phi", "")],
     "return qsin(u,x,o,1.0f);", lambda v: v[1] * v[2] * math.sqrt(1 - v[3] ** 2), [230, 10, 0.8],
     anchors=[({1: 230, 2: 10, 3: 0.8}, 0, 1380, 1e-3)])
cust(c, "qtri", "Tri : Q = rac(3) U I sin phi", "Q = rac(3) x U x I x sin phi",
     "Puissance réactive d'un récepteur triphasé équilibré. sin phi se déduit de cos phi.\n"
     "Ex : 400 V, 13,53 A, cos phi 0,8 : Q = 5,625 kvar.",
     [V("Q", "Puiss. réactive", "var"), V("U", "Tension composée", "V"), V("I", "Courant ligne", "A"), V("cos", "cos phi", "")],
     "return qsin(u,x,o,1.7320508f);", lambda v: SQ3 * v[1] * v[2] * math.sqrt(1 - v[3] ** 2), [400, 13.53, 0.8],
     anchors=[({1: 400, 2: 13.53, 3: 0.8}, 0, 5625, 2e-3)])
cust(c, "relev", "Relèvement du cos phi", "Qc = P x (tan phi - tan phi')",
     "Puissance réactive des condensateurs à installer pour passer d'un cos phi à un cos phi' plus élevé (souvent 0,93) "
     "et éviter les pénalités d'énergie réactive.\n"
     "P en kW, Qc en kvar.\n"
     "Ex : 50 kW, cos phi 0,7 vers 0,93 : Qc = 31,3 kvar.",
     [V("Qc", "Condensateurs", "kvar"), V("P", "Puiss. active", "kW"), V("cos", "cos phi actuel", ""),
      V("cos'", "cos phi visé", "", "0.93")],
     """float Qc=x[0],P=x[1],c1=x[2],c2=x[3];
switch(u){
 case 0: RNG(c1<=0||c1>1||c2<=0||c2>1); *o=P*(tn(c1)-tn(c2)); break;
 case 1: {RNG(c1<=0||c1>1||c2<=0||c2>1); float d=tn(c1)-tn(c2); NEED(d!=0); *o=Qc/d;} break;
 case 2: {NEED(P!=0); RNG(c2<=0||c2>1); float t=tn(c2)+Qc/P; *o=1.0f/SQRT(1.0f+t*t);} break;
 default: {NEED(P!=0); RNG(c1<=0||c1>1); float t=tn(c1)-Qc/P; *o=1.0f/SQRT(1.0f+t*t);} break;}
return E_NONE;""",
     lambda v: v[1] * (math.sqrt(1 - v[2] ** 2) / v[2] - math.sqrt(1 - v[3] ** 2) / v[3]), [50, 0.7, 0.93],
     anchors=[({1: 50, 2: 0.7, 3: 0.93}, 0, 31.3, 2e-3)])
mono(c, "ccond", "Condensateurs en triangle", "C = Qc / (3 x w x U²)",
     "Capacité de chaque condensateur d'une batterie couplée en triangle sur un réseau triphasé. En étoile, il faut des "
     "condensateurs 3 fois plus gros.\n"
     "Qc en kvar, C en uF, U tension entre phases.\n"
     "Ex : 31,3 kvar, 400 V, 50 Hz : C = 207,8 uF.",
     [V("C", "Capacité", "uF"), V("Qc", "Condensateurs", "kvar"), V("f", "Fréquence", "Hz", "50"),
      V("U", "Tension composée", "V", "400")], 1e9 / (3 * TWOPI), [1, -1, -2], [31.3, 50, 400],
     anchors=[({1: 31.3, 2: 50, 3: 400}, 0, 207.8, 2e-3)])
mono(c, "imot", "Courant d'un moteur tri", "I = Pu / (rac(3) U cos phi x eta)",
     "Courant de ligne absorbé par un moteur triphasé à partir de sa puissance utile Pu (plaque signalétique), de son cos phi "
     "et de son rendement eta.\n"
     "Ex : 7,5 kW, 400 V, cos phi 0,8, eta 0,9 : I = 15 A.",
     [V("I", "Courant ligne", "A"), V("Pu", "Puiss. utile", "W"), V("U", "Tension composée", "V"), V("cos", "cos phi", ""),
      V("eta", "Rendement", "")], 1 / SQ3, [1, -1, -1, -1], [7500, 400, 0.8, 0.9],
     anchors=[({1: 7500, 2: 400, 3: 0.8, 4: 0.9}, 0, 15.03, 2e-3)])
mono(c, "uv", "Tensions : U = rac(3) V", "U = rac(3) x V",
     "Relation entre la tension composée U (entre deux phases) et la tension simple V (phase-neutre) d'un réseau "
     "triphasé équilibré.\n"
     "Ex : V = 230 V : U = 398 V (réseau 400 V).",
     [V("U", "Tension composée", "V"), V("V", "Tension simple", "V")], SQ3, [1], [230],
     anchors=[({1: 230}, 0, 398.37, 1e-3)])
mono(c, "ij", "Courants : I = rac(3) J", "I = rac(3) x J",
     "En couplage triangle, le courant de ligne I vaut rac(3) fois le courant dans un enroulement J. En étoile, I = J.\n"
     "Ex : J = 10 A : I = 17,3 A.",
     [V("I", "Courant ligne", "A"), V("J", "Courant phase", "A")], SQ3, [1], [10], anchors=[({1: 10}, 0, 17.32, 1e-3)])
lin(c, "wat", "Deux wattmètres", "Q = rac(3) x (P1 - P2)",
    "Mesure d'un système triphasé sans neutre avec deux wattmètres : P = P1 + P2 (s'affiche sous les cases) et "
    "Q = rac(3) x (P1 - P2).\n"
    "Ex : P1 = 3000 W, P2 = 1000 W : P = 4000 W, Q = 3464 var.",
    [V("Q", "Puiss. réactive", "var"), V("P1", "Wattmètre 1", "W"), V("P2", "Wattmètre 2", "W")], 0, [SQ3, -SQ3],
    [3000, 1000], aux=("P", "W", "x[1]+x[2]"), anchors=[({1: 3000, 2: 1000}, 0, 3464.1, 1e-3)])

# =============================================================== Energie et mecanique
c = chapter("Énergie et mécanique", "Travail, énergie, couple, rendement")

mono(c, "wp", "Travail du poids", "W = m x g x h",
     "Énergie à fournir pour monter une masse m d'une hauteur h (g = 9,81).\n"
     "Ex : 120 kg sur 35 m : 41 202 J.",
     [V("W", "Énergie", "J"), V("m", "Masse", "kg"), V("h", "Hauteur", "m")], 9.81, [1, 1], [120, 35],
     anchors=[({1: 120, 2: 35}, 0, 41202, 1e-4)])
mono(c, "ec", "Énergie cinétique", "Ec = 1/2 x m x v²",
     "Énergie d'une masse en mouvement. Pour un freinage : F = Ec / d. Pense à convertir km/h en m/s (divise par 3,6).\n"
     "Ex : 350 t à 125 km/h (34,72 m/s) : 211 MJ.",
     [V("Ec", "Énergie", "J"), V("m", "Masse", "kg"), V("v", "Vitesse", "m/s")], 0.5, [1, 2], [350000, 34.722],
     anchors=[({1: 350000, 2: 34.722}, 0, 2.1099e8, 1e-3)])
mono(c, "ecr", "Énergie cinétique rotation", "Ec = 1/2 x J x w²",
     "Énergie stockée dans une pièce qui tourne, de moment d'inertie J (volant, rotor).\n"
     "Ex : J = 0,5 kg.m², 100 rad/s : 2500 J.",
     [V("Ec", "Énergie", "J"), V("J", "Inertie", "kg.m²"), V("w", "Vitesse angul.", "rad/s")], 0.5, [1, 2], [0.5, 100],
     anchors=[({1: 0.5, 2: 100}, 0, 2500, 1e-4)])
mono(c, "wt", "Travail d'un couple", "W = T x theta",
     "Énergie fournie par un moteur de couple T sur un angle theta (1 tour = 6,283 rad).\n"
     "Ex : 150 N.m sur 10,5 tours (65,97 rad) : 9896 J.",
     [V("W", "Énergie", "J"), V("T", "Couple", "N.m"), V("th", "Angle", "rad")], 1, [1, 1], [150, 65.973],
     anchors=[({1: 150, 2: 65.973}, 0, 9896, 1e-3)])
mono(c, "pet", "Puissance et énergie", "P = E / t",
     "Puissance moyenne = énergie échangée divisée par la durée. En Wh et h, on obtient des W.\n"
     "Ex : 12 kWh en 4 h : 3 kW.",
     [V("P", "Puissance", "W"), V("E", "Énergie", "J"), V("t", "Durée", "s")], 1, [1, -1], [3.6e6, 3600],
     anchors=[({1: 3.6e6, 2: 3600}, 0, 1000, 1e-4)])
mono(c, "pfv", "Puissance : P = F x v", "P = F x v",
     "Puissance mécanique d'une force F qui déplace sa charge à la vitesse v.\n"
     "Ex : 117 kN à 34,7 m/s : 4,06 MW.",
     [V("P", "Puissance", "W"), V("F", "Force", "N"), V("v", "Vitesse", "m/s")], 1, [1, 1], [1000, 5],
     anchors=[({1: 1000, 2: 5}, 0, 5000, 1e-4)])
mono(c, "ptw", "Puissance : P = T x w", "P = T x w",
     "Puissance d'un arbre qui tourne : couple multiplié par la vitesse angulaire (en rad/s).\n"
     "Ex : 64,5 N.m à 155 rad/s : 10 kW.",
     [V("P", "Puissance", "W"), V("T", "Couple", "N.m"), V("w", "Vitesse angul.", "rad/s")], 1, [1, 1], [64.5, 155],
     anchors=[({1: 64.5, 2: 155}, 0, 9997.5, 1e-3)])
mono(c, "wn", "Vitesse angulaire", "w = 2 x pi x N / 60",
     "Convertit une vitesse en tr/min (plaque moteur) en rad/s (formules de puissance et de couple).\n"
     "Ex : 1480 tr/min : 155 rad/s.",
     [V("w", "Vitesse angul.", "rad/s"), V("N", "Vitesse", "tr/min")], TWOPI / 60, [1], [1480],
     anchors=[({1: 1480}, 0, 154.986, 1e-3)])
mono(c, "vwr", "Vitesse d'une roue", "v = w x R",
     "Vitesse d'avance d'un véhicule ou d'un tapis, déduite de la rotation de la roue de rayon R (en m).\n"
     "Ex : 20 rad/s, R = 0,3 m : 6 m/s (21,6 km/h).",
     [V("v", "Vitesse", "m/s"), V("w", "Vitesse angul.", "rad/s"), V("R", "Rayon", "m")], 1, [1, 1], [20, 0.3],
     anchors=[({1: 20, 2: 0.3}, 0, 6, 1e-4)])
mono(c, "eta", "Rendement", "eta = Pu / Pa",
     "Rapport de la puissance utile à la puissance absorbée. Pour une chaîne, on multiplie les rendements de chaque élément.\n"
     "Ex : 7,5 kW utiles pour 8,33 kW absorbés : 0,9.",
     [V("eta", "Rendement", ""), V("Pu", "Puiss. utile", "W"), V("Pa", "Puiss. absorbée", "W")], 1, [1, -1], [7500, 8333],
     anchors=[({1: 7500, 2: 8333}, 0, 0.9, 1e-3)])
mono(c, "lev", "Levage", "P = m x g x V / eta",
     "Puissance du moteur d'un treuil ou d'un monte-charge qui monte la masse m à la vitesse V avec le rendement eta.\n"
     "Ex : 120 kg à 0,3684 m/s (35 m en 95 s), eta 1 : 433,7 W.",
     [V("P", "Puissance", "W"), V("m", "Masse", "kg"), V("V", "Vitesse", "m/s"), V("eta", "Rendement", "", "1")], 9.81,
     [1, 1, -1], [120, 0.36842, 0.8], anchors=[({1: 120, 2: 0.36842, 3: 1}, 0, 433.7, 2e-3)])
mono(c, "pomp", "Pompage", "P = q x g x h / eta",
     "Puissance d'une pompe : q est le débit en litres par seconde (1 litre d'eau = 1 kg), h la hauteur de refoulement.\n"
     "Ex : 5 l/s sur 20 m, eta 0,7 : 1401 W.",
     [V("P", "Puissance", "W"), V("q", "Débit", "l/s"), V("h", "Hauteur", "m"), V("eta", "Rendement", "")], 9.81, [1, 1, -1],
     [5, 20, 0.7], anchors=[({1: 5, 2: 20, 3: 0.7}, 0, 1401.4, 2e-3)])
mono(c, "hyd", "Puissance hydraulique", "P = Qv x p",
     "Puissance transportée par un fluide : débit volumique en m3/s multiplié par la pression en Pa (1 bar = 100 000 Pa).\n"
     "Ex : 0,01 m3/s sous 5 bar : 5000 W.",
     [V("P", "Puissance", "W"), V("Qv", "Débit", "m3/s"), V("p", "Pression", "Pa")], 1, [1, 1], [0.01, 500000],
     anchors=[({1: 0.01, 2: 500000}, 0, 5000, 1e-4)])
mono(c, "fd", "Freinage : force", "F = Ec / d",
     "Force moyenne de freinage nécessaire pour dissiper l'énergie cinétique Ec sur la distance d.\n"
     "Ex : 211 MJ sur 1800 m : 117,2 kN.",
     [V("F", "Force", "N"), V("Ec", "Énergie", "J"), V("d", "Distance", "m")], 1, [1, -1], [2.11e8, 1800],
     anchors=[({1: 2.11e8, 2: 1800}, 0, 117222, 1e-3)])
mono(c, "red", "Réducteur : couple", "CC = eta x CM / K",
     "Couple à la sortie d'un réducteur (ou d'un engrenage, d'une poulie). K = vitesse de sortie / vitesse du moteur : si le "
     "réducteur ralentit (K < 1), le couple augmente.\n"
     "Ex : CM = 10 N.m, K = 0,1, eta 0,9 : 90 N.m.",
     [V("CC", "Couple sortie", "N.m"), V("eta", "Rendement", ""), V("CM", "Couple moteur", "N.m"),
      V("K", "Rapport K", "")], 1, [1, 1, -1], [0.9, 10, 0.1], anchors=[({1: 0.9, 2: 10, 3: 0.1}, 0, 90, 1e-4)])
cust(c, "jram", "Inertie ramenée au moteur", "J = JM + JC / K²",
     "Moment d'inertie total vu par l'arbre du moteur : celui du moteur plus celui de la charge ramené par le rapport de "
     "réduction K (vitesse charge / vitesse moteur).\n"
     "Ex : JM 0,02, JC 2, K 0,1 : J = 200,02 kg.m².",
     [V("J", "Inertie totale", "kg.m²"), V("JM", "Inertie moteur", "kg.m²"), V("JC", "Inertie charge", "kg.m²"),
      V("K", "Rapport K", "")],
     """switch(u){
 case 0: NEED(x[3]!=0); *o=x[1]+x[2]/(x[3]*x[3]); break;
 case 1: NEED(x[3]!=0); *o=x[0]-x[2]/(x[3]*x[3]); break;
 case 2: *o=(x[0]-x[1])*x[3]*x[3]; break;
 default: {float d=x[0]-x[1]; NEED(d!=0); d=x[2]/d; RNG(d<0); *o=SQRT(d);} break;}
return E_NONE;""", lambda v: v[1] + v[2] / v[3] ** 2, [0.02, 2, 0.1], anchors=[({1: 0.02, 2: 2, 3: 0.1}, 0, 200.02, 1e-4)])
cust(c, "tacc", "Temps d'accélération", "t = J x w / (Cm - Cr)",
     "Durée pour amener une inertie J à la vitesse w avec un couple moteur Cm constant, contre un couple résistant Cr. "
     "Vient de Cm - Cr = J x dw/dt.\n"
     "Ex : J 0,5, w 100 rad/s, Cm 20, Cr 10 : 5 s.",
     [V("t", "Durée", "s"), V("J", "Inertie", "kg.m²"), V("w", "Vitesse finale", "rad/s"), V("Cm", "Couple moteur", "N.m"),
      V("Cr", "Couple résist.", "N.m")],
     """switch(u){
 case 0: {float d=x[3]-x[4]; NEED(d!=0); *o=x[1]*x[2]/d;} break;
 case 1: NEED(x[2]!=0); *o=x[0]*(x[3]-x[4])/x[2]; break;
 case 2: NEED(x[1]!=0); *o=x[0]*(x[3]-x[4])/x[1]; break;
 case 3: NEED(x[0]!=0); *o=x[1]*x[2]/x[0]+x[4]; break;
 default: NEED(x[0]!=0); *o=x[3]-x[1]*x[2]/x[0]; break;}
return E_NONE;""", lambda v: v[1] * v[2] / (v[3] - v[4]), [0.5, 100, 20, 10],
     anchors=[({1: 0.5, 2: 100, 3: 20, 4: 10}, 0, 5, 1e-4)])
