# Les particules

De la fumée, du feu, de la neige, des étoiles : un nœud **Particules** lance des milliers de petites images. Pour des centaines de milliers de grains, qui prennent la forme d'un modèle ou d'un mot, prends plutôt un nœud [Grains](essaims-formes.md#des-particules-par-centaines-de-milliers).

## Ajouter des particules

1. Dans le panneau Ressources, ouvre **Particules**.
2. Double-clique sur un modèle, ou fais-le glisser dans la vue 3D.

![Les réglages des particules.](../images/inspector_particules.webp)
*Les réglages des particules.*

**Modèle de particules** change de modèle. **Allumé** allume ou éteint les particules. Les 24 modèles livrés sont [montrés en images](../reference/ressources.md#les-modèles-de-particules).

## Les accrocher à un objet

Relie la sortie **Objet** d'un objet à l'entrée **Objet** des particules : elles partent de l'objet et le suivent. **Détacher les particules**, au clic droit sur le titre du nœud, les libère : elles vont à la place donnée par leurs entrées **Place**.

![Une fontaine accrochée à un cube.](../images/tuto_particules.webp)
*Une fontaine accrochée à un cube.*

## Les régler en direct

| Entrée | Effet |
|---|---|
| **Débit** | Particules lancées par seconde. |
| **Durée de vie** | Durée de vie, en secondes. |
| **Vélocité** | Vitesse de départ : 1 = celle du modèle, 2 = le double. |
| **Vitesse** | Vitesse d'ensemble : 1 = normale, 0 = figées. |
| **Taille des particules** | Taille : 1 = celle du modèle, 2 = le double. |
| **Couleur : rouge**, **Couleur : vert**, **Couleur : bleu**, **Couleur : opacité** | Couleur et opacité. |
| **Place X**, **Place Y**, **Place Z** | Place dans la scène. Accrochées : décalage à partir de l'objet, multiplié par son échelle. |

Le débit, la durée de vie, la vitesse de départ, la taille et les quatre couleurs partent de -1 : le modèle garde alors sa propre valeur. Remets -1 pour la retrouver. **Vitesse** part de 1 ; à -1, les particules se figent.

Deux choses à savoir :

- pour la couleur, règle **Couleur : rouge**, **Couleur : vert** et **Couleur : bleu** ensemble, même si tu ne veux changer que l'opacité : celles qui restent à -1 comptent pour 0 ;
- avec **Débit** à 0, plus aucune particule ne naît, et celles qui sont là finissent leur vie. Éteindre le nœud les fait disparaître d'un coup.

> Dans un projet d'avant la 3.6.1, un débit de 0 n'arrête rien : le dernier débit continue. Pour que 0 arrête, mets le réglage **Débit à zéro** du nœud sur **Arrête l'émission**.

Pour faire jaillir les particules sur les battements, relie la sortie **Enveloppe** d'un nœud **Déclencheur au battement** à un nœud **Conversion de plage**, puis à **Débit**. Dans l'Inspecteur du nœud **Conversion de plage**, **Sortie : maximum** est le débit au plus fort du battement, en particules par seconde : 300, par exemple.

L'exemple technique `demo_particle_garden` en réunit plusieurs.

![L'exemple demo_particle_garden.](../images/demos/demo_particle_garden.webp)
*L'exemple demo_particle_garden.*
