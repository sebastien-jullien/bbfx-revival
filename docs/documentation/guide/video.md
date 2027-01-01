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

Pour faire le lien toi-même : crée un nœud **Vidéo**, choisis le fichier avec le bouton **...** de **Fichier**, puis relie sa sortie **Matière prête** à l'entrée **Source de la matière** de l'objet.

Pour remplir l'écran, relie plutôt **Matière prête** à l'entrée **Source de la matière** d'un nœud **Image plein écran**. La vidéo passe devant toute la scène, étirée à la forme de l'image. Baisse **Opacité** pour voir la scène derrière.

### La placer sur l'objet

Dans l'Inspecteur de l'objet :

| Réglage | Effet |
|---|---|
| **Pose de l'image** | **Celle du modèle** suit la surface prévue par le modèle, **Enroulée** enveloppe l'objet, **Projetée** projette l'image dessus. |
| **Partie de l'image** | Une seule partie de l'objet : l'écran d'une télévision, par exemple. À 0, tout l'objet. |
| **Taille de l'image**, **Répétitions de l'image** | La taille de l'image, et combien de fois elle se répète. |
| **Écran** | À 0, l'image est peinte sur l'objet. Au-dessus, elle brille comme un écran. |

Avec **Projetée**, relie une lampe ou un objet à l'entrée **Projecteur** : l'image part de là, comme d'un projecteur.

## La caler sur la musique

**Battements** étale la vidéo sur un nombre de battements : elle suit alors le tempo, quel qu'il soit. À 0, elle garde sa propre vitesse.

| Entrée | Effet |
|---|---|
| **Lecture** | 1 joue, 0 met en pause. |
| **Vitesse** | Vitesse : 0,5 = ralenti, 2 = double. |
| **Boucle** | 1 recommence à la fin. 0 s'arrête sur la dernière image : pour rejouer, passe **Lecture** à 0, puis à 1. Un saut, la marche arrière ou **Boucle** remise à 1 la relancent aussi. |
| **Marche arrière** | 1 joue à l'envers. |
| **Sauter** | Chaque montée saute à l'endroit réglé par **Saut jusqu'à** : 0 pour le début, 1 pour la fin. |
| **Répéter** | Tant qu'elle vaut 1, le même morceau se répète. **Durée répétée** règle sa durée, en battements. |
| **Temps conduit** | À chaque changement, saute à cette position, en secondes. La lecture continue ensuite : mets **Lecture** à 0 pour rester sur l'image. 0 revient au début. |

**Calage** fait attendre **Sauter**, **Répéter** et **Marche arrière** jusqu'au prochain battement, ou à un autre pas, de 1/4 à 8 battements. **Rien** les fait partir tout de suite.

Relie **Snare** d'un nœud [Musique](musique.md#relier-la-musique-au-graphe) à **Sauter** : la vidéo saute à chaque caisse claire.

## Rendre une partie transparente

**Retirer** enlève une couleur, les parties sombres ou les parties claires : pour un fond vert, ou des flammes sur fond noir. **Couleur à retirer** choisit la couleur, **Portée du retrait** l'étendue de ce qui part, **Douceur du retrait** la douceur des bords.

## Imiter un écran

**Écran** donne à la vidéo l'aspect d'un vieux téléviseur ou d'un mur de diodes. **Lignes de l'écran** règle le nombre de lignes, **Force de l'écran** la force de l'effet.

## À l'envers

**Marche arrière** suffit. Pour une longue vidéo, un fichier déjà inversé demande moins de travail à l'ordinateur :

```powershell
ffmpeg -i clip.mp4 -vf reverse -c:v libtheora -q:v 7 -g 1 -an clip_reverse.ogv
```

Choisis-le dans **Fichier à l'envers** ; vide le réglage pour t'en passer. Il doit avoir la même taille que la vidéo : sinon, le nœud le dit et joue sans lui. ffmpeg garde toute la vidéo en mémoire pour l'inverser : une minute en 1920 × 1080 demande plusieurs Go. Si ta vidéo est longue, coupe-la d'abord.

## Plusieurs vidéos

| Pour… | Utilise |
|---|---|
| fondre deux vidéos | [Fondu entre vidéos](../reference/noeuds-video.md#fondu-entre-vidéos-videocrossfadenode) |
| changer de vidéo dans une liste | [Vidéothèque](../reference/noeuds-video.md#vidéothèque-videolibrarynode) |
| ne jouer qu'un morceau, ou « scratcher » | [Découpe de vidéo](../reference/noeuds-video.md#découpe-de-vidéo-videoslicernode) |

L'exemple technique `demo_video_wall` montre une vidéo en plein écran, pilotée à la manette : lecture, sens et vitesse.

![L'exemple demo_video_wall.](../images/demos/demo_video_wall.webp)
*L'exemple demo_video_wall.*
