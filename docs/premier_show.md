# Monter son premier show

En une vingtaine de minutes : un morceau, deux scènes, des projecteurs, quelques réglages qui bougent, et une vidéo MP4 à la fin.

Il vous faut BBFx, un morceau de musique (WAV, MP3, OGG ou FLAC) et, pour le fichier MP4, [ffmpeg](https://ffmpeg.org). Sans ffmpeg, BBFx écrit les images et le son, à assembler ailleurs.

Les noms des boutons sont ceux de l'interface en français. Pour changer de langue : **Fichier → Réglages...**, puis **Langue**.

> **Envie d'aller plus vite ?** Dans la galerie, la page **Ta musique** écrit un show entier à partir de votre morceau. Vous pouvez partir de lui et reprendre ce guide à l'étape 5.

## 1. Partir d'un projet vide

1. Lancez BBFx. La galerie s'ouvre.
2. Cliquez sur **Aller au plan de travail**.
3. Si un projet est déjà ouvert : **Fichier → Nouveau** (`Ctrl+N`).

## 2. Poser la musique

1. Glissez votre morceau sur la fenêtre.
2. Ouvrez le panneau **Connecter → Musique**. BBFx y affiche le tempo, le premier temps et les parties qu'il a trouvés.
3. Appuyez sur `Espace` et regardez si les traits de la timeline tombent sur la grosse caisse.

**Si le tempo est faux :**

- deux fois trop lent ou trop rapide : **x2** ou **/2** ;
- un peu à côté : tapez en rythme sur **Tap** ;
- bon tempo, mais décalé : placez la lecture sur un premier temps, puis **La première mesure commence ici**.

4. Cliquez sur **En faire les sections du show**. Des bandes de couleur apparaissent en haut de la timeline : ce sont les parties du morceau. La molette de la souris change l'échelle : au plus loin, tout le morceau tient à l'écran.

## 3. Ajouter deux scènes

Une scène est un monde complet : objets, lumières, caméra, et huit commandes toujours identiques (**Énergie, Vitesse, Densité, Couleur, Caméra, Lumière, Déformation, Surprise**).

1. Ouvrez le panneau **Presets** (`F6`), puis **Scènes**.
2. Double-cliquez sur **Steel Ocean**, puis sur **Galaxy Moon**.
3. Appuyez sur `Espace` : l'image réagit déjà à la musique.

## 4. Dire qui passe quand

1. Faites un clic droit sur la première bande de couleur.
2. Dans **Scène**, choisissez `galaxy_moon_stage`.
3. Faites de même sur la partie la plus forte, avec `steel_ocean_stage`. Dans **Transition**, prenez `flash`, et mettez **Battements** à 1.
4. Remettez la lecture au début et écoutez : la scène change exactement sur le premier temps.

Pour changer la durée d'une partie, tirez son bord. Pour essayer un passage en boucle : clic droit, **Répéter cette section en boucle**. Tout s'annule avec `Ctrl+Z`.

## 5. Faire bouger les commandes

**À la main, pendant que la musique joue**

1. Appuyez sur `F5` : c'est le mode Performance. Les commandes de la scène sont sur les faders.
2. Bougez **Énergie** et **Déformation** en écoutant. Avec un contrôleur MIDI, touchez **M** à côté d'un fader, puis tournez le bouton voulu.
3. `F5` à nouveau pour revenir.

**Écrit une fois pour toutes**

1. Dans le **Graphe**, sélectionnez `steel_ocean_controls`.
2. Dans l'**Inspecteur**, faites un clic droit sur **Énergie**, puis **Ajouter à la timeline**. Une piste s'ajoute à la timeline.
3. Double-cliquez sur la piste pour poser un point ; tirez-le pour changer sa valeur. Deux points suffisent : bas au début de la partie, haut à la fin.

## 6. Relier la musique à autre chose

Chaque valeur de BBFx passe par un fil. Le nœud `music` d'une scène donne la grosse caisse (**Kick**), la caisse claire (**Snare**), l'énergie…

1. Dans le **Graphe**, tirez un fil de la sortie **Kick** de `steel_ocean_music`.
2. Lâchez-le sur l'entrée **Secousse** de `steel_ocean_camera`.
3. Relancez la lecture : la caméra tremble à chaque coup.

Pour défaire un fil, sélectionnez-le et appuyez sur `Suppr`.

## 7. Mettre une vidéo sur un objet

1. Glissez un fichier `curved_screen.mesh` depuis les **Ressources** (`Ctrl+Maj+A`) dans la vue 3D.
2. L'objet choisi, glissez une vidéo sur la fenêtre. Les MP4 et MOV sont convertis tout seuls.
3. Dans l'Inspecteur de la vidéo, mettez **Battements** à 16 : elle dure alors quatre mesures, quel que soit le tempo.

Un objet posé pendant qu'une scène est à l'image appartient à cette scène.

## 8. Ajouter des projecteurs

1. Ouvrez **Connecter → Lumières** (`Ctrl+Maj+D`), puis cliquez sur **Ajouter des appareils**.
2. Choisissez **Lyre beam**, une lyre au faisceau étroit, puis **Ajouter 6 appareils**. Six faisceaux tombent dans la scène.
3. Dans l'Inspecteur, choisissez une **Couleur** et ouvrez l'**Éventail**.
4. Dans le panneau Lumières, cliquez sur **Enregistrer l'état**. Une vignette apparaît ; un clic droit dessus permet de la nommer.
5. Changez la couleur, puis enregistrez un second état. Un clic sur l'image d'un état y revient, en deux battements.

Le modèle `Small Concert` (**Fichier → Nouveau à partir d'un modèle**) montre une petite scène de concert toute prête.

Ces appareils éclairent l'image. BBFx peut aussi commander les vrais, avec votre accord ; cet envoi n'a pas encore été essayé sur du vrai matériel. La [documentation](documentation/index.md) explique comment faire.

## 9. Enregistrer et exporter

1. `Ctrl+S` et donnez un nom au projet.
2. **Fichier → Exporter...**
3. Choisissez **Vidéo MP4**, **Tout le show**, **1080p** et 60 images par seconde, puis cliquez sur **Lancer l'export**.

BBFx calcule chaque image, même si le PC est lent, et ajoute la musique. Pour un essai rapide, choisissez **Une section** et **720p**.

Pour publier un extrait qui tourne en rond, cochez **Boucle sans coupure** : la fin rejoint le début sans coupure visible.

## Et ensuite

- Dans la galerie, **Comment c'est fait** ouvre chaque show avec des explications et des essais à faire.
- **Aide → Visite guidée** montre les mêmes gestes, un par un, dans l'application.
- Le [catalogue](catalogue/index.html) présente tout ce qui est livré.
