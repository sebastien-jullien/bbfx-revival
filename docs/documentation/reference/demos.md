# Les exemples techniques

Les **10 exemples** du menu **Fichier > Exemples techniques** sont de petits projets, à ouvrir, à regarder et à modifier. Tes changements ne touchent pas l'exemple : enregistre-les sous un autre nom avec **Enregistrer sous...**.

`demo_anim_joystick`, `demo_mesh_morph`, `demo_particle_garden`, `demo_shader_lab` et `demo_vj_full` ont leur propre caméra. Pour voir par elle, comme sur les images de cette page, décoche **Affichage > Caméra de l'éditeur**.

## demo_anim_joystick

![demo_anim_joystick](../images/demos/demo_anim_joystick.webp)

Un ninja animé. Le stick gauche de la manette règle le sens et la vitesse de sa marche.

**À regarder.** `stick_mul` et `speed_add` changent l'échelle du stick avant l'entrée `speed` d'`anim`.

Tempo : 120 BPM. Nœuds : [Animation d'un personnage](noeuds-animation.md#animation-dun-personnage-animationstatenode), [Caméra](noeuds-scene.md#caméra-cameranode), [Manette](noeuds-entrees.md#manette-gamepadnode), [Lumière](noeuds-scene.md#lumière-lightnode) ×2, [Calcul](noeuds-calcul.md#calcul-mathnode) ×2, [Objet 3D](noeuds-scene.md#objet-3d-sceneobjectnode).

## demo_audio_reactive

![demo_audio_reactive](../images/demos/demo_audio_reactive.webp)

Le son dessine un spectrogramme sur une boule, chaque battement lance des étincelles.

**À regarder.** Demande une entrée son. Regarde `mic`, relié à `spectro` et à `beat_analyzer`. `strike`, un MapperNode, change chaque coup entendu en 1 500 étincelles par seconde.

Tempo : 90 BPM. Nœuds : [Analyse du son](noeuds-audio.md#analyse-du-son-audioanalyzernode), [Entrée du son](noeuds-audio.md#entrée-du-son-audiocapturenode), [Détecteur de battements](noeuds-audio.md#détecteur-de-battements-beatdetectornode), [Changement de teinte](noeuds-effets.md#changement-de-teinte-colorshiftnode), [Lumière](noeuds-scene.md#lumière-lightnode), [Conversion de plage](noeuds-calcul.md#conversion-de-plage-mappernode), [Pose d'une matière](noeuds-scene.md#pose-dune-matière-materialbridgenode), [Particules](noeuds-scene.md#particules-particlenode), [Déformation Perlin](noeuds-effets.md#déformation-perlin-perlinfxnode), [Objet 3D](noeuds-scene.md#objet-3d-sceneobjectnode), [Spectrogramme](noeuds-effets.md#spectrogramme-spectrogramtexturenode).

## demo_mesh_morph

![demo_mesh_morph](../images/demos/demo_mesh_morph.webp)

Trois objets : une boule hérissée par un bruit de Perlin, un nœud chromé parcouru par une onde, une statue qui tourne. La caméra tourne autour.

**À regarder.** La bonne scène pour apprendre les déformations : `perlin` et `wave_knot`.

Tempo : 110 BPM. Nœuds : [Caméra](noeuds-scene.md#caméra-cameranode), [Changement de teinte](noeuds-effets.md#changement-de-teinte-colorshiftnode), [Lumière](noeuds-scene.md#lumière-lightnode) ×2, [Calcul](noeuds-calcul.md#calcul-mathnode), [Déformation Perlin](noeuds-effets.md#déformation-perlin-perlinfxnode), [Objet 3D](noeuds-scene.md#objet-3d-sceneobjectnode) ×3, [Vague](noeuds-effets.md#vague-wavevertexshader).

## demo_particle_garden

![demo_particle_garden](../images/demos/demo_particle_garden.webp)

Six systèmes de particules disposés en hexagone. Quatre suivent le tempo, deux le micro.

**À regarder.** Deux MapperNode, `gusts` et `flames`, changent un signal de 0 à 1 en particules par seconde.

Tempo : 128 BPM. Nœuds : [Analyse du son](noeuds-audio.md#analyse-du-son-audioanalyzernode), [Entrée du son](noeuds-audio.md#entrée-du-son-audiocapturenode), [Détecteur de battements](noeuds-audio.md#détecteur-de-battements-beatdetectornode), [Déclencheur au battement](noeuds-signal.md#déclencheur-au-battement-beattriggernode), [Caméra](noeuds-scene.md#caméra-cameranode), [Lumière](noeuds-scene.md#lumière-lightnode), [Conversion de plage](noeuds-calcul.md#conversion-de-plage-mappernode) ×2, [Particules](noeuds-scene.md#particules-particlenode) ×6.

## demo_projection_mapping

![demo_projection_mapping](../images/demos/demo_projection_mapping.webp)

Neuf cubes et un objet central, faits pour régler plusieurs sorties et leurs déformations.

**À regarder.** À ouvrir avec la fenêtre Sorties et la fenêtre Zones de projection.

Tempo : 120 BPM. Nœuds : [Changement de teinte](noeuds-effets.md#changement-de-teinte-colorshiftnode), [Lumière](noeuds-scene.md#lumière-lightnode), [Calcul](noeuds-calcul.md#calcul-mathnode), [Déformation Perlin](noeuds-effets.md#déformation-perlin-perlinfxnode), [Objet 3D](noeuds-scene.md#objet-3d-sceneobjectnode) ×10.

## demo_shader_lab

![demo_shader_lab](../images/demos/demo_shader_lab.webp)

Quatre objets déformés et colorés, caméra de grue.

**À regarder.** Une même oscillation, `hue_anim`, pilote deux couleurs.

Tempo : 100 BPM. Nœuds : [Caméra](noeuds-scene.md#caméra-cameranode), [Changement de teinte](noeuds-effets.md#changement-de-teinte-colorshiftnode) ×2, [Lumière](noeuds-scene.md#lumière-lightnode) ×2, [Calcul](noeuds-calcul.md#calcul-mathnode), [Déformation Perlin](noeuds-effets.md#déformation-perlin-perlinfxnode) ×2, [Objet 3D](noeuds-scene.md#objet-3d-sceneobjectnode) ×4, [Vague](noeuds-effets.md#vague-wavevertexshader) ×2.

## demo_studio_base

![demo_studio_base](../images/demos/demo_studio_base.webp)

La scène de départ de BBFx avant la 3.6.0 : une tête d'ogre qui tourne et change de couleur, une boule de pierre qui ondule, un essaim vert.

**À regarder.** Deux MathNode, `osc_sin` et `osc_scale`, forment un oscillateur : il règle la couleur de la tête.

Tempo : 120 BPM. Nœuds : [Déclencheur au battement](noeuds-signal.md#déclencheur-au-battement-beattriggernode), [Changement de teinte](noeuds-effets.md#changement-de-teinte-colorshiftnode), [Lumière](noeuds-scene.md#lumière-lightnode), [Conversion de plage](noeuds-calcul.md#conversion-de-plage-mappernode), [Calcul](noeuds-calcul.md#calcul-mathnode) ×2, [Particules](noeuds-scene.md#particules-particlenode) ×2, [Déformation Perlin](noeuds-effets.md#déformation-perlin-perlinfxnode), [Objet 3D](noeuds-scene.md#objet-3d-sceneobjectnode) ×2, [Texture](noeuds-scene.md#texture-texturenode) ×3.

## demo_texture_set

![demo_texture_set](../images/demos/demo_texture_set.webp)

Les Fanions de 2006 : couples de textures en plein écran, commandés à la manette.

**À regarder.** `tset` nourrit `blend`, qui nourrit `overlay`.

Tempo : 144 BPM. Nœuds : [Image plein écran](noeuds-scene.md#image-plein-écran-fullscreenoverlaynode), [Manette](noeuds-entrees.md#manette-gamepadnode), [Aiguillage de manette](noeuds-entrees.md#aiguillage-de-manette-joystickrouternode) ×4, [Calcul](noeuds-calcul.md#calcul-mathnode), [Mélange de textures](noeuds-effets.md#mélange-de-textures-textureblendnode), [Set de textures](noeuds-scene.md#set-de-textures-texturesetnode).

## demo_video_wall

![demo_video_wall](../images/demos/demo_video_wall.webp)

Une vidéo en plein écran : lecture, sens et vitesse à la manette.

**À regarder.** Bouton A = lecture ou pause, B = sens, X = cacher, gâchettes = vitesse.

Tempo : 120 BPM. Nœuds : [Image plein écran](noeuds-scene.md#image-plein-écran-fullscreenoverlaynode), [Manette](noeuds-entrees.md#manette-gamepadnode), [Aiguillage de manette](noeuds-entrees.md#aiguillage-de-manette-joystickrouternode) ×3, [Calcul](noeuds-calcul.md#calcul-mathnode) ×5, [Vidéo](noeuds-video.md#vidéo-theoraclipnode).

## demo_vj_full

![demo_vj_full](../images/demos/demo_vj_full.webp)

Le spectacle complet : boule et nœud de corde, particules au tempo, mélange de textures et manette.

**À regarder.** Bouton A de la manette = montrer ou cacher la vidéo. La bonne scène pour essayer le mode Performance.

Tempo : 120 BPM. Nœuds : [Déclencheur au battement](noeuds-signal.md#déclencheur-au-battement-beattriggernode), [Caméra](noeuds-scene.md#caméra-cameranode), [Changement de teinte](noeuds-effets.md#changement-de-teinte-colorshiftnode), [Image plein écran](noeuds-scene.md#image-plein-écran-fullscreenoverlaynode), [Manette](noeuds-entrees.md#manette-gamepadnode), [Aiguillage de manette](noeuds-entrees.md#aiguillage-de-manette-joystickrouternode), [Lumière](noeuds-scene.md#lumière-lightnode) ×2, [Conversion de plage](noeuds-calcul.md#conversion-de-plage-mappernode), [Pose d'une matière](noeuds-scene.md#pose-dune-matière-materialbridgenode) ×2, [Calcul](noeuds-calcul.md#calcul-mathnode), [Particules](noeuds-scene.md#particules-particlenode) ×2, [Déformation Perlin](noeuds-effets.md#déformation-perlin-perlinfxnode), [Objet 3D](noeuds-scene.md#objet-3d-sceneobjectnode) ×2, [Mélange de textures](noeuds-effets.md#mélange-de-textures-textureblendnode), [Suite de textures](noeuds-scene.md#suite-de-textures-texturecyclenode), [Vidéo](noeuds-video.md#vidéo-theoraclipnode), [Vague](noeuds-effets.md#vague-wavevertexshader).

## Les scripts de démonstration

Le dossier `lua/demos` contient aussi 22 scripts à lancer depuis un terminal. Ils montrent l'API Lua. La colonne « Programme » dit avec lequel les lancer. Voir [les options de lancement](ligne-de-commande.md).

| Script | Programme | Description |
|---|---|---|
| `demo_audio.lua` | `bbfx` | Visuels qui réagissent au micro. |
| `demo_compositor_test.lua` | `bbfx` | Une tête d'ogre avec puis sans l'effet Bloom ; garde trois images. |
| `demo_declarative.lua` | `bbfx` | Un graphe écrit dans le style déclaratif : LFO, Ramp, Perlin. |
| `demo_dual_output.lua` | `bbfx-studio` | Ouvre une deuxième fenêtre de sortie pour un projecteur. |
| `demo_gamepad.lua` | `bbfx-studio` | Une manette tourne, déforme et éclaire une tête. |
| `demo_geosphere.lua` | `bbfx` | Une tête d'ogre déformée par un bruit de Perlin, l'effet signature. |
| `demo_gpu.lua` | `bbfx` | Perlin sur la carte graphique, son et mesures à l'écran. |
| `demo_live_protocols.lua` | `bbfx-studio` | MIDI, OSC, Art-Net et partage de texture ensemble. |
| `demo_media.lua` | `bbfx` | Vidéo, image, suite d'images, GIF et objet 3D lus par un script. |
| `demo_midi_live.lua` | `bbfx-studio` | Un appareil MIDI pilote le graphe. |
| `demo_multi_output.lua` | `bbfx-studio` | Trois sorties avec trois déformations différentes. |
| `demo_network_sync.lua` | `bbfx-studio` | Montre seulement une scène. Pour relier deux PC, voir [un show sur plusieurs PC](../guide/plusieurs-pc.md). |
| `demo_osc_control.lua` | `bbfx-studio` | Reçoit des messages OSC sur le port 9000. |
| `demo_particles.lua` | `bbfx` | Quelques systèmes de particules. |
| `demo_procedural.lua` | `bbfx` | Bruits, formes, fractales et arbres calculés, sans fichier. |
| `demo_production.lua` | `bbfx` | Enregistre une séance, la rejoue et exporte des images. |
| `demo_projection_mapping.lua` | `bbfx-studio` | Deux zones, deux sorties, déformation et raccord. |
| `demo_rtt.lua` | `bbfx` | La scène filmée puis projetée sur un écran dans la scène. |
| `demo_shell.lua` | `bbfx` | Console dans le terminal et port de commande local. |
| `demo_studio.lua` | `bbfx-studio` | La mise en place minimale de la scène, utilisée par le Studio au démarrage. |
| `demo_v25.lua` | `bbfx` | Animation, textures et preset écrits en Lua. |
| `demo_video.lua` | `bbfx` | Une vidéo sur un panneau. |
