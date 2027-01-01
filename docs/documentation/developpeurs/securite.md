# La sécurité

Un plugin et un projet reçu peuvent contenir du code écrit par quelqu'un d'autre. Un projet peut aussi commander de vrais appareils de lumière. BBFx ne leur fait pas confiance.

## Le code Lua d'un projet

BBFx garde l'empreinte (SHA-256) de chaque code qu'il connaît : celui qui est livré, et celui que tu as écrit ou accepté. À l'ouverture d'un projet, un code inconnu reste arrêté jusqu'à ton accord : voir [un projet reçu de quelqu'un d'autre](../guide/projets.md#un-projet-reçu-de-quelquun-dautre).

Un code accepté a tous les pouvoirs : il n'est pas dans l'espace fermé des plugins.

## Les vrais appareils

Une lyre qui bouge peut blesser, et des éclats rapides peuvent provoquer une crise d'épilepsie. BBFx n'envoie donc rien sans toi.

- À l'ouverture d'un projet, l'envoi est toujours coupé.
- **Envoyer aux appareils**, dans le panneau **Lumières**, montre d'abord les boîtiers concernés et demande ton accord.
- Ton accord vaut pour ce projet, sur ce PC. BBFx garde l'empreinte (SHA-256) de son fichier dans `settings.json`, jamais dans le projet. La fois suivante, il ne repose pas la question, mais l'envoi attend toujours ton clic.
- L'adresse des boîtiers reste sur ce PC. Un projet reçu ne sait pas où sont tes appareils. Seuls les nœuds Art-Net d'avant la 3.9.0 nomment leur boîtier : la question les montre aussi.
- Aucun plugin et aucun outil de l'assistant ne peut ouvrir l'envoi. `bbfx.artnet.send` rend faux, et la raison, tant qu'il est coupé.
- Un code Lua que tu as accepté a tous les pouvoirs, celui-là compris. Lis-le avant.
- Le noir part quand tu coupes l'envoi, quand tu changes de projet et quand tu fermes BBFx. BBFx l'envoie aussi s'il s'arrête brutalement.
- Rien ne part pendant un export.
- Quand plusieurs PC jouent le même show, seul celui qui le mène envoie.

La limite d'éclats est de 4 par seconde. Elle s'applique à toute la lumière, à l'image comme aux appareils. Un projet reçu qui en demande plus reste à 4, tant qu'il n'a pas ton accord.

`bbfx.exe`, le moteur seul, n'a pas de fenêtre pour poser la question. Il n'envoie rien, sauf si tu ajoutes `--dmx` à sa ligne de commande.

> Ces protections sont essayées avec des boîtiers simulés, sur ce PC. L'envoi n'a pas encore été essayé sur du vrai matériel. Garde sous la main la coupure du courant des lyres.

Art-Net et sACN n'ont pas de mot de passe : toute machine du réseau peut envoyer des canaux, à BBFx comme à tes boîtiers. BBFx écoute seulement quand un nœud ou le panneau **Lumières** attend quelque chose, et ferme le port dix secondes après. Mets les appareils sur un réseau à part, sans public ni Internet.

Pour un essai, `BBFX_DMX=off` coupe tout, et `BBFX_DMX=local` garde les paquets sur ce PC.

## Une fiche d'appareil reçue

Une fiche `.gdtf` ou une installation `.mvr` est une archive venue d'ailleurs. BBFx la lit en mémoire et n'exécute rien.

- Les noms des fichiers de l'archive ne servent jamais de chemin. Une fiche se range sous sa marque et son modèle, en minuscules, chiffres, points et tirets.
- Une pièce du corps est un nom de fichier. Un chemin est refusé.
- Le XML ne peut ouvrir aucun autre fichier.
- Les tailles sont bornées, comptées sur ce qui sort vraiment de l'archive : 512 Mo et 20 000 fichiers pour l'archive, 32 Mo par texte, 64 Mo de modèles 3D par appareil, 400 000 points par corps.
- Une fiche illisible est refusée, avec l'endroit de la faute. Dans un projet, une lampe simple la remplace.

Un enregistrement `.bbfx-dmx` porte une somme de contrôle : un fichier abîmé est refusé.

## Ce qu'un plugin ne peut pas faire

Un plugin travaille dans un espace fermé. Il ne peut pas :

- lire hors de son dossier, du contenu de BBFx et de `Documents\BBFx` ;
- écrire hors de son dossier, ni dans son `manifest.json`, qui dit ses droits ;
- lancer un autre programme ;
- utiliser un outil qu'il n'a pas demandé ;
- toucher aux nœuds, au graphe ou aux fonctions de BBFx et des autres plugins.

BBFx lui donne une liste écrite de fonctions. Tout ce qui n'y est pas n'existe pas pour lui.

Un plugin qui essaie de sortir de son espace est arrêté : il passe à l'état **En erreur**, et l'erreur s'affiche dans **Plugins > Erreurs**.

## Les droits

Le plugin déclare ce dont il a besoin dans `permissions`. BBFx te montre cette liste et attend ton accord avant d'installer, que le plugin vienne d'un `.zip` ou de la fenêtre Plugins en ligne.

| Droit | Donne |
|---|---|
| `audio` | Le morceau du projet : le jouer, savoir où il en est, lire ses temps et ses coups. |
| `midi` | Le MIDI. |
| `osc` | L'OSC. |
| `artnet` | Le DMX en Art-Net. Il n'envoie que si tu as ouvert [l'envoi aux appareils](#les-vrais-appareils). |
| `texture-share` | Le partage d'image avec un autre logiciel, qui n'est pas inclus dans BBFx. |
| `network` | Internet. |
| `fs` | Lire et écrire dans son propre dossier. |
| `ui` | Ouvrir un panneau. |
| `gamepad` | Les manettes. |
| `models` | Importer des objets 3D. |
| `scene` | Changer la scène, la partition et les sorties. |

Sans rien demander, un plugin peut calculer, dessiner, suivre le tempo, lire les images et les vidéos des dossiers permis, et tenir ses propres nœuds. Pour le reste, sans le droit, l'outil n'existe pas pour lui.

Aucun droit ne donne le pupitre de lumière (`bbfx.light`) ni la bibliothèque des appareils (`bbfx.fixtures`).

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

Le port 33195 laisse un outil du **même ordinateur** commander BBFx. Il se coupe dans **Fichier > Réglages...**, **Port de commandes local (33195)**.

## L'assistant

- Claude Code et Codex sont lancés sans leurs propres outils : pas de fichier, pas de commande, pas d'Internet. BBFx refuse une version qui ne permet pas de les couper.
- Les clés d'API présentes sur l'ordinateur ne leur sont pas transmises : c'est ton abonnement qui répond, jamais une clé facturée à ton insu.
- Aucun outil n'exécute du Lua reçu sans ton accord, n'efface un fichier, n'installe un plugin ou ne touche aux clés.
- Aucun outil n'envoie aux vrais appareils, ne choisit un boîtier et ne lève la limite d'éclats. Il ne voit pas l'adresse des boîtiers. Mais si tu as ouvert l'envoi, les appareils suivent ce qu'il change.
- Un texte venu d'un projet, d'un plugin ou d'un fichier est donné au modèle comme une donnée, jamais comme un ordre. Et ce qui ne s'annule pas te demande toujours ton accord : c'est BBFx qui écrit la carte.
- La liaison locale ne répond qu'à cet ordinateur, avec une clé tirée au hasard à chaque ouverture. Elle est fermée tant que l'assistant et les autres programmes d'IA sont éteints.
- La clé d'API d'un service est chiffrée par le système, et n'apparaît jamais dans le journal.

## Un autre ordinateur

Par défaut, aucun autre ordinateur ne peut commander BBFx. Pour l'autoriser, il faut choisir un mot de passe dans [le panneau du réseau](../guide/plusieurs-pc.md). Ce mot de passe n'est jamais envoyé, chaque ordre est signé, et cinq essais ratés bloquent l'adresse pendant une minute.
