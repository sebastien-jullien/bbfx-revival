# Écouter une entrée son

Pour jouer un morceau et caler le show dessus, va à [La musique](musique.md) : c'est plus simple et plus précis. Cette page montre comment écouter un micro ou une table de mixage, fréquence par fréquence.

## Choisir la source

BBFx prend l'entrée **par défaut** du système. Sous Windows, elle se choisit dans **Paramètres > Système > Son > Entrée** ; [sous Linux](../demarrer/linux.md#ce-qui-change), dans les réglages de son du bureau. Un micro suffit ; tu peux le brancher à tout moment. Pour prendre directement la musique de l'ordinateur, choisis une entrée de type « mixage stéréo » ou un câble audio virtuel, si ton ordinateur en a un.

Pour analyser le morceau du projet au lieu du micro, choisis le nœud **Entrée du son** et mets **Source** sur **Musique**.

Un [export](export.md) n'écoute pas le micro : pour garder dans la vidéo ce que tu as joué au micro, enregistre une [prise](prises.md), puis exporte-la.

La barre d'état affiche `Entrée son : ON` dès qu'un nœud d'écoute existe ou que **Musique > Écouter le micro** est allumé, même si aucun son n'arrive. Pour voir le son arriver, crée un nœud **Analyse du son** et regarde son spectre dans la [timeline](timeline.md), à droite de **BPM**.

## Un objet qui grossit avec la musique

1. Ajoute un objet et une lampe.
2. Dans le graphe, crée un nœud **Analyse du son**. La capture du son est créée et reliée toute seule.
3. Crée un nœud **Conversion de plage**. Il transforme le niveau du son en taille.
4. Dans l'Inspecteur, mets **Entrée : maximum** à 0,4. Dans **Sortie : minimum**, recopie la valeur de **Taille X** de l'objet. Dans **Sortie : maximum**, écris le double.
5. Relie **Bande 1** de l'analyseur, la grosse caisse, à l'**Entrée** du nœud **Conversion de plage**.
6. Relie la **Sortie** du nœud **Conversion de plage** à **Taille X**, **Taille Y** et **Taille Z** de l'objet.

![Le montage, avec un son grave.](../images/tuto_son.webp)
*Le montage, avec un son grave.*

Trop fort ou trop faible ? Change **Entrée : maximum** : plus petit, l'objet réagit davantage.

## Les bandes de fréquences

L'analyseur donne **Niveau moyen**, **Crête** (le niveau le plus fort) et huit bandes, du grave à l'aigu :

| Sortie | Fréquences | Ce qu'on y entend |
|---|---|---|
| **Bande 0** | 20 à 60 Hz | Les basses qu'on sent plus qu'on n'entend. |
| **Bande 1** | 60 à 150 Hz | La grosse caisse, la basse. |
| **Bande 2** | 150 à 400 Hz | Le corps de la basse et des voix graves. |
| **Bande 3** | 400 à 1 000 Hz | Les voix, la caisse claire. |
| **Bande 4** | 1 000 à 2 400 Hz | Les voix, les guitares, les claviers. |
| **Bande 5** | 2 400 à 6 000 Hz | Les attaques, les consonnes. |
| **Bande 6** | 6 000 à 12 000 Hz | Les cymbales. |
| **Bande 7** | 12 000 à 22 050 Hz | L'air, le souffle. |

Un nœud **Conversion de plage** met ces niveaux à l'échelle voulue. Un nœud [Bandes de fréquences](../reference/noeuds-audio.md#bandes-de-fréquences-bandsplitnode) les résume en trois : graves, médiums, aigus.

Un nœud [Suiveur d'enveloppe](../reference/noeuds-signal.md#suiveur-denveloppe-envelopefollowernode) adoucit un niveau trop nerveux.

## Le tempo

Le tempo se voit et se change dans la [timeline](timeline.md). Quand le projet a un [morceau](musique.md), c'est lui qui donne le tempo. Sinon, il vient de trois endroits :

- **toi** : le champ **BPM**, ou les touches **+** et **-** ;
- **le son** : un nœud **Détecteur de battements** mesure le tempo de la musique et le donne à tout le programme. Il crée l'analyseur et la capture dont il a besoin ;
- **un autre appareil** : une commande [OSC](osc.md) `/bbfx/bpm`, ou une [horloge MIDI](plusieurs-pc.md#suivre-une-horloge-midi), à choisir dans la timeline avec **Horloge MIDI**.

**Sensibilité** du nœud **Détecteur de battements** va de 0 à 1. Plus haut, il retient aussi les coups légers. Tant que ce nœud entend des battements, il remplace le tempo que tu règles : éteins-le pour garder le tien.

## Battre sans écouter

Un nœud **Déclencheur au battement** donne une impulsion à chaque battement du tempo réglé, sans aucun son, tant que la lecture est en marche (**Espace**). Relie sa sortie **Enveloppe** à un nœud **Conversion de plage**, puis à une taille ou à une lumière.

## Voir le son

- [Spectrogramme](../reference/noeuds-effets.md#spectrogramme-spectrogramtexturenode) dessine le son dans une image.
- La [timeline](timeline.md) affiche le spectre dès qu'un nœud **Analyse du son** existe.
- L'exemple technique `demo_audio_reactive` réunit ces idées.

![L'exemple demo_audio_reactive.](../images/demos/demo_audio_reactive.webp)
*L'exemple demo_audio_reactive.*
