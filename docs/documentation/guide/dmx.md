# Le DMX et l'Art-Net

BBFx peut conduire de vrais appareils de scène : lyres, PAR, tubes, panneaux de LED. Cette page va du réseau à la lampe. Pour choisir les appareils et jouer la lumière, lis d'abord [La régie lumière](regie-lumiere.md).

En bref : ouvre **Connecter > Lumières** (Ctrl+Maj+D), ajoute tes appareils, puis ton boîtier dans l'onglet **Boîtiers**, et clique sur **Envoyer aux appareils**. BBFx demande ton accord avant d'allumer quoi que ce soit. Les nœuds décrits plus bas servent aux montages particuliers.

> L'envoi a été vérifié sur le réseau de l'ordinateur, avec un programme qui joue le rôle du boîtier. Il n'a pas encore été essayé sur de vrais appareils. Fais tes premiers essais avec un seul appareil, un **Général** bas et personne à côté.

## Ce qu'il te faut

- Un boîtier Art-Net ou sACN. Il reçoit le réseau et sort le DMX sur des câbles. Une sortie de boîtier joue un univers. Certains appareils ont leur propre prise réseau : ils sont leur propre boîtier.
- Un réseau. Un câble du PC au boîtier suffit, ou un switch. Évite le Wi-Fi pour un spectacle.
- Des appareils DMX, reliés l'un à l'autre depuis le boîtier.

![Du PC aux appareils.](../images/dmx_chemin.webp)
*Du PC aux appareils.*

## Univers et adresses

Le DMX est une suite de 512 canaux. Chaque canal porte une valeur de 0 à 255. Ces 512 canaux forment un **univers**.

Un appareil prend plusieurs canaux à la suite : un pour l'intensité, un pour le gobo, et ainsi de suite. Son **adresse** est le numéro de son premier canal. Elle se règle sur l'appareil lui-même, dans son menu.

![Quatre lyres de seize canaux, puis six PAR de huit canaux, dans un même univers.](../images/dmx_adresses.webp)
*Quatre lyres de seize canaux, puis six PAR de huit canaux, dans un même univers.*

Deux règles suffisent :

- l'adresse et le mode réglés sur l'appareil sont les mêmes que dans BBFx ;
- deux appareils ne prennent pas les mêmes canaux, sauf si tu veux qu'ils fassent toujours la même chose.

Quand 512 canaux ne suffisent plus, prends un deuxième univers.

## Art-Net ou sACN

Ce sont deux façons de transporter le DMX par le réseau. Prends celle que ton boîtier comprend. S'il comprend les deux, l'Art-Net vers son adresse est le plus simple à dépanner.

| | Art-Net | sACN |
|---|---|---|
| Premier univers | 0 | 1 |
| Adresse du boîtier | À écrire : celle d'un seul boîtier. | Facultative : vide, BBFx envoie au groupe de l'univers, par toutes les cartes réseau du PC. |
| **Priorité** | Non. | Oui : la plus haute gagne. D'habitude, 100. |

Le piège classique est le premier numéro. Dans BBFx, les univers du projet se comptent à partir de 1. Beaucoup de boîtiers Art-Net comptent à partir de 0. L'univers 1 du projet part donc vers l'univers 0 du boîtier : BBFx le propose d'office. Si ton boîtier affiche 1, écris 1 dans **Univers joué**.

Certains boîtiers Art-Net affichent trois nombres : `Net`, `Subnet` et `Universe`. Le numéro à écrire est alors `Net` × 256 + `Subnet` × 16 + `Universe`. Par exemple, 0, 1 et 2 donnent 18.

## Choisir le boîtier

1. Ouvre **Connecter > Lumières** (Ctrl+Maj+D), onglet **Boîtiers**.
2. S'il manque un boîtier, une phrase le dit : clique sur **Choisir son boîtier**. Sinon, clique sur **Ajouter un boîtier**.
3. Clique sur **Chercher les boîtiers**. BBFx demande au réseau quels boîtiers Art-Net sont là. Rien ne s'allume.
4. Dans la liste **Trouvés sur le réseau**, clique sur **Prendre** à côté du tien. Son adresse se remplit.
5. Vérifie **Univers joué**.

S'il n'apparaît pas, écris son adresse à la main dans **Adresse**. Elle est sur son écran ou dans sa notice. Un boîtier sACN ne répond pas à cette recherche : choisis **sACN** dans **Protocole**, et laisse l'adresse vide. Le pare-feu du PC peut aussi retenir les réponses.

![Un univers part vers son boîtier.](../images/dmx_boitiers.webp)
*Un univers part vers son boîtier.*

- **Univers** est celui du projet, **Univers joué** celui du boîtier.
- Dans **Nom**, écris ce que porte cet univers : « Pont face », « Sol ».
- **Ajouter plusieurs univers** remplit la liste d'un coup, pour un boîtier à plusieurs sorties.
- **Synchro** fait changer tous les univers du boîtier au même instant. Laisse décoché si les appareils se figent.
- La case devant la ligne coupe un boîtier sans l'oublier.

Ces réglages restent sur ce PC, pas dans le projet : chaque salle a son réseau. Le projet garde les adresses des appareils, le nom de chaque univers et, une fois son boîtier choisi, son protocole et son numéro. Il ne garde jamais l'adresse réseau du boîtier.

## Envoyer aux appareils

Rien ne part sans ton accord.

1. Clique sur **Envoyer aux appareils**, en haut du panneau.
2. La première fois, BBFx demande **Envoyer aux vrais appareils ?** et montre où part chaque univers.
3. Vérifie que personne n'est près d'une lyre, ne regarde dans un faisceau ou ne travaille sur les câbles.
4. Clique sur **Envoyer aux appareils**. **Pas maintenant** ou Échap annule.

![La question posée avant le premier envoi.](../images/dmx_question.webp)
*La question posée avant le premier envoi.*

BBFx retient ton accord pour ce projet, sur ce PC. Il le redemande si le projet a été changé ailleurs.

Quand l'envoi s'arrête :

- **Couper l'envoi** éteint les appareils, puis plus rien ne part.
- À l'ouverture d'un projet, l'envoi est toujours coupé, même avec un accord déjà donné. Il attend ton clic.
- À la fermeture de BBFx, les appareils s'éteignent. S'il plante, il tente encore d'envoyer le noir.
- Pendant un export, rien ne part, pas même le noir : la vidéo ne fait pas bouger la salle. Le boîtier garde alors la dernière lumière reçue, ou l'éteint, selon son réglage.

> Si le PC s'éteint d'un coup ou si le câble se débranche, personne n'envoie le noir. C'est alors le boîtier ou l'appareil qui décide : garder la dernière valeur, ou s'éteindre. Regarde ce réglage dans leur menu avant le spectacle.

## Quand rien ne s'allume

Lis d'abord la phrase à côté du bouton **Envoyer aux appareils** : elle dit ce qui retient l'envoi. Vérifie ensuite dans cet ordre, du PC vers la lampe.

| Ce que tu vois | Cause probable |
|---|---|
| Le témoin dit **Envoi coupé**. | Clique sur **Envoyer aux appareils**. |
| Il dit **Noir**. | Relâche **Noir** (Ctrl+Maj+B). |
| **Général** est à 0, ou l'appareil est éteint à l'image. | Règle-le : un appareil sombre à l'image est sombre en vrai. |
| **État** dit **à l'arrêt**. | La ligne est décochée, l'adresse manque, ou l'envoi est coupé. |
| **État** dit **erreur**. | L'adresse n'est pas la bonne, elle vise tout le réseau, ou le câble est débranché. Laisse la souris dessus pour lire la cause. |
| **État** dit **autre réseau**. | Le PC et le boîtier n'ont pas des adresses du même réseau. Celles du PC sont écrites en haut de l'onglet. |
| **État** dit **en double**. | Deux lignes partent au même endroit. Change **Univers joué**. |
| **État** affiche un nombre, mais rien ne s'allume. | Voir la suite. |

Le nombre affiché est celui des envois par seconde : jusqu'à 40 quand la lumière change, un ou deux quand rien ne change. BBFx envoie donc bien. Regarde alors :

1. L'adresse du PC. Il doit être sur le même réseau que le boîtier. Pour un boîtier en 192.168.1.20, le PC a une adresse qui commence par 192.168.1, avec le masque 255.255.255.0. Pour un boîtier en 2.x.x.x, elle commence par 2, avec le masque 255.0.0.0.
2. Le numéro d'univers. Essaie **Univers joué** plus ou moins 1.
3. Le voyant du boîtier. Beaucoup ont une lumière qui clignote quand ils reçoivent.
4. L'adresse et le mode de l'appareil. Clique sur **Repérer** : BBFx l'allume à fond. Si un autre appareil s'allume, c'est l'adresse. Si les couleurs sont mauvaises, c'est le mode.
5. Le câble. Essaie un seul appareil, avec un câble court.

Un gradateur à moitié n'envoie pas toujours 128. Pour la plupart des appareils, BBFx envoie environ 55 : la moitié a alors l'air d'une moitié à l'œil. Ce n'est pas un défaut. Si le menu de l'appareil propose une courbe de gradateur, choisis donc la linéaire : deux courbes l'une sur l'autre écrasent les lumières basses. Les panneaux [ELIDY](panneaux-elidy.md) font exception : leur alimentation a sa courbe, et BBFx leur envoie 128.

## Recevoir d'une console de lumière

Une console peut conduire BBFx, en Art-Net ou en sACN.

1. Dans l'onglet **Boîtiers**, coche **Écouter ce qui arrive**. Windows peut demander d'ouvrir le réseau : accepte sur un réseau privé.
2. En Art-Net, règle la console pour envoyer vers l'adresse de ce PC, écrite en haut de l'onglet. En sACN, il n'y a pas d'adresse à donner. La console apparaît dans la liste, avec son univers.
3. Clique sur sa ligne : ses valeurs s'affichent dans **Canaux DMX**.

![Deux consoles arrivent : l'une en Art-Net, l'autre en sACN.](../images/dmx_ecouter.webp)
*Deux consoles arrivent : l'une en Art-Net, l'autre en sACN.*

Si une phrase dit qu'un autre programme écoute déjà l'Art-Net, une console de ce même PC doit envoyer à 127.0.0.2.

### Conduire les appareils de BBFx

Dans l'onglet **Appareils**, clic droit sur le groupe, **Suivre la console**. Dans l'Inspecteur, c'est le réglage **Commandé par**, sur **Le réseau**. Les lyres de l'image suivent alors la console, avec l'univers et le canal de la liste, et le mot **console** s'affiche après leurs adresses. Tu programmes ta console devant ton décor 3D, sans salle.

BBFx écoute l'univers que donne la ligne de **Boîtiers** : son **Protocole** et son **Univers joué**, même si la ligne est décochée. Sans ligne, l'univers 1 du projet écoute l'univers 0 en Art-Net et l'univers 1 en sACN. Dans l'Inspecteur, **Signal** dit **Reçu**, ou nomme l'univers où rien n'arrive.

- Donne à la console un univers à elle. BBFx n'envoie plus rien sur un univers dont tous les appareils suivent la console. Dans un univers partagé, les deux envoient, et les vrais moteurs hésitent.
- Les motifs et les états lumineux ne changent plus ces appareils. À l'image, **Général** et **Noir** les baissent encore. En vrai, c'est la console qui décide.
- Quand la console se tait, ils s'éteignent à l'image, sans bouger : après 2,5 secondes en sACN, 10 secondes en Art-Net.
- Deux consoles sur le même univers : en sACN, la plus haute priorité gagne. À priorité égale, et en Art-Net, la plus haute valeur gagne, canal par canal.

### Conduire n'importe quel réglage

Un nœud [Entrée DMX](../reference/noeuds-lumiere.md#entrée-dmx-dmxinputnode) donne des canaux de 0 à 1, à relier où tu veux.

1. Choisis le **Protocole**.
2. Écris l'**Univers** comme la console le compte. En Art-Net, son premier est souvent 0.
3. Règle **Premier canal** et le nombre de canaux.
4. Relie **Canal 1** à une entrée : la taille d'un objet, l'intensité d'un effet…

### Garder le show de la console

Avec **Écouter ce qui arrive** coché, **Enregistrer** garde tout ce que la console envoie. **Arrêter** finit. **Le jouer ici** ajoute un nœud **Enregistrement DMX**, qui rejoue le show sans la console, dans la scène ou dans une vidéo exportée. De lui-même, il n'envoie rien aux vrais appareils.

Les fichiers sont dans `Documents\BBFx\recordings`.

## Essayer sans matériel

- Sans rien installer : l'onglet **Canaux DMX** montre ce qui partirait, même l'envoi coupé. L'image montre ce que feraient les appareils.
- Avec un autre programme du même PC qui affiche l'Art-Net : écris `127.0.0.1` dans **Adresse**. Rien ne sort alors de l'ordinateur.
- Pour être sûr que rien ne parte, lance BBFx avec la variable d'environnement `BBFX_DMX=off`. Avec `BBFX_DMX=local`, il n'envoie qu'à ce PC.

## Envoyer un canal à la main

Certains appareils n'ont pas de fiche : une machine à fumée, un moteur, un gradateur. Prends un nœud [Sortie DMX](../reference/noeuds-lumiere.md#sortie-dmx-dmxoutputnode).

1. Règle l'**Univers** du projet, le **Premier canal** et le nombre de canaux.
2. Relie des valeurs à **Canal 1**, **Canal 2**… De 0 à 1, elles deviennent 0 à 255.
3. Pour une machine à fumée ou un moteur, règle **Au noir** sur **Garde sa valeur**. Pour de la lumière, laisse **S'éteint**.

Il passe par le même panneau que les appareils : même boîtier, même accord, même **Noir**.

## Un mur de LED

Un nœud [Vidéo vers LED (Art-Net)](../reference/noeuds-envois.md#vidéo-vers-led-art-net-artnetvideomappernode) envoie une image sur des LED nues :

1. Relie une image à **Texture source** : une vidéo, un texte, un fluide, un bruit, la caméra.
2. Règle le nombre de LED en largeur et en hauteur.
3. Choisis le sens du câblage (**Câblage des LED**) et l'ordre des couleurs (**Ordre des couleurs**).
4. Laisse l'adresse vide : le mur part alors avec les univers du projet, là où l'onglet **Boîtiers** le dit.

Un univers porte 170 LED en **RGB** ou **BGR**, 128 en **RGBW**. S'il en faut plus, les univers suivants sont pris tout seuls.

Pour des panneaux qui ont une fiche, prends plutôt un nœud [Image en lumière](../reference/noeuds-lumiere.md#image-en-lumière-picturelightsnode) : l'image se voit aussi sur les appareils en 3D. C'est ce que montre la page [Les panneaux ELIDY](panneaux-elidy.md).

## Les projets d'avant

Les nœuds **Sortie Art-Net** et **Entrée Art-Net** marchent toujours. Un projet d'avant la 3.9 s'ouvre comme avant, à une différence près : il n'envoie plus tout seul. Il attend ton accord et ton clic, comme les autres.

- Une **Sortie Art-Net** qui a son adresse envoie directement à ce boîtier, dont l'univers se compte à partir de 0.
- Sans adresse, elle écrit dans l'univers du projet, compté à partir de 1.

Pour un nouveau projet, prends **Sortie DMX** et **Entrée DMX**.
