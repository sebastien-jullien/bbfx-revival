"""images.py — recadre et allège les captures pour la documentation.

Usage : python images.py --catalogue <docs/catalogue/images> : reprend les images que le catalogue a faites des shows, des scènes, des effets, des matières
physiques et des objets neufs.

Usage : python images.py <dossier des captures brutes> [début de nom…]
Avec des débuts de nom (tuto_, objets/…), seules ces images sont refaites.
Le dossier contient scenes/, panneaux/, v_presets/, v_templates/, v_demos/, v_effets/, v_shaders/, v_objets/, v_particules/, v_matieres/ et v_ciels/, tels que les
scripts captures_scenes.lua, captures_gestes.lua, captures_panneaux.lua, vignettes.lua et vignettes_effets.lua les remplissent.
Les images vont dans docs/documentation/images/ au format WebP. Demande ffmpeg.
"""
import pathlib
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

BRUT = pathlib.Path(sys.argv[1] if sys.argv[1] != "--catalogue" else ".")
SORTIE = pathlib.Path(__file__).resolve().parent.parent / "images"

# Le dossier d'essai affiché dans la fenêtre d'export est masqué.
# Zones de la fenêtre de 1600 x 1000 : largeur:hauteur:x:y
GRAPHE, VUE, BAS = "490:682:792:20", "604:682:192:20", "1090:278:192:700"
INSP = "320:%d:1280:20"
SCENES = {
    "interface_complete": None, "menu_file": "420:322:0:0", "menu_file_modeles": "500:450:0:0", "menu_file_demos": "520:345:0:0",
    "menu_edit": "420:90:0:0", "menu_view": "420:390:0:0", "menu_connect": "480:220:120:0", "menu_stage": "480:140:200:0",
    "menu_plugins": "480:160:260:0", "menu_help": "480:90:320:0",
    "graphe_creer_scene": "400:588:930:410", "graphe_recherche": "490:702:792:0", "graphe_groupe_commentaire": GRAPHE,
    "graphe_menu_noeud": "480:300:900:120",
    "inspector_objet": INSP % 582, "inspector_particules": INSP % 518, "inspector_calcul": INSP % 262, "inspector_shader": INSP % 326,
    "inspector_camera": INSP % 514, "inspector_script": INSP % 352, "inspector_lampe": INSP % 330, "inspector_effet": INSP % 238, "inspector_echelle": INSP % 342,
    "viewport_deplacer": VUE, "viewport_tourner": VUE, "viewport_taille": VUE, "viewport_menu_objet": VUE, "viewport_menu_vide": VUE,
    "timeline_complete": BAS, "timeline_menu_accord": "1090:300:192:700", "timeline_menu_cle": BAS, "timeline_edit_cle": "1090:300:192:700", "timeline_menu_piste": "1090:300:192:700", "timeline_prise": "1090:238:192:700",
    "performance": None, "performance_menu_pad": "340:640:1260:0", "performance_menu_fader": "340:640:1260:0", "performance_fondu": None, "inspector_menu": "320:330:1280:20", "p_material_editor": "1090:640:192:20", "p_gamepad": "720:600:60:60", "p_learn_manette": "900:360:60:60", "dev_plugin": "720:480:60:60", "dev_elements": "340:706:60:60",
    "p_output_manager": "720:480:440:260", "p_surface_editor": "820:560:390:220", "p_master_view": "420:320:60:60",
    "p_midi_activity": "620:420:490:290", "p_midi_mapping": "680:420:460:290", "p_learn_panel": "900:490:60:60", "p_effect_rack": "480:544:560:220",
    "p_osc_browser": "560:240:520:310", "p_set_editor_segment": "620:460:490:270", "p_set_editor_lecture": "620:460:490:270",
    "p_compositor_stack": "420:280:590:290", "p_undo_history": "360:240:620:290", "p_scene_hierarchy": "340:260:630:260", "p_shader_gallery": "470:340:565:330",
    "p_assistant": None, "p_settings_assistant": None,
    "p_plugin_manager": "720:480:60:60", "p_console": "760:420:420:290",
    "asset_browser": BAS, "asset_browser_2": BAS, "asset_browser_3": BAS,
    "dialogue_non_enregistre": "440:120:580:440", "dialogue_export": "522:448:539:275,drawbox=x=11:y=368:w=337:h=17:color=0x363636:t=fill", "palette_commandes": "680:420:460:150",
    "tuto_tour": "1090:958:192:20", "tuto_son": "1408:682:192:20", "tuto_shader_midi": "1090:958:192:20", "tuto_video": "1408:682:192:20", "tuto_particules": "1408:682:192:20", "tuto_effet": "1408:682:192:20", "tuto_matiere": "604:560:192:20",
    "tuto_camera_editeur": VUE, "tuto_camera_scene": VUE,
    "premier_1_vide": None, "premier_2_recherche": "860:980:740:0", "premier_3_lampe": None, "premier_4_objet": None, "premier_5_ajouter_effet": INSP % 720,
    "premier_6_bosses": VUE, "premier_7_kaleidoscope": VUE, "premier_8_performance": None,
    # Pages écrites pour la 3.6.1 (captures_neuves.lua et premier_show.lua)
    "galerie_shows": None, "galerie_effets": None, "galerie_musique": None, "visite_guidee": "380:248:1198:704",
    "scenes_graphe": GRAPHE, "partition": BAS, "inspector_sequenceur": INSP % 850, "inspector_plan": INSP % 960,
    "premier_show_musique": None, "premier_show_partition": BAS, "premier_show_performance": None, "premier_show_video": None,
    "p_music": "400:560:600:220", "p_look": "400:620:600:190", "p_network": "560:420:520:190", "p_performance_meter": "560:620:520:190", "dialogue_code": "534:201:531:399",
    # La lumière de scène (captures_neuves.lua)
    "appareils_premier": "1408:682:192:20", "appareils_bibliotheque": "643:475:478:262", "appareils_etats": "868:350:366:178,crop=868:350:0:0",
}
# Vues de la scène seule : réduites, sans découpe.
SEULES = ("rampe", "sol_miroir", "essaim", "galaxie", "titre", "rubans", "sculpture", "deforme", "mon_essaim", "ma_grotte", "mes_lyres",
         "tunnel", "tunnel_dalles", "monde", "fluide", "fluide_mot", "nuage", "nuage_film", "formes", "formes_film", "volume", "volume_piece", "silhouette",
         "appareils_pont", "appareils_film")
PANNEAUX = {"00_accueil": ("interface_origine", None), "p_settings": ("p_settings", "920:566:340:216"), "p_shortcuts": ("p_shortcuts", "616:994:492:3"),
            "p_about": ("p_about", "345:142:627:429"), "p_community_browser": ("p_community_browser", "1100:620:60:60"),
            "p_plugin_errors": ("p_plugin_errors", "680:400:60:60")}


def cadres(dossier):
    """La place des fenêtres, telle que les scripts l'ont notée : la dernière prise l'emporte."""
    notes = BRUT / dossier / "cadres.txt"
    places = {}
    for ligne in notes.read_text(encoding="utf-8").splitlines() if notes.exists() else []:
        nom, x, y, w, h = ligne.split(" ")
        x, y = max(0, int(x)), max(0, int(y))
        if int(w) > 0:
            places[nom] = f"{min(int(w), 1600 - x)}:{min(int(h), 1000 - y)}:{x}:{y}"
    return places


def suivie(nom, zone):
    """La place notée remplace la découpe écrite ici ; ce qui suit la découpe (un chemin masqué) reste."""
    if nom not in suivis:
        return zone
    return suivis[nom] + (zone[zone.index(","):] if zone and "," in zone else "")


def convertir(source, cible, filtre, qualite):
    if not source.exists():
        return f"absente : {source}"
    cible.parent.mkdir(parents=True, exist_ok=True)
    commande = ["ffmpeg", "-v", "error", "-y", "-i", str(source)] + (["-vf", filtre] if filtre else [])
    fait = subprocess.run(commande + ["-c:v", "libwebp", "-quality", str(qualite), "-compression_level", "6", str(cible)], capture_output=True, text=True)
    return fait.stderr.strip() if fait.returncode else ""


def matieres(sorte):
    """Noms d'images des matières de cette sorte, lus dans donnees/matieres.txt."""
    lignes = (SORTIE.parent / "donnees" / "matieres.txt").read_text(encoding="utf-8").splitlines()
    return {ligne.split(" | ")[1].replace("/", "_").replace(" ", "_") for ligne in lignes if ligne.startswith(sorte + " | ")}


SHADERS = [l.split(" | ") for l in (SORTIE.parent / "donnees/shaders.txt").read_text(encoding="utf-8").splitlines() if " | " in l and l[0] != "#"]
SORTES = {"matieres": matieres("objet"), "ciels": matieres("ciel"), "shaders": {n for n, genre, _ in SHADERS if genre != "rendu"}}
def autour(image, fond=9, marge=1.25):
    """Découpe en 16/9 autour de l'objet photographié sur fond noir : du plus petit câble à l'estrade, chacun remplit sa vignette."""
    lu = subprocess.run(["ffmpeg", "-v", "error", "-i", str(image), "-vf", "scale=640:360,format=gray", "-f", "rawvideo", "-"], capture_output=True, check=True).stdout
    lignes = [y for y in range(360) if max(lu[y * 640:(y + 1) * 640]) > fond]
    colonnes = [x for x in range(640) if max(lu[x::640]) > fond]
    if not lignes:
        return ""
    haut = min(360, max((lignes[-1] - lignes[0] + 1) * marge, (colonnes[-1] - colonnes[0] + 1) * marge * 9 / 16, 60))
    large = haut * 16 / 9
    x = min(max(0, (colonnes[0] + colonnes[-1] - large) / 2), 640 - large)
    y = min(max(0, (lignes[0] + lignes[-1] - haut) / 2), 360 - haut)
    return f"crop=iw*{large / 640:.4f}:ih*{haut / 360:.4f}:iw*{x / 640:.4f}:ih*{y / 360:.4f},"


travaux = []
suivis = cadres("scenes")
for nom, zone in SCENES.items():
    zone = suivie(nom, zone)
    travaux.append((BRUT / "scenes" / f"{nom}.png", SORTIE / f"{nom}.webp", f"crop={zone}" if zone else None, 90))
for nom in SEULES:
    travaux.append((BRUT / "scenes" / f"{nom}.png", SORTIE / f"{nom}.webp", "scale=960:-2", 88))
suivis = cadres("panneaux")
for nom, (cible, zone) in PANNEAUX.items():
    zone = suivie(nom, zone)
    travaux.append((BRUT / "panneaux" / f"{nom}.png", SORTIE / f"{cible}.webp", f"crop={zone}" if zone else None, 90))
for dossier, cible in (("v_presets", "presets"), ("v_templates", "modeles"), ("v_demos", "demos"), ("v_effets", "effets"), ("v_shaders", "shaders"), ("v_objets", "objets"), ("v_particules", "particules"),
                       ("v_matieres", "matieres"), ("v_ciels", "ciels")):
    for image in sorted((BRUT / dossier).glob("*.png")):
        if cible in SORTES and image.stem not in SORTES[cible]:      # une matière interne n'est pas montrée
            continue
        if cible == "presets" and (SORTIE / "galerie" / f"{image.stem}.webp").exists():      # l'image du catalogue suffit
            continue
        serre = "crop=iw*0.62:ih*0.62," if image.stem in ("mapping_facade", "mapping_stage") else ""      # le point de vue du projecteur laisse de larges bords noirs
        if image.stem.startswith("stage_"):      # du matériel de scène, noir sur fond noir
            serre = autour(image) + "eq=gamma=1.5,"
        travaux.append((image, SORTIE / cible / f"{image.stem}.webp", serre + ("scale=480:-2" if cible in ("modeles", "demos") else "scale=320:-2"), 82))

# Le tour de l'interface : la fenêtre, avec un numéro sur chaque zone.
POLICE = "C\\:/Windows/Fonts/arialbd.ttf"
filtre = []
for n, (x, y) in enumerate([(690, 10), (96, 520), (490, 560), (1040, 560), (1440, 420), (740, 900), (560, 985)], 1):
    filtre.append(f"drawbox=x={x - 17}:y={max(0, y - 17)}:w=34:h=34:color=0xE23B3B:t=fill")
    filtre.append(f"drawtext=fontfile='{POLICE}':text={n}:fontsize=26:fontcolor=white:x={x}-tw/2:y={max(17, y)}-th/2")
travaux.append((BRUT / "scenes" / "interface_complete.png", SORTIE / "interface_numerotee.webp", ",".join(filtre), 90))

# Les trois genres de fond du SkyboxNode, côte à côte.
if all((BRUT / "scenes" / f"ciel_{g}.png").exists() for g in ("color", "gradient", "skybox")):
    entrees = "movie='{}/ciel_%s.png'".format((BRUT / "scenes").as_posix().replace(":", "\\:"))
    filtre = f"scale=-2:360,crop=330:360[a];{entrees % 'gradient'},scale=-2:360,crop=330:360[b];{entrees % 'skybox'},scale=-2:360,crop=330:360[c];[a][b][c]hstack=3"
    travaux.append((BRUT / "scenes" / "ciel_color.png", SORTIE / "ciels.webp", filtre, 90))

# La même scène sous quatre ambiances, deux par ligne.
if all((BRUT / "scenes" / f"ambiance_{m}.png").exists() for m in ("neutre", "or_noir", "neon", "pellicule")):
    entrees = "movie='{}/ambiance_%s.png'".format((BRUT / "scenes").as_posix().replace(":", "\\:"))
    taille = "scale=480:-2"
    filtre = (f"{taille}[a];{entrees % 'or_noir'},{taille}[b];{entrees % 'neon'},{taille}[c];{entrees % 'pellicule'},{taille}[d];"
              "[a][b]hstack[h];[c][d]hstack[g];[h][g]vstack")
    travaux.append((BRUT / "scenes" / "ambiance_neutre.png", SORTIE / "ambiances.webp", filtre, 90))

# Les six mondes sans fin, trois par ligne.
MONDES = ("arches", "stairs", "canyon", "caves", "towers", "dunes")
if all((BRUT / "scenes" / f"monde_{m}.png").exists() for m in MONDES):
    entrees = "movie='{}/monde_%s.png'".format((BRUT / "scenes").as_posix().replace(":", "\\:"))
    taille = "scale=320:-2"
    filtre = (f"{taille}[a];" + "".join(f"{entrees % m},{taille}[{c}];" for m, c in zip(MONDES[1:], "bcdef"))
              + "[a][b][c]hstack=3[h];[d][e][f]hstack=3[g];[h][g]vstack")
    travaux.append((BRUT / "scenes" / "monde_arches.png", SORTIE / "mondes.webp", filtre, 90))



def planche(cible, noms, colonnes, coupe, largeur, legendes, qualite=88):
    """Plusieurs photos de la scène en une seule image, chacune avec son nom écrit dessous."""
    if not all((BRUT / "scenes" / f"{n}.png").exists() for n in noms):
        return
    dossier = (BRUT / "scenes").as_posix().replace(":", "\\:")
    morceaux = []
    for i, (nom, legende) in enumerate(zip(noms, legendes)):
        debut = "" if i == 0 else f"movie='{dossier}/{nom}.png',"
        mot = f"pad=iw:ih+32:0:0:0x101010,drawtext=fontfile='{POLICE}':text='{legende}':fontsize=17:fontcolor=white:x=(w-tw)/2:y=h-26:y_align=font"
        morceaux.append(f"{debut}{coupe},scale={largeur}:-2,{mot},format=yuv420p[p{i}]")
    rangs = [range(i, min(i + colonnes, len(noms))) for i in range(0, len(noms), colonnes)]
    morceaux += ["".join(f"[p{i}]" for i in rang) + f"hstack={len(rang)}[r{n}]" for n, rang in enumerate(rangs)]
    filtre = ";".join(morceaux) + (";" + "".join(f"[r{n}]" for n in range(len(rangs))) + f"vstack={len(rangs)}" if len(rangs) > 1 else "")
    travaux.append((BRUT / "scenes" / f"{noms[0]}.png", SORTIE / f"{cible}.webp", filtre.removesuffix("[r0]") if len(rangs) == 1 else filtre, qualite))


# La lumière de scène : la brume, les sortes d'appareils, les dispositions et les motifs.
planche("appareils_brume", [f"appareils_brume_{i}" for i in range(1, 4)], 3, "crop=ih*0.62:ih", 320, ("Poussière 0", "Poussière 1", "Poussière 3"))
planche("appareils_sortes", [f"appareils_sorte_{i:02d}" for i in range(1, 11)], 5, "crop=ih:ih", 256,
        ("Lyre beam", "Lyre spot", "Lyre wash", "PAR à LED", "Découpe", "Barre de 18 faisceaux", "Tubes à pixels", "Blinder", "Stroboscope", "Panneaux ELIDY Wall"))
planche("appareils_dispositions", [f"appareils_rang_{i}" for i in range(1, 9)], 4, "crop=iw*0.7:ih", 320,
        ("Ligne", "Cercle", "Grille", "Éventail", "Arche", "Mur", "Colonne", "Cercle, vers le centre"))
planche("appareils_motifs", [f"appareils_motif_{i}" for i in range(1, 5)], 2, "crop=iw*0.8:ih", 480, ("Vague", "Gouttes", "Feu", "Dessin animé"))

if sys.argv[1] == "--catalogue":
    # Un film du catalogue est une planche de 5 images sur 5 ; « clé case » choisit la case, comptée à partir de 0. La case 12 est celle du milieu.
    CASES = dict(l.split(" | ") for l in (SORTIE.parent / "donnees/cases_galerie.txt").read_text(encoding="utf-8").splitlines() if " | " in l and l[0] != "#")
    travaux = []
    for image in sorted(pathlib.Path(sys.argv[2]).glob("*.jpg")):
        genre, cle = image.stem.split("_", 1)
        if genre in ("show", "scene", "effect"):
            case = int(CASES.get(cle, 12))
            travaux.append((image, SORTIE / "galerie" / f"{cle}.webp", f"crop=iw/5:ih/5:{case % 5}*iw/5:{case // 5}*ih/5", 86))
        elif genre == "matter":
            travaux.append((image, SORTIE / "matieres" / f"{cle}.webp", None, 86))
        elif genre == "model" and not (SORTIE / "objets" / f"{cle}.webp").exists():
            travaux.append((image, SORTIE / "objets" / f"{cle}.webp", None, 86))
    sys.argv = sys.argv[:1] + ["", *sys.argv[3:]]

voulus = tuple(sys.argv[2:])
if voulus:
    travaux = [t for t in travaux if t[1].relative_to(SORTIE).as_posix().startswith(voulus)]

with ThreadPoolExecutor(6) as groupe:
    erreurs = [e for e in groupe.map(lambda t: convertir(*t), travaux) if e]
print(len(travaux), "images,", len(erreurs), "erreurs,", sum(f.stat().st_size for f in SORTIE.rglob("*.webp")) // 1024, "Ko")
print("\n".join(erreurs[:20]))
