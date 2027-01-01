# Exporter une vidéo

Pour enregistrer une vidéo de ton show, avec sa musique, ouvre **Fichier > Exporter...**, ou fais **Ctrl+E**. BBFx calcule chaque image à son heure exacte : la vidéo est fluide et à la bonne vitesse, même sur un ordinateur lent.

![La fenêtre d'export.](../images/dialogue_export.webp)
*La fenêtre d'export.*

1. Choisis le format : **Vidéo MP4** pour un film, **Images PNG** pour une suite d'images.
2. Sous **Quelle partie**, choisis ce que tu veux garder.
3. Sous **Image**, choisis la taille et la fluidité.
4. Clique sur **Lancer l'export**.

| **Quelle partie** | Ce qui est exporté |
|---|---|
| **Tout le show** | Tout, de la première mesure à la fin de la partition ou du morceau, la plus tardive des deux. |
| **Une section** | Une section, à choisir. |
| **Mesures** | De telle mesure à telle mesure. |
| **À partir de la tête de lecture** | À partir de la tête de lecture, pendant le nombre de secondes écrit dans **Durée (s)**. |
| **La prise** | Une [prise](prises.md), quand tu ouvres l'export depuis sa ligne. |

**Boucle sans coupure**, pour une section ou des mesures, raccorde la fin au début : le clip se répète sans coupure visible.

| **Image** | Choix |
|---|---|
| Taille | **720p**, **1080p**, **1440p**, **4K**, ou celle que tu écris dans **Largeur** et **Hauteur**. |
| Fluidité | 25, 30, 50 ou 60 images par seconde. |

Sous **Où**, BBFx propose un nom daté dans `Documents\BBFx\exports`. Il ne remplace jamais un fichier existant.

Avant d'écrire, BBFx joue en silence les mesures qui précèdent la partie choisie : les traînées et les particules sont déjà là sur la première image. L'export filme toujours la caméra du show, jamais ta caméra de travail.

Deux exports de la même partie donnent les mêmes images : si un détail te gêne, corrige-le et recommence, le reste ne bouge pas. Pendant l'export, BBFx n'écoute ni le MIDI, ni l'OSC, ni la manette : ce que tu touches n'entre pas dans le film.

**Arrêter l'export** arrête. Une vidéo arrêtée n'est pas gardée ; des images PNG le sont.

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
