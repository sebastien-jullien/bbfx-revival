# Les plugins

Un plugin ajoute des nœuds, des presets, des shaders ou des panneaux à BBFx.

## Gérer ses plugins

**Plugins > Manage...** (Ctrl+Shift+X) liste les plugins installés.

![Le Plugin Manager.](../images/p_plugin_manager.webp)
*Le Plugin Manager.*

Une case allume ou éteint chaque plugin. Le mot devant son nom dit son état :

| Mot | État |
|---|---|
| **VALIDATED**, **DISABLED** | Éteint. |
| **ENABLED** | Allumé. |
| **FAILED** | Une erreur l'a arrêté. Survole **[error]** pour la lire, et coche la case pour réessayer. |

**...**, à droite, ouvre son dossier (**Open folder**), le relit après une modification (**Reload**) ou le retire (**Uninstall...**, qui efface son dossier).

Sous un plugin, **Needs:** nomme ceux dont il a besoin. L'allumer les allume aussi ; en éteindre un éteint ceux qui en dépendent. S'il en manque un, le plugin ne démarre pas et dit lequel.

Trois exemples sont livrés, éteints au départ. Ils ne se retirent pas, et **Enable all** ne les allume pas : coche leur case. **Disable all** éteint tout.

| Plugin | Apporte |
|---|---|
| **L-System Tree** | Un arbre dont tu règles les branches. |
| **Plasma Wave** | Une vague qui suit le tempo, et un shader de plasma. |
| **SDF Raymarcher** | Deux boules qui se fondent, un cube ou un anneau. |

Allumé, un plugin range ses presets dans le groupe **Plugins** du panneau **Presets**, et ses nœuds dans **Community**, au clic droit dans le vide du Node Editor.

## Installer

- Fais glisser le fichier `.zip` du plugin sur la fenêtre de BBFx.
- Ou ouvre **Plugins > Community Browser...** (Ctrl+Shift+C) : la liste en ligne, avec une recherche, un tri et des filtres à gauche. Choisis un plugin, puis clique sur **Install**.

Un plugin installé reste éteint : allume-le dans **Plugins > Manage...**.

![Le Community Browser, sans connexion.](../images/p_community_browser.webp)
*Le Community Browser, sans connexion.*

BBFx montre d'abord ce que le plugin demande : **Install** accepte. Un plugin du catalogue est aussi comparé à son empreinte, et refusé s'il ne correspond pas.

Pour mettre un plugin à jour, retire d'abord l'ancien (**Uninstall...**) : BBFx refuse d'installer par-dessus.

## Les droits d'un plugin

Un plugin travaille dans un espace fermé. Sans rien demander, il peut calculer, dessiner et tenir ses propres nœuds. Pour Internet, le MIDI ou les fichiers, il doit le demander.

BBFx montre toujours ces demandes avant d'installer, d'où que vienne le plugin. Lis-les : un effet d'image n'a pas besoin d'Internet.

Les fichiers qu'il lit restent dans son dossier, dans le contenu de BBFx et dans `Documents\BBFx`. Le détail est dans [la sécurité](../developpeurs/securite.md). N'installe que des plugins dont tu connais l'origine.

## En cas de souci

**Plugins > Errors** (Ctrl+Shift+E) liste les erreurs ; **Severity** ne garde que les plus graves. Un nœud de plugin qui échoue dix fois de suite est mis en pause ; le reste du spectacle continue. Pour le relancer, mets son entrée `enabled` à 0, puis à 1. Si le plugin entier est arrêté, clique sur **Re-enable** à côté de son erreur.

![La fenêtre Plugin Errors, sans erreur.](../images/p_plugin_errors.webp)
*La fenêtre Plugin Errors, sans erreur.*

## La palette

**Ctrl+Shift+P** ouvre une recherche rapide, d'où tout se lance. Tape un ou plusieurs mots, choisis avec les flèches, valide avec **Entrée** :

- un panneau : `timeline` ;
- un nœud ou un preset à ajouter : `light`, `perlin pulse` ;
- un projet récent, un modèle, un exemple technique : `mesh morph` ;
- une commande : `save`, `panic` ;
- un plugin à allumer (**Enable**), à éteindre (**Disable**) ou à retirer (**Uninstall**, après confirmation).

![La palette de commandes.](../images/palette_commandes.webp)
*La palette de commandes.*

Pour écrire le tien : [écrire un plugin](../developpeurs/ecrire-plugin.md).
