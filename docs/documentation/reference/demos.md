# Les exemples techniques

Les **10 exemples** du menu **File > Technical Examples** sont de petits projets, à ouvrir, à regarder et à modifier. Tes changements ne touchent pas l'exemple : enregistre-les sous un autre nom avec **Save As...**.

`demo_anim_joystick`, `demo_mesh_morph`, `demo_particle_garden`, `demo_shader_lab` et `demo_vj_full` ont leur propre caméra. Pour voir par elle, comme sur les images de cette page, décoche **View > Use Editor Camera**.

## demo_anim_joystick

![demo_anim_joystick](../images/demos/demo_anim_joystick.webp)

Un ninja animé. Le stick gauche de la manette règle le sens et la vitesse de sa marche.

**À regarder.** `stick_mul` et `speed_add` changent l'échelle du stick avant l'entrée `speed` d'`anim`.

Tempo : 120 BPM. Nœuds : [AnimationStateNode](noeuds-animation.md#animationstatenode), [CameraNode](noeuds-scene.md#cameranode), [GamepadNode](noeuds-entrees.md#gamepadnode), [LightNode](noeuds-scene.md#lightnode) ×2, [MathNode](noeuds-calcul.md#mathnode) ×2, [SceneObjectNode](noeuds-scene.md#sceneobjectnode).

## demo_audio_reactive

![demo_audio_reactive](../images/demos/demo_audio_reactive.webp)

Le son dessine un spectrogramme sur une boule, chaque battement lance des étincelles.

**À regarder.** Demande une entrée son. Regarde `mic`, relié à `spectro` et à `beat_analyzer`. `strike`, un MapperNode, change chaque coup entendu en 1 500 étincelles par seconde.

Tempo : 90 BPM. Nœuds : [AudioAnalyzerNode](noeuds-audio.md#audioanalyzernode), [AudioCaptureNode](noeuds-audio.md#audiocapturenode), [BeatDetectorNode](noeuds-audio.md#beatdetectornode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode), [MapperNode](noeuds-calcul.md#mappernode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode), [ParticleNode](noeuds-scene.md#particlenode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [SpectrogramTextureNode](noeuds-effets.md#spectrogramtexturenode).

## demo_mesh_morph

![demo_mesh_morph](../images/demos/demo_mesh_morph.webp)

Trois objets : une boule hérissée par un bruit de Perlin, un nœud chromé parcouru par une onde, une statue qui tourne. La caméra tourne autour.

**À regarder.** La bonne scène pour apprendre les déformations : `perlin` et `wave_knot`.

Tempo : 110 BPM. Nœuds : [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode) ×2, [MathNode](noeuds-calcul.md#mathnode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) ×3, [WaveVertexShader](noeuds-effets.md#wavevertexshader).

## demo_particle_garden

![demo_particle_garden](../images/demos/demo_particle_garden.webp)

Six systèmes de particules disposés en hexagone. Quatre suivent le tempo, deux le micro.

**À regarder.** Deux MapperNode, `gusts` et `flames`, changent un signal de 0 à 1 en particules par seconde.

Tempo : 128 BPM. Nœuds : [AudioAnalyzerNode](noeuds-audio.md#audioanalyzernode), [AudioCaptureNode](noeuds-audio.md#audiocapturenode), [BeatDetectorNode](noeuds-audio.md#beatdetectornode), [BeatTriggerNode](noeuds-signal.md#beattriggernode), [CameraNode](noeuds-scene.md#cameranode), [LightNode](noeuds-scene.md#lightnode), [MapperNode](noeuds-calcul.md#mappernode) ×2, [ParticleNode](noeuds-scene.md#particlenode) ×6.

## demo_projection_mapping

![demo_projection_mapping](../images/demos/demo_projection_mapping.webp)

Neuf cubes et un objet central, faits pour régler plusieurs sorties et leurs déformations.

**À regarder.** À ouvrir avec l'Output Manager et le Surface Editor.

Tempo : 120 BPM. Nœuds : [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode), [MathNode](noeuds-calcul.md#mathnode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) ×10.

## demo_shader_lab

![demo_shader_lab](../images/demos/demo_shader_lab.webp)

Quatre objets déformés et colorés, caméra de grue.

**À regarder.** Une même oscillation, `hue_anim`, pilote deux couleurs.

Tempo : 100 BPM. Nœuds : [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode) ×2, [LightNode](noeuds-scene.md#lightnode) ×2, [MathNode](noeuds-calcul.md#mathnode), [PerlinFxNode](noeuds-effets.md#perlinfxnode) ×2, [SceneObjectNode](noeuds-scene.md#sceneobjectnode) ×4, [WaveVertexShader](noeuds-effets.md#wavevertexshader) ×2.

## demo_studio_base

![demo_studio_base](../images/demos/demo_studio_base.webp)

La scène de départ de BBFx avant la 3.6.0 : une tête d'ogre qui tourne et change de couleur, une boule de pierre qui ondule, un essaim vert.

**À regarder.** Deux MathNode, `osc_sin` et `osc_scale`, forment un oscillateur : il règle la couleur de la tête.

Tempo : 120 BPM. Nœuds : [BeatTriggerNode](noeuds-signal.md#beattriggernode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode), [MapperNode](noeuds-calcul.md#mappernode), [MathNode](noeuds-calcul.md#mathnode) ×2, [ParticleNode](noeuds-scene.md#particlenode) ×2, [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) ×2, [TextureNode](noeuds-scene.md#texturenode) ×3.

## demo_texture_set

![demo_texture_set](../images/demos/demo_texture_set.webp)

Les Fanions de 2006 : couples de textures en plein écran, commandés à la manette.

**À regarder.** `tset` nourrit `blend`, qui nourrit `overlay`.

Tempo : 144 BPM. Nœuds : [FullscreenOverlayNode](noeuds-scene.md#fullscreenoverlaynode), [GamepadNode](noeuds-entrees.md#gamepadnode), [JoystickRouterNode](noeuds-entrees.md#joystickrouternode) ×4, [MathNode](noeuds-calcul.md#mathnode), [TextureBlendNode](noeuds-effets.md#textureblendnode), [TextureSetNode](noeuds-scene.md#texturesetnode).

## demo_video_wall

![demo_video_wall](../images/demos/demo_video_wall.webp)

Une vidéo en plein écran : lecture, sens et vitesse à la manette.

**À regarder.** Bouton A = lecture ou pause, B = sens, X = cacher, gâchettes = vitesse.

Tempo : 120 BPM. Nœuds : [FullscreenOverlayNode](noeuds-scene.md#fullscreenoverlaynode), [GamepadNode](noeuds-entrees.md#gamepadnode), [JoystickRouterNode](noeuds-entrees.md#joystickrouternode) ×3, [MathNode](noeuds-calcul.md#mathnode) ×5, [TheoraClipNode](noeuds-video.md#theoraclipnode).

## demo_vj_full

![demo_vj_full](../images/demos/demo_vj_full.webp)

Le spectacle complet : boule et nœud de corde, particules au tempo, mélange de textures et manette.

**À regarder.** Bouton A de la manette = montrer ou cacher la vidéo. La bonne scène pour essayer le mode Performance.

Tempo : 120 BPM. Nœuds : [BeatTriggerNode](noeuds-signal.md#beattriggernode), [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [FullscreenOverlayNode](noeuds-scene.md#fullscreenoverlaynode), [GamepadNode](noeuds-entrees.md#gamepadnode), [JoystickRouterNode](noeuds-entrees.md#joystickrouternode), [LightNode](noeuds-scene.md#lightnode) ×2, [MapperNode](noeuds-calcul.md#mappernode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode) ×2, [MathNode](noeuds-calcul.md#mathnode), [ParticleNode](noeuds-scene.md#particlenode) ×2, [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) ×2, [TextureBlendNode](noeuds-effets.md#textureblendnode), [TextureCycleNode](noeuds-scene.md#texturecyclenode), [TheoraClipNode](noeuds-video.md#theoraclipnode), [WaveVertexShader](noeuds-effets.md#wavevertexshader).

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
