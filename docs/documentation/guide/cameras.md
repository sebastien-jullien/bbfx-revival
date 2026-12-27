# Les caméras

BBFx a trois façons de tenir la caméra :

- la **caméra de travail**, que tu déplaces à la souris dans la vue 3D ;
- les **plans**, des mouvements avec un début et une fin, faits pour un show ;
- le `CameraNode`, un mouvement continu, piloté par le graphe.

## Les plans

Un `ShotNode` est un plan de cinéma. Enchaînés sur les mesures du morceau, plusieurs plans font une mise en scène.

1. Dans la vue 3D, place-toi à la souris là où le plan doit commencer.
2. Crée un `ShotNode` et choisis-le.
3. Choisis son mouvement avec **Shot**.
4. Clique sur **Take this view** : le plan part de l'endroit où tu es.
5. Déplace-toi, puis clique sur **End here** : le plan finit là.
6. Clique sur **Play** pour le voir, même en pause.

![Les réglages d'un plan.](../images/inspector_plan.webp)
*Les réglages d'un plan.*

| **Shot** | Mouvement |
|---|---|
| `fixed` | Ne bouge pas. |
| `orbit` | Tourne autour du point regardé. |
| `travel` | Va d'un endroit à un autre. |
| `crane` | Monte ou descend autour du point regardé. |
| `shoulder` | Va d'un endroit à un autre, comme porté à l'épaule. |
| `top` | Regarde d'en haut. |
| `path` | Suit un chemin. Déplace-toi, clique sur **Add this view** à chaque étape. **Clear** efface le chemin. |

Pour viser un objet, relie-le à l'entrée `target` du plan.

### Le rythme du plan

| Réglage | Effet |
|---|---|
| **Length (beats)** | Durée du mouvement, en battements. |
| **Pace** | Allure : `even` régulière, `smooth` douce aux deux bouts, `start slow`, `end slow`. |
| **At the end** | Ensuite : `stay` reste là, `again` recommence, `back and forth` fait des allers-retours, `go on` continue. |
| **Glide (beats)** | Glisse depuis le plan d'avant, en tant de battements. À 0, la coupe est nette. |

### L'objectif

| Réglage | Effet |
|---|---|
| **Lens** | Angle de vue, en degrés. Petit, il rapproche. Grand, il montre plus large. |
| **Lens at end** | Angle à la fin du mouvement, pour un zoom. À 0, il ne change pas. |
| **Blur of the distance** | Rend flou ce qui est loin du point regardé. |
| **Focus shift** | Déplace la zone nette, devant ou derrière. |
| **Motion blur** | Laisse une traînée derrière ce qui bouge. |
| **Tilt** | Penche l'horizon. |
| **Hand** | Fait bouger la caméra comme à la main. |

### Frapper avec la musique

Relie la sortie `kick` d'un [MusicNode](musique.md#relier-la-musique-au-graphe) à l'entrée `punch` du plan : l'image avance d'un coup à chaque grosse caisse, puis revient. L'entrée `shake` fait trembler. **Punch size** et **Shake size** règlent la force, **Punch return (s)** et **Shake return (s)** le retour au calme.

### Lancer les plans

- Dans la [partition](scenes-partition.md#écrire-la-partition), ajoute-les à une section, chacun à sa mesure.
- Dans le graphe, une valeur au-dessus de 0,5 sur `activate` lance le plan.

Si aucun plan n'est lancé, une scène montre le premier des siens.

## Qui tient la caméra

Quand le projet contient des plans, la vue 3D affiche un bouton :

- **Shot:** suivi d'un nom : le show tient la caméra, avec ce plan ;
- **Free camera** : c'est toi. Clique dessus pour voir ce que le show voit.

Bouger la vue à la souris te donne la main. Relancer la lecture, ou passer en mode Performance, la rend au show. Un export filme toujours le show.

## Le CameraNode

Il anime la caméra sans début ni fin. Pour voir par lui, décoche **View > Use Editor Camera**. Recoche la case pour reprendre la main.

![La caméra de travail.](../images/tuto_camera_editeur.webp)
*La caméra de travail.*

![La même scène, vue par le CameraNode.](../images/tuto_camera_scene.webp)
*La même scène, vue par le CameraNode.*

Le réglage **Mode** propose :

| Mode | Mouvement | Réglages |
|---|---|---|
| `orbit` | Tourne autour de l'objet. | **Radius**, **Speed**, **Height** |
| `fly_through` | Traverse la scène en ligne droite. | **Fly Speed**, **Fly Axis** (0 = X, 1 = Y, 2 = Z) |
| `shake` | Tremble. D'office, le tremblement est à 0 : monte **Shake**. | **Shake**, et ceux de `orbit` |
| `dolly_zoom` | Avance et recule en gardant l'objet à la même taille : c'est le décor qui se déforme, comme dans « Vertigo ». | **Dolly Speed**, **Target Dist** |
| `track` | Suit un objet de la scène. | **Track Distance**, **Damping** |
| `crane` | Tourne en montant et en descendant. | **Crane Radius**, **Crane Amp**, **Crane Speed** |

![Les réglages du CameraNode.](../images/inspector_camera.webp)
*Les réglages du CameraNode.*

**Look At** choisit ce que la caméra regarde : `object`, le milieu du premier objet visible, ou `scene`, le centre de la scène. Prends `scene` quand plusieurs objets doivent tenir dans l'image.

**Trans Time** est la durée du passage d'un mode à l'autre, en secondes. **FOV** règle l'angle de vue.

> Une caméra animée semble ne rien faire ? Vérifie **Use Editor Camera** en premier. Le projet ne retient pas ce choix : la case est cochée à chaque lancement de BBFx.

La catégorie **Camera** des presets donne des mouvements prêts : `orbit_slow`, `fly_through`, `shake_beat`, `dolly_zoom`, `auto_track`. Si la scène a déjà un `CameraNode`, éteins-le : un seul peut conduire l'image.
