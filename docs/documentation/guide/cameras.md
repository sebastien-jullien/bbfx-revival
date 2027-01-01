# Les caméras

BBFx a trois façons de tenir la caméra :

- la **caméra de travail**, que tu déplaces à la souris dans la vue 3D ;
- les **plans**, des mouvements avec un début et une fin, faits pour un show ;
- le nœud **Caméra**, un mouvement continu, piloté par le graphe.

## Les plans

Un nœud **Plan de caméra** est un plan de cinéma. Enchaînés sur les mesures du morceau, plusieurs plans font une mise en scène.

1. Dans la vue 3D, place-toi à la souris là où le plan doit commencer.
2. Crée un nœud **Plan de caméra** et choisis-le.
3. Choisis son mouvement avec **Sorte**.
4. Clique sur **Prendre cette vue** : le plan part de l'endroit où tu es.
5. Déplace-toi, puis clique sur **Finir ici** : le plan finit là. **Fixe** et **Vu du dessus** n'ont pas de fin : passe cette étape. Pour **Trajet**, **Ajouter cette vue** remplace les étapes 4 et 5.
6. Clique sur **Jouer** pour le voir, même en pause.

![Les réglages d'un plan.](../images/inspector_plan.webp)
*Les réglages d'un plan.*

| **Sorte** | Mouvement |
|---|---|
| **Fixe** | Ne bouge pas. |
| **Orbite** | Tourne autour du point regardé. |
| **Travelling** | Va d'un endroit à un autre. |
| **Grue** | Monte ou descend autour du point regardé. |
| **À l'épaule** | Va d'un endroit à un autre, comme porté à l'épaule. |
| **Vu du dessus** | Regarde d'en haut. |
| **Trajet** | Suit un chemin. Déplace-toi, clique sur **Ajouter cette vue** à chaque étape. **Effacer** efface le chemin. |

Pour viser un objet, relie-le à l'entrée **Cible** du plan.

### Le rythme du plan

| Réglage | Effet |
|---|---|
| **Battements** | Durée du mouvement, en battements. |
| **Allure** | **Régulière**, **Douce** aux deux bouts, **Départ lent** ou **Arrivée lente**. |
| **Ensuite** | Une fois le mouvement fini, la caméra **Reste en place**, **Recommence**, **Va et vient** ou **Continue**. |
| **Raccord** | Glisse depuis le plan d'avant, en tant de battements. À 0, la coupe est nette. |

### L'objectif

| Réglage | Effet |
|---|---|
| **Objectif** | Angle de vue, en degrés. Petit, il rapproche. Grand, il montre plus large. |
| **Objectif d'arrivée** | Angle à la fin du mouvement, pour un zoom. À 0, il ne change pas. |
| **Ouverture** | Rend flou ce qui est loin du point regardé. |
| **Mise au point** | Déplace la zone nette, devant ou derrière. |
| **Flou de bougé** | Rend l'image floue quand la caméra bouge. |
| **Roulis** | Penche l'horizon. |
| **Caméra à l'épaule** | Fait bouger la caméra comme à la main. |

**Ouverture** et **Flou de bougé** ne se voient qu'avec le [rendu à grande dynamique](rendu.md#choisir-le-rendu).

### Frapper avec la musique

Relie la sortie **Kick** d'un nœud [Musique](musique.md#relier-la-musique-au-graphe) à l'entrée **Coup de zoom** du plan : l'image avance d'un coup à chaque grosse caisse, puis revient. L'entrée **Secousse** fait trembler. **Force du zoom** et **Force de la secousse** règlent la force, **Retombée du zoom** et **Retombée de la secousse** le retour au calme.

### Lancer les plans

- Dans la [partition](scenes-partition.md#écrire-la-partition), ajoute-les à une section, chacun à sa mesure.
- Dans le graphe, une valeur au-dessus de 0,5 sur **Lancer** lance le plan.

Si aucun plan n'est lancé, une scène montre le premier des siens.

## Qui tient la caméra

Quand le projet contient des plans, un bouton en haut de la vue 3D dit qui tient la caméra. Il apparaît dès que tu lances la lecture, passes en mode Performance ou lances un plan :

- **Plan :** suivi d'un nom : le show tient la caméra, avec ce plan ;
- **Caméra libre** : c'est toi. Clique dessus pour voir ce que le show voit.

Bouger la vue à la souris te donne la main. Relancer la lecture, ou passer en mode Performance, la rend au show. Un export filme toujours le show.

## Le nœud Caméra

Il anime la caméra sans début ni fin. Pour voir par lui, décoche **Affichage > Caméra de l'éditeur**. Recoche la case pour reprendre la main.

![La caméra de travail.](../images/tuto_camera_editeur.webp)
*La caméra de travail.*

![La même scène, vue par le nœud Caméra.](../images/tuto_camera_scene.webp)
*La même scène, vue par le nœud Caméra.*

Le réglage **Mode** propose :

| Mode | Mouvement | Réglages |
|---|---|---|
| **Orbite** | Tourne autour de l'objet. | **Orbite : rayon**, **Orbite : vitesse**, **Orbite : hauteur** |
| **Vol** | Traverse la scène en ligne droite. | **Vol : vitesse**, **Vol : axe** (0 = X, 1 = Y, 2 = Z) |
| **Secousse** | Tremble. D'office, le tremblement est à 0 : monte **Secousse**. | **Secousse**, et ceux de **Orbite** |
| **Travelling et zoom inverse** | Avance et recule en gardant l'objet à la même taille : c'est le décor qui se déforme, comme dans « Vertigo ». | **Travelling : vitesse**, **Distance de la cible** |
| **Suivi** | Suit le premier objet visible de la scène. | **Suivi : distance**, **Amorti** |
| **Grue** | Tourne en montant et en descendant. | **Grue : rayon**, **Grue : amplitude**, **Grue : vitesse** |

![Les réglages du nœud Caméra.](../images/inspector_camera.webp)
*Les réglages du nœud Caméra.*

**Regarde** choisit ce que la caméra regarde : **L'objet**, le milieu du premier objet visible, ou **La scène**, le centre de la scène. Prends **La scène** quand plusieurs objets doivent tenir dans l'image.

**Durée de la transition** est la durée du passage d'un mode à l'autre, en secondes. **Champ de vision** règle l'angle de vue.

> Une caméra animée semble ne rien faire ? Vérifie **Caméra de l'éditeur** en premier. Le projet ne retient pas ce choix : la case est cochée à chaque lancement de BBFx.

Dans le panneau **Presets**, ouvre **Classiques**, puis **Caméra** : tu y trouves des mouvements prêts, `orbit_slow`, `fly_through`, `shake_beat`, `dolly_zoom`, `auto_track`. Si la scène a déjà un nœud **Caméra**, éteins-le : un seul peut conduire l'image.
