from dsl import *
import dsl, math

SQ3, SQ2, TWOPI, PI = dsl.SQ3, dsl.SQ2, dsl.TWOPI, dsl.PI
R = math.radians
cos = lambda d: math.cos(R(d))
sin = lambda d: math.sin(R(d))
tan = lambda d: math.tan(R(d))


def chap(title):
    return next(c for c in dsl.CHAPTERS if c["title"] == title)


# =============================================================== Redresseurs commandes, gradateur
c = chap("Redresseurs")
c["sub"] = "Diodes, thyristors, gradateur"

cust(c, "rpd2c", "Pont PD2 commandé", "<u> = 0,9 x V x cos(alpha)",
     "Pont à 4 thyristors : la tension moyenne se règle avec l'angle de retard à l'amorçage alpha (en degrés). alpha = 0 : "
     "même tension qu'avec des diodes ; alpha = 90 : tension moyenne nulle ; alpha > 90 : tension négative, le pont "
     "fonctionne en onduleur assisté (la machine freine et renvoie de l'énergie au réseau).\n"
     "Ex : V = 230 V, alpha = 60 degrés : <u> = 103,5 V.",
     [V("Um", "Tension moy.", "V"), V("V", "Tension eff.", "V"), V("alpha", "Angle de retard", "deg")],
     "return cosk(u,x,o,0.900316316f);", lambda v: 0.900316316 * v[1] * cos(v[2]), [230, 60],
     anchors=[({1: 230, 2: 60}, 0, 103.536, 1e-3), ({1: 230, 2: 0}, 0, 207.07, 1e-3)])
cust(c, "rpd3c", "Pont PD3 commandé", "<u> = 1,35 x U x cos(alpha)",
     "Pont triphasé à 6 thyristors : U est la tension entre phases. Même principe que le PD2 : alpha = 90 donne 0 V, "
     "alpha > 90 donne une tension négative (onduleur assisté).\n"
     "Ex : U = 400 V, alpha = 30 degrés : <u> = 467,8 V.",
     [V("Um", "Tension moy.", "V"), V("U", "Entre phases", "V"), V("alpha", "Angle de retard", "deg")],
     "return cosk(u,x,o,1.35047447f);", lambda v: 1.35047447 * v[1] * cos(v[2]), [400, 30],
     anchors=[({1: 400, 2: 30}, 0, 467.84, 1e-3)])
cust(c, "rp3c", "Montage P3 commandé", "<u> = 1,17 x V x cos(alpha)",
     "Redressement triphasé simple alternance à 3 thyristors : V est la tension simple.\n"
     "Ex : V = 230 V, alpha = 60 degrés : <u> = 134,5 V.",
     [V("Um", "Tension moy.", "V"), V("V", "Tension simple", "V"), V("alpha", "Angle de retard", "deg")],
     "return cosk(u,x,o,1.1695452f);", lambda v: 1.1695452 * v[1] * cos(v[2]), [230, 60],
     anchors=[({1: 230, 2: 60}, 0, 134.49, 1e-3)])
cust(c, "rmixte", "Pont mixte PD2", "<u> = 0,45 x V x (1 + cos(alpha))",
     "Pont à 2 thyristors et 2 diodes : la tension moyenne ne peut pas devenir négative (pas de fonctionnement en onduleur). "
     "alpha varie de 0 à 180 degrés : 0,9 V (alpha = 0) jusqu'à 0 (alpha = 180).\n"
     "Ex : V = 230 V, alpha = 60 degrés : <u> = 155,3 V.",
     [V("Um", "Tension moy.", "V"), V("V", "Tension eff.", "V"), V("alpha", "Angle de retard", "deg")],
     "return cosk1(u,x,o,0.450158158f);", lambda v: 0.450158158 * v[1] * (1 + cos(v[2])), [230, 60],
     anchors=[({1: 230, 2: 60}, 0, 155.30, 1e-3)])
cust(c, "rth1", "1 thyristor (charge R)", "<u> = 0,225 x V x (1 + cos(alpha))",
     "Redressement commandé simple alternance sur charge résistive : seule l'alternance positive passe, et seulement après "
     "l'amorçage à l'angle alpha.\n"
     "Ex : V = 230 V, alpha = 90 degrés : <u> = 51,8 V.",
     [V("Um", "Tension moy.", "V"), V("V", "Tension eff.", "V"), V("alpha", "Angle de retard", "deg")],
     "return cosk1(u,x,o,0.225079079f);", lambda v: 0.225079079 * v[1] * (1 + cos(v[2])), [230, 90],
     anchors=[({1: 230, 2: 90}, 0, 51.77, 1e-3)])
cust(c, "grad", "Gradateur monophasé (R)", "Ueff = V rac(1 - a/pi + sin2a/2pi)",
     "Un gradateur règle la tension efficace d'une charge résistive (lampe, chauffage) en retardant l'amorçage de l'angle "
     "alpha (en degrés, de 0 à 180). alpha = 0 : tension complète ; alpha = 90 : 71 % de V ; alpha = 180 : tension nulle. "
     "Si tu cherches alpha, la calculatrice cherche par dichotomie.\n"
     "Ex : V = 230 V, alpha = 90 degrés : Ueff = 162,6 V.",
     [V("Us", "Tension eff.", "V"), V("V", "Tension réseau", "V"), V("alpha", "Angle de retard", "deg")],
     "return gradat(u,x,o);", lambda v: v[1] * math.sqrt(1 - v[2] / 180 + math.sin(2 * R(v[2])) / (2 * PI)), [230, 90],
     anchors=[({1: 230, 2: 90}, 0, 162.63, 1e-3), ({1: 230, 2: 0}, 0, 230, 1e-4)])

# =============================================================== Sinusoidal : trigo
c = chap("Sinusoïdal")
cust(c, "phicos", "cos phi et angle phi", "cos phi = cos(phi)",
     "Passe du facteur de puissance cos phi à l'angle de déphasage phi entre la tension et le courant (en degrés), et "
     "inversement. cos phi = 0,8 correspond à 36,87 degrés ; cos phi = 0,93 à 21,6 degrés.\n"
     "Ex : phi = 60 degrés : cos phi = 0,5.",
     [V("cos", "cos phi", ""), V("phi", "Angle phi", "deg")],
     """if(u==0){*o=m_cosd(x[1]); return E_NONE;}
RNG(x[0]<-1.0f||x[0]>1.0f);
*o=m_acosd(x[0]);
return E_NONE;""", lambda v: cos(v[1]), [36.8699], anchors=[({1: 60}, 0, 0.5, 1e-4), ({1: 0}, 0, 1, 1e-6)])
cust(c, "uinst", "Valeur instantanée", "u = Ueff x rac(2) x sin(w t + phi)",
     "Valeur d'une tension (ou d'un courant) sinusoïdale à l'instant t : valeur maximale rac(2) x Ueff, fréquence f et phase "
     "à l'origine phi (en degrés). On ne peut calculer ici que u ou Ueff.\n"
     "Ex : 230 V, 50 Hz, t = 2,5 ms, phi = 0 : u = 230 V.",
     [V("u", "Valeur instant.", "V"), V("Ueff", "Valeur eff.", "V"), V("f", "Fréquence", "Hz", "50"), V("t", "Instant", "s"),
      V("phi", "Phase origine", "deg", "0")],
     """if(u>=2) return E_NOINV;
float s=m_sind(360.0f*x[2]*x[3]+x[4]);
if(u==0){*o=1.41421356f*x[1]*s; return E_NONE;}
NEED(s!=0);
*o=x[0]/(1.41421356f*s);
return E_NONE;""", lambda v: SQ2 * v[1] * sin(360 * v[2] * v[3] + v[4]), [230, 50, 0.003, 30], noinv=[2, 3, 4],
     anchors=[({1: 230, 2: 50, 3: 0.0025, 4: 0}, 0, 230, 1e-4), ({1: 230, 2: 50, 3: 0.005, 4: 0}, 0, 325.27, 1e-3)])
cust(c, "phrl", "RL série : déphasage", "tan(phi) = L x w / R",
     "Déphasage de la tension sur le courant dans un circuit R + L série : positif, entre 0 et 90 degrés (le courant est en "
     "retard). L en mH. Pour trouver R, L ou f, phi doit être entre 0 et 90 degrés.\n"
     "Ex : R = 10 Ohm, L = 100 mH, 50 Hz : phi = 72,3 degrés.",
     [V("phi", "Déphasage", "deg"), V("R", "Résistance", "Ohm"), V("L", "Inductance", "mH"), V("f", "Fréquence", "Hz", "50")],
     """if(u==0){NEED(x[1]!=0); *o=m_atand(6.2831855f*x[3]*x[2]*1e-3f/x[1]); return E_NONE;}
RNG(x[0]<=0.0f||x[0]>=90.0f);
float t=m_tand(x[0]);
switch(u){
 case 1: NEED(t!=0); *o=6.2831855f*x[3]*x[2]*1e-3f/t; break;
 case 2: NEED(x[3]!=0); *o=x[1]*t/(6.2831855f*x[3]*1e-3f); break;
 default: NEED(x[2]!=0); *o=x[1]*t/(6.2831855f*x[2]*1e-3f); break;}
return E_NONE;""", lambda v: math.degrees(math.atan(TWOPI * v[3] * v[2] * 1e-3 / v[1])), [10, 100, 50],
     anchors=[({1: 10, 2: 31.8310, 3: 50}, 0, 45, 1e-3)])
cust(c, "phrc", "RC série : déphasage", "tan(phi) = -1 / (R C w)",
     "Déphasage de la tension sur le courant dans un circuit R + C série : négatif, entre -90 et 0 degrés (le courant est en "
     "avance). C en uF.\n"
     "Pour trouver R, C ou f, phi doit être entre -90 et 0 degrés.\n"
     "Ex : R = 100 Ohm, C = 10 uF, 50 Hz : phi = -72,5 degrés.",
     [V("phi", "Déphasage", "deg"), V("R", "Résistance", "Ohm"), V("C", "Capacité", "uF"), V("f", "Fréquence", "Hz", "50")],
     """if(u==0){float d=6.2831855f*x[1]*x[2]*x[3]*1e-6f; NEED(d!=0); *o=-m_atand(1.0f/d); return E_NONE;}
RNG(x[0]>=0.0f||x[0]<=-90.0f);
float t=m_tand(-x[0]);
NEED(t!=0);
float k=159154.943f/t;
switch(u){
 case 1: NEED(x[2]*x[3]!=0); *o=k/(x[2]*x[3]); break;
 case 2: NEED(x[1]*x[3]!=0); *o=k/(x[1]*x[3]); break;
 default: NEED(x[1]*x[2]!=0); *o=k/(x[1]*x[2]); break;}
return E_NONE;""", lambda v: -math.degrees(math.atan(1 / (TWOPI * v[1] * v[2] * v[3] * 1e-6))), [100, 10, 50],
     anchors=[({1: 1000, 2: 3.1831, 3: 50}, 0, -45, 1e-3)])
cust(c, "phrlc", "RLC série : déphasage", "tan(phi) = (L w - 1/(C w)) / R",
     "Déphasage de la tension sur le courant dans un circuit R, L, C série. Positif : circuit inductif ; négatif : circuit "
     "capacitif ; nul : résonance. L en mH, C en uF. Pour trouver la fréquence, résous plutôt la résonance.\n"
     "Ex : R = 10 Ohm, L = 100 mH, C = 100 uF, 100 Hz : phi = 78 degrés.",
     [V("phi", "Déphasage", "deg"), V("R", "Résistance", "Ohm"), V("L", "Inductance", "mH"), V("C", "Capacité", "uF"),
      V("f", "Fréquence", "Hz", "50")],
     """float w=6.2831855f*x[4];
switch(u){
 case 0: NEED(x[1]!=0&&x[3]!=0&&w!=0); *o=m_atand((w*x[2]*1e-3f-1e6f/(w*x[3]))/x[1]); break;
 case 1: {float t=m_tand(x[0]); NEED(t!=0&&w!=0&&x[3]!=0); *o=(w*x[2]*1e-3f-1e6f/(w*x[3]))/t; RNG(*o<0);} break;
 case 2: NEED(w!=0&&x[3]!=0); *o=(x[1]*m_tand(x[0])+1e6f/(w*x[3]))/w*1e3f; break;
 case 3: {NEED(w!=0); float d=w*x[2]*1e-3f-x[1]*m_tand(x[0]); RNG(d<=0); *o=1e6f/(w*d);} break;
 default: return E_NOINV;}
return E_NONE;""",
     lambda v: math.degrees(math.atan((TWOPI * v[4] * v[2] * 1e-3 - 1e6 / (TWOPI * v[4] * v[3])) / v[1])), [10, 100, 100, 100],
     noinv=[4], anchors=[({1: 10, 2: 100, 3: 100, 4: 100}, 0, 77.99, 1e-3)])

# =============================================================== Machine synchrone
c = chap("Machine synchrone")
cust(c, "ms_d", "Puissance et angle interne", "P = 3 x E x V x sin(delta) / X",
     "Puissance active échangée par une machine synchrone triphasée avec le réseau (modèle de Behn-Eschenburg, R négligée) : "
     "E f.é.m. à vide par phase, V tension simple, X réactance synchrone, delta angle interne (en degrés) entre E et V. "
     "P est maximale pour delta = 90 degrés (décrochage). Si tu cherches delta, tu obtiens la valeur inférieure à 90 "
     "(fonctionnement stable).\n"
     "Ex : E 250 V, V 230 V, X 2 Ohm, delta 20 degrés : P = 29,5 kW.",
     [V("P", "Puissance", "W"), V("E", "F.é.m. (phase)", "V"), V("V", "Tension simple", "V"), V("X", "Réact. synchr.", "Ohm"),
      V("delta", "Angle interne", "deg")],
     """float s=m_sind(x[4]);
switch(u){
 case 0: NEED(x[3]!=0); *o=3.0f*x[1]*x[2]*s/x[3]; break;
 case 1: NEED(x[2]*s!=0); *o=x[0]*x[3]/(3.0f*x[2]*s); break;
 case 2: NEED(x[1]*s!=0); *o=x[0]*x[3]/(3.0f*x[1]*s); break;
 case 3: NEED(x[0]!=0); *o=3.0f*x[1]*x[2]*s/x[0]; break;
 default: {NEED(x[1]*x[2]!=0); float r=x[0]*x[3]/(3.0f*x[1]*x[2]); RNG(r<-1.0f||r>1.0f); *o=m_asind(r);} break;}
return E_NONE;""", lambda v: 3 * v[1] * v[2] * sin(v[4]) / v[3], [250, 230, 2, 20],
     anchors=[({1: 250, 2: 230, 3: 2, 4: 20}, 0, 29503, 1e-3)])
mono(c, "ms_pm", "Puissance maximale", "Pmax = 3 x E x V / X",
     "Limite de stabilité d'une machine synchrone : au-delà de cette puissance (delta = 90 degrés) elle décroche. On garde "
     "une marge, delta reste inférieur à 30 à 40 degrés en service.\n"
     "Ex : E 250 V, V 230 V, X 2 Ohm : Pmax = 86,25 kW.",
     [V("Pmax", "Puiss. maximale", "W"), V("E", "F.é.m. (phase)", "V"), V("V", "Tension simple", "V"), V("X", "Réact. synchr.", "Ohm")],
     3, [1, 1, -1], [250, 230, 2], anchors=[({1: 250, 2: 230, 3: 2}, 0, 86250, 1e-4)])

# =============================================================== Cables : chute de tension complete
c = chap("Câbles et protections")
cust(c, "dufull", "Chute de tension complète", "dU = b (rho L cos/S + lam L sin) Ib",
     "Formule de la NF C 15-100 avec la réactance de la ligne : b = 1 en triphasé équilibré, b = 2 en monophasé. rho = "
     "0,0225 Ohm.mm²/m (cuivre), 0,036 (aluminium). lam est la réactance linéique, 0,08 mOhm/m en général (mets 0 pour "
     "une section inférieure ou égale à 50 mm²). L en m, S en mm². cos phi ne peut pas être calculé ici.\n"
     "dU est la chute simple (phase-neutre) : pour le %, divise par 230 V ; entre phases en triphasé, multiplie par rac(3).\n"
     "Ex : tri, cuivre 10 mm², 50 m, 27,06 A, cos phi 0,8 : dU = 2,50 V (1,09 % de 230 V).",
     [V("dU", "Chute tension", "V"), V("b", "1 tri, 2 mono", ""), V("rho", "Résistivité", "Ohm.mm²/m", "0.0225"),
      V("L", "Longueur", "m"), V("S", "Section", "mm²"), V("cos", "cos phi", ""), V("Ib", "Courant", "A"),
      V("lam", "Réactance lin.", "mOhm/m", "0.08")],
     """RNG(x[5]<-1.0f||x[5]>1.0f);
if(u==5) return E_NOINV;
float c=x[5],s=SQRT(1.0f-c*c);
float b=x[1],rho=x[2],L=x[3],S=x[4],Ib=x[6],lam=x[7]*1e-3f;
if(u!=4) NEED(S!=0);
float g=u==4?0.0f:rho*c/S+lam*s;
switch(u){
 case 0: *o=b*Ib*L*g; break;
 case 1: NEED(Ib*L*g!=0); *o=x[0]/(Ib*L*g); break;
 case 2: {NEED(b*Ib*L!=0&&c!=0); float h=x[0]/(b*Ib*L)-lam*s; *o=h*S/c;} break;
 case 3: NEED(b*Ib*g!=0); *o=x[0]/(b*Ib*g); break;
 case 4: {NEED(b*Ib*L!=0); float h=x[0]/(b*Ib*L)-lam*s; NEED(h!=0); *o=rho*c/h; RNG(*o<0);} break;
 case 6: NEED(b*L*g!=0); *o=x[0]/(b*L*g); break;
 default: {NEED(b*Ib*L!=0&&s!=0); float h=x[0]/(b*Ib*L)-rho*c/S; *o=h/(1e-3f*s);} break;}
return E_NONE;""",
     lambda v: v[1] * v[6] * v[3] * (v[2] * v[5] / v[4] + v[7] * 1e-3 * math.sqrt(1 - v[5] ** 2)),
     [1, 0.0225, 50, 10, 0.8, 27.06, 0.08], noinv=[5],
     anchors=[({1: 1, 2: 0.0225, 3: 50, 4: 10, 5: 0.8, 6: 27.06, 7: 0.08}, 0, 2.5004, 2e-3)])

# =============================================================== Photovoltaique
c = chap("Photovoltaïque, lumière")
cust(c, "pvinc", "Éclairement sur un plan", "E = E0 x sin(alpha)",
     "Un plan reçoit moins de puissance quand les rayons sont rasants : E0 est l'éclairement mesuré perpendiculairement aux "
     "rayons et alpha l'angle (en degrés) entre les rayons et le plan. Plein sud, un panneau bien incliné vise alpha = 90 "
     "degrés à midi.\n"
     "Ex : E0 = 1000 W/m², alpha = 30 degrés : E = 500 W/m².",
     [V("E", "Éclair. du plan", "W/m²"), V("E0", "Éclair. normal", "W/m²"), V("alpha", "Angle rayons", "deg")],
     "return sink(u,x,o,1.0f);", lambda v: v[1] * sin(v[2]), [1000, 30], anchors=[({1: 1000, 2: 30}, 0, 500, 1e-4)])

# =============================================================== Transitoires et Bode (nouveau chapitre)
c = chapter("Transitoires et Bode", "RC, RL, 1er ordre, décibels, filtres")

cust(c, "rcc", "Charge d'un condensateur", "uc = E (1 - exp(-t / (R C)))",
     "Un condensateur initialement déchargé, branché sur une source E à travers R, se charge de façon exponentielle. "
     "Constante de temps tau = R x C (affichée sous les cases) : 63 % de E à t = tau, 95 % à 3 tau, 99 % à 5 tau. C en uF.\n"
     "Ex : E = 12 V, R = 1 kOhm, C = 10 uF, t = 10 ms : uc = 7,59 V.",
     [V("uc", "Tension condo", "V"), V("E", "Source", "V"), V("t", "Instant", "s"), V("R", "Résistance", "Ohm"),
      V("C", "Capacité", "uF")],
     """float tau=x[3]*x[4]*1e-6f;
switch(u){
 case 0: NEED(tau!=0); *o=x[1]*(1.0f-m_exp(-x[2]/tau)); break;
 case 1: {NEED(tau!=0); float d=1.0f-m_exp(-x[2]/tau); NEED(d!=0); *o=x[0]/d;} break;
 case 2: {NEED(x[1]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); *o=-tau*m_log(1.0f-q);} break;
 case 3: {NEED(x[1]!=0&&x[4]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); float l=m_log(1.0f-q); NEED(l!=0); *o=-x[2]/(l*x[4]*1e-6f);} break;
 default: {NEED(x[1]!=0&&x[3]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); float l=m_log(1.0f-q); NEED(l!=0); *o=-x[2]/(l*x[3]*1e-6f);} break;}
return E_NONE;""", lambda v: v[1] * (1 - math.exp(-v[2] / (v[3] * v[4] * 1e-6))), [12, 0.01, 1000, 10],
     aux=("tau", "s", "x[3]*x[4]*1e-6f"), anchors=[({1: 12, 2: 0.01, 3: 1000, 4: 10}, 0, 7.5855, 1e-3)])
cust(c, "rcd", "Décharge d'un condensateur", "uc = E x exp(-t / (R C))",
     "Un condensateur chargé sous E se décharge dans une résistance R : la tension décroît de façon exponentielle. À t = tau "
     "= R C il reste 37 % de E, à 3 tau 5 %, à 5 tau moins de 1 %. C en uF.\n"
     "Ex : E = 12 V, R = 1 kOhm, C = 10 uF, t = 10 ms : uc = 4,41 V.",
     [V("uc", "Tension condo", "V"), V("E", "Tension initiale", "V"), V("t", "Instant", "s"), V("R", "Résistance", "Ohm"),
      V("C", "Capacité", "uF")],
     """float tau=x[3]*x[4]*1e-6f;
switch(u){
 case 0: NEED(tau!=0); *o=x[1]*m_exp(-x[2]/tau); break;
 case 1: {NEED(tau!=0); *o=x[0]/m_exp(-x[2]/tau);} break;
 case 2: {NEED(x[1]!=0); float q=x[0]/x[1]; RNG(q<=0||q>1.0f); *o=-tau*m_log(q);} break;
 case 3: {NEED(x[1]!=0&&x[4]!=0); float q=x[0]/x[1]; RNG(q<=0||q>1.0f); float l=m_log(q); NEED(l!=0); *o=-x[2]/(l*x[4]*1e-6f);} break;
 default: {NEED(x[1]!=0&&x[3]!=0); float q=x[0]/x[1]; RNG(q<=0||q>1.0f); float l=m_log(q); NEED(l!=0); *o=-x[2]/(l*x[3]*1e-6f);} break;}
return E_NONE;""", lambda v: v[1] * math.exp(-v[2] / (v[3] * v[4] * 1e-6)), [12, 0.01, 1000, 10],
     aux=("tau", "s", "x[3]*x[4]*1e-6f"), anchors=[({1: 12, 2: 0.01, 3: 1000, 4: 10}, 0, 4.4146, 1e-3)])
cust(c, "rlmont", "Courant dans une bobine", "i = (U/R) (1 - exp(-t R / L))",
     "Une bobine L en série avec R, branchée sur une tension continue U : le courant s'établit progressivement (on ne "
     "peut pas le changer instantanément). Constante de temps tau = L / R (sous les cases). Valeur finale U / R. L en mH. "
     "La résistance R ne se calcule pas ici (elle est dans l'exponentielle et en dehors).\n"
     "Ex : U = 24 V, R = 10 Ohm, L = 100 mH, t = 20 ms : i = 2,075 A.",
     [V("i", "Courant", "A"), V("U", "Tension", "V"), V("R", "Résistance", "Ohm"), V("L", "Inductance", "mH"),
      V("t", "Instant", "s")],
     """if(u==2) return E_NOINV;
switch(u){
 case 0: NEED(x[2]!=0&&x[3]!=0); *o=x[1]/x[2]*(1.0f-m_exp(-x[4]*x[2]/(x[3]*1e-3f))); break;
 case 1: {NEED(x[3]!=0); float d=1.0f-m_exp(-x[4]*x[2]/(x[3]*1e-3f)); NEED(d!=0); *o=x[0]*x[2]/d;} break;
 case 3: {NEED(x[1]!=0&&x[2]!=0); float q=x[0]*x[2]/x[1]; RNG(q<0||q>=1.0f); float l=m_log(1.0f-q); NEED(l!=0); *o=-x[4]*x[2]/(l*1e-3f);} break;
 default: {NEED(x[1]!=0&&x[2]!=0); float q=x[0]*x[2]/x[1]; RNG(q<0||q>=1.0f); *o=-(x[3]*1e-3f/x[2])*m_log(1.0f-q);} break;}
return E_NONE;""", lambda v: v[1] / v[2] * (1 - math.exp(-v[4] * v[2] / (v[3] * 1e-3))), [24, 10, 100, 0.02],
     noinv=[2], aux=("tau", "s", "x[2]!=0?x[3]*1e-3f/x[2]:0.0f"),
     anchors=[({1: 24, 2: 10, 3: 100, 4: 0.02}, 0, 2.0752, 1e-3)])
cust(c, "ech1", "Échelon du 1er ordre", "s = sinf x (1 - exp(-t / tau))",
     "Réponse d'un système du premier ordre à un échelon : thermique, vitesse d'un moteur, circuit RC ou RL... sinf est la "
     "valeur finale, tau la constante de temps. 63 % de sinf à t = tau, 95 % à 3 tau.\n"
     "Ex : sinf = 10, tau = 10 ms, t = 30 ms : s = 9,50.",
     [V("s", "Valeur à t", ""), V("sinf", "Valeur finale", ""), V("t", "Instant", "s"), V("tau", "Constante tau", "s")],
     """switch(u){
 case 0: NEED(x[3]!=0); *o=x[1]*(1.0f-m_exp(-x[2]/x[3])); break;
 case 1: {NEED(x[3]!=0); float d=1.0f-m_exp(-x[2]/x[3]); NEED(d!=0); *o=x[0]/d;} break;
 case 2: {NEED(x[1]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); *o=-x[3]*m_log(1.0f-q);} break;
 default: {NEED(x[1]!=0); float q=x[0]/x[1]; RNG(q<0||q>=1.0f); float l=m_log(1.0f-q); NEED(l!=0); *o=-x[2]/l;} break;}
return E_NONE;""", lambda v: v[1] * (1 - math.exp(-v[2] / v[3])), [10, 0.03, 0.01],
     anchors=[({1: 10, 2: 0.03, 3: 0.01}, 0, 9.5021, 1e-3)])
mono(c, "taurc", "Constante de temps RC", "tau = R x C",
     "Constante de temps d'un circuit R, C : durée de référence de la charge et de la décharge (C en uF).\n"
     "Ex : 1 kOhm et 10 uF : tau = 10 ms.",
     [V("tau", "Constante tau", "s"), V("R", "Résistance", "Ohm"), V("C", "Capacité", "uF")], 1e-6, [1, 1], [1000, 10],
     anchors=[({1: 1000, 2: 10}, 0, 0.01, 1e-4)])
mono(c, "taurl", "Constante de temps RL", "tau = L / R",
     "Constante de temps d'un circuit R, L : durée caractéristique d'établissement du courant (L en mH).\n"
     "Ex : 100 mH et 10 Ohm : tau = 10 ms.",
     [V("tau", "Constante tau", "s"), V("L", "Inductance", "mH"), V("R", "Résistance", "Ohm")], 1e-3, [1, -1], [100, 10],
     anchors=[({1: 100, 2: 10}, 0, 0.01, 1e-4)])
cust(c, "gdbv", "Gain en dB (tensions)", "G = 20 log(Vs / Ve)",
     "Gain en décibels d'un système à partir des tensions (ou des courants). +20 dB : tension x 10 ; +6 dB : x 2 ; "
     "0 dB : inchangé ; -3 dB : x 0,707 (fréquence de coupure) ; -20 dB : divisé par 10.\n"
     "Ex : Vs = 0,5 V, Ve = 5 V : G = -20 dB.",
     [V("G", "Gain", "dB"), V("Vs", "Tension sortie", "V"), V("Ve", "Tension entrée", "V")],
     """switch(u){
 case 0: {NEED(x[2]!=0); float q=x[1]/x[2]; RNG(q<=0); *o=20.0f*m_log10(q);} break;
 case 1: *o=x[2]*m_pow10(x[0]*0.05f); break;
 default: *o=x[1]/m_pow10(x[0]*0.05f); break;}
return E_NONE;""", lambda v: 20 * math.log10(v[1] / v[2]), [0.5, 5], anchors=[({1: 0.5, 2: 5}, 0, -20, 1e-4), ({1: 1.41421356, 2: 1}, 0, 3.0103, 1e-3)])
cust(c, "gdbp", "Gain en dB (puissances)", "G = 10 log(Ps / Pe)",
     "Gain en décibels à partir des puissances. +3 dB : puissance x 2 ; +10 dB : x 10 ; -3 dB : divisée par 2. "
     "Les décibels s'ajoutent quand on met des étages en série.\n"
     "Ex : Pe = 1 W, Ps = 100 W : G = 20 dB.",
     [V("G", "Gain", "dB"), V("Ps", "Puiss. sortie", "W"), V("Pe", "Puiss. entrée", "W")],
     """switch(u){
 case 0: {NEED(x[2]!=0); float q=x[1]/x[2]; RNG(q<=0); *o=10.0f*m_log10(q);} break;
 case 1: *o=x[2]*m_pow10(x[0]*0.1f); break;
 default: *o=x[1]/m_pow10(x[0]*0.1f); break;}
return E_NONE;""", lambda v: 10 * math.log10(v[1] / v[2]), [100, 1], anchors=[({1: 100, 2: 1}, 0, 20, 1e-4)])
cust(c, "plg", "Passe-bas : gain", "G = -10 log(1 + (f / fc)²)",
     "Gain d'un filtre passe-bas du premier ordre à la fréquence f : -3 dB à f = fc, -20 dB par décade au-delà (c'est une "
     "pente de -20 dB/décade).\n"
     "Ex : f = 500 Hz, fc = 100 Hz : G = -14,15 dB.",
     [V("G", "Gain", "dB"), V("f", "Fréquence", "Hz"), V("fc", "Fréq. coupure", "Hz")],
     """if(u==0){NEED(x[2]!=0); float r=x[1]/x[2]; *o=-10.0f*m_log10(1.0f+r*r); return E_NONE;}
float a=m_pow10(-x[0]*0.1f)-1.0f;
RNG(x[0]>0||a<0);
if(u==1){*o=x[2]*SQRT(a); return E_NONE;}
NEED(a>0);
*o=x[1]/SQRT(a);
return E_NONE;""", lambda v: -10 * math.log10(1 + (v[1] / v[2]) ** 2), [500, 100],
     anchors=[({1: 100, 2: 100}, 0, -3.0103, 1e-3), ({1: 500, 2: 100}, 0, -14.150, 1e-3)])
cust(c, "plp", "Passe-bas : phase", "phi = -atan(f / fc)",
     "Phase de la sortie par rapport à l'entrée pour un filtre passe-bas du premier ordre : 0 degré en basse fréquence, "
     "-45 degrés à f = fc, tend vers -90 degrés en haute fréquence.\n"
     "Ex : f = 200 Hz, fc = 100 Hz : phi = -63,4 degrés.",
     [V("phi", "Phase", "deg"), V("f", "Fréquence", "Hz"), V("fc", "Fréq. coupure", "Hz")],
     """if(u==0){NEED(x[2]!=0); *o=-m_atand(x[1]/x[2]); return E_NONE;}
RNG(x[0]>0||x[0]<=-90.0f);
float t=m_tand(-x[0]);
if(u==1){*o=x[2]*t; return E_NONE;}
NEED(t!=0);
*o=x[1]/t;
return E_NONE;""", lambda v: -math.degrees(math.atan(v[1] / v[2])), [200, 100],
     anchors=[({1: 100, 2: 100}, 0, -45, 1e-4), ({1: 200, 2: 100}, 0, -63.435, 1e-3)])
mono(c, "fcrc", "Filtre RC : fc", "fc = 1 / (2 x pi x R x C)",
     "Fréquence de coupure à -3 dB d'un filtre RC (passe-bas si on prend la sortie aux bornes de C, passe-haut aux bornes de "
     "R). C en uF.\n"
     "Ex : R = 1 kOhm, C = 0,1 uF : fc = 1592 Hz.",
     [V("fc", "Fréq. coupure", "Hz"), V("R", "Résistance", "Ohm"), V("C", "Capacité", "uF")], 1e6 / TWOPI, [-1, -1], [1000, 0.1],
     anchors=[({1: 1000, 2: 0.1}, 0, 1591.55, 1e-3)])
mono(c, "fcrl", "Filtre RL : fc", "fc = R / (2 x pi x L)",
     "Fréquence de coupure à -3 dB d'un filtre RL (passe-bas si on prend la sortie aux bornes de R). L en mH.\n"
     "Ex : R = 100 Ohm, L = 10 mH : fc = 1592 Hz.",
     [V("fc", "Fréq. coupure", "Hz"), V("R", "Résistance", "Ohm"), V("L", "Inductance", "mH")], 1e3 / TWOPI, [1, -1], [100, 10],
     anchors=[({1: 100, 2: 10}, 0, 1591.55, 1e-3)])

# ordre : "Transitoires et Bode" apres "Asservissements"
_new = dsl.CHAPTERS.pop()
_i = next(i for i, ch in enumerate(dsl.CHAPTERS) if ch["title"] == "Asservissements")
dsl.CHAPTERS.insert(_i + 1, _new)
