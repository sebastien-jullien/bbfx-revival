# Le graphe de nœuds

Dans BBFx, tout est un **nœud** : un objet, une lampe, un effet, une horloge, un calcul, un bouton de contrôleur. Des **liens** portent les valeurs d'un nœud à l'autre. L'ensemble s'appelle le graphe, et il se construit dans le **Node Editor** (F7).

![Un graphe avec un groupe et un commentaire.](../images/graphe_groupe_commentaire.webp)
*Un graphe avec un groupe et un commentaire.*

## Lire un nœud

- **En haut** : son type, puis son nom.
- **Avec `>` à gauche** : ses entrées. **Avec `>` à droite** : ses sorties. Le nombre est la valeur du moment.
- **Bordure verte qui bat** : le nœud fournit en ce moment une image, une vidéo ou du son. Les autres nœuds n'ont pas ce signe, même quand ils travaillent.
- **[OFF]** : le nœud est éteint. **[ERROR]** : il ne peut pas travailler ; l'Inspector dit pourquoi.

Deux sortes de liens existent :

- les liens de **valeur** portent un nombre à chaque image : une vitesse, un niveau de son, une position ;
- les liens d'**objet**, entre deux ports nommés `entity`, disent sur quel objet travailler. Un effet relié à un objet s'y applique. Les deux doivent être dans la même [scène](scenes-partition.md).

Les entrées dont le nom finit par `_source`, comme `material_source`, sont à part : elles reçoivent une image, une matière ou un maillage fabriqué par un autre nœud.

## Créer un nœud

- **Double-clic dans le vide** : tape quelques lettres. La première ligne est surlignée : **Entrée** crée le nœud. Pour en prendre un autre, clique dessus ou descends avec les flèches. **Ctrl+Espace** ouvre la même recherche.

![La recherche, après avoir tapé « math ».](../images/graphe_recherche.webp)
*La recherche, après avoir tapé « math ».*

- **Clic droit dans le vide** : **Create Node** range les types par catégorie.
- **Tirer un lien et le lâcher dans le vide** : la même recherche s'ouvre, et le nouveau nœud arrive déjà relié s'il a une entrée `in`, une sortie `out` ou un port `entity`. Si tu refermes la recherche sans choisir, le lien est oublié.
- **Faire glisser** un élément de l'Asset Browser ou un preset. Un modèle lâché ici s'ouvre à la place de ta scène, après avoir proposé de l'enregistrer.

![Clic droit dans le vide : les nœuds, rangés par catégorie.](../images/graphe_creer_scene.webp)
*Clic droit dans le vide : les nœuds, rangés par catégorie.*

Certains nœuds arrivent accompagnés : un `BeatDetectorNode` crée aussi la capture du son et l'analyseur, et les relie.

## Relier

1. Appuie sur le nom d'une sortie. Les sorties sont en bas du nœud, sous ses entrées.
2. Tire jusqu'au nom d'une entrée, sur un autre nœud.
3. Relâche.

Une sortie peut partir vers plusieurs entrées. Dans l'autre sens, une entrée ne reçoit qu'une valeur : un nouveau lien prend la place de l'ancien. Une entrée `entity`, elle, peut recevoir plusieurs objets.

Si tu relies un `LFONode` directement à un objet, BBFx ajoute aussi un lien `entity` entre eux : c'est normal.

**Ctrl+L** avec deux nœuds choisis crée un seul lien, entre deux ports du même nom, ou de `out` vers `in` ou `amplitude`. Sinon, BBFx affiche « Smart wire: no compatible ports ».

Pour retirer un lien : clic droit dessus, puis **Delete Link**.

> Quand plusieurs images ou matières sont reliées au même objet, la dernière reliée l'emporte : son lien est vert et épais, les autres sont pâles. [En savoir plus](matieres-textures.md#quand-plusieurs-images-visent-le-même-objet).

## Choisir et déplacer

| Geste | Effet |
|---|---|
| Clic | Choisit un nœud. |
| Ctrl + clic | Ajoute ou retire un nœud du choix. |
| Glisser dans le vide | Choisit tout ce qui est dans le rectangle. |
| Glisser un nœud | Le déplace, avec tous ceux du choix. |
| Molette | Zoome. |
| Bouton du milieu maintenu | Fait défiler le graphe. |
| Suppr | Supprime les nœuds choisis et leurs liens. |
| Ctrl+C, Ctrl+V | Copie et colle, liens compris. |
| Ctrl+D | Duplique, sans les liens. |

Quand le graphe remplit la vue ou en sort, une petite carte le montre en entier, en bas à droite. Le cadre blanc est la partie visible. Clique dedans pour t'y déplacer.

**Retenir une vue.** **Ctrl+1** à **Ctrl+9** gardent la place et le zoom ; **1** à **9** y reviennent. Le projet n'enregistre pas ces vues.

## Le menu d'un nœud

Il s'ouvre par un clic droit sur le **titre** du nœud.

![Clic droit sur le titre d'un nœud.](../images/graphe_menu_noeud.webp)
*Clic droit sur le titre d'un nœud.*

| Ligne | Effet |
|---|---|
| **Enable / Disable** | Allume ou éteint le nœud. Éteint, il n'est plus calculé et son effet disparaît de l'image. Avec plusieurs nœuds choisis, tous changent d'un coup. |
| **MIDI Learn Port** | Relie une entrée à un bouton de ton [contrôleur](midi.md). |
| **Detach Particle** | Détache des particules de l'objet qui les porte. |
| **Add Comment** | Écrit une note au-dessus du nœud. Ensuite, **Edit Comment** la change et **Remove Comment** l'enlève. |
| **Group (Ctrl+G)** | Met les nœuds choisis dans un cadre. À partir de deux nœuds. |
| **Remove from "…"** | Sort le nœud de son groupe. |
| **Scene** | Fait une [scène](scenes-partition.md#créer-une-scène) avec les nœuds choisis, ou les change de scène. |
| **Collapse**, **Expand** | Replie ou déplie le nœud. |
| **Align**, **Distribute** | Aligne ou espace les nœuds choisis. À partir de deux nœuds. |
| **Apply FX...** | Pose un effet sur tous les objets choisis. À partir de deux objets. |
| **Save as Preset** | Enregistre ce nœud et ses réglages. Voir [les presets](presets-modeles.md). |

Un clic droit dans le vide du cadre d'un groupe permet de le nommer (valide avec **Entrée**), de changer sa couleur, de choisir tous ses nœuds (**Select all members**), d'y ajouter les nœuds choisis (**Add selection to group**) ou de le défaire (**Ungroup (keep nodes)**).

**Delete group + all nodes** supprime le groupe et ses nœuds, sauf l'horloge `time`.

## Régler un nœud

L'**Inspector** (F3) montre le nœud choisi : ses réglages, puis ses entrées sous **Input Ports**.

![Les réglages d'un objet 3D.](../images/inspector_objet.webp)
*Les réglages d'un objet 3D.*

- Fais glisser un curseur pour changer sa valeur. **Ctrl + clic** dessus permet de la taper ; un double-clic aussi.
- À droite de chaque entrée, une case permet d'écrire la valeur exacte.
- Une entrée grisée reçoit sa valeur d'un lien. Laisse la souris sur son nom : la bulle dit de quel nœud. Un réglage du haut, sous **Parameters**, ne se grise pas ; s'il est relié, c'est quand même le lien qui décide.
- Un **clic droit** sur un curseur ou une case à cocher propose de l'animer dans la [timeline](timeline.md) (**Add to Timeline**) ou de le donner à un contrôleur (**MIDI Learn**). Si rien ne s'ouvre, ce réglage ne s'anime pas, ou un lien le conduit déjà.
- Un message **rouge** en haut dit ce qui manque : `Mesh not found or unreadable`, `Material not found`…
- Le champ **Name**, tout en bas, renomme le nœud : tape le nom, puis **Entrée**.
- Chaque changement s'annule avec **Ctrl+Z**.

![Clic droit sur une entrée.](../images/inspector_menu.webp)
*Clic droit sur une entrée.*

Quand plusieurs nœuds sont choisis, l'Inspector en donne la liste. S'ils sont du même type, des curseurs communs les règlent tous à la fois. Un seul glissement demande alors plusieurs **Ctrl+Z** pour être annulé.

### Faire bouger une entrée

![Un MathNode : son réglage, puis ses entrées a, b et t.](../images/inspector_calcul.webp)
*Un MathNode : son réglage, puis ses entrées a, b et t.*

Une entrée réglée à la main ne bouge plus. Quatre façons de l'animer :

- un **lien** depuis un autre nœud ;
- une **piste** de la [timeline](timeline.md#dessiner-un-mouvement), par **Add to Timeline** au clic droit sur l'entrée ;
- un **contrôleur**, par **MIDI Learn** au même endroit ;
- un **fader** ou un pad du [mode Performance](performance.md).

La [console](console.md) (F2) la règle aussi, avec le nom du nœud, celui de l'entrée et la valeur :

```lua
set("lampe", "position.y", 80)
```

## L'horloge

Le nœud `time` existe toujours. Il donne le temps qui passe (`dt`, `total`) et le tempo (`beat`, `beatFrac`). Les nœuds qui en ont besoin s'y relient tout seuls.

La liste des nœuds propose un `RootTimeNode` : c'est la même horloge. Tu n'as pas besoin d'en ajouter un.

## Un effet qui bouge tout seul

Le schéma le plus utile de BBFx tient en trois nœuds :

1. une **source** qui bouge : [MusicNode](musique.md#relier-la-musique-au-graphe) (le morceau), `LFONode` (va-et-vient), `RampNode` (montée), `GamepadNode` (manette) ;
2. un **MapperNode**, qui change l'échelle : de -1 à 1 vers 20 à 60, par exemple. Ses bornes se règlent dans l'Inspector ;
3. l'**entrée** à animer : une taille, une couleur, la force d'un effet.

![Le MapperNode dans l'Inspector : les bornes d'entrée, puis celles de sortie.](../images/inspector_echelle.webp)
*Le MapperNode dans l'Inspector : les bornes d'entrée, puis celles de sortie.*

![Un LFONode et un MapperNode font respirer un kaléidoscope.](../images/tuto_effet.webp)
*Un LFONode et un MapperNode font respirer un kaléidoscope.*

Tous les nœuds sont décrits dans [la référence des nœuds](../reference/noeuds.md).
