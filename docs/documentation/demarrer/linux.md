# BBFx sous Linux

Le même programme, les mêmes shows, les mêmes fichiers. Cette page dit comment l'installer et ce qui change ; tout le reste de la documentation vaut pour les deux systèmes.

## Ce qu'il faut

- Un Linux 64 bits récent : Debian 13, Ubuntu 24.04 ou plus nouveau.
- Une carte graphique avec OpenGL 3.3 et son pilote.
- Un bureau X11 ou Wayland. Sous Wayland, BBFx passe par XWayland, présent d'office sur les bureaux courants : c'est ce qui permet de placer une sortie sur le bon projecteur.

## Installer

1. Décompresse l'archive dans un dossier à toi :

```sh
tar xf BBFx-Studio-3.9.0-Linux.tar.gz
```

2. Lance le Studio :

```sh
./BBFx-Studio-3.9.0-Linux/bbfx-studio
```

Garde le dossier entier : le programme a besoin de `lib`, `lua`, `resources` et `data` à côté de lui. Rien ne s'installe dans le système, et il ne faut pas de droits d'administrateur.

Pour ouvrir ensuite un projet d'un double-clic, et les liens `bbfx://` : **Fichier > Réglages...**, puis **Les ouvrir avec ce BBFx**. **BBFx Studio** arrive en même temps dans le menu des applications.

Pour [exporter une vidéo](../guide/export.md) ou lire une vidéo qui n'est pas en Theora, il faut ffmpeg :

```sh
sudo apt install ffmpeg
```

## Où sont tes fichiers

| Sous Windows | Sous Linux |
|---|---|
| `Documents\BBFx` | `BBFx`, dans ton dossier Documents (`~/Documents/BBFx`, ou le nom qu'il porte dans ta langue) |
| `%APPDATA%\BBFx` | `~/.config/BBFx` |

Dans ces deux dossiers, les fichiers ont les mêmes noms : la page [Les réglages et les fichiers](../reference/reglages-fichiers.md) vaut telle quelle. Un projet fait sous Windows s'ouvre sous Linux, et l'inverse.

## Ce qui change

| Sujet | Sous Linux |
|---|---|
| Entrée son | BBFx écoute l'entrée par défaut du bureau. Pour écouter la musique de l'ordinateur, choisis comme entrée le « Monitor » de ta sortie, avec `pavucontrol` par exemple. |
| Sorties | Étends l'affichage dans les réglages d'écran du bureau. Le reste se fait dans la fenêtre [Sorties](../guide/sorties-mapping.md). |
| MIDI et manettes | Ils passent par ALSA et par le noyau : rien à installer. |
| Secrets gardés | Le compte GitHub, la clé d'API de l'assistant et les ordinateurs associés sont chiffrés avec une clé que garde le trousseau du bureau (GNOME, KDE). Sans trousseau, BBFx ne les garde pas : il les redemande à chaque lancement. |
| Mémoire de la carte | La fenêtre Performances ne l'affiche pas. |
| Arrêt brutal | Le fichier gardé dans `crashes` est un texte (`.txt`) : l'endroit où le programme s'est arrêté. |

## Lancer depuis le dépôt

Dans le dossier `bbfx-revival` :

```sh
bash bbfx-studio --release --build
```

La première fois, voir [compiler sous Linux](../developpeurs/compiler.md#sous-linux). Toutes les [options de lancement](../reference/ligne-de-commande.md) s'écrivent de la même façon.

## Si ça ne démarre pas

- Lance BBFx depuis un terminal : il écrit pourquoi il s'arrête. La fin du journal `~/.config/BBFx/bbfx.log` en dit plus.
- « error while loading shared libraries » : le nom de la bibliothèque du système qui manque suit. Sur un bureau complet, elles y sont toutes ; sur une installation réduite :

```sh
sudo apt install libgl1 libx11-6 libxext6 libxrandr2 libxcursor1 libxi6 libxss1 libasound2t64
```

- L'image est très lente : `glxinfo -B` (paquet `mesa-utils`) nomme la carte employée. S'il répond « llvmpipe », le pilote de ta carte n'est pas installé : le processeur dessine à sa place.
- Le reste est dans [le dépannage](../annexes/depannage.md).
