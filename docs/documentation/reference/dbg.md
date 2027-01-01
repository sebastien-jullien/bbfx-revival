# Toutes les commandes dbg

Les **750 commandes** `dbg` se tapent dans la [console](../guide/console.md) ou s'écrivent dans un script Lua. Entre crochets : ce qui peut être laissé de côté.

> Beaucoup de ces commandes servent aux essais du programme. Celles des premières familles sont utiles à tout le monde.

Dans cette page : [Les nœuds](#les-nœuds), [Les valeurs et les réglages](#les-valeurs-et-les-réglages), [Les liens et le graphe](#les-liens-et-le-graphe), [Les presets et les projets](#les-presets-et-les-projets), [La vue 3D et la caméra](#la-vue-3d-et-la-caméra), [Les textures, les matières et les shaders](#les-textures-les-matières-et-les-shaders), [La vidéo](#la-vidéo), [Les effets d'image](#les-effets-dimage), [La galerie et le guide](#la-galerie-et-le-guide), [La musique et la partition](#la-musique-et-la-partition), [Les scènes, les plans et les prises](#les-scènes-les-plans-et-les-prises), [L'image](#limage), [La timeline, le tempo et les accords](#la-timeline-le-tempo-et-les-accords), [Le mode Performance](#le-mode-performance), [Le panneau Set](#le-panneau-set), [Le son](#le-son), [Le MIDI](#le-midi), [Les manettes et les liaisons](#les-manettes-et-les-liaisons), [OSC et Art-Net](#osc-et-art-net), [Les sorties](#les-sorties), [Les panneaux, le clavier et la souris](#les-panneaux-le-clavier-et-la-souris), [L'export](#lexport), [Les plugins et la communauté](#les-plugins-et-la-communauté), [Un show sur plusieurs PC](#un-show-sur-plusieurs-pc), [Les commandes à distance](#les-commandes-à-distance), [Le réseau](#le-réseau), [La langue](#la-langue), [L'assistant et ses outils](#lassistant-et-ses-outils), [Les essais](#les-essais), [La caméra en direct](#la-caméra-en-direct), [Les appareils de lumière et le pupitre](#les-appareils-de-lumière-et-le-pupitre), [Le DMX, paquet par paquet](#le-dmx-paquet-par-paquet).

## Les nœuds

| Commande | Rôle |
|---|---|
| `dbg.create(typeName, nodeName)` | Crée un nœud. La création se fait entre deux images : attends quelques images avant de le lire. |
| `dbg.create_with_param(typeName, nodeName, paramName, paramValue)` | Crée un nœud avec un réglage déjà fait. |
| `dbg.create_with_shader(nodeName, vertShader, fragShader)` | Crée un ShaderFxNode avec un shader de forme et un shader de couleur. |
| `dbg.delete(nodeName)` | Supprime un nœud. L'horloge `time` est refusée. |
| `dbg.ui_delete(nodeName)` | Supprime un nœud comme la touche Suppr : annulable. |
| `dbg.rename(from, to)` | Renomme un nœud, comme l'Inspecteur. |
| `dbg.list()` | Écrit et rend la liste des nœuds. |
| `dbg.visible_nodes()` | Rend les nœuds montrés à l'écran, sans les nœuds de service. |
| `dbg.types()` | Rend la liste des types de nœuds. |
| `dbg.node_type(name)` | Rend le type d'un nœud. |
| `dbg.inspect(nodeName)` | Écrit dans le terminal toutes les entrées, sorties et réglages d'un nœud. |
| `dbg.node_state(name)` | Rend l'état complet d'un nœud : entrées, sorties et réglages. |
| `dbg.node_error(name)` | Rend l'erreur en cours d'un nœud, ou un texte vide. |
| `dbg.set_enabled(nodeName, en)` | Allume ou éteint un nœud. |
| `dbg.is_enabled(nodeName)` | Dit si un nœud est allumé. |
| `dbg.ui_enable(name, enabled)` | Allume ou éteint un nœud comme le menu de l'éditeur : annulable. |
| `dbg.clear()` | Supprime tous les nœuds, sauf l'horloge. |
| `dbg.transform(nodeName, px, py, pz)` | Place un objet à une position. |
| `dbg.reparent(child, newParent)` | Attache un objet à un autre. |
| `dbg.attach_to_camera(nodeName)` | Attache un objet à la caméra, pour essai. |
| `dbg.node_visible(name)` | Dit si l'objet d'un nœud est affiché. |
| `dbg.update_count(name)` | Nombre de calculs faits par un nœud depuis sa création. |
| `dbg.trace(nodeName)` | Écrit dans le terminal les entrées d'un nœud et ce qui les alimente, ses sorties et ses réglages. |
| `dbg.capture_graph([names])` | Rend les nœuds donnés, ou tous, avec leurs liens et leurs réglages. |
| `dbg.failed_creations()` | Rend les créations demandées puis ratées depuis le dernier appel. |

## Les valeurs et les réglages

| Commande | Rôle |
|---|---|
| `dbg.set(nodeName, portName, value)` | Donne une valeur à une entrée. |
| `dbg.get(nodeName, portName)` | Lit la valeur d'une entrée ou d'une sortie. |
| `dbg.has_input(node, port)` | Dit si un nœud a cette entrée. |
| `dbg.set_param(nodeName, paramName, value)` | Change un réglage, donné en texte. |
| `dbg.get_param(name, param)` | Lit un réglage, dans son type. |
| `dbg.input_range(name, port)` | Rend la plus petite et la plus grande valeur que propose l'Inspecteur pour une entrée. |
| `dbg.set_param_json(name, param, value)` | Change un réglage depuis son écriture JSON. |
| `dbg.param_defs(name)` | Rend la description des réglages d'un nœud : type, valeur, plage, choix, et s'il est caché dans l'Inspecteur. |
| `dbg.ui_set(node, port, value)` | Change une entrée comme un curseur de l'Inspecteur : annulable. |
| `dbg.ui_param(node, name, value)` | Change un réglage comme l'Inspecteur : annulable. |
| `dbg.live_set(node, port, value)` | Pousse une valeur comme un contrôleur : le projet n'est pas marqué comme modifié. |
| `dbg.entity_inputs(name)` | Rend les entrées d'un nœud qui attendent un lien vers un autre nœud. |

## Les liens et le graphe

| Commande | Rôle |
|---|---|
| `dbg.link(fromNode, fromPort, toNode, toPort)` | Relie une sortie à une entrée. |
| `dbg.ui_link(from, out, to, in)` | Relie comme la souris dans l'éditeur : annulable. |
| `dbg.unlink(fromNode, fromPort, toNode, toPort)` | Retire un lien. |
| `dbg.links()` | Écrit et rend la liste des liens. |
| `dbg.graph_links()` | Rend les liens sous la forme `nœud.port -> nœud.port`. |
| `dbg.graph_order()` | Rend l'ordre de calcul des nœuds. |
| `dbg.graph_builds()` | Nombre de fois où l'ordre de calcul a été refait. |
| `dbg.graph_ms()` | Durée du calcul du graphe pour une image, en millisecondes. |
| `dbg.check_graph()` | Cherche les incohérences entre les nœuds et le graphe. Liste vide si tout va bien. |
| `dbg.fx_reorder(sceneObj, fxList)` | Range les effets d'un objet ; le dernier l'emporte à l'image. S'annule. |
| `dbg.select(nodeName)` | Sélectionne un nœud. |
| `dbg.select_nodes(…)` | Sélectionne plusieurs nœuds. |
| `dbg.selected()` | Rend le nœud sélectionné. |
| `dbg.selection()` | Rend tous les nœuds sélectionnés. |
| `dbg.select_link(from, out, to, in)` | Choisit un lien du Graphe : nœud, sortie, nœud, entrée. Rend faux s'il n'existe pas. |
| `dbg.clear_selection()` | Ne choisit plus rien. |
| `dbg.ui_enable_selection(on)` | Allume ou éteint tous les nœuds sélectionnés, comme le menu de l'éditeur : annulable. |
| `dbg.shown_pins(name)` | Rend les entrées affichées sur un nœud de l'éditeur. |
| `dbg.shown_names(name)` | Rend les noms de ces entrées, tels qu'on les lit. |
| `dbg.group_titles()` | Rend les titres des groupes de l'éditeur, tels qu'on les lit. |
| `dbg.node_rect(name)` | Rend la place et la taille d'un nœud dans l'éditeur : `x`, `y`, `w`, `h`. |
| `dbg.group(name)` | Groupe les nœuds sélectionnés, sous un nom. |
| `dbg.ungroup(name)` | Défait un groupe. |
| `dbg.list_groups()` | Rend la liste des groupes. |
| `dbg.comment(nodeName, text)` | Pose un commentaire sur un nœud. |
| `dbg.get_comment(nodeName)` | Lit le commentaire d'un nœud. |
| `dbg.collapse(nodeName, collapsed)` | Replie ou déplie un nœud. |
| `dbg.is_collapsed(nodeName)` | Dit si un nœud est replié. |
| `dbg.align(edge)` | Aligne les nœuds sélectionnés : top, bottom, left ou right. |
| `dbg.distribute(direction)` | Répartit les nœuds sélectionnés : `horizontally` ou `vertically`. |
| `dbg.layout_nodes(names)` | Range des nœuds en colonnes. |
| `dbg.node_pos(name)` | Rend la place d'un nœud dans l'éditeur. |
| `dbg.ui_lock(name [, toggle])` | Dit si un nœud est verrouillé ; avec oui, bascule d'abord son cadenas, geste annulable. |
| `dbg.undo()` | Annule la dernière action. |
| `dbg.redo()` | Rétablit l'action annulée. |
| `dbg.undo_depth()` | Nombre d'actions annulables. |
| `dbg.redo_depth()` | Nombre d'actions rétablissables. |
| `dbg.bookmark_set(index)` | Dit si une vue du Graphe est gardée sous ce numéro, de 1 à 9. |

## Les presets et les projets

| Commande | Rôle |
|---|---|
| `dbg.presets()` | Rend la liste des presets. |
| `dbg.preset(presetName, [object])` | Ajoute un preset à la scène. Avec le nom d'un objet, l'y relie. |
| `dbg.load_preset(name)` | Ajoute un preset et rend le numéro de cette copie. |
| `dbg.unload_preset(id)` | Retire la copie d'un preset, par son numéro. |
| `dbg.preset_info(id)` | Rend les nœuds et les liens d'une copie de preset. |
| `dbg.new()` | Commence un projet vide. |
| `dbg.save(path)` | Enregistre le projet dans un fichier. |
| `dbg.load(path)` | Ouvre un projet. |
| `dbg.open_template(name)` | Ouvre un modèle. |
| `dbg.open_demo(name)` | Ouvre un exemple technique. |
| `dbg.load_problems()` | Rend les problèmes rencontrés au dernier chargement. |
| `dbg.project_path()` | Rend le chemin du projet ouvert. |
| `dbg.project_modified()` | Dit si le projet a des changements non enregistrés. |
| `dbg.window_title()` | Rend le titre de la fenêtre. |
| `dbg.autosave()` | Enregistre tout de suite la copie de secours. |
| `dbg.recoverable()` | Rend la copie de secours proposée, s'il y en a une. |
| `dbg.recover()` | Ouvre la copie de secours. |
| `dbg.request(gesture, [what])` | Fait un geste du menu Fichier : `new`, `open`, `demo`, `template` ou `exit`, avec le nom du fichier s'il en faut un. |
| `dbg.asking_to_leave()` | Dit si la question « Unsaved changes » est affichée. |
| `dbg.answer_leave(answer)` | Répond à la question « Unsaved changes » : `save`, `discard` ou `cancel`. |
| `dbg.choose_file(path)` | Répond à la prochaine fenêtre de choix de fichier. |
| `dbg.file_dialogs()` | Nombre de fenêtres de choix de fichier demandées. |
| `dbg.drop_file(path)` | Dépose un fichier sur la fenêtre. |
| `dbg.json_get(path, pointer)` | Lit une valeur dans un fichier de projet. |
| `dbg.json_set(path, pointer, value)` | Change une valeur dans un fichier de projet. |
| `dbg.state_json(pointer)` | Lit une valeur du projet ouvert, comme elle serait enregistrée. |
| `dbg.preset_groups()` | Rend les groupes du panneau **Presets** et leur nombre de lignes. |
| `dbg.preset_search(words)` | Cherche dans le panneau **Presets**. |
| `dbg.held_code()` | Rend les nœuds dont le code Lua attend ton accord. |
| `dbg.allow_code()` | Donne ton accord au code Lua du projet. |
| `dbg.asking_about_code()` | Dit si la question sur le code Lua est à l'écran. |
| `dbg.write_code(name, source)` | Donne un code à un LuaAnimationNode, comme le bouton **Appliquer**. |
| `dbg.document_text()` | Rend le projet ouvert, tel qu'il serait enregistré. |
| `dbg.modified_by()` | Rend ce qui a changé dans le projet depuis l'enregistrement. |
| `dbg.own_session(own)` | Essai : prend ou rend la session de travail. |
| `dbg.autosave_due()` | Fait comme si l'heure de la copie de secours était venue. |
| `dbg.preset_save(preset, node)` | Enregistre un nœud comme preset, sous ce nom. Rend `false` si le nom est refusé ou si le fichier ne peut pas s'écrire. |
| `dbg.file_name(name)` | Rend le nom de fichier que BBFx tire d'un nom de projet, sans les signes que le système refuse. |
| `dbg.named_as(path, masks)` | Rend un chemin avec la première extension de la liste, s'il n'en porte aucune. |
| `dbg.asset_wait(url, hash, patience)` | Télécharge un contenu en l'attendant ce nombre de secondes au plus. Rend son chemin et l'erreur. |

## La vue 3D et la caméra

| Commande | Rôle |
|---|---|
| `dbg.screenshot(filename)` | Enregistre l'image de la vue 3D dans un fichier PNG. |
| `dbg.window_shot(path)` | Enregistre l'image de la fenêtre entière, panneaux compris. |
| `dbg.window_size(w, h)` | Change la taille de la fenêtre. |
| `dbg.fps()` | Rend le nombre d'images par seconde. |
| `dbg.camera_mode(mode)` | Règle le mouvement du CameraNode. |
| `dbg.camera_move(x, y, z)` | Place la caméra de l'éditeur. |
| `dbg.camera_orbit(yaw, pitch)` | Tourne la caméra de l'éditeur sur elle-même, en degrés. Elle reste à sa place. |
| `dbg.camera_state()` | Rend la distance et le centre visé par la caméra de l'éditeur, et si elle suit un objet. |
| `dbg.editor_camera(on)` | Comme **Affichage > Caméra de l'éditeur** : `true` pour la caméra de travail, `false` pour celle du graphe. |
| `dbg.handle_drag(tool, axis, dx, dy)` | Tire une poignée de l'objet choisi : outil (`translate`, `rotate` ou `scale`), axe (0 à 2) et mouvement de la souris. Rend `false` si aucun objet n'est choisi. |
| `dbg.handle_offset(name)` | Rend ce que les poignées ont ajouté à la place, à la rotation et à la taille d'un nœud. |
| `dbg.shown_place(name)` | Rend la place, la taille et l'orientation d'un objet dans la scène, celles de l'objet qui le porte comprises. |
| `dbg.view_rect()` | Rend les bords de l'image de la vue 3D dans la fenêtre. |
| `dbg.on_view(x, y, z)` | Rend l'endroit de la fenêtre où se voit un point de la scène. |
| `dbg.drop_place(x, y)` | Rend le point de la scène où tomberait un objet déposé à cet endroit de la fenêtre. |
| `dbg.render_size()` | Rend la taille de l'image calculée. |
| `dbg.picture_size([name])` | Choisit **Taille de l'image** : `auto`, `window`, `720p`, `1080p`, `1440p` ou `4K`. Sans nom, rend le choix du moment. |
| `dbg.soft_outputs()` | Rend les sorties plus grandes que l'image qu'elles reçoivent, avec les deux tailles. |
| `dbg.image_stats()` | Mesure l'image : part occupée, luminosité, nombre de teintes, et `grain`, qui monte quand l'image est tramée. |
| `dbg.image_change()` | Mesure la différence avec l'image de l'appel précédent. |
| `dbg.cut_pass([rank])` | Coupe la passe d'image de ce rang parmi celles qui grandissent, comme le pilote AMD le fait parfois. Rend le nombre de ces passes depuis l'appel précédent. |
| `dbg.pixels(places [, file])` | Rend les couleurs exactes de l'image, ou d'un fichier d'image, aux places données, puis sa largeur et sa hauteur. |
| `dbg.blank_pictures()` | Rend les matières visibles dont une image manque : ce sont elles qui s'affichent en jaune et noir. |
| `dbg.texture_size(name)` | Rend la largeur et la hauteur d'une texture, ou deux zéros si elle n'existe pas. |
| `dbg.resource_folder(folder)` | Ajoute un dossier où chercher images et shaders, pour un essai. |
| `dbg.texture_cells(name, columns, rows)` | Rend la couleur moyenne d'une texture, case par case, sur une grille de colonnes et de rangées. |
| `dbg.lockon_test()` | Essai : tour complet de la caméra autour d'un objet, avec huit images. |
| `dbg.mesh_shown(name)` | Rend le fichier 3D affiché par un objet et son nombre de sommets. |
| `dbg.mesh_parts(name)` | Rend les noms des parties d'un objet 3D, dans leur ordre : ce sont les faces du nœud Images par face. |
| `dbg.mesh_inside_out(name)` | Rend la part des faces d'un objet qui sont à l'envers. |
| `dbg.resources()` | Rend la mémoire utilisée, les textures, matières, objets 3D et shaders présents, et le nombre d'objets de la scène. |
| `dbg.list_files(folder, suffix)` | Rend les fichiers d'un dossier qui ont une fin donnée. |
| `dbg.camera_node(name)` | Rend la distance au centre et l'inclinaison d'un CameraNode. |
| `dbg.particles(name)` | Rend le nombre de particules vivantes d'un ParticleNode, et combien naissent par seconde. |
| `dbg.move_view(x, y, z, yaw, pitch)` | Place la caméra montrée, comme un geste de la souris : x, y, z, puis les angles gauche-droite et haut-bas. |

## Les textures, les matières et les shaders

| Commande | Rôle |
|---|---|
| `dbg.texture_blend(nodeName, texA, texB, [mask])` | Crée un TextureBlendNode avec ses deux textures et son masque. |
| `dbg.texture_cycle(nodeName, textures)` | Crée un TextureCycleNode avec sa liste de textures. |
| `dbg.texture_feedback(nodeName, [blend])` | Crée un TextureFeedbackNode. |
| `dbg.multi_texture_bank(nodeName, presets, [slotCount])` | Crée un MultiTextureBankNode avec ses bancs. |
| `dbg.noise_texture(nodeName, [type])` | Crée un NoiseTextureNode. |
| `dbg.spectrogram(nodeName, [colormap])` | Crée un SpectrogramTextureNode. |
| `dbg.grayscale(nodeName, [sourceTex], [mix])` | Crée un GrayscaleNode. |
| `dbg.fullscreen_overlay(nodeName, materialName, [mode])` | Crée un FullscreenOverlayNode avec sa matière. |
| `dbg.billboard_layer(nodeName, materialName, [w], [h])` | Crée un BillboardLayerNode avec sa matière et sa taille. |
| `dbg.material_bridge(nodeName, [matIn], [lighting])` | Crée un MaterialBridgeNode. |
| `dbg.material_anim(nodeName, targetMaterial, [layerIdx])` | Crée un MaterialAnimNode pour une matière. |
| `dbg.material_create(name, [from])` | Crée une matière, vide ou copiée d'une autre. |
| `dbg.material_script(script)` | Lit des matières écrites comme dans un fichier `.material`. |
| `dbg.material_edit(matName, prop, r, g, b)` | Change une couleur d'une matière. |
| `dbg.material_look(name)` | Rend la couleur et la brillance d'une matière, ou `nil` si elle n'existe pas. |
| `dbg.object_material(name)` | Rend le nom de la matière portée par un objet. |
| `dbg.programs_created()` | Rend le nombre de shaders créés depuis le lancement. |
| `dbg.shader_apply(fragShader, targetNode)` | Applique un shader de couleur à un objet. |
| `dbg.joystick_router(nodeName, [btn], [ax], [mode])` | Crée un JoystickRouterNode. |
| `dbg.material_open(name)` | Ouvre une matière dans l'Éditeur de matières. |
| `dbg.material_set(name, setting, value)` | Règle une matière physique : son nom, le réglage, la valeur. |
| `dbg.material_get(name)` | Rend les réglages d'une matière physique. |
| `dbg.material_names()` | Rend les matières proposées par l'Inspecteur. |
| `dbg.mesh_normals(name)` | Dit si la lumière tombe juste sur un modèle 3D, donné par le nom de son fichier : 1 = parfaitement. Rend `nil` tant que le modèle n'est pas chargé. |
| `dbg.mesh_save(mesh, file, size, materials)` | Fabrication du pack : enregistre un objet 3D mis à la taille voulue. |
| `dbg.meshes_missing()` | Rend les matières qui manquent aux objets livrés. |
| `dbg.texture_id(name)` | Rend le numéro d'une texture dans la carte graphique, ou 0. |
| `dbg.thumbnail(name)` | Rend le numéro de la vignette d'une image, puis celui du damier qui la remplace. |
| `dbg.table_problem(file)` | Dit pourquoi une table de couleurs ne peut pas servir ; vide si elle est bonne. |

## La vidéo

| Commande | Rôle |
|---|---|
| `dbg.video_library(nodeName, clips)` | Crée un VideoLibraryNode avec sa liste de vidéos. |
| `dbg.video_slicer(nodeName, [clipNodeName])` | Crée un VideoSlicerNode. La vidéo nommée n'est pas reliée : fais-le avec `dbg.link`. |
| `dbg.video_crossfade(nodeName, [clipANodeName], [clipBNodeName])` | Crée un VideoCrossfadeNode. Les vidéos nommées ne sont pas reliées : fais-le avec `dbg.link`. |
| `dbg.video_blitted_index(nodeName)` | Numéro de l'image vidéo affichée. |
| `dbg.video_current_index(nodeName)` | Numéro de l'image vidéo en cours. |
| `dbg.video_total_frames(nodeName)` | Nombre d'images de la vidéo. |
| `dbg.video_time(nodeName)` | Position de la vidéo, en secondes. |
| `dbg.video_duration(nodeName)` | Durée de la vidéo, en secondes. |
| `dbg.video_decoded(nodeName)` | Nombre d'images lues dans le fichier. |
| `dbg.video_slow(seconds)` | Essai : retarde la prochaine image vidéo de ce nombre de secondes, comme sur un PC surchargé. |
| `dbg.video_is_reversed(nodeName)` | Dit si la vidéo est lue à l'envers. |
| `dbg.video_set_reverse(nodeName, rev)` | Change le sens de lecture. |
| `dbg.video_verify_seek(file, targetIdx)` | Essai : compare une image atteinte directement et la même image atteinte pas à pas. |
| `dbg.video_verify_mirror(fwdFile, revFile, fwdIdx)` | Essai : vérifie qu'une vidéo inversée est bien le miroir de l'autre. |
| `dbg.videos()` | Rend les vidéos disponibles. |
| `dbg.video_import(path)` | Convertit une vidéo et l'ajoute, comme un dépôt sur la fenêtre. |
| `dbg.video_busy()` | Dit si une conversion est en cours. |
| `dbg.loading()` | Rend le nombre d'images, de matières et d'objets en cours de lecture. |
| `dbg.waiting()` | Dit si quelque chose de demandé n'est pas encore à l'image. |

## Les effets d'image

| Commande | Rôle |
|---|---|
| `dbg.effects()` | Rend la liste des effets d'image. |
| `dbg.effect_settings(node)` | Rend les réglages de l'effet d'un nœud. |
| `dbg.effect_chain()` | Rend les effets dans leur ordre d'application. |
| `dbg.effect_move(node, rank)` | Déplace un effet dans la chaîne. |
| `dbg.effect_solo(node)` | N'affiche que cet effet ; un deuxième appel rend les autres. |
| `dbg.postprocess_list()` | Écrit la liste des effets de la chaîne, chacun avec son état (`ON` ou `OFF`). |
| `dbg.postprocess_add(name, materialName)` | Ajoute un effet à la main, à partir d'une matière. |
| `dbg.postprocess_remove(name)` | Retire un effet ajouté à la main. |
| `dbg.postprocess_order(name, pos)` | Change la place d'un effet ajouté à la main. |
| `dbg.postprocess_param(effectName, param, value)` | Change un réglage d'un effet ajouté à la main. |
| `dbg.postprocess_enable(name, enabled)` | Allume ou éteint un effet ajouté à la main. |
| `dbg.postprocess_clear()` | Retire tous les effets ajoutés à la main. |

## La galerie et le guide

| Commande | Rôle |
|---|---|
| `dbg.gallery_open(on)` | Montre ou cache la galerie. |
| `dbg.gallery_page(page)` | Va à une page : 1 = Shows, 2 = Scenes, 3 = Effects, 4 = Technical examples, 5 = Your music. |
| `dbg.gallery_play(kind, key)` | Joue un contenu : `show`, `scene`, `effect` ou `example`, puis son nom de fichier. |
| `dbg.gallery_explain(kind, key)` | Ouvre un contenu avec son guide, comme **Comment c'est fait**. |
| `dbg.gallery_add(kind, key)` | Ajoute une scène ou un effet au projet ouvert. |
| `dbg.gallery_compose(track)` | Écrit un show pour un morceau, comme la page **Ta musique**. |
| `dbg.gallery_showcase()` | Lance le **Showcase**. |
| `dbg.gallery_listen()` | Ouvre **Régie** au micro, comme **Jouer en direct, au micro**. |
| `dbg.gallery_tour([open])` | Lance la visite guidée ; `false` la ferme. |
| `dbg.gallery_escape()` | Revient en arrière, comme la touche Échap. |
| `dbg.gallery_controls()` | Montre ou cache les commandes pendant qu'un contenu joue. |
| `dbg.gallery_describe(kind, key)` | Rend le titre, la phrase, la famille et les chiffres d'un contenu. |
| `dbg.gallery_state()` | Rend l'état de la galerie : page, contenus, ce qui joue, erreurs. |
| `dbg.gallery_spoiled()` | Rend les aperçus qui n'ont pas pu être lus. |
| `dbg.guide_turn(pages)` | Tourne les pages du guide : 1 = suivante, -1 = précédente. |
| `dbg.guide_do()` | Fait l'étape du guide à ta place. |
| `dbg.show_open(name, [play])` | Ouvre le projet d'un show livré, et le joue si tu ajoutes `true`. |
| `dbg.gallery_find(text)` | Rend les titres de la galerie qui répondent à une recherche, avec les mots des deux langues. |

## La musique et la partition

| Commande | Rôle |
|---|---|
| `dbg.music_load(path)` | Ouvre un morceau. |
| `dbg.music_play()` | Lance la lecture. |
| `dbg.music_pause()` | Met en pause. |
| `dbg.music_position()` | Rend la position du morceau, en secondes. |
| `dbg.music_info()` | Rend tout ce que BBFx sait du morceau : tempo, durée, coups, volume, retard. |
| `dbg.music_grid(bpm, firstBeat)` | Corrige le tempo et le premier temps, en secondes. |
| `dbg.music_wait()` | Attend la fin de l'analyse du morceau. |
| `dbg.music_map_write(partition, out)` | Fabrication du pack : écrit la carte exacte d'un morceau. |
| `dbg.listen(on)` | Écoute l'entrée son (`true`) ou le morceau (`false`). |
| `dbg.heard()` | Rend ce que BBFx entend : graves, médiums, aigus, énergie, coups. |
| `dbg.hear(frequency, strength)` | Fait entendre un son fabriqué : fréquence et force. Une force nulle rend l'écoute normale. |
| `dbg.clock_source([source])` | Lit ou choisit ce qui bat la mesure : `manual` ou `midi_clock`. |
| `dbg.midi_clock()` | Rend l'état de l'horloge MIDI reçue. |
| `dbg.show_state()` | Rend ce que joue le show : battement, tempo, scène, plan. |
| `dbg.score_list()` | Écrit les sections de la partition. |
| `dbg.score_section()` | Rend le nom de la section en cours. |
| `dbg.score_edit(gesture, rank, [bar], [bars], [name])` | Modifie la partition : `insert`, `duplicate`, `place`, `rename` ou `erase`, puis le rang de la section. Les mesures se comptent à partir de 0. |
| `dbg.score_pending()` | Rend le saut qui attend la prochaine mesure. |
| `dbg.score_text()` | Rend la partition écrite en Lua. |
| `dbg.score_json()` | Rend la partition sous forme de table. |
| `dbg.section_point(section, [part])` | Rend la place d'une section à l'écran. |
| `dbg.find_track()` | Demande où est le morceau du projet, quand son fichier a changé de place. |

## Les scènes, les plans et les prises

| Commande | Rôle |
|---|---|
| `dbg.scene_list()` | Rend les scènes du projet, leur état et leurs nœuds. |
| `dbg.zone_snapshots()` | Écrit les instantanés de zones, avec leur caméra. |
| `dbg.scene_show(name, [grid])` | Montre une scène ; un second nombre la fait attendre ce nombre de battements. Un nom vide montre le décor commun. |
| `dbg.scene_mix()` | Rend ce qui est à l'image : la scène d'avant, la nouvelle, le passage en cours. |
| `dbg.scene_make(name, nodes)` | Fait une scène avec des nœuds. |
| `dbg.scene_move(scene, nodes)` | Range des nœuds dans une scène. |
| `dbg.scene_dissolve(scene)` | Sort les nœuds d'une scène et retire la scène. |
| `dbg.scene_save(scene, path)` | Enregistre une scène dans un fichier. |
| `dbg.scene_add(path)` | Ajoute au projet une scène enregistrée. |
| `dbg.scene_grid(beats)` | Règle le moment où les scènes entrent en mode Performance, en battements. |
| `dbg.shot_play(name, [late])` | Lance un plan de caméra. |
| `dbg.shot_take(name, [which])` | Donne à un plan le cadrage actuel, comme départ (`start`), fin (`end`) ou étape (`point`). |
| `dbg.free_camera(on)` | Rend la caméra à la souris (`true`) ou aux plans (`false`). |
| `dbg.view_now()` | Rend la place, la direction et l'angle de la caméra à l'image, et le plan qui la conduit. |
| `dbg.take_record(file)` | Commence une prise, dans ce fichier. |
| `dbg.take_finish()` | Termine la prise. |
| `dbg.take_play(file)` | Rejoue une prise. |
| `dbg.take_stop()` | Arrête la prise. |
| `dbg.take_tracks(file)` | Change une prise en pistes de la Timeline. |
| `dbg.take_state()` | Rend l'état de la prise en cours. |
| `dbg.take_break()` | Fait échouer l'écriture de la prise, comme un disque plein. Pour les essais. |

## L'image

| Commande | Rôle |
|---|---|
| `dbg.hdr(on)` | Choisit le rendu à grande dynamique (`true`) ou le rendu classique (`false`). |
| `dbg.is_hdr()` | Dit si le rendu à grande dynamique est choisi. |
| `dbg.look(setting, value)` | Règle une valeur du panneau **Look**. |
| `dbg.get_look(setting)` | Lit une valeur du panneau **Look**. |
| `dbg.look_table(file)` | Choisit une table de couleurs (`.cube`). |
| `dbg.reset_look()` | Remet le panneau **Look** à zéro. |
| `dbg.mood(id)` | Choisit une ambiance. |
| `dbg.moods()` | Rend les ambiances. |

## La timeline, le tempo et les accords

| Commande | Rôle |
|---|---|
| `dbg.tempo([bpm])` | Lit le tempo, ou le règle. |
| `dbg.tempo_source(src)` | Choisit la source du tempo de `bbfx.tempo` : `manual`, `midi_clock` ou `audio`. |
| `dbg.seek(beat)` | Place la tête de lecture sur un battement. |
| `dbg.playhead()` | Rend la position de la tête de lecture. |
| `dbg.timeline_paused([on])` | Met la Timeline en pause, ou dit si elle l'est. |
| `dbg.keyframe(node, port, beat, value)` | Ajoute une image clé ; crée la piste s'il le faut. |
| `dbg.select_keyframe(node, port, index)` | Sélectionne une image clé. |
| `dbg.keyframe_beats(node, port)` | Rend les battements des images clés d'une piste. |
| `dbg.keyframe_values(node, port)` | Rend leurs valeurs, dans le même ordre. |
| `dbg.wave(lane, shape, start, beats, cycles, amplitude, offset)` | Écrit une onde dans une piste, comme **Créer un LFO...**. |
| `dbg.lane_range(node, port)` | Rend les valeurs basse et haute d'une piste. |
| `dbg.loop_region()` | Dit si la boucle est active, et rend son début et sa fin. Avec deux battements, la pose et l'allume. |
| `dbg.chord_span(name)` | Rend le début et la fin d'un accord. |
| `dbg.chord_active(name)` | Dit si un accord est en cours. |
| `dbg.chord_has_scene(name)` | Dit si un accord a retenu les zones de projection et la caméra. |
| `dbg.rename_chord(from, to)` | Renomme un accord. |
| `dbg.scene_capture(chordName)` | Retient dans un accord les zones de projection et la caméra du moment. |
| `dbg.scene_apply(chordName)` | Applique les zones et la caméra retenues par un accord. |
| `dbg.timeline_point(beat)` | Rend le point de l'écran d'un battement sur la règle. |
| `dbg.chord_point(name, beat)` | Rend le point de l'écran d'un accord. |
| `dbg.lane_point(node, port, beat, value)` | Rend le point de l'écran d'une valeur sur une piste. |
| `dbg.record_start()` | Commence un enregistrement. |
| `dbg.record_stop()` | Arrête l'enregistrement. |
| `dbg.record_arm(node, port, replace)` | Arme une piste, comme **R**. Avec `true`, la prise remplace les images clés ; avec `false`, elle s'y ajoute. |
| `dbg.record_value(node, port, value, beat)` | Enregistre une valeur dans la prise en cours, à un battement donné. |
| `dbg.lane_value(node, port, beat)` | Rend la valeur d'une piste à un battement. |
| `dbg.timeline_stop()` | Arrête et revient au début, comme **[]**. |
| `dbg.timeline_test()` | Essai de `bbfx.timeline`. |
| `dbg.lanes()` | Rend les pistes de la Timeline et leur nombre d'images clés. |
| `dbg.timeline_view(beat, pixelsPerBeat)` | Place la vue de la Timeline : battement de gauche, pixels par battement. |
| `dbg.lane_mute(node, port, on)` | Coupe ou rétablit une piste. |
| `dbg.quantize(grid)` | Cale les images clés choisies sur une grille, en battements. |
| `dbg.hear_tempo(bpm)` | Donne un tempo au premier détecteur, comme s'il venait de l'entendre. |

## Le mode Performance

| Commande | Rôle |
|---|---|
| `dbg.performance_mode([on])` | Entre dans le mode Performance ou en sort ; sans argument, dit s'il est actif. |
| `dbg.mode(modeName)` | Change de mode : `design` ou `performance`. |
| `dbg.trigger_page(page)` | Va à une page de pads. |
| `dbg.trigger_page_add()` | Ajoute une page de pads. |
| `dbg.trigger_set_action(page, idx, action)` | Donne une action à un pad. |
| `dbg.trigger_set_macro(page, idx, actions)` | Donne une suite d'actions à un pad. |
| `dbg.trigger_give(page, idx, action)` | Donne une action à un pad comme son menu : il rend d'abord ce qu'il tenait. Un texte vide l'efface. |
| `dbg.trigger_fire(page, idx)` | Appuie sur un pad puis le relâche. |
| `dbg.trigger_momentary(page, idx, on)` | Rend un pad actif seulement tant qu'on appuie. |
| `dbg.trigger_active(page, idx)` | Dit si un pad est allumé. |
| `dbg.trigger_label(page, idx)` | Rend le mot écrit sur un pad. |
| `dbg.chord_capture(chord)` | Prend un instantané des valeurs dans un accord. |
| `dbg.macro_running()` | Dit si une macro est en cours. |
| `dbg.fader_assign(idx, nodeName, portName)` | Relie un fader à une entrée. |
| `dbg.fader_get(idx)` | Rend l'entrée reliée à un fader. |
| `dbg.fader(i, [part])` | Pousse un fader, de 0 à 1, puis rend son état : nœud, entrée, valeur. Sans seconde valeur, le fader ne bouge pas. Le premier porte le numéro 0. |
| `dbg.fader_auto()` | Relie les faders libres, comme le bouton Auto-assign. |
| `dbg.crossfade_capture(side)` | Enregistre la scène sur le côté A ou B du fondu. |
| `dbg.crossfade_preset(side, preset)` | Met un preset sur le côté A ou B du fondu. |
| `dbg.crossfade_set(pos)` | Place le curseur du fondu, de 0 (A) à 1 (B). |
| `dbg.crossfade_auto(beats)` | Lance un fondu sur un nombre de battements. |
| `dbg.crossfade_pos()` | Rend la position du fondu. |
| `dbg.crossfading()` | Dit si un fondu automatique est en cours. |
| `dbg.wheel()` | Rend les presets de la roue. |
| `dbg.wheel_add(preset)` | Ajoute un preset à la roue. |
| `dbg.wheel_remove(preset)` | Retire un preset de la roue. |
| `dbg.wheel_fire(idx)` | Lance le preset d'une place de la roue. |
| `dbg.bind_key(node, key)` | Relie une touche du clavier à un nœud, comme le Rack d'effets. |
| `dbg.panic_all()` | Fait PANIC ALL : remet au repos déformations, raccords, DMX et partage d'image. |
| `dbg.perf_layout()` | Rend la place à l'écran de chaque élément du mode Performance. |
| `dbg.level_bars()` | Rend les cinq barres de niveau du mode Performance, de l'infra à l'air. |
| `dbg.trigger_action(action)` | Exécute une action de pad, écrite en texte. |

## Le panneau Set

| Commande | Rôle |
|---|---|
| `dbg.set_list([set])` | Lit ou remplace la liste des segments, en JSON. |
| `dbg.set_save(path)` | Enregistre la liste dans un fichier. |
| `dbg.set_keep([path])` | Choisit le fichier où la liste est gardée ; sans argument, le fichier habituel. |
| `dbg.set_play([from])` | Lance le set, au début ou à partir d'un segment. |
| `dbg.set_stop()` | Arrête le set. |
| `dbg.set_step(direction)` | Passe au segment suivant (1) ou précédent (-1). |
| `dbg.set_state()` | Rend l'état du set : numéro du segment, lecture en cours, battements écoulés, puis les parts d'image tenue et de noir du passage. |

## Le son

| Commande | Rôle |
|---|---|
| `dbg.audio_feed(amplitude, hertz)` | Envoie un son pur aux nœuds audio, sans micro : force et fréquence. |
| `dbg.mic([what])` | Dit si le micro écoute. Avec `off`, l'éteint ; avec `plugged`, fait comme si on venait d'en brancher un. |
| `dbg.speaker([what])` | Dit si la sortie du morceau est ouverte. Avec `off`, la ferme ; avec `plugged` ou `unplugged`, fait comme si on venait de la brancher ou de la débrancher. |
| `dbg.music_device([name])` | Rend les sorties son du PC. Avec un nom, choisit celle du morceau ; un nom vide rend celle du système. |
| `dbg.audio_received()` | Nombre d'échantillons de son reçus. S'il grandit, le son arrive. |

## Le MIDI

| Commande | Rôle |
|---|---|
| `dbg.midi_devices()` | Rend les entrées MIDI branchées. |
| `dbg.midi_open(index)` | Ouvre une entrée MIDI. |
| `dbg.midi_close(index)` | Ferme une entrée MIDI. |
| `dbg.midi_device(id)` | Rend le nom d'une entrée MIDI. |
| `dbg.midi_ports([inputs], [outputs])` | Remplace les appareils par des appareils d'essai ; sans argument, revient aux vrais. |
| `dbg.midi_beat(port, bpm)` | Un appareil d'essai bat la mesure à ce tempo, dans son propre fil ; 0 l'arrête. |
| `dbg.midi_in(port, elapsed, status, data1, data2)` | Fait arriver un message sur un appareil d'essai. |
| `dbg.midi_refuse(on)` | Essai : les appareils d'essai refusent de s'ouvrir, comme pris par un autre programme. |
| `dbg.midi_steady_name(name)` | Rend le nom d'un appareil sans les numéros ajoutés par le système. |
| `dbg.midi_inject(channel, status, data1, data2)` | Fait comme si un message MIDI venait d'arriver. |
| `dbg.midi_poll()` | Rend les messages reçus pendant cette image. |
| `dbg.midi_monitor(on)` | Écrit les messages reçus dans le terminal. |
| `dbg.midi_activity(on)` | Ouvre ou ferme le panneau Activité MIDI, qui relève les messages. |
| `dbg.midi_logged()` | Nombre de messages relevés par le panneau Activité MIDI. |
| `dbg.midi_note_down(channel, note)` | Dit si une note est tenue. |
| `dbg.midi_send(channel, status, data1, data2)` | Envoie un message MIDI. |
| `dbg.midi_send_cc(outDev, ch, cc, value)` | Envoie un contrôleur MIDI. |
| `dbg.midi_sent()` | Rend les messages envoyés aux appareils d'essai. |
| `dbg.midi_clock_start(nodeName, bpm)` | Fait d'un MidiOutputNode l'horloge maître. |
| `dbg.midi_clock_stop(nodeName)` | Arrête cette horloge. |
| `dbg.midi_clock_status(nodeName)` | Écrit l'état de cette horloge. |
| `dbg.midi_learn_fader(faderIndex)` | Attend un geste sur l'appareil pour le relier à un fader. |
| `dbg.midi_learn_trigger(trigIndex)` | Attend un geste sur l'appareil pour le relier à un pad. |
| `dbg.midi_learn_port(nodeName, portName)` | Attend un geste sur l'appareil pour le relier à une entrée. |
| `dbg.midi_learn_cancel()` | Annule l'attente. |
| `dbg.midi_bindings()` | Nombre de liaisons MIDI ; les écrit dans le terminal. |
| `dbg.midi_bindings_json([text])` | Lit ou remplace les liaisons, en JSON. |
| `dbg.midi_clear_bindings()` | Retire toutes les liaisons MIDI. |
| `dbg.midi_replace(text)` | Remplace les liaisons par celles d'un texte JSON, comme **Charger un mapping**. S'annule. |

## Les manettes et les liaisons

| Commande | Rôle |
|---|---|
| `dbg.gamepad_plug(on)` | Branche ou débranche une manette simulée, pour essai. |
| `dbg.gamepad_move(name, value)` | Bouge une commande de la manette simulée : `leftStickX`, `buttonA`… De -1 à 1 pour un stick, 0 ou 1 pour un bouton. |
| `dbg.gamepad_count([again])` | Rend le nombre de manettes connues. Avec `true`, refait la recherche. |
| `dbg.gamepad_profile(path)` | Applique des liaisons de manette, par leur fichier. |
| `dbg.learn_start(node, port)` | Attend un geste pour relier une commande à une entrée, comme **Lier** dans le panneau Liaisons. |
| `dbg.content_add(type, value [, object])` | Pose un contenu, ou un nœud de cette sorte, sur un objet, comme un dépôt à la souris. |
| `dbg.music_tap(seconds)` | Un coup du bouton **Tap** du panneau Musique, à cet instant du morceau en secondes. |
| `dbg.learn_pending()` | Dit si le panneau Liaisons attend un geste. |
| `dbg.learn_clear()` | Annule l'attente et efface toutes les liaisons du panneau Liaisons. |
| `dbg.rack_learn_gamepad(node)` | Attend un bouton de manette pour un nœud, comme **G** dans le Rack d'effets. |
| `dbg.rack_learn_key(node)` | Attend une touche du clavier pour un nœud, comme **K** dans le Rack d'effets. |
| `dbg.rack_learning()` | Dit si le Rack d'effets attend une touche ou un bouton. |
| `dbg.console_run([line])` | Exécute une ligne dans la console à l'image suivante. Sans argument, rend ce que la console a écrit en dernier. |
| `dbg.in_address(text)` | Rend un texte tel qu'il s'écrit dans une adresse. |

## OSC et Art-Net

| Commande | Rôle |
|---|---|
| `dbg.osc_send(dest, address, value)` | Envoie un message OSC avec un nombre décimal. |
| `dbg.osc_send_int(port, address, value)` | Envoie un message OSC avec un nombre entier. |
| `dbg.osc_send_group(port, addresses, value)` | Envoie le même nombre à plusieurs adresses OSC, dans un seul groupe (`#bundle`). |
| `dbg.osc_send_raw(port, bytes)` | Envoie ces octets tels quels à un port OSC. |
| `dbg.osc_waiting(port)` | Rend le nombre de messages OSC reçus sur un port et pas encore lus. |
| `dbg.udp_port_free(port)` | Dit si un port UDP est libre sur cet ordinateur. |
| `dbg.udp_port_hold(port)` | Essai : occupe un port UDP, comme le ferait un autre logiciel. 0 le rend. |
| `dbg.artnet_send(ip, universe, …)` | Montre dans le terminal le paquet Art-Net de ces canaux, de 0 à 1. N'envoie rien. |
| `dbg.artnet_quick_assign(nodeName)` | Relie d'un coup les canaux d'un ArtnetOutputNode à l'analyse du son. Il faut un AudioAnalyzerNode. |

## Les sorties

| Commande | Rôle |
|---|---|
| `dbg.output_add(w, h)` | Ajoute une sortie et rend son numéro. |
| `dbg.output_remove(id)` | Retire une sortie. |
| `dbg.output_list()` | Écrit la liste des sorties. |
| `dbg.outputs()` | Rend la liste des sorties. |
| `dbg.output_state(id)` | Rend l'état complet d'une sortie. |
| `dbg.output_open(w, h)` | Ouvre la sortie simple, d'une taille donnée. |
| `dbg.output_close()` | Ferme la sortie simple. |
| `dbg.output_fullscreen()` | Met la sortie simple en plein écran, ou en revient. |
| `dbg.output_resolution(w, h)` | Change la taille de la sortie simple. |
| `dbg.output_size(id, w, h)` | Change la taille d'une sortie. |
| `dbg.output_rect(id)` | Rend la place de la fenêtre d'une sortie sur les écrans. |
| `dbg.output_cover(id)` | Met une sortie en plein écran. |
| `dbg.output_monitor(id, index)` | Place une sortie sur un écran. |
| `dbg.output_share(id, name)` | Partage l'image d'une sortie sous un nom ; un nom vide arrête. Sans effet : le partage d'image n'est pas inclus. |
| `dbg.output_warp(id, tl_x, tl_y, tr_x, tr_y, bl_x, bl_y, br_x, br_y)` | Place les quatre coins de l'image d'une sortie. |
| `dbg.output_warp_reset(id)` | Remet les coins à leur place. |
| `dbg.output_warp_panic()` | Remet les coins de toutes les sorties à leur place. |
| `dbg.output_blend(id, left, right, top, bottom, gamma)` | Règle les bords fondus d'une sortie. |
| `dbg.output_blend_reset(id)` | Retire les bords fondus. |
| `dbg.output_gridwarp(id, row, col, x, y)` | Déplace un point de la grille d'une sortie. |
| `dbg.output_gridwarp_reset(id)` | Remet la grille à plat. |
| `dbg.wizard_start(slotId)` | Commence le calage en quatre clics. |
| `dbg.wizard_click(nx, ny)` | Pose un coin pendant le calage. |
| `dbg.wizard_cancel()` | Abandonne le calage. |
| `dbg.wizard_state()` | Écrit l'état du calage dans le terminal. |
| `dbg.calibrating()` | Rend le nombre de coins déjà posés, ou -1 si aucun calage n'est en cours. |
| `dbg.output_click(id, x, y)` | Clique dans la fenêtre d'une sortie : numéro, puis place de 0 à 1 depuis le haut à gauche. |
| `dbg.output_escape(id)` | Appuie sur Échap dans la fenêtre d'une sortie. |
| `dbg.zone_add(name, x, y, w, h)` | Ajoute une zone à la fenêtre Zones de projection et rend son numéro. |
| `dbg.zone_remove(id)` | Retire une zone. |
| `dbg.zone_assign(zoneId, outputSlotId)` | Relie une zone à une sortie. |
| `dbg.zone_camera(id, on, x, y, z, yaw, pitch, fov)` | Donne sa caméra à une zone, ou la lui retire : numéro, oui ou non, place, tour, inclinaison, angle de vue. |
| `dbg.zone_list()` | Écrit la liste des zones. |
| `dbg.zone_output(zone)` | Rend la sortie d'une zone : -1 si elle n'en a pas, -2 si la zone n'existe pas. |
| `dbg.surface_add(x, y, w, h)` | Ajoute une zone au plan, comme son bouton : coin gauche, coin haut, largeur, hauteur, de 0 à 1. |
| `dbg.surface_plan()` | Rend la place du plan des surfaces à l'écran : x, y, largeur, hauteur. |
| `dbg.surface_reset()` | Retire toutes les zones, comme **Tout réinitialiser**. |
| `dbg.surface_background(path)` | Pose une image de fond sur le plan ; un texte vide la retire. |
| `dbg.surface_json()` | Rend le plan des surfaces en JSON. |
| `dbg.surface_chords()` | Rend les accords proposés par **Prendre la scène** de la fenêtre Zones de projection. |
| `dbg.master_view()` | Ouvre ou ferme la fenêtre Toutes les sorties. |
| `dbg.screens()` | Rend les écrans branchés. |
| `dbg.shown_images()` | Rend l'image envoyée aux sorties et l'image affichée. |
| `dbg.spout_enable(slotId, [name])` | Allume le partage d'image d'une sortie. Sans effet, pour la même raison. |
| `dbg.spout_disable(slotId)` | Arrête ce partage. |
| `dbg.ndi_status()` | Écrit l'état de l'envoi NDI. |
| `dbg.texture_receiver_test()` | Essai : dit quel moyen de partage d'image est actif. |
| `dbg.output_color(id, x, y)` | Rend la couleur d'un point de l'image projetée, de 0 à 1 depuis le haut à gauche. |
| `dbg.output_shot(id, path)` | Enregistre dans un fichier PNG l'image projetée par une sortie. |
| `dbg.blend_pairs(given)` | Rend les paires d'écrans côte à côte que relierait **Bords fondus automatiques**. |
| `dbg.surface_picture(path)` | Donne son image de fond au plan des surfaces. |
| `dbg.surface_width([meters])` | Rend ou change la largeur du plan des surfaces, en mètres. |

## Les panneaux, le clavier et la souris

| Commande | Rôle |
|---|---|
| `dbg.show_panel(name, on)` | Ouvre ou ferme un panneau. |
| `dbg.panel_visible(name)` | Dit si un panneau est ouvert. |
| `dbg.focus_panel(name)` | Donne le clavier à un panneau. |
| `dbg.on_panel(name, x, y)` | Dit si un point tombe sur la partie visible d'un panneau. |
| `dbg.palette_find(text)` | Rend ce que la palette de commandes trouve pour un texte. |
| `dbg.palette_run(text)` | Lance la première commande que la palette trouve pour un texte. |
| `dbg.popup_open()` | Dit si un menu ou une fenêtre surgissante est ouvert. |
| `dbg.press(key, [modifiers], [place])` | Appuie sur une touche, avec ou sans Ctrl, Maj ou Alt. |
| `dbg.push_item(panel, item [, inside])` | Appuie sur un bouton ou une case d'un panneau, d'après son libellé anglais. |
| `dbg.hold_key(key, down)` | Tient une touche, ou la relâche. |
| `dbg.hold_shift(down)` | Tient ou relâche la touche Maj. |
| `dbg.dock(panel [, beside, place])` | Range un panneau en onglet à côté d'un autre, ou le détache. |
| `dbg.mouse(x, y, down, [button])` | Place la souris, bouton appuyé ou non : le gauche, ou le droit avec 1. |
| `dbg.mouse_wheel(steps)` | Tourne la molette. |
| `dbg.type_text(text)` | Tape un texte dans le champ qui a la main. |
| `dbg.mouse_state()` | Rend la position de la souris, l'état du bouton gauche et la fenêtre survolée. |
| `dbg.ui_state()` | Rend l'état des panneaux et des outils. |
| `dbg.toast_showing(text)` | Dit si un message passager contient ce texte. |
| `dbg.toast_clear()` | Efface les messages passagers. |
| `dbg.close_window()` | Demande la fermeture de la fenêtre. |
| `dbg.setting(name, value)` | Change une préférence : `viewportScale`, `adaptiveScale`, `fontSize`, `communityCacheTTL` ou `defaultBPM`. |
| `dbg.user_folder(name)` | Rend le chemin d'un dossier de l'utilisateur. |
| `dbg.user_dir_overridden()` | Dit si `BBFX_USER_DIR` déplace les dossiers de l'utilisateur. |
| `dbg.is_openable_link(url)` | Dit si un lien peut être ouvert (http et https seulement). |
| `dbg.panel_rect(name)` | Rend la place et la taille d'un panneau. |
| `dbg.panels()` | Rend les noms des panneaux qu'on peut ouvrir, en anglais. |
| `dbg.panel_front(panel)` | Dit si un panneau est vu, et non caché derrière un onglet. |
| `dbg.front_window()` | Rend la fenêtre dessinée par-dessus les autres : son nom, puis ses bords gauche et droit. |
| `dbg.question()` | Rend le nom de la question affichée par-dessus tout le reste, ou un texte vide. |
| `dbg.read_text()` | Relève les textes que montre l'interface à l'image suivante. |
| `dbg.shown_text()` | Rend les textes relevés par `read_text`, deux images plus tard. |
| `dbg.toast(text [, kind])` | Affiche un message passager ; `error` en fait une erreur. |
| `dbg.font_size()` | Rend la taille du texte de l'interface. |

## L'export

| Commande | Rôle |
|---|---|
| `dbg.export_start(folder, width, height, fps, seconds)` | Lance l'export : dossier, taille, images par seconde, durée. |
| `dbg.export_stop()` | Arrête l'export. |
| `dbg.exporting()` | Dit si un export est en cours. |
| `dbg.export_frames()` | Nombre d'images écrites. |
| `dbg.export_error()` | Rend l'erreur de l'export, ou un texte vide. |
| `dbg.export_part({ target, width, height, fps, from, to, loop })` | Exporte une partie : fichier ou dossier, taille, images par seconde, début et fin en battements. Un nom en `.mp4` fait une vidéo. |
| `dbg.export_total()` | Rend le nombre d'images à faire. |
| `dbg.replay([beat] [, perSecond])` | Rejoue la musique et la scène depuis un battement, à pas fixe, comme un export : deux passages donnent la même image. Sans battement, revient au direct. |
| `dbg.replaying()` | Dit si la partie se joue à pas fixe : un export, ou `dbg.replay`. |
| `dbg.ffmpeg()` | Rend l'emplacement de ffmpeg, vide s'il manque. |

## Les plugins et la communauté

| Commande | Rôle |
|---|---|
| `dbg.plugin_scan()` | Relit les dossiers de plugins. |
| `dbg.plugin_list()` | Rend la liste des plugins. |
| `dbg.plugin_info(id)` | Rend la fiche d'un plugin. |
| `dbg.plugin_validate(path)` | Contrôle le manifeste d'un dossier de plugin. |
| `dbg.plugin_user_dir()` | Rend le dossier des plugins de l'utilisateur. |
| `dbg.plugin_load(id)` | Charge un plugin. |
| `dbg.plugin_enable(id)` | Active un plugin. |
| `dbg.plugin_disable(id)` | Désactive un plugin. |
| `dbg.plugin_unload(id)` | Décharge un plugin. |
| `dbg.plugin_log(id)` | Rend les messages d'un plugin. |
| `dbg.plugin_sandbox_violation(id, detail)` | Essai : note un accès interdit au nom d'un plugin. |
| `dbg.plugin_test_permissions()` | Essai : contrôle que `bbfx.fs`, `bbfx.json`, `bbfx.http` et `bbfx.websocket` sont là. |
| `dbg.plugin_new_wizard(id, type)` | Crée un plugin à partir d'un modèle. |
| `dbg.plugin_hotreload_trigger()` | Relit les plugins modifiés. |
| `dbg.plugin_export_subgraph(id, name)` | Essai : écrit un plugin de nœuds, sans aucun nœud dedans. Pour les tiens : **Fichier > Exporter en plugin**. |
| `dbg.plugin_export_scene(id)` | Essai : écrit un plugin de scène, sans scène dedans. |
| `dbg.plugin_export_output(id)` | Essai : écrit un plugin de sorties, sans sortie dedans. |
| `dbg.community_refresh()` | Relit le catalogue en ligne. |
| `dbg.community_search(q)` | Cherche dans le catalogue. |
| `dbg.community_load_json(path)` | Charge un catalogue depuis un fichier. |
| `dbg.community_size()` | Nombre de plugins du catalogue. |
| `dbg.github_auth()` | Commence la connexion à GitHub. |
| `dbg.github_publish_dry_run(pluginId)` | Dit si tu es connecté à GitHub. Ne contrôle pas le plugin, ne prépare rien et n'envoie rien. |
| `dbg.install_refusal(url, sha256)` | Dit pourquoi un plugin de la galerie en ligne serait refusé. |
| `dbg.install_question([name])` | Essai : pose la question d'une installation pour un plugin de ce nom, sans rien installer. Rend le nom de celui dont on parle. |
| `dbg.favorite(type, name)` | Ajoute un contenu aux favoris de l'Asset Browser, ou l'en retire. Rend le chemin de leur fichier. |

## Un show sur plusieurs PC

| Commande | Rôle |
|---|---|
| `dbg.link_lead()` | Conduit le show : les autres PC suivent celui-ci. Rend le code à donner. |
| `dbg.link_join(address, [code])` | Rejoint le PC qui conduit : son adresse, et le code la première fois. |
| `dbg.link_stop()` | Quitte le show partagé. |
| `dbg.link_state()` | Rend l'état : rôle, code, PC trouvés, PC qui suivent, écart. |
| `dbg.link_look(on)` | Cherche les PC du réseau. |
| `dbg.link_name(name)` | Donne un nom à ce PC. |
| `dbg.link_fader(index, on)` | Partage un fader, ou cesse de le partager. |
| `dbg.link_dismiss(client)` | Renvoie un PC qui suit. |
| `dbg.link_forget()` | Oublie tous les PC déjà acceptés. |
| `dbg.link_friends([text])` | Rend la liste des PC déjà acceptés, telle que les réglages la gardent. Avec un texte, la remplace d'abord. |
| `dbg.link_notes()` | Rend les messages du panneau **Réseau**. |
| `dbg.link_mute(on)` | Essai : coupe la liaison sans la fermer. |
| `dbg.link_version(version)` | Essai : annonce une autre version. |
| `dbg.link_skew(seconds)` | Essai : décale l'horloge de ce PC. |
| `dbg.link_hush(on)` | Essai : cesse de donner l'heure, la liaison restant ouverte. |
| `dbg.link_settings([text])` | Essai : rend ce que le show partagé garde dans les réglages, ou le relit. |
| `dbg.greeting_read(line)` | Essai : dit si l'accueil d'un serveur est accepté. |

## Les commandes à distance

| Commande | Rôle |
|---|---|
| `dbg.remote_set(on, [password], [full])` | Ouvre ou ferme les commandes à distance, avec le mot de passe et l'accès complet. |
| `dbg.remote_open()` | Dit si les commandes à distance sont ouvertes. |
| `dbg.remote_visitors()` | Rend les programmes reliés. |
| `dbg.remote_dismiss(client)` | Renvoie un programme relié. |
| `dbg.visitor(password, [from])` | Essai : relie un programme d'essai. |
| `dbg.visitor_say(index, text, [unsignedLine])` | Essai : fait parler le programme d'essai. |
| `dbg.visitor_state(index)` | Essai : rend ce que le programme d'essai a reçu. |
| `dbg.visitors_leave()` | Essai : fait partir les programmes d'essai. |

## Le réseau

| Commande | Rôle |
|---|---|
| `dbg.http_get_sync(url)` | Lit une adresse web et attend la réponse. |
| `dbg.http_pump()` | Traite les réponses arrivées. |
| `dbg.http_wait_idle([secs])` | Attend la fin des lectures en cours. |
| `dbg.http_sha256(path)` | Calcule l'empreinte SHA-256 d'un fichier. |

## La langue

| Commande | Rôle |
|---|---|
| `dbg.language([code])` | Rend la langue affichée. Avec un code (`fr`, `en`), passe à cette langue. |
| `dbg.languages()` | Rend les langues disponibles : code et nom. |
| `dbg.language_for(wanted)` | Rend la langue que BBFx prendrait sur un PC qui demande celles-ci, dans l'ordre : `"de-DE,fr-FR"`. |
| `dbg.language_folder(folder)` | Lit les traductions dans un autre dossier, pour essai. |
| `dbg.tr(english)` | Traduit un texte de l'interface dans la langue affichée. |
| `dbg.tr_label(english)` | Traduit un libellé ImGui et lui garde son identifiant anglais. |
| `dbg.tr_keys(keys)` | Traduit un raccourci : `Ctrl+Shift+Z` devient `Ctrl+Maj+Z`. |
| `dbg.same_id(english)` | Dit si un libellé garde le même identifiant ImGui une fois traduit. |
| `dbg.node_name(type)` | Rend le nom affiché d'une sorte de nœud. |
| `dbg.port_name(type, port)` | Rend le nom affiché d'une entrée, d'une sortie ou d'un réglage. |
| `dbg.port_help(type, port)` | Rend l'aide affichée d'une entrée, d'une sortie ou d'un réglage. |
| `dbg.choice_name(type, value)` | Rend le nom affiché d'un choix dans une liste. |
| `dbg.find_types(text)` | Rend les sortes de nœuds que trouve la recherche, avec les mots des deux langues. |
| `dbg.untranslated([watch])` | Rend les textes affichés sans traduction. Avec `true`, commence à les relever. |
| `dbg.missing_glyphs(text)` | Rend les caractères d'un texte que la police ne sait pas dessiner. |

## L'assistant et ses outils

| Commande | Rôle |
|---|---|
| `dbg.assistant` | Table des commandes de l'assistant, décrites ci-dessous. |
| `dbg.assistant.state()` | Rend l'état de l'assistant : fournisseur, réponse en cours, messages, erreur. |
| `dbg.assistant.play(steps)` | Écrit d'avance la réponse du fournisseur d'essai : `say`, `tool`, `wait`, `fail`. Aucun abonnement n'est consommé. |
| `dbg.assistant.ask(text)` | Pose une question, comme le champ du panneau. |
| `dbg.assistant.stop()` | Arrête la réponse en cours et ce qu'elle a lancé. |
| `dbg.assistant.new()` | Commence une conversation. |
| `dbg.assistant.open(id)` | Ouvre une conversation gardée. |
| `dbg.assistant.rename(id, title)` | Renomme une conversation. |
| `dbg.assistant.pin(id, on)` | Épingle une conversation, ou la libère. |
| `dbg.assistant.remove(id)` | Supprime une conversation. |
| `dbg.assistant.save(id)` | Enregistre une conversation dans un fichier texte et rend son emplacement. |
| `dbg.assistant.list([asked])` | Rend les conversations gardées, ou celles qui contiennent un texte. |
| `dbg.assistant.undo(group)` | Annule tout ce qu'une réponse a changé. |
| `dbg.assistant.continue_with(provider)` | Continue la conversation avec un autre fournisseur. |
| `dbg.assistant.check(provider [, with])` | Vérifie un fournisseur, comme le bouton **Vérifier**. |
| `dbg.assistant.forget_check()` | Oublie le résultat de la dernière vérification. |
| `dbg.assistant.models(provider)` | Rend les modèles qu'un fournisseur propose sur ce PC. |
| `dbg.assistant.settings(wanted)` | Change les réglages de l'assistant et les enregistre. |
| `dbg.assistant.settings_file()` | Rend l'emplacement du fichier de réglages. |
| `dbg.assistant.show(on)` | Ouvre ou ferme le panneau de l'assistant. |
| `dbg.assistant.is_shown()` | Dit si le panneau de l'assistant est ouvert. |
| `dbg.assistant.show_list(on)` | Montre ou cache la liste des conversations. |
| `dbg.assistant.show_settings()` | Ouvre les réglages à l'onglet **Assistant**. |
| `dbg.assistant.write(text)` | Met un texte dans le champ de question, sans l'envoyer. |
| `dbg.assistant.configuration()` | Rend la configuration à coller dans un autre programme d'IA. |
| `dbg.assistant.catalogue()` | Rend les noms des outils de l'assistant. |
| `dbg.assistant.has_page(page)` | Ouvre une page de la documentation dans BBFx et dit si elle existe. |
| `dbg.assistant.safe_address(url)` | Dit si l'adresse d'un service est acceptée : `https`, ou une adresse de ce PC. |
| `dbg.assistant.decode(text)` | Lit un texte JSON et rend une table. |
| `dbg.assistant.encode(value)` | Écrit une table en JSON. |
| `dbg.assistant.patience([seconds])` | Règle le temps laissé à Claude Code ou à Codex pour répondre à une vérification, en secondes : 60 sans nombre. |
| `dbg.tool(name, args [, conversation] [, client])` | Demande un outil de l'assistant et rend le numéro de la demande. |
| `dbg.tool_reply(number)` | Rend la réponse d'un outil, ou `nil` tant qu'il n'a pas fini. |
| `dbg.tool_waits_for_card(number)` | Dit si un outil attend ton accord sur une carte. |
| `dbg.tool_drop(number)` | Abandonne un outil demandé. |
| `dbg.cards()` | Rend les cartes affichées : titre, contenu, temps restant. |
| `dbg.card_answer(id, accepted)` | Accepte ou refuse une carte. |
| `dbg.card_patience(seconds)` | Change le temps d'attente d'une carte, en secondes. |
| `dbg.channel()` | Rend l'état de la boucle locale : ouverte, port, clé, fichiers. `key` est un secret : ne l'écris nulle part. |
| `dbg.assistant.find(provider)` | Cherche le programme de ce fournisseur et rend son chemin, sans rien lancer. |
| `dbg.assistant.pieces(line)` | Rend les morceaux d'une ligne de réponse mise en forme : texte, lien ou italique. |
| `dbg.assistant.cells(line)` | Rend les cases d'une ligne de tableau. |

## Les essais

| Commande | Rôle |
|---|---|
| `dbg.test()` | Lance la suite d'essais interne et rend le nombre d'échecs. |
| `dbg.run_ui_tests([filter])` | Lance les essais d'interface, tous ou ceux qui contiennent un texte. |
| `dbg.ui_tests_result()` | Rend le résultat des essais d'interface. |
| `dbg.each_frame(step)` | Appelle une fonction à chaque image. |
| `dbg._each_frame` | Usage interne : la fonction donnée à `each_frame`. |
| `dbg.quit(code)` | Ferme le programme avec un code de retour. |
| `dbg.expect_verdict()` | Annonce qu'un script d'essai rendra un verdict. |
| `dbg.frame_errors()` | Rend les erreurs survenues pendant les images. |
| `dbg.forget_errors(text)` | Oublie les erreurs qui contiennent un texte. |
| `dbg.keep_running()` | Garde le programme ouvert à la fin d'un script. |
| `dbg.is_running()` | Dit si le programme tourne encore. |
| `dbg.crash()` | Provoque un arrêt brutal, pour essayer la récupération. |
| `dbg.update_cost(name, count, [port])` | Mesure la durée de calcul d'un nœud. |
| `dbg.debug_build` | Vrai si le programme est une version Debug. Ce n'est pas une fonction. |
| `dbg.version()` | Rend la version du programme. |
| `dbg.lua_eval(code)` | Exécute une ligne de Lua. |
| `dbg.help()` | Écrit la liste des commandes principales. |
| `dbg.console_complete(line)` | Complète une ligne comme la touche Tab ; rend la ligne et le nombre de choix. |
| `dbg.noise_test()` | Essai de `bbfx.noise`. |
| `dbg.noise_gpu_test()` | Essai du bruit calculé par la carte graphique. |
| `dbg.sdf_test()` | Essai de `bbfx.sdf`. |
| `dbg.fractal_test(type)` | Essai de `bbfx.fractals`. |
| `dbg.lsystem_test()` | Essai de `bbfx.lsystem`. |
| `dbg.rtt_test()` | Essai du rendu dans une texture. |
| `dbg.fb_save_test(path)` | Essai de l'enregistrement d'image. |
| `dbg.media_video(path)` | Ouvre une vidéo avec `bbfx.media`. |
| `dbg.images_load(path)` | Ouvre une image avec `bbfx.images`. |
| `dbg.sequences_load(dir, pattern, s, e)` | Ouvre une suite d'images avec `bbfx.sequences`. |
| `dbg.models_import(path)` | Importe un objet 3D avec `bbfx.models`. |
| `dbg.perf_report()` | Rend les mesures de la fenêtre Performances. |
| `dbg.perf_detail(wanted)` | Demande ou arrête la mesure détaillée. |
| `dbg.perf_clear()` | Oublie les mesures. |
| `dbg.compiler_threads()` | Nombre de shaders que la carte graphique prépare à côté de l'image. 0 = aucun, c'est le réglage de BBFx ; -1 = la carte ne le dit pas. |
| `dbg.graphics_memory()` | Rend la mémoire graphique prise par BBFx, en mégaoctets. |
| `dbg.prepare_graphics()` | Refait la préparation du premier démarrage. |
| `dbg.programs_recalled()` | Rend le nombre de programmes graphiques repris du lancement d'avant. |
| `dbg.steady()` | Rend l'horloge du PC, en secondes. |
| `dbg.other_load()` | Rend la part du processeur prise par les autres programmes, de 0 à 1. |
| `dbg.settings_path()` | Rend l'emplacement du fichier de réglages. |
| `dbg.fault(kind)` | Provoque un arrêt brutal, par une adresse interdite ou par `abort`. |
| `dbg.break_frame()` | Provoque une erreur au milieu du dessin de l'interface. |

## La caméra en direct

| Commande | Rôle |
|---|---|
| `dbg.camera` | La table des commandes ci-dessous. |
| `dbg.camera.pretend(wanted)` | Remplace les caméras du PC par une ou deux caméras d'essai, dessinées par BBFx. `false` rend celles du PC. |
| `dbg.camera.plug(name, on)` | Branche ou débranche une caméra d'essai. |
| `dbg.camera.refuse([why])` | Fait échouer l'ouverture des caméras d'essai, avec ce message. |
| `dbg.camera.room(wanted)` | Règle la pièce filmée par la caméra d'essai : lumière, couleur du fond, temps d'ouverture. |
| `dbg.camera.person([x] [, y] [, size])` | Place quelqu'un devant la caméra d'essai. Sans valeur, la pièce est vide. |
| `dbg.camera.outline(columns, rows [, shape])` | Rend la part de chaque case que cette personne couvre, pour juger une silhouette. |
| `dbg.camera.opened()` | Rend le nombre d'ouvertures d'une caméra d'essai. |
| `dbg.camera.state()` | Rend les caméras trouvées, l'accord donné, celles qui filment, et si la question est à l'écran. |
| `dbg.camera.answer(yes)` | Répond à la question de la caméra, comme ses boutons. |
| `dbg.camera.node(name)` | Dit ce que montre un nœud **Caméra en direct** : rien, le film ou la caméra. Rend aussi son retard. |
| `dbg.camera.files_since_start()` | Rend les images et vidéos écrites par BBFx depuis son lancement. |
| `dbg.camera.sent()` | Rend le nombre d'envois faits sur Internet. |

## Les appareils de lumière et le pupitre

| Commande | Rôle |
|---|---|
| `dbg.light` | La table des commandes ci-dessous. Celles qui règlent un envoi refusent toute autre adresse que ce PC. |
| `dbg.light.fixtures()` | Rend les nœuds d'appareils : modèle, mode, nombre, univers, canal, nombre de canaux, erreur. |
| `dbg.light.lamps(nodeName)` | Rend, pour chaque appareil d'un nœud, ce qui lui est demandé, son adresse et où en sont ses moteurs. |
| `dbg.light.cells(nodeName)` | Rend les cellules d'un nœud d'appareils, à leur place dans la scène. |
| `dbg.light.output(nodeName)` | Rend ce qu'un nœud donne à dessiner : faisceaux, panneaux, tubes et cellules. |
| `dbg.light.library([words])` | Rend les fiches de la bibliothèque, ou celles qui répondent à ces mots. |
| `dbg.light.profile(id)` | Rend une fiche entière, ou rien et la raison. |
| `dbg.light.import(path)` | Lit un fichier d'appareils, comme **Importer un fichier**. Rend l'erreur ; elle est vide si tout va bien. |
| `dbg.light.place_rig()` | Pose l'installation qui vient d'être lue. |
| `dbg.light.patch()` | Rend le parc comme le montre le panneau Lumières : adresses, univers, appareils qui prennent les mêmes canaux, watts et poids. |
| `dbg.light.taken_twice(universe)` | Rend les canaux d'un univers que deux groupes prennent, ceux que la grille encadre. |
| `dbg.light.sheet([separator])` | Rend la feuille de patch, en texte. Séparateur : `,` d'office, ou `;`. |
| `dbg.light.number(universe)` | Donne des adresses fixes à tout le parc, l'une après l'autre, à partir de cet univers. |
| `dbg.light.keep_addresses()` | Rend fixes les adresses données par BBFx. |
| `dbg.light.automatic()` | Laisse BBFx choisir toutes les adresses. |
| `dbg.light.show_tab(tab)` | Ouvre le panneau Lumières sur un onglet : `rig`, `map` ou `boxes`. `library` ouvre la bibliothèque. |
| `dbg.light.play(action [, byHand])` | Fait un geste du pupitre, comme un pad ou la partition. Avec `true`, comme fait à la main : il entre dans une prise. |
| `dbg.light.desk([{ … }])` | Rend l'état du pupitre ; avec une table, règle d'abord ce qu'elle nomme : `master`, `blackout`, `frozen`, `flash`, `limit`, `located`, `lamp`. |
| `dbg.light.looks()` | Rend les noms des états lumineux du projet. |
| `dbg.light.look()` | Rend le nom du dernier état rappelé. |
| `dbg.light.store_look(name)` | Enregistre l'état lumineux du moment sous ce nom. |
| `dbg.light.remove_look(name)` | Retire un état. |
| `dbg.light.rename_look(from, to)` | Renomme un état ; les pads, la partition et la Timeline suivent. |
| `dbg.light.look_travel(look [, travel])` | Rend le sens dans lequel le fondu d'un état parcourt la scène ; avec un second nom, le change. |
| `dbg.light.rig()` | Rend la partie `rig` du projet, telle qu'elle serait enregistrée. |
| `dbg.light.universes()` | Rend les univers remplis par le projet. |
| `dbg.light.shown(universe)` | Rend les 512 valeurs d'un univers, de 0 à 255. |
| `dbg.light.value(universe, channel)` | Rend la valeur d'un canal, de 0 à 255. |
| `dbg.light.owner(universe, channel)` | Dit quel nœud commande un canal. |
| `dbg.light.clashes()` | Rend les canaux commandés par deux nœuds à la fois. |
| `dbg.light.routes([{ { universe, protocol, address, remote, priority, enabled }, … }])` | Rend les boîtiers et ce qu'ils ont reçu ; avec une table, les remplace. |
| `dbg.light.consent()` | Dit si l'envoi est accordé à ce projet, si la question est à l'écran, et pourquoi rien ne part. |
| `dbg.light.allow(on)` | Donne ou retire l'accord d'envoi, sans fenêtre. Refusé si un boîtier du panneau Lumières est hors de ce PC. |
| `dbg.light.press_send()` | Appuie sur le bouton d'envoi du panneau Lumières. |
| `dbg.light.received(protocol, universe)` | Écoute un univers et rend ses 512 valeurs, ou rien si personne n'envoie. |
| `dbg.light.sources()` | Rend ceux qui envoient de la lumière à ce PC. |
| `dbg.light.boxes()` | Rend les boîtiers qui ont répondu à la recherche. |
| `dbg.light.measure(on)` | Commence ou arrête la mesure du temps de chaque nœud, sans ouvrir la fenêtre Performances. |
| `dbg.layer(nodeName, { lamps, columns, rows, lines, cell, gap, way, x, y, z, times, picture, dot, colors, quiet })` | Calcule un motif, une image ou un groupe sur un parc d'essai, sans appareil dans la scène. Rend la clarté de chaque cellule et le temps pris. |
| `dbg.blends(draws)` | Compare les deux calculs du mélange des couches, sur des couleurs au hasard. Rend le plus grand écart. |
| `dbg.field_probe([{ beams, panels, tubes, shown, common }])` | Allume des faisceaux, des panneaux et des tubes d'essai, sans nœud. Sans valeur, les éteint. |
| `dbg.field_info()` | Rend ce que dessine le rendu des appareils : nombre de faisceaux, de panneaux, de cellules et d'ombres, le temps pris, et `refused`, les sources qui n'ont pas eu de place. |
| `dbg.gobo_names()` | Rend les noms des gobos dessinés par BBFx. |
| `dbg.light.source_text(source)` | Rend d'où vient une fiche, dans la langue de l'interface. |
| `dbg.light.decline()` | Répond **Pas maintenant** à la question de l'envoi. |
| `dbg.light.near(address, cards)` | Dit si une adresse est sur le réseau d'une de ces cartes, données par leur adresse et leur masque. |

## Le DMX, paquet par paquet

| Commande | Rôle |
|---|---|
| `dbg.dmx` | La table des commandes ci-dessous. |
| `dbg.dmx.reach([reach])` | Rend jusqu'où vont les paquets : `off`, `local` (ce PC) ou `all`. Un essai choisit `off` ou `local`, jamais plus. |
| `dbg.dmx.port([port])` | Rend ou change le port d'Art-Net. Celui de sACN est le suivant. |
| `dbg.dmx.routes({ { universe, protocol, address, remote, priority, sync }, … })` | Remplace les boîtiers, avec tous leurs réglages. |
| `dbg.dmx.send(on)` | Ouvre ou ferme l'envoi sans la question du Studio. Refusé si les paquets peuvent quitter le PC. |
| `dbg.dmx.packets()` | Rend le nombre de paquets partis depuis le lancement. |
| `dbg.dmx.outside()` | Rend la dernière adresse hors de ce PC à qui un paquet est parti, ou un texte vide. Un essai où elle n'est pas vide échoue. |
| `dbg.dmx.source()` | Rend le nom et l'identifiant de ce BBFx dans ses paquets sACN. |
| `dbg.dmx.search()` | Cherche les boîtiers Art-Net. |
| `dbg.dmx.problem(protocol)` | Rend ce qui empêche de recevoir en `artnet` ou en `sacn`. |
| `dbg.dmx.artdmx(universe, values, sequence)` | Rend un paquet de valeurs Art-Net, en hexadécimal, sans l'envoyer. |
| `dbg.dmx.artpoll()` | Rend le paquet qui cherche les boîtiers. |
| `dbg.dmx.artreply(outputs)` | Rend la réponse d'un boîtier à cette recherche. |
| `dbg.dmx.artsync()` | Rend le paquet qui fait changer tous les boîtiers ensemble, en Art-Net. |
| `dbg.dmx.sacn({ cid, name, priority }, universe, values, sequence [, sync] [, ended])` | Rend un paquet de valeurs sACN. |
| `dbg.dmx.sacn_sync(source, universe, sequence)` | Rend le paquet qui fait changer tous les boîtiers ensemble, en sACN. |
| `dbg.dmx.sacn_discovery(source, universes)` | Rend les paquets qui annoncent les univers envoyés en sACN. |
| `dbg.dmx.read(protocol, hex)` | Rend ce que BBFx comprend d'un paquet écrit en hexadécimal, ou rien s'il le refuse. |
| `dbg.dmx.push(ip, port, bytes [, asText])` | Envoie des octets bruts à un port de ce PC. |
| `dbg.dmx.write(who, universe, channel, value [, { fine, bytes, intensity, weight, glide }])` | Écrit un canal d'un univers, depuis un nœud, pendant le calcul de l'image. |
| `dbg.dmx.light()` | Rend la lumière demandée et celle qui reste après la limite. |
| `dbg.dmx.pages()` | Rend les boîtiers nommés par les nœuds Art-Net et par Lua, sans passer par le panneau Lumières. |
| `dbg.dmx.record([on])` | Commence l'enregistrement du DMX reçu, comme le bouton du panneau Lumières. `false` l'arrête. |
| `dbg.dmx.recording()` | Rend l'état de l'enregistrement : étape, durée, univers, taille, fichier, erreur. |
| `dbg.dmx.tape(file)` | Lit un enregistrement `.bbfx-dmx` d'un bout à l'autre et dit ce qu'il contient, ou pourquoi il est refusé. |
| `dbg.dmx.replay_cost()` | Rend le temps pris par la lecture des enregistrements, en millisecondes. |
| `dbg.dmx.fill(count, value)` | Remplit ce nombre d'univers et rend le temps pris, en millisecondes. |
| `dbg.dmx.cost()` | Rend le temps pris pour composer les univers, en millisecondes. |
| `dbg.dmx.last_breath()` | Envoie le noir comme lors d'un arrêt brutal ; plus rien ne part ensuite. |
| `dbg.dmx.breathe()` | Permet de nouveau l'envoi après `dmx.last_breath`. |
| `dbg.dmx.crash([how])` | Provoque un arrêt brutal, pour contrôler que le noir part. |
| `dbg.dmx.shine(who, light [, weight])` | Dit la lumière que donne un nœud, de 0 à 1, quand ses canaux ne la montrent pas. La limite d'éclats en tient compte. |
| `dbg.dmx.heed(universe)` | Fait suivre une console à cet univers : BBFx ne l'envoie plus, sauf si un nœud y écrit ensuite. |
| `dbg.dmx.prepared()` | Rend le nombre de paquets de noir prêts à partir lors d'un arrêt brutal. |
| `dbg.dmx.sheets()` | Contrôle chaque mode de chaque fiche livrée et rend ceux qui ne s'éteignent pas, clignotent ou bougent sans être commandés. |
