"""Fabrique les films de BBFx : un MP4 par show, puis la bande-annonce.

    python tools/films/films.py --studio <bbfx-studio.exe> --out <dossier> [--only ignition,nuee | --only trailer] [--work <dossier>]

Les images et le son viennent tous du Studio (`--render`). La bande-annonce suit la musique d'« Ignition » : chaque
extrait est rendu à la cadence qui, relue à 60 images par seconde, met ses mesures sur celles de la musique.
Demande ffmpeg dans le PATH.
"""
import argparse, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
SHOWS = ["ignition", "cathedrale", "neon", "xray", "nuee", "organique", "regie", "facade"]
SIZE, FPS = "1920x1080", 60
BPM = 128.0                      # le tempo de la bande-annonce
BAR = 240 / BPM

# Musique : (première mesure d'« Ignition », nombre de mesures).
MUSIC = [(5, 12), (17, 16), (45, 4), (49, 8), (57, 2)]
# Images : (show, première mesure, nombre de mesures dans la bande-annonce).
SHOTS = [("ignition", 5, 4),
         ("cathedrale", 10, 2), ("organique", 5, 2), ("nuee", 11, 2), ("neon", 6, 2),
         ("ignition", 17, 2), ("xray", 26, 2), ("neon", 22, 2), ("nuee", 45, 2),
         ("organique", 11, 2), ("facade", 12, 2), ("regie", 25, 2), ("cathedrale", 34, 2),
         ("xray", 42, 1), ("facade", 28, 1), ("regie", 34, 1), ("organique", 26, 1),
         ("ignition", 49, 2), ("nuee", 66, 2), ("facade", 42, 2), ("neon", 36, 2),
         ("ignition", 63, 2)]
NAMES = {"ignition": "Ignition", "cathedrale": "Cathédrale", "neon": "Néon 2084", "xray": "X-Ray Day", "nuee": "Nuée",
         "organique": "Organique", "regie": "Régie", "facade": "Façade"}


def run(command, **more):
    done = subprocess.run(command, **more)
    if done.returncode: sys.exit(f"échec ({done.returncode}) : {' '.join(map(str, command))[:300]}")


def tempo(show):
    text = open(os.path.join(ROOT, "lua", "shows", show + ".lua"), encoding="utf-8").read()
    return float(re.search(r"bpm = ([\d.]+)", text).group(1))


def render(options, show, target, *more):
    environment = dict(os.environ, SDL_AUDIO_DRIVER="dummy")
    environment.setdefault("BBFX_USER_DIR", os.path.join(options.work, "user"))
    run([options.studio, "--render", show, target, "--size", SIZE, *more], cwd=os.path.dirname(options.studio), env=environment)


def film(options, show):
    master = os.path.join(options.work, show + ".mp4")
    render(options, show, master, "--fps", str(FPS))
    # Une copie de publication : même image à l'œil, débit tenu.
    target = os.path.join(options.out, show + ".mp4")
    run(["ffmpeg", "-y", "-v", "error", "-i", master, "-c:v", "libx264", "-preset", "slow", "-crf", "20", "-maxrate", "30M", "-bufsize", "60M",
         "-pix_fmt", "yuv420p", "-c:a", "copy", "-movflags", "+faststart", target])
    os.remove(master)
    print(f"{show} : {os.path.getsize(target) / 1e6:.0f} Mo", flush=True)


def trailer(options):
    font = os.path.join(ROOT, "resources", "pack", "fonts", "Anton-Regular.ttf").replace("\\", "/").replace(":", "\\:")
    parts, titles, at, seen = [], [], 0.0, set()
    for rank, (show, bar, bars) in enumerate(SHOTS):
        speed = BPM / tempo(show)
        fps = round(FPS / speed)
        part = os.path.join(options.work, f"part{rank:02d}_{show}_{bar}_{bars}_{fps}.mp4")
        if not os.path.exists(part): render(options, show, part, "--fps", str(fps), "--bars", f"{bar}-{bar + bars - 1}")
        parts.append((part, round(bars * BAR * FPS)))
        length = bars * BAR
        if show not in seen and rank > 0 or show == "ignition" and rank == 5: titles.append((NAMES[show], at, at + min(length, 3.0))); seen.add(show)
        at += length
    total = at
    inputs, filters = [], []
    for rank, (part, frames) in enumerate(parts):
        inputs += ["-r", str(FPS), "-i", part]
        filters.append(f"[{rank}:v]trim=end_frame={frames},tpad=stop_mode=clone:stop=2,trim=end_frame={frames},setpts=N/{FPS}/TB,format=yuv420p,setsar=1[v{rank}]")
    text = "".join(f"[v{rank}]" for rank in range(len(parts))) + f"concat=n={len(parts)}:v=1[all]"
    def words(value, start, end, size, x, y):
        value = value.replace("'", "\u2019").replace(":", "\\:")
        fade = f"if(lt(t,{start:.3f}),0,if(lt(t,{start + 0.15:.3f}),(t-{start:.3f})/0.15,if(lt(t,{end - 0.3:.3f}),1,if(lt(t,{end:.3f}),({end:.3f}-t)/0.3,0))))"
        return f"drawtext=fontfile='{font}':text='{value}':fontsize={size}:fontcolor=white:shadowcolor=black@0.6:shadowx=3:shadowy=3:x={x}:y={y}:alpha='{fade}'"
    labels = [words("BBFx", 0.4, 4 * BAR - 0.05, 260, "(w-tw)/2", "(h-th)/2-40"), words("3.6.0  SHOWTIME", 2 * BAR, 4 * BAR - 0.05, 84, "(w-tw)/2", "h/2+150")]
    labels += [words(name, start, end, 72, "90", "h-th-90") for name, start, end in titles]
    labels += [words("BBFx", total - 2 * BAR, total - 0.05, 260, "(w-tw)/2", "(h-th)/2-40"), words("8 shows · 20 scènes · 48 effets · ta musique", total - 1.5 * BAR, total - 0.05, 64, "(w-tw)/2", "h/2+150")]
    filters += [text, f"[all]{','.join(labels)},fade=t=in:d=0.6,fade=t=out:st={total - 0.8:.3f}:d=0.8[picture]"]
    song = len(parts)
    inputs += ["-i", os.path.join(ROOT, "resources", "pack", "music", "ignition.ogg")]
    filters.append(f"[{song}:a]asplit={len(MUSIC)}" + "".join(f"[s{i}]" for i in range(len(MUSIC))))
    for i, (bar, bars) in enumerate(MUSIC):
        filters.append(f"[s{i}]atrim=start={(bar - 1) * BAR:.6f}:duration={bars * BAR:.6f},asetpts=PTS-STARTPTS,afade=t=in:d=0.004,afade=t=out:st={bars * BAR - 0.004:.6f}:d=0.004[a{i}]")
    filters.append("".join(f"[a{i}]" for i in range(len(MUSIC))) + f"concat=n={len(MUSIC)}:v=0:a=1,afade=t=out:st={total - 1.6:.3f}:d=1.6[sound]")
    target = os.path.join(options.out, "bande_annonce.mp4")
    run(["ffmpeg", "-y", "-v", "error", *inputs, "-filter_complex", ";".join(filters), "-map", "[picture]", "-map", "[sound]", "-r", str(FPS),
         "-c:v", "libx264", "-preset", "slow", "-crf", "19", "-maxrate", "40M", "-bufsize", "80M", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "256k", "-movflags", "+faststart", target])
    print(f"bande-annonce : {total:.1f} s, {os.path.getsize(target) / 1e6:.0f} Mo", flush=True)


if __name__ == "__main__":
    reader = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    reader.add_argument("--studio", required=True); reader.add_argument("--out", required=True)
    reader.add_argument("--work", default=os.path.join(os.environ.get("TEMP", "."), "bbfx_films")); reader.add_argument("--only", default="")
    options = reader.parse_args()
    for name in ("studio", "out", "work"): setattr(options, name, os.path.abspath(getattr(options, name)))
    os.makedirs(options.out, exist_ok=True); os.makedirs(options.work, exist_ok=True)
    assert sum(bars for _, _, bars in SHOTS) == sum(bars for _, bars in MUSIC), "images et musique n'ont pas la même longueur"
    wanted = [name for name in options.only.split(",") if name] or SHOWS + ["trailer"]
    for name in wanted: trailer(options) if name == "trailer" else film(options, name)
