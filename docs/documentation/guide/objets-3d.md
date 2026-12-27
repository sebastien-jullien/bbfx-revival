# Les objets 3D

## Ajouter un objet

Le plus simple : l'**Asset Browser**, un onglet à côté de la timeline. S'il est fermé, Ctrl+Shift+A l'ouvre.

![L'Asset Browser. À gauche, les catégories.](../images/asset_browser.webp)
*L'Asset Browser. À gauche, les catégories.*

1. Choisis **Meshes** à gauche.
2. Double-clique sur un objet : il arrive au centre de la scène. Ou fais-le glisser dans la vue 3D, à l'endroit voulu.

Un clic droit sur un élément, puis **Add to Favorites**, le place en tête de liste.

Un `SceneObjectNode` est créé. Tu peux aussi le créer dans le graphe, puis écrire dans **Mesh** le nom d'un [objet livré](../reference/ressources.md#les-objets-3d), par exemple `ogrehead.mesh`.

Un objet très petit ou très grand est mis tout seul à une taille qui tient dans la vue. S'il prend trop de place, recule avec la molette.

## Ses réglages

| Réglage | Effet |
|---|---|
| **Mesh** | La forme. L'image ou la matière posée sur l'objet reste. |
| **Material** | La [matière](matieres-textures.md#poser-une-matière). **(from the mesh)** : l'objet garde la sienne. |
| **Picture on**, **Picture size**, **Screen light**… | Comment se pose [l'image ou la vidéo](video.md#la-placer-sur-lobjet) reliée à `material_source`. |
| **Visible** | Le montre ou le cache. |
| **Parent** | L'objet qui le porte : il en suit les mouvements, les rotations et la taille. **None** le laisse libre. Voir [attacher un objet à un autre](#attacher-un-objet-à-un-autre). |
| **Applied Effects** | Les effets reliés à l'objet. La case les allume ou les éteint, **X** les détache sans supprimer leur nœud, **+** en ajoute un. |
| **DAG Priority** | Cochée, un lien décide seul de l'axe qu'il commande : tes gestes dans la vue 3D n'y comptent pas. Décochée, les deux s'ajoutent. |

Ses entrées `position`, `rotation` et `scale` se relient et s'automatisent. Les rotations sont en degrés.

## La liste des objets

![Scene Hierarchy (F8).](../images/p_scene_hierarchy.webp)
*Scene Hierarchy (F8).*

| Signe | Sens |
|---|---|
| **O** ou **o** | Visible ou caché. Un clic change. |
| Une lettre entre crochets | Ce qu'est la ligne : **[M]** un objet 3D, **[T]** un texte, **[L]** une lampe, **[E]** un lieu, **[P]** des particules, **[C]** une caméra, **[S]** un ciel, **[F]** un brouillard, **[X]** un effet d'image. |
| **#** ou **.** | Verrouillé ou libre. Un objet verrouillé ne se choisit plus dans la vue 3D. |

Un clic droit propose **Focus**, qui cadre l'objet dans la vue 3D, **Hide**, **Lock** et **Delete**.

### Attacher un objet à un autre

Fais glisser un objet sur un autre dans la liste, ou choisis l'autre dans **Parent**, dans l'Inspector. L'objet ne bouge pas à l'image ; ensuite, il suit celui qui le porte dans ses mouvements, ses rotations et sa taille. Sa position, sa rotation et sa taille se comptent alors à partir de lui.

- Un objet porté peut en porter d'autres : la liste montre tous les niveaux.
- Cacher un objet cache aussi ceux qu'il porte.
- Pour le détacher, lâche-le dans le vide, sous la liste, ou remets **Parent** à **None**. Il reste où il est.

L'attache est gardée dans le projet, et **Ctrl+Z** l'annule.

## Éclairer

Sans lampe, les objets sont ternes et sans relief, parfois presque noirs. Ajoute un `LightNode`. Il arrive au centre de la scène, souvent à l'intérieur de l'objet : sors-le de là. Dans l'Inspector, sous **Input Ports**, écris par exemple 60 pour `position.x`, 80 pour `position.y` et 120 pour `position.z`.

**Type** choisit la sorte de lampe :

- `point` éclaire autour d'elle, comme une ampoule ;
- `directional` éclaire toute la scène depuis le haut, comme le soleil à midi ;
- `spot` fait un cône de lumière vers le bas.

![Les réglages d'une lampe.](../images/inspector_lampe.webp)
*Les réglages d'une lampe.*

**Diffuse** règle la couleur, **Power** la force. **Comp** et **Triadic** proposent des couleurs assorties : un clic prend la couleur. Tant que la lampe est blanche, elles sont blanches aussi.

Les ombres, les faisceaux, les images projetées et les rampes de projecteurs sont décrits dans [les lumières](lumieres.md). Pour éclairer toute la scène d'un coup, avec de vrais reflets, prends [un lieu](rendu.md#éclairer-avec-un-lieu).

## Déformer

| Nœud | Effet |
|---|---|
| [PerlinFxNode](../reference/noeuds-effets.md#perlinfxnode) | Des bosses qui bougent. Le mouvement historique de BBFx. |
| [WaveVertexShader](../reference/noeuds-effets.md#wavevertexshader) | Une vague qui traverse l'objet. |
| [ShaderFxNode](../reference/noeuds-effets.md#shaderfxnode) | Une forme ou une couleur calculée par la carte graphique. Voir [les shaders](shaders.md). |

Pour tordre, gonfler, fondre ou faire exploser un objet, prends plutôt un [DeformNode](essaims-formes.md#déformer-un-objet).

Relie la sortie `entity` de l'objet à l'entrée `entity` de l'effet. **Apply FX**, au clic droit sur l'objet dans la vue 3D, le fait pour toi. Le bouton **+** de l'Inspector aussi, sauf pour le `ShaderFxNode`.

Dans le `PerlinFxNode`, `displacement` est une proportion de la taille de l'objet : 0,25 déplace la surface d'un quart.

> Dans un projet d'avant la 3.6.1, un `WaveVertexShader` montre une tête d'ogre à la place de l'objet. Pour qu'il déforme ton objet, mets son réglage **Model** sur `linked`.

## Faire tourner un objet sur la musique

1. Dans un projet vide (Ctrl+N), ajoute `cube_1m.mesh` depuis l'Asset Browser, puis une lampe placée [comme plus haut](#éclairer).
2. Clique sur l'onglet **Timeline**, à côté de l'Asset Browser, puis sur **+Lane**.
3. Clic droit sur le nom de la piste : **Assign Port**, le cube, puis `rotation.y`.
4. Double-clique sur la piste, au début de **Bar 1** (battement 0), puis au début de **Bar 2** (battement 4). Deux images clés apparaissent.
5. Double-clique sur chaque image clé. Pour la première, écris 0 dans **Beat** et 0 dans **Value** ; pour la seconde, 4 et 360. **Value** est un curseur : Ctrl + clic permet d'y écrire. Valide avec **OK**.
6. Clique sur **[]** pour revenir au début, puis appuie sur **Espace**. Le cube fait un tour en quatre battements.

![Le cube à mi-course. La piste monte de 0 à 360 degrés.](../images/tuto_tour.webp)
*Le cube à mi-course. La piste monte de 0 à 360 degrés.*

## Jouer une animation

`ninja.mesh`, `robot.mesh` et `fish.mesh` contiennent des mouvements enregistrés. Relie la sortie `entity` de l'objet à l'entrée `entity` d'un [AnimationStateNode](../reference/noeuds-animation.md#animationstatenode) : la première animation démarre. Pour une autre, écris son nom dans **Animation** ; `available_animations`, plus bas, donne la liste.

L'exemple technique `demo_anim_joystick` conduit une animation avec une manette.

## Le décor

- [SkyboxNode](../reference/noeuds-environnement.md#skyboxnode) : le fond, uni (`color`), en dégradé (`gradient`) ou en ciel complet (`skybox`). Pour un autre ciel, écris son nom dans **Skybox Material** : `BBFx/MorningSkyBox`, par exemple. [Tous les ciels en images](../reference/ressources.md#pour-le-ciel).
- [EnvironmentNode](rendu.md#éclairer-avec-un-lieu) : un lieu entier, avec sa lumière, ses reflets et son sol.
- [FogNode](rendu.md#la-brume) : le brouillard. Choisis son **Type** (`linear`, `exp` ou `exp2`) : d'office, `none` n'en met pas.

![Le même bleu en `color` et en `gradient`, puis un ciel complet.](../images/ciels.webp)
*Le même bleu en `color` et en `gradient`, puis un ciel complet.*

La liste des objets livrés est dans [les ressources](../reference/ressources.md).
