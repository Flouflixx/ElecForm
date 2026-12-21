"""Etapes du calcul (onglet Calcul) : la formule ecrite pour chaque inconnue.

MAN[id] = une ecriture par case (dans l'ordre des cases), None si la case n'a pas d'ecriture simple
(l'appli affiche alors la formule de la fiche puis le resultat).
Vocabulaire (verifie par steps.py) : x  /  +  -  ( )  ²  ³  rac( )  puissance  pi  exp( ) ln( ) log( )
sin( ) cos( ) tan( ) arcsin( ) arccos( ) arctan( ) (en degres), nombres avec un point (1e-6 accepte).
Une case "cos" s'ecrit "cos phi". Les unites a prefixe sont converties dans la formule (C x 1e-6 pour des uF).
"""

S = "rac(1 - (cos phi)²)"  # sin phi a partir de cos phi


def lmax_family(l0, c):
    """Lmax = c U0 Sph / (rho (1 + Sph/SPE) Ia) ; l0 : la 1re ligne, comme dans le cours"""
    return [
        l0,
        "U0 = Lmax x rho x (1 + Sph / SPE) x Ia / (%s x Sph)" % c,
        "Sph = Lmax x rho x Ia / (%s x U0 - Lmax x rho x Ia / SPE)" % c,
        "SPE = Sph / (%s x U0 x Sph / (rho x Lmax x Ia) - 1)" % c,
        "rho = %s x U0 x Sph / (Lmax x (1 + Sph / SPE) x Ia)" % c,
        "Ia = %s x U0 x Sph / (rho x (1 + Sph / SPE) x Lmax)" % c,
    ]


def cosk_family(k, v):
    return ["Um = %s x %s x cos(alpha)" % (k, v),
            "%s = Um / (%s x cos(alpha))" % (v, k),
            "alpha = arccos(Um / (%s x %s))" % (k, v)]


def cosk1_family(k):
    return ["Um = %s x V x (1 + cos(alpha))" % k,
            "V = Um / (%s x (1 + cos(alpha)))" % k,
            "alpha = arccos(Um / (%s x V) - 1)" % k]


def qsin_family(k):
    p = k + " x " if k else ""
    return ["Q = %sU x I x %s" % (p, S),
            "U = Q / (%sI x %s)" % (p, S),
            "I = Q / (%sU x %s)" % (p, S),
            "cos phi = rac(1 - (Q / (%sU x I))²)" % p]


MAN = {
    # ---------------------------------------------------------------- anciennes fiches (solveurs ecrits a la main)
    "cable": ["R = rho x L / S", "rho = R x S / L", "L = R x S / rho", "S = rho x L / R"],
    "tt": ["IDn = 1000 x UL / Ra", "UL = IDn x Ra / 1000", "Ra = 1000 x UL / IDn"],
    "tn": ["Id = 0.8 x U0 / (Rph + RPE)", "U0 = Id x (Rph + RPE) / 0.8", "Rph = 0.8 x U0 / Id - RPE",
           "RPE = 0.8 x U0 / Id - Rph"],
    "lmax": lmax_family("Lmax = 0.8 x U0 x Sph / (rho x (1 + Sph / SPE) x Ia)", "0.8"),
    "itl1": lmax_family("Lmax = 0.8 x rac(3) x U0 x Sph / (2 x rho x (1 + Sph / SPE) x Ia)", "0.4 x rac(3)"),
    "itl2": lmax_family("Lmax = 0.8 x U0 x Sph / (2 x rho x (1 + Sph / SPE) x Ia)", "0.4"),
    # ---------------------------------------------------------------- lineaires et quadratiques
    "wat": ["Q = rac(3) x (P1 - P2)", "P1 = Q / rac(3) + P2", "P2 = P1 - Q / rac(3)"],
    "kelvin": ["T = theta + 273.15", "theta = T - 273.15"],
    "cdh": ["DrH = Hp - Hr", "Hp = DrH + Hr", "Hr = Hp - DrH"],
    "mccpt": ["Tu = Tem - Tp", "Tem = Tu + Tp", "Tp = Tem - Tu"],
    "mas_ptr": ["Ptr = Pa - PJs - PFs", "Pa = Ptr + PJs + PFs", "PJs = Pa - Ptr - PFs", "PFs = Pa - Ptr - PJs"],
    "mas_pu": ["Pu = Pm - Pp", "Pm = Pu + Pp", "Pp = Pm - Pu"],
    "mphi": ["Mphi = 180 + phi", "phi = Mphi - 180"],
    "brtau": ["tau = 5.5 x (t2 - t1)", "t2 = t1 + tau / 5.5", "t1 = t2 - tau / 5.5"],
    "brret": ["T = 2.8 x t1 - 1.8 x t2", "t1 = (T + 1.8 x t2) / 2.8", "t2 = (2.8 x t1 - T) / 1.8"],
    "zrx": ["Z = rac(R² + X²)", "R = rac(Z² - X²)", "X = rac(Z² - R²)"],
    "ueffdc": ["U = rac(Um² + Ua²)", "Um = rac(U² - Ua²)", "Ua = rac(U² - Um²)"],
    "spq": ["S = rac(P² + Q² + D²)", "P = rac(S² - Q² - D²)", "Q = rac(S² - P² - D²)", "D = rac(S² - P² - Q²)"],
    "xs": ["Xs = rac(Zs² - Rs²)", "Zs = rac(Xs² + Rs²)", "Rs = rac(Zs² - Xs²)"],
    "xsms": ["Zs = rac(Xs² + r²)", "Xs = rac(Zs² - r²)", "r = rac(Zs² - Xs²)"],
    # ---------------------------------------------------------------- solveurs ecrits a la main
    "div": ["Us = Ue x R2 / (R1 + R2)", "Ue = Us x (R1 + R2) / R2", "R1 = R2 x (Ue / Us - 1)",
            "R2 = Us x R1 / (Ue - Us)"],
    "par": ["Req = R1 x R2 / (R1 + R2)", "R1 = Req x R2 / (R2 - Req)", "R2 = Req x R1 / (R1 - Req)"],
    "thev": ["I = Eth / (Rth + R)", "Eth = I x (Rth + R)", "Rth = Eth / I - R", "R = Eth / I - Rth"],
    "xser": ["X = L x 2 x pi x f - 1 / (C x 1e-6 x 2 x pi x f)",
             "L = (X + 1 / (C x 1e-6 x 2 x pi x f)) / (2 x pi x f)",
             "C = 1 / (2 x pi x f x (2 x pi x f x L - X) x 1e-6)",
             "f = (X + rac(X² + 4 x L / (C x 1e-6))) / (4 x pi x L)"],
    "rl": ["Z = rac(R² + (L x 2 x pi x f)²)", "R = rac(Z² - (L x 2 x pi x f)²)", "L = rac(Z² - R²) / (2 x pi x f)",
           "f = rac(Z² - R²) / (2 x pi x L)"],
    "rc": ["Z = rac(R² + (1 / (2 x pi x f x C x 1e-6))²)", "R = rac(Z² - (1 / (2 x pi x f x C x 1e-6))²)",
           "C = 1 / (2 x pi x f x rac(Z² - R²) x 1e-6)", "f = 1 / (2 x pi x C x 1e-6 x rac(Z² - R²))"],
    "f0": ["f0 = 1 / (2 x pi x rac(L x C x 1e-6))", "L = 1 / ((2 x pi x f0)² x C x 1e-6)",
           "C = 1 / ((2 x pi x f0)² x L x 1e-6)"],
    "q0": ["Q0 = rac(L / (C x 1e-6)) / R", "R = rac(L / (C x 1e-6)) / Q0", "L = (Q0 x R)² x C x 1e-6",
           "C = L / ((Q0 x R)² x 1e-6)"],
    "joub": ["Ls = rac((U / I)² - Rs²) / (2 x pi x f)", "U = I x rac(Rs² + (Ls x 2 x pi x f)²)",
             "I = U / rac(Rs² + (Ls x 2 x pi x f)²)", "Rs = rac((U / I)² - (Ls x 2 x pi x f)²)",
             "f = rac((U / I)² - Rs²) / (2 x pi x Ls)"],
    "v3rs": ["Rs = R1 x (U² - UR² - UB²) / (2 x UR²)", None, None, None, None],
    "v3ls": ["Ls = UB x rac(1 - ((U² - UR² - UB²) / (2 x UR x UB))²) x R1 / (UR x 2 x pi x f)",
             None, None, None, None, None],
    "phicos": ["cos phi = cos(phi)", "phi = arccos(cos phi)"],
    "uinst": ["u = Ueff x rac(2) x sin(360 x f x t + phi)", "Ueff = u / (rac(2) x sin(360 x f x t + phi))",
              None, None, None],
    "phrl": ["phi = arctan(2 x pi x f x L x 1e-3 / R)", "R = 2 x pi x f x L x 1e-3 / tan(phi)",
             "L = R x tan(phi) / (2 x pi x f x 1e-3)", "f = R x tan(phi) / (2 x pi x L x 1e-3)"],
    "phrc": ["phi = -arctan(1 / (2 x pi x f x R x C x 1e-6))", "R = 1 / (2 x pi x f x C x 1e-6 x tan(-phi))",
             "C = 1 / (2 x pi x f x R x tan(-phi) x 1e-6)", "f = 1 / (2 x pi x R x C x 1e-6 x tan(-phi))"],
    "phrlc": ["phi = arctan((2 x pi x f x L x 1e-3 - 1 / (2 x pi x f x C x 1e-6)) / R)",
              "R = (2 x pi x f x L x 1e-3 - 1 / (2 x pi x f x C x 1e-6)) / tan(phi)",
              "L = (R x tan(phi) + 1 / (2 x pi x f x C x 1e-6)) / (2 x pi x f x 1e-3)",
              "C = 1 / (2 x pi x f x (2 x pi x f x L x 1e-3 - R x tan(phi)) x 1e-6)", None],
    "qmono": qsin_family(""),
    "qtri": qsin_family("rac(3)"),
    "relev": ["Qc = P x (tan(arccos(cos phi)) - tan(arccos(cos')))",
              "P = Qc / (tan(arccos(cos phi)) - tan(arccos(cos')))",
              "cos phi = cos(arctan(tan(arccos(cos')) + Qc / P))",
              "cos' = cos(arctan(tan(arccos(cos phi)) - Qc / P))"],
    "thd": ["THD = 100 x rac(I3² + I5² + I7² + I9²) / I1", "I1 = 100 x rac(I3² + I5² + I7² + I9²) / THD",
            "I3 = rac((THD x I1 / 100)² - I5² - I7² - I9²)", "I5 = rac((THD x I1 / 100)² - I3² - I7² - I9²)",
            "I7 = rac((THD x I1 / 100)² - I3² - I5² - I9²)", "I9 = rac((THD x I1 / 100)² - I3² - I5² - I7²)"],
    "irms": ["Irms = I1 x rac(1 + (THD / 100)²)", "I1 = Irms / rac(1 + (THD / 100)²)",
             "THD = 100 x rac((Irms / I1)² - 1)"],
    "lam": ["lam = cos phi / rac(1 + (THD / 100)²)", "cos phi = lam x rac(1 + (THD / 100)²)",
            "THD = 100 x rac((cos phi / lam)² - 1)"],
    "rcc": ["uc = E x (1 - exp(-t / (R x C x 1e-6)))", "E = uc / (1 - exp(-t / (R x C x 1e-6)))",
            "t = -R x C x 1e-6 x ln(1 - uc / E)", "R = -t / (C x 1e-6 x ln(1 - uc / E))",
            "C = -t / (R x ln(1 - uc / E) x 1e-6)"],
    "rcd": ["uc = E x exp(-t / (R x C x 1e-6))", "E = uc / exp(-t / (R x C x 1e-6))", "t = -R x C x 1e-6 x ln(uc / E)",
            "R = -t / (C x 1e-6 x ln(uc / E))", "C = -t / (R x ln(uc / E) x 1e-6)"],
    "rlmont": ["i = U x (1 - exp(-t x R / (L x 1e-3))) / R", "U = i x R / (1 - exp(-t x R / (L x 1e-3)))", None,
               "L = -t x R / (ln(1 - i x R / U) x 1e-3)", "t = -L x 1e-3 x ln(1 - i x R / U) / R"],
    "ech1": ["s = sinf x (1 - exp(-t / tau))", "sinf = s / (1 - exp(-t / tau))", "t = -tau x ln(1 - s / sinf)",
             "tau = -t / ln(1 - s / sinf)"],
    "gdbv": ["G = 20 x log(Vs / Ve)", "Vs = Ve x 10 puissance (G / 20)", "Ve = Vs / 10 puissance (G / 20)"],
    "gdbp": ["G = 10 x log(Ps / Pe)", "Ps = Pe x 10 puissance (G / 10)", "Pe = Ps / 10 puissance (G / 10)"],
    "plg": ["G = -10 x log(1 + (f / fc)²)", "f = fc x rac(10 puissance (-G / 10) - 1)",
            "fc = f / rac(10 puissance (-G / 10) - 1)"],
    "plp": ["phi = -arctan(f / fc)", "f = fc x tan(-phi)", "fc = f / tan(-phi)"],
    "mrlc": ["m = R x rac(C x 1e-6 / L) / 2", "R = 2 x m x rac(L / (C x 1e-6))", "L = C x 1e-6 x R² / (4 x m²)",
             "C = 4 x m² x L / (R² x 1e-6)"],
    "d2ord": ["D = 100 x exp(-pi x m / rac(1 - m²))", "m = -ln(D / 100) / rac(pi² + ln(D / 100)²)"],
    "tp2ord": ["Tp = 2 x pi / (w0 x rac(1 - m²))", "w0 = 2 x pi / (Tp x rac(1 - m²))",
               "m = rac(1 - (2 x pi / (Tp x w0))²)"],
    "jram": ["J = JM + JC / K²", "JM = J - JC / K²", "JC = (J - JM) x K²", "K = rac(JC / (J - JM))"],
    "tacc": ["t = J x w / (Cm - Cr)", "J = t x (Cm - Cr) / w", "w = t x (Cm - Cr) / J", "Cm = J x w / t + Cr",
             "Cr = Cm - J x w / t"],
    "mua_v": ["v = v0 + a x t", "v0 = v - a x t", "a = (v - v0) / t", "t = (v - v0) / a"],
    "tjonc": ["th = tha + Rth x P", "tha = th - Rth x P", "Rth = (th - tha) / P", "P = (th - tha) / Rth"],
    "stefan": ["P = eps x 5.6704e-8 x S x T puissance 4", "eps = P / (5.6704e-8 x S x T puissance 4)",
               "S = P / (5.6704e-8 x eps x T puissance 4)", "T = rac(rac(P / (5.6704e-8 x eps x S)))"],
    "torri": ["v = rac(2 x 9.81 x h)", "h = v² / (2 x 9.81)"],
    "eol": ["P = 1/2 x rho x S x v³ x Cp", "rho = 2 x P / (S x v³ x Cp)", "S = 2 x P / (rho x v³ x Cp)",
            "v = (2 x P / (rho x S x Cp)) puissance (1/3)", "Cp = 2 x P / (rho x S x v³)"],
    "bu": ["U = E - r x I", "E = U + r x I", "r = (E - U) / I", "I = (E - U) / r"],
    "pvinc": ["E = E0 x sin(alpha)", "E0 = E / sin(alpha)", "alpha = arcsin(E / E0)"],
    "ttid": ["Id = U0 / (Rn + Ra + Rd)", "U0 = Id x (Rn + Ra + Rd)", "Rn = U0 / Id - Ra - Rd", "Ra = U0 / Id - Rn - Rd",
             "Rd = U0 / Id - Rn - Ra"],
    "itid": ["Id = U0 / (Z + Rn + Ra)", "U0 = Id x (Z + Rn + Ra)", "Z = U0 / Id - Rn - Ra", "Rn = U0 / Id - Z - Ra",
             "Ra = U0 / Id - Z - Rn"],
    "icc1": ["Icc = V / (Z + ZN)", "V = Icc x (Z + ZN)", "Z = V / Icc - ZN", "ZN = V / Icc - Z"],
    "i2t": ["S = I x rac(t) / k", "I = S x k / rac(t)", "t = (S x k / I)²", "k = I x rac(t) / S"],
    "dufull": ["dU = b x (rho x L x cos phi / S + lam x 1e-3 x L x %s) x Ib" % S,
               "b = dU / (Ib x L x (rho x cos phi / S + lam x 1e-3 x %s))" % S,
               "rho = (dU / (b x Ib x L) - lam x 1e-3 x %s) x S / cos phi" % S,
               "L = dU / (b x Ib x (rho x cos phi / S + lam x 1e-3 x %s))" % S,
               "S = rho x cos phi / (dU / (b x Ib x L) - lam x 1e-3 x %s)" % S,
               None,
               "Ib = dU / (b x L x (rho x cos phi / S + lam x 1e-3 x %s))" % S,
               "lam = (dU / (b x Ib x L) - rho x cos phi / S) / (1e-3 x %s)" % S],
    "du2": ["dU2 = I2 x (Rs x cos phi + Xs x %s)" % S, "I2 = dU2 / (Rs x cos phi + Xs x %s)" % S,
            "Rs = (dU2 / I2 - Xs x %s) / cos phi" % S, "Xs = (dU2 / I2 - Rs x cos phi) / %s" % S, None],
    "etatr": ["eta = P2 / (P2 + Pfer + Pj)", "P2 = eta x (Pfer + Pj) / (1 - eta)", "Pfer = P2 / eta - P2 - Pj",
              "Pj = P2 / eta - P2 - Pfer"],
    "mccu": ["U = E + R x I", "E = U - R x I", "R = (U - E) / I", "I = (U - E) / R"],
    "mccgen": ["U = E - R x I", "E = U + R x I", "R = (E - U) / I", "I = (E - U) / R"],
    "mas_g": ["g = (ns - n) / ns", "ns = n / (1 - g)", "n = ns x (1 - g)"],
    "mas_pm": ["Pm = (1 - g) x Ptr", "g = 1 - Pm / Ptr", "Ptr = Pm / (1 - g)"],
    "ms_be": ["E = rac((V x cos phi + R x I)² + (V x %s + X x I)²)" % S, None, None, None, None, None],
    "ms_d": ["P = 3 x E x V x sin(delta) / X", "E = P x X / (3 x V x sin(delta))", "V = P x X / (3 x E x sin(delta))",
             "X = 3 x E x V x sin(delta) / P", "delta = arcsin(P x X / (3 x E x V))"],
    "qms": ["Q = 3 x V x (E x cos(d) - V) / X", None, "E = (Q x X / (3 x V) + V) / cos(d)",
            "d = arccos((Q x X / (3 x V) + V) / E)", "X = 3 x V x (E x cos(d) - V) / Q"],
    "hond": ["dI = alpha x (1 - alpha) x E / (L x f)", "alpha = (1 - rac(1 - 4 x dI x L x f / E)) / 2",
             "E = dI x L x f / (alpha x (1 - alpha))", "L = alpha x (1 - alpha) x E / (dI x f)",
             "f = alpha x (1 - alpha) x E / (dI x L)"],
    "h4q": ["Um = (2 x alpha - 1) x E", "alpha = (Um / E + 1) / 2", "E = Um / (2 x alpha - 1)"],
    "hboost": ["Vs = E / (1 - alpha)", "E = Vs x (1 - alpha)", "alpha = 1 - E / Vs"],
    "hueff": ["U = rac(alpha) x E", "alpha = (U / E)²", "E = U / rac(alpha)"],
    "rpd2c": cosk_family("2 x rac(2) / pi", "V"),
    "rpd3c": cosk_family("3 x rac(2) / pi", "U"),
    "rp3c": cosk_family("3 x rac(6) / (2 x pi)", "V"),
    "rmixte": cosk1_family("rac(2) / pi"),
    "rth1": cosk1_family("rac(2) / (2 x pi)"),
    "grad": ["Us = V x rac(1 - alpha / 180 + sin(2 x alpha) / (2 x pi))",
             "V = Us / rac(1 - alpha / 180 + sin(2 x alpha) / (2 x pi))", None],
    "pd3fp": ["fp = 3 / pi x cos(alpha)", "alpha = arccos(fp x pi / 3)"],
    "ondul": ["t = (Umax - Umin) / Um", "Umax = Umin + t x Um", "Umin = Umax - t x Um", "Um = (Umax - Umin) / t"],
    "quantum": ["q = PE / 2 puissance n", "PE = q x 2 puissance n", "n = ln(PE / q) / ln(2)"],
    "t420": ["I = 4 + 16 x (x - xmin) / (xmax - xmin)", "x = xmin + (I - 4) x (xmax - xmin) / 16",
             "xmin = (x - (I - 4) / 16 x xmax) / (1 - (I - 4) / 16)", "xmax = xmin + 16 x (x - xmin) / (I - 4)"],
    "pt100": ["R = R0 x (1 + a x theta)", "R0 = R / (1 + a x theta)", "a = (R / R0 - 1) / theta",
              "theta = (R / R0 - 1) / a"],
    "eps": ["eps = 1 / (1 + K)", "K = 1 / eps - 1"],
    "depass": ["D = 100 x (ymax - yf) / yf", "ymax = yf x (1 + D / 100)", "yf = ymax / (1 + D / 100)"],
}

# formules "produit" (mono) : ecriture de la constante k et conversions d'unites des cases
# KT[id] = (facteurs constants [(texte, exposant)], {case: conversion vers l'unite SI})
KT = {
    "zc": ([("2", -1), ("pi", -1)], {1: "1e-6"}),
    "ccond": ([("3", -1), ("2", -1), ("pi", -1)], {0: "1e-6", 1: "1e3"}),
    "relu": ([("4", -1), ("pi", -1), ("1e-7", -1)], {3: "1e-4"}),
    "bouch": ([("4.44", 1)], {4: "1e-4"}),
    "taurc": ([], {2: "1e-6"}),
    "taurl": ([], {1: "1e-3"}),
    "fcrc": ([("2", -1), ("pi", -1)], {2: "1e-6"}),
    "fcrl": ([("2", -1), ("pi", -1)], {2: "1e-3"}),
    "cpth": ([("1000", 1)], {}),
    "phot": ([("1239.84", 1)], {}),
    "lamf": ([("2.9979e8", 1)], {}),
    "wien": ([("2.898e-3", 1)], {}),
}

# valeurs d'essai des anciennes fiches (sans ref/sample) : la case 0 est calculee ici
LEGACY = {
    "cable": (lambda v: v[1] * v[2] / v[3], [0.0225, 60, 35]),
    "tt": (lambda v: 1000 * v[1] / v[2], [50, 100]),
    "tn": (lambda v: 0.8 * v[1] / (v[2] + v[3]), [230, 0.0386, 0.0386]),
    "lmax": (lambda v: 0.8 * v[1] * v[2] / (v[4] * (1 + v[2] / v[3]) * v[5]), [230, 35, 16, 0.0225, 1920]),
}
