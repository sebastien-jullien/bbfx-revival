# Le format des projets

Un fichier `.bbfx-project` est un texte JSON. Tu peux le lire et le comparer avec n'importe quel éditeur. Travaille sur une copie si tu le modifies à la main.

Il est le même dans toutes les langues : les nœuds, les entrées et les réglages y sont sous leur [nom technique](noeuds.md).

BBFx garde les clés qu'il ne connaît pas dans les grandes parties, les nœuds et les accords, sauf dans `render` et `media`, réécrites à chaque enregistrement. Ailleurs (pistes, liens, pads, sorties, liaisons), elles sont perdues à l'enregistrement.

## Les grandes parties

| Clé | Contenu |
|---|---|
| `version` | Version de BBFx qui a enregistré : `"3.9.0"`. |
| `created` | Date de création du fichier (heure UTC). **Enregistrer sous...** vers un nouveau fichier en donne une nouvelle. |
| `modified` | Date du dernier enregistrement (heure UTC). |
| `graph` | Les nœuds et les liens. |
| `music` | Le morceau. |
| `score` | La partition : les sections et les tops. |
| `render` | Le rendu et le ton de l'image. |
| `timeline` | Le tempo (`bpm`) et la mesure (`time_signature`). |
| `chords` | Les accords. |
| `automation` | Les pistes, les repères et la boucle. |
| `performance` | Les pads, les faders et les valeurs retenues. |
| `midi_mappings` | Les liaisons MIDI. |
| `outputs` | Les sorties. |
| `rig` | La lumière de scène : états lumineux, noms des univers, fiches d'appareils. Absente s'il n'y a rien à garder. |
| `media` | Les fichiers cités par les nœuds : `videos` et `shaders`. Une liste pour t'y retrouver : BBFx lit les `params` des nœuds. |
| `extra` | La caméra, le Rack d'effets, le panneau Liaisons, les groupes du graphe, les zones de projection et les matières. |

## Un exemple complet

Un cube qui tourne d'un tour en quatre battements :

```json
{
  "version": "3.9.0",
  "timeline": { "bpm": 120.0, "time_signature": "4/4" },
  "graph": {
    "nodes": [
      {
        "id": "cube",
        "type": "SceneObjectNode",
        "position": { "x": 200.0, "y": 0.0 },
        "params": { "mesh_file": "cube_1m.mesh" },
        "ports": { "position.y": 0.0 }
      }
    ],
    "links": []
  },
  "automation": {
    "lanes": [
      {
        "id": "cube.rotation.y",
        "nodeName": "cube",
        "portName": "rotation.y",
        "displayName": "cube / rotation.y",
        "minVal": 0.0,
        "maxVal": 360.0,
        "keyframes": [
          { "beat": 0.0, "value": 0.0, "mode": "linear" },
          { "beat": 4.0, "value": 360.0, "mode": "linear" }
        ]
      }
    ]
  }
}
```

## graph

Chaque élément de `nodes` :

| Clé | Contenu |
|---|---|
| `id` | Nom du nœud, unique. |
| `type` | [Type du nœud](noeuds.md). |
| `position` | Place dans le Graphe : `x`, `y`. |
| `params` | Réglages de l'Inspecteur. |
| `ports` | Valeurs des entrées. |
| `inputNames`, `outputNames` | Noms des entrées et des sorties. |
| `source` | Script d'un `LuaAnimationNode`. |
| `scripted` | Vrai pour un `LuaAnimationNode` créé par un script. |
| `offsets` | Déplacement d'un objet fait avec les poignées de la vue 3D. `px`, `py`, `pz` (position) et `rx`, `ry`, `rz` (rotation) s'ajoutent aux entrées ; `sx`, `sy`, `sz` multiplient l'échelle. Si `dagPriority` vaut `true`, une entrée reliée ignore son décalage. |
| `visible`, `locked` | Présents seulement si le nœud est caché ou verrouillé. |
| `scene` | La scène (`SceneNode`) où vit le nœud. Absent : le nœud est commun à tout le projet. |

Chaque élément de `links` : `from_node`, `from_port`, `to_node`, `to_port`.

## music

| Clé | Contenu |
|---|---|
| `path` | Le morceau. |
| `sha256` | L'empreinte du fichier : elle le reconnaît s'il a changé de place. |
| `latency_ms`, `volume` | Le retard du son et son volume. |
| `grid` | Le tempo corrigé à la main : `bpm` et `first_beat_s` (le premier temps, en secondes). |
| `live` | `true` si le show suit l'entrée son au lieu du morceau. |

## score

`sections` contient les parties du show :

| Clé | Contenu |
|---|---|
| `name`, `hue` | Son nom et sa couleur. |
| `bar`, `bars` | Sa première mesure, comptée depuis 0, et sa durée. |
| `scene` | La scène montrée. Vide : celle d'avant continue. |
| `transition` | `type` et `beats`, la durée en battements. |
| `shots` | Les plans de caméra : `shot` (le `ShotNode`) et `bar`, compté dans la section. |
| `patterns` | Les motifs : `sequencer` et `pattern`. |

`cues` contient les [tops](../guide/scenes-partition.md) :

| Clé | Contenu |
|---|---|
| `action` | L'action, écrite comme dans [les macros](../guide/performance.md#écrire-une-macro). |
| `on` | Ce qui la lance : `beat`, `section`, `kick`, `snare` ou `hat`. |
| `beat` | Le battement, compté depuis le début du morceau, ou de la section si `section` est là. |
| `every` | `true` : à chaque coup, pas seulement au premier. |

## render

`pipeline` vaut `hdr` avec le [rendu à grande dynamique](../guide/rendu.md). Sans cette partie, le projet garde le rendu d'avant la 3.6.0. `grade` est le nom de l'ambiance, `table` celui d'un fichier de couleurs. Les autres clés sont les réglages du panneau **Look**.

## chords

`name`, `startBeat`, `endBeat`, `hue` (couleur, de 0 à 1), et au besoin `snapshot` (valeurs retenues) et `transitionBeats`.

## automation

| Clé | Contenu |
|---|---|
| `lanes` | Les pistes : `id`, `nodeName`, `portName`, `displayName`, `hue`, `muted`, `collapsed`, `minVal`, `maxVal`, `keyframes`. |
| `cueMarkers` | Les repères : `beat`, `name`. |
| `loopRegion` | La boucle : `active`, `startBeat`, `endBeat`. |
| `triggerEvents` | Les actions lancées à un battement : `beat`, `action`. |

Une image clé a `beat`, `value` et `mode` : `linear`, `step`, `smooth`, `ease_in`, `ease_out` ou `bezier`. Un mode inconnu devient `linear`, et le journal le dit. En mode `bezier`, `tangentIn` et `tangentOut` donnent ses poignées, deux nombres chacune. Les images clés peuvent être données dans le désordre ; deux au même battement font un saut, de la première à la seconde.

## performance

| Clé | Contenu |
|---|---|
| `triggerPages` | Les pages de pads. Un pad : `label`, `action`, `momentary`, `hue`, et `macroActions` pour une macro. |
| `faders` | Les huit faders : `nodeName`, `portName`, `minVal`, `maxVal`. |
| `chordSnapshots` | Les valeurs retenues par accord. |
| `chordZoneSnapshots` | Les zones de projection et la caméra retenues par accord. |
| `compositorStack` | L'ordre des effets d'image. |
| `wheel` | Les presets de la roue. Absent si elle est vide. |
| `crossfader` | Le fondu : `active`, `position` et `sides`, ses deux côtés (`name`, `values`, et au besoin `zones` et `preset`). Absent s'il n'a rien. |

Les actions s'écrivent comme dans [les macros](../guide/performance.md#écrire-une-macro).

## midi_mappings

`channel`, `device`, `deviceId`, `midiType`, `number`, `min`, `max`, `targetType`, `targetNode`, `targetPort`, `targetIndex`.

`device` est le nom de l'appareil. Sans lui, la liaison répond à tous les appareils. `deviceId` n'est pas relu.

## outputs

| Clé | Contenu |
|---|---|
| `id`, `width`, `height`, `visible` | La sortie et sa taille. |
| `monitorIndex`, `fullscreen` | Son écran. |
| `warpEnabled`, `warp` | Les quatre coins. |
| `gridWarpEnabled`, `gridWarp` | La grille. |
| `blendEnabled`, `blend` | Le raccord des bords. |
| `from` | Dans ces trois réglages : `"top"`, compté depuis le haut. Sans lui, le projet est d'avant la 3.6.1 et compte depuis le bas. |
| `textureShareEnabled`, `textureShareSourceName` | Le partage avec un autre logiciel, pas encore inclus dans BBFx. |
| `zoneId` | La zone de projection affichée. |

## La lumière

Les appareils et leurs motifs sont des nœuds comme les autres, dans `graph`. `rig` garde le reste :

| Clé | Contenu |
|---|---|
| `looks` | Les états lumineux, dans l'ordre du pupitre : `name`, et `nodes`, qui donne pour chaque nœud ses réglages de lumière. `travel` dit d'où part le fondu : `right`, `left`, `center`, `edges`, `up` ou `down`. Absent : toute la scène change ensemble. |
| `lookPictures` | La vignette de chaque état : une liste de points `[x, y, couleur]`. La place va de 0 à 100. |
| `universes` | Le nom des univers : `universe`, `name`, `protocol` et `remote`, le numéro que lui donne le boîtier. |
| `fade` | La durée du fondu, en battements. Absente : 2. |
| `flashLimit` | La limite d'éclats, par seconde. Absente : 4. |
| `profiles` | Les [fiches d'appareil](format-fiche.md) que ce projet emploie et que BBFx ne livre pas. |

L'adresse des boîtiers et l'accord d'envoi ne sont jamais dans le projet. Ils restent [sur ce PC](reglages-fichiers.md#où-sont-mes-fichiers) : un projet reçu ne peut rien allumer chez toi.

## extra

| Clé | Contenu |
|---|---|
| `camera` | `centerX`, `centerY`, `centerZ`, `distance`, `pitch`, `yaw`. |
| `effectRack` | Touches et boutons de manette. |
| `learnBindings` | Liaisons du panneau Liaisons. |
| `nodeEditor` | Nœuds repliés, commentaires et groupes. |
| `surfaceMap` | `canvasWidth`, `canvasHeight`, `backgroundImage`, `origin`, et `zones`, décrites ci-dessous. `origin` vaut `top` : les zones se comptent depuis le haut. Sans cette clé, BBFx les croit comptées depuis le bas et les retourne. |
| `materials` | Les matières créées ou changées dans l'Éditeur de matières : `name`, `created`, `from` (son point de départ) et ses réglages. Ceux d'une matière physique sont dans `physical`. |
| `assetManifest` | Les fichiers partagés ajoutés avec [`bbfx.assets`](api-lua.md#assets). |
| `clock` | Qui donne le tempo. |
| `network` | `sharedFaders` : les faders [partagés](../guide/plusieurs-pc.md), de 1 à 8. |

Une zone de projection :

| Clé | Contenu |
|---|---|
| `id`, `name` | Son numéro et son nom. |
| `x`, `y`, `width`, `height` | Sa place, de 0 à 1. |
| `outputSlotId` | La sortie qui la montre, ou -1. |
| `customCamera` | `true` si elle a sa propre caméra. |
| `camera` | Cette caméra : `position`, `yaw`, `pitch` et `fov`, en degrés. |
| `warpEnabled`, `warp`, `blendEnabled`, `blend` | Sa déformation et ses bords. |
| `outputWarpEnabled`, `outputWarp`, `outputBlendEnabled`, `outputBlend` | Ceux de la sortie, rendus quand la zone rend la main. |

## Un projet d'une version plus ancienne

BBFx 3.9.0 ouvre les projets depuis la 3.5.2 et les adapte à l'ouverture. Ils gardent le rendu d'avant, et donc leur image.

Quelques corrections s'y voient pourtant :

- les effets `MotionTrail`, `ASCII` et `DOF` font maintenant ce que dit leur nom : une traînée, des caractères, un flou selon la distance ;
- un `TextureBlendNode` tient compte du masque avec `add`, `multiply` et `screen`, et de `mask_invert` ;
- un `LFONode` calé sur le tempo, le `gate` d'un `TriggerNode`, la `phase` d'un `BeatTriggerNode` et le `time` d'un `ShaderFxNode` suivent leurs réglages : le mouvement peut changer.

Un projet d'avant la 3.9.0 garde les réglages d'office de ses anciens nœuds Art-Net :

- `target_ip` d'un `ArtnetVideoMapperNode` vaut `255.255.255.255`, et `dest_ip` d'un `ArtnetOutputNode` vaut `2.0.0.1` ;
- leur premier univers est l'univers 0 du boîtier ;
- `white` vaut `brightest` : la LED blanche s'ajoute aux trois couleurs.

Mais plus rien ne part à l'ouverture : l'envoi attend ton [accord](../developpeurs/securite.md#les-vrais-appareils).

Un projet d'avant la 3.6.1 garde l'ancien sens de quelques réglages :

- `rate_zero` d'un `ParticleNode` vaut `ignored` : un débit de 0 ne l'arrête pas ;
- `model` d'un `WaveVertexShader` vaut `ogre_head` : il montre une tête d'ogre à la place de l'objet relié ;
- `counted_from` d'un `WarpNode` et d'un `BlendNode` vaut `bottom` : ils comptent depuis le bas.

Un projet d'avant la 3.6.0 garde aussi le cadrage de ses `CameraNode`. Et pour un projet de la 3.5.2 :

- le tempo vient du nœud `time`, car l'ancien champ `bpm` valait toujours 120 ;
- les nœuds `LFONode`, `RampNode`, `DelayNode`, `EnvelopeFollowerNode` et `WaveVertexShader`, enregistrés sous un autre type, retrouvent leur type ;
- la `sensitivity` d'un `BeatDetectorNode` est retournée, car elle jouait à l'envers ;
- un objet dont la matière valait `BaseWhiteNoLighting` garde les couleurs de son maillage.

Le fichier lui-même ne change que si tu enregistres.

## Les autres fichiers

Un set (`.bbfx-set`) :

```json
{
  "version": 1,
  "segments": [
    { "name": "Ouverture", "source": "ouverture.bbfx-project", "duration_bars": 16, "bpm": 120,
      "transition": "crossfade", "transition_beats": 4, "notes": "lumière basse" }
  ]
}
```

Un mapping (`.bbfx-mapping`) contient la même liste que `midi_mappings`.

Une scène (`.bbfx-scene`) contient `kind` (`"scene"`), `version`, `name` et `graph`, comme un projet.
