# Le MIDI

Un contrôleur MIDI donne des boutons, des faders et des pads réels à BBFx.

## Brancher

Branche le contrôleur quand tu veux : BBFx le voit en une seconde environ, et retrouve ses liaisons. La barre d'état affiche `MIDI : 1 appareil, 0 liaison` : un appareil, aucune liaison.

**Connecter > Activité MIDI** montre les messages reçus : c'est là qu'il faut regarder en premier si rien ne se passe. L'horloge n'est pas listée : seul **Débit** monte. **Canal** ne montre qu'un canal, de 1 à 16 ; 0 les montre tous.

> Si un autre logiciel utilise déjà le contrôleur, il peut être compté sans que rien n'arrive : ferme ce logiciel, et BBFx reprend le contrôleur en quelques secondes.

![Les messages reçus.](../images/p_midi_activity.webp)
*Les messages reçus.*

## Relier un bouton

Le même geste marche partout : choisis la cible, puis bouge le bouton. **Échap** annule l'attente, comme **Annuler MIDI Learn** au clic droit. Un bouton ne commande qu'une cible : une nouvelle liaison remplace l'ancienne.

| Cible | Geste |
|---|---|
| Une entrée ou un réglage | Clic droit dessus dans l'Inspecteur : **MIDI Learn**. Ou, dans le graphe, clic droit sur le titre du nœud : **MIDI Learn sur une entrée**. |
| Un fader | En mode Performance, **M** sous le fader. |
| Un pad | En mode Performance, clic droit sur le pad : **MIDI Learn**. |
| Allumer un nœud | **M** dans le Rack d'effets (F9). Un appui l'allume, le suivant l'éteint. |

Un fader ou un pad ainsi relié ne répond qu'en mode Performance.

![MIDI Learn, au clic droit sur une entrée.](../images/inspector_menu.webp)
*MIDI Learn, au clic droit sur une entrée.*

## Ajuster une liaison

**Connecter > Mapping MIDI** liste les liaisons. Pour une entrée, **Min** et **Max** donnent les valeurs aux deux bouts de la course. **X** supprime la liaison, comme **Effacer la liaison MIDI** au clic droit dans l'Inspecteur. **Effacer toutes les liaisons** les supprime toutes, sans retour possible ; dans le menu **Connecter**, il le fait sans demander.

En haut, choisis un numéro, puis clique sur **Lier un fader** (1 à 8) ou **Lier un pad** (un pad, 1 à 16) : le prochain bouton bougé lui est relié.

![Les liaisons MIDI.](../images/p_midi_mapping.webp)
*Les liaisons MIDI.*

Les liaisons sont gardées dans le projet. Pour les reprendre ailleurs : **Connecter > Enregistrer le mapping sous...**, en gardant le dossier proposé, puis **Charger un mapping**. Les liaisons du panneau Liaisons n'y sont pas.

BBFx est livré avec trois mappings : `apc_mini`, `launchpad` et `nanokontrol2`. Chacun relie ce contrôleur aux faders et aux pads du [mode Performance](performance.md). Charger un mapping remplace toutes les liaisons de **Mapping MIDI**.

## Aller plus loin avec le panneau Liaisons

**Affichage > Liaisons** (Ctrl+Maj+L) relie les entrées aux boutons MIDI et aux [manettes](manettes.md). Sa liste est à part : les liaisons faites par **MIDI Learn** n'y sont pas.

![Le panneau Liaisons.](../images/p_learn_panel.webp)
*Le panneau Liaisons.*

- **Lier** relie une ligne. **Effacer** prend ensuite sa place : il défait la liaison, pour en apprendre une autre.
- **Nombre**, **Entier**, **Oui/non** et **Déclencheur** choisissent les sortes de lignes montrées. Tout en bas, les lignes `performance` sont les faders et les pads du [mode Performance](performance.md).
- Un bouton MIDI donne ici de 0 à 1. **Échelle** multiplie cette valeur, **Décalage** s'y ajoute, **Inverser** donne 1 moins le résultat.
- La liaison retient aussi le canal et l'appareil : deux faders de même numéro, sur deux canaux, restent distincts. Une liaison d'un projet d'avant la 3.9 répond à tous les canaux.
- **Tout lier d'un coup** fait apprendre les lignes montrées l'une après l'autre : pour chacune, bouge une commande de la manette ou du contrôleur. Une commande déjà donnée ne compte plus. **Échap** ou **Annuler** arrête.

Une touche du clavier ne s'y relie pas : elle peut seulement allumer un nœud, dans le [Rack d'effets](manettes.md#allumer-des-nœuds-avec-un-bouton).

## Dans le graphe

- [Entrée MIDI](../reference/noeuds-entrees.md#entrée-midi-midiinputnode) donne les notes, huit boutons, la molette et l'horloge reçue.
- [Sortie MIDI](../reference/noeuds-envois.md#sortie-midi-midioutputnode) envoie des notes et des boutons, allume les voyants, ou envoie l'horloge à tes machines.

> Pour jouer sans matériel, par exemple pendant une préparation, tout se règle aussi à la souris.
