# Le mode Performance

**F5** remplace l'interface de travail par une interface de concert : l'image en grand, des pads, des faders et un fondu. **F5** ou **Échap** en sort.

![Le mode Performance.](../images/performance.webp)
*Le mode Performance.*

## Les pads

Un premier appui lance l'action d'un pad, un deuxième la retire. Clique dessus, ou utilise le clavier : **1** à **9**, puis **A Z E R T** (**Q W E R T** sur un clavier QWERTY) pour les pads 10 à 14.

Au départ, les 16 pads sont des accords : Intro, Verse, Chorus… Un accord neuf s'allume, mais ne change rien à l'image. Pour lui donner un état à rappeler, règle la scène, puis clic droit sur le pad : **Capture Current as Snapshot**. Le **Store Snapshot** de la [timeline](timeline.md) est à part : le pad ne s'en sert pas.

**Tab** change de page de pads. **+** en ajoute une, vide : appuie sur **Tab** pour y aller. Une page ajoutée ne se retire pas.

> **Ctrl+Z** ne rend pas un pad vidé ou changé. Pour refaire un pad d'accord, prends **Chord** dans son menu.

### Lancer une scène ou une section

Clic droit sur un pad vide, puis **Go to Scene** ou **Go to Section**. La section part à la fin de la mesure. Pour les [scènes](scenes-partition.md), la liste au-dessus des pads dit quand elles entrent : **now** tout de suite, **on the beat** au prochain battement, **on the bar** à la prochaine mesure, **every 4 bars** toutes les quatre mesures. Elle n'apparaît que si le projet a des scènes.

### Donner une action à un pad

![Clic droit sur un pad.](../images/performance_menu_pad.webp)
*Clic droit sur un pad.*

| Ligne | Effet |
|---|---|
| **Enable Node**, **Disable Node** | Allume ou éteint un nœud. Le deuxième appui fait l'inverse. |
| **Toggle Compositor** | Allume ou éteint un effet d'image. |
| **Set Param** | Donne une valeur à une entrée : choisis-la, écris la valeur, clique sur **Assign**. Le deuxième appui rend celle d'avant. |
| **Chord** | Fait du pad un accord : choisis-le dans la liste, ou écris un nom neuf puis **Entrée**. |
| **Load Preset** | Ajoute un preset, et donne ses réglages principaux aux faders libres, quatre au plus. Le deuxième appui le retire. Une couleur ou une déformation se pose sur l'objet choisi : choisis-le avant d'entrer en mode Performance. |
| **Edit Macro** | [Enchaîne plusieurs actions](#écrire-une-macro). |
| **Capture Current as Snapshot** | Retient la valeur de toutes les entrées du graphe, mais pas les choix comme une forme ou une texture. Un appui les rappelle ; le suivant remet toute la scène comme avant tes gestes, faders compris. Seulement sur un pad d'accord. |
| **Clear Snapshot** | Prend la place de la ligne précédente quand le pad a un instantané. L'oublie, et remet la scène comme avant tes gestes : refais ton réglage avant de capturer à nouveau. |
| **Capture Scene** | Retient la déformation et les bords propres à chaque [zone](sorties-mapping.md#projeter-sur-plusieurs-surfaces) de projection, avec la place et l'angle de vue de la caméra. **Clear Scene** l'oublie. Seulement sur un pad d'accord. |
| **MIDI Learn** | [Relie un bouton](midi.md#relier-un-bouton) de ton contrôleur à cette place. Il joue le pad de même place sur la page affichée. **Clear MIDI** défait la liaison. |
| **Hue** | Couleur du pad. |
| **Momentary** | L'action dure tant que tu appuies : souris, clavier, MIDI ou manette. |
| **Clear** | Vide le pad. |

### Écrire une macro

Une macro est une liste d'actions, lancées dans l'ordre.

1. Clic droit sur le pad, **Clear** : il est vide.
2. Clic droit à nouveau, **Edit Macro**, puis **+ Add Action** : une ligne apparaît.
3. Remplace son texte par une des actions du tableau.
4. Recommence pour chaque action. **X** retire une ligne.

Le pad affiche **M:** et le nombre d'actions. Pour lui donner autre chose à faire, vide-le d'abord avec **Clear**.

| Action | Effet |
|---|---|
| `scene:nave` | Montre une scène. |
| `section:Final` | Va à une section, à la fin de la mesure. |
| `chord:Chorus` | Allume un accord, ou l'éteint s'il est déjà allumé. |
| `enable:feu` / `disable:feu` | Allume ou éteint le nœud `feu`. |
| `preset:galaxy` | Ajoute un preset. |
| `set_param:cube.scale.x=2` | Donne une valeur. |
| `reset:cube.position.y` | Remet la valeur d'avant tes gestes. |
| `compositor:Bloom` | Allume ou éteint l'effet d'image du nœud `Bloom`. Écris le nom du nœud, pas celui de l'effet. |
| `wait:4` | Attend quatre battements. La lecture doit être en marche (**Espace**). |

Un deuxième appui retire seulement les presets ajoutés par la macro. Pour défaire le reste, écris une autre macro ou utilise **PANIC**. Une seule macro tourne à la fois : la dernière lancée arrête la précédente.

## Les faders

Huit faders règlent des entrées en direct. Quand une scène est à l'écran, ses [huit commandes](scenes-partition.md#les-huit-commandes) prennent d'elles-mêmes les faders libres, et les rendent à la scène suivante.

Au clavier, **Gauche** et **Droite** choisissent un fader, **Haut** et **Bas** le bougent.

**Auto-assign** donne les réglages principaux des nœuds aux faders libres, quatre au plus par clic.

![Clic droit sur un fader.](../images/performance_menu_fader.webp)
*Clic droit sur un fader.*

Un clic droit propose **Quick Assign**, ou la liste des nœuds et de leurs entrées. **Clear** libère le fader. **M** le relie à un bouton de ton contrôleur.

## Le fondu

**CROSSFADER** passe d'un état A à un état B.

1. Coche la case.
2. Clic droit sur **A** : **Capture Current**, ou un preset.
3. Change la scène, puis fais de même sur **B**. L'image revient alors à A : c'est normal, le curseur est encore à 0 %.
4. Glisse le curseur, ou clique sur **Auto** pour un passage en quatre battements. Un nouveau clic fait le chemin inverse. **Auto** a besoin de la lecture en marche (**Espace**).

![Un fondu à 35 % entre l'état présent et un preset.](../images/performance_fondu.webp)
*Un fondu à 35 % entre l'état présent et un preset.*

## La roue et les témoins

En haut à gauche, la roue montre les presets que tu y as ajoutés depuis le panneau **Presets** : clic droit, **Add to Wheel**.

Souris sur la roue, la molette choisit : le nom du preset s'affiche au centre. Un clic, n'importe où sur la roue, le lance. Chaque clic en ajoute une copie ; **Ctrl+Z** retire la dernière.

La roue et le fondu sont gardés dans le projet : enregistre-le, et tu les retrouves en l'ouvrant.

En bas à gauche, cinq barres donnent le niveau du son, des graves (**Sub**) aux aigus (**Air**), à côté du tempo. **No Audio** s'affiche quand la scène n'a pas d'`AudioAnalyzerNode`. S'il y en a un et que les barres restent plates, vois [le dépannage du son](../annexes/depannage.md#le-son).

## PANIC

**PANIC** remet la scène comme elle était avant tes gestes : pads, faders, fondu et presets lancés par la roue.

**Ctrl+Shift+1** (**PANIC ALL**) remet aussi à plat les sorties et met à zéro les [canaux DMX](dmx.md) sans lien ni piste.

Les deux s'annulent avec **Ctrl+Z**.

## Avant de monter sur scène

- Ouvre ton projet et essaie chaque pad.
- Branche les écrans et vérifie les [sorties](sorties-mapping.md).
- Bouge chaque bouton du contrôleur, et regarde **Connect > MIDI Activity**.
- Regarde les images par seconde, à gauche de la barre d'état : vise 60, et allège si tu tombes sous 30. Le mode Performance ne les montre pas.
- Prépare la roue et le fondu.
- Enregistre, puis passe en mode Performance.

Pour enchaîner plusieurs projets, prépare un [set](set-editor.md).
