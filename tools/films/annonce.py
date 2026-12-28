"""Monte la bande-annonce : plans, textes et musique, tous comptés en temps de la musique (128 battements par minute).

Appelé par `films.py --only trailer`. Les images viennent du Studio : les extraits des shows sont rendus à la cadence qui,
relue à 60 images par seconde, met leurs mesures sur celles du morceau ; les scènes et le nom final sont joués sur ce
morceau même (`annonce.lua`) : « Ignition » en version longue, composée par `tools/music`. Chaque mot tombe sur un temps.
"""
import json
import math, os, re, shutil, struct, subprocess
from concurrent.futures import ThreadPoolExecutor

import ecrans

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
FPS, WIDE, HIGH = 60, 1920, 1080
BPM = 128.0
BEAT = 60 / BPM
NAMES = {"ignition": "Ignition", "cathedrale": "Cathédrale", "neon": "Néon 2084", "xray": "X-Ray Day", "nuee": "Nuée",
         "organique": "Organique", "regie": "Régie", "facade": "Façade"}

SONG = "revival"      # « Ignition » en version longue : tools/music la compose, pour la bande-annonce seulement
# Le premier drop : deux mesures par scène.
DROP = ["steel_ocean", "black_sun", "clockwork", "wormhole", "crystal_cave", "fractal_garden", "television_wall",
        "video_temple", "windy_flags", "night_city", "fire_bull", "liquid_chrome", "laser_nave", "galaxy_moon"]
# Les huit shows, deux temps chacun : (show, mesure, temps de la mesure où le plan commence).
BURST = [("ignition", 47, 0), ("nuee", 54, 0), ("cathedrale", 25, 0), ("neon", 31, 0), ("facade", 18, 1), ("xray", 51, 0),
         ("organique", 38, 2), ("regie", 48, 3)]
# Puis seize effets seuls, deux temps chacun.
EFFECTS = ["sliced_head", "double_helix", "sea_urchin", "laser_fan", "two_faces", "crystal_storm", "video_sphere", "spiral_galaxy",
           "breathing_coral", "neon_corridor", "golden_maze", "concert_rig", "light_ribbons", "mercury_drops", "hologram", "silk_knot"]
# Images : (show, première mesure, mesures rendues) ou (plan d'annonce.lua,), durée en temps, puis ce qui arrive au plan :
# flash = éclair à la coupe ; black = le noir se fait après ce nombre de temps ; name = son nom s'écrit en bas ;
# from = le plan commence ce nombre de temps plus loin dans l'extrait.
SHOTS = [
    # L'histoire : le téléviseur de 2006, l'explosion, les deux ogres.
    (("xray", 1, 8), 32, {}), (("xray", 9, 2), 8, {"flash": 1}), (("xray", 21, 2), 8, {"flash": 1}),
    (("xray", 57, 2), 8, {"flash": 1}), (("xray", 65, 2), 8, {"flash": 1, "black": 6}),
    # Le premier drop : les lettres en feu, puis les scènes.
    (("ignition", 49, 4), 16, {"flash": 1}),
    *[((scene,), 8, {"name": 1}) for scene in DROP],
    # Le calme, jusqu'au silence.
    (("marble_hall",), 16, {"name": 1}), (("glass_knot",), 8, {"name": 1}), (("aurora_field",), 8, {"name": 1}),
    (("deep_shoal",), 16, {"name": 1, "black": 13.2}),
    # Le second drop : les deux dernières scènes, les shows, le nom.
    (("gold_rain",), 8, {"flash": 1, "name": 1}), (("mandala_machine",), 8, {"name": 1}),
    (("cathedrale", 35, 2), 8, {"name": 1}), (("neon", 19, 2), 8, {"name": 1}), (("organique", 32, 2), 8, {"name": 1}),
    (("facade", 39, 4), 16, {"name": 1}), (("nuee", 34, 2), 8, {"name": 1}),
    # Tous les deux temps : les shows, les effets, puis la ville, qui change d'image et de regard.
    *[((show, bar, 2 if start > 2 else 1), 2, {"from": start}) for show, bar, start in BURST],
    *[((effect,), 2, {"from": rank % 2 * 2}) for rank, effect in enumerate(EFFECTS)],
    (("trigger",), 32, {}),
    # Les caractères, l'arrêt et le défilé des angles ; le mur d'écrans, jusqu'à ce qu'il éclate.
    (("matrix",), 64, {}), (("wall",), 56, {}),
    (("revival",), 30, {"flash": 1}),
]

# Textes : début et fin en temps, lignes de (mots, leur temps), puis la manière. « * » : ces mots portent la couleur.
# way = calm : la ligne se pose ; sinon chaque mot frappe. y : milieu du bloc ; wide, tall : la place qu'il a ; shade : ce
# que l'image baisse dessous ; edge : un contour noir, pour rester lisible sur une image claire. Un grand texte frappe,
# reste le temps d'être lu, puis s'en va : la scène doit se voir aussi sans lui. Une phrase coupée, en lignes ou en
# écrans, ne porte pas de virgule.
BIG = {"wide": 1240, "tall": 840, "shade": 0.18}
LOW = {"y": 925, "wide": 1200, "tall": 170, "edge": 5}
CARDS = [
    (2, 14.5, [[("IL ÉTAIT UNE FOIS", 2)], [("EN 2006", 7)]], {"way": "calm", "y": 905, "wide": 680, "tall": 210}),
    (21, 31.6, [[("DEUX AMIS CRÉENT", 21)], [("BONNEBALLE FX", 24)]], {"way": "calm", "y": 905, "wide": 860, "tall": 230}),
    (34, 46.5, [[("ET PUIS", 34), ("TOUT", 35)], [("A VOLÉ", 36)], [("*EN ÉCLATS", 40)]], BIG),
    (50, 55.9, [[("VINGT ANS", 50), ("APRÈS", 52)]], {"y": 915, "wide": 1300, "tall": 180}),
    (57, 61.9, [[("IL VAUT", 57), ("*DE L’OR", 58)]], {"y": 915, "wide": 1300, "tall": 200}),
    (72, 79.6, [[("LE RETOUR", 72)]], {"y": 935, "wide": 1240, "tall": 200}),
    (80, 84.8, [[("LE KICK", 80)], [("*FRAPPE", 82)]], BIG),
    (88, 92.8, [[("L’IMAGE", 88)], [("*ENCAISSE", 90)]], BIG),
    (104, 108.8, [[("ACCROCHE-TOI", 104)], [("*BIEN", 106)]], BIG),
    (128, 132.8, [[("TES", 128), ("VIDÉOS", 129)]], {"wide": 1300, "tall": 400}),
    (136, 140.8, [[("SORTENT", 136)], [("*DU CADRE", 138)]], {**BIG, "out": "burst"}),
    (168, 172.8, [[("C’EST PAS", 168)], [("UN CLIP", 170)]], BIG),
    (176, 180.8, [[("C’EST DU", 176)], [("*TEMPS RÉEL", 178)]], BIG),
    (196, 207, [[("SYNCHRONISÉ SUR TA MUSIQUE", 196)]], {**LOW, "way": "calm"}),
    (212, 223, [[("ON FAIT DANSER LES IMAGES", 212)]], {**LOW, "way": "calm"}),
    (240, 244.6, [[("ET C’EST", 240)], [("*PARTI", 242)]], BIG),
    (281, 294.5, [[("LES MURS", 281), ("ONT DES", 284), ("*OREILLES", 288)]], {**LOW, "y": 890, "wide": 1500}),
    (298, 310, [[("LE RYTHME", 298), ("DANS", 302), ("*LA PEAU", 304)]], LOW),
    (320, 342, [[("IL Y EN A", 320), ("POUR TOUS", 324), ("*LES GOÛTS", 328)]], {**LOW, "wide": 1500}),
    (352, 374, [[("LIBRE", 352), ("ET", 356), ("*GRATUIT", 360)]], LOW),
    (384, 399.5, [[("FAIS-TOI", 384), ("*PLAISIR", 388)]], LOW),
    (516, 534, [[("VINGT ANS APRÈS,", 516), ("ON REMET", 520), ("*LE SON !", 522)]], {**LOW, "y": 950, "wide": 1500}),
]
LAND = 0.085      # un mot part ce temps avant le sien : il atterrit dessus
WHITE, ORANGE, CYAN, RED = "&HFFFFFF&", "&H2C96FF&", "&HE0F23F&", "&H4030FF&"      # bleu, vert, rouge : l'ordre des sous-titres


class Font:
    """Les mesures d'une police : assez pour placer chaque mot à sa place dans la ligne."""
    def __init__(self, path):
        self.data = open(path, "rb").read()
        self.tables = {}
        for i in range(self.read(4, "H")): self.tables[self.data[12 + 16 * i:16 + 16 * i].decode()] = self.read(20 + 16 * i, "I")
        self.em = self.read(self.tables["head"] + 18, "H")
        self.up, self.down = self.read(self.tables["OS/2"] + 74, "H"), self.read(self.tables["OS/2"] + 76, "H")
        self.cap = self.read(self.tables["OS/2"] + 88, "h")
        self.metrics, self.glyphs = self.read(self.tables["hhea"] + 34, "H"), {}
        start = self.tables["cmap"]
        for i in range(self.read(start + 2, "H")):
            place = start + self.read(start + 8 + 8 * i, "I")
            if self.read(place, "H") == 4: self.read_segments(place)

    def read(self, place, kind): return struct.unpack_from(">" + kind, self.data, place)[0]

    def read_segments(self, place):
        n = self.read(place + 6, "H") // 2
        ends, starts, deltas, ranges = place + 14, place + 16 + 2 * n, place + 16 + 4 * n, place + 16 + 6 * n
        for i in range(n):
            first, last = self.read(starts + 2 * i, "H"), self.read(ends + 2 * i, "H")
            delta, jump = self.read(deltas + 2 * i, "h"), self.read(ranges + 2 * i, "H")
            for code in range(first, min(last, 0xFFFE) + 1):
                glyph = self.read(ranges + 2 * i + jump + 2 * (code - first), "H") if jump else code
                if glyph: self.glyphs[code] = (glyph + delta) & 0xFFFF

    def width(self, text):
        """La largeur d'un texte, pour un corps de 1."""
        missing = [letter for letter in text if ord(letter) not in self.glyphs]
        assert not missing, f"la police n'a pas {missing}"
        return sum(self.read(self.tables["hmtx"] + 4 * min(self.glyphs[ord(letter)], self.metrics - 1), "H") for letter in text) / self.em


def clock(seconds):
    cents = max(0, round(seconds * 100))
    return f"{cents // 360000}:{cents // 6000 % 60:02d}:{cents // 100 % 60:02d}.{cents % 100:02d}"


class Titles:
    """Les textes, écrits en sous-titres animés (ASS)."""
    def __init__(self, font): self.font, self.events, self.hits, self.shades = font, [], [], []

    def put(self, layer, start, end, tags, text):
        self.events.append(f"Dialogue: {layer},{clock(start)},{clock(end)},T,,0,0,0,,{{{tags}}}{text}")

    def place(self, lines, more):
        """Chaque ligne prend toute la largeur du bloc, comme sur une affiche ; rend les mots, leur milieu et leur corps."""
        font, cap = self.font, self.font.cap / self.font.em
        texts = [" ".join(words.lstrip("*") for words, _ in line) for line in lines]
        gaps = [0] + [0.16 + 0.2 * bool(set(text) & set("ÉÈÊÀÂÛÙÔÎ")) for text in texts[1:]]      # entre deux lignes, la place des accents
        bodies = [more["wide"] / font.width(text) for text in texts]
        def height(): return cap * sum(body * (1 + gap) for body, gap in zip(bodies, gaps))
        shrink = min(1, more["tall"] / height())
        bodies = [body * shrink for body in bodies]
        top, placed = more.get("y", HIGH / 2) - height() / 2, []
        for index, (line, body) in enumerate(zip(lines, bodies)):
            top += gaps[index] * cap * body
            left = (WIDE - body * font.width(texts[index])) / 2
            size = body * (font.up + font.down) / font.em              # le corps d'un sous-titre compte toute la hauteur de ligne
            middle = top + body * cap + size / 2 - body * font.up / font.em
            for words, beat in line:
                shown = words.lstrip("*")
                placed.append((shown, words[0] == "*", beat, left + body * font.width(shown) / 2, middle, size))
                left += body * font.width(shown + " ")
            top += body * cap
        return placed

    def card(self, start, end, lines, more):
        calm = more.get("way") == "calm"
        if more.get("shade"): self.shades.append((start * BEAT, end * BEAT, more["shade"]))
        last, middle = end * BEAT, more.get("y", HIGH / 2)
        # Le bloc entier grossit lentement, d'un seul mouvement : les mots gardent entre eux la même place.
        def swell(when): return 1 + 0.025 * (when - start * BEAT) / (last - start * BEAT)
        for words, strong, beat, x, y, size in self.place(lines, more):
            at = beat * BEAT - (0 if calm else LAND)
            life = round((last - at) * 1000)
            base, color = f"\\an5\\pos({x:.1f},{y:.1f})\\fs{size:.1f}", ORANGE if strong else WHITE
            if calm:
                soft = "\\fad(350,250)\\fscx106\\fscy106\\t(0,900,0.5,\\fscx100\\fscy100)"
                self.put(1, at, last, f"{base}{soft}\\1c&H000000&\\1a&H50&\\bord4\\3c&H000000&\\3a&H60&\\blur18", words)
                self.put(4, at, last, f"{base}{soft}\\1c{color}\\blur0.6", words)
                continue
            self.hits.append(at + LAND)
            leave = f"\\t({life - 80},{life},\\fscx140\\fscy0)"                      # s'éteint comme un vieil écran
            if more.get("out") == "burst": leave = f"\\t({life - 230},{life},2,\\fscx330\\fscy330\\alpha&HFF&\\blur8)"
            here, there = swell(at + LAND), swell(last)
            path = [WIDE / 2 + (x - WIDE / 2) * here, middle + (y - middle) * here, WIDE / 2 + (x - WIDE / 2) * there, middle + (y - middle) * there]
            moved = "\\an5\\move(" + ",".join(f"{value:.1f}" for value in path) + f",{LAND * 1000:.0f},{life})\\fs{size:.1f}"
            slam = f"\\fscx230\\fscy230\\blur12\\alpha&HC0&\\t(0,{LAND * 1000:.0f},0.55,\\fscx{here * 100:.2f}\\fscy{here * 100:.2f}\\blur0\\alpha&H00&)\\t({LAND * 1000:.0f},{life},\\fscx{there * 100:.2f}\\fscy{there * 100:.2f})"
            self.put(1, at + 0.06, last, f"{moved}\\1c&H000000&\\1a&H48&\\bord8\\3c&H000000&\\3a&H60&\\blur26\\t({life - 140},{life - 60},\\alpha&HFF&)", words)
            edge = f"\\bord{more['edge']}\\3c&H000000&\\3a&H30&" if more.get("edge") else ""
            self.put(4, at, last, f"{moved}{edge}{slam}{leave}\\1c{color}", words)
            # Le choc : deux copies décalées, puis un écho qui s'ouvre et s'efface.
            for shift, tint in ((-13, CYAN), (13, RED)):
                self.put(3, at + 0.07, at + 0.17, f"\\an5\\move({x + shift:.1f},{y:.1f},{x + shift / 3:.1f},{y:.1f})\\fs{size:.1f}\\1c{tint}\\1a&H30&", words)
            echo = WHITE if strong else ORANGE
            self.put(2, at + 0.08, at + 0.45, f"{base}\\1a&HFF&\\bord3\\3c{echo}\\3a&H30&\\t(0,370,0.6,\\fscx138\\fscy138\\3a&HFF&\\blur5)", words)

    def name(self, start, end, text):
        def slide(x): return f"\\an4\\move({x - 44},1004,{x},1004,0,140)\\fad(120,60)"
        self.put(5, start, end, f"{slide(84)}\\1c{ORANGE}\\p1", "m 0 0 l 7 0 7 46 0 46")
        self.put(5, start, end, f"{slide(106)}\\fs58\\fsp2\\1c{WHITE}\\bord2\\3c&H000000&\\3a&H80&\\blur1", text)

    def write(self, path):
        head = ["[Script Info]", "ScriptType: v4.00+", "WrapStyle: 2", "ScaledBorderAndShadow: yes", f"PlayResX: {WIDE}", f"PlayResY: {HIGH}", "", "[V4+ Styles]",
                "Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, "
                "BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding",
                "Style: T,Anton,100,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,5,0,0,0,1", "", "[Events]",
                "Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text"]
        with open(path, "w", encoding="utf-8", newline="\n") as file: file.write("\n".join(head + self.events) + "\n")


def tempo(show):
    text = open(os.path.join(ROOT, "lua", "shows", show + ".lua"), encoding="utf-8").read()
    return float(re.search(r"bpm = ([\d.]+)", text).group(1))


def title_of(scene):
    text = open(os.path.join(ROOT, "lua", "scenes", scene + ".lua"), encoding="utf-8").read()
    return re.search(r'stage\("([^"]+)"', text).group(1)


def studio(options, port, *arguments, **more):
    environment = dict(os.environ, SDL_AUDIO_DRIVER="dummy", BBFX_MIDI="off", BBFX_COMMAND_PORT=str(port), **more)
    environment.setdefault("BBFX_USER_DIR", os.path.join(options.work, "user"))
    done = subprocess.run([options.studio, *arguments], cwd=os.path.dirname(options.studio), env=environment,
                          stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if done.returncode: raise SystemExit(f"le Studio a échoué : {arguments}\n" + done.stdout.decode("utf-8", "replace")[-600:])


def music(options):
    """Compose le morceau s'il manque, et donne au Studio la carte exacte de ses coups ; rend son fichier."""
    folder = os.path.join(options.work, "musique")
    song = os.path.join(folder, SONG + ".ogg")
    if not os.path.exists(song):
        if not options.music: raise SystemExit("la bande-annonce demande --music <bbfx-music.exe> : voir tools/README.md")
        os.makedirs(folder, exist_ok=True)
        subprocess.run([options.music, folder, SONG], check=True)
        subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", os.path.join(folder, SONG + ".wav"), "-c:a", "libvorbis", "-b:a", "192k", song], check=True)
    if not os.path.exists(os.path.join(folder, SONG + ".map.json")):
        studio(options, 33463, os.path.join(HERE, "partition.lua"), BBFX_FILMS_MUSIC=song.replace("\\", "/"))
    return song


def pictures(options, song):
    """Rend les plans qui manquent, deux à la fois ; rend pour chacun son fichier et le nombre d'images d'élan à passer."""
    folder = os.path.join(options.work, "projets")
    os.makedirs(folder, exist_ok=True)
    studio(options, 33463, os.path.join(HERE, "annonce.lua"), BBFX_FILMS_DIR=folder, BBFX_FILMS_MUSIC=song.replace("\\", "/"))
    plan = {shot["id"]: shot for shot in json.load(open(os.path.join(folder, "plan.json"), encoding="utf-8"))}
    found, jobs = {}, []
    # Les angles d'abord : le mur d'écrans les montre.
    if any(not os.path.exists(os.path.join(folder, name)) for name in ("angles.ogg", "first.ogg")):
        if not options.loops: raise SystemExit("le mur d'écrans demande --loops <loops.exe> : voir tools/README.md")
        shot, angles = plan["angles"], os.path.join(options.work, "scene_angles.mp4")
        if not os.path.exists(angles):
            studio(options, 33464, "--render", os.path.join(folder, "angles.bbfx-project"), angles, "--size", "1080x1080", "--fps", str(ecrans.RATE), "--bars", f"{shot['bar']}-{shot['bars']}")
        ecrans.screens(angles, folder, options.loops, shot["views"], round((plan["wall"]["bar"] - 1) * 4 * BEAT * ecrans.RATE))
    for source, _, _ in SHOTS:
        if source in found: continue
        if len(source) == 1:
            shot, fps = plan[source[0]], FPS
            path, what = os.path.join(options.work, f"scene_{source[0]}.mp4"), os.path.join(folder, source[0] + ".bbfx-project")
            first, last, beat = shot["bar"] - shot["warm"], shot["bar"] + shot["bars"] - 1, BEAT * FPS
            skip = shot["warm"] * 4 * beat
        else:
            (what, first, bars), skip = source, 0
            path, fps, last = os.path.join(options.work, f"show_{what}_{first}_{bars}.mp4"), round(FPS * tempo(what) / BPM), first + bars - 1
            beat = fps * 60 / tempo(what)
        found[source] = (path, skip, beat)      # début du plan et durée d'un temps, en images du film source
        if not os.path.exists(path):
            jobs.append(("--render", what, path, "--size", f"{WIDE}x{HIGH}", "--fps", str(fps), "--bars", f"{int(first)}-{int(last)}"))
    with ThreadPoolExecutor(2) as pool: list(pool.map(lambda job: studio(options, 33464 + job[0] % 2, *job[1]), enumerate(jobs)))
    return found


def trailer(options):
    beats = sum(long for _, long, _ in SHOTS)
    song = music(options)
    found = pictures(options, song)
    os.makedirs(os.path.join(options.work, "fonts"), exist_ok=True)
    font = shutil.copy(os.path.join(ROOT, "resources", "pack", "fonts", "Anton-Regular.ttf"), os.path.join(options.work, "fonts"))
    titles = Titles(Font(font))
    for card in CARDS: titles.card(*card)

    wide, high = (WIDE // 2, HIGH // 2) if options.draft else (WIDE, HIGH)
    inputs, filters, at = [], [], 0
    for rank, (source, long, more) in enumerate(SHOTS):
        path, skip, beat = found[source]
        # Du premier temps du plan au dernier, sans une image de plus : celle d'avant ou d'après montrerait déjà un autre moment.
        start = skip + more.get("from", 0) * beat
        first, last = math.ceil(start - 0.001), math.ceil(start + long * beat - 0.001)
        frames = round((at + long) * BEAT * FPS) - round(at * BEAT * FPS)      # comptées depuis le début : aucune dérive
        inputs += ["-r", str(FPS), "-i", path]
        steps = [f"trim=start_frame={first}:end_frame={min(last, first + frames)}", f"setpts=N/{FPS}/TB", "tpad=stop_mode=clone:stop=8", f"trim=end_frame={frames}", f"scale={wide}:{high}"]
        # Chaque mot qui frappe pousse l'image et décale ses couleurs un instant.
        hits = [hit - at * BEAT for hit in titles.hits if -0.001 < hit - at * BEAT < long * BEAT - 0.001]
        if hits:
            push = "1+" + "+".join(f"0.05*between(t,{hit:.3f},{hit + 0.4:.3f})*exp(-(t-{hit:.3f})*11)" for hit in hits)
            split = "+".join(f"between(t,{hit:.3f},{hit + 0.06:.3f})" for hit in hits)
            steps += [f"scale=w='2*trunc({wide // 2}*({push}))':h='2*trunc({high // 2}*({push}))':eval=frame", f"crop={wide}:{high}", f"rgbashift=rh=-{wide // 210}:bh={wide // 210}:enable='{split}'"]
        # Sous un grand texte, l'image baisse, sans perdre ses couleurs ; l'éclair passe par-dessus.
        for start, end, dark in titles.shades:
            start, end = start - at * BEAT, end - at * BEAT
            if end > 0.001 and start < long * BEAT - 0.001:
                steps.append(f"colorchannelmixer=rr={1 - dark}:gg={1 - dark}:bb={1 - dark}:enable='between(t,{max(start, 0):.3f},{end:.3f})'")
        if more.get("flash"): steps.append("fade=t=in:d=0.22:color=white")
        if more.get("black"): steps.append(f"fade=t=out:st={more['black'] * BEAT:.3f}:d=0.07")
        filters.append(f"[{rank}:v]{','.join(steps)},setsar=1,format=yuv420p[v{rank}]")
        if more.get("name"): titles.name((at + 0.12) * BEAT, (at + more.get("black", long)) * BEAT, NAMES.get(source[0]) or title_of(source[0]))
        at += long
    titles.write(os.path.join(options.work, "textes.ass"))
    total = beats * BEAT
    filters.append("".join(f"[v{rank}]" for rank in range(len(SHOTS))) + f"concat=n={len(SHOTS)}:v=1[all]")
    filters.append(f"[all]ass=textes.ass:fontsdir=fonts,fade=t=in:d=0.8,fade=t=out:st={total - 0.9:.3f}:d=0.9,format=yuv420p[picture]")
    inputs += ["-i", song]
    filters.append(f"[{len(SHOTS)}:a]atrim=duration={total:.6f},volume=-1.9dB,afade=t=out:st={total - 0.8:.3f}:d=0.8[sound]")
    with open(os.path.join(options.work, "montage.txt"), "w", encoding="utf-8", newline="\n") as file: file.write(";\n".join(filters))
    target = os.path.join(options.out, "bande_annonce_revival_v3.mp4")
    quality = ["-preset", "ultrafast", "-crf", "24"] if options.draft else ["-preset", "slow", "-crf", "19", "-maxrate", "40M", "-bufsize", "80M"]
    # `aac_pns` remplace le bruit par un bruit de synthèse : sur une frappe forte, il dépasse l'original et claque.
    done = subprocess.run(["ffmpeg", "-y", "-v", "error", *inputs, "-filter_complex_script", "montage.txt", "-map", "[picture]", "-map", "[sound]", "-r", str(FPS),
                           "-c:v", "libx264", *quality, "-pix_fmt", "yuv420p", "-c:a", "aac", "-aac_pns", "0", "-b:a", "320k", "-movflags", "+faststart", target], cwd=options.work)
    if done.returncode: raise SystemExit("le montage a échoué")
    print(f"bande-annonce : {total:.1f} s, {os.path.getsize(target) / 1e6:.0f} Mo", flush=True)
