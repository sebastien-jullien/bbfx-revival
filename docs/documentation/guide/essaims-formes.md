# Essaims, particules, textes et formes

Ces nœuds fabriquent de la matière qui bouge en musique : des milliers d'objets, des centaines de milliers de grains, des lettres, des rubans, du métal liquide.

| Pour obtenir… | Crée |
|---|---|
| des milliers de copies d'un objet | un nœud **Essaim** |
| de la fumée, des étincelles, une galaxie | un nœud **Grains** |
| un titre en relief | un nœud **Texte 3D** |
| des rubans de lumière | un nœud **Rubans** |
| des gouttes de métal, une fractale, un corail | un nœud **Forme sculptée** |
| un objet qui se tord, fond ou éclate | un nœud **Déformation**, relié à l'objet |
| un conduit sans fin | un nœud [Tunnel](tunnels.md) |
| un décor sans fin | un nœud [Monde sans fin](mondes.md) |
| de l'encre, de la fumée, de l'huile | un nœud [Fluide](fluides.md) |
| un lieu ou un film en points | un nœud **Grains** et un [nuage de points](nuages-points.md) |
| des formes nettes, comme sur une affiche | un nœud [Formes à plat](formes-plates.md) |

## Les faire suivre la musique

Trois moyens, du plus simple au plus précis :

- monte leur réglage **Son** : chaque copie, chaque lettre, chaque ruban suit alors sa propre note. Aucun lien à faire ;
- relie **Kick** d'un nœud [Musique](musique.md#relier-la-musique-au-graphe) à l'entrée faite pour les coups : **Éclatement** pour un essaim ou un texte, **Souffle** pour les particules, par un nœud **Conversion de plage** si l'effet est trop faible ;
- monte **Coups** sur une forme ou une déformation : elle saute à chaque grosse caisse, sans lien.

## Un essaim

Un nœud **Essaim** pose jusqu'à 20 000 copies d'un modèle.

1. Choisis le modèle à copier avec **Modèle 3D**, puis leur nombre avec **Nombre**.
2. Choisis leur disposition avec **Disposition**.
3. Règle **Taille**, la largeur de l'ensemble, et **Taille des copies**, la taille de chaque copie.
4. Monte **Son** : les copies dansent.

![Seize cents copies d'un cube, disposées en boule.](../images/essaim.webp)
*Seize cents copies d'un cube, disposées en boule.*

| **Disposition** | Disposition |
|---|---|
| **Grille**, **Mur** | Un sol, un mur. |
| **Sphère**, **Anneau**, **Nuage** | Une boule, un anneau, un nuage. |
| **Hélice**, **Tunnel** | Une spirale, un tunnel. |
| **Modèle 3D** | À la surface d'un autre modèle, choisi par **Surface**. |
| **Texte** | En forme de mot, écrit dans **Mots**. |
| **Image** | Sur les parties claires d'une image, choisie par **Image de la forme**. |

### Passer d'une forme à l'autre

**Seconde disposition** donne une deuxième disposition. **Passage** mène de la première, à 0, à la seconde, à 1. Relie-le à une courbe, à un curseur ou à une enveloppe : une statue devient un mot.

### Leurs mouvements

| Réglage | Effet |
|---|---|
| **Ce que le son bouge** | Ce qui bouge : la hauteur (**Hauteur**), la position (**Élévation**) ou la taille (**Taille**). |
| **Ordre** | Quelle copie entend les graves, laquelle les aigus. |
| **Vague**, **Répétitions de la vague**, **Vitesse de la vague** | Une vague qui traverse l'essaim. |
| **Bruit** | Un mouvement irrégulier. |
| **Rotation**, **Rotation au son** | Chaque copie tourne sur elle-même. |
| **Part apparue** | De 0 à 1, les copies arrivent l'une après l'autre. |
| **Éclatement** | Les projette loin du centre. |

### Leur aspect

**Matière** choisit la matière, **Couleur** et **Seconde couleur** les teintes. **Halo selon le mouvement** allume les copies là où elles bougent.

Relie une vidéo à **Source de la matière** : elle habille les copies. Avec **Pose de l'image** sur **Sur tout l'essaim**, chaque copie en montre un morceau, et l'essaim devient un écran.

## Des particules par centaines de milliers

Un nœud **Grains** calcule jusqu'à 500 000 grains sur la carte graphique. Pour les petits effets de fumée ou de feu, les [systèmes de particules](particules.md) prêts à l'emploi suffisent.

![Deux cent mille grains, nés en spirale.](../images/galaxie.webp)
*Deux cent mille grains, nés en spirale.*

| Réglage | Effet |
|---|---|
| **Nombre** | Combien de grains. |
| **Lieu de naissance** | Où elles naissent : un point, une boule, un anneau, une boîte, une spirale de galaxie… |
| **Durée de vie**, **Vitesse** | Leur durée de vie, en secondes, et leur vitesse au départ. À 0, **Durée de vie** les rend éternelles. |
| **Forme**, **Seconde forme**, **Passage** | Les formes qu'elles prennent, et le passage de l'une à l'autre. |
| **Maintien** | Combien elles tiennent à cette forme. À 0, elles s'échappent. |
| **Courant** | Les emporte comme de la fumée. |
| **Tourbillon**, **Attraction**, **Gravité** | Les fait tourner, les attire, les fait tomber. |
| **Grain**, **Traînée** | La taille d'un grain, et sa traînée. |
| **Aspect** | **Lumière** s'additionne, **Poussière** recouvre, **Perles** donne de petites billes éclairées, **Points** des points nets, de la même taille de près et de loin. |

Relie un objet à **Source** pour qu'elles en naissent, ou à **Point d'attraction** pour qu'elles tournent autour. Pour dessiner un lieu relevé en 3D, ou un film en relief, voir [les nuages de points](nuages-points.md).

## Un titre en relief

Un nœud **Texte 3D** écrit en lettres solides.

1. Écris ton mot dans **Texte**. `\n` passe à la ligne.
2. Choisis la police avec **Police** : `Anton-Regular.ttf`, `Orbitron.ttf` ou `SpaceGrotesk.ttf`. Pour la tienne, donne le chemin de son fichier `.ttf` ou `.otf`.
3. Règle **Taille** et **Profondeur**, la hauteur et l'épaisseur.
4. Fais entrer les lettres : **Entrée des lettres** choisit comment, **Part apparue** les amène une à une, de 0 à 1.

Une vidéo reliée à **Source de la matière** remplit les lettres.

![Un titre en or, sur un sol miroir.](../images/titre.webp)
*Un titre en or, sur un sol miroir.*

## Des rubans

Un nœud **Rubans** trace des rubans de lumière. **Trajet** choisit leur chemin : **Dérive**, **Entrelacs**, **Spirale**, **Orbite** ou **Vague**. Relie un objet à **Suivre** pour qu'ils le suivent.

**Longueur** règle leur longueur, en battements ; **Largeur**, leur largeur ; **Affinage** finit la queue en pointe ; **Pulsation** y fait courir des grains de lumière.

![Douze rubans sur le trajet Entrelacs.](../images/rubans.webp)
*Douze rubans sur le trajet Entrelacs.*

## Des formes sculptées

Un nœud **Forme sculptée** calcule une forme qui n'existe dans aucun fichier : **Gouttes**, **Pointes**, **Labyrinthe**, **Entrelacs**, **Tour**, **Anneaux**, **Treillis**, **Corail**, **Bulbe**, **Éponge**, **Tunnel**, **Gemme**.

**Forme variable** la transforme, **Détail** la découpe plus finement, **Fonte** fait fondre les gouttes entre elles.

![La forme Gouttes, avec la matière Chrome.](../images/sculpture.webp)
*La forme Gouttes, avec la matière Chrome.*

> C'est le nœud le plus lourd de BBFx. Si l'image ralentit, baisse **Qualité**. La fenêtre [Performances](vitesse.md) montre ce qu'il coûte.

## Déformer un objet

1. Crée un nœud **Déformation** et relie-le à l'objet, comme une image ou une matière.
2. Choisis la déformation avec **Sorte**.
3. Monte **Intensité**.

![Un buste coupé en tranches, avec la sorte Tranches.](../images/deforme.webp)
*Un buste coupé en tranches, avec la sorte Tranches.*

| **Sorte** | L'objet… |
|---|---|
| **Torsion** | se tord sur sa hauteur. |
| **Balancement** | se balance. |
| **Fonte** | fond comme une bougie. |
| **Tranches** | se coupe en tranches qui glissent. |
| **Éclats** | éclate en morceaux. |
| **Respiration** | gonfle et respire. |
| **Ondes** | se couvre d'ondes. |

**Détail** règle le nombre de tranches, de morceaux ou de vagues. **Son** et **Coups** la font suivre la musique.

> La [galerie](../demarrer/galerie.md) a des effets prêts pour chacun de ces nœuds. Ajoute-en un à ton projet, puis regarde comment il est fait : c'est la meilleure leçon.
