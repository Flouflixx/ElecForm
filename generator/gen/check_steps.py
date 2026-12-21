"""Verifie la ligne 2 des etapes telle que l'appli l'ecrit (gen/line2.txt, produit par test_all) :
le calcul ecrit avec les valeurs arrondies a 5 chiffres doit redonner le resultat affiche."""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
import steps
bad = n = 0
worst = []
for line in open(os.path.join(os.path.dirname(__file__), "line2.txt"), encoding="utf-8"):
    tid, u, res, txt = line.rstrip("\n").split("\t")
    res = float(res)
    n += 1
    try:
        r = steps.evaluate(txt)
    except Exception as e:
        print("ERREUR", tid, u, txt, e)
        bad += 1
        continue
    rel = abs(r - res) / max(abs(res), 1e-12)
    if res == 0:
        rel = abs(r)  # (resultat nul : ecart absolu)
    worst.append((rel, tid, u, txt, r, res))
    if rel > 2e-3 and abs(r - res) > 1e-6:
        print("ECART %s u=%s : %s = %.6g au lieu de %.6g" % (tid, u, txt, r, res))
        bad += 1
worst.sort(reverse=True)
print("%d lignes 2 verifiees, %d ecarts ; pire : %.2g (%s)" % (n, bad, worst[0][0], worst[0][1]))
sys.exit(1 if bad else 0)
