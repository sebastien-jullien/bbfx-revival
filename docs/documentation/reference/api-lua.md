# L'API Lua bbfx

Ces fonctions s'appellent depuis la [console](../guide/console.md), un script, un nœud Code Lua ou un [plugin](../developpeurs/ecrire-plugin.md). Dans un plugin, certaines demandent un droit : voir [la sécurité des plugins](../developpeurs/securite.md).

Dans cette page : [bbfx](#bbfx), [tempo](#tempo), [music](#music), [score](#score), [timeline](#timeline), [easing](#easing), [midi](#midi), [osc](#osc), [artnet](#artnet), [light](#light), [fixtures](#fixtures), [gamepad](#gamepad), [joystick](#joystick), [gamepadMapping](#gamepadmapping), [textureShare](#textureshare), [noise](#noise), [fractals](#fractals), [geometry](#geometry), [sdf](#sdf), [lsystem](#lsystem), [renderTexture](#rendertexture), [frameBuffer](#framebuffer), [compositor](#compositor), [media](#media), [images](#images), [sequences](#sequences), [models](#models), [scene](#scene), [output](#output), [assets](#assets), [fs](#fs), [json](#json), [http](#http), [websocket](#websocket), [plugin](#plugin), [authoring](#authoring), [hotreload](#hotreload), [community](#community), [ratings](#ratings), [github](#github), [deeplink](#deeplink), [ui](#ui), [types](#types).

## bbfx

Fonctions directes

| Appel | Rôle |
|---|---|
| `bbfx.userFile(dossier, extension)` | Rend un chemin daté dans `Documents\BBFx\<dossier>`. L'extension s'écrit avec son point : `bbfx.userFile("Captures", ".png")`. |
| `bbfx.texturedMaterial(texture)` | Rend le nom d'une matière qui montre cette texture. |
| `bbfx.version` | La version de BBFx, en texte. Ce n'est pas une fonction. |
| `bbfx.unattended` | Vrai quand personne ne joue : pendant le **Showcase** et l'export `--render`. Ce n'est pas une fonction. |
| `bbfx.fileModTime(chemin)` | Date de dernière modification d'un fichier, en secondes depuis 1970 ; 0 si le fichier n'existe pas. |
| `bbfx.light(geste)` | Fait un [geste du pupitre de lumière](#light) : `bbfx.light("look:Bleu@8")`, `bbfx.light("blackout")`. Rend faux si le geste ou l'état n'existe pas. |

## tempo

Le tempo et les battements

| Appel | Rôle |
|---|---|
| `bbfx.tempo.getBPM()` | Tempo en cours. |
| `bbfx.tempo.getBeat()` | Battements écoulés. |
| `bbfx.tempo.getBeatPhase()` | Position dans le battement, de 0 à 1. |
| `bbfx.tempo.setManualBPM(bpm)` | Règle le tempo à la main. |
| `bbfx.tempo.setSource(source)` | Choisit la source du tempo : `manual` ou `midi_clock`. `audio` vaut `manual` : le tempo d'un nœud BeatDetectorNode de la scène est suivi dans les deux cas. |
| `bbfx.tempo.getSource()` | Rend la source du tempo. |
| `bbfx.tempo.onNextBeat(fonction)` | Appelle la fonction une fois, au prochain battement. |
| `bbfx.tempo.onNextBar(fonction)` | Appelle la fonction une fois, à la prochaine mesure. |
| `bbfx.tempo.onSubdivision(n, fonction)` | Appelle la fonction `n` fois par battement ; rend un numéro. |
| `bbfx.tempo.off(numéro)` | Arrête un appel répété. |

## music

Le morceau du projet. Les instants sont en secondes.

| Appel | Rôle |
|---|---|
| `bbfx.music.load(chemin)` | Ouvre un morceau. Annulable dans le Studio. |
| `bbfx.music.unload()` | Retire le morceau. |
| `bbfx.music.play()` | Lance la lecture. |
| `bbfx.music.pause()` | Met en pause. |
| `bbfx.music.stop()` | Arrête et revient au début. |
| `bbfx.music.isPlaying()` | Dit si le show avance. |
| `bbfx.music.seek(secondes)` | Va à cet instant. |
| `bbfx.music.getPosition()` | Instant en cours. |
| `bbfx.music.isReady()` | Dit si le morceau est lu. |
| `bbfx.music.isAnalyzed()` | Dit si le tempo et les coups sont connus. |
| `bbfx.music.getError()` | Rend l'erreur, ou un texte vide. |
| `bbfx.music.getMap()` | Rend le tempo, les coups et les parties du morceau ; rien tant qu'il n'est pas analysé. |
| `bbfx.music.setGrid(bpm, premierTemps)` | Corrige le tempo, de 20 à 400, et l'instant du premier temps. |
| `bbfx.music.setVolume(volume)` | Règle le volume. |
| `bbfx.music.getVolume()` | Lit le volume. |
| `bbfx.music.setLatency(millisecondes)` | Règle le décalage entre l'image et le son. |
| `bbfx.music.getLatency()` | Lit ce décalage. |

## score

La partition. Les mesures se comptent à partir de 1.

| Appel | Rôle |
|---|---|
| `bbfx.score.write(sections, moments)` | Remplace la partition. Annulable dans le Studio. |
| `bbfx.score.build(sections, moments)` | Rend la même partition sans la poser. |
| `bbfx.score.text()` | Rend la partition écrite en Lua. |
| `bbfx.score.section([nom])` | Rend la section en cours, ou celle de ce nom : `index`, `name`, `bar`, `bars`, `scene`, `progress`. |
| `bbfx.score.jump(section)` | Va au début d'une section à la fin de la mesure. La section se donne par son nom ou son rang. |

## timeline

Des animations écrites en Lua

| Appel | Rôle |
|---|---|
| `bbfx.timeline.create([options])` | Crée une petite timeline ; options `duration`, `loop`, `speed`. `addKey(instant, valeur, courbe)` : la courbe, donnée par son nom, mène jusqu'à cette valeur. `addEvent(instant, fonction)` appelle la fonction au passage. `update(dt)` s'appelle à chaque image. Relancée après sa fin, elle repart du début ; avec une vitesse négative, elle va à l'envers. L'objet rendu a : addKey, addEvent, play, pause, stop, seek, setSpeed, setLoop, getValue, getCurrentTime, getDuration, isPlaying, clearKeys, clearEvents, update. |

## easing

Des courbes d'accélération. Elles prennent et rendent un nombre de 0 à 1.

| Appel | Rôle |
|---|---|
| `bbfx.easing.linear(t)` | Sans accélération. |
| `bbfx.easing.easeInQuad(t)` | Départ lent, courbe au carré. |
| `bbfx.easing.easeOutQuad(t)` | Arrivée lente, courbe au carré. |
| `bbfx.easing.easeInOutQuad(t)` | Départ et arrivée lents, courbe au carré. |
| `bbfx.easing.easeInCubic(t)` | Départ lent, courbe au cube. |
| `bbfx.easing.easeOutCubic(t)` | Arrivée lente, courbe au cube. |
| `bbfx.easing.easeInOutCubic(t)` | Départ et arrivée lents, courbe au cube. |
| `bbfx.easing.easeInSine(t)` | Départ lent, courbe douce. |
| `bbfx.easing.easeOutSine(t)` | Arrivée lente, courbe douce. |
| `bbfx.easing.easeInOutSine(t)` | Départ et arrivée lents, courbe douce. |
| `bbfx.easing.easeInExpo(t)` | Départ très lent. |
| `bbfx.easing.easeOutExpo(t)` | Arrivée très lente. |
| `bbfx.easing.easeInOutExpo(t)` | Départ et arrivée très lents. |
| `bbfx.easing.easeInCirc(t)` | Départ lent, en arc de cercle. |
| `bbfx.easing.easeOutCirc(t)` | Arrivée lente, en arc de cercle. |
| `bbfx.easing.easeInOutCirc(t)` | Départ et arrivée lents, en arc de cercle. |
| `bbfx.easing.easeInBack(t)` | Recule un peu avant de partir. |
| `bbfx.easing.easeOutBack(t)` | Dépasse un peu avant de s'arrêter. |
| `bbfx.easing.easeInOutBack(t)` | Recule au départ et dépasse à l'arrivée. |
| `bbfx.easing.easeInElastic(t)` | Élastique au départ. |
| `bbfx.easing.easeOutElastic(t)` | Élastique à l'arrivée. |
| `bbfx.easing.easeInOutElastic(t)` | Élastique aux deux bouts. |
| `bbfx.easing.easeInBounce(t)` | Rebondit au départ. |
| `bbfx.easing.easeOutBounce(t)` | Rebondit à l'arrivée. |
| `bbfx.easing.easeInOutBounce(t)` | Rebondit aux deux bouts. |
| `bbfx.easing.lerp(a, b, t [, courbe])` | Va de `a` à `b` selon `t`, avec une courbe donnée par son nom. |
| `bbfx.easing.lerpColor(r1, g1, b1, r2, g2, b2, t [, courbe])` | Va d'une couleur à une autre. |
| `bbfx.easing.lerpVec3(x1, y1, z1, x2, y2, z2, t [, courbe])` | Va d'un point à un autre. |
| `bbfx.easing.bezier(t, p0, p1, p2, p3)` | Courbe de Bézier. |
| `bbfx.easing.names()` | Liste des courbes. |

## midi

Les appareils MIDI

| Appel | Rôle |
|---|---|
| `bbfx.midi.listInputPorts()` | Liste des entrées. |
| `bbfx.midi.listOutputPorts()` | Liste des sorties. |
| `bbfx.midi.getCC(canal, numéro)` | Dernière valeur d'un contrôleur, de 0 à 1. |
| `bbfx.midi.isNoteOn(canal, note)` | Dit si une note est tenue. |
| `bbfx.midi.getNoteVelocity(canal, note)` | Force d'une note, de 0 à 1. |
| `bbfx.midi.sendCC(sortie, canal, numéro, valeur)` | Envoie un contrôleur ; valeur de 0 à 127. |
| `bbfx.midi.sendNoteOn(sortie, canal, note, force)` | Envoie une note ; force de 0 à 127. |
| `bbfx.midi.sendNoteOff(sortie, canal, note)` | Arrête une note. |
| `bbfx.midi.learn(nom, fonction)` | Attend un geste ; la fonction reçoit le genre (`cc` ou `note`), le canal, le numéro et la valeur, de 0 à 1. |
| `bbfx.midi.cancelLearn()` | Annule l'attente. |

## osc

Les messages OSC

| Appel | Rôle |
|---|---|
| `bbfx.osc.send("adresse_ip:port", adresse, …)` | Envoie un message ; port 8000 s'il n'est pas donné. `42` part en nombre entier, `42.0` en nombre à virgule, vrai et faux en 1 et 0. |
| `bbfx.osc.on(motif, fonction)` | Appelle la fonction à chaque message qui correspond, avec l'adresse puis les valeurs ; rend un numéro. Dans le motif, `*` remplace n'importe quelle suite jusqu'au `/` suivant, `?` un caractère. |
| `bbfx.osc.off(numéro)` | Arrête l'écoute. |
| `bbfx.osc.get(adresse)` | Dernière valeur reçue à cette adresse. |
| `bbfx.osc.listen(port)` | Écoute un port. |
| `bbfx.osc.discoveredAddresses()` | Adresses reçues jusqu'ici, 5 000 au plus. |

## artnet

Le DMX par le réseau

| Appel | Rôle |
|---|---|
| `bbfx.artnet.send(ip, univers, canal, valeur)` | Donne à un canal une valeur de 0 à 255 ; univers de 0 à 32767. BBFx la tient jusqu'à la suivante. Rend vrai, ou faux et la raison : rien n'est pris tant que l'envoi aux appareils est coupé. |
| `bbfx.artnet.sendBulk(ip, univers, début, valeurs)` | Pareil pour plusieurs canaux à la suite. Des valeurs écrites à virgule et toutes entre 0 et 1, comme `{ 1.0, 0.5 }`, sont des parts de la pleine valeur. |
| `bbfx.artnet.release(ip, univers)` | Ne tient plus cet univers : ses canaux retombent à zéro. |
| `bbfx.artnet.onReceive(univers, fonction)` | Appelle la fonction à chaque réception, avec le numéro de l'univers puis les canaux ; rend un numéro. |
| `bbfx.artnet.off(numéro)` | Arrête l'écoute. |
| `bbfx.artnet.getChannels(univers)` | Les 512 derniers canaux reçus, de 0 à 1. |
| `bbfx.artnet.listen()` | Commence à écouter, sur le port 6454. |
| `bbfx.artnet.stop()` | Arrête d'écouter. |
| `bbfx.artnet.problem()` | Rend ce qui empêche de recevoir, par exemple un port pris par un autre programme, ou `nil`. |

## light

Les gestes du pupitre de lumière, donnés à `bbfx.light(geste)`. `look:Bleu` rappelle l'état lumineux Bleu, `look:Bleu@8` avec un fondu de 8 battements. `blackout` met ou retire le noir. `freeze` fige la lumière ou la relâche. `flash` donne la pleine lumière pendant un battement, `flash:4` pendant 4. Ces trois gestes acceptent aussi `:on` et `:off`. `master:0.8` règle le Général. Un pad, la partition et la Timeline emploient les mêmes gestes.

## fixtures

La bibliothèque des appareils de lumière. Une fiche se nomme `marque/modèle`, comme `ereimul/elidy-s`. Son contenu est décrit dans [le format d'une fiche](format-fiche.md).

| Appel | Rôle |
|---|---|
| `bbfx.fixtures.list()` | Rend toutes les fiches : `id`, `maker`, `model`, `kind`, et `own`, vrai pour une fiche à toi. Attend que la bibliothèque soit lue. |
| `bbfx.fixtures.search(mots [, combien])` | Cherche des fiches par la marque, le modèle ou le genre. |
| `bbfx.fixtures.get(id)` | Rend la fiche entière, avec la place de chaque canal ; ou `nil` et la raison. |
| `bbfx.fixtures.import(chemin)` | Ajoute à ta bibliothèque les fiches d'un fichier `.json`, `.qxf`, `.gdtf` ou `.mvr`. Rend leurs noms, puis la première faute s'il y en a une. |
| `bbfx.fixtures.importSoon(chemin)` | Pareil, sans arrêter l'image. Demande le résultat avec `imported`. |
| `bbfx.fixtures.imported()` | Rend le résultat d'`importSoon`, une seule fois : `path`, `ids`, `placed` (nombre d'appareils placés) et `error`. `nil` tant que rien n'est arrivé. |
| `bbfx.fixtures.rig(chemin)` | Lit une installation `.mvr` sans rien poser : pour chaque appareil, `name`, `profile`, `mode`, `universe`, `channel`, `place` et `turn`. Rend `nil` et la raison si le fichier est refusé. |
| `bbfx.fixtures.convert(chemin [, marque])` | Rend la fiche d'un fichier, en texte, sans l'ajouter à la bibliothèque. |
| `bbfx.fixtures.check(texte)` | Contrôle le texte d'une fiche. Rend la fiche réécrite, ou `nil` et l'endroit de la faute. |
| `bbfx.fixtures.play(id, mode, niveau)` | Rend les octets que reçoit un appareil tenu en blanc à ce niveau, puis la lumière qu'il donne, de 0 à 1. |
| `bbfx.fixtures.address(id, mode, numéro, univers, canal)` | Rend l'univers et le canal du énième appareil d'une suite qui commence à cette adresse. Un mode vide est le premier de la fiche. |
| `bbfx.fixtures.refresh()` | Relit la bibliothèque, après un fichier ajouté à la main. |

## gamepad

Les manettes. Le premier argument est le numéro de la manette, à partir de 0. `joystick` est un autre nom de `gamepad`.

| Appel | Rôle |
|---|---|
| `bbfx.gamepad.count()` | Nombre de manettes. |
| `bbfx.gamepad.getName(n)` | Nom. |
| `bbfx.gamepad.getType(n)` | Genre : `PS4`, `PS5`, `Xbox`, `SwitchPro` ou `Generic`. |
| `bbfx.gamepad.getAxisValue(n, axe)` | Valeur d'un axe, de -1 à 1. |
| `bbfx.gamepad.isButtonDown(n, bouton)` | Bouton tenu. |
| `bbfx.gamepad.isPressed(n, bouton)` | Comme `isButtonDown`. |
| `bbfx.gamepad.getLeftStick(n)` | Stick gauche : x, y. |
| `bbfx.gamepad.getRightStick(n)` | Stick droit : x, y. |
| `bbfx.gamepad.getTriggers(n)` | Gâchettes : gauche, droite, de 0 à 1. |
| `bbfx.gamepad.rumble(n, grave, aigu, durée_ms)` | Fait vibrer ; forces de 0 à 1. |
| `bbfx.gamepad.rumbleTriggers(n, gauche, droite, durée_ms)` | Fait vibrer les gâchettes ; forces de 0 à 1. |
| `bbfx.gamepad.stopRumble(n)` | Arrête la vibration. |
| `bbfx.gamepad.hasGyro(n)` | Dit s'il y a un gyroscope. |
| `bbfx.gamepad.hasAccel(n)` | Dit s'il y a un accéléromètre. |
| `bbfx.gamepad.getGyro(n)` | Gyroscope : x, y, z, en degrés par seconde. |
| `bbfx.gamepad.getAccel(n)` | Accéléromètre : x, y, z, en mètres par seconde carrée. |
| `bbfx.gamepad.calibrateGyro(n)` | Remet le gyroscope à zéro ; pose la manette avant. |
| `bbfx.gamepad.setGyroFilter(bruit_mouvement, bruit_mesure)` | Règle l'adoucissement du gyroscope. |
| `bbfx.gamepad.hasTouchpad(n)` | Dit s'il y a un pavé tactile. |
| `bbfx.gamepad.getTouchpadFingers(n)` | Doigts posés : `count`, leur nombre, et `fingers`, avec `down`, `x`, `y` et `pressure` pour chacun. |
| `bbfx.gamepad.hasLED(n)` | Dit s'il y a un voyant réglable. |
| `bbfx.gamepad.setLED(n, r, v, b)` | Couleur du voyant, de 0 à 255. |
| `bbfx.gamepad.getBatteryPercent(n)` | Charge, de 0 à 100 ; -1 si elle est inconnue. |
| `bbfx.gamepad.getBatteryState(n)` | État de la batterie : `OnBattery`, `Charging`, `Charged`, `NoBattery` ou `Unknown`. |

## joystick

Autre nom de `gamepad`, gardé pour les anciens scripts : mêmes fonctions.

## gamepadMapping

Les fichiers de réglage de manette

| Appel | Rôle |
|---|---|
| `bbfx.gamepadMapping.loadFile(chemin)` | Lit un fichier. |
| `bbfx.gamepadMapping.saveFile(chemin, profil)` | Écrit un fichier. |

## textureShare

L'image partagée avec d'autres logiciels. Pas inclus dans BBFx : aucune image ne part ni n'arrive.

| Appel | Rôle |
|---|---|
| `bbfx.textureShare.backend()` | Moyen utilisé ; rend `Null`. |
| `bbfx.textureShare.listSources()` | Images proposées par les autres logiciels ; la liste est vide. |
| `bbfx.textureShare.createReceiver(nom)` | Reçoit une image. L'objet rendu a : getTextureName, update, release, backend. |

## noise

Des bruits

| Appel | Rôle |
|---|---|
| `bbfx.noise.simplex2D(x, y [, tirage])` | Bruit simplex à 2 dimensions. |
| `bbfx.noise.simplex3D(x, y, z [, tirage])` | Bruit simplex à 3 dimensions. |
| `bbfx.noise.simplex4D(x, y, z, w [, tirage])` | Bruit simplex à 4 dimensions. |
| `bbfx.noise.worley2D(x, y [, tirage])` | Bruit à cellules, 2 dimensions. |
| `bbfx.noise.worley3D(x, y, z [, tirage])` | Bruit à cellules, 3 dimensions. |
| `bbfx.noise.curl2D(x, y, tirage)` | Champ de tourbillons, 2 dimensions. |
| `bbfx.noise.curl3D(x, y, z, tirage)` | Champ de tourbillons, 3 dimensions. |
| `bbfx.noise.fbm2D(x, y [, options])` | Plusieurs couches de bruit ; options `octaves`, `lacunarity`, `gain`, `seed`. |
| `bbfx.noise.generateTexture(largeur, hauteur [, options])` | Fabrique une texture et rend son nom ; options `kind` (simplex, worley, fbm), `scale`, `octaves`, `seed`. Chaque réglage a la sienne ; les 32 dernières sont gardées. |

## fractals

Des textures de fractales. Chaque réglage a la sienne ; les 32 dernières sont gardées.

| Appel | Rôle |
|---|---|
| `bbfx.fractals.mandelbrot(largeur, hauteur [, options])` | Options `centerX`, `centerY`, `zoom`, `maxIter`, `colorScheme` (rainbow, fire, ocean, grayscale). |
| `bbfx.fractals.julia(largeur, hauteur [, options])` | Options `cReal`, `cImag`, `zoom`, `maxIter`, `colorScheme`. |

## geometry

Des formes calculées

| Appel | Rôle |
|---|---|
| `bbfx.geometry.createSphere(nom, rayon, anneaux, segments)` | Fabrique une boule. |
| `bbfx.geometry.createPlane(nom, largeur, hauteur, divisions_x, divisions_y)` | Fabrique un plan. |
| `bbfx.geometry.createCylinder(nom, rayon, hauteur, segments)` | Fabrique un cylindre. |
| `bbfx.geometry.createTorus(nom, grand_rayon, petit_rayon, anneaux, segments)` | Fabrique un anneau. |
| `bbfx.geometry.createMesh(nom, sommets, indices [, matière])` | Fabrique une forme à partir de points. `sommets` est une seule liste, avec huit nombres par point : position x, y, z, normale x, y, z, texture u, v. `indices` donne trois numéros par triangle, à partir de 0. Rend le nom, ou un texte vide si un triangle est incomplet ou désigne un point absent : le journal dit lequel. |
| `bbfx.geometry.updateVertices(nom, sommets)` | Déplace les points d'une forme. Même liste que pour `createMesh`, avec le même nombre de points. |

## sdf

Des formes décrites par une distance

| Appel | Rôle |
|---|---|
| `bbfx.sdf.sphere(x, y, z, cx, cy, cz, rayon)` | Distance à une boule. |
| `bbfx.sdf.box(x, y, z, cx, cy, cz, hx, hy, hz)` | Distance à une boîte. |
| `bbfx.sdf.torus(x, y, z, cx, cy, cz, grand_rayon, petit_rayon)` | Distance à un anneau. |
| `bbfx.sdf.opUnion(d1, d2)` | Réunit deux formes. |
| `bbfx.sdf.opIntersection(d1, d2)` | Garde la partie commune. |
| `bbfx.sdf.opSubtraction(d1, d2)` | Creuse une forme avec l'autre. |
| `bbfx.sdf.opSmoothUnion(d1, d2, k)` | Réunit deux formes en les fondant. |
| `bbfx.sdf.toMesh(nom, fonction, x0, y0, z0, x1, y1, z1, finesse)` | Transforme la forme en objet 3D ; finesse de 256 au plus. |

## lsystem

Des arbres et des motifs qui poussent

| Appel | Rôle |
|---|---|
| `bbfx.lsystem.create(options)` | La table est obligatoire, même vide. Options `axiom`, `rules`, `iterations`, `angle`, `step`. L'objet rendu a : derive, generateMesh, setIterations, setAngle, setStep. Un motif de plus de deux millions de signes est refusé. |

## renderTexture

Rendre la scène dans une texture

| Appel | Rôle |
|---|---|
| `bbfx.renderTexture.create(nom, largeur, hauteur [, options])` | Options `format`, `depthBuffer`, `msaa`. `format` : RGBA8 ou RGBA16F. L'objet rendu a : getTextureName, getWidth, getHeight, setCamera(nom), update, readPixels, release. La caméra de la scène s'appelle `MainCamera`. La texture montre la scène seule, à ses propres proportions, sans texte superposé ni repère de l'éditeur. Avec `depthBuffer = false`, le dernier objet dessiné couvre les autres, même plus proches. `readPixels` rend quatre nombres de 0 à 255 par point, depuis le haut à gauche : rouge, vert, bleu, opacité. |

## frameBuffer

L'image affichée

| Appel | Rôle |
|---|---|
| `bbfx.frameBuffer.saveToFile(chemin [, texture])` | Enregistre une texture dans un fichier PNG ; sans texture, l'image de la scène. Le dossier doit exister. Rend vrai si le fichier est écrit. |
| `bbfx.frameBuffer.getPixel(texture, x, y)` | Couleur d'un point : rouge, vert, bleu et opacité, de 0 à 255. |
| `bbfx.frameBuffer.getResolution([texture])` | Taille d'une texture ; sans texture, taille de l'image calculée. |

## compositor

Les effets d'image. Dans le Studio, un nœud d'effet est plus simple : il se règle et s'enregistre avec le projet.

| Appel | Rôle |
|---|---|
| `bbfx.compositor.listAvailable()` | Liste des effets. |
| `bbfx.compositor.enable(nom)` | Allume un effet sur la scène. |
| `bbfx.compositor.disable(nom)` | Éteint un effet. |
| `bbfx.compositor.registerCustom(nom, script)` | Ajoute un effet écrit dans la langue d'OGRE. Rend vrai si le script définit bien un effet de ce nom. |

## media

La vidéo lue par ffmpeg

| Appel | Rôle |
|---|---|
| `bbfx.media.ffmpegAvailable()` | Dit si ffmpeg est installé. |
| `bbfx.media.openVideo(chemin [, options])` | Ouvre une vidéo ; options `width`, `height`, `fps`. L'objet rendu a : ok, play, pause, stop, seek, setSpeed, setLoop, update(dt) à appeler à chaque image, close, getTextureName, isOpen, isPlaying, getWidth, getHeight, getFPS. |

## images

Les images

| Appel | Rôle |
|---|---|
| `bbfx.images.load(chemin)` | Charge une image. L'objet rendu a : getTextureName, release. |

## sequences

Les suites d'images

| Appel | Rôle |
|---|---|
| `bbfx.sequences.loadGif(chemin)` | Charge un GIF animé. L'objet rendu a : setFPS, getFPS, setLoop, play, pause, stop, update(dt), release, getTextureName, frameCount, currentIndex, isPlaying. |
| `bbfx.sequences.loadSequence(dossier, motif, début, fin)` | Charge une suite d'images numérotées, par exemple `loadSequence("dossier", "image_%04d.png", 1, 100)`. Le motif est un nom de fichier, sans dossier. Rend le même objet. |

## models

Les objets 3D d'autres formats

| Appel | Rôle |
|---|---|
| `bbfx.models.isAvailable()` | Dit si l'import est compilé. |
| `bbfx.models.import(chemin)` | Importe un objet. L'objet rendu a : getMeshName, à donner à un `SceneObjectNode`. |

## scene

Les scènes du projet

| Appel | Rôle |
|---|---|
| `bbfx.scene.applyPreset(graphe [, { add = true }])` | Remplace les nœuds du projet par ceux-ci, ou les ajoute. Annulable. |
| `bbfx.scene.activate(nom [, battements])` | Met une scène à l'image, avec son passage : tout de suite, au prochain battement (1) ou à la prochaine mesure (4). Un nom vide montre le décor commun. |
| `bbfx.scene.transition(nom, passage [, durée] [, battements])` | Pareil, avec ce [passage](../guide/scenes-partition.md) et cette durée en battements. |
| `bbfx.scene.current()` | Rend le nom de la scène à l'image. |

## output

Les sorties

| Appel | Rôle |
|---|---|
| `bbfx.output.applyTemplate(sorties)` | Remplace les sorties. Annulable. Chaque sortie est une table, par exemple `{ width = 1280, height = 720 }`. |

## assets

Les fichiers partagés, reconnus par leur empreinte

| Appel | Rôle |
|---|---|
| `bbfx.assets.load_pack(fichier_lua)` | Charge une liste de fichiers ; rend leur nombre. |
| `bbfx.assets.load(nom)` | Charge l'image de ce nom dans le moteur ; rend son nom de fichier, ou un texte vide si elle manque. |
| `bbfx.assets.resolve(nom)` | Rend le nom de fichier d'une image de la liste, ou un texte vide. |
| `bbfx.assets.download(adresse, empreinte, fonction)` | Télécharge en https et vérifie l'empreinte, sans arrêter l'image ; appelle la fonction avec le chemin, puis l'erreur. Sans fonction, l'image s'arrête jusqu'à la réponse, deux minutes au plus, et l'appel rend les deux. |
| `bbfx.assets.compute_sha256(chemin)` | Calcule l'empreinte d'un fichier. |
| `bbfx.assets.is_cached(empreinte)` | Dit si le fichier est déjà là. |
| `bbfx.assets.cache_path(empreinte)` | Rend l'endroit où il est rangé. |
| `bbfx.assets.cache_root()` | Rend le dossier de rangement. |
| `bbfx.assets.entry_count()` | Nombre de fichiers connus. |

## fs

Les fichiers

| Appel | Rôle |
|---|---|
| `bbfx.fs.readFile(chemin)` | Lit un fichier. |
| `bbfx.fs.writeFile(chemin, contenu)` | Écrit un fichier. Rend vrai s'il est écrit en entier ; sinon l'ancien reste. |
| `bbfx.fs.readLines(chemin)` | Lit un fichier ligne par ligne. |
| `bbfx.fs.exists(chemin)` | Dit si un fichier existe. |
| `bbfx.fs.listDir(chemin)` | Liste un dossier. |

## json

Le format JSON

| Appel | Rôle |
|---|---|
| `bbfx.json.encode(valeur)` | Transforme une valeur Lua en texte JSON. Une table qui se contient est une erreur. |
| `bbfx.json.decode(texte)` | Transforme un texte JSON en valeur Lua. |

## http

Le web

| Appel | Rôle |
|---|---|
| `bbfx.http.get(adresse, fonction [, délai])` | Lit une adresse ; la fonction reçoit une table : `status`, `body`, `bytes`, `error`, `headers`. Un en-tête se trouve en majuscules ou en minuscules, comme tu veux. Délai en secondes. |
| `bbfx.http.getSync(adresse [, délai])` | Lit une adresse et attend. |
| `bbfx.http.post(adresse, options, fonction)` | Envoie des données ; options `body`, `headers`, `timeout`. |
| `bbfx.http.download(adresse, chemin, options)` | Télécharge un fichier ; options `sha256`, `timeout`, `onProgress`, `onComplete`. `onComplete` reçoit vrai ou faux, le chemin et l'erreur. Une page absente est un échec, et un échec garde l'ancien fichier. |
| `bbfx.http.sha256File(chemin)` | Empreinte d'un fichier. |
| `bbfx.http.pump()` | Traite les réponses arrivées. Le Studio le fait à chaque image. |
| `bbfx.http.waitIdle([délai])` | Attend la fin des lectures. |

## websocket

Une liaison continue. Pas inclus dans BBFx : la liaison est toujours refusée.

| Appel | Rôle |
|---|---|
| `bbfx.websocket.connect(adresse, { onOpen, onMessage, onClose, onError })` | Appelle `onError` et rend un objet dont `isSupported()` vaut faux. L'objet a : send, sendBinary, close, isSupported, lastError. |

## plugin

Les plugins

| Appel | Rôle |
|---|---|
| `bbfx.plugin.scan()` | Relit les dossiers. |
| `bbfx.plugin.list()` | Liste des plugins. |
| `bbfx.plugin.info(id)` | Fiche d'un plugin. |
| `bbfx.plugin.validatePath(dossier)` | Contrôle un dossier de plugin. |
| `bbfx.plugin.userDir()` | Dossier des plugins de l'utilisateur. |
| `bbfx.plugin.bundledDir()` | Dossier des plugins livrés. |
| `bbfx.plugin.currentBBFxVersion()` | Version de BBFx. |
| `bbfx.plugin.load(id)` | Charge. |
| `bbfx.plugin.enable(id)` | Active. |
| `bbfx.plugin.disable(id)` | Désactive. |
| `bbfx.plugin.unload(id)` | Décharge. |
| `bbfx.plugin.reload(id)` | Recharge. |
| `bbfx.plugin.install(chemin)` | Installe un fichier ZIP ou un dossier. |
| `bbfx.plugin.uninstall(id)` | Désinstalle. |
| `bbfx.plugin.installFromUrl(adresse [, empreinte] [, fonction])` | Télécharge et installe. |
| `bbfx.plugin.autoEnableFromSettings()` | Active les plugins qui l'étaient à la dernière séance. |

## authoring

L'écriture de plugins

| Appel | Rôle |
|---|---|
| `bbfx.authoring.writePlugin(fiche, code [, fichiers])` | Écrit un plugin dans le dossier de l'utilisateur ; rend son dossier, ou rien et l'erreur. La fiche a : `id`, `name`, `version`, `author`, `description`, `license`, `category`, `tags`, `permissions`, `overwrite`. |
| `bbfx.authoring.exportScenePreset(fiche, graphe)` | Écrit un plugin qui contient une scène. |
| `bbfx.authoring.exportOutputTemplate(fiche, sorties)` | Écrit un plugin qui contient des sorties. |
| `bbfx.authoring.exportSubgraph(fiche, graphe)` | Écrit un plugin qui contient des nœuds. |
| `bbfx.authoring.validatePath(dossier)` | Contrôle un dossier : `ok` et `errors`. |
| `bbfx.authoring.detectPermissions(code)` | Devine les droits demandés par un code. |
| `bbfx.authoring.isValidId(id)` | Dit si un identifiant est accepté. |
| `bbfx.authoring.suggestId(auteur, nom)` | Propose un identifiant. |
| `bbfx.authoring.slugify(texte)` | Transforme un texte en identifiant : `Éclair d'été` donne `eclair-ete`. |

## hotreload

Le rechargement automatique des plugins modifiés

| Appel | Rôle |
|---|---|
| `bbfx.hotreload.setEnabled(oui)` | Allume ou éteint. |
| `bbfx.hotreload.isEnabled()` | Dit s'il est allumé. |
| `bbfx.hotreload.tick()` | Vérifie tout de suite, et recharge les plugins modifiés. |
| `bbfx.hotreload.invalidate()` | Oublie les dates connues. |
| `bbfx.hotreload.watchedCount()` | Nombre de fichiers surveillés. |
| `bbfx.hotreload.reloadsPerformed()` | Nombre de rechargements faits. |

## community

Le catalogue en ligne

| Appel | Rôle |
|---|---|
| `bbfx.community.refresh(fonction)` | Relit le catalogue. |
| `bbfx.community.list()` | Tous les plugins du catalogue. |
| `bbfx.community.search(texte)` | Cherche. |
| `bbfx.community.info(id)` | Fiche d'un plugin. |
| `bbfx.community.size()` | Nombre de plugins. |
| `bbfx.community.loadFromFile(chemin)` | Lit un catalogue dans un fichier. |
| `bbfx.community.loadFromString(texte)` | Lit un catalogue dans un texte. |
| `bbfx.community.indexUrl()` | Adresse du catalogue. |
| `bbfx.community.setIndexUrl(adresse)` | Change l'adresse. |
| `bbfx.community.lastError()` | Dernière erreur. |

## ratings

Les avis du catalogue

| Appel | Rôle |
|---|---|
| `bbfx.ratings.cached(numéro)` | Avis déjà lus. |
| `bbfx.ratings.setRepo(dépôt)` | Dépôt d'où viennent les avis. |
| `bbfx.ratings.injectForTests(numéro, pour, contre)` | Réservé aux essais. |

## github

La publication de plugins

| Appel | Rôle |
|---|---|
| `bbfx.github.beginDeviceFlow()` | Commence la connexion ; rend le code à saisir sur le site. |
| `bbfx.github.pollDeviceFlow(code)` | Demande si la connexion est faite ; `code` est la table rendue par `beginDeviceFlow`. |
| `bbfx.github.storeToken(jeton [, nom])` | Garde le jeton, chiffré. Sans nom, BBFx le demande à GitHub. |
| `bbfx.github.storedToken()` | Rend le jeton gardé. |
| `bbfx.github.storedLogin()` | Rend le nom gardé. |
| `bbfx.github.isAuthenticated()` | Dit si l'on est connecté. |
| `bbfx.github.whoami()` | Rend le nom du compte. |
| `bbfx.github.forkUpstream()` | Copie le dépôt du catalogue. |
| `bbfx.github.ensureBranch(branche, empreinte)` | Prépare une branche. |
| `bbfx.github.commitFile(branche, chemin, contenu, message [, ancienne])` | Dépose un fichier. |
| `bbfx.github.openPullRequest(branche, titre, texte)` | Propose l'ajout. |
| `bbfx.github.encodeToken(jeton)` | Chiffre un jeton. |
| `bbfx.github.decodeToken(texte)` | Déchiffre un jeton. |

## deeplink

Les liens bbfx://

| Appel | Rôle |
|---|---|
| `bbfx.deeplink.parse(lien)` | Lit un lien sans l'exécuter. |
| `bbfx.deeplink.dispatch(lien)` | Exécute un lien. |

## ui

Les panneaux des plugins. Ces fonctions s'appellent pendant le dessin d'un panneau. Une fonction qui règle une valeur (case, curseur, saisie, liste, couleur) rend d'abord vrai si elle vient de changer, puis la valeur à garder : `local change, v = bbfx.ui.sliderFloat("Force", v, 0, 1)`. Un bouton rend vrai au clic, un titre ou un onglet rend vrai quand il est ouvert.

| Appel | Rôle |
|---|---|
| `bbfx.ui.registerPanel(titre, fonction)` | Ajoute un panneau. |
| `bbfx.ui.unregisterPanel(titre)` | Retire un panneau. |
| `bbfx.ui.registerInspectorWidget(réglage, fonction)` | Remplace le réglage de ce nom dans la partie **Réglages** de l'Inspecteur. La fonction reçoit le nœud, le réglage et la valeur ; elle rend vrai si la valeur change, puis la valeur. |
| `bbfx.ui.text(texte)` | Texte. |
| `bbfx.ui.textColored(r, v, b, a, texte)` | Texte en couleur. |
| `bbfx.ui.textDisabled(texte)` | Texte gris. |
| `bbfx.ui.textWrapped(texte)` | Texte qui va à la ligne. |
| `bbfx.ui.bulletText(texte)` | Texte avec une puce. |
| `bbfx.ui.tooltip(texte)` | Infobulle de l'élément précédent. |
| `bbfx.ui.button(texte [, largeur] [, hauteur])` | Bouton ; rend vrai au clic. |
| `bbfx.ui.smallButton(texte)` | Petit bouton. |
| `bbfx.ui.radioButton(texte, actif)` | Bouton rond. |
| `bbfx.ui.checkbox(texte, valeur)` | Case à cocher. |
| `bbfx.ui.sliderFloat(texte, valeur, min, max)` | Curseur décimal. |
| `bbfx.ui.sliderFloat2(texte, x, y, min, max)` | Deux curseurs. |
| `bbfx.ui.sliderFloat3(texte, x, y, z, min, max)` | Trois curseurs. |
| `bbfx.ui.sliderFloat4(texte, x, y, z, w, min, max)` | Quatre curseurs. |
| `bbfx.ui.sliderInt(texte, valeur, min, max)` | Curseur entier. |
| `bbfx.ui.inputFloat(texte, valeur [, pas])` | Nombre décimal à taper. |
| `bbfx.ui.inputInt(texte, valeur [, pas])` | Nombre entier à taper. |
| `bbfx.ui.inputText(texte, valeur [, longueur])` | Texte à taper. |
| `bbfx.ui.combo(texte, choix, liste)` | Liste déroulante. Le premier choix porte le numéro 0. |
| `bbfx.ui.listBox(texte, choix, liste [, hauteur])` | Liste. Le premier choix porte le numéro 0. |
| `bbfx.ui.colorEdit3(texte, r, v, b)` | Couleur. |
| `bbfx.ui.colorEdit4(texte, r, v, b, a)` | Couleur avec opacité. |
| `bbfx.ui.colorPicker3(texte, r, v, b)` | Grande palette. |
| `bbfx.ui.plotLines(texte, valeurs [, …])` | Courbe. |
| `bbfx.ui.plotHistogram(texte, valeurs [, …])` | Barres. |
| `bbfx.ui.progressBar(part [, texte] [, largeur] [, hauteur])` | Barre d'avancement. |
| `bbfx.ui.image(texture, largeur, hauteur)` | Une image, par le nom d'une texture livrée ou par celui que rend `getTextureName` après `bbfx.images.load(chemin)`. Rend `true` une fois l'image affichée : elle se charge à la première demande. |
| `bbfx.ui.sameLine([décalage] [, espace])` | Reste sur la même ligne. |
| `bbfx.ui.newLine()` | Passe à la ligne. |
| `bbfx.ui.separator()` | Trait. |
| `bbfx.ui.spacing()` | Espace. |
| `bbfx.ui.indent([largeur])` | Décale vers la droite. |
| `bbfx.ui.unindent([largeur])` | Revient vers la gauche. |
| `bbfx.ui.columns(n)` | Met en colonnes. |
| `bbfx.ui.nextColumn()` | Colonne suivante. |
| `bbfx.ui.collapsingHeader(texte)` | Titre repliable. |
| `bbfx.ui.treeNode(texte)` | Branche repliable. |
| `bbfx.ui.treePop()` | Ferme la branche. |
| `bbfx.ui.beginTabBar(id)` | Ouvre une rangée d'onglets. |
| `bbfx.ui.endTabBar()` | La ferme. |
| `bbfx.ui.beginTabItem(texte)` | Ouvre un onglet. |
| `bbfx.ui.endTabItem()` | Le ferme. |
| `bbfx.ui.openPopup(id)` | Ouvre une fenêtre surgissante. |
| `bbfx.ui.beginPopup(id)` | Commence son contenu. |
| `bbfx.ui.endPopup()` | Le termine. |
| `bbfx.ui.closeCurrentPopup()` | La ferme. |
| `bbfx.ui._setCurrentPluginId(id)` | Usage interne. |
| `bbfx.ui._clearCurrentPluginId()` | Usage interne. |
| `bbfx.ui._unregisterAllForPlugin(id)` | Usage interne. |

## types

Les objets du moteur. Ils servent surtout aux scripts lancés avec `bbfx.exe`.

| Appel | Rôle |
|---|---|
| `bbfx.Engine` | Le moteur : `instance()`, `startRendering`, `stopRendering`, `getSceneManager`, `getRenderWindow`, `screenshot`, `toggleFullscreen`, `setOfflineMode`, `setOnlineMode`, `isOfflineMode`, `getOfflineDt`, `setVideoExporter`, `clearVideoExporter`. |
| `bbfx.Animator` | Le graphe : `instance()`, `addNode`, `addPort(nœudA, sortie, nœudB, entrée)`, `getSource(entrée)` (le nœud qui la conduit), `removeNode`, `getNodeNames`, `getNodeByName`, `renameNode`, `exportDOT`, `renderOneFrame`, `setPreOp`. |
| `bbfx.AnimationNode` | Un nœud : `getName`, `getInput`, `getOutput`, `getInputNames`, `getOutputNames`, `getErrorText`, `update`. |
| `bbfx.AnimationPort` | Une entrée ou une sortie : `getName`, `getFullName`, `getValue`, `setValue`, `getNode`. `asChoice()` dit que chaque nombre entier d'une entrée est un choix : un fondu passe de l'un à l'autre, jamais entre les deux. |
| `bbfx.RootTimeNode` | L'horloge : `instance()`, `reset`, `getTotalTime`, `getBeat`, `getPreviousBeat`, `seekToBeat`, `advance`, `setBPM`, `getBPM`, `update`. Il n'y en a qu'une : `bbfx.RootTimeNode()` rend la même. |
| `bbfx.LuaAnimationNode` | Un nœud calculé en Lua : `LuaAnimationNode(nom, fonction)`, `addInput`, `addOutput`, `setUpdateFunction`, `setRestartFunction`, `setSource`, `update`. La fonction donnée à `setRestartFunction` reçoit un nombre de secondes : BBFx l'appelle au départ d'un export, pour que le nœud reprenne de là. Pour les objets reliés à son entrée `entity` : `getTargetNodeName` et `getTargetSceneNode` donnent le premier, `getTargetNodeNames` et `getTargetSceneNodes` les donnent tous. |
| `bbfx.AccumulatorNode` | Le nœud du même nom : `AccumulatorNode([nom])`. |
| `bbfx.AnimationStateNode` | Le nœud du même nom. |
| `bbfx.PerlinFxNode` | Le nœud du même nom : `PerlinFxNode(forme, copie)`, `enable`, `disable`. |
| `bbfx.WaveVertexShader` | Le nœud du même nom : `WaveVertexShader(forme, copie)`, `enable`, `disable`, `renderOneFrame`. |
| `bbfx.ColorShiftNode` | Le nœud du même nom : `ColorShiftNode(matière)`. |
| `bbfx.TextureBlendNode` | Deux images mêlées par un masque : `TextureBlendNode(nom)`, `setPictures(a, b, masque)`, `getMaterialName`. Voir `lua/textureset.lua`. |
| `bbfx.TextureBlitterNode` | Le nœud du même nom : `TextureBlitterNode(texture)`. |
| `bbfx.ShaderFxNode` | Le nœud du même nom : `ShaderFxNode(nom, forme [, couleur], scène)`, `getMaterialName`. |
| `bbfx.TheoraClipNode` | Le nœud du même nom : `TheoraClipNode(fichier)`, `play`, `pause`, `stop`, `getClip`. |
| `bbfx.AudioCaptureNode` | Le nœud du même nom : `AudioCaptureNode(nom, écoute)`, `hasFreshData`, `tick`. |
| `bbfx.AudioAnalyzerNode` | Le nœud du même nom : `AudioAnalyzerNode(nom, nœud d'écoute)`, `getRMS`, `getPeak`, `getBand`, `tick`. |
| `bbfx.BeatDetectorNode` | Le nœud du même nom : `BeatDetectorNode(nom, analyseur)`. |
| `bbfx.AudioCapture` | L'écoute du son : `AudioCapture([fréquence [, tampon]])`, `start`, `stop`, `isRunning`, `getSampleRate`, `getBufferSize`. |
| `bbfx.PerlinVertexShader` | La déformation de Perlin, sans nœud : `PerlinVertexShader(forme, copie)`, `enable`, `disable`, `renderOneFrame`, `setDisplacement`, `getDisplacement`. |
| `bbfx.TextureBlitter` | Le remplissage d'une texture, sans nœud : `TextureBlitter(texture)`, `blit(r, v, b, a, motif)`. |
| `bbfx.TheoraClip` | Une vidéo : `TheoraClip(fichier)`, `play`, `pause`, `stop`, `frameUpdate`, `setTime`, `getTime`, `setReverse`, `isReversed`, `isPlaying`, `setLoop`, `isLooping`, `getMaterialName`, `getWidth`, `getHeight`. |
| `bbfx.ReversableClip` | Une vidéo avec son double inversé : `ReversableClip(avant, arrière)`, `doReverse`. |
| `bbfx.TextureCrossfader` | Un fondu entre deux textures : `TextureCrossfader(matière, texture1, texture2)`, `crossfade`, `getBeta`. |
| `bbfx.KeyboardManager` | Le clavier : `isKeyDown`, `wasKeyPressed`. |
| `bbfx.MouseManager` | La souris : `getX`, `getY`, `getDX`, `getDY`, `isButtonDown`. |
| `bbfx.GamepadManager` | Les manettes : `getCount`, puis les mêmes fonctions que [`bbfx.gamepad`](#gamepad), de `getName` à `setGyroFilter`. Il se prend par `bbfx.InputManager.instance():getJoystick()`. |
| `bbfx.JoystickManager` | Autre nom de `GamepadManager`. |
| `bbfx.InputManager` | Clavier, souris et manettes : `instance()`, `getKeyboard`, `getMouse`, `getJoystick`, `capture`, et `play(genre, code, état, valeur)` pour refaire un geste, tenu jusqu'à `releasePlayed`. |
| `bbfx.InputRecorder` | Enregistre les gestes : `start(fichier)`, `stop`, `isRecording`, `advanceTime`. Pendant une prise, touches et première manette s'écrivent seules, sauf les touches données à `ignore(code)` ; `recordKey`, `recordAxis`, `recordButton` et `recordBeat` ajoutent un geste. |
| `bbfx.InputPlayer` | Rejoue les gestes : `play(fichier)`, `stop`, `isPlaying`, `getNextEvents`. |
| `bbfx.VideoExporter` | Écrit une suite d'images : `start(dossier)`, `captureFrame`, `stop`, `isExporting`, `getFrameCount`. |
| `bbfx.StatsOverlay` | Les mesures à l'écran : `instance()`, `toggle`, `show`, `hide`, `isVisible`. |
| `bbfx.StdinReader` | Lit ce qu'on tape dans le terminal : `poll`. |
| `bbfx.TcpServer` | Le port de commande local : `TcpServer(port [, nombre [, adresse]])`, `start`, `stop`, `isRunning`, `clientCount`, `pollRaw`, `send`. |
| `bbfx.ParamSpec` | Les réglages d'un nœud : `addParam`, `getFloat`, `getInt`, `getBool`, `getString`, `empty`. |
