from dsl import *
import dsl, math

SQ3, SQ2, TWOPI, PI = dsl.SQ3, dsl.SQ2, dsl.TWOPI, dsl.PI

# =============================================================== Magnetisme
c = chapter("Magnétisme", "Hopkinson, réluctance, Boucherot")

mono(c, "hop", "Loi d'Hopkinson", "N x I = R x Phi",
     "Équivalent magnétique de la loi d'Ohm : la force magnétomotrice N x I (en A.tr) crée le flux Phi à travers la "
     "réluctance R du circuit.\n"
     "Ex : 500 spires, 2 A, R = 2e5 A/Wb : Phi = 5 mWb.",
     [V("Phi", "Flux", "Wb"), V("N", "Nb de spires", ""), V("I", "Courant", "A"), V("R", "Réluctance", "A/Wb")], 1,
     [1, 1, -1], [500, 2, 2e5], anchors=[({1: 500, 2: 2, 3: 2e5}, 0, 5e-3, 1e-4)])
mono(c, "relu", "Réluctance d'un tronçon", "R = l / (mu0 x mur x S)",
     "Réluctance d'une portion de circuit magnétique de longueur l et de section S (en cm²). mu0 = 4 pi 1e-7. Dans l'air "
     "(entrefer) mur = 1. Les réluctances en série s'additionnent.\n"
     "Ex : l = 0,5 m, mur = 2000, S = 10 cm² : R = 1,99e5 A/Wb.",
     [V("R", "Réluctance", "A/Wb"), V("l", "Longueur", "m"), V("mur", "Perméab. rel.", ""), V("S", "Section", "cm²")],
     1e4 / (4e-7 * PI), [1, -1, -1], [0.5, 2000, 10], anchors=[({1: 0.5, 2: 2000, 3: 10}, 0, 198944, 1e-3)])
mono(c, "bind", "Induction magnétique", "B = Phi / S",
     "Induction (densité de flux) dans une section S (en m²). Un fer saturé vers 1,5 à 1,8 T.\n"
     "Ex : 1,5 mWb sur 10 cm² (0,001 m²) : 1,5 T.",
     [V("B", "Induction", "T"), V("Phi", "Flux", "Wb"), V("S", "Section", "m²")], 1, [1, -1], [1.5e-3, 1e-3],
     anchors=[({1: 1.5e-3, 2: 1e-3}, 0, 1.5, 1e-4)])
mono(c, "hexc", "Champ d'excitation", "H = N x I / l",
     "Théorème d'Ampère sur un circuit de longueur moyenne l : le champ H (A/m) ne dépend que du bobinage, B = mu0 mur H.\n"
     "Ex : 500 spires, 2 A, 0,5 m : 2000 A/m.",
     [V("H", "Champ", "A/m"), V("N", "Nb de spires", ""), V("I", "Courant", "A"), V("l", "Longueur", "m")], 1, [1, 1, -1],
     [500, 2, 0.5], anchors=[({1: 500, 2: 2, 3: 0.5}, 0, 2000, 1e-4)])
mono(c, "bouch", "Formule de Boucherot", "U = 4,44 x N x f x B x S",
     "Relie la tension efficace d'une bobine ou d'un transformateur au nombre de spires N, à la fréquence f, à l'induction "
     "maximale B (en T) et à la section du circuit S (en cm²).\n"
     "Ex : 230 V, 50 Hz, 1,5 T, 10 cm² : N = 691 spires.",
     [V("U", "Tension eff.", "V"), V("N", "Nb de spires", ""), V("f", "Fréquence", "Hz", "50"), V("B", "Induction max", "T"),
      V("S", "Section", "cm²")], 4.44e-4, [1, 1, 1, 1], [691, 50, 1.5, 10], anchors=[({0: 230, 2: 50, 3: 1.5, 4: 10}, 1, 690.7, 2e-3)])

# =============================================================== Transformateurs
c = chapter("Transformateurs", "Mono et triphasé, essais, rendement")

mono(c, "mtr", "Rapport de transformation", "m = U2 / U1",
     "Rapport des tensions à vide, égal au rapport des nombres de spires N2 / N1. m < 1 : abaisseur.\n"
     "Triphasé : couplage Yy ou Dd : m = N2 / N1 ; Dy : m = rac(3) x N2 / N1 ; Yd : m = N2 / (rac(3) x N1). Ici U1 et U2 sont "
     "les tensions entre phases.\n"
     "Ex : 2200 V vers 230 V : m = 0,1045.",
     [V("m", "Rapport", ""), V("U2", "Tension secondaire", "V"), V("U1", "Tension primaire", "V")], 1, [1, -1], [230, 2200],
     anchors=[({1: 230, 2: 2200}, 0, 0.104545, 1e-3)])
mono(c, "i12", "Courants (transfo parfait)", "I1 = m x I2",
     "Pour un transformateur parfait, les puissances apparentes sont égales : U1 I1 = U2 I2, donc I1 = m x I2. Un "
     "abaisseur a un courant secondaire plus grand.\n"
     "Ex : m = 0,1045, I2 = 200 A : I1 = 20,9 A.",
     [V("I1", "Courant primaire", "A"), V("m", "Rapport", ""), V("I2", "Courant second.", "A")], 1, [1, 1], [0.1045, 200],
     anchors=[({1: 0.1045, 2: 200}, 0, 20.9, 1e-3)])
mono(c, "p10", "Essai à vide : P10", "P10 = U1 x I10 x cos phi10",
     "À vide, la puissance absorbée est presque toute en pertes fer (les pertes Joule sont négligeables). Elle donne aussi "
     "le cos phi à vide.\n"
     "Ex : 2200 V, 0,5 A, cos phi 0,2 : P10 = 220 W.",
     [V("P10", "Puiss. à vide", "W"), V("U1", "Tension primaire", "V"), V("I10", "Courant à vide", "A"),
      V("cos", "cos phi10", "")], 1, [1, 1, 1], [2200, 0.5, 0.2], anchors=[({1: 2200, 2: 0.5, 3: 0.2}, 0, 220, 1e-4)])
mono(c, "rfer", "Résistance des pertes fer", "Rf = U1² / P10",
     "Résistance placée en parallèle sur le primaire pour représenter les pertes fer mesurées à vide.\n"
     "Ex : 2200 V, 220 W : Rf = 22 000 Ohm.",
     [V("Rf", "Résistance fer", "Ohm"), V("U1", "Tension primaire", "V"), V("P10", "Pertes fer", "W")], 1, [2, -1],
     [2200, 220], anchors=[({1: 2200, 2: 220}, 0, 22000, 1e-4)])
mono(c, "xm", "Réactance magnétisante", "Xm = U1² / Q10",
     "Réactance en parallèle représentant la magnétisation du circuit. Q10 = rac(S10² - P10²) à vide (triangle des "
     "puissances).\n"
     "Ex : 2200 V, Q10 = 1078 var : Xm = 4490 Ohm.",
     [V("Xm", "Réact. magnét.", "Ohm"), V("U1", "Tension primaire", "V"), V("Q10", "Puiss. réactive", "var")], 1, [2, -1],
     [2200, 1078], anchors=[({1: 2200, 2: 1078}, 0, 4489.8, 1e-3)])
mono(c, "rscc", "Essai en court-circuit : Rs", "Rs = P1cc / I2cc²",
     "En court-circuit sous tension réduite, la puissance absorbée représente les pertes Joule : elle donne la résistance "
     "Rs ramenée au secondaire.\n"
     "Ex : 1500 W, 200 A : Rs = 0,0375 Ohm.",
     [V("Rs", "Résist. ramenée", "Ohm"), V("P1cc", "Puiss. court-circ.", "W"), V("I2cc", "Courant second.", "A")], 1, [1, -2],
     [1500, 200], anchors=[({1: 1500, 2: 200}, 0, 0.0375, 1e-4)])
mono(c, "zscc", "Essai en court-circuit : Zs", "Zs = m x U1cc / I2cc",
     "Impédance ramenée au secondaire, à partir de la tension primaire réduite U1cc qui fait circuler le courant "
     "nominal I2cc.\n"
     "Ex : m = 0,1045, 130 V, 200 A : Zs = 0,0680 Ohm.",
     [V("Zs", "Impédance ramenée", "Ohm"), V("m", "Rapport", ""), V("U1cc", "Tension cc", "V"),
      V("I2cc", "Courant second.", "A")], 1, [1, 1, -1], [0.10455, 130, 200], anchors=[({1: 0.10455, 2: 130, 3: 200}, 0, 0.06796, 1e-3)])
quad(c, "xs", "Réactance de fuites Xs", "Xs = rac(Zs² - Rs²)",
     "Réactance de fuites ramenée au secondaire. Avec Rs, elle complète le schéma équivalent de Kapp.\n"
     "Ex : Zs = 0,068 Ohm, Rs = 0,0375 Ohm : Xs = 0,0567 Ohm.",
     [V("Xs", "Réactance fuites", "Ohm"), V("Zs", "Impédance", "Ohm"), V("Rs", "Résistance", "Ohm")], [1, -1], [0.068, 0.0375],
     anchors=[({1: 0.068, 2: 0.0375}, 0, 0.056708, 1e-3)])
cust(c, "du2", "Chute de tension au secondaire", "dU2 = I2 (Rs cos + Xs sin)",
     "Baisse de la tension secondaire entre le fonctionnement à vide et en charge (charge inductive). Elle dépend du cos phi "
     "de la charge. Laisse dU2, I2, Rs ou Xs vide.\n"
     "Ex : 200 A, Rs 0,0375, Xs 0,0567, cos phi 0,8 : dU2 = 12,8 V.",
     [V("dU2", "Chute de tension", "V"), V("I2", "Courant second.", "A"), V("Rs", "Résistance", "Ohm"),
      V("Xs", "Réactance", "Ohm"), V("cos", "cos phi charge", "")],
     """if(u==4) return E_NOINV;
float c=x[4];
RNG(c>1.0f||c<-1.0f);
float s=SQRT(1.0f-c*c);
switch(u){
 case 0: *o=x[1]*(x[2]*c+x[3]*s); break;
 case 1: {float d=x[2]*c+x[3]*s; NEED(d!=0); *o=x[0]/d;} break;
 case 2: NEED(c!=0&&x[1]!=0); *o=(x[0]/x[1]-x[3]*s)/c; break;
 default: NEED(s!=0&&x[1]!=0); *o=(x[0]/x[1]-x[2]*c)/s; break;}
return E_NONE;""", lambda v: v[1] * (v[2] * v[4] + v[3] * math.sqrt(1 - v[4] ** 2)), [200, 0.0375, 0.0567, 0.8], noinv=[4],
     anchors=[({1: 200, 2: 0.0375, 3: 0.0567, 4: 0.8}, 0, 12.8, 5e-3)])
cust(c, "etatr", "Rendement d'un transformateur", "eta = P2 / (P2 + Pfer + Pj)",
     "Rendement à une charge donnée : P2 = U2 I2 cos phi2 est la puissance fournie, Pfer les pertes fer (essai à vide) et "
     "Pj les pertes Joule (Rs x I2²).\n"
     "Ex : P2 = 36,8 kW, Pfer 220 W, Pj 1500 W : eta = 0,955.",
     [V("eta", "Rendement", ""), V("P2", "Puiss. fournie", "W"), V("Pfer", "Pertes fer", "W"), V("Pj", "Pertes Joule", "W")],
     """switch(u){
 case 0: {float d=x[1]+x[2]+x[3]; NEED(d!=0); *o=x[1]/d;} break;
 case 1: {float d=1.0f-x[0]; NEED(d!=0); *o=x[0]*(x[2]+x[3])/d;} break;
 case 2: NEED(x[0]!=0); *o=x[1]/x[0]-x[1]-x[3]; break;
 default: NEED(x[0]!=0); *o=x[1]/x[0]-x[1]-x[2]; break;}
return E_NONE;""", lambda v: v[1] / (v[1] + v[2] + v[3]), [36800, 220, 1500],
     anchors=[({1: 36800, 2: 220, 3: 1500}, 0, 0.9553, 1e-3)])
mono(c, "intr", "Tri : courant nominal", "In = Sn / (rac(3) x U20)",
     "Courant nominal secondaire d'un transformateur triphasé de puissance apparente Sn, U20 étant la tension entre phases "
     "à vide du secondaire.\n"
     "Ex : 1000 kVA, 410 V : In = 1408 A.",
     [V("In", "Courant nominal", "A"), V("Sn", "Puiss. apparente", "VA"), V("U20", "Tension second.", "V")], 1 / SQ3, [1, -1],
     [1e6, 410], anchors=[({1: 1e6, 2: 410}, 0, 1408.2, 1e-3)])
mono(c, "ztr", "Tri : impédance Zt", "Zt = ucc x U20² / Sn",
     "Impédance d'un transformateur triphasé ramenée au secondaire, à partir de sa tension de court-circuit ucc (en fraction : "
     "5 % = 0,05). Sert au calcul des courants de court-circuit.\n"
     "Ex : ucc 0,05, 410 V, 1000 kVA : Zt = 8,4 mOhm.",
     [V("Zt", "Impédance", "Ohm"), V("ucc", "Tension cc", ""), V("U20", "Tension second.", "V"),
      V("Sn", "Puiss. apparente", "VA")], 1, [1, 2, -1], [0.05, 410, 1e6], anchors=[({1: 0.05, 2: 410, 3: 1e6}, 0, 0.0084, 1e-3)])
mono(c, "rtr", "Tri : résistance Rt", "Rt = Pcu x U20² / Sn²",
     "Résistance d'un transformateur triphasé ramenée au secondaire, à partir de ses pertes cuivre (ou Joule) nominales Pcu. "
     "Ensuite Xt = rac(Zt² - Rt²).\n"
     "Ex : Pcu 10 kW, 410 V, 1000 kVA : Rt = 1,68 mOhm.",
     [V("Rt", "Résistance", "Ohm"), V("Pcu", "Pertes cuivre", "W"), V("U20", "Tension second.", "V"),
      V("Sn", "Puiss. apparente", "VA")], 1, [1, 2, -2], [10000, 410, 1e6], anchors=[({1: 10000, 2: 410, 3: 1e6}, 0, 0.001681, 1e-3)])
mono(c, "icctr", "Icc aux bornes du transfo", "Icc = In / ucc",
     "Courant de court-circuit triphasé juste en aval d'un transformateur (réseau amont supposé infiniment puissant). "
     "ucc en fraction.\n"
     "Ex : In 1408 A, ucc 0,05 : 28,2 kA.",
     [V("Icc", "Courant cc", "A"), V("In", "Courant nominal", "A"), V("ucc", "Tension cc", "")], 1, [1, -1], [1408, 0.05],
     anchors=[({1: 1408, 2: 0.05}, 0, 28160, 1e-3)])

# =============================================================== MCC
c = chapter("Machine à courant continu", "f.é.m., couple, induit, rendement")

mono(c, "mcce", "F.é.m. de la machine", "E = kPhi x w",
     "Force électromotrice induite : proportionnelle à la vitesse et au flux. kPhi (en V.s/rad) est constant pour un moteur "
     "à aimants ou à excitation constante.\n"
     "Ex : kPhi 1,4, 157 rad/s (1500 tr/min) : E = 220 V.",
     [V("E", "F.é.m.", "V"), V("kPhi", "Constante kPhi", "V.s/rad"), V("w", "Vitesse angul.", "rad/s")], 1, [1, 1], [1.4, 157.08],
     anchors=[({1: 1.4, 2: 157.08}, 0, 219.9, 1e-3)])
mono(c, "mcct", "Couple électromagnétique", "Tem = kPhi x I",
     "Couple développé : proportionnel au courant d'induit. Avec la même constante kPhi que pour la f.é.m. (en N.m/A).\n"
     "Ex : kPhi 1,4, I = 20 A : Tem = 28 N.m.",
     [V("Tem", "Couple", "N.m"), V("kPhi", "Constante kPhi", "V.s/rad"), V("I", "Courant induit", "A")], 1, [1, 1], [1.4, 20],
     anchors=[({1: 1.4, 2: 20}, 0, 28, 1e-4)])
mono(c, "mccp", "Puissance électromagnétique", "Pem = E x I",
     "Puissance convertie de l'électrique au mécanique dans l'induit : Pem = E x I = Tem x w.\n"
     "Ex : E 230 V, I 20 A : 4600 W.",
     [V("Pem", "Puiss. électromag.", "W"), V("E", "F.é.m.", "V"), V("I", "Courant induit", "A")], 1, [1, 1], [230, 20],
     anchors=[({1: 230, 2: 20}, 0, 4600, 1e-4)])
cust(c, "mccu", "Induit : U = E + R I", "U = E + R x I",
     "Équation de l'induit d'un moteur : la tension appliquée compense la f.é.m. et la chute dans la résistance d'induit. "
     "Au démarrage E = 0 donc I = U / R : très élevé.\n"
     "Ex : E 230 V, R 0,5 Ohm, I 20 A : U = 240 V.",
     [V("U", "Tension induit", "V"), V("E", "F.é.m.", "V"), V("R", "Résist. induit", "Ohm"), V("I", "Courant induit", "A")],
     """switch(u){
 case 0: *o=x[1]+x[2]*x[3]; break;
 case 1: *o=x[0]-x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[0]-x[1])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[0]-x[1])/x[2]; break;}
return E_NONE;""", lambda v: v[1] + v[2] * v[3], [230, 0.5, 20], anchors=[({1: 230, 2: 0.5, 3: 20}, 0, 240, 1e-4)])
mono(c, "mccw0", "Vitesse à vide", "w0 = U / kPhi",
     "Vitesse maximale du moteur à vide (I = 0, donc E = U). Elle se règle avec la tension d'induit.\n"
     "Ex : 240 V, kPhi 1,4 : 171,4 rad/s.",
     [V("w0", "Vitesse à vide", "rad/s"), V("U", "Tension induit", "V"), V("kPhi", "Constante kPhi", "V.s/rad")], 1, [1, -1],
     [240, 1.4], anchors=[({1: 240, 2: 1.4}, 0, 171.43, 1e-3)])
lin(c, "mccpt", "Couple utile", "Tu = Tem - Tp",
    "Le couple sur l'arbre est le couple électromagnétique diminué du couple de pertes (frottements, pertes fer, appelé "
    "pertes collectives).\n"
    "Ex : Tem 29,3 N.m, Tp 2 N.m : Tu = 27,3 N.m.",
    [V("Tu", "Couple utile", "N.m"), V("Tem", "Couple électromag.", "N.m"), V("Tp", "Couple de pertes", "N.m")], 0, [1, -1],
    [29.3, 2], anchors=[({1: 29.3, 2: 2}, 0, 27.3, 1e-4)])
mono(c, "mccet", "Rendement du moteur", "eta = Pu / (U x I)",
     "Rapport de la puissance utile à la puissance électrique absorbée par l'induit (ajoute l'excitation si elle est séparée : "
     "Pa = U I + ue ie).\n"
     "Ex : Pu 4200 W, 240 V, 20 A : eta = 0,875.",
     [V("eta", "Rendement", ""), V("Pu", "Puiss. utile", "W"), V("U", "Tension induit", "V"), V("I", "Courant induit", "A")], 1,
     [1, -1, -1], [4200, 240, 20], anchors=[({1: 4200, 2: 240, 3: 20}, 0, 0.875, 1e-4)])
mono(c, "mccid", "Courant de démarrage", "Id = U / R",
     "Au démarrage, la vitesse est nulle et E = 0 : le courant n'est limité que par R. On démarre donc sous tension réduite "
     "(hacheur, redresseur commandé) pour garder Id inférieur à 1,5 In environ.\n"
     "Ex : 240 V, R 0,5 Ohm : 480 A.",
     [V("Id", "Courant démarrage", "A"), V("U", "Tension induit", "V"), V("R", "Résist. induit", "Ohm")], 1, [1, -1],
     [240, 0.5], anchors=[({1: 240, 2: 0.5}, 0, 480, 1e-4)])

# =============================================================== Hacheurs
c = chapter("Hacheurs", "Série, 4 quadrants, élévateur")

mono(c, "alpha", "Rapport cyclique", "alpha = Ton / T",
     "Fraction de la période T pendant laquelle l'interrupteur est fermé. Entre 0 et 1.\n"
     "Ex : Ton = 30 us, T = 100 us (10 kHz) : 0,3.",
     [V("alpha", "Rapport cyclique", ""), V("Ton", "Durée fermé", "s"), V("T", "Période", "s")], 1, [1, -1], [30e-6, 100e-6],
     anchors=[({1: 30e-6, 2: 100e-6}, 0, 0.3, 1e-4)])
mono(c, "hser", "Hacheur série", "<u> = alpha x E",
     "Hacheur abaisseur : la tension moyenne aux bornes de la charge est le rapport cyclique fois la tension d'entrée. Sert à "
     "régler la vitesse d'un moteur à courant continu.\n"
     "Ex : alpha 0,5 et E 48 V : 24 V.",
     [V("Um", "Tension moyenne", "V"), V("alpha", "Rapport cyclique", ""), V("E", "Tension entrée", "V")], 1, [1, 1], [0.5, 48],
     anchors=[({1: 0.5, 2: 48}, 0, 24, 1e-4)])
cust(c, "hond", "Ondulation du courant", "dI = alpha (1 - alpha) E / (L f)",
     "Ondulation crête à crête du courant dans la charge d'un hacheur série, pour une inductance L (H) et une fréquence de "
     "hachage f. Sert à choisir L pour limiter dI.\n"
     "Si alpha est inconnu, la calculatrice donne la valeur inférieure à 0,5 (il y en a deux).\n"
     "Ex : alpha 0,3, E 48 V, L 1 mH, 10 kHz : dI = 1,008 A.",
     [V("dI", "Ondulation", "A"), V("alpha", "Rapport cyclique", ""), V("E", "Tension entrée", "V"), V("L", "Inductance", "H"),
      V("f", "Fréquence", "Hz")],
     """switch(u){
 case 0: NEED(x[3]*x[4]!=0); *o=x[1]*(1.0f-x[1])*x[2]/(x[3]*x[4]); break;
 case 1: {NEED(x[2]!=0); float k=x[0]*x[3]*x[4]/x[2]; RNG(k<0||k>0.25f); *o=(1.0f-SQRT(1.0f-4.0f*k))*0.5f;} break;
 case 2: {float a=x[1]*(1.0f-x[1]); NEED(a!=0); *o=x[0]*x[3]*x[4]/a;} break;
 case 3: {float a=x[1]*(1.0f-x[1]); NEED(a!=0&&x[0]*x[4]!=0); *o=a*x[2]/(x[0]*x[4]);} break;
 default: {float a=x[1]*(1.0f-x[1]); NEED(a!=0&&x[0]*x[3]!=0); *o=a*x[2]/(x[0]*x[3]);} break;}
return E_NONE;""", lambda v: v[1] * (1 - v[1]) * v[2] / (v[3] * v[4]), [0.3, 48, 1e-3, 1e4],
     anchors=[({1: 0.3, 2: 48, 3: 1e-3, 4: 1e4}, 0, 1.008, 1e-3)])
mono(c, "hondmax", "Ondulation maximale", "dImax = E / (4 L f)",
     "L'ondulation est maximale pour alpha = 0,5. On dimensionne l'inductance de lissage pour ce cas le plus défavorable.\n"
     "Ex : E 48 V, L 1 mH, 10 kHz : dImax = 1,2 A.",
     [V("dI", "Ondulation max", "A"), V("E", "Tension entrée", "V"), V("L", "Inductance", "H"), V("f", "Fréquence", "Hz")], 0.25,
     [1, -1, -1], [48, 1e-3, 1e4], anchors=[({1: 48, 2: 1e-3, 3: 1e4}, 0, 1.2, 1e-4)])
cust(c, "h4q", "Hacheur 4 quadrants", "<u> = (2 alpha - 1) x E",
     "Hacheur en pont : la tension moyenne change de signe avec alpha. Pour alpha > 0,5 elle est positive, en dessous elle est "
     "négative : le moteur tourne dans les deux sens et peut freiner en renvoyant de l'énergie.\n"
     "Ex : alpha 0,75, E 48 V : 24 V ; alpha 0,25 : -24 V.",
     [V("Um", "Tension moyenne", "V"), V("alpha", "Rapport cyclique", ""), V("E", "Tension entrée", "V")],
     """switch(u){
 case 0: *o=(2.0f*x[1]-1.0f)*x[2]; break;
 case 1: NEED(x[2]!=0); *o=(x[0]/x[2]+1.0f)*0.5f; break;
 default: {float d=2.0f*x[1]-1.0f; NEED(d!=0); *o=x[0]/d;} break;}
return E_NONE;""", lambda v: (2 * v[1] - 1) * v[2], [0.75, 48], anchors=[({1: 0.75, 2: 48}, 0, 24, 1e-4)])
cust(c, "hboost", "Hacheur élévateur", "Vs = E / (1 - alpha)",
     "Hacheur parallèle (boost) : la tension de sortie est supérieure à l'entrée. Plus alpha est proche de 1, plus la "
     "tension monte, mais le rendement chute.\n"
     "Ex : E 24 V, alpha 0,5 : Vs = 48 V.",
     [V("Vs", "Tension sortie", "V"), V("E", "Tension entrée", "V"), V("alpha", "Rapport cyclique", "")],
     """switch(u){
 case 0: {float d=1.0f-x[2]; NEED(d!=0); *o=x[1]/d;} break;
 case 1: *o=x[0]*(1.0f-x[2]); break;
 default: NEED(x[0]!=0); *o=1.0f-x[1]/x[0]; break;}
return E_NONE;""", lambda v: v[1] / (1 - v[2]), [24, 0.5], anchors=[({1: 24, 2: 0.5}, 0, 48, 1e-4)])
mono(c, "hbooi", "Élévateur : ondulation", "dI = alpha x E / (L x f)",
     "Ondulation du courant dans l'inductance d'un hacheur élévateur. Pendant la conduction (alpha x T) la tension E est "
     "appliquée à L.\n"
     "Ex : alpha 0,5, E 24 V, L 1 mH, 20 kHz : dI = 0,6 A.",
     [V("dI", "Ondulation", "A"), V("alpha", "Rapport cyclique", ""), V("E", "Tension entrée", "V"), V("L", "Inductance", "H"),
      V("f", "Fréquence", "Hz")], 1, [1, 1, -1, -1], [0.5, 24, 1e-3, 2e4], anchors=[({1: 0.5, 2: 24, 3: 1e-3, 4: 2e4}, 0, 0.6, 1e-4)])

# =============================================================== Redresseurs
c = chapter("Redresseurs", "Tension moyenne : mono et triphasé")

mono(c, "rp1", "Une diode : P1", "<u> = V x rac(2) / pi",
     "Redressement simple alternance : seule l'alternance positive passe. V est la tension efficace de la source.\n"
     "Ex : 230 V : 103,5 V.",
     [V("Um", "Tension moyenne", "V"), V("V", "Tension eff.", "V")], SQ2 / PI, [1], [230], anchors=[({1: 230}, 0, 103.5, 1e-3)])
mono(c, "rpd2", "Pont PD2 (Graetz)", "<u> = 2 x V x rac(2) / pi",
     "Redressement double alternance à 4 diodes : la tension moyenne est 0,9 fois la tension efficace de la source. La "
     "tension redressée a une fréquence double (100 Hz).\n"
     "Ex : 24 V : 21,6 V ; 230 V : 207 V.",
     [V("Um", "Tension moyenne", "V"), V("V", "Tension eff.", "V")], 2 * SQ2 / PI, [1], [24], anchors=[({1: 24}, 0, 21.61, 1e-3)])
mono(c, "rpd3", "Pont PD3 (6 diodes)", "<u> = 3 x U x rac(2) / pi",
     "Pont triphasé à 6 diodes : U est la tension entre phases. La tension moyenne vaut 1,35 U, avec une ondulation faible "
     "(fréquence 300 Hz).\n"
     "Ex : 400 V : 540 V.",
     [V("Um", "Tension moyenne", "V"), V("U", "Tension composée", "V")], 3 * SQ2 / PI, [1], [400], anchors=[({1: 400}, 0, 540.2, 1e-3)])
mono(c, "rp3", "Montage P3 (3 diodes)", "<u> = 3 x V x rac(6) / (2 pi)",
     "Redressement triphasé simple alternance : V est la tension simple efficace. La tension moyenne vaut 1,17 V.\n"
     "Ex : 230 V : 269 V.",
     [V("Um", "Tension moyenne", "V"), V("V", "Tension simple", "V")], 3 * math.sqrt(6) / (2 * PI), [1], [230],
     anchors=[({1: 230}, 0, 269.0, 1e-3)])
reuse(c, "rcharge", "Charge R + E", "<u> = E + R x <i>",
      "Avec une bobine de lissage, la tension moyenne aux bornes de la bobine est nulle : elle se partage entre la f.é.m. E "
      "du récepteur (moteur, batterie) et la résistance R.\n"
      "Ex : E 100 V, R 2 Ohm, courant 10 A : 120 V.", src="mccu",
      vnames=[V("Um", "Tension moyenne", "V"), V("E", "F.é.m.", "V"), V("R", "Résistance", "Ohm"), V("I", "Courant moyen", "A")])
mono(c, "ri", "Courant moyen (charge R)", "<i> = <u> / R",
     "Sur une charge résistive, le courant moyen est la tension moyenne divisée par R.\n"
     "Ex : 21,6 V et 10 Ohm : 2,16 A.",
     [V("I", "Courant moyen", "A"), V("Um", "Tension moyenne", "V"), V("R", "Résistance", "Ohm")], 1, [1, -1], [21.6, 10],
     anchors=[({1: 21.6, 2: 10}, 0, 2.16, 1e-4)])
mono(c, "rpuls", "Fréquence redressée", "fu = p x f",
     "La tension redressée se répète p fois par période du réseau : p = 1 (une diode), 2 (PD2), 3 (P3), 6 (PD3). Plus p est "
     "grand, plus l'ondulation est faible.\n"
     "Ex : PD3 sur 50 Hz : 300 Hz.",
     [V("fu", "Fréq. redressée", "Hz"), V("p", "Indice pulsation", ""), V("f", "Fréq. réseau", "Hz", "50")], 1, [1, 1], [6, 50],
     anchors=[({1: 6, 2: 50}, 0, 300, 1e-4)])

# =============================================================== Machine asynchrone
c = chapter("Machine asynchrone", "Glissement, bilan de puissance, démarrage")

mono(c, "mas_ns", "Vitesse de synchronisme", "ns = 60 x f / p",
     "Vitesse du champ tournant du stator, en tr/min : p est le nombre de paires de pôles. À 50 Hz : p = 1 donne 3000, p = 2 "
     "donne 1500, p = 3 donne 1000 tr/min. Laisse p vide pour le trouver.\n"
     "Ex : rotor à 965 tr/min : ns = 1000 donc p = 3.",
     [V("ns", "Synchronisme", "tr/min"), V("f", "Fréquence", "Hz", "50"), V("p", "Paires de pôles", "")], 60, [1, -1], [50, 3],
     anchors=[({1: 50, 2: 3}, 0, 1000, 1e-4)])
cust(c, "mas_g", "Glissement", "g = (ns - n) / ns",
     "Écart relatif entre la vitesse du champ tournant ns et celle du rotor n (en tr/min). Quelques % à pleine charge. g = 1 "
     "au démarrage, g = 0 au synchronisme. Résultat en fraction (0,035 = 3,5 %).\n"
     "Ex : ns 1000, n 965 : g = 0,035.",
     [V("g", "Glissement", ""), V("ns", "Synchronisme", "tr/min"), V("n", "Vitesse rotor", "tr/min")],
     """switch(u){
 case 0: NEED(x[1]!=0); *o=(x[1]-x[2])/x[1]; break;
 case 1: {float d=1.0f-x[0]; NEED(d!=0); *o=x[2]/d;} break;
 default: *o=x[1]*(1.0f-x[0]); break;}
return E_NONE;""", lambda v: (v[1] - v[2]) / v[1], [1000, 965], anchors=[({1: 1000, 2: 965}, 0, 0.035, 1e-3)])
reuse(c, "mas_pa", "Puissance absorbée", "Pa = rac(3) x U x I x cos phi",
      "Puissance électrique active que le moteur prélève au réseau : U tension entre phases, I courant de ligne.\n"
      "Ex : 400 V, 15 A, cos phi 0,8 : 8,31 kW.", src="ptri",
      vnames=[V("Pa", "Puiss. absorbée", "W"), V("U", "Tension composée", "V"), V("I", "Courant ligne", "A"),
              V("cos", "cos phi", "")])
lin(c, "mas_ptr", "Puissance transmise", "Ptr = Pa - PJs - PFs",
    "Puissance qui traverse l'entrefer jusqu'au rotor : on retire de Pa les pertes Joule du stator PJs et les pertes fer "
    "du stator PFs (les pertes fer du rotor sont négligeables).\n"
    "Ex : Pa 8,31 kW, PJs 400 W, PFs 150 W : Ptr = 7,76 kW.",
    [V("Ptr", "Puiss. transmise", "W"), V("Pa", "Puiss. absorbée", "W"), V("PJs", "Pertes Joule S", "W"),
     V("PFs", "Pertes fer S", "W")], 0, [1, -1, -1], [8310, 400, 150], anchors=[({1: 8310, 2: 400, 3: 150}, 0, 7760, 1e-4)])
mono(c, "mas_pjr", "Pertes Joule du rotor", "PJr = g x Ptr",
     "Les pertes Joule du rotor sont la fraction g de la puissance transmise : plus le glissement est grand, plus le "
     "rendement chute. C'est pourquoi un moteur à gros glissement chauffe.\n"
     "Ex : g 0,035, Ptr 7760 W : PJr = 271,6 W.",
     [V("PJr", "Pertes Joule R", "W"), V("g", "Glissement", ""), V("Ptr", "Puiss. transmise", "W")], 1, [1, 1], [0.035, 7760],
     anchors=[({1: 0.035, 2: 7760}, 0, 271.6, 1e-3)])
cust(c, "mas_pm", "Puissance mécanique", "Pm = (1 - g) x Ptr",
     "Puissance mécanique développée par le rotor : ce qui reste de la puissance transmise après les pertes Joule du rotor.\n"
     "Ex : g 0,035, Ptr 7760 W : Pm = 7488 W.",
     [V("Pm", "Puiss. mécanique", "W"), V("g", "Glissement", ""), V("Ptr", "Puiss. transmise", "W")],
     """switch(u){
 case 0: *o=(1.0f-x[1])*x[2]; break;
 case 1: NEED(x[2]!=0); *o=1.0f-x[0]/x[2]; break;
 default: {float d=1.0f-x[1]; NEED(d!=0); *o=x[0]/d;} break;}
return E_NONE;""", lambda v: (1 - v[1]) * v[2], [0.035, 7760], anchors=[({1: 0.035, 2: 7760}, 0, 7488.4, 1e-3)])
mono(c, "mas_tem", "Couple électromagnétique", "Tem = Ptr / ws",
     "Couple développé : puissance transmise divisée par la vitesse de synchronisme ws en rad/s (ws = 2 pi ns / 60).\n"
     "Ex : Ptr 7760 W, ws 104,72 rad/s : 74,1 N.m.",
     [V("Tem", "Couple", "N.m"), V("Ptr", "Puiss. transmise", "W"), V("ws", "Synchronisme", "rad/s")], 1, [1, -1], [7760, 104.72],
     anchors=[({1: 7760, 2: 104.72}, 0, 74.1, 1e-3)])
lin(c, "mas_pu", "Puissance utile", "Pu = Pm - Pp",
    "Puissance disponible sur l'arbre : puissance mécanique moins les pertes mécaniques Pp (frottements, ventilation).\n"
    "Ex : Pm 7488 W, Pp 200 W : Pu = 7288 W.",
    [V("Pu", "Puiss. utile", "W"), V("Pm", "Puiss. mécanique", "W"), V("Pp", "Pertes méca.", "W")], 0, [1, -1], [7488, 200],
    anchors=[({1: 7488, 2: 200}, 0, 7288, 1e-4)])
mono(c, "mas_tu", "Couple utile", "Tu = Pu / w",
     "Couple sur l'arbre : puissance utile divisée par la vitesse du rotor en rad/s (w = 2 pi n / 60).\n"
     "Ex : Pu 7288 W, 965 tr/min (101,05 rad/s) : 72,1 N.m.",
     [V("Tu", "Couple utile", "N.m"), V("Pu", "Puiss. utile", "W"), V("w", "Vitesse rotor", "rad/s")], 1, [1, -1], [7288, 101.05],
     anchors=[({1: 7288, 2: 101.05}, 0, 72.12, 1e-3)])
reuse(c, "mas_eta", "Rendement", "eta = Pu / Pa",
      "Rapport de la puissance utile à la puissance absorbée.\n"
      "Ex : 7288 W utiles pour 8310 W absorbés : 0,877.", src="eta",
      vnames=[V("eta", "Rendement", ""), V("Pu", "Puiss. utile", "W"), V("Pa", "Puiss. absorbée", "W")])
mono(c, "mas_yd", "Démarrage étoile-triangle", "Iy = Id / 3",
     "Au démarrage en étoile, la tension sur chaque enroulement est divisée par rac(3) : le courant de ligne et le couple sont "
     "divisés par 3. Même formule pour le courant et pour le couple. Réservé aux moteurs 230/400 V sur réseau 400 V.\n"
     "Ex : appel direct de 120 A : 40 A en étoile.",
     [V("Xy", "Valeur en étoile", ""), V("Xd", "Valeur en triangle", "")], 1 / 3, [1], [120], anchors=[({1: 120}, 0, 40, 1e-4)])

# =============================================================== Machine synchrone
c = chapter("Machine synchrone", "Fréquence, f.é.m., Behn-Eschenburg")

mono(c, "ms_f", "Fréquence : f = p x n", "f = p x n / 60",
     "Fréquence des tensions produites par un alternateur à p paires de pôles tournant à n tr/min. Le rotor tourne "
     "toujours à la vitesse du champ (synchronisme).\n"
     "Ex : 2 paires, 1500 tr/min : 50 Hz.",
     [V("f", "Fréquence", "Hz"), V("p", "Paires de pôles", ""), V("n", "Vitesse", "tr/min")], 1 / 60, [1, 1], [2, 1500],
     anchors=[({1: 2, 2: 1500}, 0, 50, 1e-4)])
mono(c, "ms_e", "F.é.m. à vide", "E = K x N x f x Phi",
     "F.é.m. efficace d'un enroulement : K coefficient de Kapp (environ 2,22), N nombre de conducteurs d'un enroulement, f "
     "fréquence, Phi flux sous un pôle.\n"
     "Ex : K 2,22, N 200, f 50 Hz, Phi 20 mWb : E = 444 V.",
     [V("E", "F.é.m.", "V"), V("K", "Coeff. de Kapp", "", "2.22"), V("N", "Conducteurs", ""), V("f", "Fréquence", "Hz", "50"),
      V("Phi", "Flux par pôle", "Wb")], 1, [1, 1, 1, 1], [2.22, 200, 50, 0.02], anchors=[({1: 2.22, 2: 200, 3: 50, 4: 0.02}, 0, 444, 1e-4)])
mono(c, "ms_p", "Alternateur : P", "P = 3 x V x I x cos phi",
     "Puissance active débitée par un alternateur triphasé : V tension simple, I courant de ligne.\n"
     "Ex : V 230 V, I 100 A, cos phi 0,8 : 55,2 kW.",
     [V("P", "Puissance", "W"), V("V", "Tension simple", "V"), V("I", "Courant ligne", "A"), V("cos", "cos phi", "")], 3,
     [1, 1, 1], [230, 100, 0.8], anchors=[({1: 230, 2: 100, 3: 0.8}, 0, 55200, 1e-4)])
cust(c, "ms_be", "Behn-Eschenburg", "E² = (V cos + R I)² + (V sin + X I)²",
     "Modèle d'une phase d'alternateur : E est la f.é.m. à vide, V la tension en charge (par phase), R et X la résistance "
     "et la réactance synchrone. Charge inductive. Laisse E, V ou I vide.\n"
     "Ex : V 230 V, I 20 A, R 0,5, X 3, cos phi 0,8 : E = 277,2 V.",
     [V("E", "F.é.m. à vide", "V"), V("V", "Tension phase", "V"), V("I", "Courant", "A"), V("R", "Résistance", "Ohm"),
      V("X", "Réactance synchr.", "Ohm"), V("cos", "cos phi charge", "")],
     """if(u>=3) return E_NOINV;
float c=x[5];
RNG(c>1.0f||c<-1.0f);
float s=SQRT(1.0f-c*c),E=x[0],V=x[1],I=x[2],R=x[3],X=x[4];
switch(u){
 case 0: {float a=V*c+R*I,b=V*s+X*I; *o=SQRT(a*a+b*b);} break;
 case 1: {float B=I*(R*c+X*s),C=I*I*(R*R+X*X)-E*E,d=B*B-C; RNG(d<0); *o=-B+SQRT(d); RNG(*o<0);} break;
 default: {float A=R*R+X*X,B=V*(R*c+X*s),d=B*B-A*(V*V-E*E); NEED(A!=0); RNG(d<0); *o=(-B+SQRT(d))/A; RNG(*o<0);} break;}
return E_NONE;""",
     lambda v: math.hypot(v[1] * v[5] + v[3] * v[2], v[1] * math.sqrt(1 - v[5] ** 2) + v[4] * v[2]),
     [230, 20, 0.5, 3, 0.8], noinv=[3, 4, 5], anchors=[({1: 230, 2: 20, 3: 0.5, 4: 3, 5: 0.8}, 0, 277.2, 1e-3)])

# =============================================================== Harmoniques
c = chapter("Harmoniques", "THD, facteur de puissance, déformante")

cust(c, "thd", "Taux de distorsion THD", "THD = rac(I3² + I5² + ...) / I1",
     "Mesure la déformation d'un courant : fondamental I1 et harmoniques de rang 3, 5, 7, 9 (mets 0 pour ceux qui n'existent "
     "pas). Résultat en %.\n"
     "Rangs produits : h = k x p +/- 1 pour un redresseur à p impulsions (PD3 : 5, 7, 11, 13) ; les rangs 3, 9 viennent "
     "des charges monophasées (alimentations, éclairage).\n"
     "Ex : I1 100 A, I3 30, I5 20, I7 10, I9 5 : THD = 37,7 %.",
     [V("THD", "Taux distorsion", "%"), V("I1", "Fondamental", "A"), V("I3", "Harmonique 3", "A", "0"),
      V("I5", "Harmonique 5", "A", "0"), V("I7", "Harmonique 7", "A", "0"), V("I9", "Harmonique 9", "A", "0")],
     """float s=0;
if(u==0){NEED(x[1]!=0); for(int i=2;i<6;i++) s+=x[i]*x[i]; *o=100.0f*SQRT(s)/x[1]; return E_NONE;}
if(u==1){NEED(x[0]!=0); for(int i=2;i<6;i++) s+=x[i]*x[i]; *o=100.0f*SQRT(s)/x[0]; return E_NONE;}
float t=x[0]*x[1]/100.0f;
s=t*t;
for(int i=2;i<6;i++) if(i!=u) s-=x[i]*x[i];
RNG(s<0);
*o=SQRT(s);
return E_NONE;""", lambda v: 100 * math.sqrt(v[2] ** 2 + v[3] ** 2 + v[4] ** 2 + v[5] ** 2) / v[1], [100, 30, 20, 10, 5],
     anchors=[({1: 100, 2: 30, 3: 20, 4: 10, 5: 5}, 0, 37.74, 1e-3)])
cust(c, "irms", "Courant efficace déformé", "Irms = I1 x rac(1 + THD²)",
     "Valeur efficace du courant total, harmoniques comprises : c'est elle qui échauffe les câbles et fait déclencher les "
     "protections. THD en %.\n"
     "Ex : I1 100 A, THD 40 % : Irms = 107,7 A.",
     [V("Irms", "Courant efficace", "A"), V("I1", "Fondamental", "A"), V("THD", "Taux distorsion", "%")],
     """switch(u){
 case 0: {float t=x[2]/100.0f; *o=x[1]*SQRT(1.0f+t*t);} break;
 case 1: {float t=x[2]/100.0f; *o=x[0]/SQRT(1.0f+t*t);} break;
 default: {NEED(x[1]!=0); float r=x[0]/x[1]; RNG(r<1.0f); *o=100.0f*SQRT(r*r-1.0f);} break;}
return E_NONE;""", lambda v: v[1] * math.sqrt(1 + (v[2] / 100) ** 2), [100, 40], anchors=[({1: 100, 2: 40}, 0, 107.7, 1e-3)])
cust(c, "lam", "Facteur de puissance", "lambda = cos phi1 / rac(1 + THD²)",
     "Avec des harmoniques, le facteur de puissance lambda = P / S est inférieur au cos phi du fondamental : la déformation "
     "s'ajoute au déphasage. THD en %.\n"
     "Ex : cos phi1 0,9, THD 40 % : lambda = 0,836.",
     [V("lam", "Facteur puiss.", ""), V("cos", "cos phi1", ""), V("THD", "Taux distorsion", "%")],
     """switch(u){
 case 0: {float t=x[2]/100.0f; *o=x[1]/SQRT(1.0f+t*t);} break;
 case 1: {float t=x[2]/100.0f; *o=x[0]*SQRT(1.0f+t*t); RNG(*o>1.0f);} break;
 default: {NEED(x[0]!=0); float r=x[1]/x[0]; RNG(r<1.0f); *o=100.0f*SQRT(r*r-1.0f);} break;}
return E_NONE;""", lambda v: v[1] / math.sqrt(1 + (v[2] / 100) ** 2), [0.9, 40], anchors=[({1: 0.9, 2: 40}, 0, 0.8356, 1e-3)])

# =============================================================== Cables et protections
c = chapter("Câbles et protections", "Ib, chute de tension, Icc, I²t")

mono(c, "ibm", "Ib monophasé", "Ib = P / (U x cos phi)",
     "Courant d'emploi d'un circuit monophasé : point de départ du choix du câble et du calibre du disjoncteur.\n"
     "Ex : 3,5 kW, 230 V, cos phi 1 : 15,2 A.",
     [V("Ib", "Courant d'emploi", "A"), V("P", "Puissance", "W"), V("U", "Tension", "V", "230"), V("cos", "cos phi", "", "1")],
     1, [1, -1, -1], [3500, 230, 1], anchors=[({1: 3500, 2: 230, 3: 1}, 0, 15.217, 1e-3)])
mono(c, "ibt", "Ib triphasé", "Ib = P / (rac(3) x U x cos phi)",
     "Courant d'emploi d'un circuit triphasé équilibré. U est la tension entre phases.\n"
     "Ex : 15 kW, 400 V, cos phi 0,8 : 27,06 A.",
     [V("Ib", "Courant d'emploi", "A"), V("P", "Puissance", "W"), V("U", "Tension composée", "V", "400"), V("cos", "cos phi", "")],
     1 / SQ3, [1, -1, -1], [15000, 400, 0.8], anchors=[({1: 15000, 2: 400, 3: 0.8}, 0, 27.06, 1e-3)])
mono(c, "ibs", "Ib à partir de S", "Ib = S / (rac(3) x U)",
     "Courant d'emploi quand on connaît la puissance apparente : départ d'un transformateur, d'un tableau.\n"
     "Ex : 100 kVA, 400 V : 144,3 A.",
     [V("Ib", "Courant d'emploi", "A"), V("S", "Puiss. apparente", "VA"), V("U", "Tension composée", "V", "400")], 1 / SQ3, [1, -1],
     [100000, 400], anchors=[({1: 100000, 2: 400}, 0, 144.34, 1e-3)])
mono(c, "izf", "Courant fictif I'z", "I'z = In / K",
     "Pour choisir la section, on divise le calibre In de la protection par le coefficient global K = Km x Kn x Kt (mode de "
     "pose, nombre de circuits, température) puis on cherche dans les tableaux une section dont Iz >= I'z.\n"
     "Conditions à respecter : Ib <= In <= Iz et I2 <= 1,45 x Iz (disjoncteur : I2 = 1,45 x In).\n"
     "Ex : In 32 A, K = 0,8 x 0,7 : I'z = 57,1 A.",
     [V("Iz'", "Courant fictif", "A"), V("In", "Calibre protection", "A"), V("K", "Coefficient K", "")], 1, [1, -1], [32, 0.56],
     anchors=[({1: 32, 2: 0.56}, 0, 57.14, 1e-3)])
mono(c, "dum", "Chute de tension monophasée", "dU = 2 x rho x L x cos phi x Ib / S",
     "Chute de tension en ligne monophasée (aller + retour), pour des sections jusqu'à 50 mm² où la réactance est négligeable. "
     "Limites NF C 15-100 : 3 % pour l'éclairage, 5 % pour les autres usages (depuis le réseau BT public).\n"
     "Ex : cuivre 10 mm², 50 m, 15 A, cos phi 0,9 : 2,03 V (0,88 %).",
     [V("dU", "Chute de tension", "V"), V("rho", "Résistivité", "Ohm.mm²/m", "0.0225"), V("L", "Longueur", "m"),
      V("S", "Section", "mm²"), V("cos", "cos phi", ""), V("Ib", "Courant", "A")], 2, [1, 1, -1, 1, 1],
     [0.0225, 50, 10, 0.9, 15], anchors=[({1: 0.0225, 2: 50, 3: 10, 4: 0.9, 5: 15}, 0, 3.0375, 1e-3)])
mono(c, "dut", "Chute de tension triphasée", "dU = rac(3) x rho x L x cos phi x Ib / S",
     "Chute de tension entre phases d'une ligne triphasée équilibrée, sections jusqu'à 50 mm² (réactance négligée). Même "
     "limites : 3 % éclairage, 5 % autres usages.\n"
     "Ex : cuivre 10 mm², 50 m, 27,06 A, cos phi 0,8 : 4,22 V (1,05 %).",
     [V("dU", "Chute de tension", "V"), V("rho", "Résistivité", "Ohm.mm²/m", "0.0225"), V("L", "Longueur", "m"),
      V("S", "Section", "mm²"), V("cos", "cos phi", ""), V("Ib", "Courant", "A")], SQ3, [1, 1, -1, 1, 1],
     [0.0225, 50, 10, 0.8, 27.06], anchors=[({1: 0.0225, 2: 50, 3: 10, 4: 0.8, 5: 27.06}, 0, 4.2214, 1e-3)])
mono(c, "dup", "Chute de tension en %", "dU% = 100 x dU / Un",
     "Chute de tension relative, à comparer à 3 % (éclairage) ou 5 % (autres usages).\n"
     "Ex : 4,33 V sur 400 V : 1,08 %.",
     [V("dU%", "Chute relative", "%"), V("dU", "Chute de tension", "V"), V("Un", "Tension nominale", "V")], 100, [1, -1],
     [4.33, 400], anchors=[({1: 4.33, 2: 400}, 0, 1.0825, 1e-3)])
mono(c, "icc3", "Icc triphasé", "Icc = U / (rac(3) x Z)",
     "Courant de court-circuit triphasé en un point : U tension entre phases, Z impédance totale en amont (réseau, "
     "transformateur, câbles). Sert à choisir le pouvoir de coupure.\n"
     "Ex : 400 V, Z 8,4 mOhm : 27,5 kA.",
     [V("Icc", "Courant cc", "A"), V("U", "Tension composée", "V", "400"), V("Z", "Impédance amont", "Ohm")], 1 / SQ3, [1, -1],
     [400, 0.0084], anchors=[({1: 400, 2: 0.0084}, 0, 27493, 1e-3)])
mono(c, "icc2", "Icc biphasé", "Icc = U / (2 x Z)",
     "Court-circuit entre deux phases : plus faible que le triphasé (environ 87 %). Sert à vérifier le déclenchement magnétique.\n"
     "Ex : 400 V, Z 8,4 mOhm : 23,8 kA.",
     [V("Icc", "Courant cc", "A"), V("U", "Tension composée", "V", "400"), V("Z", "Impédance amont", "Ohm")], 0.5, [1, -1],
     [400, 0.0084], anchors=[({1: 400, 2: 0.0084}, 0, 23810, 1e-3)])
cust(c, "icc1", "Icc phase-neutre", "Icc = V / (Z + ZN)",
     "Court-circuit entre une phase et le neutre : V est la tension simple, Z l'impédance de la phase et ZN celle du neutre "
     "(plus élevée en général). C'est souvent le courant de court-circuit minimal.\n"
     "Ex : 230 V, Z 8,4 mOhm, ZN 12 mOhm : 11,3 kA.",
     [V("Icc", "Courant cc", "A"), V("V", "Tension simple", "V", "230"), V("Z", "Impédance phase", "Ohm"),
      V("ZN", "Impédance neutre", "Ohm")],
     """switch(u){
 case 0: {float d=x[2]+x[3]; NEED(d!=0); *o=x[1]/d;} break;
 case 1: *o=x[0]*(x[2]+x[3]); break;
 case 2: NEED(x[0]!=0); *o=x[1]/x[0]-x[3]; break;
 default: NEED(x[0]!=0); *o=x[1]/x[0]-x[2]; break;}
return E_NONE;""", lambda v: v[1] / (v[2] + v[3]), [230, 0.0084, 0.012], anchors=[({1: 230, 2: 0.0084, 3: 0.012}, 0, 11275, 1e-3)])
cust(c, "i2t", "Contrainte thermique I²t", "S = I x rac(t) / k",
     "Section minimale pour qu'un conducteur supporte un court-circuit de courant I pendant le temps t : I²t <= k² x S². Sert "
     "aussi à dimensionner le conducteur de protection PE.\n"
     "k : cuivre 115 (PVC) ou 143 (PR/EPR) ; aluminium 76 (PVC) ou 94 (PR/EPR).\n"
     "Ex : 5000 A pendant 0,2 s, cuivre PVC : S = 19,4 mm².",
     [V("S", "Section", "mm²"), V("I", "Courant cc", "A"), V("t", "Durée", "s"), V("k", "Coefficient k", "", "115")],
     """switch(u){
 case 0: NEED(x[3]!=0); RNG(x[2]<0); *o=x[1]*SQRT(x[2])/x[3]; break;
 case 1: NEED(x[2]>0); *o=x[0]*x[3]/SQRT(x[2]); break;
 case 2: {NEED(x[1]!=0); float r=x[0]*x[3]/x[1]; *o=r*r;} break;
 default: NEED(x[2]>0&&x[0]!=0); *o=x[1]*SQRT(x[2])/x[0]; break;}
return E_NONE;""", lambda v: v[1] * math.sqrt(v[2]) / v[3], [5000, 0.2, 115], anchors=[({1: 5000, 2: 0.2, 3: 115}, 0, 19.44, 1e-3)])

# =============================================================== Asservissements
c = chapter("Asservissements", "Temps de réponse, précision, marges")

mono(c, "tr5", "Temps de réponse à 5 %", "tr = 3 x tau",
     "Pour un système du premier ordre H = K / (1 + tau p), la sortie atteint 95 % de sa valeur finale au bout de 3 tau "
     "(63 % à tau). Mesure la rapidité.\n"
     "Ex : tau = 0,2 s : tr = 0,6 s.",
     [V("tr", "Temps réponse 5%", "s"), V("tau", "Constante temps", "s")], 3, [1], [0.2], anchors=[({1: 0.2}, 0, 0.6, 1e-4)])
mono(c, "fc", "Fréquence de coupure", "fc = 1 / (2 x pi x tau)",
     "Fréquence de coupure à -3 dB d'un système du premier ordre : c'est sa bande passante. Au-delà, la sortie est atténuée "
     "de 20 dB par décade.\n"
     "Ex : tau = 10 ms : fc = 15,9 Hz.",
     [V("fc", "Fréq. coupure", "Hz"), V("tau", "Constante temps", "s")], 1 / TWOPI, [-1], [0.01],
     anchors=[({1: 0.01}, 0, 15.915, 1e-3)])
cust(c, "eps", "Erreur statique", "eps = 1 / (1 + K)",
     "Erreur en régime permanent d'un système de classe 0 (sans intégrateur), bouclé à retour unitaire, à un échelon : K "
     "est le gain statique en boucle ouverte. Pour l'annuler, il faut un intégrateur (correcteur PI).\n"
     "Ex : K = 9 : eps = 0,1 (10 %).",
     [V("eps", "Erreur statique", ""), V("K", "Gain boucle ouv.", "")],
     """if(u==0){float d=1.0f+x[1]; NEED(d!=0); *o=1.0f/d; return E_NONE;}
NEED(x[0]!=0);
*o=1.0f/x[0]-1.0f;
return E_NONE;""", lambda v: 1 / (1 + v[1]), [9], anchors=[({1: 9}, 0, 0.1, 1e-4)])
lin(c, "mphi", "Marge de phase", "Mphi = 180 + phi",
    "Lue sur le diagramme de Bode, à la pulsation où le gain vaut 0 dB : phi est la phase (négative) en degrés. Le système "
    "bouclé est stable si Mphi > 0 ; on vise 45 degrés ou plus.\n"
    "Ex : phi = -125 degrés : Mphi = 55 degrés.",
    [V("Mphi", "Marge de phase", "deg"), V("phi", "Phase à 0 dB", "deg")], 180, [1], [-125],
    anchors=[({1: -125}, 0, 55, 1e-4)])

# =============================================================== Piles et accus
c = chapter("Piles et accus", "Capacité, énergie, pack, recharge")

mono(c, "bq", "Capacité : Q = I x t", "Q = I x t",
     "Charge fournie par une batterie, en ampères-heures (1 Ah = 3600 C). Sert à calculer l'autonomie.\n"
     "Ex : 2 A pendant 5 h : 10 Ah.",
     [V("Q", "Capacité", "Ah"), V("I", "Courant", "A"), V("t", "Durée", "h")], 1, [1, 1], [2, 5], anchors=[({1: 2, 2: 5}, 0, 10, 1e-4)])
mono(c, "bw", "Énergie : W = U x Q", "W = U x Q",
     "Énergie stockée : tension nominale fois capacité (V x Ah = Wh).\n"
     "Ex : 3,7 V et 3 Ah : 11,1 Wh.",
     [V("W", "Énergie", "Wh"), V("U", "Tension", "V"), V("Q", "Capacité", "Ah")], 1, [1, 1], [3.7, 3],
     anchors=[({1: 3.7, 2: 3}, 0, 11.1, 1e-4)])
mono(c, "bes", "Énergie spécifique", "Es = U x Q / m",
     "Énergie stockée par kilogramme : sert à comparer les technologies (plomb 30 à 40 Wh/kg, lithium-ion 150 à 250 Wh/kg).\n"
     "Ex : 12 V, 60 Ah, 17 kg (plomb) : 42,4 Wh/kg.",
     [V("Es", "Énergie spécif.", "Wh/kg"), V("U", "Tension", "V"), V("Q", "Capacité", "Ah"), V("m", "Masse", "kg")], 1,
     [1, 1, -1], [12, 60, 17], anchors=[({1: 12, 2: 60, 3: 17}, 0, 42.35, 1e-3)])
cust(c, "bu", "Tension en charge", "U = E - r x I",
     "Une pile ou un accumulateur a une f.é.m. E et une résistance interne r : la tension aux bornes baisse quand le courant "
     "augmente. Le courant de court-circuit E / r s'affiche sous les cases.\n"
     "Ex : E 12,6 V, r 0,02 Ohm, 30 A : U = 12 V.",
     [V("U", "Tension bornes", "V"), V("E", "F.é.m.", "V"), V("r", "Résist. interne", "Ohm"), V("I", "Courant", "A")],
     """switch(u){
 case 0: *o=x[1]-x[2]*x[3]; break;
 case 1: *o=x[0]+x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[1]-x[0])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[1]-x[0])/x[2]; break;}
return E_NONE;""", lambda v: v[1] - v[2] * v[3], [12.6, 0.02, 30], aux=("Icc", "A", "x[2]!=0?x[1]/x[2]:0.0f"),
     anchors=[({1: 12.6, 2: 0.02, 3: 30}, 0, 12, 1e-4)])
mono(c, "brec", "Temps de recharge", "t = W / (eta x U x I)",
     "Durée de recharge d'une batterie d'énergie W (en Wh) avec un chargeur de tension U et de courant I, de rendement eta.\n"
     "Ex : 12 kWh, eta 0,85, 230 V, 16 A : 3,84 h.",
     [V("t", "Durée", "h"), V("W", "Énergie", "Wh"), V("eta", "Rendement", ""), V("U", "Tension", "V"),
      V("I", "Courant", "A")], 1, [1, -1, -1, -1], [12000, 0.85, 230, 16], anchors=[({1: 12000, 2: 0.85, 3: 230, 4: 16}, 0, 3.8363, 1e-3)])
mono(c, "bps", "Pack en série", "Utot = n x Ucell",
     "Éléments en série : les tensions s'additionnent, la capacité reste celle d'un élément.\n"
     "Ex : 96 éléments de 3,75 V : 360 V.",
     [V("Utot", "Tension du pack", "V"), V("n", "Nb d'éléments", ""), V("Ucel", "Tension élément", "V")], 1, [1, 1], [96, 3.75],
     anchors=[({1: 96, 2: 3.75}, 0, 360, 1e-4)])
mono(c, "bpp", "Pack en parallèle", "Qtot = n x Qcell",
     "Éléments en parallèle : les capacités s'additionnent, la tension reste celle d'un élément.\n"
     "Ex : 3 éléments de 2,5 Ah : 7,5 Ah.",
     [V("Qtot", "Capacité du pack", "Ah"), V("n", "Nb d'éléments", ""), V("Qcel", "Capacité élém.", "Ah")], 1, [1, 1], [3, 2.5],
     anchors=[({1: 3, 2: 2.5}, 0, 7.5, 1e-4)])
mono(c, "bfar", "Faraday : Q = n x F", "Q = n x F",
     "Charge transportée par n moles d'électrons échangés : F = 96485 C/mol. Fait le lien entre l'équation chimique et la "
     "capacité d'une pile.\n"
     "Ex : 2 mol d'électrons : 192 970 C (53,6 Ah).",
     [V("Q", "Charge", "C"), V("n", "Électrons", "mol"), V("F", "Faraday", "C/mol", "96485")], 1, [1, 1], [2, 96485],
     anchors=[({1: 2, 2: 96485}, 0, 192970, 1e-4)])

# =============================================================== Combustion
c = chapter("Combustion", "Chaleur, PCI, rendement thermique")

mono(c, "cqn", "Chaleur : Q = n x DcH", "Q = n x DcH",
     "Chaleur dégagée par la combustion de n moles, avec l'enthalpie de combustion molaire (en valeur absolue).\n"
     "Ex : 33 mol de pentadécane (10 000 kJ/mol) : 330 000 kJ.",
     [V("Q", "Chaleur", "kJ"), V("n", "Quantité", "mol"), V("DcH", "Enthalpie comb.", "kJ/mol")], 1, [1, 1], [33, 10000],
     anchors=[({1: 33, 2: 10000}, 0, 330000, 1e-4)])
mono(c, "cqm", "Chaleur : Q = m x PCI", "Q = m x PCI",
     "Chaleur dégagée par une masse de combustible : PCI (vapeur d'eau non condensée) ou PCS (condensée, un peu plus élevé). "
     "Pour un moteur, on utilise le PCI.\n"
     "Ex : 1 kg d'essence (43 MJ/kg) : 43 MJ.",
     [V("Q", "Chaleur", "MJ"), V("m", "Masse", "kg"), V("PCI", "Pouvoir calorif.", "MJ/kg")], 1, [1, 1], [1, 43],
     anchors=[({1: 1, 2: 43}, 0, 43, 1e-4)])
lin(c, "cdh", "Enthalpie de réaction", "DrH = Hprod - Hreac",
    "Variation d'enthalpie d'une réaction : somme des enthalpies de formation des produits (x coefficients) moins celle "
    "des réactifs. Négative : la réaction dégage de la chaleur. Fais les sommes à part.\n"
    "Ex : CH4 + 2 O2 : produits -393,5 + 2 x (-241,8) = -877,1 ; réactif -74,8 : DrH = -802,3 kJ/mol.",
    [V("DrH", "Enthalpie réact.", "kJ/mol"), V("Hp", "Somme produits", "kJ/mol"), V("Hr", "Somme réactifs", "kJ/mol")], 0, [1, -1],
    [-877.1, -74.8], anchors=[({1: -877.1, 2: -74.8}, 0, -802.3, 1e-4)])
mono(c, "cpth", "Puissance thermique", "P = Q / t",
     "Puissance libérée par la combustion : chaleur divisée par la durée. Avec Q en MJ et t en s, P est en MW ; ici le "
     "résultat est en kW.\n"
     "Ex : 330 MJ en 3600 s : 91,7 kW.",
     [V("P", "Puissance", "kW"), V("Q", "Chaleur", "MJ"), V("t", "Durée", "s")], 1000, [1, -1], [330, 3600],
     anchors=[({1: 330, 2: 3600}, 0, 91.667, 1e-3)])
mono(c, "cetath", "Rendement thermique", "eta = Pm / Pth",
     "Rapport de la puissance mécanique fournie à la puissance thermique du combustible. Un moteur thermique atteint "
     "25 à 40 %.\n"
     "Ex : 34 kW pour 91,7 kW : 0,37.",
     [V("eta", "Rendement", ""), V("Pm", "Puiss. mécanique", "kW"), V("Pth", "Puiss. thermique", "kW")], 1, [1, -1], [34, 91.7],
     anchors=[({1: 34, 2: 91.7}, 0, 0.3708, 1e-3)])

# =============================================================== Photovoltaique et lumiere
c = chapter("Photovoltaïque, lumière", "Photon, production, éclairement")

mono(c, "phot", "Photon : énergie et lambda", "E = h x c / lambda",
     "Énergie d'un photon (en eV) en fonction de sa longueur d'onde (en nm). Une cellule ne convertit que les photons dont "
     "l'énergie dépasse son gap Eg : lambda max = h c / Eg.\n"
     "Ex : silicium Eg = 1,12 eV : lambda max = 1107 nm.",
     [V("E", "Énergie", "eV"), V("lam", "Longueur d'onde", "nm")], 1239.84198, [-1], [1107], anchors=[({1: 1107}, 0, 1.12, 2e-3)])
mono(c, "pvw", "Production annuelle", "W = Ens x S x eta",
     "Énergie produite par an par une installation : ensoleillement annuel (kWh/m²/an), surface de panneaux S et rendement.\n"
     "Ex : 1400 kWh/m²/an, 25 m², eta 0,15 : 5250 kWh/an.",
     [V("W", "Production", "kWh/an"), V("Ens", "Ensoleillement", "kWh/m²/an"), V("S", "Surface", "m²"), V("eta", "Rendement", "")], 1,
     [1, 1, 1], [1400, 25, 0.15], anchors=[({1: 1400, 2: 25, 3: 0.15}, 0, 5250, 1e-4)])
mono(c, "pveta", "Rendement d'un panneau", "eta = P / (E x S)",
     "Puissance électrique fournie divisée par la puissance lumineuse reçue : éclairement E (1000 W/m² en conditions "
     "standard) fois surface S.\n"
     "Ex : 300 W sur 1,7 m² à 1000 W/m² : 0,176.",
     [V("eta", "Rendement", ""), V("P", "Puiss. électrique", "W"), V("E", "Éclairement", "W/m²", "1000"), V("S", "Surface", "m²")],
     1, [1, -1, -1], [300, 1000, 1.7], anchors=[({1: 300, 2: 1000, 3: 1.7}, 0, 0.17647, 1e-3)])
mono(c, "lux", "Éclairement", "E = Phi / S",
     "Éclairement en lux : flux lumineux reçu par unité de surface. Le bureau demande environ 500 lux.\n"
     "Ex : 3000 lm sur 6 m² : 500 lux.",
     [V("E", "Éclairement", "lux"), V("Phi", "Flux lumineux", "lm"), V("S", "Surface", "m²")], 1, [1, -1], [3000, 6],
     anchors=[({1: 3000, 2: 6}, 0, 500, 1e-4)])
mono(c, "d2", "Loi en 1/d²", "E = I / d²",
     "Éclairement produit par une source ponctuelle d'intensité I (en candelas) à la distance d, perpendiculairement.\n"
     "Ex : 1000 cd à 2 m : 250 lux.",
     [V("E", "Éclairement", "lux"), V("I", "Intensité", "cd"), V("d", "Distance", "m")], 1, [1, -2], [1000, 2],
     anchors=[({1: 1000, 2: 2}, 0, 250, 1e-4)])
mono(c, "eff", "Efficacité lumineuse", "eta = Phi / P",
     "Flux lumineux obtenu par watt électrique : sert à comparer les lampes (incandescence 15, LED 100 à 150 lm/W).\n"
     "Ex : 1600 lm pour 15 W : 107 lm/W.",
     [V("eta", "Efficacité", "lm/W"), V("Phi", "Flux lumineux", "lm"), V("P", "Puissance", "W")], 1, [1, -1], [1600, 15],
     anchors=[({1: 1600, 2: 15}, 0, 106.67, 1e-3)])
mono(c, "amort", "Temps d'amortissement", "T = Cout / Gain",
     "Nombre d'années pour que les économies annuelles remboursent l'investissement.\n"
     "Ex : 20 000 EUR et 805 EUR/an : 24,8 ans.",
     [V("T", "Amortissement", "ans"), V("Cout", "Investissement", "EUR"), V("Gain", "Gain annuel", "EUR/an")], 1, [1, -1],
     [20000, 805], anchors=[({1: 20000, 2: 805}, 0, 24.84, 1e-3)])
