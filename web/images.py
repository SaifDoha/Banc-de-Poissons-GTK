"""Copie les images utiles au site, allégées. Usage : images.py <ressources> <destination>"""
import sys
from pathlib import Path
from PIL import Image

source, sortie = Path(sys.argv[1]), Path(sys.argv[2])
directions = "right down_right down down_left left up_left up up_right".split()
dossiers = ["blue", "orange", "black", "dophin", "Poissons/Poissons/koi", "requin2"]
noms = [f"{d}/{x}" for d in dossiers for x in directions] + ["tortue/tortue", "blue", "baleine", "shark"]

for nom in noms:
    image = Image.open(source / f"{nom}.png").convert("RGBA")
    if nom.startswith("dophin/"):
        image.thumbnail((180, 180))
    if nom == "blue":  # le fond du bassin
        image = image.convert("RGB").resize((1600, 900))
    cible = sortie / f"{nom}.webp"
    cible.parent.mkdir(parents=True, exist_ok=True)
    image.save(cible, quality=80)
