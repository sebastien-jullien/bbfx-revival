# Nœuds : la lumière de scène

Catégorie **Lumière** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Enregistrement DMX](#enregistrement-dmx-dmxtapenode), [Entrée DMX](#entrée-dmx-dmxinputnode), [Groupe d'appareils](#groupe-dappareils-lightgroupnode), [Image en lumière](#image-en-lumière-picturelightsnode), [Motif de lumière](#motif-de-lumière-lightpatternnode), [Sortie DMX](#sortie-dmx-dmxoutputnode).

## Enregistrement DMX (DmxTapeNode)

Rejoue le show d'une console de lumière, enregistré avec le bouton Enregistrer du panneau Lumières. Il prend la place du réseau : les appareils et les entrées DMX l'entendent comme si la console était là. De lui-même, il n'envoie rien aux vrais appareils.

> **Astuce.** Un saut dans la partition, une boucle ou un export le trouvent toujours au bon endroit : sa place suit le morceau.

### Entrées du nœud Enregistrement DMX

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Décalage | `offset` | `0` | `-10` à `7200` | Avance de la lecture, en secondes : 60 saute la première minute. En dessous de 0, il commence plus tard. |
| Départ | `start` | `-1` | `-1` à `7200` | Moment où il commence, en secondes du morceau, ou du projet sans morceau. -1 = là où il a été enregistré. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Enregistrement DMX

| Sortie | Nom technique | Rôle |
|---|---|---|
| Durée | `length` | Durée de l'enregistrement, en secondes. |
| En lecture | `playing` | Vaut 1 tant qu'il joue à la place du réseau. |
| Moment | `position` | Moment atteint dans l'enregistrement, en secondes. |

### Réglages du nœud Enregistrement DMX

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Enregistrement | `file` | texte | (vide) | Enregistrement joué, un fichier `.bbfx-dmx`. |
| Départ | `start` | nombre de `-1` à `7200` | `-1` | Moment où il commence, en secondes du morceau, ou du projet sans morceau. -1 = là où il a été enregistré. |
| Décalage | `offset` | nombre de `-10` à `7200` | `0` | Avance de la lecture, en secondes : 60 saute la première minute. En dessous de 0, il commence plus tard. |
| Boucle | `loop` | case | décoché | Coché, il repart quand il est fini, à partir de `offset`. |
| Contenu | `about` | texte | *(lecture seule)* | Durée de l'enregistrement et nombre d'univers de la console. Affiché pour information. |

## Entrée DMX (DmxInputNode)

Reçoit des canaux DMX par le réseau, en Art-Net ou en sACN : une console de lumière ou un autre logiciel conduit alors n'importe quelle entrée de BBFx.

> **Astuce.** Pour qu'une console commande des appareils de BBFx, ce nœud ne sert pas. Choisis network dans le réglage `source` du FixtureNode.

### Entrées du nœud Entrée DMX

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Entrée DMX

| Sortie | Nom technique | Rôle |
|---|---|---|
| Âge du signal | `age` | Temps depuis la dernière réception, en secondes. -1 = personne n'envoie. |
| Canal 1 | `ch1` | Premier canal lu, de 0 à 1. |
| Canal 2 | `ch2` | Deuxième canal lu, de 0 à 1. |
| Canal 3 | `ch3` | Troisième canal lu, de 0 à 1. |
| Canal 4 | `ch4` | Quatrième canal lu, de 0 à 1. |
| Canal 5 | `ch5` | Cinquième canal lu, de 0 à 1. |
| Canal 6 | `ch6` | Sixième canal lu, de 0 à 1. |
| Canal 7 | `ch7` | Septième canal lu, de 0 à 1. |
| Canal 8 | `ch8` | Huitième canal lu, de 0 à 1. |
| Signal reçu | `connected` | Vaut 1 tant que quelqu'un envoie cet univers. |

### Réglages du nœud Entrée DMX

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Protocole | `protocol` | choix : Art-Net (`artnet`), sACN (`sacn`) | Art-Net | Langage de celui qui envoie : artnet (Art-Net) ou sacn (sACN). |
| Univers | `universe` | entier de `0` à `63999` | `1` | Univers écouté, au numéro que lui donne celui qui envoie. Art-Net compte à partir de 0, sACN à partir de 1. |
| Premier canal | `channel` | entier de `1` à `512` | `1` | Premier canal lu, de 1 à 512 : c'est lui qui sort par `ch1`. |
| Nombre de canaux | `count` | entier de `1` à `512` | `8` | Nombre de canaux lus, de 1 à 512 ; il y a une sortie par canal. |
| Sans signal | `when_lost` | choix : Garde la dernière valeur (`hold`), Tout à zéro (`zero`) | Garde la dernière valeur | Quand plus rien n'arrive : hold (garde la dernière valeur) ou zero (tout à zéro). |

## Groupe d'appareils (LightGroupNode)

Règle ensemble plusieurs nœuds d'appareils : une intensité, une couleur et un éclat communs.

> **Astuce.** Relie-le en dernier. Il s'applique alors par-dessus les motifs et les images déjà reliés.

### Entrées du nœud Groupe d'appareils

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Force | `amount` | `1` | `0` à `1` | Force du groupe : 0 = il ne change rien, 1 = entier. |
| Couleur : bleu | `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| Couleur : vert | `color.g` | `1` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| Couleur : rouge | `color.r` | `1` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| Intensité | `dimmer` | `1` | `0` à `1` | Intensité de tout le groupe, de 0 à 1. |
| Plein feu | `flash` | `0` | `0` à `1` | 1 = tout le groupe à pleine force, dans sa couleur, quel que soit le motif. Relie un pad à cette entrée. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Groupe d'appareils

| Sortie | Nom technique | Rôle |
|---|---|---|
| Lumière | `light` | Le groupe : relie-le à l'entrée `light` de chaque nœud d'appareils. |

### Réglages du nœud Groupe d'appareils

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Intensité | `dimmer` | nombre de `0` à `1` | `1` | Intensité de tout le groupe, de 0 à 1. |
| Couleur | `color` | couleur | `1 1 1 1` | Couleur du groupe. Blanc, avec le mélange d'office, ne change rien. |
| Mélange | `blend` | choix : Multiplication (`multiply`), Remplacement (`replace`), Addition (`add`), Le plus clair (`brightest`), Le plus sombre (`darkest`), Découpe (`cut`) | Multiplication | Façon dont la couleur du groupe recouvre ce qui est dessous : multiply (elle la module), replace (elle prend sa place), add (les lumières s'ajoutent), brightest (la plus claire gagne), darkest (la plus sombre gagne) ou cut (elle fait des trous). |
| Plein feu | `flash` | nombre de `0` à `1` | `0` | 1 = tout le groupe à pleine force, dans sa couleur, quel que soit le motif. Relie un pad à cette entrée. |
| Force | `amount` | nombre de `0` à `1` | `1` | Force du groupe : 0 = il ne change rien, 1 = entier. |

## Image en lumière (PictureLightsNode)

Projette une image de BBFx sur les appareils reliés : chaque cellule prend la couleur de l'endroit où elle se trouve. Vidéo, texte, fluide, dessin, caméra : tout nœud qui produit une image convient.

> **Astuce.** Sur un mur de panneaux, l'image se lit. Sur des lyres ou des PAR, monte `soft` pour garder de grandes couleurs qui bougent.

### Entrées du nœud Image en lumière

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Contraste | `contrast` | `1` | `0` à `4` | Contraste. Au-dessus de 1, les parties sombres s'éteignent. |
| Niveau | `level` | `1` | `0` à `2` | Poids de l'image sur ce qui est dessous : 0 = sans effet, 1 = entier. Au-dessus de 1, sa lumière est plus forte. |
| Image | `picture` | aucun lien | lien | Lien vers le nœud qui produit l'image. |
| Saturation | `saturation` | `1` | `0` à `3` | Force des couleurs. 0 = noir et blanc. |
| Échelle | `scale` | `1` | `0.05` à `8` | Taille de l'image : 1 = celle que donne le cadrage. |
| Défilement X | `scroll.x` | `0` | `-2` à `2` | Fait défiler l'image en largeur, en largeurs par battement. Choisis repeat ou mirror dans `beyond` pour qu'elle ne finisse pas. |
| Défilement Y | `scroll.y` | `0` | `-2` à `2` | Fait défiler l'image en hauteur, en hauteurs par battement. Choisis repeat ou mirror dans `beyond` pour qu'elle ne finisse pas. |
| Décalage X | `shift.x` | `0` | `-2` à `2` | Décale l'image vers la droite. 1 = sa largeur. |
| Décalage Y | `shift.y` | `0` | `-2` à `2` | Décale l'image vers le haut. 1 = sa hauteur. |
| Douceur | `soft` | `0` | `0` à `1` | Fond les détails : il reste de grandes couleurs qui bougent. |
| Rotation | `spin` | `0` | `-2` à `2` | Rotation de l'image, en tours par battement. |
| Angle | `turn` | `0` | `-360` à `360` | Angle de l'image, en degrés. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Image en lumière

| Sortie | Nom technique | Rôle |
|---|---|---|
| Lumière | `light` | L'image projetée : relie-la à l'entrée `light` des appareils. |

### Réglages du nœud Image en lumière

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Montre | `reads` | choix : Image (`picture`), La scène (`scene`) | Image | Image projetée : picture (celle qui est reliée) ou scene (celle du show, avec une image de retard). |
| Niveau | `level` | nombre de `0` à `2` | `1` | Poids de l'image sur ce qui est dessous : 0 = sans effet, 1 = entier. Au-dessus de 1, sa lumière est plus forte. |
| Mélange | `blend` | choix : Multiplication (`multiply`), Remplacement (`replace`), Addition (`add`), Le plus clair (`brightest`), Le plus sombre (`darkest`), Découpe (`cut`) | Multiplication | Façon de recouvrir ce qui est dessous : multiply (elle module la couleur des appareils), replace (elle prend sa place), add (les lumières s'ajoutent), brightest (la plus claire gagne), darkest (la plus sombre gagne) ou cut (elle fait des trous). |
| Projection | `projection` | choix : De face (`front`), Du dessus (`top`), De côté (`side`), Chacun à part (`each`) | De face | Côté d'où l'image tombe sur les appareils : front (de face), top (du dessus), side (de côté) ou each (chaque appareil montre l'image entière). |
| Cadrage | `fit` | choix : Plein cadre (`cover`), Image entière (`contain`), Étirée (`stretch`) | Plein cadre | Place de l'image sur l'ensemble : cover (elle le remplit et déborde), contain (elle tient entière) ou stretch (elle s'étire à sa forme). |
| Hors de l'image | `beyond` | choix : Noir (`dark`), Sans effet (`untouched`), Répétée (`repeat`), En miroir (`mirror`) | Noir | Ce que montrent les cellules hors de l'image : dark (noir), untouched (rien ne change), repeat (répétée) ou mirror (en miroir). |
| Échelle | `scale` | nombre de `0.05` à `8` | `1` | Taille de l'image : 1 = celle que donne le cadrage. |
| Décalage X | `shift.x` | nombre de `-2` à `2` | `0` | Décale l'image vers la droite. 1 = sa largeur. |
| Décalage Y | `shift.y` | nombre de `-2` à `2` | `0` | Décale l'image vers le haut. 1 = sa hauteur. |
| Défilement X | `scroll.x` | nombre de `-2` à `2` | `0` | Fait défiler l'image en largeur, en largeurs par battement. Choisis repeat ou mirror dans `beyond` pour qu'elle ne finisse pas. |
| Défilement Y | `scroll.y` | nombre de `-2` à `2` | `0` | Fait défiler l'image en hauteur, en hauteurs par battement. Choisis repeat ou mirror dans `beyond` pour qu'elle ne finisse pas. |
| Angle | `turn` | nombre de `-360` à `360` | `0` | Angle de l'image, en degrés. |
| Rotation | `spin` | nombre de `-2` à `2` | `0` | Rotation de l'image, en tours par battement. |
| Douceur | `soft` | nombre de `0` à `1` | `0` | Fond les détails : il reste de grandes couleurs qui bougent. |
| Contraste | `contrast` | nombre de `0` à `4` | `1` | Contraste. Au-dessus de 1, les parties sombres s'éteignent. |
| Saturation | `saturation` | nombre de `0` à `3` | `1` | Force des couleurs. 0 = noir et blanc. |
| Reprend | `takes` | choix : Les couleurs (`colors`), La clarté (`brightness`) | Les couleurs | Ce que l'image donne : colors (les couleurs) ou brightness (la clarté). Avec brightness, les appareils gardent leur couleur. |

## Motif de lumière (LightPatternNode)

Un motif de lumière qui court sur les appareils reliés : course, vague, vumètre, gouttes, dessin animé… Il se calcule dans l'espace, cellule par cellule, en rythme.

> **Astuce.** Relie plusieurs motifs aux mêmes appareils. Le premier lié est dessous, et `blend` dit comment chacun recouvre les précédents. L'Inspecteur cache les réglages dont le motif ne se sert pas.

### Entrées du nœud Motif de lumière

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Quantité | `amount` | `1` | `0` à `1` | Part des cellules qui scintillent, des gouttes qui tombent, du remplissage ou de l'ouverture des nuages, de 0 à 1. |
| Milieu X | `center.x` | `0` | `-100` à `100` | Déplace le milieu du motif vers la gauche ou la droite. |
| Milieu Y | `center.y` | `0` | `-100` à `100` | Déplace le milieu du motif en hauteur. |
| Milieu Z | `center.z` | `0` | `-100` à `100` | Déplace le milieu du motif en profondeur. |
| Couleur : bleu | `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| Couleur : vert | `color.g` | `1` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| Couleur : rouge | `color.r` | `1` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| Extinction | `fall` | `0.5` | `0` à `8` | Temps que met un coup, une note, un scintillement ou la crête du vumètre à s'éteindre, en battements. |
| Point de départ | `from` | aucun lien | lien | Lien vers un objet : la lumière part de lui. |
| Appui | `gate` | `0` | `0` à `1` | Au-dessus de 0, tient cette note ; sa valeur donne sa force. |
| Coup | `hit` | `0` | `0` à `1` | Le passage au-dessus de 0,5 lance un coup. |
| Iris | `iris` | `1` | `0` à `1` | Referme la lumière autour du milieu : 1 = ouvert, 0 = fermé. |
| Niveau | `level` | `1` | `0` à `2` | Poids de ce motif sur ce qui est dessous : 0 = sans effet, 1 = entier. Au-dessus de 1, sa lumière est plus forte. |
| Note | `note` | `60` | `0` à `120` | Numéro MIDI de la note jouée, pour un motif conduit par les notes. |
| Nombre | `number` | `1` | `1` à `64` | Nombre de têtes, d'ondes, de branches, de barres, de disques ou de cases à la fois. Pour un décompte : le premier chiffre. |
| Orbite | `orbit` | `0` | `0` à `2` | Distance des disques au milieu ; ils tournent autour. 0 = au milieu. |
| Phase | `phase` | `0` | `0` à `1` | Avance le motif de cette part de tour : relie un LFO ou un séquenceur. |
| Seconde couleur : bleu | `second.b` | `1` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| Seconde couleur : vert | `second.g` | `1` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| Seconde couleur : rouge | `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| Taille | `size` | `0.3` | `0` à `2` | Longueur de la tête, largeur de l'onde, taille des disques, des nuages ou des flammes. |
| Vitesse | `speed` | `0.25` | `-8` à `8` | Vitesse, en tours par battement ; conduit par une partie, le nombre de tours dans toute la partie, un au moins. En dessous de 0, le motif va dans l'autre sens. Le scintillement et le damier changent quatre fois par tour. |
| Rotation | `spin` | `0` | `-2` à `2` | Rotation du dessin, en tours par battement. |
| Décalage | `spread` | `0` | `-1` à `1` | Décalage d'un appareil au suivant, en tours. 0 = tous ensemble. |
| Traîne | `tail` | `0.3` | `0` à `2` | Ce que la lumière laisse derrière elle, ou la douceur de son bord. |
| Angle | `turn` | `0` | `-360` à `360` | Angle du dessin, en degrés. |
| Torsion | `twist` | `0` | `-4` à `4` | Enroule la lumière en hélice autour de son axe, en tours. |
| Variété | `variety` | `0` | `0` à `1` | Chaque ligne prend sa propre vitesse et son propre départ. 0 = toutes pareilles. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Motif de lumière

| Sortie | Nom technique | Rôle |
|---|---|---|
| Lumière | `light` | Le motif : relie-le à l'entrée `light` des appareils. |

### Réglages du nœud Motif de lumière

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Motif | `pattern` | choix : Course (`run`), Vague (`wave`), Scintillement (`sparkle`), Spectre (`spectrum`), Vumètre (`meter`), Rivière (`river`), Gouttes (`drops`), Remplissage (`fill`), Phare (`lighthouse`), Va-et-vient (`bounce`), Nuages (`clouds`), Feu (`fire`), Damier (`checks`), Disques (`discs`), Barres (`bars`), Morse (`morse`), Dessin animé (`drawing`) | Course | Ce que dessine la lumière : run (une tête et sa traîne), wave (des ondes qui partent du milieu), sparkle (des points au hasard), spectrum (les graves à un bout, les aigus à l'autre), meter (un niveau qui monte), river (le son qui parcourt les appareils), drops (des traits qui tombent), fill (tout se remplit), lighthouse (un rayon qui tourne), bounce (des barres qui vont et viennent), clouds (une matière qui passe), fire (des flammes), checks (des cases qui s'échangent), discs (des ronds), bars (des rayures), morse (des mots clignotés) ou drawing (un cœur, un œil, un décompte…). |
| Conduit par | `drive` | choix : Le tempo (`time`), Le son (`sound`), Les coups (`hit`), Les notes (`notes`), La partie (`section`) | Le tempo | Ce qui le fait vivre : time (le tempo), sound (la force du son), hit (chaque coup de batterie), notes (un clavier MIDI, ou la batterie du morceau) ou section (le déroulé d'une partie du show, ou 16 battements à défaut). |
| Niveau | `level` | nombre de `0` à `2` | `1` | Poids de ce motif sur ce qui est dessous : 0 = sans effet, 1 = entier. Au-dessus de 1, sa lumière est plus forte. |
| Mélange | `blend` | choix : Multiplication (`multiply`), Remplacement (`replace`), Addition (`add`), Le plus clair (`brightest`), Le plus sombre (`darkest`), Découpe (`cut`) | Multiplication | Façon de recouvrir ce qui est dessous : multiply (il module la couleur des appareils), replace (il prend sa place), add (les lumières s'ajoutent), brightest (la plus claire gagne), darkest (la plus sombre gagne) ou cut (il fait des trous). |
| Grain | `grain` | choix : Cellule (`cell`), Appareil (`fixture`), Rangée (`row`), Colonne (`column`) | Cellule | Plus petite chose qui s'allume : cell (cellule), fixture (appareil), row (rangée) ou column (colonne) d'un panneau. |
| Direction | `direction` | choix : Naturelle (`natural`), Largeur (`width`), Hauteur (`height`), Profondeur (`depth`), Depuis un point (`from a point`), Depuis un axe (`from an axis`), Autour (`around`), Le long de l'appareil (`along the fixture`), L'un après l'autre (`one after the other`) | Naturelle | Sens du motif dans la scène : natural (celui du motif : une goutte tombe, une flamme monte), width (de gauche à droite), height (de bas en haut), depth (de l'arrière vers le public), from a point (en sphère, depuis le milieu), from an axis (en cylindre), around (il tourne autour du milieu), along the fixture (d'un bout à l'autre de chacun) ou one after the other (l'un après l'autre). |
| Vue | `plane` | choix : De face (`front`), Du dessus (`top`), De côté (`side`), Chacun à part (`each`) | De face | Plan des dessins à plat, et axe de ce qui tourne : front (de face), top (du dessus), side (de côté) ou each (chaque appareil porte son motif entier). |
| Taille | `size` | nombre de `0` à `2` | `0.3` | Longueur de la tête, largeur de l'onde, taille des disques, des nuages ou des flammes. |
| Traîne | `tail` | nombre de `0` à `2` | `0.3` | Ce que la lumière laisse derrière elle, ou la douceur de son bord. |
| Nombre | `number` | nombre de `1` à `64` | `1` | Nombre de têtes, d'ondes, de branches, de barres, de disques ou de cases à la fois. Pour un décompte : le premier chiffre. |
| Vitesse | `speed` | nombre de `-8` à `8` | `0.25` | Vitesse, en tours par battement ; conduit par une partie, le nombre de tours dans toute la partie, un au moins. En dessous de 0, le motif va dans l'autre sens. Le scintillement et le damier changent quatre fois par tour. |
| Phase | `phase` | nombre de `0` à `1` | `0` | Avance le motif de cette part de tour : relie un LFO ou un séquenceur. |
| Décalage | `spread` | nombre de `-1` à `1` | `0` | Décalage d'un appareil au suivant, en tours. 0 = tous ensemble. |
| Ordre | `order` | choix : Dans l'ordre (`forward`), À l'envers (`backward`), Du milieu vers les bouts (`outward`), Des bouts vers le milieu (`inward`), Au hasard (`random`) | Dans l'ordre | Appareil qui commence, quand le motif passe de l'un à l'autre : forward (dans l'ordre), backward (à l'envers), outward (du milieu vers les bouts), inward (des bouts vers le milieu) ou random (au hasard). |
| Quantité | `amount` | nombre de `0` à `1` | `1` | Part des cellules qui scintillent, des gouttes qui tombent, du remplissage ou de l'ouverture des nuages, de 0 à 1. |
| Variété | `variety` | nombre de `0` à `1` | `0` | Chaque ligne prend sa propre vitesse et son propre départ. 0 = toutes pareilles. |
| Extinction | `fall` | nombre de `0` à `8` | `0.5` | Temps que met un coup, une note, un scintillement ou la crête du vumètre à s'éteindre, en battements. |
| Écoute | `band` | choix : Graves (`low`), Médiums (`mid`), Aigus (`high`), Tout (`all`), Chacun à part (`each`) | Tout | Partie du son écoutée : low (les graves), mid (les médiums), high (les aigus), all (tout) ou each (le premier appareil suit les graves, le dernier les aigus). |
| Lancé par | `hit_by` | choix : Grosse caisse (`kick`), Caisse claire (`snare`), Charleston (`hat`), N'importe quel coup (`any`), Seulement l'entrée (`input`) | Grosse caisse | Coup qui le lance : kick (grosse caisse), snare (caisse claire), hat (charleston), any (n'importe quel coup) ou input (l'entrée `hit`). |
| Note basse | `low_note` | entier de `0` à `127` | `48` | Numéro MIDI de la note placée à un bout, de 0 à 127. |
| Note haute | `high_note` | entier de `0` à `127` | `72` | Numéro MIDI de la note placée à l'autre bout, de 0 à 127. |
| Façon de remplir | `fill_by` | choix : Store (`shutter`), Serpentin (`snake`), Au hasard (`random`), Empilement (`stacked`) | Store | Façon de remplir : shutter (store), snake (ligne après ligne, en allant et venant), random (cellule par cellule) ou stacked (des blocs qui tombent et s'empilent). |
| Matière | `matter` | choix : Douce (`soft`), Veines (`veins`), Cellules (`cells`), Nappes (`sheets`) | Douce | Matière des nuages : soft (douce), veins (veines), cells (cellules) ou sheets (nappes). |
| Dessin | `drawing` | choix : Œil (`eye`), Croix (`cross`), Flèche (`arrow`), Cœur (`heart`), Sablier (`hourglass`), Étoile (`star`), Décompte (`countdown`), Sourire (`smile`) | Œil | Dessin montré : eye (œil), cross (croix), arrow (flèche), heart (cœur), hourglass (sablier), star (étoile), countdown (décompte) ou smile (sourire). |
| Mots | `words` | texte | `EREIMUL` | Mots clignotés en morse. Un tour vaut huit points. |
| Anneaux | `ring` | case | décoché | Des anneaux au lieu de disques pleins. |
| Orbite | `orbit` | nombre de `0` à `2` | `0` | Distance des disques au milieu ; ils tournent autour. 0 = au milieu. |
| Torsion | `twist` | nombre de `-4` à `4` | `0` | Enroule la lumière en hélice autour de son axe, en tours. |
| Angle | `turn` | nombre de `-360` à `360` | `0` | Angle du dessin, en degrés. |
| Rotation | `spin` | nombre de `-2` à `2` | `0` | Rotation du dessin, en tours par battement. |
| Départs | `starts` | entier de `1` à `8` | `1` | Nombre d'endroits d'où partent les ondes ; elles se croisent. |
| Barres debout | `upright` | case | décoché | Le spectre monte en barres au lieu de briller sur place. |
| Rebond | `rebound` | case | décoché | Les ondes reviennent des bords, les gouttes éclaboussent, les barres retombent comme une balle. |
| Croisé | `cross` | case | décoché | Un appareil sur deux va dans l'autre sens. |
| Symétrie | `mirror` | choix : Aucune (`none`), Deux moitiés (`halves`), Quatre quarts (`quarters`) | Aucune | Symétrie autour du milieu : none (aucune), halves (deux moitiés) ou quarters (quatre quarts). |
| Inversé | `invert` | case | décoché | La lumière et le noir changent de place. |
| Iris | `iris` | nombre de `0` à `1` | `1` | Referme la lumière autour du milieu : 1 = ouvert, 0 = fermé. |
| Couleurs | `colors` | choix : La première (`first`), Selon l'endroit (`place`), Selon la force (`level`), À tour de rôle (`pass`), Selon la note (`note`) | La première | Emploi des deux couleurs : first (la première) ou pass (à tour de rôle). Trois autres vont de l'une à l'autre : place (selon l'endroit), level (selon la force) et note (des graves aux aiguës). |
| Couleur | `color` | couleur | `1 1 1 1` | Première couleur du motif. Blanc, il garde la couleur des appareils. |
| Seconde couleur | `second` | couleur | `1 1 1 1` | Seconde couleur, employée selon `colors`. |

## Sortie DMX (DmxOutputNode)

Envoie des valeurs de BBFx sur des canaux DMX : machine à fumée, moteur, appareil sans modèle, lampe d'un autre genre. Le panneau Lumières dit où part chaque univers. Rien ne part sans ton accord, ni pendant un export.

### Entrées du nœud Sortie DMX

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Canal 1 | `ch1` | `0` | `0` à `1` | Valeur du premier canal, de 0 à 1. |
| Canal 2 | `ch2` | `0` | `0` à `1` | Valeur du deuxième canal, de 0 à 1. |
| Canal 3 | `ch3` | `0` | `0` à `1` | Valeur du troisième canal, de 0 à 1. |
| Canal 4 | `ch4` | `0` | `0` à `1` | Valeur du quatrième canal, de 0 à 1. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Sortie DMX

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Univers | `universe` | entier de `1` à `9999` | `1` | Univers du projet, à partir de 1. |
| Premier canal | `channel` | entier de `1` à `512` | `1` | Premier canal, de 1 à 512 : c'est lui que commande `ch1`. Un univers s'arrête au canal 512. |
| Nombre de canaux | `count` | entier de `1` à `64` | `4` | Nombre de canaux, de 1 à 64 ; il y a une entrée par canal. |
| Au noir | `in_dark` | choix : S'éteint (`off`), Garde sa valeur (`keep`) | S'éteint | Au noir du panneau Lumières : off (pour de la lumière : si plusieurs commandent un canal, la plus haute valeur gagne) ou keep (pour un moteur, de la fumée ou un programme : la dernière valeur gagne). |
