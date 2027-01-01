# Les objets 3D

## Ajouter un objet

Le plus simple : le panneau **Ressources**, un onglet à côté de la timeline. S'il est fermé, Ctrl+Maj+A l'ouvre.

![Le panneau Ressources. À gauche, les catégories.](../images/asset_browser.webp)
*Le panneau Ressources. À gauche, les catégories.*

1. Choisis **Modèles 3D** à gauche.
2. Double-clique sur un objet : il arrive au centre de la scène. Ou fais-le glisser dans la vue 3D, à l'endroit voulu.

Un clic droit sur un élément, puis **Ajouter aux favoris**, le place en tête de liste.

Un nœud **Objet 3D** est créé. Tu peux aussi le créer dans le graphe, puis écrire dans **Modèle 3D** le nom d'un [objet livré](../reference/ressources.md#les-objets-3d), par exemple `ogrehead.mesh`.

Pour montrer ton propre objet, donne à **Modèle 3D** le chemin de son fichier : `.obj`, `.glb`, `.fbx` et d'autres. Tes liens et tes réglages restent. Pour poser une image sur chacune de ses faces, voir [projeter sur un volume](volumes.md).

Un objet très petit ou très grand est mis tout seul à une taille qui tient dans la vue. S'il prend trop de place, recule avec la molette.

## Ses réglages

| Réglage | Effet |
|---|---|
| **Modèle 3D** | La forme. L'image ou la matière posée sur l'objet reste. |
| **Matière** | La [matière](matieres-textures.md#poser-une-matière). **(celle du modèle)** : l'objet garde la sienne. |
| **Pose de l'image**, **Taille de l'image**, **Écran**… | Comment se pose [l'image ou la vidéo](video.md#la-placer-sur-lobjet) reliée à **Source de la matière**. |
| **Visible** | Le montre ou le cache. Relié, il suit le lien ; lien retiré, il reprend ton choix. |
| **Attaché à** | L'objet qui le porte : il en suit les mouvements, les rotations et la taille. **(aucun)** le laisse libre. Voir [attacher un objet à un autre](#attacher-un-objet-à-un-autre). |
| **Effets appliqués** | Les effets reliés à l'objet. La case les allume ou les éteint, **X** les détache sans supprimer leur nœud, **+** en ajoute un. Glisse `::` pour changer l'ordre : le dernier de la liste passe devant les autres. |
| **Priorité au graphe** | Cochée, un lien décide seul de l'axe qu'il commande : tes gestes dans la vue 3D n'y comptent pas. Décochée, les deux s'ajoutent. |

Ses entrées **Place**, **Rotation** et **Taille** se relient et s'automatisent. Les rotations sont en degrés.

## La liste des objets

![Objets de la scène (F8).](../images/p_scene_hierarchy.webp)
*Objets de la scène (F8).*

| Signe | Sens |
|---|---|
| **O** ou **o** | Visible ou caché. Un clic change. |
| Une lettre entre crochets | Ce qu'est la ligne : **[M]** un objet 3D, un essaim, une sculpture, un tunnel, un monde ou une structure de scène, **[T]** un texte, **[G]** un graphisme, **[L]** une lampe, une rampe ou des appareils de lumière, **[E]** un lieu, **[P]** des particules ou des rubans, **[C]** une caméra ou un plan de caméra, **[S]** un ciel, **[F]** un brouillard, **[X]** un effet d'image. |
| **#** ou **.** | Verrouillé ou libre. Un objet verrouillé ne se choisit plus dans la vue 3D. |

Un clic droit propose **Cadrer**, qui cadre l'objet dans la vue 3D, **Cacher**, **Verrouiller** et **Supprimer**.

### Attacher un objet à un autre

Fais glisser un objet sur un autre dans la liste, ou choisis l'autre dans **Attaché à**, dans l'Inspecteur. L'objet ne bouge pas à l'image ; ensuite, il suit celui qui le porte dans ses mouvements, ses rotations et sa taille. Sa position, sa rotation et sa taille se comptent alors à partir de lui.

- Un objet porté peut en porter d'autres : la liste montre tous les niveaux.
- Cacher un objet cache aussi ceux qu'il porte.
- Pour le détacher, lâche-le dans le vide, sous la liste, ou remets **Attaché à** à **(aucun)**. Il reste où il est.

L'attache est gardée dans le projet, et **Ctrl+Z** l'annule.

## Éclairer

Sans lampe, les objets sont ternes et sans relief, parfois presque noirs. Ajoute un nœud **Lumière**. La lampe arrive en haut à droite, devant l'objet, et éclaire le centre de la scène. Pour la déplacer, change **Place X**, **Place Y** et **Place Z** dans l'Inspecteur, sous **Entrées**.

**Sorte de lampe** propose :

- **Point** éclaire autour d'elle, comme une ampoule ;
- **Soleil** éclaire toute la scène dans la même direction, comme le soleil ;
- **Spot** fait un cône de lumière, vers le centre de la scène au départ.

![Les réglages d'une lampe.](../images/inspector_lampe.webp)
*Les réglages d'une lampe.*

**Couleur** règle la couleur, **Puissance** la force. **Compl.** et **Triadique** proposent des couleurs assorties : un clic prend la couleur. Tant que la lampe est blanche, elles sont blanches aussi.

Les ombres, les faisceaux, les images projetées et les rampes de projecteurs sont décrits dans [les lumières](lumieres.md). Pour éclairer toute la scène d'un coup, avec de vrais reflets, prends [un lieu](rendu.md#éclairer-avec-un-lieu).

## Déformer

| Nœud | Effet |
|---|---|
| [Déformation Perlin](../reference/noeuds-effets.md#déformation-perlin-perlinfxnode) | Des bosses qui bougent. Le mouvement historique de BBFx. |
| [Vague](../reference/noeuds-effets.md#vague-wavevertexshader) | Une vague qui traverse l'objet. |
| [Shader](../reference/noeuds-effets.md#shader-shaderfxnode) | Une forme ou une couleur calculée par la carte graphique. Voir [les shaders](shaders.md). |

Pour tordre, gonfler, fondre ou faire exploser un objet, prends plutôt un nœud [Déformation](essaims-formes.md#déformer-un-objet).

Relie la sortie **Objet** de l'objet à l'entrée **Objet** de l'effet. **Appliquer un effet**, au clic droit sur l'objet dans la vue 3D, le fait pour toi. Le bouton **+** de l'Inspecteur aussi, sauf pour le nœud **Shader**.

Dans le nœud **Déformation Perlin**, **Amplitude** est une proportion de la taille de l'objet : 0,25 déplace la surface d'un quart.

> Dans un projet d'avant la 3.6.1, un nœud **Vague** montre une tête d'ogre à la place de l'objet. Pour qu'il déforme ton objet, mets son réglage **Modèle 3D** sur **Objet relié**.

## Faire tourner un objet sur la musique

1. Dans un projet vide (Ctrl+N), ajoute `cube_1m.mesh` depuis le panneau Ressources, puis [une lampe](#éclairer).
2. Clique sur l'onglet **Timeline**, à côté du panneau Ressources, puis sur **+Piste**.
3. Clic droit sur le nom de la piste : **Attribuer une entrée**, le cube, puis **Rotation Y**.
4. Double-clique sur la piste, au début de la mesure 1 (battement 0), puis au début de la mesure 2 (battement 4). Deux images clés apparaissent.
5. Double-clique sur chaque image clé. Pour la première, écris 0 dans **Battement** et 0 dans **Valeur** ; pour la seconde, 4 et 360. **Valeur** est un curseur : Ctrl + clic permet d'y écrire. Valide avec **OK**.
6. Clique sur **[]** pour revenir au début, puis appuie sur **Espace**. Le cube fait un tour en quatre battements.

![Le cube à mi-course. La piste monte de 0 à 360 degrés.](../images/tuto_tour.webp)
*Le cube à mi-course. La piste monte de 0 à 360 degrés.*

## Jouer une animation

`ninja.mesh`, `robot.mesh` et `fish.mesh` contiennent des mouvements enregistrés. Relie la sortie **Objet** de l'objet à l'entrée **Objet** d'un nœud [Animation d'un personnage](../reference/noeuds-animation.md#animation-dun-personnage-animationstatenode) : la première animation démarre. Pour une autre, écris son nom dans **Animation** ; **Animations du modèle**, plus bas, donne la liste.

L'exemple technique `demo_anim_joystick` conduit une animation avec une manette.

## Le décor

- [Ciel](../reference/noeuds-environnement.md#ciel-skyboxnode) : le fond, uni (**Couleur**), en dégradé (**Dégradé**) ou en ciel complet (**Images du ciel**). Pour un autre ciel, écris son nom dans **Matière** : `BBFx/MorningSkyBox`, par exemple. [Tous les ciels en images](../reference/ressources.md#pour-le-ciel).
- [Lieu](rendu.md#éclairer-avec-un-lieu) : un lieu entier, avec sa lumière, ses reflets et son sol.
- [Brume](rendu.md#la-brume) : le brouillard. Choisis sa **Sorte de brume** (**Linéaire**, **Exponentielle** ou **Exponentielle forte**) : d'office, **Aucune** n'en met pas.

![Le même bleu en Couleur et en Dégradé, puis un ciel complet.](../images/ciels.webp)
*Le même bleu en Couleur et en Dégradé, puis un ciel complet.*

La liste des objets livrés est dans [les ressources](../reference/ressources.md).
