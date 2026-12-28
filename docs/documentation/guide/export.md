# Exporter une vidéo

Pour enregistrer une vidéo de ton show, avec sa musique, ouvre **File > Export...**, ou fais **Ctrl+E**. BBFx calcule chaque image à son heure exacte : la vidéo est fluide et à la bonne vitesse, même sur un ordinateur lent.

![La fenêtre Export.](../images/dialogue_export.webp)
*La fenêtre Export.*

1. Choisis le format : **MP4 video** pour un film, **PNG images** pour une suite d'images.
2. Sous **Which part**, choisis ce que tu veux garder.
3. Sous **Picture**, choisis la taille et la fluidité.
4. Clique sur **Start Export**.

| **Which part** | Ce qui est exporté |
|---|---|
| **The whole show** | Toute la partition. |
| **One section** | Une section, à choisir. |
| **Bars** | De telle mesure à telle mesure. |
| **From the playhead** | À partir de la tête de lecture, pendant le nombre de secondes écrit dans **Duration (s)**. |
| **The take** | Une [prise](prises.md), quand tu ouvres l'export depuis sa ligne. |

**Seamless loop**, pour une section ou des mesures, raccorde la fin au début : le clip se répète sans coupure visible.

| **Picture** | Choix |
|---|---|
| Taille | **720p**, **1080p**, **1440p**, **4K**, ou celle que tu écris dans **Width** et **Height**. |
| Fluidité | 25, 30, 50 ou 60 images par seconde. |

Sous **Where**, BBFx propose un nom daté dans `Documents\BBFx\exports`. Il ne remplace jamais un fichier existant.

Avant d'écrire, BBFx joue en silence les mesures qui précèdent la partie choisie : les traînées et les particules sont déjà là sur la première image. L'export filme toujours la caméra du show, jamais ta caméra de travail.

Deux exports de la même partie donnent les mêmes images : si un détail te gêne, corrige-le et recommence, le reste ne bouge pas.

**Stop Export** arrête. Une vidéo arrêtée n'est pas gardée ; des images PNG le sont.

## Installer ffmpeg

La vidéo MP4 demande ffmpeg, un programme gratuit. S'il manque, la fenêtre te le dit. Pour l'installer :

```powershell
winget install ffmpeg
```

Sous Linux :

```sh
sudo apt install ffmpeg
```

Relance ensuite BBFx.

## Avec des images PNG

Les images s'appellent `frame_000001.png`, `frame_000002.png`… La musique est à côté, dans `sound.wav`. Pour en faire un film toi-même, dans leur dossier :

```powershell
ffmpeg -framerate 60 -i frame_%06d.png -i sound.wav -c:v libx264 -pix_fmt yuv420p -shortest spectacle.mp4
```

Remplace 60 par ton nombre d'images par seconde.

> Compte environ 1 à 3 Mo par image en 1920 × 1080, selon le contenu.

## Sans ouvrir la fenêtre

Pour lancer un export depuis un script, voir [`--render`](../reference/ligne-de-commande.md).
