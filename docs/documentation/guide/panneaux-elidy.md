# Les panneaux ELIDY

ELIDY est une gamme de panneaux de LED blanc chaud. PIXELIDY est la même idée, une LED à la fois. Les deux viennent d'EREIMUL, un fabricant de Rennes : son nom est le mot « lumière » écrit à l'envers. La version 3.9 de BBFx lui rend hommage.

BBFx connaît ces panneaux et sait les conduire LED par LED. Cette page s'appuie sur la notice publiée par EREIMUL (manuel ELIDY V3.1).

> BBFx n'est pas un produit d'EREIMUL. L'envoi décrit ici a été vérifié canal par canal sur le réseau de l'ordinateur, mais jamais sur un vrai panneau. Ce que la notice ne dit pas est noté [plus bas](#ce-qui-reste-à-vérifier).

## Une alimentation, 225 canaux

Un panneau ELIDY ne se branche pas seul : il est nourri par une alimentation, le PSX9. C'est elle qui reçoit le réseau, dit la notice, en Art-Net ou en sACN. Il n'y a donc pas de boîtier DMX à ajouter.

Un PSX9 conduit jusqu'à 225 LED, une par canal :

| Branché sur un PSX9 | LED de chacun |
|---|---|
| 1 ELIDY Big ou 1 ELIDY Wall | 225 |
| 9 ELIDY S | 25 |
| 15 ELIDY Strip 15 | 15 |
| 45 ELIDY Strip 5 | 5 |

Un univers a 512 canaux : il porte deux alimentations, aux adresses **1** et **226**. Les canaux 451 à 512 restent vides.

![Deux alimentations par univers.](../images/elidy_univers.webp)
*Deux alimentations par univers.*

## Quelle LED sur quel canal

Sur un Big ou un Wall, les canaux suivent les lignes, comme on lit une page. Sur neuf ELIDY S, chaque dalle prend 25 canaux à la suite.

![La place des canaux, d'après la notice.](../images/elidy_places.webp)
*La place des canaux, d'après la notice.*

BBFx range ses canaux de la même façon. Le panneau doit être dans le sens prévu. Un Big ou un Wall a la chape femelle vers le haut et la prise XLR vers le bas. Une ELIDY S a la prise XLR vers le haut.

## Régler le PSX9

Ces menus sont ceux du PSX9, `écrits comme ceci`, d'après la notice. Passe-les une fois par alimentation.

1. `Patch Mode` : ce qui est branché. `1x Big/Wall`, `9x Elidy-S`, `15x Strip-15` ou `45x Strip-5`. À faire en premier : le reste en dépend.
2. `Pixel Engine > Mode` : `225 channels`.
3. `Pixel Engine > DMX Address` : 1 pour la première alimentation de l'univers, 226 pour la seconde. Dans le modèle de BBFx, la première est celle du panneau de gauche, vu du public. Appuyer sur + et − ensemble passe de l'une à l'autre.
4. `Pixel Engine > Artnet` ou `Pixel Engine > sACN` : le numéro d'univers. L'Art-Net commence à 0.
5. `Animation Maker > Mode` : `Off`. Le PSX9 mélange ses deux moteurs, et la plus haute valeur gagne : une animation restée en marche s'ajouterait à ce que BBFx envoie.
6. `Setup > Curve` : `V1.x` ou `V2.x`, pas `OFF`. BBFx compte sur cette courbe : sans elle, les demi-teintes seraient trop fortes.
7. `Network > IP Address` : note l'adresse. En `Auto`, elle commence par 2 ou par 10, avec le masque 255.0.0.0.
8. `Test > Test Full`, lumière basse : le PSX9 allume tout, sans BBFx. Si un panneau reste noir, regarde ses câbles.
9. `Test > Test Chase` : il allume les LED une à une. Si l'ordre n'est pas bon, le problème est dans le panneau, pas dans le réseau.

Des ELIDY S neuves portent toutes le numéro 1. Passe d'abord par `Setup > Tile Mapping` pour les numéroter de 1 à 9.

Le PC doit être sur le même réseau. Avec un PSX9 en 2.x.x.x, donne à la carte réseau du PC une adresse libre qui commence par 2, comme 2.0.0.1, et le même masque. Le PSX9 a aussi une page web : écris son adresse dans un navigateur pour toucher ses boutons à distance.

## Le mur dans BBFx

**Fichier > Nouveau à partir d'un modèle > ELIDY Wall** ouvre deux ELIDY Wall derrière une chanteuse, déjà adressés : 1.1 et 1.226. Son guide, en bas à droite, redonne les réglages du PSX9 pas à pas. Passe en mode Performance (F5) : la vue prend la caméra du modèle.

![Le modèle, en mode Performance.](../images/elidy_performance.webp)
*Le modèle, en mode Performance.*

Pour partir d'un projet vide :

1. Ouvre **Connecter > Lumières**, clique sur **Ajouter des appareils**, puis cherche « elidy ».
2. Clique sur **ELIDY Wall**. Il arrive avec le bon mode, **Pixel Engine** (225 canaux), et la bonne **Disposition**, **Mur**.
3. Mets **Nombre** à 2, puis clique sur le bouton **Ajouter**, en bas.
4. Vérifie la colonne **Adresses** : 1.1 à 1.450. Un troisième panneau passe à l'univers 2.
5. Ferme le panneau et baisse l'**Intensité** à 0,3 dans l'Inspecteur : à pleine force, les panneaux éblouissent toute l'image.

## Du dessin au panneau

Tout ce que BBFx dessine peut aller sur les LED. Il y a deux chemins, et ils se mélangent.

Un motif. Un nœud [Motif de lumière](../reference/noeuds-lumiere.md#motif-de-lumière-lightpatternnode) calcule des disques, des bandes, des nuages, un scintillement. Relie sa sortie **Lumière** à l'entrée **Lumière** des panneaux. C'est ce que fait le modèle.

Une image. Un nœud [Image en lumière](../reference/noeuds-lumiere.md#image-en-lumière-picturelightsnode) pose n'importe quelle image sur les panneaux. Par exemple, un mot :

1. Crée un nœud **Texte 3D**. Écris OUI dans **Texte** et règle **Emplacement** sur **Nulle part** : le texte ne se voit plus dans la scène, mais son image existe.
2. Crée un nœud **Image en lumière**. Relie la sortie **Texture prête** du texte à son entrée **Image**.
3. Règle **Cadrage** sur **Image entière** : le mot tient en entier sur le mur.
4. Relie sa sortie **Lumière** à l'entrée **Lumière** des panneaux.

![Ce que reçoit le réseau : un point par canal, d'après les valeurs reçues.](../images/elidy_mot.webp)
*Ce que reçoit le réseau : un point par canal, d'après les valeurs reçues.*

Une vidéo se relie par sa sortie **Matière prête**. Un fluide, un dessin ou la caméra conviennent aussi.

### Penser en gros

Un panneau fait 15 LED de côté. C'est peu.

- Trois lettres tiennent sur deux panneaux. Six lettres ne se lisent plus.
- Une vidéo devient des masses de lumière : choisis-en une aux grandes formes, et monte **Contraste**.
- De loin, un dessin fin se fond. Joue plutôt par panneau entier, par larges bandes, ou en un seul grand mouvement.
- Les panneaux n'ont pas de couleur : BBFx ne garde que la clarté de l'image.

## Envoyer

1. Dans le panneau **Lumières**, ouvre l'onglet **Boîtiers**. Clique sur **Chercher les boîtiers**, puis sur **Prendre** à côté de chaque PSX9. S'il n'apparaît pas, clique sur **Choisir son boîtier**, écris son adresse IP dans **Adresse**, et son numéro d'univers dans **Univers joué**.
2. Descends le **Général**.
3. Clique sur **Envoyer aux appareils**, lis la question, accepte. Remonte ensuite le **Général** peu à peu.
4. Dans l'onglet **Appareils**, clique sur **Repérer**, au bout de la ligne, puis passe les panneaux [un par un](regie-lumiere.md#retrouver-un-appareil). Le bord du haut et celui de gauche restent pleins, le reste baisse : tu vois si chaque panneau est à sa place et dans le bon sens. **C'est fait** rend la main au show.

En Art-Net, chaque PSX9 a sa propre adresse IP, et une ligne de **Boîtiers** envoie à une seule adresse. Pour la seconde alimentation du même univers, ajoute une ligne avec le même **Univers** et l'autre adresse. En sACN, une seule ligne suffit, adresse vide : les deux alimentations écoutent le même groupe.

L'onglet **Canaux DMX** montre ce qui part. La LED en haut à gauche est au canal 1.

![Le soleil du modèle, tel qu'il part dans l'univers 1.](../images/elidy_canaux.webp)
*Le soleil du modèle, tel qu'il part dans l'univers 1.*

> La notice prévient : ces LED sont très puissantes. Ne regarde pas la source en face, elle peut blesser les yeux.

## Si un panneau ne suit pas

| Ce que tu vois | À regarder |
|---|---|
| Rien, et le voyant `DATA` n'est pas vert. | Le réseau : adresse IP, masque, câble. |
| `DATA` est vert, mais rien ne bouge. | `Utility > Data In` dit quelle source le PSX9 écoute. Vérifie l'univers et `Pixel Engine > Source`. |
| L'image est décalée d'une moitié de mur. | Les adresses 1 et 226 sont échangées. |
| L'image est en morceaux. | `Patch Mode`, puis `Setup > Tile Mapping`. |
| L'image est tournée. | Le sens du panneau, ou la rotation dans `Setup`. |
| Le panneau montre deux choses mêlées, ou ne s'éteint pas. | Deux sources lui parlent, ou son `Animation Maker` est en marche. Le PSX9 garde la valeur la plus haute : coupe celle de trop. |
| Il n'écoute pas BBFx, mais une autre console. | Un moteur du PSX9 suit deux sources au plus. Au-delà, il prend d'abord le DMX, puis le sACN, puis l'Art-Net. |
| Il reste noir, même avec `Test Full`. | Ses câbles et son alimentation. |

## L'autre mode : Animation Maker

Le PSX9 sait aussi jouer ses propres animations. BBFx connaît ce mode : intensité et obturateur partent sur 14 canaux au plus, au lieu de 225. Choisis un mode **Animation Maker** dans la liste, et le même dans `Animation Maker > Mode`, sur le PSX9. Coupe alors son `Pixel Engine`.

Les animations sont dans le PSX9 : BBFx ne les dessine pas à l'écran. Neuf ELIDY S d'une même alimentation y lisent les mêmes canaux, donc font la même chose.

## Les PIXELIDY

Un PIXELIDY S est une seule LED, dans un petit boîtier. Six d'entre eux se branchent sur un Pixelidy Drive, qui reçoit du DMX par un Pixelidy Gate. Il faut donc un boîtier Art-Net ou sACN avec une sortie DMX.

L'adresse du Drive se règle par RDM, un dialogue par le câble DMX, dit sa notice. BBFx ne le parle pas : prends un contrôleur RDM. Règle au même moment `Profil DMX` sur `2 - 16bits (12ch)` et `Courbe` sur `Elidy`. Le premier Drive prend l'adresse 1, le deuxième 13, le troisième 25.

Dans BBFx, choisis **PIXELIDY S** et le mode **Pixelidy Drive, 16 bits** : deux canaux par LED, douze par Drive. Dispose-les en grille, en cercle ou en arche, puis relie-leur un motif ou une image, comme pour un mur.

## Ce qui reste à vérifier

Ces points ne sont pas dans les documents publiés. BBFx a fait un choix : contrôle-le avec un seul appareil, lumière basse.

- La vitesse des éclats de l'obturateur, en Animation Maker. BBFx montre 1 à 15 éclats par seconde.
- Les 6 canaux des Strip, en Animation Maker. La notice les numérote 1, 2, 3, 7, 8 et 14. BBFx les prend à la suite, de 1 à 6.
- La première LED d'une ELIDY S. Un schéma de la notice compte à partir de l'adresse plus 1, son tableau d'adresses à partir de l'adresse même. BBFx suit le tableau.
- L'ordre des canaux du Pixelidy Drive. BBFx prend une sortie après l'autre, le canal grossier avant le fin.
- La lumière d'un PIXELIDY. Elle est estimée d'après une LED d'ELIDY.
- Ce que fait un panneau quand le signal s'arrête. La notice cite un réglage `Data Hold` sans le détailler. Essaie en débranchant le câble réseau, avant le spectacle.

L'angle et la force des faisceaux à l'écran viennent de mesures de presse de 2013, pas d'une mesure faite pour BBFx.
