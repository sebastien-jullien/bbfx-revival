# Les tunnels

Un nœud **Tunnel** fait avancer la vue dans un conduit sans fin. Ses parois portent une vidéo, un texte ou des dalles qui s'allument avec les notes.

![Un film sur les parois d'un tunnel.](../images/tunnel.webp)
*Un film sur les parois d'un tunnel.*

## Un premier tunnel

1. Dans le panneau **Graphe**, crée un nœud **Tunnel**. Il arrive autour de la vue du moment.
2. Crée un nœud vidéo, choisis son film, puis relie-le à l'entrée **Première image** du tunnel.
3. Règle **Vitesse** : elle se compte en anneaux par battement. En dessous de 0, tu recules.

Un tunnel est fait d'anneaux, posés l'un après l'autre. **Longueur d'un anneau** sert de mesure à tout le reste : les virages, les embranchements, les dalles.

## Sa forme et son chemin

| Réglage | Effet |
|---|---|
| **Section** | La forme du conduit : **Rond**, **Carré**, **Hexagone**, **Étoile**, **Couloir** ou **Fente**. |
| **Seconde section**, **Passage** | Une deuxième forme, et le passage de l'une à l'autre. |
| **Trajet** | **Droit**, **Courbe**, **Hélice**, **Montagnes russes** ou **Au hasard**. |
| **Virages**, **Longueur des virages** | Leur force, et la distance de l'un au suivant. |
| **Torsion** | La paroi s'enroule sur elle-même. |
| **Rotation** | Tout le tunnel tourne autour de la vue. |
| **Étranglement** | Des passages étroits. Le tunnel ne se ferme jamais. |
| **Vague** | Une onde court le long de la paroi. |

## Ce que portent les parois

Relie jusqu'à quatre images, de **Première image** à **Quatrième image**. **Suite des images** dit comment elles se partagent la place : **D'un anneau à l'autre**, **D'une paroi à l'autre** ou **Au hasard**.

- **Images autour** et **Anneaux par image** donnent leur taille.
- **Haut de l'image** sur **Vers le plafond** met les images debout, des deux côtés d'un couloir : c'est le bon choix pour un texte.
- **Cascade** fait descendre la première image d'anneau en anneau : chacun la montre un peu après le précédent.
- **Deux couleurs** remplace les couleurs du film par les deux de ton choix, **Couleur des sombres** et **Couleur des clairs**.
- **Lumière de l'image** : à 0, l'image est peinte sur la paroi et il faut une lampe pour la voir ; plus haut, elle brille comme un écran.

## Des dalles

**Dalles** découpe la paroi. Chaque dalle porte **Un morceau chacune**, **L'image entière** ou **Une image chacune**.

Monte **Notes des dalles** : chaque dalle s'allume sur sa note. **Dalles retirées** en enlève une partie, et ce qu'il y a dehors paraît.

![Un couloir de dalles qui suivent les notes.](../images/tunnel_dalles.webp)
*Un couloir de dalles qui suivent les notes.*

## Des embranchements

**Embranchement tous les** donne le nombre d'anneaux d'un embranchement au suivant ; à 0, il n'y en a pas. **Branche choisie par** décide du chemin :

| Choix | Chemin pris |
|---|---|
| **À tour de rôle** | À droite, puis à gauche. |
| **Au hasard** | L'un ou l'autre. Le même **Tirage** redonne les mêmes chemins. |
| **Musique** | À gauche si les graves dominent, à droite si ce sont les aigus. |
| **Réglage « Branche »** | Celui que tu choisis : relie **Branche** à un pad ou à une manette. |

## Le faire suivre la musique

- **Son** élargit chaque anneau avec sa note.
- **Coups** envoie un renflement au loin à chaque grosse caisse, **Lumière qui court** une lumière.

## Mettre un objet ou une lampe dans le tunnel

Relie les sorties **Point en avant X**, **Point en avant Y** et **Point en avant Z** à la place d'un objet ou d'une lampe : il reste devant toi, au milieu du conduit, dans tous les virages. **Point en avant** règle sa distance.

> Dans la galerie, la famille **Tunnels** a quatre effets prêts à l'emploi. Toutes les entrées du nœud sont dans la [référence](../reference/noeuds-scene.md).
