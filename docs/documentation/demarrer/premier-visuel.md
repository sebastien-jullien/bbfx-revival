# Ton premier visuel

En quelques minutes : un objet 3D, une lampe, une déformation qui bouge, un effet d'image, puis le mode concert.

## 1. Pars d'un projet vide

Menu **Fichier > Nouveau** (Ctrl+N). Si le projet ouvert a changé, BBFx demande quoi en faire.

![Un projet vide. Le Graphe contient seulement l'horloge, time.](../images/premier_1_vide.webp)
*Un projet vide. Le Graphe contient seulement l'horloge, time.*

## 2. Crée un objet

1. Double-clique dans le vide du **Graphe**. Une recherche s'ouvre. Si l'horloge prend toute la place, recule d'abord avec la molette.
2. Tape `objet`, puis choisis **Objet 3D**.

![La recherche rapide, ouverte par un double-clic dans le vide.](../images/premier_2_recherche.webp)
*La recherche rapide, ouverte par un double-clic dans le vide.*

Une boule grise apparaît dans la vue 3D : c'est la forme de départ.

## 3. Choisis sa forme

1. Clique sur le nouveau nœud. Ses réglages s'affichent à droite, dans l'**Inspecteur**.
2. Dans le champ **Modèle 3D**, efface le nom et écris `ogrehead.mesh`. Un message rouge s'affiche tant que le nom n'est pas complet.

La boule devient une tête d'ogre. Elle est presque noire : il lui manque une lampe.

## 4. Ajoute une lampe

1. Double-clique dans le vide du Graphe et choisis **Lumière**.
2. Clique sur ce nouveau nœud. Tout en bas de l'Inspecteur, remplace le contenu du champ **Nom** par `lampe`, puis valide avec Entrée.

La lampe est arrivée en haut à droite, devant l'objet : la tête s'éclaire aussitôt. Pour la déplacer, change **Place X**, **Place Y** et **Place Z**, juste au-dessus du nom, sous **Entrées**.

![La lampe et sa place, dans les entrées.](../images/premier_3_lampe.webp)
*La lampe et sa place, dans les entrées.*

![La tête d'ogre éclairée. À droite, ses réglages dans l'Inspecteur.](../images/premier_4_objet.webp)
*La tête d'ogre éclairée. À droite, ses réglages dans l'Inspecteur. Ici, le nœud a été renommé `ogre`.*

## 5. Déforme-la

1. Clique sur la tête pour la choisir.
2. Dans l'Inspecteur, à côté de **Effets appliqués**, clique sur **+**, puis sur **Déformation Perlin**.

![Le bouton + de l'Inspecteur propose les effets à poser sur l'objet.](../images/premier_5_ajouter_effet.webp)
*Le bouton + de l'Inspecteur propose les effets à poser sur l'objet.*

L'effet est créé et relié à l'objet tout seul. La surface se met à onduler.

![La même tête, déformée par la Déformation Perlin.](../images/premier_6_bosses.webp)
*La même tête, déformée par la Déformation Perlin.*

## 6. Ajoute un effet d'image

Dans le panneau **Presets**, à gauche, ouvre **Classiques**, puis la catégorie **Effet d'image**, et double-clique sur `mirror_kaleidoscope`.

![Le kaléidoscope s'applique à toute l'image.](../images/premier_7_kaleidoscope.webp)
*Le kaléidoscope s'applique à toute l'image.*

## 7. Passe en mode concert

Appuie sur **F5**. L'image prend presque tout l'écran, avec les pads, les faders et le fondu à droite. **Échap** ou F5 te ramène à l'édition.

![Le mode Performance.](../images/premier_8_performance.webp)
*Le mode Performance.*

## 8. Enregistre

**Fichier > Enregistrer** (Ctrl+S). La première fois, BBFx demande un nom et un dossier. Choisis-en un que tu retrouveras, par exemple `Documents\BBFx\projects`, ou `~/Documents/BBFx/projects` sous Linux (crée-le s'il n'existe pas encore).

## Et ensuite

- Comprendre ce que tu viens de relier : [le graphe de nœuds](../guide/graphe.md).
- Faire réagir l'image à la musique : [la musique](../guide/musique.md).
- Regarder comment sont faits de petits projets : **Fichier > Exemples techniques**.
