"""Les vidéos du mur d'écrans de la bande-annonce : un angle du buste par écran, chacun en décalage sur ses voisins.

`annonce.lua` filme le buste figé, un tour complet par regard, dans une image carrée. `screens` en tire `angles.ogg`, où chaque
écran a sa case, et `first.ogg`, l'écran du milieu en grand. Les écrans montrent les vues qui viennent de défiler, chacune là
où elle en est de son tour. L'encodeur de BBFx (tools/loops) les écrit : celui de certaines versions de ffmpeg rend des images
illisibles.
"""
import math, os, subprocess

COLUMNS, ROWS, TILE, RATE = 15, 9, 320, 30      # les écrans, le côté d'une case, les images par seconde
ROUND = 225                                     # images d'un tour : quatre mesures. Un tour en boucle est sans raccord.
SIDE = 1088                                     # le côté de l'écran du milieu
ECHO = 28                                       # images de retard d'un écran sur son reflet, de l'autre côté du mur


def write(loops, file, wide, high, *source, **more):
    """ffmpeg prépare les images, l'encodeur les écrit."""
    make = subprocess.Popen(["ffmpeg", "-v", "error", *source, "-an", "-f", "rawvideo", "-pix_fmt", "yuv420p", "-"], stdout=subprocess.PIPE, **more)
    return make, subprocess.Popen([loops, "--write", file, str(wide), str(high), str(RATE)], stdin=make.stdout, stdout=subprocess.DEVNULL)


def finish(jobs):
    if any(job.wait() for job in jobs): raise SystemExit("les vidéos du mur d'écrans n'ont pas pu être écrites")


def arranged(views):
    """Pour chaque écran, rangée par rangée : le regard qu'il montre, son retard en images, et s'il est retourné comme dans un miroir.

    Les vues partent du milieu et s'en éloignent, dans l'ordre où elles ont défilé. La moitié droite reflète la gauche, un peu en retard."""
    middle, places = (ROWS // 2, COLUMNS // 2), {}
    half = [(row, column) for row in range(ROWS) for column in range(COLUMNS // 2 + 1) if (row, column) != middle]
    half.sort(key=lambda at: (round(math.dist(at, middle)), math.atan2(at[0] - middle[0], at[1] - middle[1])))
    for rank, (row, column) in enumerate(half):
        view = views[rank % len(views)]
        late = round(view["late"] * ROUND)
        places[row, column] = (view["look"], late, False)
        if column != middle[1]: places[row, COLUMNS - 1 - column] = (view["look"], late + ECHO, True)
    places[middle] = (0, 0, False)
    return [places[row, column] for row in range(ROWS) for column in range(COLUMNS)]


def screens(source, folder, loops, views, begins):
    """`views` : les vues du défilé (`look`, `late` en tours) ; `begins` : l'image de la musique où commence le mur. Là, le milieu est de face."""
    ahead, line, size = begins % ROUND, TILE * 3, TILE * TILE * 3
    rounds = 1 + max(view["look"] for view in views)
    # Un écran montre le milieu de l'image filmée pour lui : `SHOWN`, dans annonce.lua.
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", source, "-vf", f"crop=iw*0.6:ih*0.6,scale={TILE}:{TILE}:flags=area",
                          "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], capture_output=True, check=True).stdout
    if len(raw) < rounds * ROUND * size: raise SystemExit(f"{source} : il faut {rounds} tours de {ROUND} images")
    raw, places = memoryview(raw), arranged(views)

    def shown(k, look, late, mirror):
        at = (look * ROUND + (k + late - ahead) % ROUND) * size
        lines = [raw[at + y * line:at + (y + 1) * line] for y in range(TILE)]
        if not mirror: return lines
        turned = []
        for one in lines:                       # une ligne retournée : les trois couleurs, chacune à l'envers
            back = bytearray(line)
            for color in range(3): back[color::3] = one[color::3].tobytes()[::-1]
            turned.append(back)
        return turned

    wide, high = COLUMNS * TILE, ROWS * TILE
    jobs = write(loops, os.path.join(folder, "angles.ogg"), wide, high, "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{wide}x{high}", "-r", str(RATE), "-i", "-", stdin=subprocess.PIPE)
    for k in range(ROUND):
        for row in range(ROWS):
            cases = [shown(k, *place) for place in places[row * COLUMNS:(row + 1) * COLUMNS]]
            jobs[0].stdin.write(b"".join(case[y] for y in range(TILE) for case in cases))
    jobs[0].stdin.close()
    finish(jobs)
    # Une boucle de `ROUND` images, commencée `ahead` images plus tôt que le tour. L'écran, un peu plus large que haut, tasserait
    # l'image : un dixième de sa hauteur s'en va, et l'écran montre exactement ce que montrait la caméra de l'arrêt.
    finish(write(loops, os.path.join(folder, "first.ogg"), SIDE, SIDE, "-i", source, "-vf",
                 f"select=lt(n\\,{ROUND}),loop=1:{ROUND}:0,trim=start_frame={ROUND - ahead}:end_frame={2 * ROUND - ahead},setpts=N/{RATE}/TB,crop=iw:ih*0.9,scale={SIDE}:{SIDE}", "-frames:v", str(ROUND), "-r", str(RATE)))
