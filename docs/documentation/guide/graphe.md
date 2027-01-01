# Le graphe de nœuds

Dans BBFx, tout est un **nœud** : un objet, une lampe, un effet, une horloge, un calcul, un bouton de contrôleur. Des **liens** portent les valeurs d'un nœud à l'autre. L'ensemble s'appelle le graphe, et il se construit dans le **Graphe** (F7).

![Un graphe avec un groupe et un commentaire.](../images/graphe_groupe_commentaire.webp)
*Un graphe avec un groupe et un commentaire.*

## Lire un nœud

- **En haut** : son type, puis son nom.
- **Avec `>` à gauche** : ses entrées. **Avec `>` à droite** : ses sorties. Le nombre est la valeur du moment.
- **Bordure verte qui bat** : le nœud fournit en ce moment une image, une vidéo ou du son. Les autres nœuds n'ont pas ce signe, même quand ils travaillent.
- **[ÉTEINT]** : le nœud est éteint. **[ERREUR]** : il ne peut pas travailler ; l'Inspecteur dit pourquoi.

Deux sortes de liens existent :

- les liens de **valeur** portent un nombre à chaque image : une vitesse, un niveau de son, une position ;
- les liens d'**objet**, entre deux ports nommés **Objet**, disent sur quel objet travailler. Un effet relié à un objet s'y applique. Les deux doivent être dans la même [scène](scenes-partition.md).

Les entrées dont le nom commence par **Source**, comme **Source de la matière**, sont à part : elles reçoivent une image, une matière ou un maillage fabriqué par un autre nœud.

## Créer un nœud

- **Double-clic dans le vide** : tape quelques lettres. La première ligne est surlignée : **Entrée** crée le nœud. Pour en prendre un autre, clique dessus ou descends avec les flèches. **Ctrl+Espace** ouvre la même recherche.

![La recherche, après avoir tapé « calcul ».](../images/graphe_recherche.webp)
*La recherche, après avoir tapé « calcul ».*

- **Clic droit dans le vide** : **Créer un nœud** range les types par catégorie.
- **Tirer un lien et le lâcher dans le vide** : la même recherche s'ouvre, et le nouveau nœud arrive déjà relié s'il a une entrée nommée **Entrée**, une sortie nommée **Sortie**, ou un port **Objet**. Si tu refermes la recherche sans choisir, le lien est oublié.
- **Faire glisser** un élément du panneau Ressources ou un preset. Un modèle lâché ici s'ouvre à la place de ta scène, après avoir proposé de l'enregistrer.

![Clic droit dans le vide : les nœuds, rangés par catégorie.](../images/graphe_creer_scene.webp)
*Clic droit dans le vide : les nœuds, rangés par catégorie.*

Certains nœuds arrivent accompagnés : un nœud **Détecteur de battements** crée aussi la capture du son et l'analyseur, et les relie.

## Relier

1. Appuie sur le nom d'une sortie. Les sorties sont en bas du nœud, sous ses entrées.
2. Tire jusqu'au nom d'une entrée, sur un autre nœud.
3. Relâche.

Une sortie peut partir vers plusieurs entrées. Dans l'autre sens, une entrée ne reçoit qu'une valeur : un nouveau lien prend la place de l'ancien. Une entrée **Objet**, elle, peut recevoir plusieurs objets.

Si tu relies un nœud **LFO** directement à un objet, BBFx ajoute aussi un lien **Objet** entre eux : c'est normal.

**Ctrl+L** avec deux nœuds choisis crée un seul lien, entre deux ports du même nom, ou de **Sortie** vers **Entrée** ou **Amplitude**. Sinon, BBFx affiche « Lien automatique : aucune entrée ne convient ».

Pour retirer un lien : clic droit dessus, puis **Retirer le lien**.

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
| Ctrl+C, Ctrl+V | Copie et colle, avec les liens entre les nœuds copiés. |
| Ctrl+D | Duplique, sans les liens. |

Quand le graphe remplit la vue ou en sort, une petite carte le montre en entier, en bas à droite. Le cadre blanc est la partie visible. Clique dedans pour t'y déplacer.

**Retenir une vue.** **Ctrl+1** à **Ctrl+9** gardent la place et le zoom ; **1** à **9** y reviennent. Le projet n'enregistre pas ces vues.

## Le menu d'un nœud

Il s'ouvre par un clic droit sur le **titre** du nœud.

![Clic droit sur le titre d'un nœud.](../images/graphe_menu_noeud.webp)
*Clic droit sur le titre d'un nœud.*

| Ligne | Effet |
|---|---|
| **Allumer**, **Éteindre** | Allume ou éteint le nœud. Éteint, il n'est plus calculé et son effet disparaît de l'image. Avec plusieurs nœuds choisis, tous changent d'un coup. |
| **MIDI Learn sur une entrée** | Relie une entrée à un bouton de ton [contrôleur](midi.md). |
| **Détacher les particules** | Détache des particules de l'objet qui les porte. |
| **Ajouter un commentaire** | Écrit une note au-dessus du nœud. Ensuite, **Changer le commentaire** la change et **Retirer le commentaire** l'enlève. |
| **Grouper (Ctrl+G)** | Met les nœuds choisis dans un cadre. À partir de deux nœuds. |
| **Retirer de « … »** | Sort le nœud de son groupe. |
| **Scène** | Fait une [scène](scenes-partition.md#créer-une-scène) avec les nœuds choisis, ou les change de scène. |
| **Replier**, **Déplier** | Replie ou déplie le nœud. |
| **Aligner**, **Répartir** | Aligne ou espace les nœuds choisis. À partir de deux nœuds. |
| **Appliquer un effet...** | Pose un effet sur tous les objets choisis. À partir de deux objets. |
| **Enregistrer en preset** | Enregistre ce nœud et ses réglages. Voir [les presets](presets-modeles.md). |

Un clic droit dans le vide du cadre d'un groupe permet de le nommer (valide avec **Entrée**), de changer sa couleur, de choisir tous ses nœuds (**Sélectionner tout le groupe**), d'y ajouter les nœuds choisis (**Ajouter la sélection au groupe**) ou de le défaire (**Dégrouper (garder les nœuds)**).

**Supprimer le groupe et ses nœuds** supprime le groupe et ses nœuds, sauf l'horloge `time`. Une scène du groupe part avec tous ses nœuds, même ceux qui ne sont pas dans le groupe.

## Régler un nœud

L'**Inspecteur** (F3) montre le nœud choisi : ses réglages, puis ses entrées sous **Entrées**.

![Les réglages d'un objet 3D.](../images/inspector_objet.webp)
*Les réglages d'un objet 3D.*

- Fais glisser un curseur pour changer sa valeur. **Ctrl + clic** dessus permet de la taper ; un double-clic aussi.
- À droite de chaque entrée, une case permet d'écrire la valeur exacte.
- Une entrée grisée reçoit sa valeur d'un lien. Laisse la souris sur son nom : la bulle dit de quel nœud. Un réglage du haut, sous **Réglages**, ne se grise pas ; s'il est relié, c'est quand même le lien qui décide.
- Un **clic droit** sur un curseur ou une case à cocher propose de l'animer dans la [timeline](timeline.md) (**Ajouter à la timeline**) ou de le donner à un contrôleur (**MIDI Learn**). Si rien ne s'ouvre, ce réglage ne s'anime pas, ou un lien le conduit déjà.
- Un message **rouge** en haut dit ce qui manque : « Modèle 3D introuvable ou illisible », « Matière introuvable »…
- Le champ **Nom**, tout en bas, renomme le nœud : tape le nom, puis **Entrée**.
- Chaque changement s'annule avec **Ctrl+Z**.

![Clic droit sur une entrée.](../images/inspector_menu.webp)
*Clic droit sur une entrée.*

Quand plusieurs nœuds sont choisis, l'Inspecteur en donne la liste. S'ils sont du même type, des curseurs communs les règlent tous à la fois. Un seul glissement demande alors plusieurs **Ctrl+Z** pour être annulé.

### Faire bouger une entrée

![Un nœud Calcul : son réglage, puis ses entrées a, b et t.](../images/inspector_calcul.webp)
*Un nœud Calcul : son réglage, puis ses entrées a, b et t.*

Une entrée réglée à la main ne bouge plus. Quatre façons de l'animer :

- un **lien** depuis un autre nœud ;
- une **piste** de la [timeline](timeline.md#dessiner-un-mouvement), par **Ajouter à la timeline** au clic droit sur l'entrée ;
- un **contrôleur**, par **MIDI Learn** au même endroit ;
- un **fader** ou un pad du [mode Performance](performance.md).

La [console](console.md) (F2) la règle aussi, avec le nom du nœud, celui de l'entrée et la valeur :

```lua
set("lampe", "position.y", 80)
```

## L'horloge

Le nœud `time` existe toujours. Il donne le temps qui passe (**Durée de l'image**, **Temps total**) et le tempo (**Battements**, **Place dans le battement**). Les nœuds qui en ont besoin s'y relient tout seuls.

La liste des nœuds propose un nœud **Horloge** : c'est la même horloge. Tu n'as pas besoin d'en ajouter un.

## Un effet qui bouge tout seul

Le schéma le plus utile de BBFx tient en trois nœuds :

1. une **source** qui bouge : [Musique](musique.md#relier-la-musique-au-graphe) (le morceau), **LFO** (va-et-vient), **Rampe** (va vers une valeur à vitesse constante), **Manette** (sticks, gâchettes et boutons) ;
2. un nœud **Conversion de plage**, qui change l'échelle : de -1 à 1 vers 20 à 60, par exemple. Ses bornes se règlent dans l'Inspecteur ;
3. l'**entrée** à animer : une taille, une couleur, la force d'un effet.

![Le nœud Conversion de plage dans l'Inspecteur : les bornes d'entrée, puis celles de sortie.](../images/inspector_echelle.webp)
*Le nœud Conversion de plage dans l'Inspecteur : les bornes d'entrée, puis celles de sortie.*

![Un nœud LFO et un nœud Conversion de plage font respirer un kaléidoscope.](../images/tuto_effet.webp)
*Un nœud LFO et un nœud Conversion de plage font respirer un kaléidoscope.*

Tous les nœuds sont décrits dans [la référence des nœuds](../reference/noeuds.md).
