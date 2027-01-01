# Les menus

Chaque ligne du menu de BBFx 3.9.0, dans l'ordre de l'écran.

## Fichier

![Le menu Fichier.](../images/menu_file.webp)
*Le menu Fichier.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Galerie...** | Ctrl+Maj+H | [La galerie](../demarrer/galerie.md). |
| **Nouveau** | Ctrl+N | Projet vide. |
| **Ouvrir...** | Ctrl+O | Ouvre un projet. |
| **Nouveau à partir d'un modèle** | | Ouvre un des [23 modèles](modeles.md). |
| **Ouvrir un show** | | Ouvre le projet d'un des onze [shows](../demarrer/galerie.md), pour le regarder de près ou le changer. |
| **Exemples techniques** | | Ouvre un des [10 exemples techniques](demos.md). |
| **Enregistrer** | Ctrl+S | Enregistre. |
| **Enregistrer sous...** | | Enregistre sous un autre nom. |
| **Récupérer le travail** | | Rouvre la [sauvegarde automatique](reglages-fichiers.md) quand BBFx s'est arrêté brusquement. Sinon, la ligne n'apparaît pas. |
| **Projets récents** | | Les dix derniers projets. |
| **Exporter...** | Ctrl+E | [Fait une vidéo ou des images](../guide/export.md). |
| **Exporter en plugin** | | Transforme le travail en [plugin](../developpeurs/ecrire-plugin.md) : **Une partie du graphe...**, **Un preset de scène...** ou **Un modèle de sorties...** |
| **Réglages...** | Ctrl+, | [Les réglages](reglages-fichiers.md). |
| **Quitter** | Ctrl+Q | Quitte. |

![Les exemples techniques.](../images/menu_file_demos.webp)
*Les exemples techniques.*

## Édition

![Le menu Édition.](../images/menu_edit.webp)
*Le menu Édition.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Annuler** | Ctrl+Z | Annule. |
| **Rétablir** | Ctrl+Y | Rétablit. |

## Affichage

![Le menu Affichage. Une coche montre un panneau ouvert.](../images/menu_view.webp)
*Le menu Affichage. Une coche montre un panneau ouvert.*

| Ligne | Raccourci | Panneau |
|---|---|---|
| **Vue 3D** | | [La vue 3D](../guide/vue-3d.md) |
| **Graphe** | F7 | [Le graphe](../guide/graphe.md) |
| **Inspecteur** | F3 | [Les réglages d'un nœud](../guide/graphe.md#régler-un-nœud) |
| **Timeline** | F4 | [La timeline](../guide/timeline.md) |
| **Musique** | | [Le morceau](../guide/musique.md), son tempo et ses parties. Aussi dans **Connecter**. |
| **Lumières** | Ctrl+Maj+D | [La régie lumière](../guide/regie-lumiere.md). Aussi dans **Connecter**. |
| **Presets** | F6 | [Les presets](../guide/presets-modeles.md) |
| **Console** | F2 | [La console](../guide/console.md) |
| **Set** | | [Le panneau Set](../guide/set-editor.md) |
| **Objets de la scène** | F8 | [La liste des objets](../guide/objets-3d.md#la-liste-des-objets) |
| **Chaîne d'effets** | | [La chaîne d'effets](../guide/effets-image.md#la-chaîne-deffets) |
| **Galerie de shaders** | | [Les shaders](../guide/shaders.md) |
| **Éditeur de matières** | | [Régler ou fabriquer une matière](../guide/matieres-textures.md#fabriquer-une-matière) |
| **Historique** | | [L'historique](../guide/projets.md#annuler) |
| **Ressources** | Ctrl+Maj+A | [Les ressources](ressources.md) |
| **Liaisons** | Ctrl+Maj+L | [Les liaisons](../guide/midi.md#aller-plus-loin-avec-le-panneau-liaisons) |
| **Test Engine UI** | | Pour les développeurs seulement : absent, sauf avec la variable [`BBFX_DEV=1`](reglages-fichiers.md). |
| **Caméra de l'éditeur** | | [Quelle caméra conduit l'image](../guide/cameras.md#qui-tient-la-caméra) |
| **Assistant** | Ctrl+I | [L'assistant](../guide/assistant.md). Le mot **Assistant**, au bout de la barre des menus, fait la même chose. |
| **Mode Performance** | F5 | [Le mode Performance](../guide/performance.md) |

## Connecter

![Le menu Connecter.](../images/menu_connect.webp)
*Le menu Connecter.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Musique** | | [Le morceau](../guide/musique.md), son tempo et ses parties. |
| **Look** | | [Le ton de l'image](../guide/rendu.md) : couleurs, halo, grain. |
| **Performances** | | [Ce que coûte chaque partie](../guide/vitesse.md) de la scène. |
| **Activité MIDI** | | Messages MIDI reçus. |
| **Mapping MIDI** | | [Liaisons MIDI](../guide/midi.md#ajuster-une-liaison). |
| **Rack d'effets** | F9 | [Allumer les nœuds](../guide/manettes.md#allumer-des-nœuds-avec-un-bouton) d'un bouton. |
| **Lumières** | Ctrl+Maj+D | [La régie lumière](../guide/regie-lumiere.md) : appareils, adresses, pupitre et envoi. |
| **Messages OSC** | | [Adresses OSC reçues](../guide/osc.md). |
| **Charger un mapping** | | Charge un mapping MIDI. Il remplace toutes les liaisons MIDI du projet ; **Ctrl+Z** les rend. |
| **Enregistrer le mapping sous...** | | Enregistre les liaisons MIDI. Garde le dossier proposé, sinon **Charger un mapping** ne montrera pas le fichier. Sans liaison, rien ne s'ouvre. |
| **Effacer toutes les liaisons** | | Efface toutes les liaisons MIDI ; **Ctrl+Z** les rend. Celles du panneau Liaisons restent. |
| **Manette...** | Ctrl+Maj+G | [La manette](../guide/manettes.md). |

## Projection

![Le menu Projection.](../images/menu_stage.webp)
*Le menu Projection.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Sorties** | Ctrl+Maj+O | [Les sorties](../guide/sorties-mapping.md). |
| **Zones de projection** | Ctrl+Maj+S | [Les zones de projection](../guide/sorties-mapping.md#projeter-sur-plusieurs-surfaces). |
| **Réseau** | Ctrl+Maj+N | [Jouer à plusieurs ordinateurs](../guide/plusieurs-pc.md). |
| **Toutes les sorties** | Ctrl+Maj+M | Toutes les sorties d'un coup. |
| **PANIC ALL** | Ctrl+Maj+1 | [Tout remettre au repos](../guide/performance.md#panic). |

## Plugins

![Le menu Plugins.](../images/menu_plugins.webp)
*Le menu Plugins.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Gérer...** | Ctrl+Maj+X | [Les plugins installés](../guide/plugins.md#gérer-ses-plugins). |
| **Plugins en ligne...** | Ctrl+Maj+C | Les plugins en ligne. |
| **Palette de commandes...** | Ctrl+Maj+P | [Tout chercher et lancer](../guide/plugins.md#la-palette) au clavier. |
| **Erreurs** | Ctrl+Maj+E | Les erreurs des plugins. `(2 à voir)` : deux nouvelles. Le compte s'efface par un clic sur **Tout marquer comme vu** dans la fenêtre, ou quand tu ouvres la fenêtre par Ctrl+Maj+E. |
| **Dépose un .zip pour l'installer** | | Un rappel, pas un bouton : fais glisser le `.zip` d'un plugin sur la fenêtre pour [l'installer](../guide/plugins.md#installer). |

## Aide

![Le menu Aide.](../images/menu_help.webp)
*Le menu Aide.*

![La fenêtre À propos.](../images/p_about.webp)
*La fenêtre À propos.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **À propos de BBFx Studio** | | Version et auteurs. |
| **Raccourcis clavier** | | [Les raccourcis](raccourcis.md). |
| **Visite guidée** | | [La visite guidée](../demarrer/galerie.md#la-visite-guidée). |
| **Documentation** | F1 | Cette documentation, dans une fenêtre de BBFx, avec une recherche. |
