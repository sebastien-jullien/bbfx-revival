# Tous les shaders

BBFx est livré avec **175 shaders**, dans `resources/shaders`. Les images les montrent sur une boule habillée de pierre : `geosphere4500.mesh`, avec la matière `Examples/Rockwall`.

## Les shaders de couleur

Ils peignent la surface d'un objet. À utiliser avec la galerie de shaders ou un nœud Shader.

| Image | Shader | Description |
|---|---|---|
| ![cellular_automata.frag](../images/shaders/cellular_automata.frag.webp) | `cellular_automata.frag` | Cases vertes et noires qui clignotent. |
| ![datamosh.frag](../images/shaders/datamosh.frag.webp) | `datamosh.frag` | Blocs déplacés. |
| ![fbm_warp.frag](../images/shaders/fbm_warp.frag.webp) | `fbm_warp.frag` | Nuages fluides. |
| ![fire.frag](../images/shaders/fire.frag.webp) | `fire.frag` | Flammes. |
| ![flowfield.frag](../images/shaders/flowfield.frag.webp) | `flowfield.frag` | Lignes de courant. |
| ![glitch_block.frag](../images/shaders/glitch_block.frag.webp) | `glitch_block.frag` | Blocs et bandes abîmés. |
| ![hexagonal.frag](../images/shaders/hexagonal.frag.webp) | `hexagonal.frag` | Des pastilles colorées, sur une grille penchée. |
| ![julia.frag](../images/shaders/julia.frag.webp) | `julia.frag` | Fractale de Julia. |
| ![mandelbrot.frag](../images/shaders/mandelbrot.frag.webp) | `mandelbrot.frag` | Fractale de Mandelbrot. |
| ![moire.frag](../images/shaders/moire.frag.webp) | `moire.frag` | Moiré. |
| ![motion_trail.frag](../images/shaders/motion_trail.frag.webp) | `motion_trail.frag` | Image dédoublée, décalée dans une direction qui tourne. |
| ![passthrough.frag](../images/shaders/passthrough.frag.webp) | `passthrough.frag` | Une couleur unie avec une lumière simple, sans l'image de l'objet. |
| ![pixel_sort.frag](../images/shaders/pixel_sort.frag.webp) | `pixel_sort.frag` | Zones claires qui glissent sur le côté. |
| ![plasma.frag](../images/shaders/plasma.frag.webp) | `plasma.frag` | Plasma coloré. |
| ![reaction_diffusion.frag](../images/shaders/reaction_diffusion.frag.webp) | `reaction_diffusion.frag` | Taches mouvantes aux couleurs changeantes. |
| ![sphere_trace.frag](../images/shaders/sphere_trace.frag.webp) | `sphere_trace.frag` | Une forme pleine qui tourne, en aplat. |
| ![truchet.frag](../images/shaders/truchet.frag.webp) | `truchet.frag` | Courbes de Truchet. |
| ![tunnel.frag](../images/shaders/tunnel.frag.webp) | `tunnel.frag` | Tunnel. |
| ![voronoi.frag](../images/shaders/voronoi.frag.webp) | `voronoi.frag` | Des points lumineux qui se promènent ; `edge_width` donne leur taille. |
| ![wave_deform.frag](../images/shaders/wave_deform.frag.webp) | `wave_deform.frag` | Image qui ondule à partir du centre. |
| ![waveform.frag](../images/shaders/waveform.frag.webp) | `waveform.frag` | Courbe verte qui ondule. Elle ne suit pas le son. |

## Les shaders de forme

Ils déplacent les points d'un objet. Avec leurs valeurs de départ, on ne voit souvent rien : les images les montrent sur une tête d'ogre, avec des réglages poussés. `passthrough.vert` montre la forme d'origine.

| Image | Shader | Description |
|---|---|---|
| ![audio_pulse.vert](../images/shaders/audio_pulse.vert.webp) | `audio_pulse.vert` | Gonfle la forme au tempo. Pour qu'elle suive le son, relie ses entrées `bass`, `mid` et `high`. |
| ![explode.vert](../images/shaders/explode.vert.webp) | `explode.vert` | Couvre la surface de bosses mouvantes. |
| ![flatten.vert](../images/shaders/flatten.vert.webp) | `flatten.vert` | Écrase la forme. |
| ![inflate.vert](../images/shaders/inflate.vert.webp) | `inflate.vert` | Gonfle la forme. |
| ![landscape.vert](../images/shaders/landscape.vert.webp) | `landscape.vert` | Collines qui montent au tempo. Pour qu'elles suivent le son, relie les entrées `bass`, `mid` et `high`. Fait pour `terrain_1m.mesh`. |
| ![passthrough.vert](../images/shaders/passthrough.vert.webp) | `passthrough.vert` | Forme de l'objet, sans changement. |
| ![perlin_deform.glsl](../images/shaders/perlin_deform.glsl.webp) | `perlin_deform.glsl` | Bruit de Perlin ; le shader d'office du ShaderFxNode. |
| ![perlin_gpu.vert](../images/shaders/perlin_gpu.vert.webp) | `perlin_gpu.vert` | Bruit de Perlin, autre version. |
| ![spiral.vert](../images/shaders/spiral.vert.webp) | `spiral.vert` | Torsion qui tourne sans arrêt. |
| ![twist.vert](../images/shaders/twist.vert.webp) | `twist.vert` | Torsion ; l'objet tourne aussi sur lui-même. |
| ![wave_gpu.vert](../images/shaders/wave_gpu.vert.webp) | `wave_gpu.vert` | Onde qui fait monter et descendre la surface. |

## Les shaders d'effets d'image

Ils sont faits pour toute l'image : passe par le nœud Effet d'image (shader), comme dans [les effets d'image](effets-image.md). Posés sur un objet, comme ici, la plupart ne changent presque rien, et quelques-uns donnent du noir.

| Image | Shader | Description |
|---|---|---|
| ![ascii_art.frag](../images/shaders/ascii_art.frag.webp) | `ascii_art.frag` | L'image écrite avec des caractères. |
| ![barrel.frag](../images/shaders/barrel.frag.webp) | `barrel.frag` | Déformation en tonneau. |
| ![bbfx_embossed.frag](../images/shaders/bbfx_embossed.frag.webp) | `bbfx_embossed.frag` | Relief gris. |
| ![bbfx_glass.frag](../images/shaders/bbfx_glass.frag.webp) | `bbfx_glass.frag` | Verre déformant. |
| ![bbfx_oldtv.frag](../images/shaders/bbfx_oldtv.frag.webp) | `bbfx_oldtv.frag` | Vieille télévision. |
| ![bloom.frag](../images/shaders/bloom.frag.webp) | `bloom.frag` | Halo lumineux. |
| ![chromatic_aberration.frag](../images/shaders/chromatic_aberration.frag.webp) | `chromatic_aberration.frag` | Couleurs décalées. |
| ![color_lut.frag](../images/shaders/color_lut.frag.webp) | `color_lut.frag` | Étalonnage des couleurs. |
| ![cross_hatch.frag](../images/shaders/cross_hatch.frag.webp) | `cross_hatch.frag` | Hachures. |
| ![dof.frag](../images/shaders/dof.frag.webp) | `dof.frag` | Net à une distance, flou ailleurs. |
| ![edge_blend.frag](../images/shaders/edge_blend.frag.webp) | `edge_blend.frag` | Bords fondus. |
| ![edge_detect.frag](../images/shaders/edge_detect.frag.webp) | `edge_detect.frag` | Contours. |
| ![feedback_zoom.frag](../images/shaders/feedback_zoom.frag.webp) | `feedback_zoom.frag` | Traînée zoomée. |
| ![filmgrain.frag](../images/shaders/filmgrain.frag.webp) | `filmgrain.frag` | Grain. |
| ![grid_warp.frag](../images/shaders/grid_warp.frag.webp) | `grid_warp.frag` | Image posée sur une grille souple. |
| ![halftone.frag](../images/shaders/halftone.frag.webp) | `halftone.frag` | Trame de points. |
| ![invert.frag](../images/shaders/invert.frag.webp) | `invert.frag` | Couleurs inversées. |
| ![kaleidoscope.frag](../images/shaders/kaleidoscope.frag.webp) | `kaleidoscope.frag` | Kaléidoscope. |
| ![oil_paint.frag](../images/shaders/oil_paint.frag.webp) | `oil_paint.frag` | Peinture à l'huile. |
| ![pixelate.frag](../images/shaders/pixelate.frag.webp) | `pixelate.frag` | Gros pixels. |
| ![posterize.frag](../images/shaders/posterize.frag.webp) | `posterize.frag` | Peu de couleurs. |
| ![pp_afterimage.frag](../images/shaders/pp_afterimage.frag.webp) | `pp_afterimage.frag` | Traînée de ce qui bouge. |
| ![pp_motion_trail.frag](../images/shaders/pp_motion_trail.frag.webp) | `pp_motion_trail.frag` | Traînée des images précédentes. |
| ![quad_warp.frag](../images/shaders/quad_warp.frag.webp) | `quad_warp.frag` | Quatre coins déplacés. |
| ![radial_blur.frag](../images/shaders/radial_blur.frag.webp) | `radial_blur.frag` | Flou radial. |
| ![vhs.frag](../images/shaders/vhs.frag.webp) | `vhs.frag` | Cassette vidéo. |
| ![vignette.frag](../images/shaders/vignette.frag.webp) | `vignette.frag` | Bords sombres. |

## Les shaders internes

Ils ne sont pas faits pour tes objets. Le programme se sert de `crossfade.frag` et de `veil.frag` ; les autres restent des versions d'avant.

| Image | Shader | Description |
|---|---|---|
| ![crossfade.frag](../images/shaders/crossfade.frag.webp) | `crossfade.frag` | Fondu du nœud VideoCrossfadeNode. |
| ![debug_red.frag](../images/shaders/debug_red.frag.webp) | `debug_red.frag` | Rouge uni, pour vérifier qu'un shader s'applique. |
| ![feedback_node.frag](../images/shaders/feedback_node.frag.webp) | `feedback_node.frag` | Ancienne traînée du TextureFeedbackNode, qui emploie maintenant `show/feedback.frag`. |
| ![noise_generator.frag](../images/shaders/noise_generator.frag.webp) | `noise_generator.frag` | Ancien bruit du NoiseTextureNode, qui emploie maintenant `show/noise.frag`. |
| ![selection_highlight.frag](../images/shaders/selection_highlight.frag.webp) | `selection_highlight.frag` | Ancien contour orange de l'objet choisi, dessiné maintenant par le programme lui-même. |
| ![selection_highlight.vert](../images/shaders/selection_highlight.vert.webp) | `selection_highlight.vert` | Ancien contour orange de l'objet choisi, dessiné maintenant par le programme lui-même. |
| ![veil.frag](../images/shaders/veil.frag.webp) | `veil.frag` | Voile du fondu au noir. |

## Les shaders du rendu

Ils dessinent les matières physiques, les essaims, les particules, les textes et le [rendu à grande dynamique](../guide/rendu.md). Le programme s'en sert lui-même. Ils sont dans `resources/shaders`.

| Shader | Rôle |
|---|---|
| `show/around_make.frag` | Prépare le lieu à partir d'une image à 360° ou d'un lieu calculé. |
| `show/around_soften.frag` | Prépare les reflets flous du lieu, pour les matières rugueuses. |
| `show/camera.frag` | L'image d'une caméra : cadrage, rotation, clarté, contraste. |
| `show/comic.frag` | L'effet d'image `Comic`. |
| `show/copy.frag` | Recopie une image. |
| `show/cube_face.glsl` | Trouve la direction d'un point du lieu. |
| `show/feedback.frag` | La traînée du TextureFeedbackNode. |
| `show/field_beam.frag` | Le faisceau d'une lampe dans l'air. |
| `show/field_beam.vert` | Le volume qui porte un faisceau. |
| `show/field_lay.frag` | Pose la lumière de l'air, calculée en demi-taille, sur l'image, sans déborder des objets. |
| `show/field_lens.frag` | La lentille allumée d'une lampe et son éblouissement. |
| `show/field_lens.vert` | Place les lentilles devant l'œil. |
| `show/field_mirror.frag` | L'image vue dans le sol, avant les faisceaux. |
| `show/field_panel.frag` | L'image d'un panneau portée par l'air, de loin. |
| `show/field_panel.vert` | Le volume qui porte la lumière d'un panneau. |
| `show/field_panel_near.frag` | Les petits faisceaux d'un panneau, un par LED, de près. |
| `show/field_rod.frag` | Le tube lui-même, LED par LED. |
| `show/field_rod.vert` | La forme d'un tube allumé. |
| `show/field_split.frag` | Trouve les bords des objets, là où la lumière de l'air se calcule deux fois. |
| `show/field_tube.frag` | La lueur d'un tube dans l'air. |
| `show/field_tube.vert` | Le volume qui porte cette lueur. |
| `show/fluid.glsl` | Ce que tous les shaders du fluide partagent. |
| `show/fluid_carry.frag` | Le fluide emporte l'encre. |
| `show/fluid_curl.frag` | Mesure les tourbillons du fluide. |
| `show/fluid_even.frag` | La pression pousse le fluide. |
| `show/fluid_look.frag` | L'aspect du fluide : encre, fumée, peinture, huile. |
| `show/fluid_move.frag` | Le fluide emporte sa propre vitesse. |
| `show/fluid_pour.frag` | Verse l'encre des jets et ramène une image. |
| `show/fluid_press.frag` | Calcule la pression du fluide. |
| `show/fluid_push.frag` | Ce qui met le fluide en mouvement : jets, tourbillons, film. |
| `show/fluid_solid.frag` | Ce que le fluide contourne : une image, un mot. |
| `show/fluid_spread.frag` | Mesure ce qui sort de chaque case du fluide. |
| `show/fluid_sum.frag` | Compte l'encre présente. |
| `show/fluid_watch.frag` | Suit le mouvement d'un film, pour pousser le fluide. |
| `show/glitch.frag` | L'effet d'image `Glitch`. |
| `show/gobo_sheet.frag` | Dessine tous les motifs des lampes, une fois. |
| `show/graphic.frag` | Les formes plates, dans leur propre image. |
| `show/graphic.glsl` | Les formes plates : disques, rayures, damiers… |
| `show/graphic_show.frag` | Les formes plates, sur la vue ou sur un panneau. |
| `show/graphic_show.vert` | La place des formes plates. |
| `show/grayscale.frag` | L'image grise du GrayscaleNode. |
| `show/haze.frag` | La brume et la poussière dans les faisceaux. |
| `show/hdr_back.frag` | Remet l'image calculée derrière les objets transparents. |
| `show/hdr_bloom_down.frag` | Le halo, première moitié : l'image est réduite. |
| `show/hdr_bloom_up.frag` | Le halo, seconde moitié : l'image est agrandie. |
| `show/hdr_exposure.frag` | L'exposition automatique. |
| `show/hdr_finish.frag` | Bords lissés et grain. |
| `show/hdr_focus.frag` | Le flou de profondeur. |
| `show/hdr_focus_mix.frag` | Pose le flou de profondeur sur l'image. |
| `show/hdr_focus_ready.frag` | Mesure ce qui est flou. |
| `show/hdr_grade.frag` | Le halo, l'exposition et les couleurs du panneau Look. |
| `show/hdr_motion.frag` | Le flou de mouvement de la caméra. |
| `show/hdr_occlusion.frag` | L'ombre dans les creux. |
| `show/hdr_occlusion_blur.frag` | Adoucit l'ombre dans les creux. |
| `show/hdr_resolve.frag` | Réunit les objets, l'ombre des creux et la brume. |
| `show/lamp_glow.frag` | Le halo d'une lampe visible. |
| `show/lamp_glow.vert` | La place du halo d'une lampe. |
| `show/matter.glsl` | Les dessins des matières : marbre, rouille, braises… |
| `show/noise.frag` | Les bruits du NoiseTextureNode. |
| `show/old_mist.glsl` | La brume du rendu classique. |
| `show/particles.frag` | La couleur d'une particule. |
| `show/particles.glsl` | La place des grains sur une image vivante ou un relevé 3D. |
| `show/particles.vert` | La place et la forme d'une particule. |
| `show/particles_step.frag` | Fait avancer les particules d'une image. |
| `show/pattern.frag` | Les motifs du TextureBlitterNode. |
| `show/pbr.frag` | La surface d'une matière physique. |
| `show/pbr.vert` | La forme d'un objet à matière physique. |
| `show/person_apart.frag` | Sépare une personne de son fond. |
| `show/person_clean.frag` | Retire les points isolés d'une silhouette et bouche ses trous. |
| `show/person_learn.frag` | Apprend la scène vide. |
| `show/person_look.frag` | Montre la personne, sa silhouette ou son contour. |
| `show/person_small.frag` | Une petite image, pour mesurer le mouvement. |
| `show/picture_lights.frag` | Réduit une image à un point par LED. |
| `show/picture_lights_soften.frag` | Fond une petite image : seules ses grandes couleurs restent. |
| `show/picture_look.frag` | La transparence et le faux écran d'une vidéo. |
| `show/ribbon.frag` | La couleur d'un ruban. |
| `show/ribbon.vert` | La forme d'un ruban. |
| `show/scene.glsl` | Ce que tous les shaders de scène partagent : caméra, temps, lampes, ombres, lieu. |
| `show/screen.vert` | Couvre toute l'image. |
| `show/sculpt.glsl` | Les formes sculptées. |
| `show/sculpt.vert` | La boîte qui entoure une forme sculptée. |
| `show/sculpt_shadow.frag` | L'ombre d'une forme sculptée. |
| `show/shadow.frag` | L'ombre d'un objet. |
| `show/shadow.vert` | La forme de l'ombre d'un objet. |
| `show/show_common.glsl` | Le passage des couleurs de l'écran à la lumière. |
| `show/sky_around.frag` | Le lieu, montré derrière la scène. |
| `show/solids.glsl` | Les distances aux formes simples. |
| `show/spectrogram.frag` | L'image du SpectrogramTextureNode. |
| `show/surface.glsl` | La lumière sur une surface : métal, rugosité, vernis, film. |
| `show/swarm.glsl` | La place, le mouvement et la couleur d'une copie d'essaim. |
| `show/swarm.vert` | La forme d'une copie d'essaim. |
| `show/swarm_shadow.vert` | L'ombre d'un essaim. |
| `show/text.glsl` | L'arrivée et le mouvement d'une lettre. |
| `show/text.vert` | La forme d'une lettre. |
| `show/text_shadow.frag` | L'ombre d'un texte coupé en tranches. |
| `show/text_shadow.vert` | L'ombre d'un texte. |
| `show/truss.vert` | Un treillis, dont les tubes ne sont jamais plus fins qu'un point de l'image. |
| `show/tunnel.glsl` | La paroi d'un tunnel : embranchements, dalles, images. |
| `show/tunnel.vert` | La forme d'un tunnel, anneau par anneau. |
| `show/tunnel_shadow.frag` | L'ombre d'un tunnel. |
| `show/video.frag` | Les couleurs d'une image de vidéo. |
| `show/word.frag` | Un mot en image, pour les nœuds qui en prennent une. |
| `show/world.glsl` | Les mondes sans fin. |
| `show/world.vert` | Fait couvrir toute l'image à un monde. |
| `show/world_probe.frag` | Mesure la distance des parois devant la vue. |
| `show/world_reach.frag` | Un premier calcul réduit, qui rend les mondes plus rapides. |
| `stage_body.vert` | La forme des lampes et du public d'une scène, tous les exemplaires d'une pièce à la fois. |
| `stage_body_shadow.vert` | Leur ombre. |
| `stage_transition.frag` | Les passages d'une scène à l'autre. |
