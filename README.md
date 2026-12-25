<p align="center"><img src="elecform/src/icon.png" width="110" alt="Logo ElecForm"></p>

<h1 align="center">ElecForm</h1>

<p align="center"><b>Toutes les formules d'électrotechnique du BTS dans ta calculatrice NumWorks.</b><br>
Choisis une formule, remplis les valeurs que tu connais, laisse une case vide : la calculatrice trouve celle qui manque.</p>

<p align="center">
  <a href="https://github.com/Flouflixx/ElecForm/releases/latest/download/ElecForm.nwa"><img src="https://img.shields.io/badge/T%C3%A9l%C3%A9charger-ElecForm.nwa-FFDE00?style=for-the-badge&labelColor=000000" alt="Télécharger ElecForm.nwa"></a>
  <a href="https://github.com/Flouflixx/ElecForm/releases"><img src="https://img.shields.io/github/downloads/Flouflixx/ElecForm/total?style=for-the-badge&label=t%C3%A9l%C3%A9chargements&color=FFDE00&labelColor=000000" alt="Téléchargements"></a>
</p>

<p align="center">
  <img src="docs/media/chapitres.png" width="260" alt="Menu des chapitres">
  <img src="docs/media/fiche.png" width="260" alt="Fiche : à quoi ça sert">
  <img src="docs/media/calcul.png" width="260" alt="Fiche : calcul">
</p>
<p align="center"><sub>Captures du simulateur sur PC.</sub></p>

## Installer

1. Télécharge **[ElecForm.nwa](https://github.com/Flouflixx/ElecForm/releases/latest/download/ElecForm.nwa)**.
2. Branche ta calculatrice en USB à l'ordinateur.
3. Ouvre **[my.numworks.com/apps](https://my.numworks.com/apps)** dans **Google Chrome** (ou Edge), ajoute le fichier `.nwa` et envoie-le sur la calculatrice.
4. L'appli **ElecForm** apparaît sur l'écran d'accueil.

Testée sur **NumWorks N0120 et N0115**. Les N0110 devrait aussi fonctionner.

## Utiliser

- **Haut / Bas** : choisir une matière (Physique-chimie ou STI génie électrique), puis un chapitre, puis une formule. **OK** : ouvrir. **Retour** : revenir.
- Chaque formule a deux onglets (**Gauche / Droite**) :
  - **À quoi ça sert** : le rôle de la formule, les conditions, un exemple chiffré.
  - **Calcul** : tape les valeurs connues et **laisse une seule case vide** : c'est elle qui est calculée, avec son unité. **OK** garde le résultat dans la case.
    Sous les cases, le détail du calcul : la formule écrite pour la case cherchée, la même formule avec tes valeurs, puis le résultat avec son unité (les conversions d'unités, comme uF en F, y sont écrites).
  - **Unités au choix** : sur une case, **Droite** passe sur son unité (petit triangle doré), puis **Haut / Bas** la change (µ, m, k, M... et quelques cas à part : mm², cm², kWh, min, h, tr/min, km/h, bar). **OK** ou **Gauche** revient à la valeur. L'appli convertit avant de calculer, et la case cherchée affiche son résultat dans l'unité que tu as choisie (0,0047 A → 4,7 mA). Le détail du calcul écrit chaque conversion (R = 2.2 kOhm = 2200 Ohm).
- **216 fiches sur 252** ont un troisième onglet à droite, **Schéma**, souvent **animé** : montages, courbes et diagrammes (Fresnel, Kapp, Behn-Eschenburg, triangle des puissances), schémas de liaison à la terre avec le courant de défaut qui circule, redresseurs et onduleurs avec alpha qui varie, machines, asservissement, Bode, mécanique, thermique, fluides, capteurs, lumière.
- Le Schéma s'adapte à la fiche : la formule est rappelée en haut, et ses grandeurs sont surlignées sur le dessin (la grandeur cherchée en or). Quand plusieurs fiches partagent un dessin, chacune y voit ses propres noms et sa relation.

<p align="center">
  <img src="docs/media/schema-sinus.gif" width="260" alt="Schéma animé : sinusoïde">
  <img src="docs/media/schema-hacheur.gif" width="260" alt="Schéma animé : hacheur série">
</p>

- Certaines cases ont une valeur par défaut (230 V, 50 Hz, rho du cuivre...) que tu peux modifier.
- Les angles sont en **degrés**, les capacités en **µF**, les inductances en **mH**, sauf indication contraire sous la case : ce sont les unités proposées à l'ouverture de la fiche, que tu peux changer.

## Contenu : 2 matières, 23 chapitres, 252 fiches

### Physique-chimie (141 fiches)

| Chapitre | Contenu | Fiches |
| --- | --- | --- |
| Lois de base | Ohm, Joule, diviseur, condensateur, bobine | 12 |
| Sinusoïdal | Valeurs, impédances, RLC, résonance, facteur de forme | 23 |
| Puissances | Mono, tri, S P Q, relèvement du cos phi | 14 |
| Harmoniques | THD, facteur de puissance, déformante | 3 |
| Magnétisme | Hopkinson, Boucherot, Faraday, Laplace | 9 |
| Transitoires et Bode | RC, RL, 1er et 2e ordre, décibels, filtres | 15 |
| Énergie et mécanique | Travail, énergie, couple, PFD, rendement | 24 |
| Thermique | Chaleur, paroi, échauffement, rayonnement | 9 |
| Fluides et éolien | Débit, pression, turbine, éolienne | 9 |
| Piles et accus | Capacité, énergie, pack, recharge | 8 |
| Combustion | Chaleur, PCI, rendement thermique | 5 |
| Photovoltaïque, lumière | Photon, production, éclairement | 10 |

### STI génie électrique (111 fiches)

| Chapitre | Contenu | Fiches |
| --- | --- | --- |
| SLT | Schémas des liaisons à la terre : TT, TN, IT | 8 |
| Câbles et protections | Ib, chute de tension, Icc, I²t | 12 |
| Transformateurs | Mono et triphasé, essais, rendement | 16 |
| Machine à courant continu | f.é.m., couple, induit, rendement | 10 |
| Machine asynchrone | Glissement, bilan, démarrage, U/f | 13 |
| Machine synchrone | Fréquence, f.é.m., Behn-Eschenburg | 9 |
| Hacheurs | Série, 4 quadrants, élévateur, freinage | 10 |
| Redresseurs | Diodes, thyristors, gradateur | 17 |
| Onduleurs | Pleine onde, MLI, variateur | 3 |
| Mesure et capteurs | CAN, échantillonnage, 4-20 mA, Pt100 | 5 |
| Asservissements | Temps de réponse, précision, Broïda, marges | 8 |

Le code de chaque formule est **testé automatiquement** : pour chaque fiche, chaque case est calculée à partir des autres et comparée à la valeur attendue, puis refaite avec d'autres unités (plus de 2100 tests), plus des exemples chiffrés vérifiés à la main.

## Attention

ElecForm est une **aide-mémoire et un outil de calcul**, pas une référence normative. Les formules viennent des cours du BTS Électrotechnique et de la littérature courante (NF C 15-100, manuels), mais **vérifie toujours avec ton cours et tes documents officiels**, surtout en examen, et selon ce que ton professeur autorise. Aucune garantie n'est donnée. Si tu vois une erreur, ouvre une *issue*.

## Compiler soi-même

ElecForm n'utilise que l'API officielle NumWorks (`eadk.h`). Le dessin et la police sont dans `elecform/src/nb_gfx.h` et `font_prop.h` (issus de [NumBase](#crédits), notre petite base maison).

```bash
python3 tools/setup.py                     # une seule fois : installe le compilateur ARM et nwlink (Node.js requis)
python3 tools/build.py elecform --name ElecForm
# résultat : elecform/output/ElecForm.nwa
```

Sous Windows, remplace `python3` par `python`. Envoie ensuite le fichier `.nwa` sur [my.numworks.com/apps](https://my.numworks.com/apps).

### Contrôles sur PC

```bash
sh generator/test.sh            # régénère elecform/src/core.h et lance tous les tests de calcul (gcc + python3)
sh tools/check.sh               # chaque grandeur d'une fiche apparaît sur son schéma
sh tools/check.sh --overlap     # aucun texte posé sur un trait ou une courbe (hors lettres dans leur composant)
sh tools/check.sh --fit         # aucun texte ne dépasse de sa place
sh tools/check.sh --shots dossier   # une image PPM par schéma
```

### Modifier ou ajouter des formules

La table des fiches et le calcul (`elecform/src/core.h`) sont **générés** par un script Python à partir de fiches décrites dans `generator/gen/fiches_*.py` (une fiche = quelques lignes : titre, formule, texte, variables, exemple de test). `elecform/src/main.c` (l'interface, le thème, l'onglet Schéma) est écrit à la main.

```bash
sh generator/test.sh        # régénère elecform/src/core.h et lance tous les tests (gcc + python3 requis)
```

Ne modifie jamais `core.h` à la main : il serait écrasé au prochain `test.sh`.

Chaque fiche a aussi, pour chaque case, la formule écrite pour la calculer (onglet Calcul) : elles sont générées pour les formules en produit et écrites à la main dans `generator/gen/steps_data.py` pour les autres. `test.sh` les vérifie toutes : avec les valeurs de test et les exemples du cours, la formule écrite doit redonner le résultat de l'appli.

Les unités au choix sont décrites dans `generator/gen/units.py` (familles d'unités, chacune = m x 10^p unité de base). `test.sh` refait chaque test et chaque exemple du cours avec d'autres unités que celles de la fiche.

Contraintes de la calculatrice : calculs en `float` uniquement, pas de librairie mathématique (sin, cos, exp, log sont écrits à la main dans `generator/gen/mathf.c`), texte en ASCII et lettres accentuées (pas de lettres grecques ni de racine carrée).

## Crédits

- **Auteur et idée du projet :** Flouflixx, étudiant en BTS Électrotechnique.
- **Développement :** réalisé avec l'aide de **Claude** (Anthropic), qui a écrit l'essentiel du code, des tests et des fiches.
- **Base technique :** NumBase, notre petit socle de code (dessin par bandes, police, outils de compilation) écrit pour ces apps, par-dessus l'API officielle EADK de NumWorks. Il n'utilise aucun code de NumPlay. Les versions 1.0 à 1.1.1 d'ElecForm, elles, étaient construites avec le kit [NumPlay](https://github.com/Mason363/NumPlay) (GPL-3.0) et restent sous cette licence.
- **Police :** [Liberation Sans](https://github.com/liberationfonts) (licence SIL OFL 1.1, voir `licenses/`).
- **NumWorks** et l'API EADK pour les applications externes.

## Licence

[MIT](LICENSE) à partir de la version 1.2.0 : tu peux utiliser, copier, modifier et partager l'appli librement, en gardant la mention de licence. Exception : les formes de la police (`font_prop.h`) restent sous licence SIL OFL 1.1.

ElecForm n'est affilié ni à NumWorks ni à NumPlay.
