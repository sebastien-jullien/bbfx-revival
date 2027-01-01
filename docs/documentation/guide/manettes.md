# Les manettes

Une manette PlayStation, Xbox, Switch Pro ou compatible devient un contrôleur : sticks, gâchettes, boutons et, selon le modèle, gyroscope, pavé tactile, vibrations et lumière.

## Brancher

Branche la manette, puis ouvre **Connecter > Manette...** (Ctrl+Maj+G). Avec plusieurs manettes, les liaisons n'écoutent que la première. Pour une autre, pose un nœud **Manette** et change son **Numéro de manette** : 1 pour la deuxième.

![Une manette branchée : le stick gauche est poussé à droite.](../images/p_gamepad.webp)
*Une manette branchée : le stick gauche est poussé à droite.*

Avec une manette, le panneau montre chaque commande en direct et propose :

- des essais de vibration (**Essayer la vibration**, **Essayer la vibration des gâchettes** pour les gâchettes, **Arrêter la vibration** pour arrêter) et de lumière (**Faire défiler les couleurs (3 s)**) ;
- **Calibrer le gyroscope** : pose la manette à plat, clique, et n'y touche plus pendant trois secondes ;
- **Dernière commande bougée** : le nom de la dernière commande touchée ;
- **Mapping prêt à l'emploi** : des liaisons toutes prêtes, décrites ci-dessous.

> Ces écrans ont été vus avec une manette simulée. Les vibrations, le gyroscope et la lumière n'ont pas été essayés sur une vraie manette.

## Jouer tout de suite

**Mapping prêt à l'emploi** relie la manette aux faders et aux pads du [mode Performance](performance.md). Choisis ton modèle, clique sur **Appliquer le mapping**, donne des entrées aux faders et des actions aux pads, et joue. Les liaisons de manette déjà faites dans le panneau Liaisons sont remplacées.

| Commande | PS5 | Xbox | Switch Pro |
|---|---|---|---|
| Stick gauche | faders 3 et 4 | faders 1 et 2 | faders 1 et 2 |
| Stick droit | faders 5 et 6 | faders 3 et 4 | faders 3 et 4 |
| Gâchettes | faders 1 et 2 | faders 5 et 6 | pads 11 et 12 |
| Boutons de droite : bas, droite, gauche, haut | pads 1 à 4 | pads 1 à 4 | pads 1 à 4 |
| Croix : haut, droite, bas, gauche | pads 5 à 8 | | pads 5 à 8 |
| Boutons du dessus | | pads 5 et 6 | pads 9 et 10 |

Pour un stick, le premier fader suit la gauche et la droite, le second le haut et le bas. Seul un mouvement déplace un fader : au départ, il reste où il est. Quand tu relâches un stick, ses faders reviennent au milieu ; une gâchette ramène le sien à zéro.

## Relier une commande à une entrée

1. Ouvre **Affichage > Liaisons** (Ctrl+Maj+L).
2. Clique sur **Lier** en face de l'entrée à commander.
3. Bouge le stick ou appuie sur le bouton. La liaison est faite.

![Le stick gauche commande la rotation du cube.](../images/p_learn_manette.webp)
*Le stick gauche commande la rotation du cube.*

Un stick donne de -1 à 1, une gâchette de 0 à 1. **Échelle** multiplie cette valeur, **Décalage** s'y ajoute. Une rotation se compte en degrés : fais **Ctrl + clic** sur **Échelle** et écris 180, sinon l'objet ne tourne que d'un degré.

## Dans le graphe

- [Manette](../reference/noeuds-entrees.md#manette-gamepadnode) donne toutes les commandes en sorties : les sticks de -1 à 1 (-1 à gauche et en haut), les gâchettes de 0 à 1, les boutons 0 ou 1.
- [Aiguillage de manette](../reference/noeuds-entrees.md#aiguillage-de-manette-joystickrouternode) laisse passer un stick seulement tant qu'un bouton est tenu, ou transforme un bouton en interrupteur.

Exemple, un objet qui tourne avec le stick gauche : relie **Stick gauche X** à l'**Entrée** d'un nœud **Conversion de plage**, puis sa **Sortie** à **Rotation Y** de l'objet. Dans l'Inspecteur du nœud **Conversion de plage**, mets **Entrée : minimum** à -1, **Sortie : minimum** à -180 et **Sortie : maximum** à 180.

## Allumer des nœuds avec un bouton

Le **Rack d'effets** (F9) liste les nœuds. Trois lettres les relient à une commande :

- **M** : un bouton MIDI ;
- **K** : une touche du clavier. Appuie dessus juste après. Espace, F1 à F9, F11, +, = et - sont refusées : elles gardent leur rôle. Une autre touche perd le sien ;
- **G** : un bouton de manette. Appuie dessus juste après. Les sticks et les gâchettes ne conviennent pas.

Un appui allume le nœud, le suivant l'éteint ; Ctrl+Z ne revient pas dessus. Un clic droit sur la touche ou le bouton relié le retire.

![Le Rack d'effets.](../images/p_effect_rack.webp)
*Le Rack d'effets.*

L'exemple technique `demo_anim_joystick` fait marcher un personnage au stick gauche.
