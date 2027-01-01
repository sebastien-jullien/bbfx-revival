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

Relance-le : BBFx propose **Récupérer**. Accepte, puis enregistre. S'il ne propose rien, il n'a pas de [copie de secours](../guide/projets.md#la-sauvegarde-automatique) plus récente que ton projet.

### Un panneau a disparu

Tous les panneaux et les menus ont disparu ? Tu es en mode Performance : appuie sur **F5**.

Sinon, ouvre le panneau avec le menu **Affichage**, **Connecter**, **Projection** ou **Plugins**. Pour tout remettre à sa place d'origine, [démarre à neuf](#bbfx-ne-démarre-pas).

### Le texte est trop petit

**Fichier > Réglages...** : monte **Taille du texte**, puis clique sur **Enregistrer**.

## L'image

### Je ne vois rien, ou tout est noir

1. Reprends la caméra : clique sur le bouton **Plan :** en haut de la vue 3D, s'il est là, et coche **Affichage > Caméra de l'éditeur**. S'il y a un nœud **Caméra**, éteins-le aussi.
2. Clique dans la vue 3D et appuie sur **Début**.
3. Vérifie qu'il y a une lampe ou [un lieu](../guide/rendu.md#éclairer-avec-un-lieu). Une matière `Matter/…` ne montre rien sans lumière.
4. Ouvre **Affichage > Chaîne d'effets** et éteins les effets un par un.
5. Regarde si un nœud affiche **[ERREUR]** ou **[ÉTEINT]**.

### Une couleur unie remplit la vue

La caméra est dans un objet. Recule avec la molette, ou réduis l'objet. Si un nœud **Caméra** conduit l'image, la molette n'agit pas : [éloigne-le par ses réglages](../guide/cameras.md#le-nœud-caméra).

### Un effet ne fait rien

- C'est un effet d'image (flou, halo, pixels…) ? Il n'y a rien à relier. Ouvre **Affichage > Chaîne d'effets** : devant l'effet, il faut **O**, pas **-**.
- C'est un effet posé sur un objet ? Relie l'entrée **Objet** de l'effet à la sortie **Objet** de l'objet.
- Choisis l'objet : l'effet doit être dans la liste **Effets appliqués** de l'Inspecteur, avec sa case cochée.
- Choisis l'effet : dans l'Inspecteur, la case **Allumé** doit être cochée.

### Un nœud affiche `[ERREUR]`

Choisis-le : l'Inspecteur écrit la cause en rouge. « Matière introuvable » ou « Modèle 3D introuvable ou illisible » : la matière ou l'objet 3D nommé n'existe pas dans BBFx. Choisis-en un autre dans la liste.

« texture introuvable » : l'image nommée n'existe pas dans les dossiers de BBFx. Le nœud garde l'image d'avant. Choisis une image dans la liste, ou [ajoute la tienne](../guide/matieres-textures.md#poser-une-image-sur-un-objet).

### Ma caméra animée ne bouge pas

Décoche **Affichage > Caméra de l'éditeur**.

### Mon objet n'a pas l'image que j'ai posée

Une autre image ou une autre matière est reliée au même objet : [la dernière reliée l'emporte](../guide/matieres-textures.md#quand-plusieurs-images-visent-le-même-objet). Dans le graphe, son lien est vert et épais. Éteins ce nœud, ou supprime son lien.

### Mon objet est jaune et noir

C'est l'image de secours de BBFx : sa matière demande une image qui n'est pas là. Donne à l'objet [une matière qui a une image](../reference/ressources.md#les-matières-classiques), comme `Examples/Rockwall`, ou remets l'image à sa place. Cela arrive surtout avec la matière d'un plugin.

### L'image saccade

Ouvre **Connecter > Performances** : il montre [ce qui coûte le plus](../guide/vitesse.md). Puis :

1. **Fichier > Réglages...** : coche **La baisser quand la carte graphique ne suit plus**, puis **Enregistrer** ;
2. éteins l'élément le plus lourd, ou allège-le ;
3. éteins les effets d'image ;
4. ferme les sorties inutiles ;
5. depuis le dépôt de développement seulement, lance la version Release (`.\bbfx-studio -Release`).

## La lumière de scène

Pour les [appareils de lumière](../guide/lumiere-scene.md), à l'écran. Pour de vraies lampes, voir [quand rien ne s'allume](../guide/dmx.md#quand-rien-ne-sallume).

### Aucun appareil ne s'allume

1. Ouvre **Connecter > Lumières** (Ctrl+Maj+D). Une barre rouge à côté de **Général** veut dire **Noir**, ou 0 % : relâche **Noir**, puis fais un clic droit sur la barre.
2. Choisis les appareils. Dans l'Inspecteur, **Allumé** doit être coché et **Intensité** au-dessus de 0. S'ils sont reliés à un **Groupe d'appareils**, regarde aussi la sienne.
3. Regarde **Commandé par**. Sur **Le réseau**, ils attendent une console. Remets **BBFx**.
4. Un **Motif de lumière** conduit par **Le son**, **Les coups** ou **Les notes** reste éteint tant que rien ne joue. Lance un morceau, ou choisis **Le tempo**.

### Je ne vois pas les faisceaux

- Le projet est en rendu classique : dans **Connecter > Look**, mets **Image** sur **HDR**. Toute l'image change un peu.
- **Faisceau** est à 0 dans l'Inspecteur des appareils, ou **Poussière** est à 0 dans un nœud **Brume**.
- Les faisceaux sont vus de côté : penche-les vers le public, ou monte **Faisceau**.
- Le fond est trop clair : baisse la **Force** du nœud **Lieu**.

### La lampe est allumée, mais mon objet reste sombre

Sa matière est classique : elle ne reçoit pas la lumière des appareils. Donne-lui une matière `Matter/…`. S'il n'y a pas de sol, choisis-en un dans un nœud **Lieu**.

### La scène est trop sombre, ou tout est blanc

- Trop sombre : monte un peu la **Force** du nœud **Lieu**, ou l'**Exposition** dans **Connecter > Look**. Un **Zoom** étroit donne une lumière plus forte.
- Tout est blanc : trop de panneaux ou de blinders regardent la caméra. Baisse leur **Intensité** vers 0,3, puis leur **Faisceau**.

### Une lyre ne va pas au bout de son mouvement

Son moteur a la vitesse d'un vrai. Baisse **Vitesse** ou **Ampleur**.

### Le stroboscope est plus lent que demandé

La [limite d'éclats](../guide/regie-lumiere.md#la-limite-déclats) le tient à quatre par seconde, pour protéger le public.

### Un appareil a été remplacé par une lampe simple

Le nœud affiche « Aucun appareil ne s'appelle … » : la fiche n'est pas sur ce PC. [Importe-la](../guide/fiches-appareils.md#importer-une-fiche), ou choisis un autre **Modèle**.

### Il manque des appareils

Une scène en porte 500 au plus. Les suivants ne sont pas montrés. Retires-en, ou répartis-les dans plusieurs scènes.

## Le son

### Le morceau ne s'entend pas

- Regarde **Fichier > Réglages...** : **Muet sur ce PC** doit être décochée, et **Sortie** doit nommer ta sortie son.
- Regarde **Volume** dans **Connecter > Musique**.

### L'image et la musique sont décalées

Si tout est décalé pareil, règle **Délai (ms)** dans **Connecter > Musique**. Si seuls les coups tombent à côté, [corrige le tempo](../guide/musique.md#corriger-le-tempo).

### `Entrée son : OFF`

Aucun nœud n'écoute l'entrée son. Ce n'est pas un souci pour un show sur un morceau. Pour écouter le micro, coche **Écouter le micro** dans **Connecter > Musique**.

### Le micro est là, mais rien ne bouge

- Vérifie l'entrée par défaut dans les réglages de son du système. Sous Windows, c'est dans **Paramètres > Système > Son** ; regarde aussi l'autorisation du micro dans **Paramètres > Confidentialité > Microphone**.
- `Entrée son : ON` dit qu'un nœud écoute, pas que le son arrive. Un micro branché après coup s'entend tout seul. Si tu viens de l'autoriser, enregistre, puis rouvre le projet.
- Baisse **Entrée : maximum** du nœud **Conversion de plage**.
- Essaie une autre [bande](../guide/son-tempo.md#les-bandes-de-fréquences) : **Bande 1** pour la grosse caisse, **Niveau moyen** pour tout le son.

### Le tempo saute

Baisse **Sensibilité** du nœud **Détecteur de battements**, ou supprime-le et règle **BPM** à la main.

## La timeline

### La piste ne fait rien

- Lance la lecture (**Espace**) : en pause, les pistes ne jouent pas.
- Vérifie que la piste a des images clés : un double-clic dessus en pose une.
- Vérifie que **M** n'est pas allumé, et que l'entrée est bien choisie (clic droit sur le nom, **Attribuer une entrée**).

## Les contrôleurs

### `MIDI : aucun`

- Branche l'appareil : BBFx le voit en une seconde environ.
- Ferme l'autre logiciel qui l'utilise peut-être.

### Je bouge un bouton, rien ne se passe

1. Ouvre **Connecter > Activité MIDI** : le message arrive-t-il ?
2. Ouvre **Connecter > Mapping MIDI** : la liaison existe-t-elle, avec un **Min** et un **Max** différents ?
3. Le bouton commande un fader ou un pad ? Passe en mode Performance (**F5**) : ils ne répondent que là.

### Mes messages OSC n'ont pas d'effet

- Crée un nœud **Entrée OSC**, même pour les commandes `/bbfx/…`.
- Vérifie le port (9000) et l'adresse de l'ordinateur.
- Autorise BBFx dans le pare-feu du système, sur le réseau privé.
- Regarde **Connecter > Messages OSC**.
- Compare l'adresse reçue à l'**Adresse** du nœud **Entrée OSC**.

## Les sorties

### Rien sur le projecteur

1. Le système doit étendre l'affichage : Win+P, **Étendre** sous Windows, les réglages d'écran du bureau sous Linux.
2. Ouvre **Projection > Sorties**. S'il affiche `Sorties : 0`, clique sur **Ajouter une sortie**.
3. Sous **Écran**, choisis l'écran, puis clique sur **Plein écran**.

### L'image est déformée

Dans la fenêtre Sorties, ouvre la sortie concernée. Clique sur **Annuler le warp**, dans **Warp**, puis sur **Remettre la grille à plat**, dans **Warp en grille (4x4)**.

**PANIC Warp** redresse toutes les sorties d'un coup, sauf leurs grilles. **Ctrl+Maj+1** remet tout au repos : déformations, grilles, raccords, DMX, pads et faders.

**Ctrl+Z** annule chacun de ces gestes.

## Les projets

### BBFx demande si j'autorise du code Lua

Le projet contient un programme que BBFx ne connaît pas. S'il vient de quelqu'un de sûr, clique sur **Autoriser ce code**. Sinon, **Laisser éteint** : tout le reste marche. Voir [un projet reçu de quelqu'un d'autre](../guide/projets.md#un-projet-reçu-de-quelquun-dautre).

### Le projet s'ouvre incomplet

**Compte rendu du chargement** dit ce qui manque. Les nœuds concernés sont gardés.

- Le morceau : clique sur **Retrouver le morceau...** et montre où il est.
- Un autre fichier : remets-le à sa place, puis rouvre le projet.
- Un plugin : installe-le et allume-le dans **Plugins > Gérer...**. Ses nœuds reviennent aussitôt.

### Je ne retrouve pas mon travail

Ouvre **Fichier > Projets récents** : tes dix derniers projets y sont, avec leur dossier. Ce dossier est celui que tu as choisi dans la fenêtre d'enregistrement.

Après un arrêt brutal, la copie de secours est à côté du projet (`.autosave`), ou dans `Documents\BBFx\autosave` s'il n'avait jamais été enregistré.

### L'export ne propose pas de vidéo MP4

Il manque ffmpeg. [Installe-le](../guide/export.md#installer-ffmpeg), puis relance BBFx.

## L'assistant

### L'assistant ne répond pas

Ouvre **Fichier > Réglages...**, onglet **Assistant**, et clique sur **Vérifier** : chaque étape dit ce qui marche et ce qui manque.

- Le programme n'est pas trouvé : installe Claude Code ou Codex, ou montre où il est, dans **Programme**.
- Il n'est pas connecté : dans un terminal, tape `claude`, puis `/login` ; ou `codex login`.
- La limite de ton abonnement est atteinte : attends qu'elle se libère, ou continue avec l'autre programme.
- Codex est trop ancien : mets-le à jour. BBFx ne le lance que s'il peut couper ses outils.
- Ton service refuse le modèle : il faut un modèle qui sait se servir d'outils.

### Il ne fait pas ce que je veux

Choisis d'abord le nœud dont tu parles, puis dis ce que tu veux voir plutôt que comment le faire. S'il s'est trompé, **Annuler cette réponse** remet le projet comme avant. Pour changer de sujet, clique sur **Nouvelle**.

### Un autre programme d'IA ne voit pas BBFx

BBFx doit être ouvert, et **Autoriser les programmes d'IA de ce PC à se servir de BBFx** coché. Si tu as déplacé BBFx, [copie de nouveau la configuration](../guide/assistant-mcp.md#lautoriser).

## Demander de l'aide

Joins ces choses :

- la version, lue dans **Aide > À propos de BBFx Studio** ;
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
