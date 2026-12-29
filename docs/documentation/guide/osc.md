# L'OSC

L'OSC envoie des messages par le réseau : depuis une tablette, un téléphone, TouchOSC ou un autre logiciel.

## Recevoir

1. Crée un nœud **Entrée OSC**. Il écoute le port **9000**.
2. Mets la tablette et l'ordinateur sur le même réseau. Dans ton application, écris l'adresse de l'ordinateur et le port 9000. Pour trouver cette adresse, tape `ipconfig` dans l'invite de commandes de Windows : c'est la ligne « Adresse IPv4 ». Sous Linux, tape `hostname -I`.
3. Bouge un bouton, puis ouvre **Connecter > Messages OSC** : les adresses reçues s'y rangent en branches. Déplie une branche et clique sur une adresse : elle est copiée.
4. Dans l'Inspecteur du nœud, colle l'adresse dans **Adresse**.
5. Relie **Valeur 1** à l'entrée de ton choix. Un fader envoie souvent de 0 à 1 : pour une position ou une rotation, passe par un nœud [Conversion de plage](../reference/noeuds-calcul.md#conversion-de-plage-mappernode).

![Quatre adresses reçues, dans deux branches à déplier.](../images/p_osc_browser.webp)
*Quatre adresses reçues, dans deux branches à déplier.*

Dans une adresse, `*` remplace n'importe quelle suite : `/salon/*` reçoit `/salon/bouton` et `/salon/fader`, mais dans la même sortie **Valeur 1**. Pour les séparer, crée un nœud **Entrée OSC** par adresse, sur le même port.

> À la première écoute, Windows peut demander d'autoriser BBFx sur le réseau. Accepte pour le réseau privé.

## Commander BBFx directement

Certaines adresses agissent sans rien relier :

| Message | Effet |
|---|---|
| `/bbfx/play` | Lance la lecture. Avec la valeur 0 : la met en pause. |
| `/bbfx/stop` | Arrête et revient au début. |
| `/bbfx/scene "nave"` | Montre une [scène](scenes-partition.md). |
| `/bbfx/section "Final"` | Va à une section, à la fin de la mesure. |
| `/bbfx/bpm 128` | Change le tempo. |
| `/bbfx/set/cube/position.y 12` | Met à 12 l'entrée **Place Y** du nœud nommé `cube`. |
| `/bbfx/preset/load/galaxy` | Ajoute un preset. |
| `/bbfx/node/enable/cube` | Allume un nœud. |
| `/bbfx/node/disable/cube` | L'éteint. |

Il faut un nœud **Entrée OSC** dans la scène, avec une adresse qui les laisse passer. Celle d'office, `/bbfx/*`, convient.

> La commande de preset agit à chaque message, quelle que soit sa valeur. Règle ton bouton pour n'envoyer qu'à l'appui : s'il envoie aussi au relâchement, le preset s'ajoute deux fois.

## Envoyer

Un nœud [Sortie OSC](../reference/noeuds-envois.md#sortie-osc-oscoutputnode) envoie un message de huit valeurs, **Valeur 1** à **Valeur 8**, dès que l'une d'elles change. Les entrées non reliées partent aussi, à 0 d'office. Règle l'adresse IP, le port et l'adresse du message.

Le détail est dans [les messages OSC](../reference/osc.md).
