# Les sorties et le mapping

Une **sortie** est une fenêtre pour un projecteur ou un écran. BBFx peut en ouvrir plusieurs, les déformer et les raccorder.

## Ouvrir une sortie

1. Branche le projecteur et étends l'affichage : Win+P, **Étendre** sous Windows, les réglages d'écran du bureau sous Linux.
2. Ouvre **Stage > Output Manager** (Ctrl+Shift+O).
3. Clique sur **Add Output**. Une fenêtre sans bordure s'ouvre sur ton écran principal, par-dessus BBFx. Si elle cache tout, reviens à BBFx avec Alt+Tab.
4. Choisis l'écran du projecteur sous **Monitor**.
5. Clique sur **Fullscreen**. Un deuxième clic remet la sortie en fenêtre.

![Output Manager, avec deux sorties.](../images/p_output_manager.webp)
*Output Manager, avec deux sorties.*

**F11** met aussi en plein écran, mais seulement la première sortie de la liste. **720p**, **1080p** et **4K** donnent la taille de la fenêtre quand elle n'est pas en plein écran.

### La taille de l'image

**Picture size**, en haut de l'Output Manager, donne la taille de l'image que BBFx calcule. La même image sert à la vue 3D et à toutes les sorties. La taille du moment s'affiche à côté.

| Choix | Taille de l'image |
|---|---|
| **Automatic** | Celle de ta plus grande sortie, sans dépasser 1080p. Sans sortie, ou si la vue 3D est plus fine, celle de la vue 3D. |
| **Same as the BBFx window** | Toujours celle de la vue 3D. |
| **720p**, **1080p**, **1440p**, **4K** | La taille choisie, quelle que soit la fenêtre de BBFx. |

**Automatic** convient presque toujours : avec un projecteur en 1080p, l'image reste nette au mur même si la fenêtre de BBFx est petite. Prends **4K** pour un projecteur 4K, si ta carte graphique suit. Quand une sortie est plus grande que l'image qu'elle reçoit, une ligne le dit, avec les deux tailles.

Ce choix est gardé sur ton ordinateur, pas dans le projet. **Render scale**, dans les [réglages](../reference/reglages-fichiers.md), réduit ou agrandit les deux premiers choix. Une vidéo ou des images exportées ont toujours la taille demandée à l'export.

Les sorties sont gardées dans le projet et se rouvrent avec lui. Un projet qui n'en a aucune laisse en place celles qui sont ouvertes.

**Remove** ferme une sortie et perd ses réglages : Ctrl+Z ne la ramène pas. Pour la cacher seulement, sers-toi de **Hide** dans la [Master View](#surveiller).

## Redresser l'image

Un projecteur placé de côté donne une image de travers. Dans l'Output Manager, ouvre **Warp**, coche **Enable Warp** et déplace les quatre coins à la souris. Un double-clic remet un coin à sa place. **Advanced (numeric)** permet de les régler au millième. Les coins portent le nom de ce que tu vois au mur : **TL** est en haut à gauche, **BR** en bas à droite.

Le plus rapide : quatre clics sur la surface.

1. Clique sur **Calibrate (4-click wizard)**. Une mire remplace l'image sur la sortie.
2. Va avec la souris dans la fenêtre de la sortie, et clique sur les quatre coins de ta surface, dans cet ordre : en haut à gauche, en haut à droite, en bas à gauche, en bas à droite. L'Output Manager rappelle lequel vient.
3. Au quatrième clic, l'image prend la forme de la surface.

**Échap** arrête, et rend l'image d'avant.

Pour une surface bombée, ouvre **Grid Warp (4x4)**, coche **Enable Grid Warp** et déplace les seize points. L'image va à l'inverse du point : tire-le vers la droite, et elle part vers la gauche. Un double-clic remet un point à sa place. La grille ne marche pas en même temps que les quatre coins : décoche d'abord **Enable Warp**.

**Reset Warp** remet les quatre coins d'une sortie, **Reset Grid** sa grille. **PANIC Warp** remet les coins de toutes les sorties, sans toucher aux grilles ; **Ctrl+Shift+1** ([PANIC ALL](performance.md#panic)) remet tout. **Ctrl+Z** annule chacun de ces gestes.

Pour animer les coins ou les bords depuis le graphe, relie un [WarpNode](../reference/noeuds-sorties.md#warpnode) ou un [BlendNode](../reference/noeuds-sorties.md#blendnode).

> Un projet d'avant la 3.6.1 garde l'image qu'il projetait : ses coins et ses bords sont retournés à l'ouverture. Ses `WarpNode` et ses `BlendNode` comptent toujours depuis le bas, comme le dit leur réglage **Counted from**.

## Raccorder deux projecteurs

Chaque projecteur montre une moitié de l'image, avec une bande commune au milieu. **Edge Blend** adoucit cette bande.

1. Dans le [Surface Editor](#projeter-sur-plusieurs-surfaces), crée deux zones qui se recouvrent :

| Zone | **X** | **Y** | **W** | **H** |
|---|---|---|---|---|
| à gauche | 0 | 0,23 | 0,54 | 0,54 |
| à droite | 0,46 | 0,23 | 0,54 | 0,54 |

2. Donne une sortie à chaque zone.
3. Dans l'Output Manager, ouvre **Edge Blend** et coche **Enable Blend** pour les deux sorties.
4. Règle **Right** sur la sortie de gauche et **Left** sur celle de droite : 0,15 dans cet exemple.
5. Règle **Gamma** jusqu'à ce que la bande commune ne se voie plus.

Avec **W** et **H** égaux, l'image garde ses proportions. **Top** et **Bottom** servent quand un projecteur est au-dessus de l'autre.

**Auto-Blend** met ces bords à 0,15 pour deux sorties placées sur des écrans voisins. Choisis d'abord l'écran de chacune sous **Monitor**. La sortie de gauche doit être la première de la liste : sinon, les mauvais bords sont adoucis. Il ne crée pas les zones. **Reset Blend** remet les bords d'une sortie à zéro.

## Projeter sur plusieurs surfaces

**Stage > Surface Editor** (Ctrl+Shift+S) découpe l'image en zones, une par surface. Une sortie ne montre qu'une zone : il faut une sortie par surface.

![Le Surface Editor.](../images/p_surface_editor.webp)
*Le Surface Editor.*

1. **Import Background** affiche une photo du lieu pour te repérer. **Clear Background** l'enlève.
2. **Canvas** donne la largeur et la hauteur du plan, en mètres. C'est un repère : le plan montre un trait par mètre, et l'image projetée n'en dépend pas.
3. **Add Zone** ajoute une zone, comme **Add Zone Here** au clic droit dans le vide. Glisse-la, et tire ses coins ou ses bords.
4. Pour chaque zone, choisis la sortie : **Out 0**, **Out 1**… Donner cette sortie à une autre zone la retire à la première. **None** libère la zone.

Une zone placée en haut du plan montre le haut de l'image. La [Master View](#surveiller) montre exactement ce qui est projeté.

> Une zone placée avec une version d'avant la 3.6.1 garde l'image qu'elle projetait.

Plus bas, deux autres réglages concernent la zone. Ils n'ont d'effet que si elle a une sortie :

- **Per-Zone Warp** : coche **Enable** et place les quatre coins. 0 et 1 sont les bords de la sortie ; un coin peut aller de -0,5 à 1,5. Cette déformation prend la place de celle de la sortie, qui revient quand tu décoches ;
- **Per-Zone Blend** : la même chose pour les bords.

**Remove Zone** supprime la zone choisie. **Reset All** les supprime toutes, après confirmation. **Ctrl+Z** annule un déplacement, un changement de taille, de nom, de déformation, de bords ou de caméra.

### Donner sa caméra à une zone

D'habitude, toutes les zones montrent un morceau de la même image. Avec **Custom Camera**, une zone montre la scène depuis son propre point de vue : le côté d'un cube, par exemple, pendant qu'une autre montre sa face.

1. Donne d'abord une sortie à la zone.
2. Coche **Custom Camera**. La zone part de la vue en cours.
3. Règle **Position**, **Turn** (gauche et droite), **Tilt** (haut et bas) et **Lens** (l'angle de vue : plus petit, il rapproche).

Le plus simple est de placer la vue 3D où tu veux, puis de cliquer sur **Take the view of the scene**. Décoche la case pour revenir à l'image commune ; ta caméra est retenue.

BBFx dessine la scène une fois de plus pour chaque zone qui a sa caméra : surveille les images par seconde.

### Retenir les réglages des zones

Un pad d'accord du [mode Performance](performance.md#donner-une-action-à-un-pad) peut rappeler la déformation et les bords propres à chaque zone (**Per-Zone Warp** et **Per-Zone Blend**), avec la place et l'angle de vue de la caméra. Clic droit sur le pad, puis **Capture Scene**.

La place, la taille et la sortie des zones ne sont pas retenues.

Le bouton **Capture Scene** du Surface Editor fait la même capture : choisis l'accord dans la liste. C'est le pad de cet accord qui la rappelle, pas la lecture de la timeline.

## Surveiller

**Stage > Master View** (Ctrl+Shift+M) montre toutes les sorties d'un coup. **Hide** en cache une, **Show** la remontre. Les lettres **W**, **B** et **G** sont vertes quand la déformation, les bords ou la grille sont en marche. **Active Scene** montre l'accord en cours, s'il rappelle une scène retenue avec **Capture Scene**.

![La Master View.](../images/p_master_view.webp)
*La Master View.*

## Envoyer l'image à un autre logiciel

Pour un mur de LED, utilise [ArtnetVideoMapperNode](dmx.md).

> **Spout et NDI ne sont pas inclus dans BBFx.** Les nœuds `SpoutOutputNode`, `TextureShareOutputNode` et `NdiOutputNode` existent, mais rien ne part. Dans l'Output Manager, la case de **Texture Sharing Output** est grisée. Le nœud l'écrit dans l'Inspector : *« Texture sharing is not included in this version of BBFx »*. Les témoins `[SPT]` et `[NDI]` restent éteints.

Une sortie est une fenêtre ordinaire du système : un logiciel qui sait capturer une fenêtre ou un écran peut la reprendre.

## S'entraîner

L'exemple technique `demo_projection_mapping` donne une scène facile à lire. Elle n'ouvre aucune sortie : ajoute les tiennes.
