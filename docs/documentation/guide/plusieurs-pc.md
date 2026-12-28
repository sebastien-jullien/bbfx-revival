# Un show sur plusieurs ordinateurs

Jusqu'à cinq ordinateurs peuvent jouer le même show : un par projecteur, par exemple. Un seul conduit, les autres suivent. Chacun calcule sa propre image, donc aucune vidéo ne passe par le réseau.

Tout se règle dans **Stage > Network**, ou **Ctrl+Shift+N**.

## Relier les ordinateurs

Installe la même version de BBFx partout, sur le même réseau, et ouvre le même projet sur chacun.

1. Sur le premier, écris un nom dans **Name of this PC**, puis clique sur **Lead the show**. Un code s'affiche.
2. Sur les autres, le show apparaît sous **Or follow another PC:**. Écris le code dans **Code**, puis clique sur **Follow**.

![Le panneau Network, sur l'ordinateur qui conduit.](../images/p_network.webp)
*Le panneau Network, sur l'ordinateur qui conduit.*

Si rien n'apparaît, écris l'adresse du premier ordinateur dans **Address**, puis clique sur **Follow this address**. La première fois, Windows peut demander d'autoriser BBFx sur le réseau privé : accepte. Sous Linux, si un pare-feu est actif, ouvre les ports 33198 (TCP) et 33196 (UDP) sur l'ordinateur qui conduit.

Un ordinateur déjà relié revient ensuite sans code. **Forget them** annule cette confiance.

## Ce qui est partagé

Les autres suivent le tempo, la position, la section, la scène, les accords et **PANIC**. Sous **Faders they also receive:**, choisis les curseurs qu'ils reçoivent aussi.

**Stop leading** et **Stop following** séparent les ordinateurs.

> Si le réseau tombe, le show continue sur chaque ordinateur, au même tempo. Il se resynchronise tout seul quand le réseau revient.

## Commander BBFx depuis un autre programme

Un autre ordinateur peut envoyer des commandes : lancer une scène, bouger un réglage. C'est éteint d'office.

1. Écris un mot de passe, de huit caractères au moins, et valide avec **Set the password**.
2. Coche **Let other PCs send commands (port 33195)**.

Ces commandes jouent et règlent le show. Elles ne peuvent ni ouvrir un fichier, ni lancer un programme.

> **Full access** enlève cette limite : qui a le mot de passe peut alors lire, changer et effacer des fichiers de ton ordinateur, et lancer des programmes. Laisse-le éteint, sauf sur un réseau dont tu connais chaque appareil.

## Suivre une horloge MIDI

Pour suivre une boîte à rythmes, une table de mixage ou un autre logiciel, choisis **MIDI clock** à la place de **Own tempo** dans la [timeline](timeline.md). Le tempo, le départ et l'arrêt viennent alors de l'appareil.
