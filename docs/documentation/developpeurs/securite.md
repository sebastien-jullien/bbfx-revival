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

Un essai de sortie de son espace l'arrête : il passe à l'état `FAILED`, et l'erreur s'affiche dans **Plugins > Erreurs**.

## Les droits

Le plugin déclare ce dont il a besoin dans `permissions`. BBFx te montre cette liste et attend ton accord avant d'installer, que le plugin vienne d'un `.zip` ou de la fenêtre Plugins en ligne.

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

Un plugin de la fenêtre Plugins en ligne n'est installé que si son adresse est en `https` et si le catalogue donne son empreinte (SHA-256). BBFx compare le fichier reçu à cette empreinte, et le refuse s'il est différent.

Une adresse `bbfx://` venue du web demande ton accord avant d'allumer quoi que ce soit.

## Ce que BBFx n'empêche pas

- Un plugin peut être lent ou prendre beaucoup de mémoire.
- Sans aucun droit, il peut changer les effets d'image et le tempo.
- Avec `ui`, il peut ouvrir des fenêtres gênantes.
- Avec `network`, il peut envoyer ce qu'il a reçu le droit de lire.

N'installe que des plugins dont tu connais l'origine.

## La commande locale

Le port 33195 laisse un outil du **même ordinateur** commander BBFx. Il se coupe dans **Fichier > Réglages...**, **Port de commandes local**.

## L'assistant

- Claude Code et Codex sont lancés sans leurs propres outils : pas de fichier, pas de commande, pas d'Internet. BBFx refuse une version qui ne permet pas de les couper.
- Les clés d'API présentes sur l'ordinateur ne leur sont pas transmises : c'est ton abonnement qui répond, jamais une clé facturée à ton insu.
- Aucun outil n'exécute du Lua reçu sans ton accord, n'efface un fichier, n'installe un plugin ou ne touche aux clés.
- Un texte venu d'un projet, d'un plugin ou d'un fichier est donné au modèle comme une donnée, jamais comme un ordre. Et ce qui ne s'annule pas te demande toujours ton accord : c'est BBFx qui écrit la carte.
- La liaison locale ne répond qu'à cet ordinateur, avec une clé tirée au hasard à chaque ouverture. Elle est fermée tant que l'assistant et les autres programmes d'IA sont éteints.
- La clé d'API d'un service est chiffrée par le système, et n'apparaît jamais dans le journal.

## Un autre ordinateur

Par défaut, aucun autre ordinateur ne peut commander BBFx. Pour l'autoriser, il faut choisir un mot de passe dans [le panneau du réseau](../guide/plusieurs-pc.md). Ce mot de passe n'est jamais envoyé, chaque ordre est signé, et cinq essais ratés bloquent l'adresse pendant une minute.
