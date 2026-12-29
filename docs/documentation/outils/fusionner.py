"""fusionner.py — réunit ce que le programme a dit de lui-même dans donnees/reference.json.

Usage : python fusionner.py <dossier des ref_*.json> <dossier des sources de BBFx>
Les ref_*.json viennent d'extraire.lua. Les sources donnent la catégorie des nœuds, le nom affiché des réglages, et ce que
les shows, les scènes et les effets de la galerie disent d'eux-mêmes.
"""
import json
import pathlib
import re
import sys

brut, sources = map(pathlib.Path, sys.argv[1:3])
ici = pathlib.Path(__file__).resolve().parent.parent


def lire(nom, cle):
    contenu = json.loads((brut / f"ref_{nom}.json").read_text(encoding="utf-8"))
    return contenu[cle] if isinstance(contenu, dict) else contenu


commandes = json.loads((brut / "ref_commands.json").read_text(encoding="utf-8"))
reference = {"version": commandes["version"], "plugins": commandes["plugins"], "ressources": commandes["resources"],
             "dbg": sorted(c["name"].removeprefix("dbg.") for c in commandes["commands"]["dbg"]),
             "bbfx": sorted(c["name"].removeprefix("bbfx.") for c in commandes["commands"]["bbfx"] if c["name"] != "bbfx"),
             "noeuds": lire("types", "types"), "effets": lire("effects", "effects"), "presets": lire("presets", "presets"),
             "modeles": lire("templates", "templates"), "demos": lire("demos", "demos")}

registre = (sources / "src/studio/StudioNodeTypes.cpp").read_text(encoding="utf-8")
categories = dict(re.findall(r'registerType\(\{\s*"(\w+)",\s*"(\w+)"', registre))
categories |= {nom: "Scene" for nom in re.findall(r'registerInScene\([^"]*"(\w+)"\)', registre)}
CACHES = {"SceneNode": r"view", "StepSequencerNode": r"grid_[A-H]", "ShotNode": r"points", "MaterialNode": r"filled_from"}    # réglages que l'Inspector ne montre pas
fichiers = {f.stem: f for f in (sources / "src").rglob("*.cpp")}
primitives = fichiers["PrimitiveNodes"].read_text(encoding="utf-8")
for noeud in reference["noeuds"]:
    # Les nœuds écrits en Lua (LFO, Ramp, Delay, Envelope) sont inscrits en boucle, tous dans « Signal ».
    noeud["category"] = categories.get(noeud["type"], "Signal")
    source = fichiers.get("PostProcessNode" if noeud["type"] == "CompositorNode" else noeud["type"])
    code = source.read_text(encoding="utf-8", errors="replace") if source else primitives
    noeud["params"] = [p for p in noeud["params"] if not re.fullmatch(CACHES.get(noeud["type"], "-"), p["name"])]
    # Trois écritures : `.choice("nom", "Libellé"…` et ses sœurs, une petite fonction locale du même genre, ou `x.name = …; x.label = …`.
    directs = dict(re.findall(r'\b(?:number|choice|toggle|text|count|color|slider|readOnly|file|addProgram)\(\s*"([\w.]+)",\s*"([^"]*)"', code))
    for reglage in noeud["params"]:
        if reglage["name"] in directs:
            reglage["label"] = directs[reglage["name"]]
    noms = [(m.group(2), m.group(1), m.end()) for m in re.finditer(r'(\w+)\.name\s*=\s*"([^"]+)"', code)]
    for i, (nom, variable, debut) in enumerate(noms):
        fin = noms[i + 1][2] if i + 1 < len(noms) else debut + 600
        libelle = re.search(rf'\b{variable}\.label\s*=\s*"([^"]*)"', code[debut:fin])
        for reglage in noeud["params"]:
            if reglage["name"] == nom and libelle:
                reglage["label"] = libelle.group(1)

# Les noms que le code écrit en tableau ou en boucle.
matieres = dict(re.findall(r'\{"(\w+)", "([^"]+)", ', (sources / "src/studio/render/Matter.cpp").read_text(encoding="utf-8")))
EN_BOUCLE = [("StepSequencerNode", r"(attack|release)_(\d)", lambda m: f"{m[1].capitalize()} {m[2]}"),
             ("MidiInputNode", r"cc(\d)_number", lambda m: f"CC{m[1]} Number (-1=off)"),
             ("MidiInputNode", r"trig(\d)_note", lambda m: f"Trig{m[1]} Note (-1=any)"),
             ("PaletteNode", r"(first|second|third|fourth)_set", lambda m: f"Set {('first', 'second', 'third', 'fourth').index(m[1]) + 1}"),
             ("MaterialNode", r"(\w+)", lambda m: matieres.get(m[1]))]
for noeud in reference["noeuds"]:
    for reglage in noeud["params"]:
        for sorte, motif, nom in EN_BOUCLE:
            if noeud["type"] == sorte and not reglage.get("label") and (trouve := re.fullmatch(motif, reglage["name"])) and nom(trouve):
                reglage["label"] = nom(trouve)

# Seules les matières écrites dans un fichier sont livrées : les autres sont des copies que les nœuds font pour eux.
ecrites = {m[0] or m[1] for f in (sources / "resources").rglob("*.material")
           for m in re.findall(r'^\s*material\s+(?:"([^"]+)"|([^\s:{]+))', f.read_text(encoding="utf-8", errors="replace"), re.M)}
reference["ressources"]["materials"] = [m for m in reference["ressources"]["materials"] if m in ecrites | {"BaseWhite", "BaseWhiteNoLighting"}]
fichiers_3d = {f.stem for f in (sources / "resources").rglob("*.mesh")}
reference["objets"] = sorted(fichiers_3d | {m.removesuffix(".mesh") for m in reference["ressources"]["meshes"] if m.endswith(".mesh")}, key=str.lower)

# La galerie : le titre, la famille, les gros réglages et les nœuds de chaque contenu, lus dans son code.
def contenus(dossier):
    for fichier in sorted((sources / "lua" / dossier).glob("*.lua")):
        code = fichier.read_text(encoding="utf-8")
        if titre := re.search(r'require\("show"\)\.(?:new|stage)\("([^"]+)"', code):
            bloc = re.search(r':knobs \{(.*?)\}\s*\n', code, re.S)
            yield {"cle": fichier.stem, "titre": titre[1], "famille": (re.search(r':pack\("([^"]+)"', code) or ["", ""])[1],
                   "tempo": (re.search(r'\bbpm = ([\d.]+)', code) or ["", ""])[1],
                   "reglages": re.findall(r'\{ "([^"]+)"', bloc[1]) if bloc else [], "nodes": [{"type": t} for t in re.findall(r'\badd\("(\w+)"', code)]}


reference["shows"], reference["scenes"], reference["effets_galerie"] = (list(contenus(d)) for d in ("shows", "scenes", "presets"))

(ici / "donnees").mkdir(exist_ok=True)
(ici / "donnees/reference.json").write_text(json.dumps(reference, ensure_ascii=False, indent=1, sort_keys=True), encoding="utf-8")
print({cle: len(v) for cle, v in reference.items() if isinstance(v, list)}, "sans catégorie connue :",
      [n["type"] for n in reference["noeuds"] if n["type"] not in categories],
      "réglages sans libellé :", [f"{n['type']}.{p['name']}" for n in reference["noeuds"] for p in n["params"] if not p.get("label")])
