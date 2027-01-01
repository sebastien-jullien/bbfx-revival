# Les sorties et le mapping

Une **sortie** est une fenêtre pour un projecteur ou un écran. BBFx peut en ouvrir plusieurs, les déformer et les raccorder.

## Ouvrir une sortie

1. Branche le projecteur et étends l'affichage : Win+P, **Étendre** sous Windows, les réglages d'écran du bureau sous Linux.
2. Ouvre **Projection > Sorties** (Ctrl+Maj+O).
3. Clique sur **Ajouter une sortie**. Une fenêtre sans bordure s'ouvre sur ton écran principal, par-dessus BBFx. Si elle cache tout, reviens à BBFx avec Alt+Tab.
4. Choisis l'écran du projecteur sous **Écran**.
5. Clique sur **Plein écran**. Un deuxième clic remet la sortie en fenêtre.

![La fenêtre Sorties, avec deux sorties.](../images/p_output_manager.webp)
*La fenêtre Sorties, avec deux sorties.*

**F11** met aussi en plein écran, mais seulement la première sortie de la liste. Sans sortie ouverte, il met BBFx lui-même en plein écran. **720p**, **1080p** et **4K** donnent la taille de la fenêtre quand elle n'est pas en plein écran.

### La taille de l'image

**Taille de l'image**, en haut de la fenêtre Sorties, donne la taille de l'image que BBFx calcule. La même image sert à la vue 3D et à toutes les sorties. La taille du moment s'affiche à côté.

| Choix | Taille de l'image |
|---|---|
| **Automatique** | Celle de ta plus grande sortie, sans dépasser 1080p. Sans sortie, ou si la vue 3D est plus fine, celle de la vue 3D. |
| **Celle de la fenêtre de BBFx** | Toujours celle de la vue 3D. |
| **720p**, **1080p**, **1440p**, **4K** | La taille choisie, quelle que soit la fenêtre de BBFx. |

**Automatique** convient presque toujours : avec un projecteur en 1080p, l'image reste nette au mur même si la fenêtre de BBFx est petite. Prends **4K** pour un projecteur 4K, si ta carte graphique suit. Quand une sortie est plus grande que l'image qu'elle reçoit, une ligne le dit, avec les deux tailles.

Ce choix est gardé sur ton ordinateur, pas dans le projet. **Échelle du rendu**, dans les [réglages](../reference/reglages-fichiers.md), réduit ou agrandit les deux premiers choix. Une vidéo ou des images exportées ont toujours la taille demandée à l'export.

Les sorties sont gardées dans le projet et se rouvrent avec lui. Un projet qui n'en a aucune laisse en place celles qui sont ouvertes.

**Retirer** ferme une sortie et perd ses réglages : Ctrl+Z ne la ramène pas. Pour la cacher seulement, sers-toi de **Cacher** dans la fenêtre [Toutes les sorties](#surveiller).

## Redresser l'image

Un projecteur placé de côté donne une image de travers. Dans la fenêtre Sorties, ouvre **Warp**, coche **Allumer le warp** et déplace les quatre coins à la souris. Un double-clic remet un coin à sa place. **Avancé (en chiffres)** permet de les régler au millième. Les coins portent le nom de ce que tu vois au mur : **TL** est en haut à gauche, **BR** en bas à droite.

Le plus rapide : quatre clics sur la surface.

1. Clique sur **Calibrer (en 4 clics)**. Une mire remplace l'image sur la sortie.
2. Va avec la souris dans la fenêtre de la sortie, et clique sur les quatre coins de ta surface, dans cet ordre : en haut à gauche, en haut à droite, en bas à gauche, en bas à droite. La fenêtre Sorties rappelle lequel vient.
3. Au quatrième clic, l'image prend la forme de la surface.

**Échap** arrête, et rend l'image d'avant.

Pour une surface bombée, ouvre **Warp en grille (4x4)**, coche **Allumer le warp en grille** et déplace les seize points. L'image va à l'inverse du point : tire-le vers la droite, et elle part vers la gauche. Un double-clic remet un point à sa place. La grille ne marche pas en même temps que les quatre coins : décoche d'abord **Allumer le warp**.

**Annuler le warp** remet les quatre coins d'une sortie, **Remettre la grille à plat** sa grille. **PANIC Warp** remet les coins de toutes les sorties, sans toucher aux grilles ; **Ctrl+Maj+1** ([PANIC ALL](performance.md#panic)) remet tout. **Ctrl+Z** annule chacun de ces gestes.

Pour animer les coins ou les bords depuis le graphe, relie un nœud [Warp](../reference/noeuds-sorties.md#warp-warpnode) ou un nœud [Bords fondus](../reference/noeuds-sorties.md#bords-fondus-blendnode).

> Un projet d'avant la 3.6.1 garde l'image qu'il projetait : ses coins et ses bords sont retournés à l'ouverture. Ses nœuds **Warp** et **Bords fondus** comptent toujours depuis le bas, comme le dit leur réglage **Compté depuis**.

## Raccorder deux projecteurs

Chaque projecteur montre une moitié de l'image, avec une bande commune au milieu. **Bords fondus** adoucit cette bande.

1. Dans la fenêtre [Zones de projection](#projeter-sur-plusieurs-surfaces), crée deux zones qui se recouvrent :

| Zone | **X** | **Y** | **W** | **H** |
|---|---|---|---|---|
| à gauche | 0 | 0,23 | 0,54 | 0,54 |
| à droite | 0,46 | 0,23 | 0,54 | 0,54 |

2. Donne une sortie à chaque zone.
3. Dans la fenêtre Sorties, ouvre **Bords fondus** et coche **Allumer les bords fondus** pour les deux sorties.
4. Règle **Droite** sur la sortie de gauche et **Gauche** sur celle de droite : 0,15 dans cet exemple.
5. Règle **Gamma** jusqu'à ce que la bande commune ne se voie plus.

Avec **W** et **H** égaux, l'image garde ses proportions. **Haut** et **Bas** servent quand un projecteur est au-dessus de l'autre.

**Bords fondus automatiques** met ces bords à 0,15 pour deux sorties placées sur des écrans voisins. Choisis d'abord l'écran de chacune sous **Écran**. Il ne crée pas les zones. **Annuler les bords fondus** remet les bords d'une sortie à zéro.

## Projeter sur plusieurs surfaces

**Projection > Zones de projection** (Ctrl+Maj+S) découpe l'image en zones, une par surface. Une sortie ne montre qu'une zone : il faut une sortie par surface.

![La fenêtre Zones de projection.](../images/p_surface_editor.webp)
*La fenêtre Zones de projection.*

1. **Image de fond...** affiche une photo du lieu pour te repérer. **Retirer le fond** l'enlève.
2. **Surface** donne la largeur et la hauteur du plan, en mètres. C'est un repère : le plan montre un trait par mètre, et l'image projetée n'en dépend pas.
3. **Ajouter une zone** ajoute une zone, comme **Ajouter une zone ici** au clic droit dans le vide. Glisse-la, et tire ses coins ou ses bords.
4. Pour chaque zone, choisis la sortie : **Sortie 0**, **Sortie 1**… Donner cette sortie à une autre zone la retire à la première. **Aucune** libère la zone.

Une zone placée en haut du plan montre le haut de l'image. La fenêtre [Toutes les sorties](#surveiller) montre exactement ce qui est projeté.

> Une zone placée avec une version d'avant la 3.6.1 garde l'image qu'elle projetait.

Plus bas, deux autres réglages concernent la zone. Ils n'ont d'effet que si elle a une sortie :

- **Warp de la zone** : coche **Allumer** et place les quatre coins. 0 et 1 sont les bords de la sortie ; un coin peut aller de -0,5 à 1,5. Cette déformation prend la place de celle de la sortie, qui revient quand tu décoches. Régler le warp de cette sortie dans la fenêtre Sorties change alors celui de la zone ;
- **Bords fondus de la zone** : la même chose pour les bords.

**Retirer la zone** supprime la zone choisie. **Tout réinitialiser** les supprime toutes, après confirmation. **Ctrl+Z** annule un ajout, une suppression, un déplacement, un changement de taille, de nom, de sortie, de déformation, de bords ou de caméra, ainsi que l'image de fond et la taille du plan.

Si l'écran d'une sortie n'est pas branché à l'ouverture du projet, BBFx le dit et montre cette sortie en petit sur l'écran principal.

### Donner sa caméra à une zone

D'habitude, toutes les zones montrent un morceau de la même image. Avec **Caméra de la zone**, une zone montre la scène depuis son propre point de vue : le côté d'un cube, par exemple, pendant qu'une autre montre sa face.

1. Donne d'abord une sortie à la zone.
2. Coche **Caméra de la zone**. La zone part de la vue en cours.
3. Règle **Place**, **Tourner** (gauche et droite), **Inclinaison** (haut et bas) et **Objectif** (l'angle de vue : plus petit, il rapproche).

Le plus simple est de placer la vue 3D où tu veux, puis de cliquer sur **Prendre la vue de la scène**. Décoche la case pour revenir à l'image commune ; ta caméra est retenue.

BBFx dessine la scène une fois de plus pour chaque zone qui a sa caméra : surveille les images par seconde.

### Retenir les réglages des zones

Un pad d'accord du [mode Performance](performance.md#donner-une-action-à-un-pad) peut rappeler la déformation et les bords propres à chaque zone (**Warp de la zone** et **Bords fondus de la zone**), avec la place, la direction et l'angle de vue de la caméra. Clic droit sur le pad, puis **Prendre la scène**.

Si un nœud **Caméra** allumé ou un [plan](cameras.md) conduit déjà la caméra, c'est lui qui décide : le pad ne la déplace pas.

La place, la taille et la sortie des zones ne sont pas retenues.

Le bouton **Prendre la scène** de la fenêtre Zones de projection fait la même capture : choisis l'accord dans la liste. C'est le pad de cet accord qui la rappelle, pas la lecture de la timeline.

## Surveiller

**Projection > Toutes les sorties** (Ctrl+Maj+M) montre toutes les sorties d'un coup. **Cacher** en cache une, **Afficher** la remontre. Les lettres **W**, **B** et **G** sont vertes quand la déformation, les bords ou la grille sont en marche. **Scène en cours** montre l'accord en cours, s'il rappelle une scène retenue avec **Prendre la scène**.

![La fenêtre Toutes les sorties.](../images/p_master_view.webp)
*La fenêtre Toutes les sorties.*

## Envoyer l'image à un autre logiciel

Pour un mur de LED, utilise [Vidéo vers LED (Art-Net)](dmx.md).

> **Spout et NDI ne sont pas inclus dans BBFx.** Les nœuds **Sortie Spout**, **Partage d'image** et **Sortie NDI** existent, mais rien ne part. Dans la fenêtre Sorties, la case de **Partage de textures** est grisée. Le nœud l'écrit dans l'Inspecteur : *« Le partage de textures est absent de cette version de BBFx »*. Les témoins `[SPT]` et `[NDI]` restent éteints.

Une sortie est une fenêtre ordinaire du système : un logiciel qui sait capturer une fenêtre ou un écran peut la reprendre.

## S'entraîner

L'exemple technique `demo_projection_mapping` donne une scène facile à lire. Elle n'ouvre aucune sortie : ajoute les tiennes.
