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

Testée sur **NumWorks N0120**. Les N0110 et N0115 devraient aussi fonctionner (un peu plus lentes).

## Utiliser

- **Haut / Bas** : choisir une matière (Physique-chimie ou STI génie électrique), puis un chapitre, puis une formule. **OK** : ouvrir. **Retour** : revenir.
- Chaque formule a deux onglets (**Gauche / Droite**) :
  - **À quoi ça sert** : le rôle de la formule, les conditions, un exemple chiffré.
  - **Calcul** : tape les valeurs connues et **laisse une seule case vide** : c'est elle qui est calculée, avec son unité. **OK** garde le résultat dans la case.
- **216 fiches sur 252** ont un troisième onglet à droite, **Schéma**, souvent **animé** : montages, courbes et diagrammes (Fresnel, Kapp, Behn-Eschenburg, triangle des puissances), schémas de liaison à la terre avec le courant de défaut qui circule, redresseurs et onduleurs avec alpha qui varie, machines, asservissement, Bode, mécanique, thermique, fluides, capteurs, lumière.
- Le Schéma s'adapte à la fiche : la formule est rappelée en haut, et ses grandeurs sont surlignées sur le dessin (la grandeur cherchée en or). Quand plusieurs fiches partagent un dessin, chacune y voit ses propres noms et sa relation.

<p align="center">
  <img src="docs/media/schema-sinus.gif" width="260" alt="Schéma animé : sinusoïde">
  <img src="docs/media/schema-hacheur.gif" width="260" alt="Schéma animé : hacheur série">
</p>

- Certaines cases ont une valeur par défaut (230 V, 50 Hz, rho du cuivre...) que tu peux modifier.
- Les angles sont en **degrés**, les capacités en **uF**, les inductances en **mH**, sauf indication contraire sous la case.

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

Le code de chaque formule est **testé automatiquement** : pour chaque fiche, chaque case est calculée à partir des autres et comparée à la valeur attendue (plus de 1100 tests), plus des exemples chiffrés vérifiés à la main.

## Attention

ElecForm est une **aide-mémoire et un outil de calcul**, pas une référence normative. Les formules viennent des cours du BTS Électrotechnique et de la littérature courante (NF C 15-100, manuels), mais **vérifie toujours avec ton cours et tes documents officiels**, surtout en examen, et selon ce que ton professeur autorise. Aucune garantie n'est donnée. Si tu vois une erreur, ouvre une *issue*.

## Compiler soi-même

ElecForm est construit avec le kit de **[NumPlay](https://github.com/Mason363/NumPlay)**.

```bash
git clone https://github.com/Mason363/NumPlay
cd NumPlay
python3 tools/setup.py            # installe le compilateur ARM et nwlink (voir la doc de NumPlay)
# copie le dossier "elecform" de ce dépôt dans NumPlay/games/
make -C games/elecform NWLINK=nwlink
# résultat : games/elecform/output/elecform.nwa
```

### Modifier ou ajouter des formules

`elecform/src/main.c` est **généré** par un script Python à partir de fiches décrites dans `generator/gen/fiches_*.py` (une fiche = quelques lignes : titre, formule, texte, variables, exemple de test).

```bash
sh generator/test.sh        # régénère generator/main.c et lance tous les tests (gcc + python3 requis)
```

Puis recopie dans `elecform/src/main.c` **seulement** la partie comprise entre les lignes `CORE BEGIN` et `CORE END` de `generator/main.c` : le reste de `elecform/src/main.c` (l'interface, le thème, l'onglet Schéma) a été retouché à la main et serait écrasé.

Contraintes de la calculatrice : calculs en `float` uniquement, pas de librairie mathématique (sin, cos, exp, log sont écrits à la main dans `generator/gen/mathf.c`), texte en ASCII et lettres accentuées (pas de lettres grecques ni de racine carrée).

## Crédits

- **Auteur et idée du projet :** Flouflixx, étudiant en BTS Électrotechnique.
- **Développement :** réalisé avec l'aide de **Claude** (Anthropic), qui a écrit l'essentiel du code, des tests et des fiches.
- **Base technique :** [NumPlay](https://github.com/Mason363/NumPlay) par **Mason363** (moteur d'affichage, polices, outils de compilation) sous licence GPL-3.0.
- **NumWorks** et l'API EADK pour les applications externes.

## Licence

[GNU GPL v3](LICENSE), comme NumPlay dont ElecForm reprend des composants. Tu peux utiliser, étudier, modifier et partager l'appli à condition de garder la même licence et de publier les sources.

ElecForm n'est affilié ni à NumWorks ni à NumPlay.
