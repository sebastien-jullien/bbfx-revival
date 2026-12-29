# Garder une image fluide

À 60 images par seconde, BBFx a 16,7 millièmes de seconde pour faire une image. Au-delà, elle saccade.

## Trouver ce qui ralentit

Ouvre **Connecter > Performances**. Cette fenêtre dit ce que coûte chaque nœud, chaque effet, chaque sortie et chaque panneau, en millièmes de seconde : dans **Processeur** pour le processeur, dans **Carte graphique** pour la carte graphique.

**Le plus lourd** nomme le plus lourd. **Figer l'ordre** arrête le classement, le temps de lire.

![La fenêtre Performances.](../images/p_performance_meter.webp)
*La fenêtre Performances.*

## Alléger

Dans cet ordre :

1. Dans **Fichier > Réglages...**, coche **La baisser quand la carte graphique ne suit plus** : BBFx baisse la finesse de l'image quand la carte graphique ne suit plus, puis la remonte. Ou baisse toi-même **Échelle du rendu**, ou [**Taille de l'image**](sorties-mapping.md#la-taille-de-limage) si tu projettes.
2. Sur les nœuds lourds, baisse **Qualité** pour un nœud **Forme sculptée**, **Nombre** pour un nœud **Essaim** ou **Grains**.
3. Éteins les ombres des lampes qui n'en ont pas besoin.
4. Ferme les panneaux inutiles, ou passe en [mode Performance](performance.md) avec **F5**.

## Ce qui ne coûte rien

- Une [scène](scenes-partition.md) qui n'est pas à l'écran.
- Un nœud éteint par son entrée **Allumé**.
- Un chargement : modèles, images et vidéos arrivent en arrière-plan. L'image d'avant reste jusqu'à ce que la nouvelle soit prête.

Au tout premier lancement, BBFx prépare la carte graphique, avec une barre. Cela prend quelques secondes, une seule fois.
