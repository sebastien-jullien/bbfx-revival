"""references.py — fabrique les pages de référence à partir de donnees/reference.json, des textes de donnees/*.txt et des noms
français de l'interface (resources/lang/fr.json).

Usage : python references.py
S'arrête avec la liste de ce qui n'a pas de texte, ou d'un texte qui ne correspond plus à rien dans le programme.
"""
import json
import pathlib
import re
import sys
import unicodedata

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import langue

DOC = pathlib.Path(__file__).resolve().parent.parent
D = DOC / "donnees"
SORTIE = DOC / "reference"
R = json.loads((D / "reference.json").read_text(encoding="utf-8"))
manques = []

CATEGORIES = {
    "Core": ("temps", "L'horloge"), "Signal": ("signal", "Les signaux"), "Math": ("calcul", "Les calculs"), "Logic": ("logique", "La logique"),
    "Scene": ("scene", "La scène"), "Light": ("lumiere", "La lumière de scène"), "FX": ("effets", "Les déformations et les textures"), "Animation": ("animation", "Les animations"),
    "Color": ("couleurs", "Les couleurs"), "Environment": ("environnement", "Le lieu, le ciel et la brume"), "PostProcess": ("image", "Les effets d'image"), "Audio": ("audio", "Le son"),
    "Video": ("video", "La vidéo"), "Input": ("entrees", "Les entrées (MIDI, OSC, DMX, manettes)"),
    "Output": ("envois", "Les envois (MIDI, OSC, DMX, partage d'image)"), "Stage": ("sorties", "Les sorties (déformation et raccord)"),
}


def lignes(nom):
    for ligne in (D / nom).read_text(encoding="utf-8").splitlines():
        if ligne.strip() and not ligne.startswith("# "):
            yield ligne.rstrip()


def table(nom):
    return {ligne.split(" | ")[0]: [c.strip() for c in ligne.split(" |")[1:]] for ligne in lignes(nom)}


def nombre(v):
    return "" if v is None else f"{v:.4g}" if isinstance(v, float) else str(v)


def sans_accent(texte):
    return unicodedata.normalize("NFD", texte.lower().replace("œ", "oe")).encode("ascii", "ignore").decode()


def ancre(titre):
    return re.sub(r"[^\w\- ]", "", titre.lower()).strip().replace(" ", "-")


def cellule(texte):
    return str(texte).replace("|", "\\|")


def ecrire(nom, texte):
    (SORTIE / nom).write_text(texte.rstrip() + "\n", encoding="utf-8", newline="\n")


def comparer(quoi, programme, textes):
    manques.extend(f"{quoi} : sans texte : {n}" for n in sorted(set(programme) - set(textes)))
    manques.extend(f"{quoi} : texte sans objet : {n}" for n in sorted(set(textes) - set(programme)))


# ── Les nœuds ────────────────────────────────────────────────────────────────

def textes_noeuds():
    tout, courant = {}, None
    for ligne in lignes("noeuds.txt"):
        if ligne.startswith("["):
            courant = tout.setdefault(ligne[1:-1], {"role": "", "astuce": "", "noms": {}})
        elif ligne.startswith("Astuce : "):
            courant["astuce"] = ligne[9:]
        elif not courant["role"] and not re.match(r"[\w.]+( \(réglage\))? : ", ligne) and courant is not tout.get("*"):
            courant["role"] = ligne
        else:
            nom, texte = ligne.split(" : ", 1)
            courant["noms"][nom] = texte
    return tout


def valeur(reglage):
    v = reglage.get("value")
    if v in (None, '""', ""):
        return "(vide)"
    if reglage["type"] == "bool":
        return "coché" if v == "true" else "décoché"
    if reglage["type"] == "color":
        return "`" + " ".join(nombre(float(x)) for x in v.strip("[]").split(",")) + "`"
    try:
        return f"`{nombre(float(v))}`" if reglage["type"] == "float" else f"`{v.strip(chr(34))}`"
    except ValueError:
        return f"`{v}`"


GENRES = {"float": "nombre", "int": "entier", "bool": "case", "string": "texte", "enum": "choix", "color": "couleur", "mesh": "objet 3D",
          "texture": "texture", "material": "matière", "shader": "shader", "particle": "particules", "compositor": "effet"}


def titre_noeud(sorte):
    """« Lumière (LightNode) » : le nom à l'écran, puis le nom technique."""
    return f"{langue.noeud(sorte)} ({sorte})"


def page_noeud(n, textes):
    t = textes[n["type"]]
    sorte, nom_vu = n["type"], langue.noeud(n["type"])
    vu = lambda nom: cellule(langue.port(sorte, nom))
    vus = set()

    def role(nom, reglage=False):
        """Le texte d'une entrée, d'une sortie ou d'un réglage. « nom (réglage) » sert quand le réglage ne fait pas la même chose que l'entrée."""
        propre = f"{nom} (réglage)"
        if reglage and propre in t["noms"]:
            vus.add(propre)
            return cellule(t["noms"][propre])
        vus.add(nom)
        texte = t["noms"].get(nom) or textes["*"]["noms"].get(nom)
        if not texte:
            manques.append(f"nœud {n['type']} : « {nom} » n'a pas de texte")
        return cellule(texte or "")

    d_office = {lien.split(" -> ")[1].split(".", 1)[1]: lien.split(" -> ")[0] for lien in n["auto_links"] if "shell/1" not in lien}
    s = [f"## {titre_noeud(sorte)}\n", t["role"] + "\n"]
    if not n["enabled"]:
        s.append("> Ce nœud est éteint à sa création.\n")
    if t["astuce"]:
        s.append(f"> **Astuce.** {t['astuce'][0].upper()}{t['astuce'][1:]}\n")
    s.append(f"### Entrées du nœud {nom_vu}\n\n| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |\n|---|---|---|---|---|")
    bornes = {p["name"]: p for p in n["params"] if p["type"] in ("float", "int") and p.get("min") is not None and p["min"] < p["max"]}
    for p in sorted(n["inputs"], key=lambda p: (p["name"] == "enabled", p["name"])):
        nom = p["name"]
        p = {**p, **{b: bornes[nom][b] for b in ("min", "max")}} if nom in bornes else p    # l'Inspecteur montre le curseur du réglage
        if nom == "audio" and nom in d_office:
            office, plage = "relié tout seul à un " + ("AudioCaptureNode" if n["type"] == "AudioAnalyzerNode" else "AudioAnalyzerNode"), "lien"
        elif p.get("link") or role(nom).startswith("Lien vers"):
            office, plage = "aucun lien", "lien"
        elif nom in d_office:
            source = d_office[nom]
            office, plage = "reliée d'office à " + (f"`{source}`" if source.startswith("time.") else "l'analyse du son"), "libre"
        elif nom == "dt":
            office, plage = "durée de l'image", "libre"
        else:
            office = f"`{nombre(p.get('value'))}`"
            plage = f"`{nombre(p['min'])}` à `{nombre(p['max'])}`" if p.get("min") is not None else "libre"
            if nom == "enabled":
                plage = "`0` ou `1`"
            elif nom.startswith("scale.") and n["type"] == "SceneObjectNode":
                office, plage = "calculée selon l'objet", "libre"
        s.append(f"| {vu(nom)} | `{nom}` | {office} | {plage} | {role(nom)} |")
    if n["outputs"]:
        s.append(f"\n### Sorties du nœud {nom_vu}\n\n| Sortie | Nom technique | Rôle |\n|---|---|---|")
        for p in n["outputs"]:
            nom = p["name"] if isinstance(p, dict) else p
            s.append(f"| {vu(nom)} | `{nom}` | {role(nom)} |")
    if n["params"]:
        s.append(f"\n### Réglages du nœud {nom_vu}\n\n| Réglage | Nom technique | Genre | Valeur d'office | Rôle |\n|---|---|---|---|---|")
        for p in n["params"]:
            genre = GENRES.get(p["type"], p["type"])
            if p.get("choices"):
                genre = "choix : " + ", ".join(f"`{c}`" if langue.choix(sorte, c) == c else f"{langue.choix(sorte, c)} (`{c}`)" for c in p["choices"])
            elif p["type"] in ("float", "int") and not p.get("read_only") and p.get("min") is not None and p["min"] < p["max"]:
                genre += f" de `{nombre(p['min'])}` à `{nombre(p['max'])}`"
            office = "*(lecture seule)*" if p.get("read_only") else valeur(p)
            if p.get("choices") and office.strip("`") in p["choices"]:
                office = langue.choix(sorte, office.strip("`"))
            s.append(f"| {vu(p['name'])} | `{p['name']}` | {genre} | {cellule(office)} | {role(p['name'], reglage=True)} |")
    manques.extend(f"nœud {n['type']} : texte sans objet : {x}" for x in t["noms"] if x not in vus)
    return "\n".join(s) + "\n"


def noeuds():
    textes = textes_noeuds()
    comparer("nœuds", [n["type"] for n in R["noeuds"]], [t for t in textes if t != "*"])
    s = ["# Tous les nœuds\n", f"BBFx {R['version']} contient **{len(R['noeuds'])} types de nœuds**, rangés en {len(CATEGORIES)} catégories. "
         "Ce sont les mêmes catégories que dans le menu **Créer un nœud** du graphe.\n",
         "Chaque nœud, chaque entrée et chaque réglage a deux noms : celui de l'écran, et un nom technique, le même dans toutes les langues. C'est le nom technique "
         "qui est gardé dans les projets et qui sert en Lua, en OSC et dans la console. L'Inspecteur le montre quand la souris reste sur le nom.\n",
         "Dans les tableaux de ces pages :\n",
         "- la **valeur d'office** est celle du nœud qui vient d'être créé ;",
         "- la **plage proposée** est celle du curseur de l'Inspecteur, ou celle de la piste quand il n'y a pas de curseur. Ce n'est pas une limite : une entrée accepte aussi d'autres nombres ;",
         "- un **lien** ne porte pas de nombre : il désigne un autre nœud ;",
         "- chaque nœud a une entrée **Allumé** (`enabled`) : à 0, le nœud s'éteint.\n"]
    for categorie, (fichier, titre) in CATEGORIES.items():
        membres = sorted((n for n in R["noeuds"] if n["category"] == categorie), key=lambda n: sans_accent(langue.noeud(n["type"])))
        s.append(f"## {titre}\n\nCatégorie **{langue.texte(categorie)}** du menu. [Voir la page](noeuds-{fichier}.md).\n\n| Nœud | Nom technique | Rôle |\n|---|---|---|")
        s += [f"| {lien_noeud(n['type'])} | `{n['type']}` | {cellule(textes[n['type']]['role'])} |" for n in membres]
        s.append("")
        page = [f"# Nœuds : {titre[0].lower()}{titre[1:]}\n", f"Catégorie **{langue.texte(categorie)}** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).\n",
                "Dans cette page : " + ", ".join(f"[{langue.noeud(n['type'])}](#{ancre(titre_noeud(n['type']))})" for n in membres) + ".\n"]
        ecrire(f"noeuds-{fichier}.md", "\n".join(page + [page_noeud(n, textes) for n in membres]))
    connues = {n["category"] for n in R["noeuds"]}
    if connues - set(CATEGORIES):
        manques.append(f"catégories inconnues : {connues - set(CATEGORIES)}")
    ecrire("noeuds.md", "\n".join(s))


# ── Presets, modèles, démos ──────────────────────────────────────────────────

def lien_noeud(type_):
    fichier = next((CATEGORIES[n["category"]][0] for n in R["noeuds"] if n["type"] == type_), None)
    return f"[{langue.noeud(type_)}](noeuds-{fichier}.md#{ancre(titre_noeud(type_))})" if fichier else f"`{type_}`"


def contenu(objet):
    compte = {}
    for n in objet["nodes"]:
        compte[n["type"]] = compte.get(n["type"], 0) + 1
    return ", ".join(lien_noeud(t) + (f" ×{c}" if c > 1 else "") for t, c in sorted(compte.items()))


GENRES_GALERIE = {"show": "shows", "scene": "scenes", "effet": "effets_galerie"}
FAMILLES = {"Swarms": "Les essaims", "Particles": "Les particules", "Light": "La lumière", "Video": "La vidéo", "Deformations": "Les déformations",
            "Sculpted Shapes": "Les formes sculptées", "Ribbons and Text": "Les rubans et les textes", "Picture": "L'image entière",
            "Tunnels": "Les tunnels", "Worlds": "Les mondes sans fin", "Fluids": "Les fluides", "Point Clouds": "Les nuages de points", "Graphic": "Le graphisme", "Live Camera": "La caméra en direct"}
PRECISIONS = {"Light": " Ils éclairent ce qui est déjà dans la scène : ajoute-les à un projet qui contient des objets. Les [appareils de lumière](../guide/lumiere-scene.md) se voient aussi seuls.",
              "Picture": " Ils transforment ce qui est déjà à l'image : dans un projet vide, on ne voit rien."}
COMMUNS = {"Color": "Passe par quatre jeux de couleurs", "Turn": "Tourne l'objet : 0,5 = de face"}


def galerie():
    """Les shows, les scènes et les effets de la galerie, avec ce que donnees/galerie.txt en dit."""
    textes = {genre: {} for genre in GENRES_GALERIE}
    for ligne in lignes("galerie.txt"):
        genre, cle, *reste = [c.strip() for c in ligne.split(" |")]
        textes[genre][cle] = reste
    for genre, cle in GENRES_GALERIE.items():
        comparer(f"galerie, {genre}", [c["cle"] for c in R[cle]], textes[genre])
        manques.extend(f"galerie, {genre} {c['cle']} : titre {c['titre']}" for c in R[cle] if textes[genre].get(c["cle"], [""])[0] != c["titre"])
    image = lambda cle: f"![{cle}](../images/galerie/{cle}.webp)"
    s = ["# Tous les shows, scènes et effets\n",
         f"La [galerie](../demarrer/galerie.md) contient **{len(R['shows'])} shows**, **{len(R['scenes'])} scènes** et **{len(R['effets_galerie'])} effets**. "
         "Dans la galerie, laisse la souris sur une image : elle s'anime.\n",
         "Dans cette page : [les shows](#les-shows), [les scènes](#les-scènes), " + ", ".join(f"[{t[0].lower()}{t[1:]}](#{ancre(t)})" for t in FAMILLES.values()) + ".\n",
         "## Les shows\n"]
    for cle, (titre, tempo, mesures, texte, moments) in textes["show"].items():
        secondes = round(int(mesures) * 240 / float(tempo))
        s.append(f"### {titre}\n\n{image(cle)}\n\n{texte}\n\n{tempo} BPM, {mesures} mesures, soit {secondes // 60} min {secondes % 60:02}."
                 + (f" Ses parties : {', '.join(moments.split(' ; '))}." if moments else "") + "\n")
    s.append("## Les scènes\n\nChaque scène a les mêmes [huit commandes](../guide/scenes-partition.md#les-huit-commandes). **Énergie**, **Vitesse**, **Couleur**, **Caméra** et **Lumière** "
             "font partout la même chose. Le tableau dit ce que font les trois autres quand tu les pousses.\n\n"
             "| Image | Scène | Description | Densité | Déformation | Surprise |\n|---|---|---|---|---|---|")
    s += [f"| {image(cle)} | **{t}** | {cellule(d)} | {a} | {b} | {c} |" for cle, (t, d, a, b, c) in textes["scene"].items()]
    par_cle = {e["cle"]: e for e in R["effets_galerie"]}
    s.append("\n## Les effets\n\nChaque effet s'ajoute à ton projet avec ses gros réglages, dans un nœud " + lien_noeud("ControlsNode") + ". Ils vont de 0 à 1.\n")
    for famille, titre in FAMILLES.items():
        membres = {cle: t for cle, t in textes["effet"].items() if t[1] == famille}
        s.append(f"## {titre}\n\nFamille **{langue.texte(famille)}** : {len(membres)} effets.{PRECISIONS.get(famille, '')}\n\n| Image | Effet | Description | Réglages |\n|---|---|---|---|")
        for cle, (nom, _, texte, reglages) in membres.items():
            detail = dict(x.strip().split("=", 1) for x in reglages.split(" ; "))
            e = par_cle.get(cle, {"reglages": detail, "famille": famille})
            detail |= {n: COMMUNS[n] for n in e["reglages"] if n in COMMUNS and n not in detail}
            comparer(f"effet {cle}", e["reglages"], detail)
            if e["famille"] != famille:
                manques.append(f"effet {cle} : famille {e['famille']}")
            s.append(f"| {image(cle)} | **{nom}** | {cellule(texte)} | " + "<br>".join(f"**{langue.commande(n)}** : {detail.get(n, '')}" for n in e["reglages"]) + " |")
        s.append("")
    ecrire("galerie.md", "\n".join(s))


MONTRENT = {"SceneObjectNode", "ParticleNode", "FullscreenOverlayNode", "BillboardLayerNode"}   # sans l'un d'eux, un preset ne montre rien seul
CATS_PRESETS = {"Camera": "Caméras", "Color": "Couleurs", "Composition": "Scènes composées", "Geometry": "Déformations", "Particle": "Particules",
                "PostProcess": "Effets d'image", "Shader": "Shaders", "VJ": "Concert (VJ)"}
CONSEILS = {
    "Camera": "Pour voir leur mouvement, décoche **Affichage > Caméra de l'éditeur** : voir [qui tient la caméra](../guide/cameras.md#qui-tient-la-caméra).",
    "Composition": "La plupart apportent leur propre caméra. Pour voir par elle, décoche **Affichage > Caméra de l'éditeur**.",
    "Shader": "Quatre d'entre eux transforment l'image de l'objet : `datamosh`, `glitch_fx`, `motion_trail` et `pixel_sort`. Change **Matière**, dans l'Inspecteur "
              "de l'objet, pour qu'ils travaillent sur une autre image.",
    "Geometry": "Sauf `elastic_bounce`, ils n'apportent pas de lampe : dans une scène vide, l'objet reste sombre. Ajoute un "
                "nœud " + lien_noeud("LightNode") + ", puis mets sa **Place Y** à 60 et sa **Place Z** à 120.",
}


def presets():
    textes = table("presets.txt")
    par_fichier = {p["file"]: p for p in R["presets"]}
    comparer("presets", par_fichier, textes)
    alias = {f: t[0][2:] for f, t in textes.items() if t[0].startswith("> ")}
    s = ["# Les presets d'avant\n", f"Le groupe **Classiques** du panneau **Presets** garde les **{len(R['presets'])} presets** d'avant la 3.6.0, dont {len(alias)} sont l'autre "
         "nom d'un preset existant. Les effets récents sont dans [la galerie](galerie.md).\n",
         "Pour savoir t'en servir : [les presets et les modèles](../guide/presets-modeles.md#les-presets-davant).\n",
         "Les images montrent le preset posé dans une scène vide. Quand un preset a besoin d'un objet (caméra, couleur, effet d'image), "
         "il est montré sur une tête d'ogre éclairée.\n"]
    categories = sorted({p["category"] for p in R["presets"]})
    s.append("Dans cette page : " + ", ".join(f"[{CATS_PRESETS.get(c, c)}](#{ancre(CATS_PRESETS.get(c, c))})" for c in categories) + ".\n")
    for categorie in categories:
        membres = sorted(f for f, p in par_fichier.items() if p["category"] == categorie)
        s.append(f"## {CATS_PRESETS.get(categorie, categorie)}\n\nCatégorie **{langue.texte(categorie)}** du panneau Presets : {len(membres)} presets.\n\n"
                 + (CONSEILS[categorie] + "\n\n" if categorie in CONSEILS else "") +
                 "| Image | Preset | Description | Nœuds créés |\n|---|---|---|---|")
        for f in membres:
            texte = f"Autre nom de `{alias[f]}`." if f in alias else textes[f][0]
            types = {n["type"] for n in par_fichier[f]["nodes"]}
            if not MONTRENT & types:
                texte += " *Choisis d'abord l'objet à teinter.*" if "ColorShiftNode" in types else " *Demande une scène avec au moins un objet.*"
            s.append(f"| ![{f}](../images/presets/{f}.webp) | `{f}` | {cellule(texte)} | {contenu(par_fichier[f])} |")
        s.append("")
    ecrire("presets.md", "\n".join(s))


def modeles():
    textes = table("modeles.txt")
    comparer("modèles", [m["file"] for m in R["modeles"]], textes)
    s = ["# Tous les modèles\n", f"Un modèle est un projet de départ. Il y en a **{len(R['modeles'])}**, dans **Fichier > Nouveau à partir d'un modèle**.\n",
         "| Image | Modèle | Tempo | Description | Nœuds |\n|---|---|---|---|---|"]
    for m in sorted(R["modeles"], key=lambda m: m["file"]):
        s.append(f"| ![{m['file']}](../images/modeles/{m['file']}.webp) | `{m['file']}` | {m.get('bpm') or 120} | {textes[m['file']][0]} | {contenu(m) or 'aucun'} |")
    ecrire("modeles.md", "\n".join(s))


def demos():
    textes = table("demos.txt")
    comparer("démos", [m["file"] for m in R["demos"]], textes)
    s = ["# Les exemples techniques\n", f"Les **{len(R['demos'])} exemples** du menu **Fichier > Exemples techniques** sont de petits projets, à ouvrir, à regarder et à modifier. "
         "Tes changements ne touchent pas l'exemple : enregistre-les sous un autre nom avec **Enregistrer sous...**.\n"]
    camera = [f"`{m['file']}`" for m in sorted(R["demos"], key=lambda m: m["file"]) if any(n["type"] == "CameraNode" for n in m["nodes"])]
    s.append(f"{', '.join(camera[:-1])} et {camera[-1]} ont leur propre caméra. Pour voir par elle, comme sur les images de cette page, décoche **Affichage > Caméra de l'éditeur**.\n")
    for m in sorted(R["demos"], key=lambda m: m["file"]):
        t = textes[m["file"]]
        s.append(f"## {m['file']}\n\n![{m['file']}](../images/demos/{m['file']}.webp)\n\n{t[0]}\n\n**À regarder.** {t[1]}\n\n"
                 f"Tempo : {m.get('bpm') or 120} BPM. Nœuds : {contenu(m)}.\n")
    moteur = table("demos_moteur.txt")
    s.append(f"## Les scripts de démonstration\n\nLe dossier `lua/demos` contient aussi {len(moteur)} scripts à lancer depuis un terminal. Ils montrent l'API Lua. "
             "La colonne « Programme » dit avec lequel les lancer. Voir [les options de lancement](ligne-de-commande.md).\n\n"
             "| Script | Programme | Description |\n|---|---|---|")
    s += [f"| `{f}.lua` | `{t[0]}` | {t[1]} |" for f, t in moteur.items()]
    ecrire("demos.md", "\n".join(s))


# ── Effets, shaders, ressources ──────────────────────────────────────────────

def effets():
    textes = table("effets.txt")
    comparer("effets", [e["name"] for e in R["effets"]], textes)
    s = ["# Tous les effets d'image\n", f"Les **{len(R['effets'])} effets** du nœud {lien_noeud('PostProcessNode')}. Chaque réglage est une entrée du nœud : "
         "on peut la relier, l'automatiser ou la donner à un fader.\n",
         "Pour savoir t'en servir : [les effets d'image](../guide/effets-image.md).\n",
         "![L'image de départ, sans effet.](../images/effets/_sans.webp)\n*L'image de départ, sans effet.*\n", "| Image | Effet | Description | Réglages |\n|---|---|---|---|"]
    for e in sorted(R["effets"], key=lambda e: e["name"].lower()):
        detail = dict(x.strip().split("=", 1) for x in textes[e["name"]][1].split(" ; ") if "=" in x)
        comparer(f"effet {e['name']}", [r["name"] for r in e["settings"]], detail)
        reglages = "<br>".join(f"**{langue.port('PostProcessNode', r['name'])}** (`{r['name']}`) : {detail.get(r['name'], '')} ({nombre(r['min'])} à {nombre(r['max'])}, d'office {nombre(r['value'])})" for r in e["settings"])
        s.append(f"| ![{e['name']}](../images/effets/{e['name']}.webp) | **{langue.choix('PostProcessNode', e['name'])}** (`{e['name']}`) | {textes[e['name']][0]} | {reglages or 'aucun'} |")
    ecrire("effets-image.md", "\n".join(s))


def shaders():
    textes = table("shaders.txt")
    livres = [f.stem for f in (DOC / "images/shaders").glob("*.webp")]
    comparer("shaders", livres, [f for f, t in textes.items() if t[0] != "rendu"])
    titres = {"couleur": ("Les shaders de couleur", "Ils peignent la surface d'un objet. À utiliser avec la galerie de shaders ou un nœud Shader."),
              "forme": ("Les shaders de forme", "Ils déplacent les points d'un objet. Avec leurs valeurs de départ, on ne voit souvent rien : les images les montrent sur une tête d'ogre, avec des réglages poussés. `passthrough.vert` montre la forme d'origine."),
              "image": ("Les shaders d'effets d'image", "Ils sont faits pour toute l'image : passe par le nœud Effet d'image (shader), comme dans [les effets d'image](effets-image.md). Posés sur un objet, comme ici, la plupart ne changent presque rien, et quelques-uns donnent du noir."),
              "interne": ("Les shaders internes", "Ils ne sont pas faits pour tes objets. Le programme se sert de `crossfade.frag` et de `veil.frag` ; les autres restent des versions d'avant."),
              "rendu": ("Les shaders du rendu", "Ils dessinent les matières physiques, les essaims, les particules, les textes et le [rendu à grande dynamique](../guide/rendu.md). "
                        "Le programme s'en sert lui-même. Ils sont dans `resources/shaders`.")}
    s = ["# Tous les shaders\n", f"BBFx est livré avec **{len(textes)} shaders**, dans `resources/shaders`. Les images les montrent sur une boule habillée de pierre : "
         "`geosphere4500.mesh`, avec la matière `Examples/Rockwall`.\n"]
    for genre, (titre, phrase) in titres.items():
        if genre == "rendu":
            s += [f"## {titre}\n\n{phrase}\n\n| Shader | Rôle |\n|---|---|"] + [f"| `{f}` | {t[1]} |" for f, t in textes.items() if t[0] == genre]
            continue
        s.append(f"## {titre}\n\n{phrase}\n\n| Image | Shader | Description |\n|---|---|---|")
        s += [f"| ![{f}](../images/shaders/{f}.webp) | `{f}` | {t[1]} |" for f, t in textes.items() if t[0] == genre]
        s.append("")
    ecrire("shaders.md", "\n".join(s))


def ressources():
    r = R["ressources"]
    matieres = {"physique": {}, "objet": {}, "ciel": {}, "modele": {}}
    for ligne in lignes("matieres.txt"):
        sorte, nom, *texte = ligne.split(" | ")
        matieres[sorte][nom] = "".join(texte)
    presentes = [m for m in r["materials"] if not m.startswith("TexNode_")]      # celles-là naissent avec un TextureNode
    rangees = {n for sorte in matieres.values() for n in sorte}
    comparer("matières", rangees & set(presentes), rangees)
    noms = lambda liste: ", ".join(f"`{n}`" for n in liste) + "."
    entete = "| Aperçu | Matière | Ce qu'on voit |\n|---|---|---|"
    vignettes = lambda sorte, dossier: [f"| ![{n}](../images/{dossier}/{re.sub('[ /]', '_', n)}.webp) | `{n}` | {cellule(t)} |" for n, t in matieres[sorte].items()]
    objets = dict(ligne.split(" | ", 1) for ligne in lignes("objets.txt"))
    comparer("objets", R["objets"], objets)
    particules = dict(ligne.split(" | ", 1) for ligne in lignes("particules.txt"))
    comparer("particules", [p["name"] for p in r["particles"]], particules)
    s = ["# Objets 3D, matières et particules livrés\n", "Tout se choisit dans le panneau [Ressources](../guide/objets-3d.md) ou dans l'Inspecteur.\n",
         f"## Les modèles de particules\n\n{len(r['particles'])} modèles, à choisir dans le réglage **Modèle de particules** d'un "
         f"nœud {lien_noeud('ParticleNode')}.\n", "| Aperçu | Modèle | Ce qu'on voit |\n|---|---|---|"]
    s += [f"| ![{n}](../images/particules/{n.replace('/', '_')}.webp) | `{n}` | {cellule(t)} |" for n, t in particules.items()]
    s += ["\n## Les objets 3D\n", f"{len(objets)} objets, à choisir dans le réglage **Modèle 3D** d'un nœud {lien_noeud('SceneObjectNode')}. "
          "Un objet d'un autre format (OBJ, FBX, glTF, STL…) se charge depuis un script avec [`bbfx.models`](api-lua.md).\n", "| Aperçu | Objet | Description |\n|---|---|---|"]
    s += [f"| ![{o}](../images/objets/{o}.webp) | `{o}.mesh` | {cellule(t)} |" for o, t in objets.items()]
    s += ["\nLe panneau Ressources montre aussi trois formes internes du moteur : `Prefab_Cube`, `Prefab_Plane` et `Prefab_Sphere`.\n",
          f"## Les matières\n\nLe réglage **Matière** d'un objet propose {len(presentes)} matières. Celles que BBFx garde pour lui, comme les effets d'image et les ombres, n'y sont pas.\n",
          f"### Les matières physiques\n\n{len(matieres['physique'])} matières, qui prennent leur lumière et leurs reflets dans la scène. Elles demandent le "
          "[rendu à grande dynamique](../guide/rendu.md) et un lieu ou une lampe. Leurs réglages sont ceux du nœud " + lien_noeud("MaterialNode") + ".\n",
          entete] + vignettes("physique", "matieres")
    s += [f"\n### Les matières classiques\n\n{len(matieres['objet'])} matières, qui marchent avec les deux rendus. Pour en faire une autre, voir "
          "[fabriquer une matière](../guide/matieres-textures.md#fabriquer-une-matière).\n", entete] + vignettes("objet", "matieres")
    s += ["\n### Pour le ciel\n\nÀ écrire dans le réglage " + f"**{langue.port('SkyboxNode', 'material')}** d'un nœud {lien_noeud('SkyboxNode')}, avec **{langue.port('SkyboxNode', 'sky_type')}** sur **{langue.choix('SkyboxNode', 'skybox')}**.\n",
          entete] + vignettes("ciel", "ciels")
    s += ["\n### Faites pour un objet précis\n\nElles habillent les objets livrés et d'anciens modèles. Sur un autre objet, leur image tombe au hasard.\n",
          noms(matieres["modele"]),
          "\n### Les autres\n\nElles servent aux particules, aux traînées ou de base à d'autres matières. Sur un objet, elles ne donnent rien d'utile.\n",
          noms(sorted(set(presentes) - rangees, key=str.lower))]
    ecrire("ressources.md", "\n".join(s))


# ── Commandes ────────────────────────────────────────────────────────────────

def dbg():
    signatures = json.loads((D / "signatures.json").read_text(encoding="utf-8")) if (D / "signatures.json").exists() else {}
    familles, vus = [], []
    for ligne in lignes("dbg.txt"):
        if ligne.startswith("## "):
            familles.append((ligne[3:], []))
        else:
            nom, texte = ligne.split(" | ", 1)
            vus.append(nom)
            familles[-1][1].append((nom, texte))
    comparer("dbg", R["dbg"], vus)
    manques.extend(f"dbg : sans signature : {n}" for n in vus if n not in signatures)
    s = ["# Toutes les commandes dbg\n", f"Les **{len(R['dbg'])} commandes** `dbg` se tapent dans la [console](../guide/console.md) ou s'écrivent dans un script Lua. "
         "Entre crochets : ce qui peut être laissé de côté.\n",
         "> Beaucoup de ces commandes servent aux essais du programme. Celles des premières familles sont utiles à tout le monde.\n",
         "Dans cette page : " + ", ".join(f"[{t}](#{ancre(t)})" for t, _ in familles) + ".\n"]
    for titre, membres in familles:
        s.append(f"## {titre}\n\n| Commande | Rôle |\n|---|---|")
        # Une signature nulle : une table ou une valeur, qui s'écrit sans parenthèses.
        s += [f"| `dbg.{n}{'' if signatures.get(n, '') is None else '(' + signatures.get(n, '') + ')'}` | {cellule(t)} |" for n, t in membres]
        s.append("")
    ecrire("dbg.md", "\n".join(s))


def api():
    espaces, vus = [], set()
    for ligne in lignes("api.txt"):
        if ligne.startswith("## "):
            nom, texte = ligne[3:].split(" | ", 1)
            espaces.append((nom, texte, []))
            if nom not in ("bbfx", "types"):
                vus.add(nom)
        else:
            appel, texte = ligne.split(" | ", 1)
            nom, courant = appel.split("(")[0], espaces[-1][0]
            libre = courant in ("bbfx", "types") or nom.startswith(courant + ".")
            vus.add(nom if libre else f"{courant}.{nom}")
            espaces[-1][2].append((appel if libre else f"{courant}.{appel}", texte))
    comparer("bbfx", R["bbfx"], vus)
    s = ["# L'API Lua bbfx\n", "Ces fonctions s'appellent depuis la [console](../guide/console.md), un script, un nœud Code Lua ou un "
         "[plugin](../developpeurs/ecrire-plugin.md). Dans un plugin, certaines demandent un droit : voir [la sécurité des plugins](../developpeurs/securite.md).\n",
         "Dans cette page : " + ", ".join(f"[{n}](#{ancre(n)})" for n, _, _ in espaces) + ".\n"]
    for nom, texte, membres in espaces:
        s.append(f"## {nom}\n\n{texte}\n")
        if membres:
            s.append("| Appel | Rôle |\n|---|---|")
            s += [f"| `bbfx.{a}` | {cellule(t)} |" for a, t in membres]
            s.append("")
    ecrire("api-lua.md", "\n".join(s))


def index():
    """L'index des annexes : les termes de donnees/index.txt, chaque nœud et chaque effet d'image."""
    def titre(cible):
        page = (SORTIE.parent / cible.split("#")[0]).read_text(encoding="utf-8")
        return page.split("\n", 1)[0].lstrip("# ")
    entrees = {}
    for ligne in lignes("index.txt"):
        terme, *cibles = ligne.split(" | ")
        entrees[terme] = [f"[{titre(c)}](../{c})" for c in cibles]
    for n in R["noeuds"]:
        # Un nœud se cherche sous ses deux noms ; un sujet du même nom garde ses propres pages.
        lien = re.sub(r"^\[[^\]]*\]\(", "[le nœud](../reference/", lien_noeud(n["type"]))
        entrees.setdefault(langue.noeud(n["type"]), []).append(lien)
        entrees[n["type"]] = [lien]
    groupes = {}
    for terme in sorted(entrees, key=sans_accent):
        groupes.setdefault(sans_accent(terme)[0].upper(), []).append(terme)
    s = ["# Index\n", "Les sujets et les nœuds, de A à Z. Les [presets](../reference/presets.md), les [commandes dbg](../reference/dbg.md) et "
         "l'[API Lua](../reference/api-lua.md) ont leur propre liste.\n", " ".join(f"[{g}](#{g.lower()})" for g in groupes) + "\n"]
    for groupe, termes in groupes.items():
        s += [f"## {groupe}\n"] + [f"- **{t}** : {', '.join(entrees[t])}" for t in termes] + [""]
    (SORTIE.parent / "annexes" / "index.md").write_text("\n".join(s).rstrip() + "\n", encoding="utf-8", newline="\n")


SORTIE.mkdir(exist_ok=True)
for fabrique in (noeuds, galerie, presets, modeles, demos, effets, shaders, ressources, dbg, api, index):
    fabrique()
print(len(list(SORTIE.glob("*.md"))), "pages dans reference/ ;", len(manques), "écarts")
print("\n".join(manques[:60]))
sys.exit(1 if manques else 0)
