# Nœuds : les envois (MIDI, OSC, DMX, partage d'image)

Catégorie **Sortie** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Partage d'image](#partage-dimage-textureshareoutputnode), [Sortie Art-Net](#sortie-art-net-artnetoutputnode), [Sortie MIDI](#sortie-midi-midioutputnode), [Sortie NDI](#sortie-ndi-ndioutputnode), [Sortie OSC](#sortie-osc-oscoutputnode), [Sortie Spout](#sortie-spout-spoutoutputnode), [Vidéo vers LED (Art-Net)](#vidéo-vers-led-art-net-artnetvideomappernode).

## Partage d'image (TextureShareOutputNode)

Prévu pour partager l'image avec les autres logiciels du même ordinateur, comme le SpoutOutputNode. **Le partage d'image n'est pas inclus dans BBFx** : rien ne part. Éteint d'office.

> Ce nœud est éteint à sa création.

### Entrées du nœud Partage d'image

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Allumé | `enabled` | `0` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Partage d'image

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Nom de la source | `source_name` | texte | `BBFx Output` | Nom sous lequel les autres logiciels voient cette image. |
| Largeur | `width` | entier de `64` à `7680` | `1920` | Largeur de l'image, en pixels. |
| Hauteur | `height` | entier de `64` à `4320` | `1080` | Hauteur de l'image, en pixels. |

## Sortie Art-Net (ArtnetOutputNode)

Commande des projecteurs DMX par le réseau (Art-Net), au plus 44 fois par seconde.

### Entrées du nœud Sortie Art-Net

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Canal 1 | `ch1` | `0` | `0` à `1` | Canal 1, de 0 à 1. |
| Canal 2 | `ch2` | `0` | `0` à `1` | Canal 2, de 0 à 1. |
| Canal 3 | `ch3` | `0` | `0` à `1` | Canal 3, de 0 à 1. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Sortie Art-Net

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Adresse IP | `dest_ip` | texte | `2.0.0.1` | Adresse du boîtier Art-Net. |
| Univers | `universe` | entier de `0` à `32767` | `0` | Univers envoyé. |
| Nombre de canaux | `channel_count` | entier de `1` à `512` | `3` | Nombre de canaux envoyés ; il y a une entrée par canal. |

## Sortie MIDI (MidiOutputNode)

Envoie des notes, des contrôleurs ou une horloge à un appareil MIDI.

### Entrées du nœud Sortie MIDI

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Tempo (BPM) | `bpm` | `120` | `0` à `240` | Tempo envoyé en horloge maître, de 20 à 300. |
| Numéro de CC | `cc_number` | `0` | `0` à `1` | Numéro du contrôleur. |
| Valeur du CC | `cc_value` | `0` | `0` à `1` | Valeur du contrôleur, de 0 à 1. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Note de la LED | `led_note` | `-1` | `-1` à `2` | Note d'un voyant à allumer sur l'appareil ; -1 = aucun. |
| Couleur de la LED | `led_velocity` | `0` | `0` à `1` | Couleur ou force du voyant. |
| Note | `note` | `60` | `0` à `120` | Numéro de la note. |
| Envoyer le CC | `send_cc` | `0` | `0` à `1` | Le passage de 0 à 1 envoie le contrôleur. |
| Envoyer la note | `send_note` | `0` | `0` à `1` | Le passage de 0 à 1 envoie la note, le retour à 0 l'arrête. |
| Vélocité | `velocity` | `100` | `0` à `200` | Force de la note, de 0 à 127. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Sortie MIDI

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Canal | `channel` | entier de `1` à `16` | `1` | Canal, de 1 à 16. |
| Mode | `mode` | entier de `0` à `1` | `0` | 0 = notes et contrôleurs, 1 = horloge maître. |
| Appareil | `output_device` | entier de `0` à `15` | `0` | Numéro de la sortie MIDI, à partir de 0. |

## Sortie NDI (NdiOutputNode)

Prévu pour envoyer l'image sur le réseau en NDI. **NDI n'est pas inclus dans BBFx** : rien ne part, et le nœud l'écrit dans l'Inspecteur.

### Entrées du nœud Sortie NDI

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Sortie NDI

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Nom de la source | `source_name` | texte | `BBFx Output` | Nom sous lequel les autres logiciels voient cette image. |
| Largeur | `width` | entier de `320` à `3840` | `1920` | Largeur de l'image, en pixels. |
| Hauteur | `height` | entier de `240` à `2160` | `1080` | Hauteur de l'image, en pixels. |
| Images par seconde | `fps` | entier de `1` à `60` | `30` | Images envoyées par seconde. |

## Sortie OSC (OscOutputNode)

Envoie jusqu'à huit valeurs en OSC, quand elles changent.

### Entrées du nœud Sortie OSC

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Envoyer | `send` | `0` | `0` à `1` | Le passage de 0 à 1 envoie tout de suite. |
| Valeur 1 | `value1` | `0` | `0` à `1` | Première valeur envoyée. |
| Valeur 2 | `value2` | `0` | `0` à `1` | Deuxième valeur. |
| Valeur 3 | `value3` | `0` | `0` à `1` | Troisième valeur. |
| Valeur 4 | `value4` | `0` | `0` à `1` | Quatrième valeur. |
| Valeur 5 | `value5` | `0` | `0` à `1` | Cinquième valeur. |
| Valeur 6 | `value6` | `0` | `0` à `1` | Sixième valeur. |
| Valeur 7 | `value7` | `0` | `0` à `1` | Septième valeur. |
| Valeur 8 | `value8` | `0` | `0` à `1` | Huitième valeur. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Sortie OSC

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Adresse IP | `target_ip` | texte | `127.0.0.1` | Adresse de l'ordinateur ou de la tablette qui reçoit. |
| Port | `target_port` | entier de `1024` à `65535` | `9001` | Port de celui qui reçoit. |
| Adresse | `address` | texte | `/bbfx/out` | Adresse OSC du message. |
| Envois par seconde | `max_rate` | entier de `1` à `120` | `60` | Nombre de messages par seconde, au plus. |

## Sortie Spout (SpoutOutputNode)

Prévu pour partager l'image avec les autres logiciels du même ordinateur, par Spout. **Le partage d'image n'est pas inclus dans BBFx** : rien ne part, et le nœud l'écrit dans l'Inspecteur dès que tu l'allumes. Éteint d'office.

> Ce nœud est éteint à sa création.

### Entrées du nœud Sortie Spout

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Allumé | `enabled` | `0` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Sortie Spout

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Nom de la source | `source_name` | texte | `BBFx Output` | Nom sous lequel les autres logiciels voient cette image. |
| Largeur | `width` | entier de `64` à `7680` | `1920` | Largeur de l'image, en pixels. |
| Hauteur | `height` | entier de `64` à `4320` | `1080` | Hauteur de l'image, en pixels. |

## Vidéo vers LED (Art-Net) (ArtnetVideoMapperNode)

Envoie une image sur un mur ou un ruban de LED, par Art-Net. Chaque univers porte jusqu'à 170 LED RGB.

### Entrées du nœud Vidéo vers LED (Art-Net)

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Texture source | `source_texture` | aucun lien | lien | Lien vers le nœud qui produit l'image. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Vidéo vers LED (Art-Net)

| Sortie | Nom technique | Rôle |
|---|---|---|
| Paquets envoyés | `packet_count` | Nombre d'univers envoyés pour chaque image. |

### Réglages du nœud Vidéo vers LED (Art-Net)

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Adresse IP | `target_ip` | texte | `255.255.255.255` | Adresse du contrôleur de LED ; l'adresse d'office parle à tout le réseau. |
| Premier univers | `start_universe` | entier de `0` à `32767` | `0` | Premier univers utilisé. |
| Câblage des LED | `pixel_layout` | choix : Lignes, toutes dans le même sens (`linear_horizontal`), Colonnes, toutes dans le même sens (`linear_vertical`), Lignes en serpentin (`serpentine_horizontal`), Colonnes en serpentin (`serpentine_vertical`), Matrice (`matrix`) | Lignes, toutes dans le même sens | Sens du câblage : en lignes (linear_horizontal), en colonnes (linear_vertical), en zigzag (serpentine_horizontal, serpentine_vertical). matrix fait comme linear_horizontal. |
| LED en largeur | `pixel_count_x` | entier de `1` à `512` | `16` | Nombre de LED en largeur. |
| LED en hauteur | `pixel_count_y` | entier de `1` à `512` | `1` | Nombre de LED en hauteur. |
| Ordre des couleurs | `pixel_format` | choix : `RGB`, `RGBW`, `BGR` | RGB | Ordre des couleurs : RGB, RGBW ou BGR. |
| Gamma | `gamma` | nombre de `0.5` à `3` | `2.2` | Correction de luminosité des LED. |
| Envois par seconde | `readback_rate_hz` | entier de `1` à `60` | `30` | Nombre d'images envoyées par seconde. |
