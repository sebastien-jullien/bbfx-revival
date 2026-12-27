"""registre.py — dit comment chaque section de la documentation a été vérifiée, et l'écrit dans _constats.md.

Usage : python registre.py <journal de relecture.lua>
Sources : les lignes « page | section | affirmation » du journal, et donnees/relecture.txt (« page | section | moyen | détail »,
où la section « * » vaut pour toute la page). S'arrête s'il reste une section sans preuve, ou une preuve sans section.
"""
import collections
import pathlib
import re
import sys

DOC = pathlib.Path(__file__).resolve().parent.parent
MOYENS = ("rejoué", "pas à pas", "gestes", "essais livrés", "exécuté", "comparé", "vu", "lu", "non vérifié")

reussis, rates = collections.Counter(), collections.Counter()
for ligne in open(sys.argv[1], encoding="utf-8", errors="replace"):
    m = re.match(r"\s*(PASS|FAIL): ([^|]+) \| ([^|]+) \| ", ligne)
    if m: (reussis if m[1] == "PASS" else rates)[(m[2].strip(), m[3].strip())] += 1

preuves = collections.defaultdict(list)
for ligne in (DOC / "donnees" / "relecture.txt").read_text(encoding="utf-8").splitlines():
    if not ligne.strip() or ligne.startswith("#"): continue
    page, section, moyen, detail = (x.strip() for x in ligne.split("|", 3))
    if moyen not in MOYENS: sys.exit(f"moyen inconnu : {ligne}")
    preuves[(page, section)].append((moyen, detail))

ESSAYE, REGARDE = ("rejoué", "pas à pas", "gestes", "essais livrés", "exécuté"), ("comparé", "vu")
ecrire = lambda moyens: " ; ".join(f"**{m}** : {d}" if d else f"**{m}**" for m, d in moyens)

pages = [l.strip()[:-3] for l in (DOC / "sommaire.txt").read_text(encoding="utf-8").splitlines() if l.strip().endswith(".md")]
fautes, servies, lignes, total = [], set(), [], collections.Counter()
for page in pages:
    texte = re.sub(r"```.*?```", "", (DOC / (page + ".md")).read_text(encoding="utf-8"), flags=re.S)
    titres = re.findall(r"^(#{2,3}) (.+?)(?: \{#.*\})?$", texte, re.M)
    # Ce qui précède la première partie compte aussi, sous le titre de la page, dès qu'il explique quelque chose.
    debut = re.split(r"^## ", texte, maxsplit=1, flags=re.M)[0]
    if re.search(r"^(\d+\.|\||- |!\[)", debut, re.M): titres.insert(0, ("##", re.search(r"^# (.+)$", texte, re.M)[1]))
    connues = {t for _, t in titres}
    # Les sous-parties comptent avec la partie qui les contient.
    parties, courante = [], None
    for niveau, titre in titres:
        if niveau == "##" or courante is None: courante = [titre]; parties.append(courante)
        else: courante.append(titre)
    commun, tableau = preuves.get((page, "*"), []), []
    if commun: servies.add((page, "*"))
    for groupe in parties:
        moyens = []
        n = sum(reussis[(page, t)] for t in groupe); r = sum(rates[(page, t)] for t in groupe)
        if n: moyens.append(("rejoué", f"{n} vérification{'s' if n > 1 else ''}"))
        if r: fautes.append(f"{page} | {groupe[0]} : {r} en échec")
        for cle in [(page, t) for t in groupe]:
            if cle in preuves: moyens += preuves[cle]; servies.add(cle)
        noms = {m for m, _ in moyens + commun}
        if not noms: fautes.append(f"{page} | {groupe[0]} : aucune preuve"); continue
        total["essayées" if noms & set(ESSAYE) else "comparées" if noms & set(REGARDE) else "lues" if "lu" in noms else "non vérifiées"] += 1
        if moyens: tableau.append(f"| {groupe[0]} | {ecrire(moyens)} |".replace("\\|", "/"))
    fautes += [f"{p} | {s} : section du journal absente de la page" for p, s in reussis if p == page and s not in connues]
    lignes += ["", f"### {page}.md", ""]
    reste = len(parties) - len(tableau)
    if commun: lignes += [("Toute la page" if reste else "En plus, pour toute la page") + f" : {ecrire(commun)}.", ""]
    if tableau: lignes += ["| Section | Comment |", "|---|---|"] + tableau
fautes += [f"{p} | {s} : preuve sans section" for p, s in preuves if (p, s) not in servies]
if fautes: sys.exit("\n".join(fautes))

n = sum(total.values())
resume = (f"**{n} sections dans {len(pages)} pages** : {total['essayées']} essayées dans le programme, {total['comparées']} comparées à ce qu'il dit ou regardées à l'écran, "
          f"{total['lues']} vérifiées dans le code seulement, {total['non vérifiées']} non vérifiée{'s' if total['non vérifiées'] > 1 else ''}. {sum(reussis.values())} vérifications rejouées par `relecture.lua`, aucune en échec.")
fichier = DOC / "_constats.md"; texte = fichier.read_text(encoding="utf-8")
texte, n = re.subn(r"(<!-- registre -->\n).*?(<!-- fin du registre -->)", lambda m: m[1] + resume + "\n" + "\n".join(lignes) + "\n\n" + m[2], texte, flags=re.S)
if n != 1: sys.exit("_constats.md : repères « registre » absents")
fichier.write_text(texte, encoding="utf-8", newline="\n")
print(resume)
