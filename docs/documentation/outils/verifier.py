"""verifier.py — contrôle la documentation : pages, liens, ancres, images, contenu complet, mots interdits, site.

Usage : python verifier.py [<racine du dépôt>]
Avec la racine du dépôt, compare aussi les menus, les touches et les ressources avec le programme.
Code de sortie : 0 si tout est juste, 1 sinon.
"""
import json
import os
import pathlib
import re
import sys
import urllib.parse

import importlib.util

ICI = pathlib.Path(__file__).resolve().parent
DOC = ICI.parent
modele = importlib.util.spec_from_file_location("fabrique", ICI / "site.py")
fabrique = importlib.util.module_from_spec(modele)
modele.loader.exec_module(fabrique)

R = json.loads((DOC / "donnees" / "reference.json").read_text(encoding="utf-8"))
SOURCES = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else None
sys.path.insert(0, str(ICI))
import langue
erreurs, bilan = [], []


def compter(quoi, attendus, presents):
    attendus = list(attendus)
    absents = [a for a in attendus if not presents(a)]
    bilan.append(f"{quoi} : {len(attendus) - len(absents)} sur {len(attendus)}")
    erreurs.extend(f"{quoi} : absent : {a}" for a in absents)


def sans_code(texte):
    return re.sub(r"`[^`\n]*`", "", re.sub(r"^```.*?^```", "", texte, flags=re.S | re.M))


# ── Pages, liens, ancres, images ─────────────────────────────────────────────
pages = {p.relative_to(DOC).as_posix(): p.read_text(encoding="utf-8") for d in (".", "demarrer", "guide", "reference", "developpeurs", "annexes")
         for p in (DOC / d).glob("*.md") if not p.name.startswith("_") and p.name != "LISEZMOI.md"}
ordre = [p for _, liste in fabrique.sommaire() for p in liste]
erreurs += [f"sommaire : page absente : {p}" for p in ordre if p not in pages]
erreurs += [f"sommaire : page oubliée : {p}" for p in pages if p not in ordre]
rendu = {p: fabrique.convertir(t, lambda u: u) for p, t in pages.items()}
ancres = {p: {a for _, _, a in titres} for p, (_, titres) in rendu.items()}
liens, vues = 0, set()
for page, texte in pages.items():
    if len(re.findall(r"^# ", sans_code(texte), re.M)) != 1:
        erreurs.append(f"{page} : il faut un seul grand titre")
    for image, adresse in re.findall(r"(!?)\[[^\]]*\]\(([^)]+)\)", sans_code(texte)):
        if "://" in adresse:
            continue
        liens += 1
        chemin, _, ancre = adresse.partition("#")
        cible = (DOC / page).parent / chemin if chemin else DOC / page
        if not cible.is_file():
            erreurs.append(f"{page} : cible absente : {adresse}")
            continue
        nom = cible.resolve().relative_to(DOC).as_posix()
        if image:
            vues.add(nom)
        elif ancre and ancre not in ancres.get(nom, ()):
            erreurs.append(f"{page} : ancre absente : {adresse}")
images = {p.relative_to(DOC).as_posix() for p in (DOC / "images").rglob("*.webp")}
bilan += [f"{len(pages)} pages, {liens} liens et images suivis", f"{len(vues)} images montrées sur {len(images)}"]
inutiles = sorted(images - vues)

# ── Le site, s'il a été fabriqué (il n'est pas dans le dépôt) ─────────────────────────────────────────────
SITE, suivis = DOC / "site", 0
html = {p: p.read_text(encoding="utf-8") for p in SITE.rglob("*.html")}
ids = {p: set(re.findall(r'\bid="([^"]+)"', t)) for p, t in html.items()}
if html and len(html) != len(ordre):
    erreurs.append(f"site : {len(html)} pages au lieu de {len(ordre)}")
for page, texte in html.items():
    for adresse in re.findall(r'(?:href|src)="([^"]+)"', texte):
        if re.match(r"https?:", adresse):
            if not re.search(r'<a href="' + re.escape(adresse), texte):
                erreurs.append(f"site : {page.name} charge une adresse du web : {adresse}")
            continue
        suivis += 1
        chemin, _, ancre = urllib.parse.unquote(adresse).partition("#")
        cible = (page.parent / chemin).resolve() if chemin else page
        if not cible.is_file():
            erreurs.append(f"site : {page.relative_to(SITE)} : cible absente : {adresse}")
        elif ancre and ancre not in ids.get(cible, ()):
            erreurs.append(f"site : {page.relative_to(SITE)} : ancre absente : {adresse}")
bilan.append(f"site : {len(html)} pages, {suivis} liens suivis" if html else "site : pas fabriqué ici, rien à contrôler")

# ── Contenu complet, compté contre ce que dit le programme ───────────────────
noeuds = "\n".join(t for p, t in pages.items() if p.startswith("reference/noeuds-"))
parties = dict(re.findall(r"^## [^\n]*\((\w+)\)\n(.*?)(?=^## |\Z)", noeuds, re.S | re.M))
compter("nœuds", [n["type"] for n in R["noeuds"]], lambda t: t in parties)
nom = lambda x: x if isinstance(x, str) else x["name"]
for genre, cle in (("entrées", "inputs"), ("sorties", "outputs"), ("réglages", "params")):
    compter(genre + " des nœuds", [f"{n['type']}.{nom(x)}" for n in R["noeuds"] for x in n.get(cle, []) if nom(x) != "enabled"],
            lambda c: f"`{c.split('.', 1)[1]}`" in parties.get(c.split(".", 1)[0], ""))
ligne = lambda page: lambda nom: re.search(r"(^\||^#).*(`|\*\*|# )" + re.escape(nom) + r"\b", pages["reference/" + page], re.M)
compter("presets", [p["file"] for p in R["presets"]], ligne("presets.md"))
compter("modèles", [m["file"] for m in R["modeles"]], ligne("modeles.md"))
compter("démos", [d["file"] for d in R["demos"]], ligne("demos.md"))
compter("effets d'image", [e["name"] for e in R["effets"]], ligne("effets-image.md"))
compter("commandes dbg", R["dbg"], lambda n: re.search(r"`dbg\." + re.escape(n) + r"\b", pages["reference/dbg.md"]))
compter("noms bbfx", R["bbfx"], lambda n: re.search(r"`bbfx\." + re.escape(n) + r"\b|^## " + re.escape(n) + "$", pages["reference/api-lua.md"], re.M))
compter("objets 3D", R["objets"], lambda n: n in pages["reference/ressources.md"])

# ── Contre les sources ───────────────────────────────────────────────────────
if SOURCES:
    app = (SOURCES / "src/studio/StudioApp.cpp").read_text(encoding="utf-8", errors="replace")
    libelles = sorted({langue.texte(l) for l in re.findall(r'(?:MenuItem|BeginMenu)\((?:trLabel\()?"([^"#]+)"', app)})
    CACHES = set()                    # libellés écrits dans le code mais jamais montrés
    compter("lignes de menu", [l for l in libelles if l not in CACHES],
            lambda n: f"**{n}**" in pages["reference/menus.md"] or f"## {n}\n" in pages["reference/menus.md"])
    TOUCHES = {"SPACE": "Espace", "DELETE": "Suppr", "ESCAPE": "Échap", "COMMA": "Ctrl+,", "LEFT": "←", "RIGHT": "→", "TAB": "Tab", "HOME": "Début",
               "PLUS": "+", "EQUALS": "+", "KP_PLUS": "+", "MINUS": "-", "KP_MINUS": "-", "KP_1": "1 / 3 / 7", "KP_3": "1 / 3 / 7", "KP_7": "1 / 3 / 7", "UP": "↑", "DOWN": "↓"}
    codes = set()
    for fonction in ("handleShortcut", "panelShortcut", "performanceShortcut", "editShortcut"):
        corps = re.search(r"StudioApp::" + fonction + r"\(.*?\n}\n", app, re.S)[0]
        codes |= {(fonction, c) for c in re.findall(r"SDLK_(\w+)", corps)}
    colonne = [m for m in re.findall(r"^\| ([^|]+) \|", pages["reference/raccourcis.md"], re.M)]
    seul = lambda c: re.compile(r"(?<!\w)" + re.escape(TOUCHES.get(c, c)) + r"(?!\w)")
    compter("touches du programme", sorted(codes - CACHES), lambda f: any(("Ctrl+Maj" in t if f[0] == "panelShortcut" else True) and seul(f[1]).search(t) for t in colonne))
    fichiers = lambda dossier, *suffixes: [f.name for f in (SOURCES / "resources" / dossier).rglob("*") if f.suffix in suffixes]
    compter("fichiers de shaders", fichiers("shaders", ".vert", ".frag", ".geom", ".comp"), lambda n: n in pages["reference/shaders.md"])
    compter("fichiers d'objets", fichiers("models", ".mesh"), lambda n: n in pages["reference/ressources.md"])
    compter("démos du moteur", [f.name for f in (SOURCES / "lua/demos").glob("demo_*.lua")], lambda n: n[:-4] in pages["reference/demos.md"])

    # Chaque libellé en gras et chaque mot en code doit exister dans le programme. Les mots d'explication
    # admis sont dans donnees/hors_programme.txt : une ligne par mot.
    TEXTES = {".cpp", ".h", ".lua", ".json", ".txt", ".cfg", ".material", ".particle", ".frag", ".vert", ".glsl", ".ps1", ".md", ".compositor", ".program",
              ".cmake", ".in", ".bbfx-project", ".bbfx-mapping", ".bbfx-gamepad-mapping"}
    # Le programme, pas ce qui en parle : la documentation ne se prouve pas par elle-même.
    ECARTES = {".git", "build", "docs", "extern", "vcpkg_installed", "__pycache__"}
    arbre = []
    for dossier, sous, fichiers_ici in os.walk(SOURCES):
        sous[:] = [d for d in sous if d not in ECARTES]
        arbre += [pathlib.Path(dossier, f) for f in fichiers_ici if f not in ("README.md", "USAGE.md", "CHANGELOG.md", ".env")]
    code = "\n".join(f.read_text(encoding="utf-8", errors="replace") for f in arbre if f.suffix in TEXTES) + json.dumps(R, ensure_ascii=False)
    noms = {n for f in arbre + list(ICI.iterdir()) for n in (f.name, f.stem, *f.relative_to(f.anchor).parts)}
    sans_numero = lambda m: re.sub(r"\d+", "#", m)
    montres = langue.montres()                  # ce que l'interface dit en français
    egal = lambda t: t.replace("\u00a0", " ").replace("\u202f", " ")
    code = egal(code + "\n" + "\n".join(montres))
    # Un libellé anglais qui a une traduction n'est plus à l'écran : la page doit donner le nom français.
    anglais = {a.rstrip(".: ") for a, f in langue.MOTS["texts"].items() if a != f} - {egal(m).rstrip(".: ") for m in montres}
    mots = {sans_numero(m) for m in re.findall(r"[A-Za-z_]\w*", code)} | {sans_numero(m) for n in noms for m in re.findall(r"[A-Za-z_]\w*", n)}
    admis = set((DOC / "donnees" / "hors_programme.txt").read_text(encoding="utf-8").splitlines())
    gras, termes, inconnus = 0, 0, {}
    for page, texte in pages.items():
        simple = re.sub(r"```.*?```", "", texte, flags=re.S)
        for groupe in re.findall(r"\*\*([^*\n]+)\*\*", simple):
            for libelle in (x.strip().strip("`").rstrip(".: ") for x in groupe.split(" > ")):
                gras += 1
                libelle = egal(libelle)
                if re.match(r"(Ctrl|Maj|Alt)\+", libelle): continue             # une touche
                if libelle in anglais and libelle not in admis: erreurs.append(f"{page} : libellé resté en anglais : {libelle}")
                if libelle and libelle not in code and libelle not in admis and not re.match(r"\d+ \w", libelle): inconnus.setdefault(libelle, page)
        for terme in re.findall(r"`([^`\n]+)`", simple):
            nu = re.sub(r"(?<!\S)-D(?=[A-Z])|<[^>]*>|\([^)]*\)|\[[^\]]*\]|\w*[^\x00-\x7f]+\w*", " ", terme)
            for mot in re.findall(r"[A-Za-z_]\w*", nu):
                termes += 1
                if sans_numero(mot) not in mots and mot not in admis: inconnus.setdefault(mot, page)
    bilan.append(f"libellés en gras : {gras}, mots en code : {termes}, absents du programme : {len(inconnus)}")
    erreurs.extend(f"{page} : absent du programme : {mot}" for mot, page in inconnus.items())

# ── Tableau des modules Lua de l'architecture ────────────────────────────────
if SOURCES:
    fonctions, api = set(R["bbfx"]), (DOC / "donnees" / "api.txt").read_text(encoding="utf-8")
    cites = []
    for module, liste in re.findall(r"^\| `bbfx\.(\w+)` \| ([^|]+) \|$", (SOURCES / "docs" / "architecture.md").read_text(encoding="utf-8"), re.M):
        directes, _, objet = liste.partition(" ; objet rendu : ")
        cites += [(f"{module}.{nom}", f"{module}.{nom}" in fonctions) for nom in re.findall(r"\w+(?=/)|(?<=/)\w+", directes)]
        cites += [(f"{module} : {nom}", re.search(rf"L'objet (rendu )?a : [^.;]*\b{nom}\b", api) is not None) for nom in re.findall(r"\w+(?=/)|(?<=/)\w+", objet)]
    compter("fonctions Lua nommées par l'architecture", cites, lambda nom: nom[1])

# ── Écriture ─────────────────────────────────────────────────────────────────
# Claude Code et Codex se nomment comme programmes dont l'assistant se sert ; jamais comme auteurs.
INTERDITS = re.compile(r"(?<![`/\"])\b(cl" r"aude(?! Code\b|\.ai\b|`)|anth" r"ropic|op" r"us|son" r"net|hai" r"ku|co-autho" r"red|généré a" r"vec|assisté p" r"ar)\b", re.I)
# Le site est fait des pages, relues ici ; leurs `mots en code` y perdent leurs accents graves.
livres = [p for p in DOC.rglob("*") if "site" not in p.relative_to(DOC).parts[:1]
          and p.suffix in (".md", ".txt", ".py", ".lua", ".html", ".css", ".js", ".json", ".ps1", ".ini")]
for f in livres:
    for m in INTERDITS.finditer(f.read_text(encoding="utf-8", errors="replace")):
        erreurs.append(f"{f.relative_to(DOC)} : mot interdit : {m[0]}")
for page, texte in pages.items():
    for m in re.finditer(r"\b(vous|votre|vos)\b", sans_code(texte), re.I):
        erreurs.append(f"{page} : vouvoiement : {texte[max(0, m.start() - 20):m.end() + 20]!r}")
bilan.append(f"{len(livres)} fichiers relus pour les mots interdits")

print("\n".join(bilan))
if inutiles:
    print(f"À noter, images non montrées ({len(inutiles)}) :", ", ".join(i.removeprefix('images/') for i in inutiles))
print(f"\n{len(erreurs)} erreur(s)")
print("\n".join(erreurs[:300]))
sys.exit(1 if erreurs else 0)
