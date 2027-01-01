# Nœuds : les animations

Catégorie **Animation** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Animation d'un personnage](#animation-dun-personnage-animationstatenode).

## Animation d'un personnage (AnimationStateNode)

Joue une animation enregistrée dans un fichier 3D à squelette (`ninja.mesh`, `robot.mesh`, `fish.mesh`).

### Entrées du nœud Animation d'un personnage

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Lecture | `play` | `1` | `0` à `2` | 1 = lecture, 0 = arrêt. |
| Vitesse | `speed` | `1` | `0` à `2` | Vitesse ; négative = à l'envers. |
| Temps | `time` | `0` | `0` à `1` | Position imposée, en secondes, quand cette entrée est reliée. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Animation d'un personnage

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Animation | `animation_name` | texte | (vide) | Nom de l'animation ; vide = la première. |
| Boucle | `loop` | case | coché | Recommence à la fin. |
| Objets animés | `animated_objects` | choix : Tous les objets reliés (`all`), Le premier seulement (`first`) | Tous les objets reliés | Objets animés quand plusieurs sont reliés : all (tous, chacun à son rythme) ou first (le premier seulement). Un projet d'avant la 3.9 garde first, pour montrer la même image. |
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| Animations du modèle | `available_animations` | texte | *(lecture seule)* | Animations trouvées dans l'objet relié. |
