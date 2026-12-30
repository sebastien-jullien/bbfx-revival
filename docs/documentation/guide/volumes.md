# Projeter sur un volume

Un cube, une façade, des panneaux de scène : avec un nœud **Images par face**, chaque face d'un objet porte sa propre image.

![Une image par face d'un cube.](../images/volume.webp)
*Une image par face d'un cube.*

## Partir d'un modèle

Dans **Fichier > Nouveau à partir d'un modèle**, trois modèles ont tout préparé : le support, les images, un point de vue et une zone par projecteur.

| Modèle | Support |
|---|---|
| `mapping_cube` | Un cube vu par l'arête, un projecteur par côté. |
| `mapping_facade` | La façade d'un bâtiment, deux projecteurs dont les images se fondent. |
| `mapping_stage` | Sept panneaux et une cabine de DJ, un projecteur de chaque côté. |

Il te reste à :

1. changer le support : dans le nœud `support`, choisis ton fichier 3D avec **Modèle 3D** ;
2. mettre tes images : relie-les au nœud `faces` ;
3. régler les coins de chaque sortie sur le vrai décor : voir [redresser l'image](sorties-mapping.md#redresser-limage).

## Habiller un objet à la main

1. Crée un nœud **Images par face** et relie la sortie **Objet** de ton objet 3D à son entrée **Objet**.
2. Relie des vidéos, des textures ou des dessins, de **Face 1** à **Face 8**.

Chaque partie du modèle est une face, dans l'ordre du fichier. S'il y a moins d'images que de faces, elles reviennent. **Faces** n'en habille que les premières ; une partie appelée `rest` garde toujours sa matière.

| Réglage | Effet |
|---|---|
| **Images** | **Une par face**, ou **Une sur tout l'objet** : une seule image projetée sur l'ensemble. |
| **Avancer tous les** | En battements : les images passent d'une face à la suivante. |
| **Décalage** | La même chose, à la main ou par un lien. |
| **Ajustement** | **Remplir** garde les proportions de l'image, **Étirer** la montre tout entière. |
| **Lumière des arêtes** | Un trait de lumière autour de chaque face. |
| **Lumière de l'image** | À 0, l'image est peinte sur l'objet ; plus haut, il brille comme un écran. |
| **Son** | Chaque face s'éclaire avec sa part du son, la première avec les basses. |

## Ouvrir une pièce derrière chaque face

Monte **Profondeur de la pièce** : la face semble s'ouvrir, et l'image est sur le mur du fond. L'effet est juste pour qui se tient à la place de la caméra : mets-la là où sera le public.

![Des pièces derrière les faces d'un cube.](../images/volume_piece.webp)
*Des pièces derrière les faces d'un cube.*

## Préparer ton propre support

Dessine ton décor dans un logiciel 3D, avec une matière différente pour chaque face, puis exporte-le en `.obj` ou en `.glb`. Le réglage **Modèle 3D** d'un objet l'ouvre directement.
