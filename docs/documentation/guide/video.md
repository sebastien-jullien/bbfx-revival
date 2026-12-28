# La vidéo

BBFx joue tes vidéos sur des objets, sur tout l'écran ou en mosaïque, calées sur la musique. Le son de la vidéo n'est pas joué.

## Poser une vidéo sur un objet

1. Choisis un objet, par exemple `cube_1m.mesh`.
2. Dépose ton fichier vidéo sur la fenêtre de BBFx.

La vidéo apparaît sur l'objet. BBFx lit les fichiers `.ogg` et `.ogv` directement. Il convertit une fois pour toutes les fichiers MP4, MOV et WebM, et range le résultat dans `Documents\BBFx\videos`.

La conversion demande ffmpeg, un programme gratuit. Pour l'installer, puis relancer BBFx :

```powershell
winget install ffmpeg
```

Sous Linux :

```sh
sudo apt install ffmpeg
```

![Une vidéo sur un cube.](../images/tuto_video.webp)
*Une vidéo sur un cube.*

Pour faire le lien toi-même : crée un `TheoraClipNode`, choisis le fichier avec le bouton **...** de **Video file**, puis relie sa sortie `material_ready` à l'entrée `material_source` de l'objet.

Pour remplir l'écran, relie plutôt `material_ready` à l'entrée `material_source` d'un `FullscreenOverlayNode`. La vidéo passe devant toute la scène, étirée à la forme de l'image. Baisse `alpha` pour voir la scène derrière.

### La placer sur l'objet

Dans l'Inspector de l'objet :

| Réglage | Effet |
|---|---|
| **Picture on** | `model` suit la surface prévue par le modèle, `wrapped` enveloppe l'objet, `projected` projette l'image dessus. |
| **Picture on part** | Une seule partie de l'objet : l'écran d'une télévision, par exemple. À 0, tout l'objet. |
| **Picture size**, **Picture repeat** | La taille de l'image, et combien de fois elle se répète. |
| **Screen light** | À 0, l'image est peinte sur l'objet. Au-dessus, elle brille comme un écran. |

Avec `projected`, relie une lampe ou un objet à l'entrée `projector` : l'image part de là, comme d'un projecteur.

## La caler sur la musique

**Length in beats** étale la vidéo sur un nombre de battements : elle suit alors le tempo, quel qu'il soit. À 0, elle garde sa propre vitesse.

| Entrée | Effet |
|---|---|
| `play` | 1 joue, 0 met en pause. |
| `speed` | Vitesse : 0,5 = ralenti, 2 = double. |
| `loop` | 1 recommence à la fin. 0 s'arrête sur la dernière image : pour rejouer, passe `play` à 0, puis à 1. |
| `reverse` | 1 joue à l'envers. |
| `jump` | Chaque montée saute à l'endroit réglé par **Jump to** : 0 pour le début, 1 pour la fin. |
| `repeat` | Tant qu'elle vaut 1, le même morceau se répète. **Repeat length** règle sa durée, en battements. |
| `time_control` | À chaque changement, saute à cette position, en secondes. La lecture continue ensuite : mets `play` à 0 pour rester sur l'image. 0 revient au début. |

**Gestures wait for** fait attendre `jump`, `repeat` et `reverse` jusqu'au prochain battement, ou demi-battement. `none` les fait partir tout de suite.

Relie `snare` d'un [MusicNode](musique.md#relier-la-musique-au-graphe) à `jump` : la vidéo saute à chaque caisse claire.

## Rendre une partie transparente

**Make transparent** enlève une couleur, les parties sombres ou les parties claires : pour un fond vert, ou des flammes sur fond noir. **Color to remove** choisit la couleur, **Reach** l'étendue de ce qui part, **Softness** la douceur des bords.

## Imiter un écran

**Screen** donne à la vidéo l'aspect d'un vieux téléviseur ou d'un mur de diodes. **Screen lines** règle le nombre de lignes, **Screen strength** la force de l'effet.

## À l'envers

`reverse` suffit. Pour une longue vidéo, un fichier déjà inversé demande moins de travail à l'ordinateur :

```powershell
ffmpeg -i clip.mp4 -vf reverse -c:v libtheora -q:v 7 -g 1 -an clip_reverse.ogv
```

Choisis-le dans **Reverse file**. ffmpeg garde toute la vidéo en mémoire pour l'inverser : une minute en 1920 × 1080 demande plusieurs Go. Si ta vidéo est longue, coupe-la d'abord.

## Plusieurs vidéos

| Pour… | Utilise |
|---|---|
| fondre deux vidéos | [VideoCrossfadeNode](../reference/noeuds-video.md#videocrossfadenode) |
| changer de vidéo dans une liste | [VideoLibraryNode](../reference/noeuds-video.md#videolibrarynode) |
| ne jouer qu'un morceau, ou « scratcher » | [VideoSlicerNode](../reference/noeuds-video.md#videoslicernode) |

L'exemple technique `demo_video_wall` montre une vidéo en plein écran, pilotée à la manette : lecture, sens et vitesse.

![L'exemple demo_video_wall.](../images/demos/demo_video_wall.webp)
*L'exemple demo_video_wall.*
