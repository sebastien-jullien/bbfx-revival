# Nœuds : les envois (MIDI, OSC, DMX, partage d'image)

Catégorie **Output** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [ArtnetOutputNode](#artnetoutputnode), [ArtnetVideoMapperNode](#artnetvideomappernode), [MidiOutputNode](#midioutputnode), [NdiOutputNode](#ndioutputnode), [OscOutputNode](#oscoutputnode), [SpoutOutputNode](#spoutoutputnode), [TextureShareOutputNode](#textureshareoutputnode).

## ArtnetOutputNode

Commande des projecteurs DMX par le réseau (Art-Net), au plus 44 fois par seconde.

### Entrées de ArtnetOutputNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `ch1` | `0` | `0` à `1` | Canal 1, de 0 à 1. |
| `ch2` | `0` | `0` à `1` | Canal 2, de 0 à 1. |
| `ch3` | `0` | `0` à `1` | Canal 3, de 0 à 1. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de ArtnetOutputNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `dest_ip` | Destination IP | texte | `2.0.0.1` | Adresse du boîtier Art-Net. |
| `universe` | Universe | entier de `0` à `32767` | `0` | Univers envoyé. |
| `channel_count` | Channel Count | entier de `1` à `512` | `3` | Nombre de canaux envoyés ; il y a une entrée par canal. |

## ArtnetVideoMapperNode

Envoie une image sur un mur ou un ruban de LED, par Art-Net. Chaque univers porte jusqu'à 170 LED RGB.

### Entrées de ArtnetVideoMapperNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `source_texture` | aucun lien | lien | Lien vers le nœud qui produit l'image. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de ArtnetVideoMapperNode

| Sortie | Rôle |
|---|---|
| `packet_count` | Nombre d'univers envoyés pour chaque image. |

### Réglages de ArtnetVideoMapperNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `target_ip` | Target IP | texte | `255.255.255.255` | Adresse du contrôleur de LED ; l'adresse d'office parle à tout le réseau. |
| `start_universe` | Start Universe | entier de `0` à `32767` | `0` | Premier univers utilisé. |
| `pixel_layout` | Pixel Layout | choix : `linear_horizontal`, `linear_vertical`, `serpentine_horizontal`, `serpentine_vertical`, `matrix` | `linear_horizontal` | Sens du câblage : en lignes (linear_horizontal), en colonnes (linear_vertical), en zigzag (serpentine_horizontal, serpentine_vertical). matrix fait comme linear_horizontal. |
| `pixel_count_x` | Pixels X | entier de `1` à `512` | `16` | Nombre de LED en largeur. |
| `pixel_count_y` | Pixels Y | entier de `1` à `512` | `1` | Nombre de LED en hauteur. |
| `pixel_format` | Pixel Format | choix : `RGB`, `RGBW`, `BGR` | `RGB` | Ordre des couleurs : RGB, RGBW ou BGR. |
| `gamma` | Gamma | nombre de `0.5` à `3` | `2.2` | Correction de luminosité des LED. |
| `readback_rate_hz` | Readback Rate (Hz) | entier de `1` à `60` | `30` | Nombre d'images envoyées par seconde. |

## MidiOutputNode

Envoie des notes, des contrôleurs ou une horloge à un appareil MIDI.

### Entrées de MidiOutputNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `bpm` | `120` | `0` à `240` | Tempo envoyé en horloge maître, de 20 à 300. |
| `cc_number` | `0` | `0` à `1` | Numéro du contrôleur. |
| `cc_value` | `0` | `0` à `1` | Valeur du contrôleur, de 0 à 1. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `led_note` | `-1` | `-1` à `2` | Note d'un voyant à allumer sur l'appareil ; -1 = aucun. |
| `led_velocity` | `0` | `0` à `1` | Couleur ou force du voyant. |
| `note` | `60` | `0` à `120` | Numéro de la note. |
| `send_cc` | `0` | `0` à `1` | Le passage de 0 à 1 envoie le contrôleur. |
| `send_note` | `0` | `0` à `1` | Le passage de 0 à 1 envoie la note, le retour à 0 l'arrête. |
| `velocity` | `100` | `0` à `200` | Force de la note, de 0 à 127. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de MidiOutputNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `channel` | Channel | entier de `1` à `16` | `1` | Canal, de 1 à 16. |
| `mode` | Mode (0=Note/CC, 1=Clock Master) | entier de `0` à `1` | `0` | 0 = notes et contrôleurs, 1 = horloge maître. |
| `output_device` | Output Device | entier de `0` à `15` | `0` | Numéro de la sortie MIDI, à partir de 0. |

## NdiOutputNode

Prévu pour envoyer l'image sur le réseau en NDI. **NDI n'est pas inclus dans BBFx** : rien ne part, et le nœud l'écrit dans l'Inspector.

### Entrées de NdiOutputNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de NdiOutputNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `source_name` | NDI Source Name | texte | `BBFx Output` | Nom sous lequel les autres logiciels voient cette image. |
| `width` | Width | entier de `320` à `3840` | `1920` | Largeur de l'image, en pixels. |
| `height` | Height | entier de `240` à `2160` | `1080` | Hauteur de l'image, en pixels. |
| `fps` | FPS Target | entier de `1` à `60` | `30` | Images envoyées par seconde. |

## OscOutputNode

Envoie jusqu'à huit valeurs en OSC, quand elles changent.

### Entrées de OscOutputNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `send` | `0` | `0` à `1` | Le passage de 0 à 1 envoie tout de suite. |
| `value1` | `0` | `0` à `1` | Première valeur envoyée. |
| `value2` | `0` | `0` à `1` | Deuxième valeur. |
| `value3` | `0` | `0` à `1` | Troisième valeur. |
| `value4` | `0` | `0` à `1` | Quatrième valeur. |
| `value5` | `0` | `0` à `1` | Cinquième valeur. |
| `value6` | `0` | `0` à `1` | Sixième valeur. |
| `value7` | `0` | `0` à `1` | Septième valeur. |
| `value8` | `0` | `0` à `1` | Huitième valeur. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de OscOutputNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `target_ip` | Target IP | texte | `127.0.0.1` | Adresse de l'ordinateur ou de la tablette qui reçoit. |
| `target_port` | Target Port | entier de `1024` à `65535` | `9001` | Port de celui qui reçoit. |
| `address` | OSC Address | texte | `/bbfx/out` | Adresse OSC du message. |
| `max_rate` | Max Send Rate | entier de `1` à `120` | `60` | Nombre de messages par seconde, au plus. |

## SpoutOutputNode

Prévu pour partager l'image avec les autres logiciels du même ordinateur, par Spout. **Le partage d'image n'est pas inclus dans BBFx** : rien ne part, et le nœud l'écrit dans l'Inspector dès que tu l'allumes. Éteint d'office.

> Ce nœud est éteint à sa création.

### Entrées de SpoutOutputNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `enabled` | `0` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de SpoutOutputNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `source_name` | source_name | texte | `BBFx Output` | Nom sous lequel les autres logiciels voient cette image. |
| `width` | width | entier de `64` à `7680` | `1920` | Largeur de l'image, en pixels. |
| `height` | height | entier de `64` à `4320` | `1080` | Hauteur de l'image, en pixels. |

## TextureShareOutputNode

Prévu pour partager l'image avec les autres logiciels du même ordinateur, comme le SpoutOutputNode. **Le partage d'image n'est pas inclus dans BBFx** : rien ne part. Éteint d'office.

> Ce nœud est éteint à sa création.

### Entrées de TextureShareOutputNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `enabled` | `0` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de TextureShareOutputNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `source_name` | Source Name | texte | `BBFx Output` | Nom sous lequel les autres logiciels voient cette image. |
| `width` | Width | entier de `64` à `7680` | `1920` | Largeur de l'image, en pixels. |
| `height` | Height | entier de `64` à `4320` | `1080` | Hauteur de l'image, en pixels. |
