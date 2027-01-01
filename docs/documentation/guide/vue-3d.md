# La vue 3D

La **Vue 3D** montre la scène. Le public verra la même image, sans la grille ni les repères, et en entier : la Vue 3D en coupe les bords quand il n'a pas la même forme qu'elle. Pour la voir en entier, ouvre une [sortie](sorties-mapping.md).

![Un objet choisi, avec les flèches de déplacement.](../images/viewport_deplacer.webp)
*Un objet choisi, avec les flèches de déplacement.*

## Se déplacer

| Geste | Effet |
|---|---|
| Molette | Avance ou recule. |
| Alt + glisser avec le bouton gauche | Tourne autour du centre. |
| Alt + glisser avec le bouton du milieu | Déplace la vue. |
| **Clic droit maintenu** | Vole dans la scène : la souris regarde, **Z Q S D** avancent (W A S D sur un clavier QWERTY), **E** monte, **C** descend. La molette change la vitesse. |
| Clic droit maintenu + **Ctrl** | Tourne autour de l'objet placé au centre de l'image. |
| **F** | Cadre l'objet choisi. |
| **Début** | Revient à la vue de départ. |
| **1**, **3**, **7** du pavé numérique | Vue de face, de droite, de dessus. Avec Ctrl : le côté opposé. |

Ces gestes déplacent la caméra de travail. Quand la scène a des [plans de caméra](cameras.md#les-plans), un bouton en haut de la vue dit qui tient la caméra : **Plan :** suivi du nom du plan, ou **Caméra libre** quand c'est toi. Bouger la vue te la donne ; un clic sur le bouton la rend au show.

Pour voir par un nœud **Caméra**, décoche **Affichage > Caméra de l'éditeur** : voir [les caméras](cameras.md#le-nœud-caméra).

## Choisir

Un clic sur un objet le choisit. Un clic dans le vide ne choisit plus rien. L'objet choisi se couvre de lignes orange.

## Le menu du clic droit

Un clic droit bref, sans bouger la souris :

- **sur un objet**, propose de poser un effet (**Appliquer un effet**), de le dupliquer (**Dupliquer**), de le supprimer (**Supprimer**), de le cadrer (**Cadrer**), de le cacher (**Cacher**) ou de le verrouiller (**Verrouiller**). Un objet verrouillé ne se choisit plus dans la vue : libère-le dans les [Objets de la scène](objets-3d.md#la-liste-des-objets) ;
- **dans le vide**, propose d'ajouter un objet au sol, à cet endroit (**Ajouter un objet**). Au-dessus de l'horizon, il n'y a pas de sol : l'objet se place en l'air, devant la caméra.

![Clic droit sur un objet : poser un effet.](../images/viewport_menu_objet.webp)
*Clic droit sur un objet : poser un effet.*

![Clic droit dans le vide : ajouter un objet.](../images/viewport_menu_vide.webp)
*Clic droit dans le vide : ajouter un objet.*

## Déplacer, tourner, agrandir

| Outil | Bouton | Touche |
|---|---|---|
| Déplacer | **A:Déplacer** | A |
| Tourner | **E:Tourner** | E |
| Agrandir | **T:Taille** | T |

Attrape ensuite une flèche, un cercle ou un petit carré. **Échap** pendant le geste remet l'objet à sa place. X est en rouge, Y en vert, Z en bleu : les trois traits en bas à gauche de la vue rappellent où ils sont. Pour tourner, attrape un cercle : l'objet suit la souris le long de ce cercle. Pour agrandir, glisse un petit carré vers la droite ; vers la gauche, il rétrécit. Le cube du centre change les trois tailles à la fois.

![L'outil de rotation.](../images/viewport_tourner.webp)
*L'outil de rotation.*

![L'outil de taille.](../images/viewport_taille.webp)
*L'outil de taille.*

**Sans viser les poignées** :

1. appuie sur **G** pour déplacer, **R** pour tourner ou **S** pour agrandir, quel que soit l'outil choisi ;
2. bouge la souris au-dessus de la vue ;
3. **X**, **Y** ou **Z** limite le geste à un axe. Sans axe, **R** tourne autour de la verticale ;
4. un clic dans la vue valide, **Échap** annule.

Les autres boutons de la barre :

- **Monde**, **Objet** : déplace selon les axes de la scène, ou selon ceux de l'objet. Un clic passe de l'un à l'autre.
- **Aimant** : avance par pas réguliers. **Ctrl** l'active le temps d'un geste. Le champ à côté règle le pas du déplacement ; la rotation avance toujours de 5 en 5 degrés, la taille de 10 en 10 %.

Ces gestes décalent l'objet sans toucher à ses entrées. Un objet animé par la timeline garde donc son mouvement, décalé. Sur un axe relié à un nœud, c'est le lien qui l'emporte : pour garder les deux, décoche **Priorité au graphe** dans l'Inspecteur. Les décalages se lisent dans l'Inspecteur, sous **Décalages du gizmo**, et **Tout réinitialiser** les efface.

Les lampes et les particules se déplacent aussi avec les flèches, mais elles ne se tournent pas et ne s'agrandissent pas. Choisis-les dans le graphe ou dans les **Objets de la scène** (F8). Le geste change directement leurs entrées **Place**.

## Les aides à l'écran

- **Grille** : le quadrillage du sol.
- **Repères** : les images par seconde, la taille du panneau et les axes. L'éteindre cache aussi la grille.

Elles n'apparaissent ni en mode Performance, ni sur les sorties, ni dans les exports.
