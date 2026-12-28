"""site.py — fabrique le site hors ligne (dossier site/) et le PDF à partir des pages Markdown.

Usage : python site.py [--sans-pdf]
L'ordre des pages vient de sommaire.txt. L'habillage est dans outils/modele/. Aucune bibliothèque à installer ;
le PDF demande Chrome ou Edge.
"""
import html
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import time

DOC = pathlib.Path(__file__).resolve().parent.parent
MODELE = DOC / "outils" / "modele"
SITE = DOC / "site"
VERSION = "3.6.2"
AUTEUR = "Sébastien JULLIEN"
PDF = DOC / f"BBFx-{VERSION}-documentation.pdf"


# ── Lecture ──────────────────────────────────────────────────────────────────

def sommaire():
    """[(partie, [page, …]), …]"""
    parties = []
    for ligne in (DOC / "sommaire.txt").read_text(encoding="utf-8").splitlines():
        ligne = ligne.strip()
        if ligne.startswith("["):
            parties.append((ligne[1:-1], []))
        elif ligne and not ligne.startswith("#"):
            parties[-1][1].append(ligne)
    return parties


def ancre(titre):
    return re.sub(r"[^\w\- ]", "", titre.lower()).strip().replace(" ", "-")


def ancres(titres):
    """Les ancres d'une page, dans l'ordre ; un titre répété reçoit -1, -2…"""
    vues, sortie = {}, []
    for t in titres:
        a = ancre(t)
        n = vues.get(a, 0)
        vues[a] = n + 1
        sortie.append(f"{a}-{n}" if n else a)
    return sortie


# ── Markdown ─────────────────────────────────────────────────────────────────

MOTS = {
    "lua": "and break do else elseif end false for function if in local nil not or repeat return then true until while",
    "cpp": "auto bool class const explicit float if else new nullptr override private public return std void int",
    "glsl": "in out uniform void vec2 vec3 vec4 float int if else for return",
    "json": "true false null",
}
COMMENTAIRES = {"lua": r"--[^\n]*", "cpp": r"//[^\n]*", "glsl": r"//[^\n]*|\#version[^\n]*", "powershell": r"\#[^\n]*"}


def colorer(code, langue):
    if langue not in MOTS and langue not in COMMENTAIRES:
        return html.escape(code)
    motifs = [("c", COMMENTAIRES.get(langue)), ("s", r"\"[^\"\n]*\""), ("n", r"\b\d+(?:\.\d+)?f?\b"),
              ("k", r"\b(?:" + "|".join(MOTS[langue].split()) + r")\b" if langue in MOTS else None)]
    motif = re.compile("|".join(f"(?P<{n}>{m})" for n, m in motifs if m))
    sortie, fin = [], 0
    for m in motif.finditer(code):
        sortie += [html.escape(code[fin:m.start()]), f'<i class="{m.lastgroup}">{html.escape(m[0])}</i>']
        fin = m.end()
    return "".join(sortie) + html.escape(code[fin:])


def en_ligne(texte, lien):
    """Gras, italique, code, liens et images d'une ligne. `lien` transforme une adresse."""
    garde = []

    def garder(balise):
        garde.append(balise)
        return f"\0{len(garde) - 1}\0"

    texte = re.sub(r"`([^`]+)`", lambda m: garder(f"<code>{html.escape(m[1])}</code>"), texte.replace("\\|", "|"))
    texte = html.escape(texte, quote=False).replace("&lt;br&gt;", "<br>")
    texte = re.sub(r"!\[([^\]]*)\]\(([^)]+)\)",
                   lambda m: garder(f'<img src="{lien(m[2])}" alt="{html.escape(m[1])}" loading="lazy">'), texte)
    texte = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", lambda m: garder(f'<a href="{html.escape(lien(m[2]))}">') + m[1] + "</a>", texte)
    texte = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", texte)
    texte = re.sub(r"(?<![\w*])\*([^*\n]+)\*(?!\w)", r"<em>\1</em>", texte)
    # Espace insécable devant « : ; ? ! » et dans les guillemets : aucun signe seul en début de ligne.
    texte = re.sub(r" (?=[:;?!»])", "\u00a0", texte).replace("« ", "«\u00a0")
    while "\0" in texte:
        texte = re.sub(r"\0(\d+)\0", lambda m: garde[int(m[1])], texte)
    return texte


def cellules(ligne):
    return [c.strip() for c in re.split(r"(?<!\\)\|", ligne.strip().removeprefix("|").removesuffix("|"))]


def convertir(texte, lien, prefixe=""):
    """Rend (html, titres) ; titres = [(niveau, texte, ancre), …]."""
    lignes = texte.split("\n")
    sans_code, dedans = [], False
    for l in lignes:
        dedans ^= l.startswith("```")
        sans_code.append("" if dedans else l)
    bruts = [m for m in (re.match(r"(#+) (.+)", l) for l in sans_code) if m]
    toutes = iter(ancres([m[2] for m in bruts]))
    sortie, titres, i = [], [], 0
    f = lambda t: en_ligne(t, lien)
    while i < len(lignes):
        l = lignes[i]
        if not l.strip():
            i += 1
        elif l.startswith("```"):
            fin = next(j for j in range(i + 1, len(lignes)) if lignes[j].startswith("```"))
            langue = l[3:].strip()
            sortie.append(f'<pre data-langue="{langue}"><code>{colorer(chr(10).join(lignes[i + 1:fin]), langue)}</code></pre>')
            i = fin + 1
        elif m := re.match(r"(#+) (.+)", l):
            niveau, a = len(m[1]), next(toutes)
            titres.append((niveau, re.sub(r"[`*]", "", m[2]), a))
            sortie.append(f'<h{niveau} id="{prefixe}{a}">{f(m[2])}'
                          + (f'<a class="ancre" href="#{prefixe}{a}" aria-label="Lien vers cette partie">#</a>' if niveau > 1 else "") + f"</h{niveau}>")
            i += 1
        elif l.startswith("|"):
            rangs = []
            while i < len(lignes) and lignes[i].startswith("|"):
                rangs.append(cellules(lignes[i]))
                i += 1
            tete, corps = rangs[0], rangs[2:]
            classe = ' class="vignettes"' if corps and corps[0][0].startswith("![") else ""
            sortie.append(f'<div class="tableau"><table{classe}><thead><tr>' + "".join(f"<th>{f(c)}</th>" for c in tete) + "</tr></thead><tbody>"
                          + "".join("<tr>" + "".join(f"<td>{f(c)}</td>" for c in r) + "</tr>" for r in corps) + "</tbody></table></div>")
        elif l.startswith("> "):
            bloc = []
            while i < len(lignes) and lignes[i].startswith(">"):
                bloc.append(lignes[i].lstrip("> "))
                i += 1
            sortie.append(f'<aside>{f(" ".join(bloc))}</aside>')
        elif re.match(r"(- |\d+\. )", l):
            numero = re.match(r"(\d+)\. ", l)
            motif, points = r"\d+\. " if numero else "- ", []
            while i < len(lignes) and re.match(motif, lignes[i]):
                points.append(f(re.sub("^" + motif, "", lignes[i])))
                i += 1
            debut = f' start="{numero[1]}"' if numero and numero[1] != "1" else ""
            genre = "ol" if numero else "ul"
            sortie.append(f"<{genre}{debut}>" + "".join(f"<li>{p}</li>" for p in points) + f"</{genre}>")
        elif m := re.fullmatch(r"!\[([^\]]*)\]\(([^)]+)\)", l.strip()):
            legende = lignes[i + 1].strip() if i + 1 < len(lignes) else ""
            avec = re.fullmatch(r"\*(.+)\*", legende)
            sortie.append(f'<figure>{f(l.strip())}' + (f"<figcaption>{f(avec[1])}</figcaption>" if avec else "") + "</figure>")
            i += 2 if avec else 1
        else:
            bloc = []
            while i < len(lignes) and lignes[i].strip() and not re.match(r"(#+ |```|\||> |- |\d+\. |!\[)", lignes[i]):
                bloc.append(lignes[i])
                i += 1
            if not bloc:                       # une image suivie de texte sur la même ligne
                bloc, i = [l], i + 1
            sortie.append(f"<p>{f(' '.join(bloc))}</p>")
    return "\n".join(sortie), titres


# ── Site ─────────────────────────────────────────────────────────────────────

def morceaux(corps, titres):
    """Texte brut de chaque partie d'une page, pour la recherche : [(titre, ancre, texte), …]"""
    blocs = re.split(r"<h[1-6] id=\"[^\"]*\">.*?</h[1-6]>", corps, flags=re.S)[1:]
    propre = lambda t: re.sub(r"\s+", " ", html.unescape(re.sub(r"<[^>]+>", " ", t))).strip()
    return [(t, a if n > 1 else "", propre(b)) for (n, t, a), b in zip(titres, blocs)]


def navigation(parties, titres, page, racine):
    s = []
    for partie, pages in parties:
        if partie == "Accueil":
            continue
        ouvert = " open" if page in pages or page == "index.md" else ""
        s.append(f"<details{ouvert}><summary>{html.escape(partie)}</summary><ul>")
        for p in pages:
            ici = ' aria-current="page"' if p == page else ""
            s.append(f'<li><a href="{racine}{p[:-3]}.html"{ici}>{html.escape(titres[p])}</a></li>')
        s.append("</ul></details>")
    return "".join(s)


def site(parties):
    if SITE.exists():
        shutil.rmtree(SITE)
    SITE.mkdir()
    shutil.copytree(DOC / "images", SITE / "images")
    for nom in ("style.css", "page.js", "icone.png"):
        shutil.copy(MODELE / nom, SITE / nom)
    gabarit = (MODELE / "page.html").read_text(encoding="utf-8")
    ordre = [(partie, p) for partie, pages in parties for p in pages]
    textes = {p: (DOC / p).read_text(encoding="utf-8") for _, p in ordre}
    titres = {p: re.sub(r"[`*]", "", t.split("\n", 1)[0].lstrip("# ")) for p, t in textes.items()}
    recherche = []
    for rang, (partie, p) in enumerate(ordre):
        racine = "../" * p.count("/")
        lien = lambda u: u if "://" in u else re.sub(r"\.md(?=#|$)", ".html", u)
        corps, plan = convertir(textes[p], lien)
        for titre, a, texte in morceaux(corps, plan):
            recherche.append([p[:-3] + ".html" + (f"#{a}" if a else ""), titres[p], titre if a else "", partie, texte])
        voisins = ""
        for pas, nom, classe in ((-1, "Page précédente", "avant"), (1, "Page suivante", "apres")):
            if 0 <= rang + pas < len(ordre):
                autre = ordre[rang + pas][1]
                voisins += f'<a class="{classe}" href="{racine}{autre[:-3]}.html"><small>{nom}</small>{html.escape(titres[autre])}</a>'
        parties_page = [(n, t, a) for n, t, a in plan if n in (2, 3)]
        if len(parties_page) > 40:
            parties_page = [x for x in parties_page if x[0] == 2]
        plan_page = "".join(f'<li class="n{n}"><a href="#{a}">{html.escape(t)}</a></li>' for n, t, a in parties_page)
        valeurs = {"titre": html.escape(titres[p]), "racine": racine, "version": VERSION, "auteur": AUTEUR, "partie": html.escape(partie),
                   "navigation": navigation(parties, titres, p, racine), "corps": corps, "voisins": voisins,
                   "plan": f"<h2>Dans cette page</h2><ul>{plan_page}</ul>" if len(parties_page) > 1 else ""}
        sortie = SITE / (p[:-3] + ".html")
        sortie.parent.mkdir(parents=True, exist_ok=True)
        sortie.write_text(re.sub(r"\{\{(\w+)\}\}", lambda m: valeurs[m[1]], gabarit), encoding="utf-8", newline="\n")
    (SITE / "recherche.js").write_text("window.RECHERCHE=" + json.dumps(recherche, ensure_ascii=False, separators=(",", ":")) + ";\n",
                                       encoding="utf-8", newline="\n")
    print(len(ordre), "pages,", len(recherche), "parties dans la recherche")


# ── PDF ──────────────────────────────────────────────────────────────────────

def livre(parties, numeros):
    """Une seule page HTML avec tout le contenu, dans l'ordre, pour l'impression. `numeros` : page de chaque chapitre."""
    ids = {p: re.sub(r"\W", "-", p[:-3]) for _, pages in parties for p in pages}
    corps, table = [], []
    for partie, pages in parties:
        if partie != "Accueil":
            table.append(f"<h2>{html.escape(partie)}</h2><ul>")
        for p in pages:
            def lien(u, page=p):
                if "://" in u:
                    return u
                chemin, _, a = u.partition("#")
                cible = os.path.normpath(os.path.join(os.path.dirname(page), chemin)).replace("\\", "/") if chemin else page
                if cible.endswith(".md"):
                    return "#" + ids[cible] + (f"--{a}" if a else "")
                return (DOC / cible).as_uri()
            rendu, titres = convertir((DOC / p).read_text(encoding="utf-8"), lien, ids[p] + "--")
            corps.append(f'<section id="{ids[p]}">{rendu}</section>'.replace(' loading="lazy"', ""))
            if partie != "Accueil":
                table.append(f'<li><a href="#{ids[p]}">{html.escape(titres[0][1])}</a><i>{numeros.get(ids[p], "")}</i></li>')
        if partie != "Accueil":
            table.append("</ul>")
    style = (MODELE / "style.css").read_text(encoding="utf-8") + (MODELE / "livre.css").read_text(encoding="utf-8")
    couverture = (f'<header class="couverture"><img src="{(MODELE / "icone.png").as_uri()}" alt=""><h1>BBFx</h1><p>Documentation</p>'
                  f"<p>Version {VERSION}</p><p>{AUTEUR}</p></header>")
    return (f'<!doctype html><html lang="fr" data-theme="clair"><head><meta charset="utf-8"><title>BBFx {VERSION} : documentation</title>'
            f"<meta name=\"author\" content=\"{AUTEUR}\"><style>{style}</style></head><body class=\"livre\">{couverture}"
            f'<nav class="table"><h1>Sommaire</h1>{"".join(table)}</nav><main>{"".join(corps)}</main>'
            f'<script>{(MODELE / "livre.js").read_text(encoding="utf-8")}</script></body></html>')


def imprimer(navigateur, page, sortie, dossier):
    """Lance le navigateur sans fenêtre. Il ne se ferme pas toujours seul : on l'arrête dès que le fichier est complet."""
    sortie.unlink(missing_ok=True)
    programme = subprocess.Popen([str(navigateur), "--headless=new", "--disable-gpu", "--no-first-run", "--disable-background-networking",
                                  f"--user-data-dir={dossier}/profil_{time.monotonic_ns()}", "--no-pdf-header-footer", "--generate-pdf-document-outline",
                                  f"--print-to-pdf={sortie}", page.as_uri()], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    fin = time.monotonic() + 180
    while time.monotonic() < fin:
        time.sleep(0.5)
        if sortie.exists() and sortie.stat().st_size and b"%%EOF" in sortie.read_bytes()[-32:]:
            break
    else:
        sys.exit("PDF : le navigateur n'a pas fini en trois minutes")
    if os.name == "nt":            # lui et les programmes qu'il a lancés, désignés par son numéro
        subprocess.run(["taskkill", "/PID", str(programme.pid), "/T", "/F"], capture_output=True)
    else:
        programme.terminate()


def numeros_de_page(fichier):
    """Page de chaque chapitre, lue dans les destinations nommées du PDF."""
    octets = fichier.read_bytes()
    objets = {int(m[1]): m[2] for m in re.finditer(rb"(?<!\d)(\d+) 0 obj\b(.*?)endobj", octets, re.S)}
    racine = next(o for o in objets.values() if b"/Type /Pages" in o and b"/Parent" not in o)
    pages = []

    def parcourir(noeud):
        for n in re.findall(rb"(\d+) 0 R", re.search(rb"/Kids\s*\[(.*?)\]", noeud, re.S)[1]):
            (parcourir(objets[int(n)]) if b"/Type /Pages" in objets[int(n)] else pages.append(int(n)))

    parcourir(racine)
    return {m[1].decode("ascii", "ignore"): pages.index(int(m[2])) + 1
            for m in re.finditer(rb"/([\w#.-]+)\s*\[\s*(\d+) 0 R\s*/XYZ", octets) if int(m[2]) in pages}


def pdf(parties):
    programmes = [pathlib.Path(os.environ.get(v, "")) / c for v in ("ProgramFiles", "ProgramFiles(x86)", "LOCALAPPDATA")
                  for c in ("Google/Chrome/Application/chrome.exe", "Microsoft/Edge/Application/msedge.exe")]
    navigateur = next((p for p in programmes if p.exists()), None)
    if not navigateur:
        print("PDF non fabriqué : ni Chrome ni Edge")
        return
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as dossier:
        page = pathlib.Path(dossier) / "livre.html"
        page.write_text(livre(parties, {}), encoding="utf-8")
        imprimer(navigateur, page, PDF, dossier)
        numeros = numeros_de_page(PDF)
        page.write_text(livre(parties, numeros), encoding="utf-8")      # second passage : les numéros du sommaire
        imprimer(navigateur, page, PDF, dossier)
        if numeros_de_page(PDF) != numeros:
            sys.exit("PDF : les numéros du sommaire ont bougé entre les deux passages")
    print(PDF.name, round(PDF.stat().st_size / 1e6, 1), "Mo,", len(numeros), "destinations")


if __name__ == "__main__":
    parties = sommaire()
    site(parties)
    if "--sans-pdf" not in sys.argv:
        pdf(parties)
