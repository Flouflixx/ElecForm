"""Fiches ajoutees en decembre 2026 (version 1.1) : ce qui manquait par rapport au programme du BTS Electrotechnique
(referentiel 2020, programme de physique appliquee, formulaires de BTS). Chaque fiche a un exemple chiffre (anchors)
recalcule a la main, et gen.py verifie en plus que chaque case se retrouve a partir des autres."""
from dsl import *
import dsl, math

SQ3, SQ2, TWOPI, PI = dsl.SQ3, dsl.SQ2, dsl.TWOPI, dsl.PI
R = math.radians
cos = lambda d: math.cos(R(d))


def chap(title):
    return next(c for c in dsl.CHAPTERS if c["title"] == title)


def move_after(title, after):
    """range le chapitre 'title' juste apres le chapitre 'after' dans le menu"""
    c = chap(title)
    dsl.CHAPTERS.remove(c)
    dsl.CHAPTERS.insert(dsl.CHAPTERS.index(chap(after)) + 1, c)


# =============================================================== Lois de base
c = chap("Lois de base")
cust(c, "thev", "Générateur de Thévenin", "I = Eth / (Rth + R)",
     "Une source réelle (pile, batterie, alimentation, réseau vu d'un point) se modélise par une source parfaite Eth en série "
     "avec une résistance interne Rth. Branchée sur une charge R, elle donne ce courant : c'est le point de fonctionnement. "
     "La tension aux bornes de la charge vaut alors U = R x I.\n"
     "Ex : Eth = 12 V, Rth = 2 Ohm, R = 10 Ohm : I = 1 A (et U = 10 V).",
     [V("I", "Courant", "A"), V("Eth", "Tension à vide", "V"), V("Rth", "Rés. interne", "Ohm"), V("R", "Charge", "Ohm")],
     """switch(u){
 case 0: NEED(x[2]+x[3]!=0); *o=x[1]/(x[2]+x[3]); break;
 case 1: *o=x[0]*(x[2]+x[3]); break;
 case 2: NEED(x[0]!=0); *o=x[1]/x[0]-x[3]; break;
 default: NEED(x[0]!=0); *o=x[1]/x[0]-x[2]; break;}
return E_NONE;""", lambda v: v[1] / (v[2] + v[3]), [12, 2, 10],
     anchors=[({1: 12, 2: 2, 3: 10}, 0, 1.0, 1e-4)])
mono(c, "champe", "Champ électrique", "E = U / d",
     "Champ électrique entre deux conducteurs séparés de d sous la tension U. Si E dépasse la rigidité diélectrique de "
     "l'isolant (air sec : environ 3 kV/mm, soit 3e6 V/m), un arc se forme : c'est la foudre ou l'arc électrique.\n"
     "Ex : 20 kV sur 1 cm : E = 2e6 V/m (pas d'arc dans l'air sec).",
     [V("E", "Champ", "V/m"), V("U", "Tension", "V"), V("d", "Distance", "m")], 1, [1, -1], [20000, 0.01],
     anchors=[({1: 20000, 2: 0.01}, 0, 2e6, 1e-4)])

# =============================================================== Sinusoidal (et periodique)
c = chap("Sinusoïdal")
c["sub"] = "Valeurs, impédances, RLC, résonance, facteur de forme"
mono(c, "fforme", "Facteur de forme", "F = U / <u>",
     "Rapport entre la valeur efficace (U, voltmètre en AC+DC) et la valeur moyenne (<u>, voltmètre en DC). Sinus redressé "
     "double alternance : F = 1,11 ; tension continue parfaite : F = 1. Le taux d'ondulation vaut rac(F² - 1).\n"
     "Ex : U = 230 V, <u> = 207,1 V : F = 1,11.",
     [V("F", "Facteur forme", ""), V("U", "Val. efficace", "V"), V("Um", "Val. moyenne", "V")], 1, [1, -1], [230, 207.1],
     anchors=[({1: 230, 2: 207.1}, 0, 1.11058, 1e-4)])
quad(c, "ueffdc", "Efficace avec du continu", "U = rac(<u>² + Ua²)",
     "Un signal périodique = une partie continue (sa valeur moyenne <u>) + une partie alternative (efficace Ua). Sa valeur "
     "efficace totale (multimètre TRMS en AC+DC) se calcule ainsi. Avec des harmoniques : U = rac(<u>² + U1² + U2² + ...).\n"
     "Ex : <u> = 12 V et Ua = 5 V : U = 13 V.",
     [V("U", "Eff. AC+DC", "V"), V("Um", "Moyenne (DC)", "V"), V("Ua", "Eff. AC", "V")], [1, 1], [12, 5],
     anchors=[({1: 12, 2: 5}, 0, 13, 1e-4)])

# =============================================================== Puissances
c = chap("Puissances")
mono(c, "fp", "Facteur de puissance", "fp = P / S",
     "Définition générale, valable même avec des harmoniques. En sinusoïdal pur, fp = cos phi. Un fp faible oblige à "
     "surdimensionner les câbles et le transformateur (S plus grand pour la même puissance utile).\n"
     "Ex : P = 8 kW et S = 10 kVA : fp = 0,8.",
     [V("fp", "Facteur puiss.", ""), V("P", "P active", "W"), V("S", "P apparente", "VA")], 1, [1, -1], [8000, 10000],
     anchors=[({1: 8000, 2: 10000}, 0, 0.8, 1e-4)])

# =============================================================== Energie et mecanique
c = chap("Énergie et mécanique")
c["sub"] = "Travail, énergie, couple, PFD, rendement"
mono(c, "pfd", "PFD en translation", "F = m x a",
     "Principe fondamental de la dynamique : la somme des forces F (motrices moins résistantes) donne l'accélération a "
     "d'une masse m. a = 0 : vitesse constante ou arrêt.\n"
     "Ex : 1200 kg accélérés à 2 m/s² : F = 2400 N.",
     [V("F", "Force (somme)", "N"), V("m", "Masse", "kg"), V("a", "Accélération", "m/s²")], 1, [1, 1], [1200, 2],
     anchors=[({1: 1200, 2: 2}, 0, 2400, 1e-4)])
cust(c, "mua_v", "Mouv. accéléré : vitesse", "v = v0 + a x t",
     "Vitesse après une durée t d'accélération constante a, en partant de la vitesse v0. Freinage : a négatif. En rotation, "
     "même formule avec w (rad/s) et l'accélération angulaire.\n"
     "Ex : départ arrêté, a = 2 m/s², t = 5 s : v = 10 m/s (36 km/h).",
     [V("v", "Vitesse finale", "m/s"), V("v0", "Vitesse départ", "m/s", "0"), V("a", "Accélération", "m/s²"),
      V("t", "Durée", "s")],
     """switch(u){
 case 0: *o=x[1]+x[2]*x[3]; break;
 case 1: *o=x[0]-x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[0]-x[1])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[0]-x[1])/x[2]; break;}
return E_NONE;""", lambda v: v[1] + v[2] * v[3], [3, 2, 5],
     anchors=[({1: 0, 2: 2, 3: 5}, 0, 10, 1e-4)])
mono(c, "mua_d", "Mouv. accéléré : distance", "d = 1/2 x a x t²",
     "Distance parcourue en partant de l'arrêt avec une accélération constante a pendant t. Sert pour une phase "
     "d'accélération ou de freinage d'un convoyeur, d'un ascenseur, d'un véhicule.\n"
     "Ex : a = 2 m/s² pendant 5 s : d = 25 m.",
     [V("d", "Distance", "m"), V("a", "Accélération", "m/s²"), V("t", "Durée", "s")], 0.5, [1, 2], [2, 5],
     anchors=[({1: 2, 2: 5}, 0, 25, 1e-4)])
mono(c, "moment", "Moment d'une force", "T = F x d",
     "Couple créé par une force F perpendiculaire au bras de levier de longueur d (distance entre l'axe et la droite "
     "d'action de la force). Treuil : d = rayon du tambour.\n"
     "Ex : 50 N au bout d'une manivelle de 0,3 m : T = 15 N.m.",
     [V("T", "Moment", "N.m"), V("F", "Force", "N"), V("d", "Bras de levier", "m")], 1, [1, 1], [50, 0.3],
     anchors=[({1: 50, 2: 0.3}, 0, 15, 1e-4)])
mono(c, "jcyl", "Inertie d'un cylindre plein", "J = 1/2 x m x R²",
     "Moment d'inertie d'un cylindre plein (rotor, tambour, volant) tournant autour de son axe. Cylindre creux à paroi "
     "mince : J = m x R².\n"
     "Ex : 20 kg, rayon 0,1 m : J = 0,1 kg.m².",
     [V("J", "Inertie", "kg.m²"), V("m", "Masse", "kg"), V("R", "Rayon", "m")], 0.5, [1, 2], [20, 0.1],
     anchors=[({1: 20, 2: 0.1}, 0, 0.1, 1e-4)])
mono(c, "cquad", "Charge quadratique", "T2 = T1 x (n2 / n1)²",
     "Pompe centrifuge, ventilateur : le couple résistant varie comme le carré de la vitesse (et la puissance comme le "
     "cube). Sert à trouver le point de fonctionnement à une autre vitesse, par exemple avec un variateur.\n"
     "Ex : 40 N.m à 1500 tr/min : à 1000 tr/min, T2 = 17,78 N.m.",
     [V("T2", "Couple à n2", "N.m"), V("T1", "Couple à n1", "N.m"), V("n2", "Vitesse 2", "tr/min"),
      V("n1", "Vitesse 1", "tr/min")], 1, [1, 2, -2], [40, 1000, 1500],
     anchors=[({1: 40, 2: 1000, 3: 1500}, 0, 17.7778, 1e-4)])
mono(c, "fcharge", "Facteur de charge", "Fc = E / (Pn x t)",
     "Énergie réellement produite par une installation divisée par celle qu'elle produirait à pleine puissance tout le "
     "temps. Ordres de grandeur : éolien terrestre 0,22 à 0,25 ; photovoltaïque 0,12 à 0,15 ; nucléaire 0,7 à 0,8. Sert "
     "à dimensionner : Pn = E / (Fc x t). Sur un an, t = 8760 h.\n"
     "Ex : éolienne de 2000 kW qui produit 4 400 000 kWh en un an : Fc = 0,251.",
     [V("Fc", "Facteur charge", ""), V("E", "Énergie produite", "kWh"), V("Pn", "Puiss. nominale", "kW"),
      V("t", "Durée", "h", "8760")], 1, [1, -1, -1], [4.4e6, 2000, 8760],
     anchors=[({1: 4.4e6, 2: 2000}, 0, 0.251142, 1e-4)])

# =============================================================== Thermique (nouveau chapitre)
c = chapter("Thermique", "Chaleur, paroi, échauffement, rayonnement")
lin(c, "kelvin", "Celsius et kelvin", "T = theta + 273,15",
    "Température absolue T (en kelvin) à partir de la température theta en degrés Celsius. 0 K = -273,15 degrés. Un écart "
    "de 1 degrés vaut un écart de 1 K. Obligatoire pour le rayonnement (loi de Stefan, loi de Wien).\n"
    "Ex : 25 degrés = 298,15 K.",
    [V("T", "Absolue", "K"), V("theta", "Celsius", "degC")], 273.15, [1], [25],
    anchors=[({1: 25}, 0, 298.15, 1e-6)])
mono(c, "qmc", "Énergie pour chauffer", "Q = m x c x dT",
     "Énergie à apporter pour élever de dT la température d'une masse m (variation d'énergie interne). c : capacité "
     "thermique massique ; eau 4185, acier 460, cuivre 385, aluminium 900 J/(kg.K). 1 kWh = 3,6e6 J.\n"
     "Ex : 200 L d'eau chauffés de 50 degrés : Q = 41,85e6 J (11,6 kWh).",
     [V("Q", "Énergie", "J"), V("m", "Masse", "kg"), V("c", "Capacité massique", "J/kg/K", "4185"),
      V("dT", "Élévation", "K")], 1, [1, 1, 1], [200, 4185, 50],
     anchors=[({1: 200, 3: 50}, 0, 41.85e6, 1e-4)])
mono(c, "qml", "Changement d'état", "Q = m x L",
     "Énergie pour faire fondre ou vaporiser une masse m sans changer sa température. L : chaleur latente ; fusion de la "
     "glace 334 000 J/kg, vaporisation de l'eau 2 260 000 J/kg.\n"
     "Ex : faire fondre 2 kg de glace : Q = 668 000 J.",
     [V("Q", "Énergie", "J"), V("m", "Masse", "kg"), V("L", "Chaleur latente", "J/kg", "334000")], 1, [1, 1],
     [2, 334000], anchors=[({1: 2}, 0, 668000, 1e-4)])
mono(c, "tchauf", "Temps de chauffe", "t = m x c x dT / P",
     "Durée pour chauffer une masse m de dT avec une puissance de chauffe P, sans pertes. Avec des pertes, utilise la "
     "puissance réellement transmise (rendement x P).\n"
     "Ex : chauffe-eau 200 L, +50 degrés, 2200 W : t = 19 023 s (5 h 17).",
     [V("t", "Durée", "s"), V("m", "Masse", "kg"), V("c", "Capacité massique", "J/kg/K", "4185"),
      V("dT", "Élévation", "K"), V("P", "Puissance", "W")], 1, [1, 1, 1, -1], [200, 4185, 50, 2200],
     anchors=[({1: 200, 3: 50, 4: 2200}, 0, 19022.73, 1e-4)])
mono(c, "rthp", "Résistance thermique paroi", "Rth = e / (lambda x S)",
     "Résistance d'une paroi au passage de la chaleur par conduction. e : épaisseur ; lambda : conductivité thermique "
     "(cuivre 390, acier 50, brique 0,8, laine de verre 0,04 W/(m.K)) ; S : surface. Des parois l'une sur l'autre : les "
     "Rth s'ajoutent.\n"
     "Ex : mur de brique de 0,2 m, 10 m² : Rth = 0,025 K/W.",
     [V("Rth", "Rés. thermique", "K/W"), V("e", "Épaisseur", "m"), V("lam", "Conductivité", "W/m/K"),
      V("S", "Surface", "m²")], 1, [1, -1, -1], [0.2, 0.8, 10],
     anchors=[({1: 0.2, 2: 0.8, 3: 10}, 0, 0.025, 1e-4)])
mono(c, "fluxth", "Flux thermique", "P = dT / Rth",
     "Puissance thermique (flux) qui traverse une résistance thermique quand il y a l'écart de température dT entre ses "
     "deux faces. C'est la loi d'Ohm de la thermique : dT comme une tension, P comme un courant.\n"
     "Ex : 20 degrés d'écart à travers Rth = 0,025 K/W : P = 800 W.",
     [V("P", "Flux", "W"), V("dT", "Écart", "K"), V("Rth", "Rés. thermique", "K/W")], 1, [1, -1], [20, 0.025],
     anchors=[({1: 20, 2: 0.025}, 0, 800, 1e-4)])
cust(c, "tjonc", "Échauffement d'un composant", "theta = theta_a + Rth x P",
     "Température finale d'un composant (semi-conducteur et son dissipateur, enroulement de machine, câble) qui dissipe P "
     "dans une ambiance à theta_a. Rth : résistance thermique totale jusqu'à l'air ambiant.\n"
     "Ex : 30 W, Rth = 1,5 K/W, ambiance 40 degrés : theta = 85 degrés.",
     [V("th", "Température", "degC"), V("tha", "Ambiante", "degC", "40"), V("Rth", "Rés. thermique", "K/W"),
      V("P", "Puissance dissipée", "W")],
     """switch(u){
 case 0: *o=x[1]+x[2]*x[3]; break;
 case 1: *o=x[0]-x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[0]-x[1])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[0]-x[1])/x[2]; break;}
return E_NONE;""", lambda v: v[1] + v[2] * v[3], [40, 1.5, 30],
     anchors=[({2: 1.5, 3: 30}, 0, 85, 1e-4)])
mono(c, "tauth", "Constante de temps thermique", "tau = Rth x Cth",
     "Un corps qui chauffe suit une exponentielle (1er ordre) : 63 % de l'échauffement final à tau, 95 % à 3 tau. Cth = m x c "
     "est sa capacité thermique. Pour la courbe, voir la fiche Échelon du 1er ordre.\n"
     "Ex : Rth = 0,5 K/W et Cth = 2000 J/K : tau = 1000 s (16 min 40).",
     [V("tau", "Constante temps", "s"), V("Rth", "Rés. thermique", "K/W"), V("Cth", "Capacité therm.", "J/K")], 1, [1, 1],
     [0.5, 2000], anchors=[({1: 0.5, 2: 2000}, 0, 1000, 1e-4)])
cust(c, "stefan", "Rayonnement (Stefan)", "P = eps x sigma x S x (T²)²",
     "Puissance rayonnée par une surface S à la température absolue T (en kelvin !), avec sigma = 5,67e-8 (unités SI). "
     "L'émissivité eps est entre 0 et 1 (corps noir : 1). La puissance rayonnée croît très vite avec la température.\n"
     "Ex : 1 m² à 100 degrés (373,15 K), eps = 0,9 : P = 989,5 W.",
     [V("P", "Puissance", "W"), V("eps", "Émissivité", "", "1"), V("S", "Surface", "m²"), V("T", "Température", "K")],
     """const float sg=5.670374e-8f; float t4=x[3]*x[3]*x[3]*x[3];
switch(u){
 case 0: *o=x[1]*sg*x[2]*t4; break;
 case 1: NEED(x[2]*t4!=0); *o=x[0]/(sg*x[2]*t4); break;
 case 2: NEED(x[1]*t4!=0); *o=x[0]/(sg*x[1]*t4); break;
 default: {NEED(x[1]*x[2]!=0); float q=x[0]/(sg*x[1]*x[2]); RNG(q<0); *o=SQRT(SQRT(q));} break;}
return E_NONE;""", lambda v: v[1] * 5.670374e-8 * v[2] * v[3] ** 4, [0.9, 1, 373.15],
     anchors=[({1: 0.9, 2: 1, 3: 373.15}, 0, 989.5, 2e-4)])
move_after("Thermique", "Énergie et mécanique")

# =============================================================== Fluides et eolien (nouveau chapitre)
c = chapter("Fluides et éolien", "Débit, pression, turbine, éolienne")
mono(c, "qv", "Débit volumique", "Qv = v x S",
     "Débit d'un fluide qui passe à la vitesse moyenne v dans une conduite de section S. Le débit se conserve : si la "
     "section diminue, la vitesse augmente (équation de continuité). 1 m3/h = 1/3600 m3/s.\n"
     "Ex : 2 m/s dans 0,01 m² : Qv = 0,02 m3/s (72 m3/h).",
     [V("Qv", "Débit", "m3/s"), V("v", "Vitesse", "m/s"), V("S", "Section", "m²")], 1, [1, 1], [2, 0.01],
     anchors=[({1: 2, 2: 0.01}, 0, 0.02, 1e-4)])
mono(c, "qm", "Débit massique", "Qm = rho x Qv",
     "Masse de fluide qui passe par seconde. rho : masse volumique (eau 1000 kg/m3, air 1,2 kg/m3).\n"
     "Ex : 0,02 m3/s d'eau : Qm = 20 kg/s.",
     [V("Qm", "Débit massique", "kg/s"), V("rho", "Masse volumique", "kg/m3", "1000"), V("Qv", "Débit", "m3/s")], 1,
     [1, 1], [1000, 0.02], anchors=[({2: 0.02}, 0, 20, 1e-4)])
mono(c, "pfs", "Pression", "p = F / S",
     "Pression exercée par une force F répartie sur une surface S. 1 bar = 1e5 Pa ; 1 atm = 101 325 Pa. Pression "
     "absolue = pression relative (manomètre) + pression atmosphérique.\n"
     "Ex : 500 N sur 0,01 m² : p = 50 000 Pa (0,5 bar).",
     [V("p", "Pression", "Pa"), V("F", "Force", "N"), V("S", "Surface", "m²")], 1, [1, -1], [500, 0.01],
     anchors=[({1: 500, 2: 0.01}, 0, 50000, 1e-4)])
mono(c, "rhogh", "Statique des fluides", "dp = rho x g x h",
     "Différence de pression entre deux points d'un fluide au repos séparés de la hauteur h (g = 9,81). Dans l'eau : "
     "environ 1 bar tous les 10 m.\n"
     "Ex : 10 m d'eau : dp = 98 100 Pa (0,98 bar).",
     [V("dp", "Écart pression", "Pa"), V("rho", "Masse volumique", "kg/m3", "1000"), V("h", "Hauteur", "m")], 9.81,
     [1, 1], [1000, 10], anchors=[({2: 10}, 0, 98100, 1e-4)])
cust(c, "torri", "Vitesse d'écoulement", "v = rac(2 x g x h)",
     "Théorème de Bernoulli appliqué à un réservoir qui se vide par le bas (formule de Torricelli) : vitesse de sortie du "
     "fluide sous une hauteur h, sans pertes (g = 9,81). C'est aussi la vitesse d'un objet qui tombe de h.\n"
     "Ex : h = 5 m : v = 9,90 m/s.",
     [V("v", "Vitesse", "m/s"), V("h", "Hauteur", "m")],
     """if(u==0){RNG(x[1]<0); *o=SQRT(2.0f*9.81f*x[1]);} else *o=x[0]*x[0]/(2.0f*9.81f);
return E_NONE;""", lambda v: math.sqrt(2 * 9.81 * v[1]), [5], anchors=[({1: 5}, 0, 9.90454, 1e-4)])
mono(c, "reyn", "Nombre de Reynolds", "Re = v x d / nu",
     "Dit si l'écoulement dans une conduite de diamètre d est laminaire (Re < 2000) ou turbulent (Re > 3000). nu : "
     "viscosité cinématique (eau à 20 degrés : 1e-6 m²/s). Sert ensuite à calculer les pertes de charge.\n"
     "Ex : eau à 1 m/s dans 5 cm : Re = 50 000 (turbulent).",
     [V("Re", "Reynolds", ""), V("v", "Vitesse", "m/s"), V("d", "Diamètre", "m"), V("nu", "Viscosité cin.", "m²/s", "1e-6")],
     1, [1, 1, -1], [1, 0.05, 1e-6], anchors=[({1: 1, 2: 0.05}, 0, 50000, 1e-4)])
mono(c, "turb", "Turbine hydraulique", "P = eta x rho x g x Qv x H",
     "Puissance fournie par une turbine (centrale hydraulique) sous une hauteur de chute H avec un débit Qv (g = 9,81). Pour "
     "une pompe, c'est l'inverse : P absorbée = rho g Qv H / eta (fiche Pompage).\n"
     "Ex : eta = 0,9, 2 m3/s d'eau, chute de 50 m : P = 882 900 W.",
     [V("P", "Puiss. électrique", "W"), V("eta", "Rendement", ""), V("rho", "Masse volumique", "kg/m3", "1000"),
      V("Qv", "Débit", "m3/s"), V("H", "Hauteur chute", "m")], 9.81, [1, 1, 1, 1], [0.9, 1000, 2, 50],
     anchors=[({1: 0.9, 3: 2, 4: 50}, 0, 882900, 1e-4)])
mono(c, "sbal", "Surface balayée (éolienne)", "S = pi x D² / 4",
     "Surface du disque balayé par les pales d'une éolienne de diamètre D (D = 2 x longueur de pale).\n"
     "Ex : rotor de 80 m : S = 5026,5 m².",
     [V("S", "Surface", "m²"), V("D", "Diamètre rotor", "m")], PI / 4, [2], [80],
     anchors=[({1: 80}, 0, 5026.548, 1e-4)])
cust(c, "eol", "Puissance d'une éolienne", "P = 1/2 x rho x S x v³ x Cp",
     "Puissance récupérée sur le vent de vitesse v. Elle varie comme le CUBE de la vitesse : 2 fois plus de vent = 8 fois "
     "plus de puissance. Loi de Betz : Cp ne peut pas dépasser 16/27 = 0,593 ; une bonne éolienne atteint 0,4 à 0,45. "
     "rho de l'air : 1,225 kg/m3.\n"
     "Ex : S = 5026,5 m², vent de 10 m/s, Cp = 0,4 : P = 1,23e6 W.",
     [V("P", "Puissance", "W"), V("rho", "Masse vol. air", "kg/m3", "1.225"), V("S", "Surface", "m²"),
      V("v", "Vitesse vent", "m/s"), V("Cp", "Coefficient Cp", "")],
     """float v3=x[3]*x[3]*x[3];
switch(u){
 case 0: *o=0.5f*x[1]*x[2]*v3*x[4]; break;
 case 1: NEED(x[2]*v3*x[4]!=0); *o=x[0]/(0.5f*x[2]*v3*x[4]); break;
 case 2: NEED(x[1]*v3*x[4]!=0); *o=x[0]/(0.5f*x[1]*v3*x[4]); break;
 case 3: {NEED(x[1]*x[2]*x[4]!=0); float q=x[0]/(0.5f*x[1]*x[2]*x[4]); RNG(q<0); *o=q==0?0.0f:m_exp(m_log(q)/3.0f);} break;
 default: NEED(x[1]*x[2]*v3!=0); *o=x[0]/(0.5f*x[1]*x[2]*v3); break;}
return E_NONE;""", lambda v: 0.5 * v[1] * v[2] * v[3] ** 3 * v[4], [1.225, 5026.548, 10, 0.4],
     anchors=[({2: 5026.548, 3: 10, 4: 0.4}, 0, 1231504, 1e-4)])
move_after("Fluides et éolien", "Thermique")

# =============================================================== Magnetisme
c = chap("Magnétisme")
c["sub"] = "Hopkinson, Boucherot, Faraday, Laplace"
mono(c, "faraday", "Loi de Faraday", "e = N x dPhi / dt",
     "Force électromotrice induite dans une bobine de N spires quand le flux qui la traverse varie de dPhi pendant dt "
     "(valeur moyenne). Le courant induit s'oppose à la variation du flux (loi de Lenz).\n"
     "Ex : 200 spires, le flux varie de 0,01 Wb en 0,05 s : e = 40 V.",
     [V("e", "F.é.m.", "V"), V("N", "Spires", ""), V("dPhi", "Variation flux", "Wb"), V("dt", "Durée", "s")], 1,
     [1, 1, -1], [200, 0.01, 0.05], anchors=[({1: 200, 2: 0.01, 3: 0.05}, 0, 40, 1e-4)])
mono(c, "blv", "Conducteur en mouvement", "e = B x l x v",
     "F.é.m. induite dans un conducteur de longueur l qui se déplace à la vitesse v perpendiculairement à un champ B. "
     "C'est le principe des génératrices et des alternateurs.\n"
     "Ex : B = 0,8 T, l = 0,5 m, v = 10 m/s : e = 4 V.",
     [V("e", "F.é.m.", "V"), V("B", "Champ", "T"), V("l", "Longueur", "m"), V("v", "Vitesse", "m/s")], 1, [1, 1, 1],
     [0.8, 0.5, 10], anchors=[({1: 0.8, 2: 0.5, 3: 10}, 0, 4, 1e-4)])
mono(c, "laplace", "Force de Laplace", "F = B x I x l",
     "Force sur un conducteur de longueur l parcouru par le courant I, placé perpendiculairement à un champ B. C'est le "
     "principe des moteurs électriques. Sens : règle des trois doigts de la main droite.\n"
     "Ex : B = 0,8 T, I = 20 A, l = 0,3 m : F = 4,8 N.",
     [V("F", "Force", "N"), V("B", "Champ", "T"), V("I", "Courant", "A"), V("l", "Longueur", "m")], 1, [1, 1, 1],
     [0.8, 20, 0.3], anchors=[({1: 0.8, 2: 20, 3: 0.3}, 0, 4.8, 1e-4)])
mono(c, "lnr", "Inductance d'une bobine", "L = N² / R",
     "Inductance d'une bobine de N spires sur un circuit magnétique de réluctance R (fiche Réluctance). Un entrefer augmente "
     "R, donc diminue L. Aussi : L = N x Phi / I.\n"
     "Ex : 500 spires, R = 2e5 A/Wb : L = 1,25 H.",
     [V("L", "Inductance", "H"), V("N", "Spires", ""), V("Rm", "Réluctance", "A/Wb")], 1, [2, -1], [500, 2e5],
     anchors=[({1: 500, 2: 2e5}, 0, 1.25, 1e-4)])

# =============================================================== Transformateurs
c = chap("Transformateurs")
mono(c, "snmono", "Mono : puissance apparente", "Sn = U20 x I2n",
     "Puissance apparente nominale d'un transformateur monophasé (plaque signalétique), en VA. Elle fixe le courant "
     "nominal au secondaire.\n"
     "Ex : 230 V et 21,7 A : Sn = 4991 VA (environ 5 kVA).",
     [V("Sn", "P apparente", "VA"), V("U20", "Au secondaire", "V"), V("I2n", "Courant nominal", "A")], 1, [1, 1],
     [230, 21.7], anchors=[({1: 230, 2: 21.7}, 0, 4991, 1e-4)])
mono(c, "mdy", "Tri Dy : rapport", "m = rac(3) x N2 / N1",
     "Transformateur triphasé couplé triangle au primaire, étoile au secondaire (Dyn11, le plus courant en distribution). "
     "Le rapport des tensions entre phases n'est pas N2/N1. Yd : m = N2 / (rac(3) N1) ; Yy et Dd : m = N2 / N1.\n"
     "Ex : N1 = 1690, N2 = 20 : m = 0,0205 (20 kV donnent 410 V).",
     [V("m", "Rapport U20/U1", ""), V("N2", "Spires second.", ""), V("N1", "Spires primaire", "")], SQ3, [1, -1],
     [20, 1690], anchors=[({1: 20, 2: 1690}, 0, 0.0204973, 1e-4)])

# =============================================================== Machine a courant continu
c = chap("Machine à courant continu")
cust(c, "mccgen", "Génératrice : U = E - R I", "U = E - R x I",
     "En génératrice, la tension aux bornes de l'induit est plus petite que la f.é.m. E à cause de la chute de tension dans "
     "la résistance d'induit R (en moteur : U = E + R I).\n"
     "Ex : E = 230 V, R = 0,5 Ohm, I = 20 A : U = 220 V.",
     [V("U", "Tension induit", "V"), V("E", "F.é.m.", "V"), V("R", "Rés. induit", "Ohm"), V("I", "Courant", "A")],
     """switch(u){
 case 0: *o=x[1]-x[2]*x[3]; break;
 case 1: *o=x[0]+x[2]*x[3]; break;
 case 2: NEED(x[3]!=0); *o=(x[1]-x[0])/x[3]; break;
 default: NEED(x[2]!=0); *o=(x[1]-x[0])/x[2]; break;}
return E_NONE;""", lambda v: v[1] - v[2] * v[3], [230, 0.5, 20], anchors=[({1: 230, 2: 0.5, 3: 20}, 0, 220, 1e-4)])
mono(c, "mccser", "Moteur série : couple", "Tem = k x I²",
     "Dans un moteur à excitation série, le flux est créé par le courant d'induit : le couple varie comme le carré du "
     "courant. Très fort couple au démarrage (traction), mais il s'emballe à vide.\n"
     "Ex : k = 0,05 et I = 40 A : Tem = 80 N.m.",
     [V("Tem", "Couple", "N.m"), V("k", "Constante", "N.m/A²"), V("I", "Courant", "A")], 1, [1, 2], [0.05, 40],
     anchors=[({1: 0.05, 2: 40}, 0, 80, 1e-4)])

# =============================================================== Hacheurs
c = chap("Hacheurs")
c["sub"] = "Série, 4 quadrants, élévateur, freinage"
cust(c, "hueff", "Hacheur : tension efficace", "U = rac(alpha) x E",
     "Valeur efficace de la tension de sortie d'un hacheur série (créneaux entre 0 et E). À comparer à la valeur moyenne "
     "alpha x E.\n"
     "Ex : E = 48 V, alpha = 0,25 : U = 24 V (et <u> = 12 V).",
     [V("U", "Tension eff.", "V"), V("alpha", "Rapport cyclique", ""), V("E", "Tension source", "V")],
     """switch(u){
 case 0: RNG(x[1]<0); *o=SQRT(x[1])*x[2]; break;
 case 1: NEED(x[2]!=0); {float q=x[0]/x[2]; *o=q*q;} break;
 default: RNG(x[1]<=0); *o=x[0]/SQRT(x[1]); break;}
return E_NONE;""", lambda v: math.sqrt(v[1]) * v[2], [0.25, 48], anchors=[({1: 0.25, 2: 48}, 0, 24, 1e-4)])
mono(c, "his", "Hacheur : courant source", "<is> = alpha x I",
     "Courant moyen pris à la source par un hacheur série quand le courant de charge I est bien lissé. On retrouve la "
     "conservation de la puissance : E x <is> = <u> x I.\n"
     "Ex : alpha = 0,6 et I = 10 A : <is> = 6 A.",
     [V("Is", "Courant source", "A"), V("alpha", "Rapport cyclique", ""), V("I", "Courant charge", "A")], 1, [1, 1],
     [0.6, 10], anchors=[({1: 0.6, 2: 10}, 0, 6, 1e-4)])
mono(c, "rfrein", "Résistance de freinage", "R = U² / P",
     "Quand un moteur freine, il renvoie de l'énergie sur le bus continu du variateur ; une résistance de freinage la "
     "dissipe. U : tension de bus à laquelle elle s'enclenche ; P : puissance de freinage à dissiper.\n"
     "Ex : bus à 650 V et 5 kW de freinage : R = 84,5 Ohm.",
     [V("R", "Résistance", "Ohm"), V("U", "Tension bus", "V"), V("P", "P freinage", "W")], 1, [2, -1], [650, 5000],
     anchors=[({1: 650, 2: 5000}, 0, 84.5, 1e-4)])

# =============================================================== Redresseurs
c = chap("Redresseurs")
mono(c, "pd3iline", "PD3 : courant en ligne", "I = rac(2/3) x Ic",
     "Pont PD3 avec un courant de charge Ic bien lissé : chaque fil de ligne conduit 2/3 du temps, son courant efficace "
     "vaut 0,816 x Ic. Sert à choisir les câbles et le transformateur en amont.\n"
     "Ex : Ic = 100 A : I = 81,65 A.",
     [V("I", "Eff. en ligne", "A"), V("Ic", "Courant charge", "A")], math.sqrt(2 / 3), [1], [100],
     anchors=[({1: 100}, 0, 81.6497, 1e-4)])
cust(c, "pd3fp", "PD3 : facteur de puissance", "fp = 0,955 x cos(alpha)",
     "Facteur de puissance vu du réseau pour un pont PD3 (courant de charge lissé), avec alpha l'angle de retard (0 pour "
     "des diodes). 0,955 = 3/pi : même avec des diodes, le courant n'est pas sinusoïdal. Pour un PD2 : fp = 0,9 cos(alpha).\n"
     "Ex : alpha = 30 degrés : fp = 0,827.",
     [V("fp", "Facteur puiss.", ""), V("alpha", "Angle de retard", "deg")],
     """if(u==0){*o=0.954929659f*m_cosd(x[1]);} else {float c=x[0]/0.954929659f; RNG(c<-1.0f||c>1.0f); *o=m_acosd(c);}
return E_NONE;""", lambda v: 3 / PI * cos(v[1]), [30], anchors=[({1: 30}, 0, 0.826993, 1e-4)])
cust(c, "ondul", "Taux d'ondulation", "t = (Umax - Umin) / <u>",
     "Mesure la qualité d'une tension redressée et filtrée : écart crête à crête divisé par la valeur moyenne. Plus le "
     "condensateur de filtrage est gros, plus il est faible.\n"
     "Ex : Umax = 14 V, Umin = 10 V, <u> = 12 V : t = 0,333 (33 %).",
     [V("t", "Taux d'ondulation", ""), V("Umax", "Maximum", "V"), V("Umin", "Minimum", "V"), V("Um", "Moyenne", "V")],
     """switch(u){
 case 0: NEED(x[3]!=0); *o=(x[1]-x[2])/x[3]; break;
 case 1: *o=x[2]+x[0]*x[3]; break;
 case 2: *o=x[1]-x[0]*x[3]; break;
 default: NEED(x[0]!=0); *o=(x[1]-x[2])/x[0]; break;}
return E_NONE;""", lambda v: (v[1] - v[2]) / v[3], [14, 10, 12], anchors=[({1: 14, 2: 10, 3: 12}, 0, 0.333333, 1e-4)])
mono(c, "trainond", "Gradateur à train d'ondes", "P = Pmax x n / N",
     "Le gradateur laisse passer n périodes entières du réseau sur un cycle de N périodes : la puissance moyenne d'un "
     "chauffage résistif est réglée sans couper les sinusoïdes (peu de parasites).\n"
     "Ex : 3000 W, 3 périodes sur 10 : P = 900 W.",
     [V("P", "P moyenne", "W"), V("Pmax", "P pleine onde", "W"), V("n", "Périodes passées", ""),
      V("N", "Périodes cycle", "")], 1, [1, 1, -1], [3000, 3, 10], anchors=[({1: 3000, 2: 3, 3: 10}, 0, 900, 1e-4)])

# =============================================================== Onduleurs (nouveau chapitre)
c = chapter("Onduleurs", "Pleine onde, MLI, variateur")
mono(c, "ondpo", "Onduleur pleine onde", "V1 = 0,9 x E",
     "Pont complet commandé en pleine onde : la sortie est un créneau +E / -E. Sa valeur efficace vaut E, mais celle du "
     "fondamental (la sinusoïde utile) vaut 2 rac(2) E / pi = 0,9 E. Le reste, ce sont des harmoniques (3, 5, 7...).\n"
     "Ex : E = 48 V : V1 = 43,2 V.",
     [V("V1", "Fondamental eff.", "V"), V("E", "Tension continue", "V")], 2 * SQ2 / PI, [1], [48],
     anchors=[({1: 48}, 0, 43.2152, 1e-4)])
mono(c, "ondmli1", "MLI, pont monophasé", "V1 = r x E / rac(2)",
     "Onduleur en pont complet à modulation de largeur d'impulsions (MLI sinus-triangle) : r est le taux (ou indice) de "
     "modulation, entre 0 et 1. On règle ainsi l'amplitude du fondamental, et les harmoniques sont rejetés vers la "
     "fréquence de découpage, faciles à filtrer.\n"
     "Ex : E = 400 V, r = 0,8 : V1 = 226,3 V.",
     [V("V1", "Fondamental eff.", "V"), V("r", "Taux modulation", ""), V("E", "Tension continue", "V")], 1 / SQ2, [1, 1],
     [0.8, 400], anchors=[({1: 0.8, 2: 400}, 0, 226.274, 1e-4)])
mono(c, "ondmli3", "MLI, onduleur triphasé", "V1 = r x E / (2 rac(2))",
     "Onduleur triphasé (3 bras) en MLI sinus-triangle : V1 est la tension simple efficace du fondamental ; entre phases, "
     "U1 = rac(3) x V1 = 0,612 x r x E. C'est la structure des variateurs de vitesse.\n"
     "Ex : bus de 540 V, r = 0,9 : V1 = 171,8 V (U1 = 297,6 V).",
     [V("V1", "Simple eff.", "V"), V("r", "Taux modulation", ""), V("E", "Tension continue", "V")], 1 / (2 * SQ2),
     [1, 1], [0.9, 540], anchors=[({1: 0.9, 2: 540}, 0, 171.827, 1e-4)])
move_after("Onduleurs", "Redresseurs")

# =============================================================== Machine asynchrone
c = chap("Machine asynchrone")
c["sub"] = "Glissement, bilan, démarrage, U/f"
mono(c, "pjs32", "Pertes Joule au stator", "PJs = 3/2 x R x I²",
     "R est la résistance mesurée entre deux bornes du stator couplé (étoile ou triangle), I le courant en ligne. Formule "
     "valable pour les deux couplages.\n"
     "Ex : R = 0,8 Ohm entre bornes, I = 10 A : PJs = 120 W.",
     [V("PJs", "Pertes Joule", "W"), V("R", "R entre bornes", "Ohm"), V("I", "Courant ligne", "A")], 1.5, [1, 2],
     [0.8, 10], anchors=[({1: 0.8, 2: 10}, 0, 120, 1e-4)])
mono(c, "uf", "Commande U/f constant", "U2 = U1 x f2 / f1",
     "Un variateur garde U/f constant pour garder le même flux, donc le même couple maximal : il baisse la tension en même "
     "temps que la fréquence. La courbe de couple se décale (même forme) vers la nouvelle vitesse de synchronisme.\n"
     "Ex : 400 V à 50 Hz ; à 35 Hz : U2 = 280 V.",
     [V("U2", "Tension à f2", "V"), V("U1", "Tension à f1", "V", "400"), V("f2", "Fréquence 2", "Hz"),
      V("f1", "Fréquence 1", "Hz", "50")], 1, [1, 1, -1], [400, 35, 50], anchors=[({2: 35}, 0, 280, 1e-4)])

# =============================================================== Machine synchrone
c = chap("Machine synchrone")
mono(c, "mszs", "Alternateur : Zs en c.-c.", "Zs = E / Icc",
     "Impédance synchrone : on prend la f.é.m. à vide E et le courant de court-circuit Icc pour le même courant "
     "d'excitation (mesures par phase).\n"
     "Ex : E = 230 V et Icc = 46 A : Zs = 5 Ohm.",
     [V("Zs", "Imp. synchrone", "Ohm"), V("E", "F.é.m. à vide", "V"), V("Icc", "Courant c.-c.", "A")], 1, [1, -1],
     [230, 46], anchors=[({1: 230, 2: 46}, 0, 5, 1e-4)])
quad(c, "xsms", "Réactance synchrone Xs", "Zs = rac(Xs² + r²)",
     "Une fois Zs connue (essai en court-circuit) et r mesurée en continu, on en tire la réactance synchrone Xs, souvent "
     "très proche de Zs car r est petite.\n"
     "Ex : Zs = 5 Ohm et r = 0,3 Ohm : Xs = 4,991 Ohm.",
     [V("Zs", "Imp. synchrone", "Ohm"), V("Xs", "Réact. synchr.", "Ohm"), V("r", "Résistance", "Ohm")], [1, 1],
     [4.99099, 0.3], anchors=[({0: 5, 2: 0.3}, 1, 4.99099, 1e-4)])
cust(c, "qms", "Alternateur : réactif Q", "Q = 3 V (E cos d - V) / X",
     "Alternateur couplé au réseau : sur-excité (E cos d > V) il fournit du réactif (Q > 0), sous-excité il en absorbe. "
     "d : angle interne en degrés. Si tu cherches V, il y a deux solutions : la calculatrice ne la calcule pas.\n"
     "Ex : V = 230 V, E = 300 V, d = 20 degrés, X = 5 Ohm : Q = 7163 var.",
     [V("Q", "P réactive", "var"), V("V", "Tension simple", "V"), V("E", "F.é.m.", "V"), V("d", "Angle interne", "deg"),
      V("X", "Réact. synchr.", "Ohm")],
     """float v=x[1],e=x[2],cd=m_cosd(x[3]),xs=x[4];
switch(u){
 case 0: NEED(xs!=0); *o=3.0f*v*(e*cd-v)/xs; break;
 case 1: return E_NOINV;
 case 2: NEED(v*cd!=0); *o=(x[0]*xs/(3.0f*v)+v)/cd; break;
 case 3: {NEED(v*e!=0); float c=(x[0]*xs/(3.0f*v)+v)/e; RNG(c<-1.0f||c>1.0f); *o=m_acosd(c);} break;
 default: NEED(x[0]!=0); *o=3.0f*v*(e*cd-v)/x[0]; break;}
return E_NONE;""", lambda v: 3 * v[1] * (v[2] * cos(v[3]) - v[1]) / v[4], [230, 300, 20, 5], noinv=[1],
     anchors=[({1: 230, 2: 300, 3: 20, 4: 5}, 0, 7163.3, 2e-4)])

# =============================================================== Mesure et capteurs (nouveau chapitre)
c = chapter("Mesure et capteurs", "CAN, échantillonnage, 4-20 mA, Pt100")
cust(c, "quantum", "CAN : quantum", "q = PE / (2 puissance n)",
     "Plus petite variation de tension que distingue un convertisseur analogique-numérique de n bits sur une pleine "
     "échelle PE. Plus il y a de bits, plus la mesure est fine.\n"
     "Ex : 10 V sur 12 bits : q = 2,441 mV.",
     [V("q", "Quantum", "V"), V("PE", "Pleine échelle", "V"), V("n", "Nombre de bits", "")],
     """switch(u){
 case 0: *o=x[1]/m_exp(x[2]*0.693147181f); break;
 case 1: *o=x[0]*m_exp(x[2]*0.693147181f); break;
 default: {NEED(x[0]!=0); float r=x[1]/x[0]; RNG(r<=0); *o=m_log(r)*1.44269504f;} break;}
return E_NONE;""", lambda v: v[1] / 2 ** v[2], [10, 12], anchors=[({1: 10, 2: 12}, 0, 2.44141e-3, 1e-4)])
mono(c, "shannon", "Échantillonnage (Shannon)", "fe = 2 x fmax",
     "Fréquence d'échantillonnage minimale pour numériser sans perte un signal dont la plus haute fréquence est fmax. En "
     "pratique on prend fe bien plus grande (5 à 10 fois fmax).\n"
     "Ex : fmax = 1 kHz : fe minimale = 2 kHz.",
     [V("fe", "fe minimale", "Hz"), V("fmax", "Fréquence max", "Hz")], 2, [1], [1000],
     anchors=[({1: 1000}, 0, 2000, 1e-4)])
cust(c, "t420", "Transmetteur 4-20 mA", "I = 4 + 16 x (x - xmin) / (xmax - xmin)",
     "Signal normalisé de l'instrumentation : 4 mA au bas de l'échelle, 20 mA en haut. Le 4 mA permet de détecter un fil "
     "coupé (0 mA). Sert à convertir une mesure en courant, ou un courant lu en mesure.\n"
     "Ex : capteur 0 à 100 degrés qui mesure 60 degrés : I = 13,6 mA.",
     [V("I", "Courant", "mA"), V("x", "Mesure", ""), V("xmin", "Bas d'échelle", "", "0"), V("xmax", "Haut d'échelle", "")],
     """float d=x[3]-x[2];
switch(u){
 case 0: NEED(d!=0); *o=4.0f+16.0f*(x[1]-x[2])/d; break;
 case 1: *o=x[2]+(x[0]-4.0f)*d/16.0f; break;
 case 2: {float k=(x[0]-4.0f)/16.0f; NEED(k!=1.0f); *o=(x[1]-k*x[3])/(1.0f-k);} break;
 default: {float k=(x[0]-4.0f)/16.0f; NEED(k!=0); *o=x[2]+(x[1]-x[2])/k;} break;}
return E_NONE;""", lambda v: 4 + 16 * (v[1] - v[2]) / (v[3] - v[2]), [60, 20, 120],
     anchors=[({1: 60, 3: 100}, 0, 13.6, 1e-4)])
cust(c, "pt100", "Sonde Pt100", "R = R0 x (1 + a x theta)",
     "Capteur de température industriel : une résistance en platine qui vaut R0 = 100 Ohm à 0 degrés et augmente de "
     "a = 3,85e-3 par degrés (modèle linéaire, bon entre 0 et 100 degrés). Pt1000 : R0 = 1000 Ohm.\n"
     "Ex : à 50 degrés : R = 119,25 Ohm.",
     [V("R", "Résistance", "Ohm"), V("R0", "R à 0 degrés", "Ohm", "100"), V("a", "Coefficient", "1/degC", "3.85e-3"),
      V("theta", "Température", "degC")],
     """float k=1.0f+x[2]*x[3];
switch(u){
 case 0: *o=x[1]*k; break;
 case 1: NEED(k!=0); *o=x[0]/k; break;
 case 2: NEED(x[1]*x[3]!=0); *o=(x[0]/x[1]-1.0f)/x[3]; break;
 default: NEED(x[1]*x[2]!=0); *o=(x[0]/x[1]-1.0f)/x[2]; break;}
return E_NONE;""", lambda v: v[1] * (1 + v[2] * v[3]), [100, 3.85e-3, 50], anchors=[({3: 50}, 0, 119.25, 1e-4)])
mono(c, "codeur", "Codeur incrémental", "n = 60 x f / N",
     "Vitesse de rotation mesurée par un codeur de N points (impulsions par tour) qui donne des impulsions à la "
     "fréquence f.\n"
     "Ex : codeur 1024 points, f = 25,6 kHz : n = 1500 tr/min.",
     [V("n", "Vitesse", "tr/min"), V("f", "Fréq. impulsions", "Hz"), V("N", "Points par tour", "")], 60, [1, -1],
     [25600, 1024], anchors=[({1: 25600, 2: 1024}, 0, 1500, 1e-4)])
move_after("Mesure et capteurs", "Câbles et protections")

# =============================================================== Asservissements
c = chap("Asservissements")
c["sub"] = "Temps de réponse, précision, Broïda, marges"
mono(c, "kstat", "Gain statique", "K = dS / dE",
     "Gain statique d'un procédé stable : variation finale de la sortie divisée par la variation de l'entrée (l'échelon "
     "appliqué), une fois le régime permanent atteint.\n"
     "Ex : la température monte de 40 degrés pour un échelon de 20 % : K = 2 degrés/%.",
     [V("K", "Gain statique", ""), V("dS", "Variation sortie", ""), V("dE", "Variation entrée", "")], 1, [1, -1],
     [40, 20], anchors=[({1: 40, 2: 20}, 0, 2, 1e-4)])
lin(c, "brtau", "Broïda : constante de temps", "tau = 5,5 x (t2 - t1)",
    "Méthode de Broïda (procédé stable avec retard) : sur la réponse à un échelon, t1 est l'instant où la sortie a fait "
    "28 % de sa variation, t2 celui où elle a fait 40 % (instants comptés depuis l'échelon). Le retard est sur la fiche "
    "suivante.\n"
    "Ex : t1 = 11,6 s et t2 = 15,2 s : tau = 19,8 s.",
    [V("tau", "Constante temps", "s"), V("t2", "Instant à 40 %", "s"), V("t1", "Instant à 28 %", "s")], 0, [5.5, -5.5],
    [15.2, 11.6], anchors=[({1: 15.2, 2: 11.6}, 0, 19.8, 1e-4)])
lin(c, "brret", "Broïda : retard", "T = 2,8 x t1 - 1,8 x t2",
    "Retard pur du modèle de Broïda (même t1 à 28 % et t2 à 40 % que la fiche précédente). Le modèle obtenu : gain K, "
    "retard T, constante de temps tau.\n"
    "Ex : t1 = 11,6 s et t2 = 15,2 s : T = 5,12 s.",
    [V("T", "Retard", "s"), V("t1", "Instant à 28 %", "s"), V("t2", "Instant à 40 %", "s")], 0, [2.8, -1.8],
    [11.6, 15.2], anchors=[({1: 11.6, 2: 15.2}, 0, 5.12, 1e-4)])
cust(c, "depass", "Premier dépassement", "D = 100 x (ymax - yf) / yf",
     "Critère d'amortissement d'une boucle : de combien la sortie dépasse sa valeur finale yf au premier pic ymax, en %. "
     "Un dépassement de 0 à 20 % est souvent visé.\n"
     "Ex : ymax = 1,2 et yf = 1 : D = 20 %.",
     [V("D", "Dépassement", "%"), V("ymax", "Premier pic", ""), V("yf", "Valeur finale", "")],
     """switch(u){
 case 0: NEED(x[2]!=0); *o=100.0f*(x[1]-x[2])/x[2]; break;
 case 1: *o=x[2]*(1.0f+x[0]/100.0f); break;
 default: NEED(1.0f+x[0]/100.0f!=0); *o=x[1]/(1.0f+x[0]/100.0f); break;}
return E_NONE;""", lambda v: 100 * (v[1] - v[2]) / v[2], [1.2, 1], anchors=[({1: 1.2, 2: 1}, 0, 20, 1e-4)])

# =============================================================== Transitoires et Bode : 2e ordre
c = chap("Transitoires et Bode")
c["sub"] = "RC, RL, 1er et 2e ordre, décibels, filtres"
cust(c, "mrlc", "2e ordre : amortissement RLC", "m = (R / 2) x rac(C / L)",
     "Coefficient d'amortissement m d'un circuit RLC série. m < 1 : la réponse oscille avant de se stabiliser ; m = 1 : "
     "critique (le plus rapide sans dépassement) ; m > 1 : pas d'oscillation. Pulsation propre : w0 = 1 / rac(L C). C en uF.\n"
     "Ex : R = 100 Ohm, L = 0,1 H, C = 10 uF : m = 0,5.",
     [V("m", "Amortissement", ""), V("R", "Résistance", "Ohm"), V("L", "Inductance", "H"), V("C", "Capacité", "uF")],
     """float c=x[3]*1e-6f;
switch(u){
 case 0: NEED(x[2]!=0); RNG(c/x[2]<0); *o=0.5f*x[1]*SQRT(c/x[2]); break;
 case 1: NEED(c!=0); RNG(x[2]/c<0); *o=2.0f*x[0]*SQRT(x[2]/c); break;
 case 2: NEED(x[0]!=0); *o=c*x[1]*x[1]/(4.0f*x[0]*x[0]); break;
 default: NEED(x[1]!=0); *o=1e6f*4.0f*x[0]*x[0]*x[2]/(x[1]*x[1]); break;}
return E_NONE;""", lambda v: 0.5 * v[1] * math.sqrt(v[3] * 1e-6 / v[2]), [100, 0.1, 10],
     anchors=[({1: 100, 2: 0.1, 3: 10}, 0, 0.5, 1e-4)])
cust(c, "d2ord", "2e ordre : dépassement", "D = 100 x exp(-pi m / rac(1 - m²))",
     "Premier dépassement (en %) de la réponse à un échelon d'un système du 2e ordre, d'après son amortissement m "
     "(seulement si m < 1). m = 0,7 : environ 5 % ; m = 0,5 : 16 %. On peut aussi chercher m à partir d'un dépassement mesuré.\n"
     "Ex : m = 0,5 : D = 16,3 %.",
     [V("D", "Dépassement", "%"), V("m", "Amortissement", "")],
     """if(u==0){RNG(x[1]<0||x[1]>=1.0f); *o=100.0f*m_exp(-3.14159265f*x[1]/SQRT(1.0f-x[1]*x[1]));}
else {RNG(x[0]<=0||x[0]>=100.0f); float l=m_log(x[0]/100.0f); *o=-l/SQRT(9.8696044f+l*l);}
return E_NONE;""", lambda v: 100 * math.exp(-PI * v[1] / math.sqrt(1 - v[1] ** 2)), [0.5],
     anchors=[({1: 0.5}, 0, 16.3034, 1e-4)])
cust(c, "tp2ord", "2e ordre : pseudo-période", "Tp = 2 pi / (w0 x rac(1 - m²))",
     "Durée entre deux pics des oscillations amorties (m < 1). On mesure Tp à l'oscilloscope pour retrouver w0 ; si m = 0, "
     "Tp = 2 pi / w0 (oscillations sans amortissement).\n"
     "Ex : w0 = 1000 rad/s et m = 0,5 : Tp = 7,255 ms.",
     [V("Tp", "Pseudo-période", "s"), V("w0", "Pulsation propre", "rad/s"), V("m", "Amortissement", "")],
     """float k=1.0f-x[2]*x[2];
switch(u){
 case 0: RNG(k<=0); NEED(x[1]!=0); *o=6.28318531f/(x[1]*SQRT(k)); break;
 case 1: RNG(k<=0); NEED(x[0]!=0); *o=6.28318531f/(x[0]*SQRT(k)); break;
 default: {NEED(x[0]*x[1]!=0); float r=6.28318531f/(x[0]*x[1]); float q=1.0f-r*r; RNG(q<0); *o=SQRT(q);} break;}
return E_NONE;""", lambda v: TWOPI / (v[1] * math.sqrt(1 - v[2] ** 2)), [1000, 0.5],
     anchors=[({1: 1000, 2: 0.5}, 0, 7.2552e-3, 1e-4)])

# =============================================================== Photovoltaique, lumiere
c = chap("Photovoltaïque, lumière")
mono(c, "lamf", "Longueur d'onde", "lambda = c / f",
     "Longueur d'onde d'une onde électromagnétique de fréquence f (c = 3e8 m/s). Visible : 400 nm (violet) à 800 nm "
     "(rouge) ; en dessous, UV ; au-dessus, infrarouge puis micro-ondes et ondes radio.\n"
     "Ex : f = 5e14 Hz : lambda = 6e-7 m (600 nm, orange).",
     [V("lam", "Longueur d'onde", "m"), V("f", "Fréquence", "Hz")], 299792458.0, [-1], [5e14],
     anchors=[({1: 5e14}, 0, 5.99585e-7, 1e-4)])
mono(c, "wien", "Loi de Wien", "lambda max = 2,898e-3 / T",
     "Longueur d'onde où un corps chaud émet le plus, selon sa température absolue T (en kelvin). C'est l'idée de la "
     "température de couleur : 2700 K = lumière chaude (jaune), 6500 K = lumière froide (bleutée).\n"
     "Ex : Soleil, 5800 K : lambda max = 4,997e-7 m (500 nm).",
     [V("lmax", "Lambda max", "m"), V("T", "Température", "K")], 2.898e-3, [-1], [5800],
     anchors=[({1: 5800}, 0, 4.99655e-7, 1e-4)])
