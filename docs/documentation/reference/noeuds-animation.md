# Nœuds : les animations

Catégorie **Animation** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [AnimationStateNode](#animationstatenode).

## AnimationStateNode

Joue une animation enregistrée dans un fichier 3D à squelette (`ninja.mesh`, `robot.mesh`, `fish.mesh`).

### Entrées de AnimationStateNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| `play` | `1` | `0` à `2` | 1 = lecture, 0 = arrêt. |
| `speed` | `1` | `0` à `2` | Vitesse ; négative = à l'envers. |
| `time` | `0` | `0` à `1` | Position imposée, en secondes, quand cette entrée est reliée. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de AnimationStateNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `animation_name` | Animation | texte | (vide) | Nom de l'animation ; vide = la première. |
| `loop` | Loop | case | coché | Recommence à la fin. |
| `target_entity` | target_entity | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| `available_animations` | available_animations | texte | *(lecture seule)* | Animations trouvées dans l'objet relié. |
