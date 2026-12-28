# Écouter une entrée son

Pour jouer un morceau et caler le show dessus, va à [La musique](musique.md) : c'est plus simple et plus précis. Cette page montre comment écouter un micro ou une table de mixage, fréquence par fréquence.

## Choisir la source

BBFx prend l'entrée **par défaut** du système. Sous Windows, elle se choisit dans **Paramètres > Système > Son > Entrée** ; [sous Linux](../demarrer/linux.md#ce-qui-change), dans les réglages de son du bureau. Un micro suffit ; tu peux le brancher à tout moment. Pour prendre directement la musique de l'ordinateur, choisis une entrée de type « mixage stéréo » ou un câble audio virtuel, si ton ordinateur en a un.

Pour analyser le morceau du projet au lieu du micro, choisis l'`AudioCaptureNode` et mets **Listen to** sur `music`.

La barre d'état affiche `Audio: ON` dès qu'un nœud d'écoute existe, même si aucun son n'arrive. Pour voir le son arriver, crée un `AudioAnalyzerNode` et regarde son spectre dans la [timeline](timeline.md), à droite de **BPM**.

## Un objet qui grossit avec la musique

1. Ajoute un objet et une lampe.
2. Dans le graphe, crée un `AudioAnalyzerNode`. La capture du son est créée et reliée toute seule.
3. Crée un `MapperNode`. Il transforme le niveau du son en taille.
4. Dans l'Inspector, mets `in_max` à 0,4. Dans `out_min`, recopie la valeur de `scale.x` de l'objet. Dans `out_max`, écris le double.
5. Relie `band_1` de l'analyseur, la grosse caisse, à `in` du `MapperNode`.
6. Relie `out` du `MapperNode` à `scale.x`, `scale.y` et `scale.z` de l'objet.

![Le montage, avec un son grave.](../images/tuto_son.webp)
*Le montage, avec un son grave.*

Trop fort ou trop faible ? Change `in_max` : plus petit, l'objet réagit davantage.

## Les bandes de fréquences

L'analyseur donne `rms` (niveau moyen), `peak` (niveau le plus fort) et huit bandes, du grave à l'aigu :

| Sortie | Fréquences | Ce qu'on y entend |
|---|---|---|
| `band_0` | 20 à 60 Hz | Les basses qu'on sent plus qu'on n'entend. |
| `band_1` | 60 à 150 Hz | La grosse caisse, la basse. |
| `band_2` | 150 à 400 Hz | Le corps de la basse et des voix graves. |
| `band_3` | 400 à 1 000 Hz | Les voix, la caisse claire. |
| `band_4` | 1 000 à 2 400 Hz | Les voix, les guitares, les claviers. |
| `band_5` | 2 400 à 6 000 Hz | Les attaques, les consonnes. |
| `band_6` | 6 000 à 12 000 Hz | Les cymbales. |
| `band_7` | 12 000 à 22 050 Hz | L'air, le souffle. |

Un `MapperNode` met ces niveaux à l'échelle voulue. Un [BandSplitNode](../reference/noeuds-audio.md#bandsplitnode) les résume en trois : graves, médiums, aigus.

Un [EnvelopeFollowerNode](../reference/noeuds-signal.md#envelopefollowernode) adoucit un niveau trop nerveux.

## Le tempo

Le tempo se voit et se change dans la [timeline](timeline.md). Quand le projet a un [morceau](musique.md), c'est lui qui donne le tempo. Sinon, il vient de trois endroits :

- **toi** : le champ **BPM**, ou les touches **+** et **-** ;
- **le son** : un `BeatDetectorNode` mesure le tempo de la musique et le donne à tout le programme. Il crée l'analyseur et la capture dont il a besoin ;
- **un autre appareil** : une commande [OSC](osc.md) `/bbfx/bpm`, ou une [horloge MIDI](plusieurs-pc.md#suivre-une-horloge-midi), à choisir dans la timeline avec **MIDI clock**.

`sensitivity` du `BeatDetectorNode` va de 0 à 1. Plus haut, il retient aussi les coups légers. Tant que ce nœud entend des battements, il remplace le tempo que tu règles : éteins-le pour garder le tien.

## Battre sans écouter

Un `BeatTriggerNode` donne une impulsion à chaque battement du tempo réglé, sans aucun son, tant que la lecture est en marche (**Espace**). Relie sa sortie `envelope` à un `MapperNode`, puis à une taille ou à une lumière.

## Voir le son

- [SpectrogramTextureNode](../reference/noeuds-effets.md#spectrogramtexturenode) dessine le son dans une image.
- La [timeline](timeline.md) affiche le spectre dès qu'un `AudioAnalyzerNode` existe.
- L'exemple technique `demo_audio_reactive` réunit ces idées.

![L'exemple demo_audio_reactive.](../images/demos/demo_audio_reactive.webp)
*L'exemple demo_audio_reactive.*
