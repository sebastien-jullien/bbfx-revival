# La musique

BBFx joue ton morceau, trouve son tempo et cale tout le show dessus. La carte son donne l'heure : l'image et la musique restent ensemble, du début à la fin.

## Choisir un morceau

Dépose un fichier WAV, FLAC, MP3 ou OGG sur la fenêtre de BBFx. Ou ouvre **Connect > Music** et clique sur **Choose a track...**.

BBFx écoute le morceau en entier et en tire quatre choses : le tempo, le premier temps, la batterie et les parties. **Espace** lance la lecture et la met en pause.

| Réglage | Effet |
|---|---|
| **Volume** | Volume du morceau seul. |
| **Delay (ms)** | Au-dessus de 0, l'image attend le son : pour une grande salle. En dessous, elle passe devant : pour un projecteur lent. Le retard de ta carte son est déjà compté. |
| **Change the track...** | Remplace le morceau. |
| **Remove** | L'enlève du projet. |

![Le panneau Music.](../images/p_music.webp)
*Le panneau Music.*

## Corriger le tempo

Sous **Grid**, quatre lampes battent avec la grille. La première, orange, marque le début de chaque mesure. Si elles ne battent pas avec le morceau :

| Ce que tu vois | Ce que tu fais |
|---|---|
| Elles battent deux fois trop lentement, ou trop vite | **x2** ou **/2**. |
| Le tempo est faux | Tape la mesure sur **Tap**, en partant du premier temps d'une mesure. La grille suit à partir du quatrième coup. Ou écris le tempo dans **BPM**. |
| La lampe orange tombe sur le mauvais temps | **-1 beat** ou **+1 beat**. |
| Elles sont un peu en avance ou en retard | **+10 ms** ou **-10 ms**. |
| Le morceau commence par un passage sans rythme | Mets la lecture sur le vrai premier temps, puis clique sur **The first bar starts here**. |

Chaque correction s'annule avec **Ctrl+Z**.

## Les parties du morceau

**Parts of the track** montre les parties trouvées, avec leur énergie. BBFx leur donne un nom : `intro`, `verse`, `build`, `drop`, `break`, `outro`.

**Make the sections of the show with them** en fait les sections de la [partition](scenes-partition.md). Attention : elles remplacent celles que tu avais écrites. **Ctrl+Z** les ramène.

## Relier la musique au graphe

Crée un `MusicNode`. Ses sorties suivent le morceau :

| Sortie | Ce qu'elle donne |
|---|---|
| `kick`, `snare`, `hat` | Un coup à chaque grosse caisse, caisse claire ou charleston, qui retombe ensuite. **Kick fall**, **Snare fall** et **Hat fall** règlent la durée de cette retombée, en secondes. |
| `low`, `mid`, `high` | Le niveau des graves, des médiums et des aigus, de 0 à 1. |
| `energy` | À quel point le morceau est plein à cet instant, de 0 à 1. |
| `section`, `section_progress` | Le numéro de la section en cours, et où elle en est, de 0 à 1. |
| `playing`, `position` | 1 quand le morceau s'entend, et la position en secondes. |

Pour faire grossir un objet à chaque grosse caisse, relie `kick` à un `MapperNode`, puis à ses trois `scale`.

Beaucoup de nœuds n'ont même pas besoin de ce lien. Les [essaims, les textes, les rubans et les formes](essaims-formes.md) ont une entrée `sound` : à 1, ils suivent la musique d'eux-mêmes.

## Jouer avec un micro

Pour un DJ ou un groupe, coche **Listen to the microphone** dans le panneau **Music**. Tout ce qui bouge en musique suit alors ce que le micro entend, `MusicNode` compris. Un morceau qui joue passe toujours avant le micro.

BBFx prend l'entrée son par défaut de Windows. Pour un travail plus fin, fréquence par fréquence, voir [Écouter une entrée son](son-tempo.md).
