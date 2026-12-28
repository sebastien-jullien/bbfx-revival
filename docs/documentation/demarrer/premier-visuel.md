# Ton premier visuel

En quelques minutes : un objet 3D, une lampe, une déformation qui bouge, un effet d'image, puis le mode concert.

## 1. Pars d'un projet vide

Menu **File > New** (Ctrl+N). Si le projet ouvert a changé, BBFx demande quoi en faire.

![Un projet vide. Le Node Editor contient seulement l'horloge, time.](../images/premier_1_vide.webp)
*Un projet vide. Le Node Editor contient seulement l'horloge, time.*

## 2. Crée un objet

1. Double-clique dans le vide du **Node Editor**. Une recherche s'ouvre. Si l'horloge prend toute la place, recule d'abord avec la molette.
2. Tape `scene`, puis choisis **SceneObjectNode (Scene)**.

![La recherche rapide, ouverte par un double-clic dans le vide.](../images/premier_2_recherche.webp)
*La recherche rapide, ouverte par un double-clic dans le vide.*

Une boule grise apparaît dans la vue 3D : c'est la forme de départ.

## 3. Choisis sa forme

1. Clique sur le nouveau nœud. Ses réglages s'affichent à droite, dans l'**Inspector**.
2. Dans le champ **Mesh**, efface le nom et écris `ogrehead.mesh`. Un message rouge s'affiche tant que le nom n'est pas complet.

La boule devient une tête d'ogre. Elle est presque noire : il lui manque une lampe.

## 4. Ajoute une lampe

1. Double-clique dans le vide du Node Editor et choisis **LightNode**.
2. Clique sur ce nouveau nœud. Tout en bas de l'Inspector, remplace le contenu du champ **Name** par `lampe`, puis valide avec Entrée.
3. Juste au-dessus, sous **Input Ports**, écris sa place dans les cases de droite : `position.x` à 60, `position.y` à 80, `position.z` à 120.

La lampe est maintenant en haut à droite, devant l'objet.

![La lampe, placée dans Input Ports.](../images/premier_3_lampe.webp)
*La lampe, placée dans Input Ports.*

![La tête d'ogre éclairée. À droite, ses réglages dans l'Inspector.](../images/premier_4_objet.webp)
*La tête d'ogre éclairée. À droite, ses réglages dans l'Inspector. Ici, le nœud a été renommé `ogre`.*

## 5. Déforme-la

1. Clique sur la tête pour la choisir.
2. Dans l'Inspector, à côté de **Applied Effects**, clique sur **+**, puis sur **PerlinFxNode**.

![Le bouton + de l'Inspector propose les effets à poser sur l'objet.](../images/premier_5_ajouter_effet.webp)
*Le bouton + de l'Inspector propose les effets à poser sur l'objet.*

L'effet est créé et relié à l'objet tout seul. La surface se met à onduler.

![La même tête, déformée par le PerlinFxNode.](../images/premier_6_bosses.webp)
*La même tête, déformée par le PerlinFxNode.*

## 6. Ajoute un effet d'image

Dans le panneau **Presets**, à gauche, ouvre **Classics**, puis la catégorie **PostProcess**, et double-clique sur `mirror_kaleidoscope`.

![Le kaléidoscope s'applique à toute l'image.](../images/premier_7_kaleidoscope.webp)
*Le kaléidoscope s'applique à toute l'image.*

## 7. Passe en mode concert

Appuie sur **F5**. L'image prend presque tout l'écran, avec les pads, les faders et le fondu à droite. **Échap** ou F5 te ramène à l'édition.

![Le mode Performance.](../images/premier_8_performance.webp)
*Le mode Performance.*

## 8. Enregistre

**File > Save** (Ctrl+S). La première fois, BBFx demande un nom et un dossier. Choisis-en un que tu retrouveras, par exemple `Documents\BBFx\projects`, ou `~/Documents/BBFx/projects` sous Linux (crée-le s'il n'existe pas encore).

## Et ensuite

- Comprendre ce que tu viens de relier : [le graphe de nœuds](../guide/graphe.md).
- Faire réagir l'image à la musique : [la musique](../guide/musique.md).
- Regarder comment sont faits de petits projets : **File > Technical Examples**.
