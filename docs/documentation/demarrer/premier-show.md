# Ton premier show

En vingt minutes environ : un morceau, deux scènes qui se suivent, une caméra qui tremble avec la grosse caisse, et une vidéo à la fin.

Il te faut un morceau de musique (WAV, MP3, OGG ou FLAC). Pour la vidéo, il te faut aussi [ffmpeg](../guide/export.md#installer-ffmpeg).

> Plus rapide encore : la page **Ta musique** de la [galerie](galerie.md#un-show-pour-ta-musique) écrit un show entier pour ton morceau. Pars de lui, puis reprends ici à l'étape 5.

## 1. Pars d'un projet vide

1. Lance BBFx. La galerie s'ouvre.
2. Clique sur **Aller au plan de travail**.
3. Si un projet est ouvert : **Fichier > Nouveau**, ou **Ctrl+N**.

## 2. Pose la musique

1. Fais glisser ton morceau sur la fenêtre.
2. Ouvre **Connecter > Musique** : BBFx affiche le tempo et les parties qu'il a trouvés.
3. Appuie sur **Espace**. Les quatre lampes doivent battre avec la musique. Sinon, [corrige le tempo](../guide/musique.md#corriger-le-tempo).
4. Clique sur **En faire les sections du show**.

Des bandes de couleur apparaissent en haut de la timeline : ce sont les parties du morceau.

![Le panneau Musique : le tempo, et les parties trouvées dans le morceau.](../images/premier_show_musique.webp)
*Le panneau Musique : le tempo, et les parties trouvées dans le morceau.*

## 3. Ajoute deux scènes

1. Ouvre le panneau **Presets** (**F6**), puis **Scènes**.
2. Double-clique sur **Steel Ocean**, puis sur **Galaxy Moon**.
3. Appuie sur **Espace** : l'image réagit déjà à la musique.

## 4. Dis qui passe quand

1. Clic droit sur la première bande de couleur.
2. Dans **Scène**, choisis `galaxy_moon_stage`.
3. Fais de même sur la partie la plus forte du morceau, avec `steel_ocean_stage`. Dans **Transition**, prends `flash`, et mets **Battements** à 1.
4. Reviens au début avec **[]**, puis appuie sur **Espace** et écoute : la scène change exactement sur le premier temps.

Pour changer la durée d'une partie, tire son bord. Pour travailler un passage en boucle : clic droit, puis **Répéter cette section en boucle**.

![Les sections en haut de la timeline, chacune avec sa scène.](../images/premier_show_partition.webp)
*Les sections en haut de la timeline, chacune avec sa scène.*

## 5. Joue avec les commandes

1. Appuie sur **F5** : le mode Performance s'ouvre. Les commandes de la scène sont sur les faders.
2. Pendant que la musique joue, bouge **Énergie** et **Déformation**.
3. Appuie de nouveau sur **F5** pour revenir.

![Les huit commandes de la scène, sur les faders.](../images/premier_show_performance.webp)
*Les huit commandes de la scène, sur les faders.*

Pour qu'une commande bouge toute seule, dessine son mouvement :

1. Dans le Graphe, choisis `steel_ocean_controls`.
2. Dans l'Inspecteur, clic droit sur **Énergie**, puis **Ajouter à la timeline**. Une piste s'ajoute.
3. Double-clique sur la piste pour poser un point, puis glisse-le. Deux points suffisent : bas au début de la partie, haut à la fin.

## 6. Relie la musique à la caméra

1. Dans le Graphe, tire un lien depuis la sortie **Kick** de `steel_ocean_music`.
2. Lâche-le sur l'entrée **Secousse** de `steel_ocean_camera`.
3. Relance la lecture : la caméra tremble à chaque grosse caisse.

## 7. Mets une vidéo sur un écran

1. Ouvre les **Ressources** (**Ctrl+Maj+A**) et fais glisser `curved_screen.mesh` dans la vue 3D.
2. Clique sur cet écran pour le choisir, puis dépose une vidéo sur la fenêtre.
3. Dans l'Inspecteur de la vidéo, mets **Battements** à 16 : elle dure quatre mesures, quel que soit le tempo.

![Un écran courbe porte une vidéo. L'Inspecteur de la vidéo est ouvert.](../images/premier_show_video.webp)
*La vidéo sur l'écran courbe. Ses réglages sont à droite.*

Un objet ajouté pendant qu'une scène est à l'écran fait partie de cette scène.

## 8. Enregistre, puis exporte

1. **Ctrl+S**, puis donne un nom au projet.
2. **Fichier > Exporter...**
3. Choisis **Vidéo MP4**, **Tout le show**, **1080p** et **60 images/s**, puis **Lancer l'export**.

Pour un premier essai plus court, choisis **Une section** et **720p**.

## Et ensuite

- Comprendre les liens entre les nœuds : [ton premier visuel](premier-visuel.md), puis [le graphe](../guide/graphe.md).
- Ajouter des plans de caméra : [les caméras](../guide/cameras.md#les-plans).
- Ajouter des projecteurs : [la lumière de scène](../guide/lumiere-scene.md).
- Voir comment les onze shows sont faits : **Comment c'est fait**, dans la [galerie](galerie.md).
