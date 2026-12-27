# Essaims, particules, textes et formes

Ces nœuds fabriquent de la matière qui bouge en musique : des milliers d'objets, des centaines de milliers de grains, des lettres, des rubans, du métal liquide.

| Pour obtenir… | Crée |
|---|---|
| des milliers de copies d'un objet | un `SwarmNode` |
| de la fumée, des étincelles, une galaxie | un `GpuParticleNode` |
| un titre en relief | un `TextNode` |
| des rubans de lumière | un `RibbonNode` |
| des gouttes de métal, une fractale, un corail | un `SculptNode` |
| un objet qui se tord, fond ou éclate | un `DeformNode`, relié à l'objet |

## Les faire suivre la musique

Trois moyens, du plus simple au plus précis :

- monte leur réglage **Sound** : chaque copie, chaque lettre, chaque ruban suit alors sa propre note. Aucun lien à faire ;
- relie `kick` d'un [MusicNode](musique.md#relier-la-musique-au-graphe) à l'entrée faite pour les coups : `burst` pour un essaim ou un texte, `blow` pour les particules, par un `MapperNode` si l'effet est trop faible ;
- monte **Hits** sur une forme ou une déformation : elle saute à chaque grosse caisse, sans lien.

## Un essaim

Un `SwarmNode` pose jusqu'à 20 000 copies d'un modèle.

1. Choisis le modèle à copier avec **Model**, puis leur nombre avec **Copies**.
2. Choisis leur disposition avec **Layout**.
3. Règle **Size**, la largeur de l'ensemble, et **Copy size**, la taille de chaque copie.
4. Monte **Sound** : les copies dansent.

![Seize cents copies d'un cube, disposées en boule.](../images/essaim.webp)
*Seize cents copies d'un cube, disposées en boule.*

| **Layout** | Disposition |
|---|---|
| `grid`, `wall` | Un sol, un mur. |
| `sphere`, `ring`, `cloud` | Une boule, un anneau, un nuage. |
| `helix`, `tunnel` | Une spirale, un tunnel. |
| `model` | À la surface d'un autre modèle, choisi par **Shape model**. |
| `text` | En forme de mot, écrit dans **Text**. |
| `picture` | Sur les parties claires d'une image, choisie par **Shape picture**. |

### Passer d'une forme à l'autre

**Second layout** donne une deuxième disposition. **Passage** mène de la première, à 0, à la seconde, à 1. Relie-le à une courbe, à un curseur ou à une enveloppe : une statue devient un mot.

### Leurs mouvements

| Réglage | Effet |
|---|---|
| **Moves** | Ce qui bouge : la hauteur (`height`), la position (`lift`) ou la taille (`size`). |
| **Order** | Quelle copie entend les graves, laquelle les aigus. |
| **Wave**, **Waves**, **Wave speed** | Une vague qui traverse l'essaim. |
| **Noise** | Un mouvement irrégulier. |
| **Spin**, **Spin with the sound** | Chaque copie tourne sur elle-même. |
| **Appeared** | De 0 à 1, les copies arrivent l'une après l'autre. |
| **Burst** | Les projette loin du centre. |

### Leur aspect

**Material** choisit la matière, **Color** et **Second color** les teintes. **Light with movement** allume les copies là où elles bougent.

Relie une vidéo à `material_source` : elle habille les copies. Avec **Picture on** sur `the swarm`, chaque copie en montre un morceau, et l'essaim devient un écran.

## Des particules par centaines de milliers

Un `GpuParticleNode` calcule jusqu'à 500 000 grains sur la carte graphique. Pour les petits effets de fumée ou de feu, les [systèmes de particules](particules.md) prêts à l'emploi suffisent.

![Deux cent mille grains, nés en spirale.](../images/galaxie.webp)
*Deux cent mille grains, nés en spirale.*

| Réglage | Effet |
|---|---|
| **Particles** | Leur nombre. |
| **Born from** | Où elles naissent : un point, une boule, un anneau, une boîte, une spirale de galaxie… |
| **Life**, **Speed** | Leur durée de vie, en secondes, et leur vitesse au départ. À 0, **Life** les rend éternelles. |
| **Shape**, **Second shape**, **Passage** | Les formes qu'elles prennent, et le passage de l'une à l'autre. |
| **Hold** | Combien elles tiennent à cette forme. À 0, elles s'échappent. |
| **Flow** | Les emporte comme de la fumée. |
| **Swirl**, **Pull**, **Gravity** | Les fait tourner, les attire, les fait tomber. |
| **Grain**, **Trail** | La taille d'un grain, et sa traînée. |
| **Look** | `light` s'additionne, `dust` recouvre, `beads` donne de petites billes éclairées. |

Relie un objet à `source` pour qu'elles en naissent, ou à `pull_to` pour qu'elles tournent autour.

## Un titre en relief

Un `TextNode` écrit en lettres solides.

1. Écris ton mot dans **Text**. `\n` passe à la ligne.
2. Choisis la police avec **Font** : `Anton-Regular.ttf`, `Orbitron.ttf` ou `SpaceGrotesk.ttf`. Pour la tienne, donne le chemin de son fichier `.ttf` ou `.otf`.
3. Règle **Size** et **Depth**, la hauteur et l'épaisseur.
4. Fais entrer les lettres : **Entrance** choisit comment, **Appeared** les amène une à une, de 0 à 1.

Une vidéo reliée à `material_source` remplit les lettres.

![Un titre en or, sur un sol miroir.](../images/titre.webp)
*Un titre en or, sur un sol miroir.*

## Des rubans

Un `RibbonNode` trace des rubans de lumière. **Path** choisit leur chemin : `drift`, `knot`, `spiral`, `orbit` ou `wave`. Relie un objet à `follow` pour qu'ils le suivent.

**Length** règle leur longueur, en battements ; **Width**, leur largeur ; **Taper** finit la queue en pointe ; **Pulse** y fait courir des grains de lumière.

![Douze rubans sur le chemin knot.](../images/rubans.webp)
*Douze rubans sur le chemin knot.*

## Des formes sculptées

Un `SculptNode` calcule une forme qui n'existe dans aucun fichier : `drops`, `spikes`, `maze`, `knot`, `tower`, `rings`, `lattice`, `coral`, `bulb`, `sponge`, `tunnel`, `gem`.

**Form** la transforme, **Detail** la découpe plus finement, **Melting** fait fondre les gouttes entre elles.

![La forme drops, avec la matière Chrome.](../images/sculpture.webp)
*La forme drops, avec la matière Chrome.*

> C'est le nœud le plus lourd de BBFx. Si l'image ralentit, baisse **Quality**. Le [Performance Meter](vitesse.md) montre ce qu'il coûte.

## Déformer un objet

1. Crée un `DeformNode` et relie-le à l'objet, comme une image ou une matière.
2. Choisis la déformation avec **Shape**.
3. Monte **Amount**.

![Un buste coupé en tranches par slices.](../images/deforme.webp)
*Un buste coupé en tranches par slices.*

| **Shape** | L'objet… |
|---|---|
| `twist` | se tord sur sa hauteur. |
| `sway` | se balance. |
| `melt` | fond comme une bougie. |
| `slices` | se coupe en tranches qui glissent. |
| `shatter` | éclate en morceaux. |
| `breathe` | gonfle et respire. |
| `ripple` | se couvre d'ondes. |

**Detail** règle le nombre de tranches, de morceaux ou de vagues. **Sound** et **Hits** la font suivre la musique.

> La [galerie](../demarrer/galerie.md) a des effets prêts pour chacun de ces nœuds. Ajoute-en un à ton projet, puis regarde comment il est fait : c'est la meilleure leçon.
