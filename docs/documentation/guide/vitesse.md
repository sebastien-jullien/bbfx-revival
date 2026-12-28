# Garder une image fluide

À 60 images par seconde, BBFx a 16,7 millièmes de seconde pour faire une image. Au-delà, elle saccade.

## Trouver ce qui ralentit

Ouvre **Connect > Performance Meter**. Il dit ce que coûte chaque nœud, chaque effet, chaque sortie et chaque panneau, en millièmes de seconde : dans **Processor** pour le processeur, dans **Graphics** pour la carte graphique.

**Heaviest** nomme le plus lourd. **Freeze the order** arrête le classement, le temps de lire.

![Le Performance Meter.](../images/p_performance_meter.webp)
*Le Performance Meter.*

## Alléger

Dans cet ordre :

1. Dans **File > Settings...**, coche **Lower it when the graphics card falls behind** : BBFx baisse la finesse de l'image quand la carte graphique ne suit plus, puis la remonte. Ou baisse toi-même **Render scale**, ou [**Picture size**](sorties-mapping.md#la-taille-de-limage) si tu projettes.
2. Sur les nœuds lourds, baisse **Quality** pour un `SculptNode`, **Copies** pour un `SwarmNode`, **Particles** pour un `GpuParticleNode`.
3. Éteins les ombres des lampes qui n'en ont pas besoin.
4. Ferme les panneaux inutiles, ou passe en [mode Performance](performance.md) avec **F5**.

## Ce qui ne coûte rien

- Une [scène](scenes-partition.md) qui n'est pas à l'écran.
- Un nœud éteint par son entrée `enabled`.
- Un chargement : modèles, images et vidéos arrivent en arrière-plan. L'image d'avant reste jusqu'à ce que la nouvelle soit prête.

Au tout premier lancement, BBFx prépare la carte graphique, avec une barre. Cela prend quelques secondes, une seule fois.
