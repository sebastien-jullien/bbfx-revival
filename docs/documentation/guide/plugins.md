# Les plugins

Un plugin ajoute des nœuds, des presets, des shaders ou des panneaux à BBFx.

## Gérer ses plugins

**Plugins > Gérer...** (Ctrl+Maj+X) liste les plugins installés.

![La fenêtre Plugins installés.](../images/p_plugin_manager.webp)
*La fenêtre Plugins installés.*

Une case allume ou éteint chaque plugin. Le mot devant son nom dit son état :

| Mot | État |
|---|---|
| **Prêt**, **Désactivé** | Éteint. |
| **Activé** | Allumé. |
| **En erreur** | Une erreur l'a arrêté. Survole **[erreur]** pour la lire, et coche la case pour réessayer. |

**...**, à droite, ouvre son dossier (**Ouvrir le dossier**), le relit après une modification (**Recharger**) ou le retire (**Désinstaller...**, qui efface son dossier).

Sous un plugin, **A besoin de :** nomme ceux dont il a besoin. L'allumer les allume aussi ; en éteindre un éteint ceux qui en dépendent. S'il en manque un, le plugin ne démarre pas et dit lequel.

Trois exemples sont livrés, éteints au départ. Ils ne se retirent pas, et **Tout activer** ne les allume pas : coche leur case. **Tout activer** ne remplace pas non plus la scène ouverte : pour poser celle d'un plugin, coche sa case. **Tout désactiver** éteint tout. Un seul Ctrl+Z annule l'un ou l'autre.

| Plugin | Apporte |
|---|---|
| **L-System Tree** | Un arbre dont tu règles les branches. |
| **Plasma Wave** | Une vague qui suit le tempo, et un shader de plasma. |
| **SDF Raymarcher** | Deux boules qui se fondent, un cube ou un anneau. |

Allumé, un plugin range ses presets dans le groupe **Plugins** du panneau **Presets**, et ses nœuds dans **En ligne**, au clic droit dans le vide du Graphe.

## Installer

- Fais glisser le fichier `.zip` du plugin sur la fenêtre de BBFx.
- Ou ouvre **Plugins > Plugins en ligne...** (Ctrl+Maj+C) : la liste en ligne, avec une recherche, un tri et des filtres à gauche. Choisis un plugin, puis clique sur **Installer**.

Un plugin installé reste éteint : allume-le dans **Plugins > Gérer...**.

![La fenêtre Plugins en ligne, sans connexion.](../images/p_community_browser.webp)
*La fenêtre Plugins en ligne, sans connexion.*

BBFx montre d'abord ce que le plugin demande : **Installer** accepte. Un plugin du catalogue est aussi comparé à son empreinte, et refusé s'il ne correspond pas.

Pour mettre un plugin à jour, retire d'abord l'ancien (**Désinstaller...**) : BBFx refuse d'installer par-dessus.

## Les droits d'un plugin

Un plugin travaille dans un espace fermé. Sans rien demander, il peut calculer, dessiner et tenir ses propres nœuds. Pour Internet, le MIDI ou les fichiers, il doit le demander.

BBFx montre toujours ces demandes avant d'installer, d'où que vienne le plugin. Lis-les : un effet d'image n'a pas besoin d'Internet.

Les fichiers qu'il lit restent dans son dossier, dans le contenu de BBFx et dans `Documents\BBFx`. Le détail est dans [la sécurité](../developpeurs/securite.md). N'installe que des plugins dont tu connais l'origine.

## En cas de souci

**Plugins > Erreurs** (Ctrl+Maj+E) liste les erreurs ; **Gravité** ne garde que les plus graves. Un nœud de plugin qui échoue dix fois de suite est mis en pause ; le reste du spectacle continue. Pour le relancer, mets son entrée **Allumé** à 0, puis à 1. Si le plugin entier est arrêté, clique sur **Réactiver** à côté de son erreur.

![La fenêtre Erreurs des plugins, sans erreur.](../images/p_plugin_errors.webp)
*La fenêtre Erreurs des plugins, sans erreur.*

## La palette

**Ctrl+Maj+P** ouvre une recherche rapide, d'où tout se lance. Tape un ou plusieurs mots, choisis avec les flèches, valide avec **Entrée** :

- un panneau : `timeline` ;
- un nœud ou un preset à ajouter : `light`, `perlin pulse` ;
- un projet récent, un modèle, un exemple technique : `mesh morph` ;
- une commande : `save`, `panic` ;
- un plugin à allumer (**Allumer**), à éteindre (**Éteindre**) ou à retirer (**Désinstaller**, après confirmation).

![La palette de commandes.](../images/palette_commandes.webp)
*La palette de commandes.*

Pour écrire le tien : [écrire un plugin](../developpeurs/ecrire-plugin.md).
