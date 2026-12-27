# Nœuds : les entrées (MIDI, OSC, DMX, manettes)

Catégorie **Input** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [ArtnetInputNode](#artnetinputnode), [GamepadNode](#gamepadnode), [JoystickRouterNode](#joystickrouternode), [MidiInputNode](#midiinputnode), [OscInputNode](#oscinputnode).

## ArtnetInputNode

Reçoit des canaux DMX envoyés par une console de lumière, par le réseau (Art-Net).

### Entrées de ArtnetInputNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de ArtnetInputNode

| Sortie | Rôle |
|---|---|
| `ch1` | Canal 1, de 0 à 1. |
| `ch2` | Canal 2, de 0 à 1. |
| `ch3` | Canal 3, de 0 à 1. |
| `ch4` | Canal 4, de 0 à 1. |
| `ch5` | Canal 5, de 0 à 1. |
| `ch6` | Canal 6, de 0 à 1. |
| `ch7` | Canal 7, de 0 à 1. |
| `ch8` | Canal 8, de 0 à 1. |

### Réglages de ArtnetInputNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `universe` | Universe | entier de `0` à `32767` | `0` | Univers écouté. |
| `channel_count` | Channel Count | entier de `1` à `512` | `8` | Nombre de canaux lus ; il y a une sortie par canal. |

## GamepadNode

Toutes les commandes d'une manette, en sorties. Les boutons valent 0 ou 1, les sticks vont de -1 à 1, les gâchettes de 0 à 1.

### Entrées de GamepadNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de GamepadNode

| Sortie | Rôle |
|---|---|
| `accelX` | Accéléromètre, axe X, en mètres par seconde au carré. |
| `accelY` | Accéléromètre, axe Y, en mètres par seconde au carré : 9,8 environ quand la manette est posée à plat. |
| `accelZ` | Accéléromètre, axe Z, en mètres par seconde au carré. |
| `back` | Bouton Back, Select ou Share. |
| `batteryPercent` | Charge de la batterie, de 0 à 1. Négatif quand la manette ne la donne pas. |
| `buttonA` | Bouton du bas (A ou croix). |
| `buttonB` | Bouton de droite (B ou rond). |
| `buttonX` | Bouton de gauche (X ou carré). |
| `buttonY` | Bouton du haut (Y ou triangle). |
| `dpadDown` | Croix, bas. |
| `dpadLeft` | Croix, gauche. |
| `dpadRight` | Croix, droite. |
| `dpadUp` | Croix, haut. |
| `gyroX` | Gyroscope, axe X, en degrés par seconde. |
| `gyroY` | Gyroscope, axe Y, en degrés par seconde. |
| `gyroZ` | Gyroscope, axe Z, en degrés par seconde. |
| `leftBumper` | Bouton au-dessus de la gâchette gauche. |
| `leftStickBtn` | Appui sur le stick gauche. |
| `leftStickX` | Stick gauche, horizontal. |
| `leftStickY` | Stick gauche, vertical : -1 en haut, 1 en bas. |
| `leftTrigger` | Gâchette gauche. |
| `rightBumper` | Bouton au-dessus de la gâchette droite. |
| `rightStickBtn` | Appui sur le stick droit. |
| `rightStickX` | Stick droit, horizontal. |
| `rightStickY` | Stick droit, vertical : -1 en haut, 1 en bas. |
| `rightTrigger` | Gâchette droite. |
| `start` | Bouton Start. |
| `touchpad0Down` | Vaut 1 quand le premier doigt touche le pavé. |
| `touchpad0X` | Pavé tactile, premier doigt : 0 à gauche, 1 à droite. |
| `touchpad0Y` | Pavé tactile, premier doigt : 0 en haut, 1 en bas. |
| `touchpad1Down` | Vaut 1 quand le deuxième doigt touche le pavé. |
| `touchpad1X` | Pavé tactile, deuxième doigt : 0 à gauche, 1 à droite. |
| `touchpad1Y` | Pavé tactile, deuxième doigt : 0 en haut, 1 en bas. |

### Réglages de GamepadNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `gamepad_index` | Gamepad Index | entier de `0` à `7` | `0` | Numéro de la manette, à partir de 0. |

## JoystickRouterNode

Combine un bouton et un axe de manette : l'axe ne passe que si le bouton le permet.

### Entrées de JoystickRouterNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `axis` | `0` | `0` à `1` | Valeur de l'axe, quand aucune manette n'est reliée. |
| `button` | `0` | `0` à `1` | Valeur du bouton, quand aucune manette n'est reliée. |
| `gamepad` | aucun lien | lien | Lien vers un GamepadNode ; il donne alors le bouton et l'axe. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de JoystickRouterNode

| Sortie | Rôle |
|---|---|
| `gated_value` | En hold_gate et scroll_gate : valeur de l'axe tant que le bouton est tenu, sinon 0. Dans les autres modes, 0. |
| `toggled` | En toggle : passe de 0 à 1, puis de 1 à 0, à chaque appui. |
| `trigger` | En press_trigger : vaut 1 sur l'image de l'appui. Dans les autres modes, 0. |

### Réglages de JoystickRouterNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `button_index` | Button | entier de `0` à `13` | `0` | Bouton : 0 = A, 1 = B, 2 = X, 3 = Y, 4 et 5 = boutons au-dessus des gâchettes (gauche, droite), 6 = Back, 7 = Start, 8 et 9 = appui sur un stick (gauche, droit), 10 à 13 = croix (haut, bas, gauche, droite). |
| `axis_index` | Axis | entier de `0` à `5` | `0` | Axe : 0 et 1 = stick gauche (horizontal, vertical), 2 et 3 = stick droit, 4 et 5 = gâchettes (gauche, droite). |
| `mode` | Mode | choix : `hold_gate`, `press_trigger`, `toggle`, `scroll_gate` | `hold_gate` | Rôle du bouton : hold_gate et scroll_gate (l'axe passe tant qu'on appuie), press_trigger (impulsion à l'appui), toggle (interrupteur : un appui allume, le suivant éteint). |

## MidiInputNode

Reçoit les notes, les boutons et le tempo d'un appareil MIDI.

### Entrées de MidiInputNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de MidiInputNode

| Sortie | Rôle |
|---|---|
| `aftertouch` | Pression après l'appui, de 0 à 1. |
| `bank_lsb` | Numéro de banque, deuxième partie. |
| `bank_msb` | Numéro de banque, première partie. |
| `cc1` | Contrôleur 1, de 0 à 1. |
| `cc2` | Contrôleur 2, de 0 à 1. |
| `cc3` | Contrôleur 3, de 0 à 1. |
| `cc4` | Contrôleur 4, de 0 à 1. |
| `cc5` | Contrôleur 5, de 0 à 1. |
| `cc6` | Contrôleur 6, de 0 à 1. |
| `cc7` | Contrôleur 7, de 0 à 1. |
| `cc8` | Contrôleur 8, de 0 à 1. |
| `cc_number` | Numéro du dernier contrôleur bougé. |
| `cc_value` | Valeur du dernier contrôleur bougé, de 0 à 1. |
| `clock_beat` | Impulsion à chaque battement de l'horloge MIDI. |
| `clock_bpm` | Tempo de l'horloge MIDI. |
| `clock_pulse` | Impulsion à chaque signal d'horloge MIDI (24 par battement). |
| `gate` | Passe à 1 quand une note est jouée, et à 0 dès qu'une note est relâchée. |
| `note` | Numéro de la dernière note jouée. |
| `pitch_bend` | Molette de hauteur, de -1 à 1. |
| `program` | Dernier numéro de programme reçu. |
| `transport` | Vaut 1 entre le départ et l'arrêt reçus. |
| `trig1` | Vaut 1 tant que la note `trig1_note` est tenue. |
| `trig2` | Vaut 1 tant que la note `trig2_note` est tenue. |
| `trig3` | Vaut 1 tant que la note `trig3_note` est tenue. |
| `trig4` | Vaut 1 tant que la note `trig4_note` est tenue. |
| `velocity` | Force de la dernière note, de 0 à 1 ; 0 dès qu'une note est relâchée. |

### Réglages de MidiInputNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `channel` | Channel (0=omni) | entier de `0` à `16` | `0` | Canal écouté, de 1 à 16 ; 0 = tous. |
| `cc1_number` | CC1 Number (-1=off) | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc1` ; -1 = aucun. |
| `cc2_number` | CC2 Number (-1=off) | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc2`. |
| `cc3_number` | CC3 Number (-1=off) | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc3`. |
| `cc4_number` | CC4 Number (-1=off) | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc4`. |
| `cc5_number` | CC5 Number (-1=off) | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc5`. |
| `cc6_number` | CC6 Number (-1=off) | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc6`. |
| `cc7_number` | CC7 Number (-1=off) | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc7`. |
| `cc8_number` | CC8 Number (-1=off) | entier de `-1` à `127` | `-1` | Numéro du contrôleur lu par `cc8`. |
| `cc_mode` | CC Mode (0=abs, 1=relative) | entier de `0` à `1` | `0` | 0 = boutons à butée, 1 = boutons sans fin (1 à 63 monte, 64 à 127 descend). |
| `trig1_note` | Trig1 Note (-1=any) | entier de `-1` à `127` | `-1` | Note qui déclenche `trig1` ; -1 = toutes. |
| `trig2_note` | Trig2 Note (-1=any) | entier de `-1` à `127` | `-1` | Note qui déclenche `trig2` ; -1 = toutes. |
| `trig3_note` | Trig3 Note (-1=any) | entier de `-1` à `127` | `-1` | Note qui déclenche `trig3` ; -1 = toutes. |
| `trig4_note` | Trig4 Note (-1=any) | entier de `-1` à `127` | `-1` | Note qui déclenche `trig4` ; -1 = toutes. |

## OscInputNode

Reçoit des messages OSC : tablette, TouchOSC, autre logiciel. Voir [les messages OSC](osc.md).

### Entrées de OscInputNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de OscInputNode

| Sortie | Rôle |
|---|---|
| `trigger` | Vaut 1 pendant une image quand un message accepté arrive, avec ou sans valeur. |
| `value1` | Première valeur du message. |
| `value2` | Deuxième valeur. |
| `value3` | Troisième valeur. |
| `value4` | Quatrième valeur. |
| `value5` | Cinquième valeur. |
| `value6` | Sixième valeur. |
| `value7` | Septième valeur. |
| `value8` | Huitième valeur. |

### Réglages de OscInputNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `port` | UDP Port | entier de `1024` à `65535` | `9000` | Port réseau écouté. |
| `address` | Address Filter | texte | `/bbfx/*` | Adresses acceptées. `*` remplace n'importe quelle suite, `?` un caractère. |
