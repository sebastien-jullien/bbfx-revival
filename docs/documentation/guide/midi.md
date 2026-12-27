# Le MIDI

Un contrôleur MIDI donne des boutons, des faders et des pads réels à BBFx.

## Brancher

Branche le contrôleur quand tu veux : BBFx le voit en une seconde environ, et retrouve ses liaisons. La barre d'état affiche `MIDI: 1 dev, 0 bind` : un appareil, aucune liaison.

**Connect > MIDI Activity** montre les messages reçus : c'est là qu'il faut regarder en premier si rien ne se passe. L'horloge n'est pas listée : seul **Rate** monte. **Ch Filter** ne montre qu'un canal, de 1 à 16 ; 0 les montre tous.

> Si un autre logiciel utilise déjà le contrôleur, il peut être compté sans que rien n'arrive : ferme ce logiciel, puis relance BBFx.

![Les messages reçus.](../images/p_midi_activity.webp)
*Les messages reçus.*

## Relier un bouton

Le même geste marche partout : choisis la cible, puis bouge le bouton. **Échap** annule l'attente, comme **Cancel MIDI Learn** au clic droit. Un bouton ne commande qu'une cible : une nouvelle liaison remplace l'ancienne.

| Cible | Geste |
|---|---|
| Une entrée ou un réglage | Clic droit dessus dans l'Inspector : **MIDI Learn**. Ou, dans le graphe, clic droit sur le titre du nœud : **MIDI Learn Port**. |
| Un fader | En mode Performance, **M** sous le fader. |
| Un pad | En mode Performance, clic droit sur le pad : **MIDI Learn**. |
| Allumer un nœud | **M** dans l'Effect Rack (F9). Un appui l'allume, le suivant l'éteint. |

Un fader ou un pad ainsi relié ne répond qu'en mode Performance.

![MIDI Learn, au clic droit sur une entrée.](../images/inspector_menu.webp)
*MIDI Learn, au clic droit sur une entrée.*

## Ajuster une liaison

**Connect > MIDI Mapping** liste les liaisons. Pour une entrée, **Min** et **Max** donnent les valeurs aux deux bouts de la course. **X** supprime la liaison, comme **Clear MIDI Binding** au clic droit dans l'Inspector. **Clear All Bindings** les supprime toutes, sans retour possible ; dans le menu **Connect**, il le fait sans demander.

En haut, choisis un numéro, puis clique sur **Learn Fader** (1 à 8) ou **Learn Trigger** (un pad, 1 à 16) : le prochain bouton bougé lui est relié.

![Les liaisons MIDI.](../images/p_midi_mapping.webp)
*Les liaisons MIDI.*

Les liaisons sont gardées dans le projet. Pour les reprendre ailleurs : **Connect > Save Mapping As...**, en gardant le dossier proposé, puis **Load Mapping Preset**. Les liaisons du Learn Panel n'y sont pas.

BBFx est livré avec trois mappings : `apc_mini`, `launchpad` et `nanokontrol2`. Chacun relie ce contrôleur aux faders et aux pads du [mode Performance](performance.md). Charger un mapping remplace toutes les liaisons de **MIDI Mapping**.

## Aller plus loin avec le Learn Panel

**View > Learn Panel** (Ctrl+Shift+L) relie les entrées aux boutons MIDI et aux [manettes](manettes.md). Sa liste est à part : les liaisons faites par **MIDI Learn** n'y sont pas.

![Le Learn Panel.](../images/p_learn_panel.webp)
*Le Learn Panel.*

- **Learn** relie une ligne. **Clear** prend ensuite sa place : il défait la liaison, pour en apprendre une autre.
- **Float**, **Int**, **Bool** et **Trigger** choisissent les sortes de lignes montrées. Tout en bas, les lignes `performance` sont les faders et les pads du [mode Performance](performance.md).
- Un bouton MIDI donne ici de 0 à 1. **Scale** multiplie cette valeur, **Offset** s'y ajoute, **Invert** donne 1 moins le résultat.
- **Auto-map all** fait apprendre les lignes montrées l'une après l'autre : pour chacune, bouge une commande de la manette ou du contrôleur. Une commande déjà donnée ne compte plus. **Échap** ou **Cancel learn** arrête.

Une touche du clavier ne s'y relie pas : elle peut seulement allumer un nœud, dans l'[Effect Rack](manettes.md#allumer-des-nœuds-avec-un-bouton).

## Dans le graphe

- [MidiInputNode](../reference/noeuds-entrees.md#midiinputnode) donne les notes, huit boutons, la molette et l'horloge reçue.
- [MidiOutputNode](../reference/noeuds-envois.md#midioutputnode) envoie des notes et des boutons, allume les voyants, ou envoie l'horloge à tes machines.

> Pour jouer sans matériel, par exemple pendant une préparation, tout se règle aussi à la souris.
