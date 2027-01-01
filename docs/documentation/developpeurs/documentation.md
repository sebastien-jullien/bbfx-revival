# Refaire cette documentation

Les références et les images sont fabriquées à partir du programme lui-même. À chaque version, change le numéro dans `outils/site.py` (`VERSION`) et dans la page d'accueil `index.md`, puis relance les scripts.

Les libellés sont ceux du programme en français : `references.py` et `verifier.py` les lisent dans `resources/lang/fr.json`. Fais donc les captures en français, avec `BBFX_LANGUAGE=fr`.

## Les dossiers

| Dossier | Contenu |
|---|---|
| `demarrer`, `guide`, `developpeurs`, `annexes` | Pages écrites à la main, sauf `annexes/index.md`, fabriquée à partir de `donnees/index.txt`. |
| `reference` | Pages fabriquées, sauf `menus`, `raccourcis`, `reglages-fichiers`, `format-projet`, `osc` et `ligne-de-commande`. |
| `donnees` | `reference.json`, dit par le programme, `signatures.json`, ce que reçoit chaque commande `dbg`, et les textes français (`.txt`). |
| `images` | Captures. |
| `outils` | Scripts. |
| `site` | Site fabriqué par `outils/site.py`, comme le PDF. Absent du dépôt. Ne le modifie pas à la main. |
| `sommaire.txt` | Ordre des pages. |
| `_constats.md` | Défauts relevés, et la preuve de chaque section. Absent du site. |

## À chaque nouvelle version

Garde les réglages de l'utilisateur à l'écart, avec les variables de [la page des essais](essais.md#essayer-sans-risque). Lance le Studio dans son propre dossier.

1. **Interroger le programme** : lance `extraire.lua` une fois par partie. `BBFX_DOC_PART` nomme la partie : `commands,resources,plugins` ensemble, puis `types`, `effects`, `presets`, `templates` et `demos`. `BBFX_DOC_OUT` donne le chemin complet du fichier à écrire : `ref_commands.json`, puis `ref_types.json`, et ainsi de suite, dans un même dossier. Pour quelques nœuds seulement, `BBFX_DOC_TYPES` donne leurs noms techniques, séparés par des virgules.
2. **Réunir** : `python fusionner.py <dossier des ref_*.json> <racine du dépôt>`. Ce que le dossier ne contient pas reste comme avant.
3. **Compléter les textes** de `donnees` : `python references.py` s'arrête sur chaque nœud, preset ou commande sans texte, et sur chaque texte sans objet.
4. **Reprendre les images** : `captures_scenes.lua`, `captures_neuves.lua`, `captures_gestes.lua`, `captures_panneaux.lua`, `vignettes.lua`, `vignettes_effets.lua`, `tutoriels.lua` et `premier_show.lua`, puis `python images.py <dossier>`. Avant chaque script, copie `disposition.ini` sous le nom `imgui.ini` dans le dossier `settings` du dossier d'essai (`BBFX_USER_DIR`) : les panneaux sont alors toujours à la même place. Lance le Studio sans `--default`, qui efface cette disposition. Les images des shows, des scènes et des effets viennent du catalogue : `python images.py --catalogue <docs/catalogue/images>`.
5. **Rejouer les pas à pas** : `tutoriels.lua` et `premier_show.lua` les déroulent et vérifient leur résultat ; `exemples.lua` exécute les exemples Lua des pages.
6. **Relire le guide dans le programme** : `relecture.lua` refait ce que dit chaque page et mesure le résultat. Puis `python registre.py <journal>` écrit dans `_constats.md` comment chaque section a été vérifiée, et s'arrête sur une section sans preuve. Les preuves que le script ne donne pas sont dans `donnees/relecture.txt`.
7. **Fabriquer le site et le PDF** : `python site.py`. Avec `--sans-pdf`, le site seul.
8. **Contrôler** : `python verifier.py <racine du dépôt>`. Il compare les comptes avec le programme, et refuse un lien mort, une image manquante, ou un libellé que le programme ne contient pas. Un mot qui vient d'ailleurs s'ajoute dans `donnees/hors_programme.txt`.
9. **Essayer le site** : `node essayer_site.mjs <dossier de travail>`. Il ouvre chaque page dans Chrome, réseau coupé, en grand et en petit écran, et essaie la recherche.

Chaque script dit en tête comment s'en servir. Il faut Python, ffmpeg pour les images, Chrome ou Edge pour le PDF et l'essai du site, et Node 22 ou plus récent pour cet essai.

## Ajouter une page

1. Écris le fichier `.md` dans le bon dossier.
2. Ajoute sa ligne dans `sommaire.txt`.
3. Relance `site.py` et `verifier.py`.

## Écrire

- Phrases courtes, tutoiement, un geste par étape.
- Les mots du programme sont en **gras**, en français, tels qu'à l'écran. Les noms techniques, ceux qu'on tape dans un script, sont écrits `comme ceci`.
- Chaque mot se choisit d'après ce que fait la chose, et se tient partout : `tools/lang/glossary.txt` les donne tous.
- Rien qui n'ait été essayé dans le programme.
