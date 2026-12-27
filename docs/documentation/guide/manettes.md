# Les manettes

Une manette PlayStation, Xbox, Switch Pro ou compatible devient un contrôleur : sticks, gâchettes, boutons et, selon le modèle, gyroscope, pavé tactile, vibrations et lumière.

## Brancher

Branche la manette, puis ouvre **Connect > Gamepad...** (Ctrl+Shift+G). Avec plusieurs manettes, les liaisons n'écoutent que la première. Pour une autre, pose un `GamepadNode` et change son **Gamepad Index** : 1 pour la deuxième.

![Une manette branchée : le stick gauche est poussé à droite.](../images/p_gamepad.webp)
*Une manette branchée : le stick gauche est poussé à droite.*

Avec une manette, le panneau montre chaque commande en direct et propose :

- des essais de vibration (**Rumble test**, **Trigger rumble test** pour les gâchettes, **Stop rumble** pour arrêter) et de lumière (**LED cycle 3s**) ;
- **Calibrate gyro** : pose la manette à plat, clique, et n'y touche plus pendant trois secondes ;
- **Last control moved** : le nom de la dernière commande touchée ;
- **Mapping preset** : des liaisons toutes prêtes, décrites ci-dessous.

> Ces écrans ont été vus avec une manette simulée. Les vibrations, le gyroscope et la lumière n'ont pas été essayés sur une vraie manette.

## Jouer tout de suite

**Mapping preset** relie la manette aux faders et aux pads du [mode Performance](performance.md). Choisis ton modèle, clique sur **Apply preset**, donne des entrées aux faders et des actions aux pads, et joue. Les liaisons de manette déjà faites dans le Learn Panel sont remplacées.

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

1. Ouvre **View > Learn Panel** (Ctrl+Shift+L).
2. Clique sur **Learn** en face de l'entrée à commander.
3. Bouge le stick ou appuie sur le bouton. La liaison est faite.

![Le stick gauche commande la rotation du cube.](../images/p_learn_manette.webp)
*Le stick gauche commande la rotation du cube.*

Un stick donne de -1 à 1, une gâchette de 0 à 1. **Scale** multiplie cette valeur, **Offset** s'y ajoute. Une rotation se compte en degrés : fais **Ctrl + clic** sur **Scale** et écris 180, sinon l'objet ne tourne que d'un degré.

## Dans le graphe

- [GamepadNode](../reference/noeuds-entrees.md#gamepadnode) donne toutes les commandes en sorties : les sticks de -1 à 1 (-1 à gauche et en haut), les gâchettes de 0 à 1, les boutons 0 ou 1.
- [JoystickRouterNode](../reference/noeuds-entrees.md#joystickrouternode) laisse passer un stick seulement tant qu'un bouton est tenu, ou transforme un bouton en interrupteur.

Exemple, un objet qui tourne avec le stick gauche : relie `leftStickX` à l'entrée `in` d'un `MapperNode`, puis sa sortie `out` à `rotation.y` de l'objet. Dans l'Inspector du `MapperNode`, mets `in_min` à -1, `out_min` à -180 et `out_max` à 180.

## Allumer des nœuds avec un bouton

L'**Effect Rack** (F9) liste les nœuds. Trois lettres les relient à une commande :

- **M** : un bouton MIDI ;
- **K** : une touche du clavier. Appuie dessus juste après. Évite Espace, F1 à F9, F11, + et - : elles gardent leur rôle. Une autre touche perd le sien ;
- **G** : un bouton de manette. Appuie dessus juste après. Les sticks et les gâchettes ne conviennent pas.

Un appui allume le nœud, le suivant l'éteint.

![L'Effect Rack.](../images/p_effect_rack.webp)
*L'Effect Rack.*

L'exemple technique `demo_anim_joystick` fait marcher un personnage au stick gauche.
