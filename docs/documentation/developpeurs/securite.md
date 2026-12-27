# La sécurité

Un plugin et un projet reçu peuvent contenir du code écrit par quelqu'un d'autre. BBFx ne leur fait pas confiance.

## Le code Lua d'un projet

BBFx garde l'empreinte (SHA-256) de chaque code qu'il connaît : celui qui est livré, et celui que tu as écrit ou accepté. À l'ouverture d'un projet, un code inconnu reste arrêté jusqu'à ton accord : voir [un projet reçu de quelqu'un d'autre](../guide/projets.md#un-projet-reçu-de-quelquun-dautre).

Un code accepté a tous les pouvoirs : il n'est pas dans l'espace fermé des plugins.

## Ce qu'un plugin ne peut pas faire

Un plugin travaille dans un espace fermé. Il ne peut pas :

- lire hors de son dossier, du contenu de BBFx et de `Documents\BBFx` ;
- écrire hors de son dossier ;
- lancer un autre programme ;
- utiliser un outil qu'il n'a pas demandé ;
- toucher aux nœuds, au graphe ou aux fonctions de BBFx et des autres plugins.

BBFx lui donne une liste écrite de fonctions. Tout ce qui n'y est pas n'existe pas pour lui.

Un essai de sortie de son espace l'arrête : il passe à l'état `FAILED`, et l'erreur s'affiche dans **Plugins > Errors**.

## Les droits

Le plugin déclare ce dont il a besoin dans `permissions`. BBFx te montre cette liste et attend ton accord avant d'installer, que le plugin vienne d'un `.zip` ou du Community Browser.

| Droit | Donne |
|---|---|
| `audio` | Le morceau du projet : le jouer, savoir où il en est, lire ses temps et ses coups. |
| `midi` | Le MIDI. |
| `osc` | L'OSC. |
| `artnet` | Le DMX. |
| `texture-share` | Le partage d'image avec un autre logiciel, qui n'est pas inclus dans BBFx. |
| `network` | Internet. |
| `fs` | Lire et écrire dans son propre dossier. |
| `ui` | Ouvrir un panneau. |
| `gamepad` | Les manettes. |
| `models` | Importer des objets 3D. |
| `scene` | Changer la scène, la partition et les sorties. |

Sans rien demander, un plugin peut calculer, dessiner, suivre le tempo, lire les images et les vidéos des dossiers permis, et tenir ses propres nœuds. Pour le reste, sans le droit, l'outil n'existe pas pour lui.

## Ce que Lua garde

| Bibliothèque | Dans un plugin |
|---|---|
| `math`, `table`, `coroutine`, `utf8` | Entières, en copie. |
| `string` | Sans `string.dump`. |
| `os` | Seulement `clock`, `time`, `date` et `difftime`. |
| `io`, `package`, `debug` | Absentes. |

## Les téléchargements

Un plugin du Community Browser n'est installé que si son adresse est en `https` et si le catalogue donne son empreinte (SHA-256). BBFx compare le fichier reçu à cette empreinte, et le refuse s'il est différent.

Une adresse `bbfx://` venue du web demande ton accord avant d'allumer quoi que ce soit.

## Ce que BBFx n'empêche pas

- Un plugin peut être lent ou prendre beaucoup de mémoire.
- Sans aucun droit, il peut changer les effets d'image et le tempo.
- Avec `ui`, il peut ouvrir des fenêtres gênantes.
- Avec `network`, il peut envoyer ce qu'il a reçu le droit de lire.

N'installe que des plugins dont tu connais l'origine.

## La commande locale

Le port 33195 laisse un outil du **même ordinateur** commander BBFx. Il se coupe dans **File > Settings...**, **Local command port**.

## Un autre ordinateur

Par défaut, aucun autre ordinateur ne peut commander BBFx. Pour l'autoriser, il faut choisir un mot de passe dans [le panneau du réseau](../guide/plusieurs-pc.md). Ce mot de passe n'est jamais envoyé, chaque ordre est signé, et cinq essais ratés bloquent l'adresse pendant une minute.
