# Les particules

De la fumée, du feu, de la neige, des étoiles : un `ParticleNode` lance des milliers de petites images. Pour des centaines de milliers de grains, qui prennent la forme d'un modèle ou d'un mot, prends plutôt un [GpuParticleNode](essaims-formes.md#des-particules-par-centaines-de-milliers).

## Ajouter des particules

1. Dans l'Asset Browser, ouvre **Particles**.
2. Double-clique sur un modèle, ou fais-le glisser dans la vue 3D.

![Les réglages des particules.](../images/inspector_particules.webp)
*Les réglages des particules.*

**Template** change de modèle. **Enabled** allume ou éteint les particules. Les 24 modèles livrés sont [montrés en images](../reference/ressources.md#les-modèles-de-particules).

## Les accrocher à un objet

Relie la sortie `entity` d'un objet à l'entrée `entity` des particules : elles partent de l'objet et le suivent. **Detach Particle**, au clic droit sur le titre du nœud, les libère : elles vont à la place donnée par leurs entrées `position`.

![Une fontaine accrochée à un cube.](../images/tuto_particules.webp)
*Une fontaine accrochée à un cube.*

## Les régler en direct

| Entrée | Effet |
|---|---|
| `emission_rate` | Particules lancées par seconde. |
| `lifetime` | Durée de vie, en secondes. |
| `velocity` | Vitesse de départ : 1 = celle du modèle, 2 = le double. |
| `speed` | Vitesse d'ensemble : 1 = normale, 0 = figées. |
| `particle_size` | Taille : 1 = celle du modèle, 2 = le double. |
| `color.r`, `color.g`, `color.b`, `color.a` | Couleur et opacité. |
| `position.x`, `position.y`, `position.z` | Place dans la scène. Accrochées : décalage à partir de l'objet, multiplié par son échelle. |

Une entrée à -1 laisse au modèle sa propre valeur : remets -1 pour la retrouver.

Deux choses à savoir :

- pour la couleur, règle `color.r`, `color.g` et `color.b` ensemble, même si tu ne veux changer que l'opacité : celles qui restent à -1 comptent pour 0 ;
- avec `emission_rate` à 0, plus aucune particule ne naît, et celles qui sont là finissent leur vie. Éteindre le nœud les fait disparaître d'un coup.

> Dans un projet d'avant la 3.6.1, un débit de 0 n'arrête rien : le dernier débit continue. Pour que 0 arrête, mets le réglage **Rate 0** du nœud sur `stops`.

Pour faire jaillir les particules sur les battements, relie la sortie `envelope` d'un `BeatTriggerNode` à un `MapperNode`, puis à `emission_rate`. Dans l'Inspector du `MapperNode`, `out_max` est le débit au plus fort du battement, en particules par seconde : 300, par exemple.

L'exemple technique `demo_particle_garden` en réunit plusieurs.

![L'exemple demo_particle_garden.](../images/demos/demo_particle_garden.webp)
*L'exemple demo_particle_garden.*
