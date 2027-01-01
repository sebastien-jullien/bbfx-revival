# La régie lumière

Le panneau **Lumières** réunit tes appareils de scène : lyres, PAR, barres, tubes, panneaux de LED. Tu y fais la liste, les adresses, et tu joues la lumière en direct.

Il sert aussi sans aucun vrai appareil. BBFx dessine les corps, les faisceaux et la lumière posée sur le décor. Tu prépares donc ta régie chez toi, puis tu branches le jour venu : voir [Le DMX et l'Art-Net](dmx.md). Pour les faisceaux, les mouvements et les motifs, voir [La lumière de scène](lumiere-scene.md).

## Ouvrir le panneau

**Connecter > Lumières**, ou **Ctrl+Maj+D**. Dès que le projet a des appareils, un témoin s'affiche aussi en haut de la fenêtre : un clic dessus ouvre le panneau.

| Témoin | Sens |
|---|---|
| **Envoi coupé** | Rien ne part vers de vrais appareils. |
| **Envoi en marche** | BBFx conduit les vrais appareils. |
| **Noir** | Toutes les lumières sont éteintes. |

Pour essayer tout de suite : **Fichier > Nouveau à partir d'un modèle > Small Concert**. C'est un petit concert de quatorze appareils, déjà adressés.

![La liste des appareils du petit concert.](../images/regie_appareils.webp)
*La liste des appareils du petit concert.*

En haut, le pupitre. En dessous, trois onglets : **Appareils** pour la liste, **Canaux DMX** pour voir chaque valeur, **Boîtiers** pour le branchement.

## Ajouter des appareils

1. Dans l'onglet **Appareils**, clique sur **Ajouter des appareils**.
2. Écris une marque ou un modèle dans **Chercher marque ou modèle**, ou choisis un genre.
3. Choisis le **Mode**. C'est celui qui est réglé dans le menu du vrai appareil : il fixe le nombre de canaux.
4. Règle le **Nombre** et la **Disposition**, puis clique sur le bouton du bas : il dit combien d'appareils arrivent.

![La bibliothèque d'appareils.](../images/regie_bibliotheque.webp)
*La bibliothèque d'appareils.*

Tu ne trouves pas le tien ? Les fiches marquées **BBFx** sont des appareils courants, sans marque réelle. Tu peux aussi [importer une fiche ou écrire la tienne](fiches-appareils.md).

Chaque ligne de la liste est un groupe : un nœud [Appareils de lumière](../reference/noeuds-scene.md#appareils-de-lumière-fixturenode) dans le graphe. Un clic sur son nom le choisit, et l'Inspecteur montre sa place, ses couleurs et ses mouvements. Un groupe tient 128 appareils au plus, une scène 500.

Ctrl+Z annule un ajout, comme le reste.

## Lire la liste

| Colonne | Contenu |
|---|---|
| **Nom** | Le nom du groupe. |
| **Modèle** | L'appareil. En orange : sa fiche manque sur ce PC, une lampe simple le remplace. |
| **Mode** | Le mode DMX, à régler comme sur le vrai appareil. |
| **Nombre** | Combien d'appareils dans le groupe. |
| **Univers**, **Canal** | L'adresse du premier. Les autres suivent. |
| **Adresses** | Du premier canal au dernier : **1.17** veut dire univers 1, canal 17. Laisse la souris dessus : l'adresse de chaque appareil s'affiche. |
| **Scène** | Seulement si le projet a des scènes : celle du groupe, ou **toutes**. |

Le mot **console** après les adresses veut dire que ce groupe suit une vraie [console de lumière](dmx.md#conduire-les-appareils-de-bbfx), et non BBFx.

Au-dessus, un résumé donne le nombre d'appareils et d'univers, la puissance et le poids. C'est la somme des valeurs des fiches : utile pour préparer, à vérifier sur les notices avant de brancher ou d'accrocher.

Un clic droit sur une ligne permet de **Changer de modèle**, de revenir à une **Adresse automatique**, de **Suivre la console** ou de **Supprimer** le groupe.

## Donner les adresses

Un appareil ajouté reçoit une adresse automatique : il se range à la suite des autres, et sa case **Canal** affiche **auto**.

Le bouton **Adresser** propose trois choix :

- **À la suite, depuis l'univers 1** : chaque groupe reçoit une adresse fixe, juste après le précédent. Un appareil n'est jamais coupé entre deux univers : s'il ne tient plus dans le premier, il commence le suivant.
- **Garder les adresses actuelles** : les adresses automatiques deviennent fixes, telles qu'elles sont.
- **Automatiques : chacun à la suite des autres** : tout redevient automatique.

> **Important.** Les adresses automatiques se rangent dans l'ordre alphabétique des noms. Ajouter « Beam Head » décale donc « LED Par ». Choisis **Garder les adresses actuelles** avant de régler les vrais appareils, et ne reviens plus en arrière. BBFx le fait aussi de lui-même quand tu lances l'envoi.

Tu connais déjà l'adresse d'un appareil accroché ? Écris-la dans **Univers** et **Canal**.

## Deux appareils sur les mêmes canaux

Si deux groupes se chevauchent, leurs adresses passent en rouge et une phrase les nomme. En vrai, ils s'allumeraient ensemble.

![Deux groupes se chevauchent : le premier finit au canal 64, le second commence au canal 60.](../images/regie_conflit.webp)
*Deux groupes se chevauchent : le premier finit au canal 64, le second commence au canal 60.*

Ici, il suffit d'écrire 65 dans le **Canal** du second.

Deux scènes différentes peuvent reprendre les mêmes canaux : c'est normal, ce sont les mêmes appareils dans deux tableaux. BBFx ne le signale pas.

## Retrouver un appareil

**Repérer**, au bout de la ligne, allume le groupe à fond, en blanc et sans clignoter, à l'image et en vrai si l'envoi est en marche. Une rangée s'affiche au-dessus des onglets.

1. Clique sur les flèches, à côté de **Un par un** : un seul appareil s'allume, et BBFx dit son adresse.
2. Vérifie qu'en vrai, c'est bien celui-là. Passe au suivant.
3. **C'est fait** rend la main au show.

**Général** et **Noir** passent avant : s'il ne s'allume rien, regarde-les d'abord. Un panneau de LED repéré seul garde pleines sa première rangée et sa première colonne. Leur coin est sa première LED : tu vois si le panneau est dans le bon sens.

## Voir les canaux

L'onglet **Canaux DMX** montre les 512 canaux d'un univers. Chaque groupe a sa couleur. Un trait clair marque le début de chaque appareil. Laisse la souris sur une case : BBFx dit à quoi elle sert et sa valeur, de 0 à 255.

![Les canaux de l'univers 1.](../images/regie_canaux.webp)
*Les canaux de l'univers 1.*

## La feuille de patch

**Feuille de patch** enregistre un tableau `.csv` : un appareil par ligne, avec sa marque, son mode, ses canaux, son groupe, son boîtier, ses watts et ses kilos. Ouvre-le dans un tableur ou imprime-le pour l'équipe qui monte.

## Le pupitre

Le pupitre agit sur tous les appareils à la fois.

| Commande | À l'image | Sur les vrais appareils |
|---|---|---|
| **Général** | Baisse tout. | Baisse tout. |
| **Noir** (Ctrl+Maj+B) | Éteint tout. | Éteint tout. Les lyres gardent leur direction. |
| **Figer** | L'image continue. | Tout reste comme à cet instant. |
| **Plein feu** | Tout au maximum que permet **Général**, tant que tu appuies. | Pareil. Chaque appareil garde sa couleur. |

**Noir** passe avant tout, même pendant **Figer**. Tant que c'est figé, **Général** et **Plein feu** ne changent que l'image.

Quelques modes n'ont aucun canal qui éteint la lampe : **Noir** la laisse alors allumée. L'Inspecteur le dit, à la ligne **Noir** de ce groupe. Choisis un autre mode, ou prévois son interrupteur.

Un projet neuf commence toujours à 100 %, sans noir.

> **Noir** éteint la lumière, pas le courant. Il ne remplace pas un arrêt d'urgence : pour intervenir sur un appareil, coupe son alimentation.

## La limite d'éclats

Des éclats rapides peuvent provoquer une crise d'épilepsie. BBFx limite donc l'ensemble de la lumière à quatre éclats par seconde. Au-delà, l'éclat en trop ne part pas.

**Limite d'éclats** change ce nombre. Au-dessus de quatre, BBFx demande confirmation, et te rappelle de prévenir le public à l'entrée et sur les affiches. Le projet garde ce choix. Mais un projet reçu d'ailleurs, qui n'a jamais eu ton accord pour envoyer sur ce PC, repart à quatre, et BBFx le dit.

Cette limite réduit le risque. Elle ne le supprime pas. Voici ce qu'elle ne protège pas :

- L'image. Le réglage **Stroboscope** des appareils est limité partout. Mais une intensité qui clignote, une vidéo, un effet ou un texte clignotent librement à l'écran et au projecteur.
- Deux groupes qui alternent. Quand l'un s'allume pendant que l'autre s'éteint, la lumière totale ne change presque pas : BBFx n'y voit aucun éclat, alors que chaque groupe clignote aussi vite que tu l'as réglé.
- Un seul appareil parmi beaucoup. Il change trop peu l'ensemble pour être compté.
- Les programmes internes d'un appareil. Son propre stroboscope ou ses animations ne passent pas par BBFx.
- Une autre console. Ce qu'elle envoie aux mêmes appareils, BBFx ne le voit pas.

Regarde donc ton show en entier, dans le noir, avant de le montrer.

## Les états lumineux

Un état lumineux garde ce que font tous les appareils à un instant : intensité, couleur, direction des lyres.

1. Règle ta lumière.
2. Clique sur **Enregistrer l'état**. Une vignette apparaît.
3. Change la lumière, enregistre un deuxième état.
4. Clique sur la première vignette : les appareils y retournent en fondu.

**Durée du fondu** se compte en temps de la musique : à 120 battements par minute, deux temps durent une seconde. L'intensité, les couleurs et les mouvements glissent ; un gobo ou un prisme change d'un coup.

Un état ne garde pas l'installation : ni les modèles, ni le nombre, ni la place, ni les adresses. Il laisse aussi de côté ce qu'un lien conduit. Et il prend toujours tous les appareils de la scène : on ne peut pas garder un état des lyres seules.

Un clic droit sur une vignette permet de lui donner un nom, d'y enregistrer la lumière actuelle, de la supprimer, et de choisir le **Sens de son fondu** : partout à la fois, de gauche à droite, du centre vers les bords… Ctrl+Z annule.

### Poser un état sur la partition

La [partition](scenes-partition.md) peut rappeler tes états toute seule, à la bonne mesure.

1. Fais un clic droit sur une section de la partition.
2. Sous **Lumières**, écris la mesure, comptée depuis le début de la section.
3. Dans **Ajouter à cette mesure**, choisis un état, **Noir**, **Figer**, ou leur fin.

Chaque changement s'affiche dans ce menu, avec un bouton **Retirer**.

## Jouer en Performance

En [mode Performance](performance.md) (F5), le pupitre se place au-dessus des pads.

![Le petit concert en mode Performance : le pupitre, ses trois états, et les pads.](../images/regie_performance.webp)
*Le petit concert en mode Performance : le pupitre, ses trois états, et les pads.*

Pour poser la lumière sur un pad :

- **Tous sur des pads**, à côté d'**Enregistrer l'état**, donne un pad à chaque état qui n'en a pas ;
- d'une vignette, clic droit, **Le poser sur un pad libre** ;
- ou d'un pad, clic droit, **Lumières**, puis un état, **Noir**, **Figer** ou **Plein feu**.

Le pad d'un état montre sa vignette. Les touches 1 à 9 lancent les premiers pads. Un pad **Plein feu** dure le temps de l'appui.

**PANIC** ne touche pas à la lumière : un noir reste un noir, et un état reste en place. **PANIC ALL** (Ctrl+Maj+1) fait le noir et arrête **Figer** et **Plein feu**. Clique sur **Noir** pour rallumer.

## Commander à distance

Avec un nœud [Entrée OSC](osc.md), une tablette commande le pupitre :

| Message | Effet |
|---|---|
| `/bbfx/light/master 0.8` | Général à 80 %. |
| `/bbfx/light/blackout 1` | Noir. `0` le relâche ; sans valeur, il s'inverse. |
| `/bbfx/light/freeze 1` | Figer. |
| `/bbfx/light/flash 1` | Plein feu, jusqu'à `0`. |
| `/bbfx/light/look "Refrain"` | Rappelle un état. |

Dans la [console](console.md), `bbfx.light("look:Refrain@8")` rappelle un état en huit temps.

## Avec plusieurs ordinateurs

Quand plusieurs PC [jouent le même show](plusieurs-pc.md), celui qui mène transmet ses états, le noir, le figé, le général et le plein feu.

Un seul PC doit conduire les vrais appareils. Quand celui qui mène commence à envoyer, les autres cessent d'eux-mêmes et le disent : « … conduit maintenant les appareils : ce PC n'envoie plus rien ».
