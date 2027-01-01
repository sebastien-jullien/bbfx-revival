# Installer et lancer BBFx

Cette page parle de Windows. Pour Debian, Ubuntu et les autres : [BBFx sous Linux](linux.md).

## Ce qu'il faut

- Windows 10 ou 11, en 64 bits.
- Une carte graphique avec OpenGL 3.3, et son pilote à jour.
- Rien d'autre : BBFx apporte ses propres bibliothèques.

## Avec l'archive ZIP

1. Décompresse l'archive dans un dossier à toi, par exemple `D:\BBFx`.
2. Garde le dossier entier : `lua`, `resources`, `data` et les fichiers `.dll` doivent rester à côté de `bbfx-studio.exe`.
3. Double-clique sur `bbfx-studio.exe`. Une fenêtre de texte noire s'ouvre aussi : laisse-la ouverte, la fermer arrête BBFx.

Windows peut afficher une fenêtre bleue, « Windows a protégé… » : BBFx n'est pas signé, Windows ne le connaît pas encore. Si l'archive vient bien de la page du projet, clique sur **Informations complémentaires**, puis sur **Exécuter quand même**.

L'archive ne modifie rien dans Windows. Pour ouvrir ensuite un projet d'un double-clic dans l'Explorateur : **Fichier > Réglages...**, puis **Les ouvrir avec ce BBFx**.

## Avec l'installateur

Si on t'a donné un installateur, il fait la même chose et ajoute l'ouverture des fichiers `.bbfx-project` et des liens `bbfx://`. Il demande les droits d'administrateur. **BBFx Studio** apparaît ensuite dans le menu Démarrer. Le désinstaller retire le programme et ces associations, pas tes projets ni tes réglages.

## Depuis le dépôt de développement

Dans PowerShell, à la racine du dépôt, le dossier `bbfx-revival` :

```powershell
.\bbfx-studio
```

La version de travail (Debug) démarre. Pour la version rapide, celle des concerts :

```powershell
.\bbfx-studio -Release
```

Si le programme n'est pas encore compilé, ajoute `--build`. Voir [compiler](../developpeurs/compiler.md).

## Le premier lancement

BBFx prépare d'abord la carte graphique, avec une barre. Cela prend de quelques secondes à deux minutes selon le PC, une seule fois : il ne recommence qu'après une nouvelle version de BBFx ou du pilote de la carte.

La [galerie](galerie.md) s'ouvre ensuite. Clique sur un show pour le regarder, ou sur **Aller au plan de travail** pour l'espace de travail.

![L'espace de travail, derrière la galerie.](../images/interface_origine.webp)
*L'espace de travail, derrière la galerie.*

Si le projet précédent n'avait pas été enregistré avant un arrêt brutal, une fenêtre **Récupérer le travail** propose de le reprendre. Voir [les projets](../guide/projets.md).

## Où BBFx range tes fichiers

Rien n'est écrit dans le dossier du programme.

| Dossier | Ce qu'il contient |
|---|---|
| `Documents\BBFx\projects` | tes projets : BBFx propose ce dossier au premier enregistrement |
| `Documents\BBFx\presets` | tes presets |
| `Documents\BBFx\scenes` | tes scènes |
| `Documents\BBFx\videos` | tes vidéos, une fois converties |
| `Documents\BBFx\sets` | tes listes de concert |
| `Documents\BBFx\mappings` | tes liaisons MIDI |
| `Documents\BBFx\exports` | les vidéos et les images exportées |
| `Documents\BBFx\recordings` | tes [prises](../guide/prises.md) |
| `Documents\BBFx\screenshots` | les captures |
| `Documents\BBFx\plugins` | les plugins ajoutés |
| `Documents\BBFx\autosave` | la copie de secours d'un projet jamais enregistré |
| `%APPDATA%\BBFx` | les réglages, la disposition des panneaux, le journal `bbfx.log` et, dans `crashes`, l'état du programme après un arrêt brutal |

La liste complète est dans [les réglages et les fichiers](../reference/reglages-fichiers.md).

## Et ensuite

- [Ton premier show](premier-show.md), en vingt minutes.
- [Ton premier visuel](premier-visuel.md), pour comprendre les nœuds.
