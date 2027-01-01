# Nœuds : les entrées (MIDI, OSC, DMX, manettes)

Catégorie **Entrées** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Aiguillage de manette](#aiguillage-de-manette-joystickrouternode), [Entrée Art-Net](#entrée-art-net-artnetinputnode), [Entrée MIDI](#entrée-midi-midiinputnode), [Entrée OSC](#entrée-osc-oscinputnode), [Manette](#manette-gamepadnode).

## Aiguillage de manette (JoystickRouterNode)

Combine un bouton et un axe de manette : l'axe ne passe que si le bouton le permet.

### Entrées du nœud Aiguillage de manette

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Axe | `axis` | `0` | `0` à `1` | Valeur de l'axe, quand aucune manette n'est reliée. |
| Bouton | `button` | `0` | `0` à `1` | Valeur du bouton, quand aucune manette n'est reliée. |
| Manette | `gamepad` | aucun lien | lien | Lien vers un GamepadNode ; il donne alors le bouton et l'axe. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Aiguillage de manette

| Sortie | Nom technique | Rôle |
|---|---|---|
| Valeur retenue | `gated_value` | En hold_gate et scroll_gate : valeur de l'axe tant que le bouton est tenu, sinon 0. Dans les autres modes, 0. |
| Bascule | `toggled` | En toggle : passe de 0 à 1, puis de 1 à 0, à chaque appui. |
| Déclencheur | `trigger` | En press_trigger : vaut 1 sur l'image de l'appui. Dans les autres modes, 0. |

### Réglages du nœud Aiguillage de manette

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Numéro du bouton | `button_index` | entier de `0` à `13` | `0` | Bouton : 0 = A, 1 = B, 2 = X, 3 = Y, 4 et 5 = boutons au-dessus des gâchettes (gauche, droite), 6 = Back, 7 = Start, 8 et 9 = appui sur un stick (gauche, droit), 10 à 13 = croix (haut, bas, gauche, droite). |
| Numéro de l'axe | `axis_index` | entier de `0` à `5` | `0` | Axe : 0 et 1 = stick gauche (horizontal, vertical), 2 et 3 = stick droit, 4 et 5 = gâchettes (gauche, droite). |
| Mode | `mode` | choix : Tant qu'on appuie (`hold_gate`), Un coup par appui (`press_trigger`), Bascule (`toggle`), Défilement tant qu'on appuie (`scroll_gate`) | Tant qu'on appuie | Rôle du bouton : hold_gate et scroll_gate (l'axe passe tant qu'on appuie), press_trigger (impulsion à l'appui), toggle (interrupteur : un appui allume, le suivant éteint). |

## Entrée Art-Net (ArtnetInputNode)

Reçoit des canaux DMX envoyés par une console de lumière, par le réseau (Art-Net), à partir du canal 1.

> **Astuce.** Pour écouter en sACN, ou choisir le premier canal, prends le DmxInputNode.

### Entrées du nœud Entrée Art-Net

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Entrée Art-Net

| Sortie | Nom technique | Rôle |
|---|---|---|
| Âge du signal | `age` | Temps depuis la dernière réception, en secondes. -1 = personne n'envoie. |
| Canal 1 | `ch1` | Canal 1, de 0 à 1. |
| Canal 2 | `ch2` | Canal 2, de 0 à 1. |
| Canal 3 | `ch3` | Canal 3, de 0 à 1. |
| Canal 4 | `ch4` | Canal 4, de 0 à 1. |
| Canal 5 | `ch5` | Canal 5, de 0 à 1. |
| Canal 6 | `ch6` | Canal 6, de 0 à 1. |
| Canal 7 | `ch7` | Canal 7, de 0 à 1. |
| Canal 8 | `ch8` | Canal 8, de 0 à 1. |
| Signal reçu | `connected` | Vaut 1 tant que quelqu'un envoie cet univers. |

### Réglages du nœud Entrée Art-Net

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Univers | `universe` | entier de `0` à `32767` | `0` | Univers écouté, compté à partir de 0. |
| Nombre de canaux | `channel_count` | entier de `1` à `512` | `8` | Nombre de canaux lus ; il y a une sortie par canal. |
| Sans signal | `when_lost` | choix : Garde la dernière valeur (`hold`), Tout à zéro (`zero`) | Garde la dernière valeur | Quand plus rien n'arrive : hold (garde la dernière valeur) ou zero (tout à zéro). |

## Entrée MIDI (MidiInputNode)

Reçoit les notes, les boutons et le tempo d'un appareil MIDI.

### Entrées du nœud Entrée MIDI

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Entrée MIDI

| Sortie | Nom technique | Rôle |
|---|---|---|
| Aftertouch | `aftertouch` | Pression après l'appui, de 0 à 1. |
| Banque (LSB) | `bank_lsb` | Numéro de banque, deuxième partie. |
| Banque (MSB) | `bank_msb` | Numéro de banque, première partie. |
| CC 1 | `cc1` | Valeur du contrôleur choisi par `cc1_number`, de 0 à 1. |
| CC 2 | `cc2` | Valeur du contrôleur choisi par `cc2_number`, de 0 à 1. |
| CC 3 | `cc3` | Valeur du contrôleur choisi par `cc3_number`, de 0 à 1. |
| CC 4 | `cc4` | Valeur du contrôleur choisi par `cc4_number`, de 0 à 1. |
| CC 5 | `cc5` | Valeur du contrôleur choisi par `cc5_number`, de 0 à 1. |
| CC 6 | `cc6` | Valeur du contrôleur choisi par `cc6_number`, de 0 à 1. |
| CC 7 | `cc7` | Valeur du contrôleur choisi par `cc7_number`, de 0 à 1. |
| CC 8 | `cc8` | Valeur du contrôleur choisi par `cc8_number`, de 0 à 1. |
| Numéro de CC | `cc_number` | Numéro du dernier contrôleur bougé. |
| Valeur du CC | `cc_value` | Valeur du dernier contrôleur bougé, de 0 à 1. |
| Horloge : battement | `clock_beat` | Impulsion à chaque battement de l'horloge MIDI. |
| Horloge : tempo | `clock_bpm` | Tempo de l'horloge MIDI. |
| Horloge : impulsion | `clock_pulse` | Impulsion à chaque signal d'horloge MIDI (24 par battement). |
| Appui | `gate` | Passe à 1 quand une note est jouée, et à 0 dès qu'une note est relâchée. |
| Note | `note` | Numéro de la dernière note jouée. |
| Pitch bend | `pitch_bend` | Molette de hauteur, de -1 à 1. |
| Programme | `program` | Dernier numéro de programme reçu. |
| Lecture reçue | `transport` | Vaut 1 entre le départ et l'arrêt reçus. |
| Note 1 | `trig1` | Vaut 1 tant que la note `trig1_note` est tenue. |
| Note 2 | `trig2` | Vaut 1 tant que la note `trig2_note` est tenue. |
| Note 3 | `trig3` | Vaut 1 tant que la note `trig3_note` est tenue. |
| Note 4 | `trig4` | Vaut 1 tant que la note `trig4_note` est tenue. |
| Vélocité | `velocity` | Force de la dernière note, de 0 à 1 ; 0 dès qu'une note est relâchée. |

### Réglages du nœud Entrée MIDI

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Canal | `channel` | entier de `0` à `16` | `0` | Canal écouté, de 1 à 16 ; 0 = tous. |
| CC 1 : numéro | `cc1_number` | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc1` ; -1 = aucun. |
| CC 2 : numéro | `cc2_number` | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc2`. |
| CC 3 : numéro | `cc3_number` | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc3`. |
| CC 4 : numéro | `cc4_number` | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc4`. |
| CC 5 : numéro | `cc5_number` | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc5`. |
| CC 6 : numéro | `cc6_number` | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc6`. |
| CC 7 : numéro | `cc7_number` | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc7`. |
| CC 8 : numéro | `cc8_number` | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc8`. |
| Sorte de CC | `cc_mode` | entier de `0` à `1` | `0` | 0 = boutons à butée, 1 = boutons sans fin (1 à 63 monte, 64 à 127 descend). |
| Note 1 : numéro | `trig1_note` | entier de `-1` à `127` | `-1` | Note qui déclenche `trig1` ; -1 = toutes. |
| Note 2 : numéro | `trig2_note` | entier de `-1` à `127` | `-1` | Note qui déclenche `trig2` ; -1 = toutes. |
| Note 3 : numéro | `trig3_note` | entier de `-1` à `127` | `-1` | Note qui déclenche `trig3` ; -1 = toutes. |
| Note 4 : numéro | `trig4_note` | entier de `-1` à `127` | `-1` | Note qui déclenche `trig4` ; -1 = toutes. |

## Entrée OSC (OscInputNode)

Reçoit des messages OSC : tablette, TouchOSC, autre logiciel. Voir [les messages OSC](osc.md).

### Entrées du nœud Entrée OSC

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Entrée OSC

| Sortie | Nom technique | Rôle |
|---|---|---|
| Déclencheur | `trigger` | Vaut 1 pendant une image quand un message accepté arrive, avec ou sans valeur. |
| Valeur 1 | `value1` | Première valeur du message. |
| Valeur 2 | `value2` | Deuxième valeur. |
| Valeur 3 | `value3` | Troisième valeur. |
| Valeur 4 | `value4` | Quatrième valeur. |
| Valeur 5 | `value5` | Cinquième valeur. |
| Valeur 6 | `value6` | Sixième valeur. |
| Valeur 7 | `value7` | Septième valeur. |
| Valeur 8 | `value8` | Huitième valeur. |

### Réglages du nœud Entrée OSC

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Port | `port` | entier de `1024` à `65535` | `9000` | Port réseau écouté. |
| Adresse | `address` | texte | `/bbfx/*` | Adresses acceptées. `*` remplace n'importe quelle suite, `?` un caractère. |

## Manette (GamepadNode)

Toutes les commandes d'une manette, en sorties. Les boutons valent 0 ou 1, les sticks vont de -1 à 1, les gâchettes de 0 à 1.

### Entrées du nœud Manette

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Manette

| Sortie | Nom technique | Rôle |
|---|---|---|
| Accélération X | `accelX` | Accéléromètre, axe X, en mètres par seconde au carré. |
| Accélération Y | `accelY` | Accéléromètre, axe Y, en mètres par seconde au carré : 9,8 environ quand la manette est posée à plat. |
| Accélération Z | `accelZ` | Accéléromètre, axe Z, en mètres par seconde au carré. |
| Bouton Back | `back` | Bouton Back, Select ou Share. |
| Batterie (%) | `batteryPercent` | Charge de la batterie, de 0 à 1. Négatif quand la manette ne la donne pas. |
| Bouton A | `buttonA` | Bouton du bas (A ou croix). |
| Bouton B | `buttonB` | Bouton de droite (B ou rond). |
| Bouton X | `buttonX` | Bouton de gauche (X ou carré). |
| Bouton Y | `buttonY` | Bouton du haut (Y ou triangle). |
| Croix : bas | `dpadDown` | Croix, bas. |
| Croix : gauche | `dpadLeft` | Croix, gauche. |
| Croix : droite | `dpadRight` | Croix, droite. |
| Croix : haut | `dpadUp` | Croix, haut. |
| Gyroscope X | `gyroX` | Gyroscope, axe X, en degrés par seconde. |
| Gyroscope Y | `gyroY` | Gyroscope, axe Y, en degrés par seconde. |
| Gyroscope Z | `gyroZ` | Gyroscope, axe Z, en degrés par seconde. |
| Bouton LB | `leftBumper` | Bouton au-dessus de la gâchette gauche. |
| Clic du stick gauche | `leftStickBtn` | Appui sur le stick gauche. |
| Stick gauche X | `leftStickX` | Stick gauche, horizontal. |
| Stick gauche Y | `leftStickY` | Stick gauche, vertical : -1 en haut, 1 en bas. |
| Gâchette gauche | `leftTrigger` | Gâchette gauche. |
| Bouton RB | `rightBumper` | Bouton au-dessus de la gâchette droite. |
| Clic du stick droit | `rightStickBtn` | Appui sur le stick droit. |
| Stick droit X | `rightStickX` | Stick droit, horizontal. |
| Stick droit Y | `rightStickY` | Stick droit, vertical : -1 en haut, 1 en bas. |
| Gâchette droite | `rightTrigger` | Gâchette droite. |
| Départ | `start` | Bouton Start. |
| Doigt 1 posé | `touchpad0Down` | Vaut 1 quand le premier doigt touche le pavé. |
| Doigt 1 X | `touchpad0X` | Pavé tactile, premier doigt : 0 à gauche, 1 à droite. |
| Doigt 1 Y | `touchpad0Y` | Pavé tactile, premier doigt : 0 en haut, 1 en bas. |
| Doigt 2 posé | `touchpad1Down` | Vaut 1 quand le deuxième doigt touche le pavé. |
| Doigt 2 X | `touchpad1X` | Pavé tactile, deuxième doigt : 0 à gauche, 1 à droite. |
| Doigt 2 Y | `touchpad1Y` | Pavé tactile, deuxième doigt : 0 en haut, 1 en bas. |

### Réglages du nœud Manette

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Numéro de manette | `gamepad_index` | entier de `0` à `7` | `0` | Numéro de la manette, à partir de 0. |
