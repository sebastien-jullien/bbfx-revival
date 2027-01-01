# La lumière de scène

Un nœud **Appareils de lumière** met de vraies lampes de concert dans ton image : on voit leur corps, leur faisceau dans la brume et la lumière qu'elles posent sur le décor. Dans le métier, une lampe de scène s'appelle un appareil.

![Un pont, six lyres bleues, une découpe sur la chanteuse.](../images/appareils_pont.webp)
*Un pont, six lyres bleues, une découpe sur la chanteuse.*

Tu n'as besoin d'aucun matériel : tout se passe à l'écran. Pour adresser tes lampes et jouer la lumière en direct, voir [la régie lumière](regie-lumiere.md). Pour en conduire de vraies, voir [le DMX et l'Art-Net](dmx.md).

> Ces appareils demandent le [rendu à grande dynamique](rendu.md). Un nouveau projet l'utilise d'office. En rendu classique, leurs faisceaux ne se voient pas.

## Ton premier appareil

1. Choisis **Fichier > Nouveau**. Le nœud **Horloge** remplit presque tout le **Graphe** : mets la souris au-dessus et recule avec la molette.
2. Double-clique dans le vide du Graphe, tape « appareils », puis clique sur **Appareils de lumière**. Six lampes arrivent en ligne, tournées vers le bas.
3. Appuie sur **F**, la souris au-dessus du Graphe : tous les nœuds reviennent dans la vue.
4. Clique sur le nouveau nœud. Ses réglages s'ouvrent dans l'**Inspecteur**, à droite.
5. Mets **Nombre** à 1. Pour taper une valeur, double-clique sur le curseur, écris-la, puis appuie sur Entrée.

La lumière traverse le vide : il lui faut un sol et quelqu'un à éclairer.

6. Ajoute de la même façon un nœud **Lieu**. Dans **Sol**, choisis `Polished Concrete`. Baisse **Force** à 0,15 : le lieu s'assombrit, et la lampe ressort.
7. Ajoute un nœud **Objet 3D**. Dans **Modèle 3D**, écris `stage_singer.mesh`, puis appuie sur Entrée.
8. Plus bas, sous **Entrées**, mets **Taille X**, **Taille Y** et **Taille Z** à 20, et **Place Y** à -20. Une chanteuse de 1,80 m se tient sous la lampe.
9. Clique dans le vide du Graphe : le tracé orange de l'objet choisi disparaît.

![Une seule lyre, au-dessus de la chanteuse.](../images/appareils_premier.webp)
*Une seule lyre, au-dessus de la chanteuse.*

> Un mètre vaut 20 unités de la scène. Le sol est à -20 : la lampe, à 60, est donc 4 mètres plus haut.

Clique de nouveau sur le nœud de la lampe, puis essaie ces réglages :

| Réglage | Effet |
|---|---|
| **Intensité** | De 0, éteint, à 1, pleine force. |
| **Couleur** | La couleur. Une lampe qui ne fait pas de couleurs n'a pas ce réglage. |
| **Inclinaison** | Penche le faisceau : au-dessus de 0 vers le public, au-dessous vers le fond. |
| **Panoramique** | Tourne la lampe sur elle-même. Il ne se voit qu'une fois la lampe penchée. |
| **Zoom** | Du faisceau le plus étroit, à 0, au plus large, à 1. |
| **Place X**, **Place Y**, **Place Z** | Où elle est accrochée. |

Pour viser quelqu'un sans chercher les angles, relie la sortie **Objet** de la chanteuse à l'entrée **Cible** de la lampe. La lampe la suit partout. Elle vise l'endroit où l'objet est posé : ici, ses pieds.

> Ces lampes éclairent le sol, les objets `stage_…` et toutes les matières `Matter/…`. Une matière classique, comme celle de la boule de départ, reste sombre : donne à ton objet [une matière physique](matieres-textures.md).

## Voir le faisceau

En vrai, un faisceau ne se voit que s'il traverse de la fumée. BBFx met toujours un peu de poussière dans l'air : le faisceau se voit tout de suite.

![Poussière à 0, à 1 et à 3.](../images/appareils_brume.webp)
*Poussière à 0, à 1 et à 3.*

- **Faisceau**, dans l'Inspecteur de la lampe, règle celui de cette lampe. À 0, il est caché : il reste la tache de lumière au sol.
- **Poussière**, dans un nœud [Brume](rendu.md#la-brume), les règle tous à la fois.

Un faisceau qui vient vers toi est plus fort que le même vu de côté. Pour en mettre plein la vue, penche les lampes vers le public.

## Les faire bouger en musique

1. Remets **Nombre** à 6.
2. Dans **Mouvement**, choisis **Vague** : les lampes s'inclinent l'une après l'autre.

| Réglage | Effet |
|---|---|
| **Mouvement** | **Balayage** va et vient, **Cercle** et **Huit** dessinent ces figures, **Vague** passe de lampe en lampe, **Au hasard** cherche partout. |
| **Ampleur** | Jusqu'où il va, en degrés. |
| **Vitesse** | Combien de mouvements par battement. À 0,25, il en faut quatre pour un tour. Le mouvement suit donc le tempo. |
| **Décalage** | L'écart entre une lampe et la suivante. À 0, elles bougent toutes ensemble. |

Seules les lyres ont un moteur, et elles ne tournent jamais plus vite que les vraies. Avec une **Vitesse** au-dessus de 0,5 environ, elles n'ont plus le temps d'aller au bout du mouvement.

Pour que la lumière elle-même suive la musique :

1. Charge [un morceau](musique.md). Si la lecture est en pause, appuie sur **Espace**.
2. Ajoute un nœud **Motif de lumière**.
3. Relie sa sortie **Lumière** à l'entrée **Lumière** des appareils. La lumière court d'une lampe à l'autre.
4. Dans **Conduit par**, choisis **Les coups**, puis mets **Vitesse** à 2. À chaque coup de grosse caisse, une lumière traverse la rangée. Entre deux coups, tout est noir.

## Les sortes d'appareils

**Modèle** change la lampe. Les seize premiers sont livrés avec leur corps en 3D.

![Dix sortes d'appareils.](../images/appareils_sortes.webp)
*Dix sortes d'appareils.*

| Appareil | À quoi il sert |
|---|---|
| **Lyre beam** | Un faisceau mince et très fort, qui bouge. Pour dessiner dans l'air. |
| **Lyre spot** | Un faisceau net, qui bouge. **Gobo** y découpe un dessin : des feuilles, des barres, des points. |
| **Lyre wash** | Une lumière large et douce, qui bouge. Pour colorer la scène. |
| **PAR à LED** | Une lumière douce qui ne bouge pas. La lampe la plus simple. |
| **Découpe** | Un rond net, sans moteur. Pour éclairer un visage. |
| **Barre de 18 faisceaux** | Dix-huit petits faisceaux côte à côte : un rideau de lumière. |
| **Tube à pixels, 1 m** et **2 m** | Un tube qui brille, point par point. |
| **Blinder à deux lampes** | Deux grosses lampes chaudes, tournées vers le public, qui l'éblouissent. |
| **Stroboscope** | Des éclats de lumière blanche. |
| **ELIDY S**, **ELIDY Big**, **ELIDY Wall**, **ELIDY Strip**, **PIXELIDY S** | Des panneaux et des barres de LED blanc chaud, dont chaque point s'allume à part. |

L'Inspecteur ne montre que les réglages du modèle choisi : un PAR n'a ni **Gobo** ni **Mouvement**.

Les panneaux ELIDY et PIXELIDY existent vraiment : c'est EREIMUL, à Rennes, qui les fabrique. Ils ont [leur page](panneaux-elidy.md).

> Devant un public, des éclats rapides peuvent provoquer une crise d'épilepsie. **Stroboscope** compte les éclats par seconde ; BBFx s'arrête à quatre tant que tu ne changes pas la [limite d'éclats](regie-lumiere.md#la-limite-déclats).

### Ajouter depuis la bibliothèque

La bibliothèque contient plus de deux mille modèles de vraies lampes.

1. Ouvre **Connecter > Lumières** (Ctrl+Maj+D).
2. Clique sur **Ajouter des appareils**.
3. Cherche une marque ou un modèle, ou choisis un genre.
4. Clique sur un modèle : sa fiche s'ouvre à droite.
5. Règle **Nombre** et **Disposition**, puis clique sur le bouton **Ajouter**, en bas.

![La bibliothèque. À droite, la lampe choisie.](../images/appareils_bibliotheque.webp)
*La bibliothèque. À droite, la lampe choisie.*

Les lampes arrivent en hauteur, comme sur une scène : recule avec la molette pour voir leur corps. BBFx leur donne [un corps du même genre](fiches-appareils.md#ce-qui-est-sûr-ce-qui-est-estimé), à la taille de leur fiche. Leur groupe porte un nom anglais, comme `Beam Head` pour des lyres beam : tu peux le changer tout en bas de l'Inspecteur, dans **Nom**.

Pour changer de modèle sans perdre tes réglages, fais un clic droit sur la ligne, puis **Changer de modèle**.

## Les ranger

Un seul nœud porte jusqu'à 128 lampes du même modèle, et une scène 500. **Disposition** les range d'un coup.

![Les dispositions, avec huit lyres.](../images/appareils_dispositions.webp)
*Les dispositions, avec huit lyres.*

| Réglage | Effet |
|---|---|
| **Disposition** | **Ligne**, **Cercle** et **Grille** sont à plat ; **Arche** et **Mur** sont debout ; **Colonne** les empile ; **Éventail** les ouvre. |
| **Orientation** | Où elles regardent : **Vers le bas**, **Vers le public**, **Vers le haut**, **Vers le centre** ou **Vers l'extérieur**. |
| **Écart** | La distance d'une lampe à la suivante, en mètres. À 0, elles se touchent. |
| **Colonnes** | Le nombre de colonnes d'une grille ou d'un mur. À 0, le plus près du carré. |
| **Debout** | Dresse les tubes et les barres. |
| **Éventail** | Ouvre les faisceaux, de la première lampe à la dernière. |
| **Ordre** | Qui commence, pour les mouvements et les motifs : la première, la dernière, les deux bouts, le milieu ou au hasard. |

### Une rangée sous un pont

1. Ajoute un nœud **Structure**. Dans **Forme**, choisis **Arche**.
2. Mets **Longueur** à 9 et **Place Y** à -20 : ses pieds sont sur le sol. Pour voir le pont en entier, recule avec la molette, la souris sur la **Vue 3D**.
3. Dans le nœud des lampes, mets **Place Y** à 76,7 et **Écart** à 1,4. Les six lyres pendent sous le pont.

Les lampes ne s'accrochent pas toutes seules : place-les toi-même. Pour une structure de la largeur d'office, compte 3,3 unités sous son axe.

**Forme** propose aussi un **Pont** droit, un **Cercle**, un **Mât**, un **Gril** et un **Cadre**. **Finition** le peint en noir.

### Un mur de panneaux

1. Ajoute un nœud **Appareils de lumière**. Dans **Modèle**, choisis **ELIDY Wall**.
2. Mets **Nombre** à 24, **Disposition** à **Mur** et **Colonnes** à 8.
3. Mets **Orientation** à **Vers le public** et **Écart** à 0 : les panneaux se touchent.
4. Mets **Place Y** à 18 et **Place Z** à -40 : le mur est derrière la chanteuse.
5. Baisse **Intensité** à 0,3 et **Faisceau** à 0,2. À pleine force, 24 panneaux éblouissent toute l'image.

## Dessiner avec un motif

Un nœud **Motif de lumière** allume les lampes les unes après les autres. Sur un mur de panneaux, il dessine point par point.

![Quatre motifs sur le même mur.](../images/appareils_motifs.webp)
*Quatre motifs sur le même mur.*

Relie sa sortie **Lumière** à l'entrée **Lumière** des appareils, puis choisis :

| Réglage | Effet |
|---|---|
| **Motif** | Ce qu'il dessine : **Course**, **Vague**, **Gouttes**, **Feu**, **Nuages**, **Barres**, **Spectre**, **Dessin animé**… Il y en a dix-sept. |
| **Conduit par** | Ce qui le fait vivre : **Le tempo**, **Le son**, **Les coups**, **Les notes** d'un clavier, ou **La partie** du morceau. |
| **Taille**, **Traîne** | La largeur de la lumière, et ce qu'elle laisse derrière elle. |
| **Nombre** | Combien à la fois : trois vagues, cinq barres… |
| **Vitesse** | Combien de tours par battement. Au-dessous de 0, dans l'autre sens. |
| **Grain** | La plus petite chose qui s'allume : une **Cellule**, tout un **Appareil**, une **Rangée** ou une **Colonne**. |
| **Mélange** | Comment il recouvre ce qui est dessous. |

L'Inspecteur ne montre que les réglages utiles au motif choisi.

Relie le même motif à plusieurs nœuds d'appareils : il passe de l'un à l'autre, comme sur un seul ensemble. Relie plusieurs motifs aux mêmes appareils : chacun recouvre le précédent, dans l'ordre où tu les as reliés. Pour que leurs lumières s'ajoutent, mets **Mélange** à **Addition** sur le dernier.

## Une image sur des lampes

Un nœud **Image en lumière** joue une image avec des lampes : chacune prend la couleur de l'endroit où elle se trouve.

![Une danseuse filmée, sur 24 panneaux.](../images/appareils_film.webp)
*Une danseuse filmée, sur 24 panneaux.*

1. Ajoute un nœud **Vidéo** : il a déjà un film. Pour en choisir un autre, clique sur le bouton **...** de **Fichier**.
2. Ajoute un nœud **Image en lumière**. Relie **Matière prête** du film à son entrée **Image**.
3. Relie sa sortie **Lumière** à l'entrée **Lumière** des appareils.
4. Si l'image est trop sombre, remonte l'**Intensité** des appareils, vers 0,6 par exemple.

| Réglage | Effet |
|---|---|
| **Montre** | **Image**, celle qui est reliée, ou **La scène** : toute l'image du show, sur les lampes. |
| **Projection** | D'où vient l'image : **De face** pour un mur, **Du dessus** pour un plafond ou un sol de lampes, **De côté**, ou **Chacun à part**. |
| **Cadrage** | **Plein cadre** déborde, **Image entière** tient tout entière, **Étirée** se déforme. |
| **Contraste** | Au-dessus de 1, le fond s'éteint et le sujet ressort. |
| **Douceur** | Fond les détails : il reste de grandes couleurs qui bougent. |

Un texte, un fluide, un bruit, un dessin, une caméra conviennent aussi. Peu de lampes montrent peu de détails : choisis une image simple, claire sur un fond noir.

## Régler plusieurs nœuds ensemble

Un nœud **Groupe d'appareils** règle d'un seul geste tout ce qu'il éclaire. Relie sa sortie **Lumière** à l'entrée **Lumière** de chaque nœud d'appareils.

| Réglage | Effet |
|---|---|
| **Intensité** | Baisse tout le groupe. |
| **Couleur** | Colore tout le groupe. Blanc ne change rien. |
| **Plein feu** | À 1, tout le groupe s'allume à fond, quel que soit le motif. Relie un pad : c'est ton coup de lumière. L'**Intensité** de chaque nœud d'appareils compte toujours. |

## Garder un état lumineux

Un état lumineux garde ce que font toutes les lampes à un instant : intensité, couleur, direction, motifs. Tu en prépares quelques-uns, et tu passes de l'un à l'autre en fondu.

![Deux états lumineux, au-dessus de la liste des appareils.](../images/appareils_etats.webp)
*Deux états lumineux, au-dessus de la liste des appareils.*

1. Règle tes lampes : par exemple bleues et droites.
2. Ouvre **Connecter > Lumières**, puis clique sur **Enregistrer l'état**. Une vignette apparaît : **État 1**.
3. Change les couleurs, l'inclinaison, un motif. Clique encore sur **Enregistrer l'état**.
4. Clique sur une vignette : les lampes y vont en fondu. **Durée du fondu** se compte en battements.

Un état ne change ni le modèle, ni le nombre, ni la place des lampes. Il laisse aussi tranquille un réglage conduit par un lien.

Un clic droit sur une vignette permet de la renommer, de choisir le sens de son fondu, ou de [la poser sur un pad](regie-lumiere.md#jouer-en-performance).

## Le pupitre

Le haut du panneau **Lumières** commande toutes les lampes à la fois : **Général** baisse tout, **Noir** (Ctrl+Maj+B) éteint tout, **Plein feu** allume tout tant que tu tiens le bouton. Tout est expliqué dans [la régie lumière](regie-lumiere.md#le-pupitre).

Rien ne part vers de vraies lampes sans ton accord. L'envoi a été vérifié entre programmes, pas encore sur de vraies lampes : avant un spectacle, [essaie-le chez toi](dmx.md).

## Aller plus vite

- La famille **Lumière** du panneau **Presets** a quinze montages d'appareils prêts : `Beam Fan`, `Gobo Forest`, `ELIDY Sun`, `Tube Curtain`… Chacun a ses commandes et réagit à la musique.
- **Fichier > Nouveau à partir d'un modèle** propose un petit concert (`Small Concert`), deux panneaux ELIDY derrière une chanteuse (`ELIDY Wall`) et une installation de tubes (`Tube Installation`). Chacun a déjà ses adresses et ses états lumineux.

## Pour aller plus loin

- Tous les réglages : [Appareils de lumière](../reference/noeuds-scene.md#appareils-de-lumière-fixturenode), [Structure](../reference/noeuds-scene.md#structure-trussnode), [Motif de lumière](../reference/noeuds-lumiere.md#motif-de-lumière-lightpatternnode), [Image en lumière](../reference/noeuds-lumiere.md#image-en-lumière-picturelightsnode) et [Groupe d'appareils](../reference/noeuds-lumiere.md#groupe-dappareils-lightgroupnode).
- Lyre, gobo, univers, gradateur : les mots du métier sont dans le [glossaire](../annexes/glossaire.md).
- Rien ne s'allume : voir [le dépannage](../annexes/depannage.md#la-lumière-de-scène).
