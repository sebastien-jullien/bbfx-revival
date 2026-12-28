# Dépannage

Cherche ton souci, puis essaie les gestes dans l'ordre. **Ctrl+Z** annule presque tout.

> Sous Linux, le programme s'appelle `bbfx-studio`, `Documents\BBFx` est le dossier `BBFx` de tes documents, et `%APPDATA%\BBFx` est `~/.config/BBFx`. Le reste de ce qui change est dans [BBFx sous Linux](../demarrer/linux.md).

## Le programme

### BBFx ne démarre pas

- Garde tout le dossier ensemble : `bbfx-studio.exe` a besoin de `lua`, `resources` et `data` à côté de lui.
- Mets à jour le pilote de ta carte graphique : il faut OpenGL 3.3.
- Lis la fin du journal `%APPDATA%\BBFx\bbfx.log`.
- Démarre à neuf. Tes projets et tes réglages restent ; seule la place des panneaux est oubliée. Dans l'Explorateur, ouvre le dossier de BBFx, tape `powershell` dans la barre d'adresse et appuie sur **Entrée**. Puis écris :

```powershell
.\bbfx-studio.exe --default
```

Sous Linux, ouvre un terminal dans le dossier de BBFx et écris `./bbfx-studio --default`.

### Il s'est arrêté, ou ne répond plus

S'il ne répond plus depuis une minute, ferme-le avec le Gestionnaire des tâches de Windows (Ctrl+Maj+Échap) : choisis `bbfx-studio.exe`, puis **Fin de tâche**. Sous Linux, avec le moniteur système.

Relance-le : BBFx propose **Recover**. Accepte, puis enregistre. S'il ne propose rien, il n'a pas de [copie de secours](../guide/projets.md#la-sauvegarde-automatique) plus récente que ton projet.

### Un panneau a disparu

Tous les panneaux et les menus ont disparu ? Tu es en mode Performance : appuie sur **F5**.

Sinon, ouvre le panneau avec le menu **View**, **Connect**, **Stage** ou **Plugins**. Pour tout remettre à sa place d'origine, [démarre à neuf](#bbfx-ne-démarre-pas).

### Le texte est trop petit

**File > Settings...** : monte **Font size**, puis clique sur **Save**.

## L'image

### Je ne vois rien, ou tout est noir

1. Reprends la caméra : clique sur le bouton **Shot:** en haut de la vue 3D, s'il est là, et coche **View > Use Editor Camera**. S'il y a un `CameraNode`, éteins-le aussi.
2. Clique dans la vue 3D et appuie sur **Home**.
3. Vérifie qu'il y a une lampe ou [un lieu](../guide/rendu.md#éclairer-avec-un-lieu). Une matière `Matter/…` ne montre rien sans lumière.
4. Ouvre **View > Compositor Stack** et éteins les effets un par un.
5. Regarde si un nœud affiche **[ERROR]** ou **[OFF]**.

### Une couleur unie remplit la vue

La caméra est dans un objet. Recule avec la molette, ou réduis l'objet. Si un `CameraNode` conduit l'image, la molette n'agit pas : [éloigne-le par ses réglages](../guide/cameras.md#le-cameranode).

### Un effet ne fait rien

- C'est un effet d'image (flou, halo, pixels…) ? Il n'y a rien à relier. Ouvre **View > Compositor Stack** : devant l'effet, il faut **O**, pas **-**.
- C'est un effet posé sur un objet ? Relie `entity` de l'objet à `entity` de l'effet.
- Choisis l'objet : l'effet doit être dans la liste **Applied Effects** de l'Inspector, avec sa case cochée.
- Choisis l'effet : dans l'Inspector, la case `enabled` doit être cochée.

### Un nœud affiche `[ERROR]`

Choisis-le : l'Inspector écrit la cause en rouge. `Material not found` ou `Mesh not found or unreadable` : la matière ou l'objet 3D nommé n'existe pas dans BBFx. Choisis-en un autre dans la liste.

`texture not found` : l'image nommée n'existe pas dans les dossiers de BBFx. Le nœud garde l'image d'avant. Choisis une image dans la liste, ou [ajoute la tienne](../guide/matieres-textures.md#poser-une-image-sur-un-objet).

### Ma caméra animée ne bouge pas

Décoche **View > Use Editor Camera**.

### Mon objet n'a pas l'image que j'ai posée

Une autre image ou une autre matière est reliée au même objet : [la dernière reliée l'emporte](../guide/matieres-textures.md#quand-plusieurs-images-visent-le-même-objet). Dans le graphe, son lien est vert et épais. Éteins ce nœud, ou supprime son lien.

### Mon objet est jaune et noir

C'est l'image de secours de BBFx : sa matière demande une image qui n'est pas là. Donne à l'objet [une matière qui a une image](../reference/ressources.md#les-matières-classiques), comme `Examples/Rockwall`, ou remets l'image à sa place. Cela arrive surtout avec la matière d'un plugin.

### L'image saccade

Ouvre **Connect > Performance Meter** : il montre [ce qui coûte le plus](../guide/vitesse.md). Puis :

1. **File > Settings...** : coche **Lower it when the graphics card falls behind**, puis **Save** ;
2. éteins l'élément le plus lourd, ou allège-le ;
3. éteins les effets d'image ;
4. ferme les sorties inutiles ;
5. depuis le dépôt de développement seulement, lance la version Release (`.\bbfx-studio -Release`).

## Le son

### Le morceau ne s'entend pas

- Regarde **File > Settings...** : **Muted on this PC** doit être décochée, et **Output** doit nommer ta sortie son.
- Regarde **Volume** dans **Connect > Music**.

### L'image et la musique sont décalées

Si tout est décalé pareil, règle **Delay (ms)** dans **Connect > Music**. Si seuls les coups tombent à côté, [corrige le tempo](../guide/musique.md#corriger-le-tempo).

### `Audio: OFF`

Aucun nœud n'écoute l'entrée son. Ce n'est pas un souci pour un show sur un morceau. Pour écouter le micro, coche **Listen to the microphone** dans **Connect > Music**.

### Le micro est là, mais rien ne bouge

- Vérifie l'entrée par défaut dans les réglages de son du système. Sous Windows, c'est dans **Paramètres > Système > Son** ; regarde aussi l'autorisation du micro dans **Paramètres > Confidentialité > Microphone**.
- `Audio: ON` dit qu'un nœud écoute, pas que le son arrive. Un micro branché après coup s'entend tout seul. Si tu viens de l'autoriser, enregistre, puis rouvre le projet.
- Baisse `in_max` du `MapperNode`.
- Essaie une autre [bande](../guide/son-tempo.md#les-bandes-de-fréquences) : `band_1` pour la grosse caisse, `rms` pour tout le son.

### Le tempo saute

Baisse `sensitivity` du `BeatDetectorNode`, ou supprime-le et règle **BPM** à la main.

## La timeline

### La piste ne fait rien

- Lance la lecture (**Espace**) : en pause, les pistes ne jouent pas.
- Vérifie que la piste a des images clés : un double-clic dessus en pose une.
- Vérifie que **M** n'est pas allumé, et que l'entrée est bien choisie (clic droit sur le nom, **Assign Port**).

## Les contrôleurs

### `MIDI: Off`

- Branche l'appareil : BBFx le voit en une seconde environ.
- Ferme l'autre logiciel qui l'utilise peut-être.

### Je bouge un bouton, rien ne se passe

1. Ouvre **Connect > MIDI Activity** : le message arrive-t-il ?
2. Ouvre **Connect > MIDI Mapping** : la liaison existe-t-elle, avec un **Min** et un **Max** différents ?
3. Le bouton commande un fader ou un pad ? Passe en mode Performance (**F5**) : ils ne répondent que là.

### Mes messages OSC n'ont pas d'effet

- Crée un `OscInputNode`, même pour les commandes `/bbfx/…`.
- Vérifie le port (9000) et l'adresse de l'ordinateur.
- Autorise BBFx dans le pare-feu du système, sur le réseau privé.
- Regarde **Connect > OSC Browser**.
- Compare l'adresse reçue au filtre **address** de l'`OscInputNode`.

## Les sorties

### Rien sur le projecteur

1. Le système doit étendre l'affichage : Win+P, **Étendre** sous Windows, les réglages d'écran du bureau sous Linux.
2. Ouvre **Stage > Output Manager**. S'il affiche `Outputs: 0`, clique sur **Add Output**.
3. Sous **Monitor**, choisis l'écran, puis clique sur **Fullscreen**.

### L'image est déformée

Dans l'Output Manager, ouvre la sortie concernée. Clique sur **Reset Warp**, dans **Warp**, puis sur **Reset Grid**, dans **Grid Warp (4x4)**.

**PANIC Warp** redresse toutes les sorties d'un coup, sauf leurs grilles. **Ctrl+Shift+1** remet tout au repos : déformations, grilles, raccords, DMX, pads et faders.

**Ctrl+Z** annule chacun de ces gestes.

## Les projets

### BBFx demande si j'autorise du code Lua

Le projet contient un programme que BBFx ne connaît pas. S'il vient de quelqu'un de sûr, clique sur **Allow this code**. Sinon, **Keep it off** : tout le reste marche. Voir [un projet reçu de quelqu'un d'autre](../guide/projets.md#un-projet-reçu-de-quelquun-dautre).

### Le projet s'ouvre incomplet

**Loading report** dit ce qui manque. Les nœuds concernés sont gardés.

- Le morceau : clique sur **Find the track...** et montre où il est.
- Un autre fichier : remets-le à sa place, puis rouvre le projet.
- Un plugin : installe-le et allume-le dans **Plugins > Manage...**. Ses nœuds reviennent aussitôt.

### Je ne retrouve pas mon travail

Ouvre **File > Recent Projects** : tes dix derniers projets y sont, avec leur dossier. Ce dossier est celui que tu as choisi dans la fenêtre d'enregistrement.

Après un arrêt brutal, la copie de secours est à côté du projet (`.autosave`), ou dans `Documents\BBFx\autosave` s'il n'avait jamais été enregistré.

### L'export ne propose pas de vidéo MP4

Il manque ffmpeg. [Installe-le](../guide/export.md#installer-ffmpeg), puis relance BBFx.

## Demander de l'aide

Joins ces choses :

- la version, lue dans **Help > About BBFx Studio** ;
- le journal `%APPDATA%\BBFx\bbfx.log` ;
- après un arrêt brutal, le fichier le plus récent de `%APPDATA%\BBFx\crashes`, s'il y en a un ;
- le projet, ou les étapes pour refaire le souci ;
- une capture d'écran.

Dans la console (**F2**), ces commandes décrivent la scène. Remplace `cube` par le nom de ton nœud :

```lua
dbg.fps()
dbg.list()
dbg.inspect("cube")
```
