# Les projets et la sauvegarde

Un projet garde tout ton spectacle : le graphe, les scènes, la partition, la timeline, les pads, les faders, les liaisons MIDI, les sorties et la caméra. C'est un fichier `.bbfx-project`.

## Enregistrer et ouvrir

| Action | Raccourci |
|---|---|
| Nouveau | Ctrl+N |
| Ouvrir | Ctrl+O |
| Enregistrer | Ctrl+S |
| Enregistrer ailleurs | **Fichier > Enregistrer sous...** |

- **Fichier > Projets récents** garde les dix derniers.
- Tu peux aussi faire glisser un projet depuis l'Explorateur vers la fenêtre.
- Une étoile `*` dans le titre signale des changements non enregistrés. Bouger la vue 3D ne compte pas : enregistre pour garder un cadrage.
- Au démarrage, ton dernier projet est déjà ouvert, derrière la [galerie](../demarrer/galerie.md).

Avant de fermer ou de changer de projet, BBFx demande quoi faire de tes changements.

![Enregistrer garde tes changements, Ne pas enregistrer les abandonne, Annuler revient.](../images/dialogue_non_enregistre.webp)
*Enregistrer garde tes changements, Ne pas enregistrer les abandonne, Annuler revient.*

## La sauvegarde automatique

BBFx enregistre une copie de secours toutes les deux minutes environ, sans toucher à ton fichier. L'intervalle se règle dans **Fichier > Réglages...**, de 30 secondes à 10 minutes.

Après une coupure, BBFx propose au démarrage **Récupérer** pour reprendre cette copie, ou **Ignorer**. Une copie laissée de côté reste dans **Fichier > Récupérer le travail**. Après **Récupérer**, enregistre : ton fichier n'est remplacé qu'à ce moment.

## Les fichiers liés

Le projet ne contient ni le morceau, ni les vidéos, ni les images. D'une vidéo, il retient l'emplacement complet, par exemple `D:\clips\feu.ogv`. Si tu la déplaces ou changes d'ordinateur, choisis-la de nouveau avec **...** dans l'Inspecteur.

Si un fichier manque à l'ouverture, le reste du projet s'ouvre quand même. Une fenêtre **Compte rendu du chargement** dit ce qui n'a pas été trouvé. Tu peux enregistrer : les réglages et les liens de ce qui manque sont gardés. Si c'est le morceau, le bouton **Retrouver le morceau...** de cette fenêtre le retrouve : le tempo corrigé et les réglages restent.

## Ce que le projet garde

Tout ce que tu vois : la scène, le graphe, la partition, la timeline, les sorties et leurs réglages, les pads, les faders, la roue et le fondu du mode Performance. Seules les vues du graphe retenues par **Ctrl+1** à **Ctrl+9** n'y sont pas.

## Un projet reçu de quelqu'un d'autre

Un projet peut contenir du code Lua, capable de lire, de changer et d'effacer tes fichiers. BBFx ne lance jamais un code qu'il ne connaît pas : il ouvre le projet, garde ce code arrêté et te demande quoi faire.

| Bouton | Effet |
|---|---|
| **Laisser éteint** | Ces nœuds restent arrêtés. Tout le reste marche. |
| **Autoriser ce code** | Les lance. BBFx ne te redemandera plus pour le même code. |

![La question posée à l'ouverture.](../images/dialogue_code.webp)
*La question posée à l'ouverture.*

N'accepte que si tu sais qui a fait le projet. Pour lire le code avant de décider, choisis le nœud : l'Inspecteur le montre, avec son propre bouton **Autoriser ce code**.

Le code livré avec BBFx et celui que tu écris toi-même se lancent sans question. En mode Performance, un simple message remplace la fenêtre : le show n'est jamais interrompu.

## Les anciens projets

Un projet d'une version plus ancienne s'ouvre normalement et garde [son ancien rendu](rendu.md#choisir-le-rendu), donc son image. Seuls [quelques effets corrigés](../reference/format-projet.md#un-projet-dune-version-plus-ancienne) peuvent y paraître différents. À son premier enregistrement, BBFx garde l'original à côté, avec la fin `.bak`.

## Annuler

**Ctrl+Z** annule, **Ctrl+Y** rétablit, jusqu'à 100 actions. Pendant que tu écris dans un champ, ils reprennent ce que tu y as écrit ; sinon, ils agissent sur le projet. **Affichage > Historique** en montre la liste, la plus récente en haut. Un clic sur une action revient juste après elle.

Les lignes grises, tout en haut, sont les actions annulées. Un clic sur l'une d'elles rétablit tout, jusqu'à elle comprise.

![L'historique des actions.](../images/p_undo_history.webp)
*L'historique des actions.*

Le contenu du fichier est décrit dans [le format des projets](../reference/format-projet.md).
