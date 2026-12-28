# Les menus

Chaque ligne du menu de BBFx 3.6.2, dans l'ordre de l'écran.

## File

![Le menu File.](../images/menu_file.webp)
*Le menu File.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Gallery...** | Ctrl+Shift+H | [La galerie](../demarrer/galerie.md). |
| **New** | Ctrl+N | Projet vide. |
| **Open...** | Ctrl+O | Ouvre un projet. |
| **New from Template** | | Ouvre un des [17 modèles](modeles.md). |
| **Open Show** | | Ouvre le projet d'un des huit [shows](../demarrer/galerie.md), pour le regarder de près ou le changer. |
| **Technical Examples** | | Ouvre un des [10 exemples techniques](demos.md). |
| **Save** | Ctrl+S | Enregistre. |
| **Save As...** | | Enregistre sous un autre nom. |
| **Recent Projects** | | Les dix derniers projets. |
| **Export...** | Ctrl+E | [Fait une vidéo ou des images](../guide/export.md). |
| **Export Plugin** | | Transforme le travail en [plugin](../developpeurs/ecrire-plugin.md) : **Subgraph as Plugin...**, **Scene Preset Plugin...** ou **Output Template Plugin...** |
| **Settings...** | Ctrl+, | [Les réglages](reglages-fichiers.md). |
| **Exit** | Ctrl+Q | Quitte. |

![Les exemples techniques.](../images/menu_file_demos.webp)
*Les exemples techniques.*

## Edit

![Le menu Edit.](../images/menu_edit.webp)
*Le menu Edit.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Undo** | Ctrl+Z | Annule. |
| **Redo** | Ctrl+Y | Rétablit. |

## View

![Le menu View. Une coche montre un panneau ouvert.](../images/menu_view.webp)
*Le menu View. Une coche montre un panneau ouvert.*

| Ligne | Raccourci | Panneau |
|---|---|---|
| **Viewport** | | [La vue 3D](../guide/vue-3d.md) |
| **Node Editor** | F7 | [Le graphe](../guide/graphe.md) |
| **Inspector** | F3 | [Les réglages d'un nœud](../guide/graphe.md#régler-un-nœud) |
| **Timeline** | F4 | [La timeline](../guide/timeline.md) |
| **Preset Browser** | F6 | [Les presets](../guide/presets-modeles.md) |
| **Console** | F2 | [La console](../guide/console.md) |
| **Set Editor** | | [Le Set Editor](../guide/set-editor.md) |
| **Scene Hierarchy** | F8 | [La liste des objets](../guide/objets-3d.md#la-liste-des-objets) |
| **Compositor Stack** | | [La chaîne d'effets](../guide/effets-image.md#la-chaîne-deffets) |
| **Shader Gallery** | | [Les shaders](../guide/shaders.md) |
| **Material Editor** | | [Régler ou fabriquer une matière](../guide/matieres-textures.md#fabriquer-une-matière) |
| **Undo History** | | [L'historique](../guide/projets.md#annuler) |
| **Asset Browser** | Ctrl+Shift+A | [Les ressources](ressources.md) |
| **Learn Panel** | Ctrl+Shift+L | [Les liaisons](../guide/midi.md#aller-plus-loin-avec-le-learn-panel) |
| **Test Engine UI** | | Pour les développeurs seulement : absent, sauf avec la variable [`BBFX_DEV=1`](reglages-fichiers.md). |
| **Use Editor Camera** | | [Quelle caméra conduit l'image](../guide/cameras.md#qui-tient-la-caméra) |
| **Performance Mode** | F5 | [Le mode Performance](../guide/performance.md) |

## Connect

![Le menu Connect.](../images/menu_connect.webp)
*Le menu Connect.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Music** | | [Le morceau](../guide/musique.md), son tempo et ses parties. |
| **Look** | | [Le ton de l'image](../guide/rendu.md) : couleurs, halo, grain. |
| **Performance Meter** | | [Ce que coûte chaque partie](../guide/vitesse.md) de la scène. |
| **MIDI Activity** | | Messages MIDI reçus. |
| **MIDI Mapping** | | [Liaisons MIDI](../guide/midi.md#ajuster-une-liaison). |
| **Effect Rack** | F9 | [Allumer les nœuds](../guide/manettes.md#allumer-des-nœuds-avec-un-bouton) d'un bouton. |
| **OSC Browser** | | [Adresses OSC reçues](../guide/osc.md). |
| **Load Mapping Preset** | | Charge un mapping MIDI. Il remplace toutes les liaisons MIDI du projet, sans retour possible. |
| **Save Mapping As...** | | Enregistre les liaisons MIDI. Garde le dossier proposé, sinon **Load Mapping Preset** ne montrera pas le fichier. Sans liaison, rien ne s'ouvre. |
| **Clear All Bindings** | | Efface toutes les liaisons MIDI, sans demander et sans retour possible. Celles du Learn Panel restent. |
| **Gamepad...** | Ctrl+Shift+G | [La manette](../guide/manettes.md). |

## Stage

![Le menu Stage.](../images/menu_stage.webp)
*Le menu Stage.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Output Manager** | Ctrl+Shift+O | [Les sorties](../guide/sorties-mapping.md). |
| **Surface Editor** | Ctrl+Shift+S | [Les zones de projection](../guide/sorties-mapping.md#projeter-sur-plusieurs-surfaces). |
| **Network** | Ctrl+Shift+N | [Jouer à plusieurs ordinateurs](../guide/plusieurs-pc.md). |
| **Master View** | Ctrl+Shift+M | Toutes les sorties d'un coup. |
| **PANIC ALL** | Ctrl+Shift+1 | [Tout remettre au repos](../guide/performance.md#panic). |

## Plugins

![Le menu Plugins.](../images/menu_plugins.webp)
*Le menu Plugins.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **Manage...** | Ctrl+Shift+X | [Les plugins installés](../guide/plugins.md#gérer-ses-plugins). |
| **Community Browser...** | Ctrl+Shift+C | Les plugins en ligne. |
| **Command Palette...** | Ctrl+Shift+P | [Tout chercher et lancer](../guide/plugins.md#la-palette) au clavier. |
| **Errors** | Ctrl+Shift+E | Les erreurs des plugins. `(2 new)` : deux nouvelles, jusqu'à un clic sur **Acknowledge all** dans la fenêtre. |
| **Drop .zip to install** | | Un rappel, pas un bouton : fais glisser le `.zip` d'un plugin sur la fenêtre pour [l'installer](../guide/plugins.md#installer). |

## Help

![Le menu Help.](../images/menu_help.webp)
*Le menu Help.*

![La fenêtre About.](../images/p_about.webp)
*La fenêtre About.*

| Ligne | Raccourci | Effet |
|---|---|---|
| **About BBFx Studio** | F1 | Version et auteurs. |
| **Keyboard Shortcuts** | | [Les raccourcis](raccourcis.md). |
| **Guided Tour** | | [La visite guidée](../demarrer/galerie.md#la-visite-guidée). |
