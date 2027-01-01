# Un show sur plusieurs ordinateurs

Jusqu'à cinq ordinateurs peuvent jouer le même show : un par projecteur, par exemple. Un seul conduit, les autres suivent. Chacun calcule sa propre image, donc aucune vidéo ne passe par le réseau.

Tout se règle dans **Projection > Réseau**, ou **Ctrl+Maj+N**.

## Relier les ordinateurs

Installe la même version de BBFx partout, sur le même réseau, et ouvre le même projet sur chacun.

1. Sur le premier, écris un nom dans **Nom de ce PC**, puis clique sur **Mener le show**. Un code s'affiche.
2. Sur les autres, le show apparaît sous **Ou suivre un autre PC :**. Écris le code dans **Code**, puis clique sur **Suivre**.

![Le panneau Réseau, sur l'ordinateur qui conduit.](../images/p_network.webp)
*Le panneau Réseau, sur l'ordinateur qui conduit.*

Si rien n'apparaît, écris l'adresse du premier ordinateur dans **Adresse**, puis clique sur **Suivre cette adresse**. La première fois, Windows peut demander d'autoriser BBFx sur le réseau privé : accepte. Sous Linux, si un pare-feu est actif, ouvre les ports 33198 (TCP) et 33196 (UDP) sur l'ordinateur qui conduit.

Un ordinateur déjà relié revient ensuite sans code. **Les oublier** annule cette confiance. Un ordinateur renommé, ou dont les réglages viennent d'un autre, redonne le code une fois.

## Ce qui est partagé

Les autres suivent le tempo, la position, la section, la scène, les accords et **PANIC**. Sous **Faders qu'ils reçoivent aussi :**, choisis les curseurs qu'ils reçoivent aussi.

**Arrêter de mener** et **Arrêter de suivre** séparent les ordinateurs.

> Si le réseau tombe, le show continue sur chaque ordinateur, au même tempo. Il se resynchronise tout seul quand le réseau revient.

## Commander BBFx depuis un autre programme

Un autre ordinateur peut envoyer des commandes : lancer une scène, bouger un réglage. C'est éteint d'office.

1. Écris un mot de passe, de huit caractères au moins, et valide avec **Fixer le mot de passe**.
2. Coche **Accepter les commandes d'autres PC (port 33195)**.

Ces commandes jouent et règlent le show. Elles ne peuvent ni ouvrir un fichier, ni lancer un programme.

> **Accès complet** enlève cette limite : qui a le mot de passe peut alors lire, changer et effacer des fichiers de ton ordinateur, et lancer des programmes. Laisse-le éteint, sauf sur un réseau dont tu connais chaque appareil.

## Suivre une horloge MIDI

Pour suivre une boîte à rythmes, une table de mixage ou un autre logiciel, choisis **Horloge MIDI** à la place de **Tempo du projet** dans la [timeline](timeline.md). Le tempo, le départ et l'arrêt viennent alors de l'appareil.
