# Monter son premier show

En une vingtaine de minutes : un morceau, deux scènes, quelques réglages qui bougent, et une vidéo MP4 à la fin.

Il vous faut BBFx, un morceau de musique (WAV, MP3, OGG ou FLAC) et, pour le fichier MP4, [ffmpeg](https://ffmpeg.org). Sans ffmpeg, BBFx écrit les images et le son, à assembler ailleurs.

L'interface est en anglais ; les noms des boutons sont donnés tels quels.

> **Envie d'aller plus vite ?** Dans la galerie, la page **Your music** écrit un show entier à partir de votre morceau. Vous pouvez partir de lui et reprendre ce guide à l'étape 5.

## 1. Partir d'un projet vide

1. Lancez BBFx. La galerie s'ouvre.
2. Cliquez sur **Go to the workspace**.
3. Si un projet est déjà ouvert : **File → New** (`Ctrl+N`).

## 2. Poser la musique

1. Glissez votre morceau sur la fenêtre.
2. Ouvrez le panneau **Connect → Music**. BBFx y affiche le tempo, le premier temps et les parties qu'il a trouvés.
3. Appuyez sur `Espace` et regardez si les traits de la Timeline tombent sur la grosse caisse.

**Si le tempo est faux :**

- deux fois trop lent ou trop rapide : **x2** ou **/2** ;
- un peu à côté : tapez en rythme sur **Tap** ;
- bon tempo, mais décalé : placez la lecture sur un premier temps, puis **The first bar starts here**.

4. Cliquez sur **Make the sections of the show with them**. Des bandes de couleur apparaissent en haut de la Timeline : ce sont les parties du morceau. La molette de la souris change l'échelle : au plus loin, tout le morceau tient à l'écran.

## 3. Ajouter deux scènes

Une scène est un monde complet : objets, lumières, caméra, et huit commandes toujours identiques (**Energy, Speed, Density, Color, Camera, Light, Deform, Surprise**).

1. Ouvrez le panneau **Presets** (`F6`), puis **Scenes**.
2. Double-cliquez sur **Steel Ocean**, puis sur **Galaxy Moon**.
3. Appuyez sur `Espace` : l'image réagit déjà à la musique.

## 4. Dire qui passe quand

1. Faites un clic droit sur la première bande de couleur.
2. Dans **Scene**, choisissez `galaxy_moon_stage`.
3. Faites de même sur la partie la plus forte, avec `steel_ocean_stage`. Dans **Transition**, prenez `flash`, et **Beats** à 1.
4. Remettez la lecture au début et écoutez : la scène change exactement sur le premier temps.

Pour changer la durée d'une partie, tirez son bord. Pour essayer un passage en boucle : clic droit, **Loop this section**. Tout s'annule avec `Ctrl+Z`.

## 5. Faire bouger les commandes

**À la main, pendant que la musique joue**

1. Appuyez sur `F5` : c'est le mode Performance. Les commandes de la scène sont sur les faders.
2. Bougez **Energy** et **Deform** en écoutant. Avec un contrôleur MIDI, touchez **M** à côté d'un fader, puis tournez le bouton voulu.
3. `F5` à nouveau pour revenir.

**Écrit une fois pour toutes**

1. Dans l'éditeur de nœuds, sélectionnez `steel_ocean_controls`.
2. Dans l'**Inspector**, faites un clic droit sur `energy`, puis **Add to Timeline**. Une piste s'ajoute à la Timeline.
3. Double-cliquez sur la piste pour poser un point ; tirez-le pour changer sa valeur. Deux points suffisent : bas au début de la partie, haut à la fin.

## 6. Relier la musique à autre chose

Chaque valeur de BBFx passe par un fil. Le nœud `music` d'une scène donne la grosse caisse (`kick`), la caisse claire (`snare`), l'énergie…

1. Dans l'éditeur de nœuds, tirez un fil de la sortie `kick` de `steel_ocean_music`.
2. Lâchez-le sur l'entrée `shake` de `steel_ocean_camera`.
3. Relancez la lecture : la caméra tremble à chaque coup.

Pour défaire un fil, sélectionnez-le et appuyez sur `Suppr`.

## 7. Mettre une vidéo sur un objet

1. Glissez un fichier `curved_screen.mesh` depuis l'**Asset Browser** (`Ctrl+Maj+A`) dans la vue 3D.
2. L'objet choisi, glissez une vidéo sur la fenêtre. Les MP4 et MOV sont convertis tout seuls.
3. Dans l'Inspector de la vidéo, mettez **Length in beats** à 16 : elle dure alors quatre mesures, quel que soit le tempo.

Un objet posé pendant qu'une scène est à l'image appartient à cette scène.

## 8. Enregistrer et exporter

1. `Ctrl+S` et donnez un nom au projet.
2. **File → Export…**
3. Choisissez **MP4 video**, **The whole show**, **1080p**, **60 images/s**, puis cliquez sur **Start Export**.

BBFx calcule chaque image, même si le PC est lent, et ajoute la musique. Pour un essai rapide, choisissez **One section** et **720p**.

Pour publier un extrait qui tourne en rond, cochez **Seamless loop** : la fin rejoint le début sans coupure visible.

## Et ensuite

- Dans la galerie, **How it's made** ouvre chaque show avec des explications et des essais à faire.
- **Help → Guided Tour** montre les mêmes gestes, un par un, dans l'application.
- Le [catalogue](catalogue/index.html) présente tout ce qui est livré.
