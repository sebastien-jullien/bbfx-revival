# La timeline

La **Timeline** (F4) organise le temps. De haut en bas : le morceau, la [partition](scenes-partition.md#écrire-la-partition) et ses sections colorées, les accords, puis les pistes, où tu dessines les mouvements.

![Des accords, des repères, une boucle et des pistes.](../images/timeline_complete.webp)
*Des accords, des repères, une boucle et des pistes.*

## La lecture

| Commande | Effet |
|---|---|
| **>** ou **Espace** | Lance ou met en pause. À l'ouverture, la lecture est déjà en marche : le bouton montre alors deux barres. |
| **[]** | S'arrête et revient au début. |
| **L** | Allume ou éteint la boucle : celle que tu as dessinée, sinon les deux premières mesures. **LOOP** s'affiche en vert quand elle est allumée. |
| **BPM**, **+**, **-** | Change le tempo. Avec Ctrl : de 5 en 5. |
| **Music** | Ouvre le panneau de [la musique](musique.md) : le morceau, son tempo, ses parties. |
| **Own tempo** | Qui donne le tempo : BBFx, ou une [horloge MIDI](plusieurs-pc.md#suivre-une-horloge-midi) avec **MIDI clock**. |
| **REC**, **Takes** | Enregistre ce que tu joues, et rejoue tes [prises](prises.md). |

Le temps se compte en battements. Quatre battements font une mesure, **Bar**.

- Molette sur la règle ou les accords : zoome autour de la souris, jusqu'à montrer tout le show. Sur les pistes : les fait défiler de haut en bas.
- Bouton du milieu sur la règle ou les accords, ou Ctrl + glisser dans la règle : fait défiler le temps.
- Clic dans la règle : place la tête de lecture.
- **Maj + glisser** dans la règle : dessine la boucle. Ses bords se tirent ensuite à la souris.
- **Ctrl + molette** sur les pistes : change leur hauteur. **v** replie une piste.

## Les accords

Un accord est une partie du morceau : Intro, Verse, Chorus… Le bouton **+**, à gauche du tempo, en ajoute un d'une mesure, après le dernier. Glisse-le pour le déplacer, tire ses bords pour l'allonger.

![Clic droit sur un accord.](../images/timeline_menu_accord.webp)
*Clic droit sur un accord.*

| Ligne | Effet |
|---|---|
| Nom et **Color** | Le nomme (valide avec **Entrée**) et le colore. |
| **Store Snapshot** | Retient les valeurs du moment, pour les entrées qui ont une [piste](#dessiner-un-mouvement), même vide. Les pistes muettes sont ignorées. |
| **Recall Snapshot** | Les remet tout de suite. La ligne apparaît après **Store Snapshot**. |
| **Transition** | Durée du passage vers ces valeurs, en battements. |
| **Delete** | Le supprime. |

Quand la lecture entre dans un accord, ses valeurs retenues reviennent toutes seules. Mais une piste qui a des images clés garde la main sur son entrée : pour qu'une entrée suive les accords, laisse sa piste vide.

Un accord qui retient des valeurs porte la lettre **S**. Un **Z** signale une scène de [zones](sorties-mapping.md#projeter-sur-plusieurs-surfaces) : la lecture ne la rappelle pas, c'est le pad du même nom, en mode Performance, qui le fait.

## Les repères

**M** pose un repère sous la tête de lecture. **Ctrl+←** et **Ctrl+→** sautent de l'un à l'autre. Un clic droit sur son triangle, dans la règle, le renomme (valide avec **Entrée**) ou le supprime.

## Dessiner un mouvement

Une piste donne une valeur à une entrée, au fil du temps.

1. Crée la piste : dans l'Inspector, clic droit sur l'entrée, **Add to Timeline**. Ou, dans la timeline : **+Lane**, puis clic droit sur le nom de la piste, **Assign Port**, le nœud et l'entrée.

![Clic droit sur le nom d'une piste.](../images/timeline_menu_piste.webp)
*Clic droit sur le nom d'une piste.*

2. Double-clique sur la piste : une image clé apparaît.
3. Glisse-la pour changer sa place et sa valeur. Pour les régler exactement, double-clique dessus : **Ctrl + clic** sur **Value** permet de taper le nombre. Valide avec **OK**.

![Les valeurs exactes d'une image clé.](../images/timeline_edit_cle.webp)
*Les valeurs exactes d'une image clé.*

Le clic droit sur une image clé ouvre un menu. **Delete Keyframe** la supprime. **Interpolation** choisit la façon d'aller à la suivante :

| Mode | Mouvement |
|---|---|
| `Step` | Saute d'un coup. |
| `Linear` | Avance régulièrement. |
| `Smooth` | Part et arrive en douceur. |
| `EaseIn`, `EaseOut` | Part doucement, ou arrive doucement. |
| `Bezier` | Suit une courbe à poignées. Clique sur l'image clé pour les voir, puis monte-les ou descends-les. |

![Le menu d'une image clé.](../images/timeline_menu_cle.webp)
*Le menu d'une image clé.*

### Choisir et copier des images clés

- Un clic en choisit une, Maj + clic en ajoute une autre. Glisser dans le vide de la piste choisit toutes celles du rectangle.
- **Ctrl+C** les copie. **Ctrl+V** les colle à la tête de lecture, sur la piste choisie. **Suppr** les supprime.
- **Ctrl+Q**, après un clic dans la timeline, les cale sur le rythme : **1 Beat**, **1/2 Beat**, **1/4 Beat** ou **1 Bar (4 beats)**. Si aucune n'est choisie, toute la piste est calée. Depuis un autre panneau, **Ctrl+Q** quitte BBFx.

### Agir sur toute la piste

- **M**, à gauche de la piste, la rend muette : l'entrée ne la suit plus.
- **Delete Lane**, au clic droit sur son nom, la supprime.
- **Generate LFO...**, au même endroit, dessine une vague régulière à partir de la tête de lecture :

| Réglage | Effet |
|---|---|
| **Waveform** | La forme de la vague. |
| **Frequency (beats)** | La durée d'une vague, en battements. |
| **Cycles** | Le nombre de vagues. |
| **Offset** | La valeur du milieu. |
| **Amplitude** | L'écart de chaque côté. Ce qui dépasse la plage de la piste est coupé. |

En pause, déplacer la tête de lecture montre l'image à cet endroit.

## Enregistrer ses gestes

Un mouvement fait en direct devient une suite d'images clés. Deux commandes s'enregistrent :

- un **fader** du [mode Performance](performance.md#les-faders), à la souris ou avec un contrôleur MIDI ;
- une **entrée** ou un nombre de l'**Inspector**, à la souris : `position.x` d'un objet, `power` d'une lampe…

1. Crée la piste de l'entrée à enregistrer, comme ci-dessus.
2. Clique sur **R**, à gauche de la piste : elle devient rouge.
3. En mode Performance (F5), donne la même entrée à un fader. Reviens avec F5.
4. Clique sur **REC**. La lecture doit être en marche.
5. Repasse en mode Performance et bouge le fader.
6. Reviens, et clique à nouveau sur **REC**.

Pour enregistrer depuis l'Inspector, saute l'étape 3 ; à l'étape 5, bouge l'entrée dans l'Inspector.

![Une prise au fader : les images clés sont posées sur la piste.](../images/timeline_prise.webp)
*Une prise au fader : les images clés sont posées sur la piste.*

Un message bleu, **Take saved**, s'affiche à chaque arrêt, même si rien n'a été noté : vérifie que la piste a reçu ses images clés. **Ctrl+Z** annule la prise d'un coup.

Si la piste a déjà des images clés, le bouton qui apparaît à droite de **REC** pendant l'enregistrement dit quoi en faire. Un clic change son choix :

| Bouton | Effet |
|---|---|
| **OVR** (d'office) | La prise s'ajoute à ce qui est déjà là. |
| **RPL** | La prise remplace ce qui est déjà là, de ton premier mouvement jusqu'à l'arrêt. Le reste de la piste ne change pas. |

Le mouvement est dans la piste : enregistre ton projet pour le garder. **REC** garde aussi tout ce que tu as joué dans un fichier à part, que le bouton **Takes** [rejoue ou transforme en vidéo](prises.md).
