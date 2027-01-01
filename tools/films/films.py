"""Fabrique les films de BBFx : un MP4 par show, puis la bande-annonce.

    python tools/films/films.py --studio <bbfx-studio.exe> --out <dossier> [--only ignition,nuee | --only trailer]
        [--work <dossier>] [--music <bbfx-music.exe>] [--loops <loops.exe>]

Les images et le son viennent tous du Studio (`--render`). La bande-annonce a son propre montage : `annonce.py`, et ses
plans : `annonce.lua` ; `--music` compose son morceau, `--loops` écrit les
vidéos de son mur d'écrans (`ecrans.py`), `--draft` en donne vite une épreuve. Demande ffmpeg dans le PATH.
"""
import argparse, os, subprocess, sys

from annonce import trailer

SHOWS = ["ignition", "cathedrale", "neon", "xray", "nuee", "organique", "regie", "facade", "vertige", "encre", "lumiere"]
SIZE, FPS = "1920x1080", 60


def run(command, **more):
    done = subprocess.run(command, **more)
    if done.returncode: sys.exit(f"échec ({done.returncode}) : {' '.join(map(str, command))[:300]}")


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


if __name__ == "__main__":
    reader = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    reader.add_argument("--studio", required=True); reader.add_argument("--out", required=True)
    reader.add_argument("--work", default=os.path.join(os.environ.get("TEMP", "."), "bbfx_films")); reader.add_argument("--only", default="")
    reader.add_argument("--draft", action="store_true"); reader.add_argument("--music", default="")
    reader.add_argument("--loops", default="")
    options = reader.parse_args()
    for name in ("studio", "out", "work", *(name for name in ("music", "loops") if getattr(options, name))): setattr(options, name, os.path.abspath(getattr(options, name)))
    os.makedirs(options.out, exist_ok=True); os.makedirs(options.work, exist_ok=True)
    wanted = [name for name in options.only.split(",") if name] or SHOWS + ["trailer"]
    for name in wanted: trailer(options) if name == "trailer" else film(options, name)
