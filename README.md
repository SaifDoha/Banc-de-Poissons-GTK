# Banc de poissons

Une simulation de banc de poissons en C, avec GTK 3 et Cairo. Chaque poisson suit quelques règles simples, et le mouvement du groupe apparaît tout seul : c'est l'algorithme Boids.

**[Essayer dans le navigateur](https://saifdoha.github.io/Banc-de-Poissons-GTK/)** : c'est le même code C, compilé en WebAssembly.

![La simulation : poissons, algues et liste des bandes](docs/simulation.jpg)

## Dans la simulation

- Cinq espèces au départ, chacune avec sa vitesse, son espacement et son zigzag
- Des requins qui chassent, une tortue et des algues
- Des obstacles que les poissons contournent
- Un poisson ou un requin qu'on peut guider à la souris (et aux flèches du clavier dans la version en ligne)
- La sauvegarde et le chargement d'une simulation
- L'ajout d'une nouvelle espèce depuis l'interface, avec ses propres images

## Comment ça marche

À chaque image, un poisson additionne plusieurs forces : rester proche du groupe (cohésion), ne pas se cogner (séparation), suivre la direction des voisins (alignement), éviter les obstacles et fuir les prédateurs. Une limite empêche une seule force d'écraser les autres. Le calcul est dans `src/boids.c`.

L'interface repose sur une petite bibliothèque écrite pour le projet : des widgets GTK simplifiés, et un lecteur qui construit une fenêtre à partir d'un fichier de balises (`src/xmlparser.c`, `src/ui_loader.c`). Des exemples sont dans `exemples/`.

```xml
<fenetre id="f" titre="hi" largeur="600" hauteur="600" position="centre">
```

## Compiler et lancer

Sous Linux :

```bash
sudo apt install build-essential libgtk-3-dev
make run
```

Sous Windows, avec [MSYS2](https://www.msys2.org) (terminal UCRT64) :

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gtk3 make pkgconf
make run
```

## La version en ligne

Les fichiers de la simulation (`boids.c`, `bandes.c`, `requins.c`…) sont compilés tels quels. Seul le dessin change : `web/cairo_web.c` traduit les fonctions Cairo pour le canvas du navigateur.

```bash
sudo apt install emscripten
pip install pillow
make web
python3 -m http.server -d site
```

## Organisation

| Dossier | Contenu |
| --- | --- |
| `src/` | Simulation et bibliothèque d'interface |
| `web/` | Version en ligne : couche de dessin et page |
| `ressources/` | Images des espèces |
| `exemples/` | Fenêtres décrites avec des balises |

Doha Saif, étudiante ingénieure ILISI, FST Mohammedia
