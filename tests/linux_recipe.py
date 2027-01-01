# Recette de BBFx sous Linux : une commande, un verdict, un rapport. Appelée par bbfx-tests.
#
#   bash bbfx-tests                          # Release, tout
#   bash bbfx-tests --config Debug           # l'autre version ; Both pour les deux
#   bash bbfx-tests --only presets,types     # quelques étapes seulement
#   bash bbfx-tests --build                  # compile avant
#
# Mêmes étapes et mêmes suites que bbfx-tests.ps1, où elles sont décrites : les listes de suites sont lues là-bas.
# Aucun son, et rien n'est écrit dans les dossiers personnels : chaque Studio lancé reçoit le sien. Journaux et
# rapport : build/tests/<date>. Code de sortie : 0 si tout passe, 1 sinon.
import argparse
import datetime
import os
import pathlib
import platform
import random
import re
import shutil
import signal
import stat
import subprocess
import sys
import tempfile
import threading
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import command_port  # noqa: E402

PROJECT = pathlib.Path(__file__).resolve().parent.parent
SHADERS = {".glsl", ".vert", ".frag", ".geom", ".comp", ".glslt"}


def lists():
    """Les suites, écrites une seule fois : dans la recette de Windows."""
    text = (PROJECT / "bbfx-tests.ps1").read_text(encoding="utf-8-sig")
    named = lambda name: re.findall(r'"(\w+)"', re.search(r"^\$" + name + r"\s*=\s*((?:.*,[ \t]*\n)*.*)$", text, re.M).group(1).split("#")[0])
    return {"lua/tests/run_v353.lua": named("Suites"), "lua/tests/run_v360.lua": named("Suites36"),
            "lua/tests/run_v361.lua": named("Suites361"), "lua/tests/run_v362.lua": named("Suites362"),
            "lua/tests/run_v370.lua": named("Suites370"), "lua/tests/run_v380.lua": named("Suites380"),
            "lua/tests/run_v390.lua": named("Suites390")}, named("Alone"), named("French"), \
        named("Timed"), named("Long"), named("Beside"), {name: int(count) for name, count in re.findall(r'"(\w+):(\d+)"', text)}


RUNNERS, ALONE, FRENCH, TIMED, LONG, BESIDE, SHARES = lists()
SUITES = [name for names in RUNNERS.values() for name in names]
STAGES = ["regression", "engine", "demos", "autotest"] + SUITES + [f"{name}-fr" for name in FRENCH] + ["texts", "link", "bridge", "secondstart", "nomic", "startup", "port", "package", "intact"]
UNTIMED = {"speed", "rate"}         # une version Debug est lente par nature
# Sous WSL, la carte est prêtée par Windows : aucune vitesse n'est jugée, et ces passages n'ont pas besoin d'être seuls.
JUDGED = "microsoft" not in platform.release().lower()


class Run:
    """Un programme lancé dans un dossier de réglages à lui."""

    ports, lock = 0, threading.Lock()

    def __init__(self, recipe, config, name, command, environment=None, user=None, folder=None):
        self.config, self.name = config, name
        self.folder = recipe.out / config / name
        self.folder.mkdir(parents=True, exist_ok=True)
        self.log = self.folder / "output.log"
        with Run.lock:
            Run.ports = (Run.ports + 1) % 200
            mine = Run.ports                # une autre étape peut l'avancer dès que le verrou est rendu
        port = 33195 if name == "port" else 33300 + mine
        values = dict(os.environ, BBFX_USER_DIR=str(user or self.folder / "user"), BBFX_REPO=str(PROJECT), BBFX_CONFIG=config, SDL_AUDIO_DRIVER="dummy",
                      BBFX_MIDI="off", BBFX_CAMERA="off", BBFX_DMX="local", BBFX_LANGUAGE="en", TEMP=str(self.folder), TMP=str(self.folder), TMPDIR=str(self.folder),
                      BBFX_COMMAND_PORT=str(port), BBFX_DMX_PORT=str(40000 + 10 * mine),
                      BBFX_GITHUB_API=f"http://127.0.0.1:{port + 5000}")
        values.update(environment or {})
        self.start = time.monotonic()
        with open(self.log, "wb") as out:
            self.process = subprocess.Popen([str(part) for part in command], cwd=folder or pathlib.Path(command[0]).parent, env=values,
                                            stdin=subprocess.DEVNULL, stdout=out, stderr=subprocess.STDOUT, start_new_session=True)

    def seconds(self):
        return time.monotonic() - self.start

    def wait(self, limit):
        """Attend la fin ; au-delà du délai, arrête le programme et ceux qu'il a lancés."""
        self.ended = True
        try:
            self.process.wait(max(1, limit - self.seconds()))
        except subprocess.TimeoutExpired:
            self.ended = False
            os.killpg(self.process.pid, signal.SIGKILL)
            self.process.wait()
        self.took = self.seconds()
        self.lines = self.log.read_text(encoding="utf-8", errors="replace").splitlines()
        self.code = self.process.returncode if self.ended else -1
        self.passed = sum(bool(re.match(r"\s*PASS", line)) for line in self.lines)
        self.failures = [line.strip() for line in self.lines if re.match(r"\s*FAIL", line)]
        if not self.ended:
            self.failures.append("arrêté : délai dépassé")
        elif self.code != 0:
            self.failures.append(f"code de sortie {self.code}")
        return self

    def has(self, pattern):
        return any(re.search(pattern, line) for line in self.lines)


class Pass:
    """Un passage d'une étape : `share` vaut « 2/6 » (une part, avec d'autres essais autour), « timed » (ce qui juge une vitesse,
    seul) ou rien (la suite entière). Une étape en plusieurs lancements (`work`) se mène dans un fil à elle."""

    def __init__(self, stage, share="", alone=False, script="", values=None, name=None, work=None):
        self.stage, self.share, self.alone, self.script, self.work = stage, share, alone, script, work
        self.name = name or stage
        self.values = dict(values or {}, **({"BBFX_SHARE": share} if share else {}))
        # « ui » mène un spectacle et « projects » contrôle que personne n'en mène : un seul BBFx le peut par PC.
        # Une suite et sa reprise en français ne tournent jamais ensemble non plus : elles se servent des mêmes ports.
        root = stage.removesuffix("-fr")
        self.lock = "" if "/" in share and not share.endswith("/1") else "projects" if root == "ui" else root
        self.run = self.thread = None

    def begin(self, recipe, config, studio):
        if self.work:
            def work():
                try:
                    self.work()
                except Exception as error:          # une étape qui se casse ne disparaît pas du rapport
                    recipe.add(config, self.stage, "arrêtée avant la fin", [f"{type(error).__name__} : {error}"], 0)
            self.thread = threading.Thread(target=work, daemon=True)
            self.thread.start()
        else:
            self.run = Run(recipe, config, self.name, [studio, self.script], self.values)

    def over(self, limit):
        return not self.thread.is_alive() if self.thread else self.run.process.poll() is not None or self.run.seconds() > limit


def has_room():
    """Un PC déjà plein ne reçoit pas un programme de plus : sa mémoire irait au disque, et tout ralentirait. Un Studio en prend 650 Mo."""
    found = re.search(r"MemAvailable:\s+(\d+)", pathlib.Path("/proc/meminfo").read_text())
    return not found or int(found.group(1)) > 800_000         # en Ko


class Recipe:
    def __init__(self, options):
        self.options = options
        self.only = [name for part in options.only for name in part.split(",") if name]
        unknown = [name for name in self.only if name not in STAGES]
        if unknown:
            sys.exit(f"Étape inconnue : {', '.join(unknown)}. Étapes : {', '.join(STAGES)}")
        self.out = pathlib.Path(options.out or PROJECT / "build" / "tests" / datetime.datetime.now().strftime("%Y-%m-%d_%H-%M-%S")).resolve()
        self.results = []

    def wanted(self, stage):
        return not self.only or stage in self.only

    def add(self, config, stage, summary, failures, seconds):
        self.results.append((config, stage, summary, list(failures), int(seconds)))
        print(f"  {'ÉCHEC' if failures else 'OK   '}  {config:<8} {stage:<11} {summary}", flush=True)
        for line in failures[:8]:
            print("           " + line, flush=True)

    def finish(self, run):
        run.wait(self.options.limit)
        found = [line.strip(" =") for line in run.lines if re.search(r"=== Results:|tests passed ===", line)]
        failures = run.failures + ([] if found else ["pas de résultat : le programme s'est arrêté avant la fin"])
        text = found[-1] if found else "aucun résultat"
        skipped = sum(bool(re.match(r"\s*NON JUG", line)) for line in run.lines)
        self.add(run.config, run.name, text + (f", {skipped} non jugés" if skipped else ""), failures, run.took)

    # ── Démarrage, arrêt brutal, récupération : une suite de lancements qui se partagent leurs réglages ──
    def startup(self, config, studio):
        began, folder = time.monotonic(), self.out / config / "startup"
        user, passed, failures = folder / "user", 0, []

        def step(name, expected=0, *extra):
            nonlocal passed
            run = Run(self, config, f"startup/{name}", [studio, "lua/tests/v353_startup.lua", *extra],
                      {"BBFX_STEP": name, "BBFX_STEP_DIR": str(folder)}, user).wait(120)
            passed += run.passed
            failures.extend(line for line in run.failures if not line.startswith("code de sortie"))
            if run.code != expected:
                failures.append(f"étape {name} : code {run.code}, attendu {expected}")
            return run

        def command(name, expected, *arguments, where=None):       # sans script d'essai : son code, et rien de plus
            nonlocal passed
            run = Run(self, config, f"startup/{name}", [studio, *arguments], {}, user, where).wait(180)
            if run.code == expected:
                passed += 1
            else:
                failures.append(f"{name} ({' '.join(map(str, arguments))}) : code {run.code}, attendu {expected}")

        def last():
            return [line for line in (user / "settings" / "settings.json").read_text(encoding="utf-8").splitlines() if "lastProjectPath" in line]

        named = folder / "Été à Orléans — scène.bbfx-project"
        step("unnamed_crash", 3)
        step("unnamed_wait")
        step("second_recover")
        step("unnamed_recover")
        step("named_crash", 3)
        step("named_recover")
        step("clean")
        settings = user / "settings" / "settings.json"
        if settings.exists():       # un jeton écrit par une version d'avant : il doit être converti au lancement
            text = settings.read_text(encoding="utf-8").replace('"githubToken": ""', '"githubToken": "JSopJ0g/HBU/fiMsJRFIIg=="')
            settings.write_text(text, encoding="utf-8")
            shutil.copy(settings, folder / "settings_before.json")
        run = step("default", 0, "--default", "--d3d11")        # le Studio ne dessine qu'en OpenGL : il le dit et démarre
        missing = dict.fromkeys(line for line in run.lines if re.search("not found|cannot open|Cannot locate|Can't|Unable to|ScriptCompiler", line))
        failures += [f"au démarrage : {line}" for line in list(missing)[:5]]
        if named.exists():          # projet coupé en deux, puis disparu
            data = named.read_bytes()
            named.write_bytes(data[:len(data) // 2])
            step("broken")
            # Un rendu impossible rend 1, sans film ni changement du dernier projet ; un rendu réussi n'en change pas non plus.
            before = last()
            command("render_broken", 1, "--render", named, folder / "coupe", "--seconds", "1")
            if (folder / "coupe").exists():
                failures.append("un projet illisible a donné des images")
            (folder / "ailleurs" / "vertige").mkdir(parents=True, exist_ok=True)       # un dossier du même nom que le show
            command("render_show", 0, "--render", "vertige", folder / "images", "--size", "160x90", "--seconds", "1", where=folder / "ailleurs")
            if len(list((folder / "images").glob("*.png"))) < 30:
                failures.append("le show n'a pas été rendu")
            if last() != before:
                failures.append("un rendu a changé le dernier projet")
            for line in ("--render",), ("--render", "vertige"), ("--show",), ("--size", "320x180"):
                command("incomplete", 1, *line)
            step("unknown_show", 0, "--show", "ignitoin")
            named.unlink()
            step("missing")
            step("plugin_on")       # plugin activé, puis relancement
            step("plugin_back")
            step("recent", 0, "--show", "ignition")
            step("fullscreen", 0, "--fullscreen")
            step("fullscreen")
            text = settings.read_text(encoding="utf-8")
            settings.write_text(text[:text.rindex("}")], encoding="utf-8")       # réglages coupés
            step("broken_settings")
            settings.write_text(re.sub(r'"fontSize": \d+', '"fontSize": 140', text), encoding="utf-8")
            step("wild_settings")
        else:
            failures.append("le projet d'essai n'existe pas")
        self.add(config, "startup", f"{passed} PASS, {len(failures)} FAIL", failures, time.monotonic() - began)

    # ── Port de commande : le Studio tourne, on l'attaque de l'extérieur ──
    def port(self, config, studio):
        run = Run(self, config, "port", [studio, "--deep-link", "bbfx://enable/example-plasma-wave"])
        ready = taken = False
        for _ in range(120):
            time.sleep(0.5)
            said = run.log.read_text(encoding="utf-8", errors="replace")
            ready, taken = "[TcpServer] Listening on 127.0.0.1:33195" in said, "port 33195 is not available" in said
            if ready or taken or run.process.poll() is not None:
                break
        why = "le port 33195 est déjà pris (un BBFx ouvert ?) : le fermer, puis bash bbfx-tests --only port" if taken else "le port de commande ne s'est pas ouvert"
        try:
            lines = command_port.run() if ready else [f"FAIL: {why}"]
        except OSError as error:
            lines = [f"FAIL: {error}"]
        run.wait(1 if taken else 300)
        (run.folder / "checks.log").write_text("\n".join(lines) + "\n", encoding="utf-8")
        failures = [line for line in lines if line.startswith("FAIL")] + run.failures
        self.add(config, "port", f"{sum(line.startswith('PASS') for line in lines)} PASS, {len(failures)} FAIL", failures, run.took)

    # ── Deux BBFx en même temps : l'un mène, l'autre suit, chacun avec ses réglages ──
    def link(self, config, studio):
        began = time.monotonic()
        meet = self.out / config / "link" / f"meet_{time.time_ns()}"        # neuf : les rendez-vous d'un autre passage tromperaient celui-ci
        meet.mkdir(parents=True)
        runs = [Run(self, config, f"link/{role}", [studio, "lua/tests/v360_link.lua"], {"BBFX_ROLE": role, "BBFX_MEET": str(meet)})
                for role in ("leader", "follower")]
        passed, failures = 0, []
        for run in runs:
            role = run.wait(self.options.limit).name.split("/")[-1]
            passed += run.passed
            failures += [f"{role} : {line}" for line in run.failures]
            if not run.has("=== Results:"):
                failures.append(f"{role} : pas de résultat")
        self.add(config, "link", f"{passed} PASS, {len(failures)} FAIL", failures, time.monotonic() - began)

    # ── Moteur sans interface : le graphe, vingt lancements de la démo vidéo, les exemples du README ──
    def bridge(self, config, studio):
        """Le pont des programmes d'IA : seul, puis devant un vrai BBFx ouvert à eux."""
        began, lines = time.monotonic(), []
        meet = self.out / config / "bridge" / f"meet_{time.time_ns()}"
        meet.mkdir(parents=True)
        test = [sys.executable, "-B", PROJECT / "tests/mcp_bridge.py", studio.parent / "bbfx-mcp", PROJECT / "docs/documentation"]
        lines += subprocess.run(test, capture_output=True, text=True).stdout.splitlines()
        run = Run(self, config, "bridge", [studio, "lua/tests/v370_bridge.lua"], {"BBFX_MEET": str(meet)})
        lines += subprocess.run([*test, "--live", meet], capture_output=True, text=True).stdout.splitlines()
        run.wait(90)
        (run.folder / "checks.log").write_text("\n".join(lines), encoding="utf-8")
        failures = [line.strip() for line in lines if line.strip().startswith("FAIL")] + run.failures
        lines += run.lines
        if sum("=== Results:" in line for line in lines) != 3:
            failures.append("un des trois passages n'a pas rendu de résultat")
        passed = sum(line.strip().startswith("PASS") for line in lines)
        self.add(config, "bridge", f"{passed} PASS, {len(failures)} FAIL", failures, time.monotonic() - began)

    def engine(self, config, engine):
        began, passed, failures = time.monotonic(), 0, []
        folder = self.out / config / "engine"
        folder.mkdir(parents=True, exist_ok=True)
        blocks = re.findall(r"```lua\r?\n(.*?)```", (PROJECT / "README.md").read_text(encoding="utf-8"), re.S)
        examples = [text for text in blocks if "LuaAnimationNode" in text]
        (folder / "readme.lua").write_text("\n".join(examples), encoding="utf-8")
        if len(examples) != 2:
            failures.append(f"README : {len(examples)} exemple(s) trouvé(s), 2 attendus")
        for i in range(22):
            values = {"BBFX_DEMO": str(folder / "readme.lua")} if i == 21 else {"BBFX_DEMO": "lua/demos/demo_video.lua"} if i else {}
            run = Run(self, config, f"engine/{i}", [engine, "tests/lua/engine.lua"], values).wait(120)
            wrong = run.failures + ([] if run.has("=== Results:") else ["pas de résultat"])
            if wrong:
                failures.append(f"lancement {i} : " + " ; ".join(wrong))
            else:
                passed += 1
        self.add(config, "engine", f"{passed} lancements réussis sur 22", failures, time.monotonic() - began)

    # ── Les démos du moteur : dix secondes chacune ; celles du Studio doivent le dire et s'arrêter ──
    def demos(self, config, engine):
        began, passed, failures = time.monotonic(), 0, []
        demos = sorted((engine.parent / "lua" / "demos").glob("*.lua"))
        for demo in demos:
            script = f"lua/demos/{demo.name}"
            studio = "studio_only" in demo.read_text(encoding="utf-8")
            if studio:
                run = Run(self, config, f"demos/{demo.stem}", [engine, script])
            else:
                run = Run(self, config, f"demos/{demo.stem}", [engine, PROJECT / "tests/lua/engine.lua"], {"BBFX_DEMO": script, "BBFX_SECONDS": "10"})
            run.wait(90)
            expected = "needs the Studio" if studio else "=== Results:"
            wrong = run.failures + ([] if run.has(expected) else [f"« {expected} » attendu au journal"])
            wrong += [line for line in run.lines if re.search("FileNotFoundException|No such file|cannot open", line)][:2]
            if wrong:
                failures.append(f"{demo.stem} : " + " ; ".join(wrong))
            else:
                passed += 1
        if len(demos) < 22:
            failures.append(f"{len(demos)} démos au lieu de 22")
        self.add(config, "demos", f"{passed} démos sur {len(demos)}", failures, time.monotonic() - began)

    def install(self, binary, target, log):
        with open(log, "wb") as out:
            return subprocess.run(["cmake", "--install", binary, "--prefix", target], stdout=out, stderr=subprocess.STDOUT).returncode == 0

    # ── Le paquet livré : installé à part, dossier en lecture seule, sans les outils de développement, lancé d'ailleurs ──
    def package(self, config, binary):
        if config != "Release":
            return
        began, folder = time.monotonic(), self.out / config / "package"
        folder.mkdir(parents=True, exist_ok=True)
        target = folder / "BBFx Studio"
        if not self.install(binary, target, folder / "install.log"):
            return self.add(config, "package", "installation en échec", ["voir install.log"], time.monotonic() - began)
        files = [path for path in target.rglob("*") if path.is_file()]
        size = sum(path.stat().st_size for path in files if not path.is_symlink()) >> 20
        self.writable(target, False)        # comme un dossier de /opt
        clean = {"PATH": "/usr/bin:/bin", "LD_LIBRARY_PATH": ""}
        try:
            run = Run(self, config, "package/studio", [target / "bbfx-studio", PROJECT / "lua/tests/v353_package.lua"], clean, folder="/").wait(120)
            failures = run.failures + ([] if run.has("=== Results:") else ["pas de résultat"])
            run = Run(self, config, "package/engine", [target / "bbfx", PROJECT / "tests/lua/engine.lua"],
                      dict(clean, BBFX_DEMO="lua/demos/demo_geosphere.lua"), folder="/").wait(90)
            failures += [f"moteur : {line}" for line in run.failures]
            told = subprocess.run([sys.executable, "-B", PROJECT / "tests/mcp_bridge.py", target / "bbfx-mcp", target / "docs/documentation"], capture_output=True, text=True)
            if told.returncode:
                failures += [f"pont : {line.strip()}" for line in told.stdout.splitlines() if "FAIL" in line] or ["pont : arrêté avant la fin"]
        finally:
            self.writable(target, True)
        # Les bibliothèques de `lib` se trouvent entre elles ; seules celles du système manquent au paquet.
        for path in [target / "bbfx-studio", target / "bbfx", *(target / "lib").glob("*.so*")]:
            told = subprocess.run(["ldd", path], capture_output=True, text=True).stdout
            failures += [f"{path.name} : {line.strip()}" for line in told.splitlines() if "not found" in line or str(PROJECT) in line]
        said = subprocess.run(["cmake", "-P", binary / "CPackConfig.cmake"], capture_output=True, text=True)
        if said.returncode or said.stderr or said.stdout:
            failures.append("réglages du paquet : " + (said.stderr or said.stdout).splitlines()[0])
        links = re.findall(r"\]\((?!https?:|#)([^)#]+)", (target / "README.md").read_text(encoding="utf-8"))
        failures += [f"README : lien vers un fichier absent : {link}" for link in links if not (target / link).exists()]
        licenses = {path.stem for path in (target / "licenses").glob("*.txt")}
        failures += [f"licence absente : {name}" for name in ("ogre", "sdl3", "assimp", "lua", "curl", "libtheora", "imgui") if name not in licenses]
        if len([path for path in target.rglob("*") if path.is_file()]) != len(files):
            failures.append("un fichier a été écrit dans le dossier du programme")
        self.add(config, "package", f"{len(files)} fichiers, {size} Mo, lancé sans rien ajouter", failures, time.monotonic() - began)

    @staticmethod
    def writable(folder, on):
        for path in [folder, *folder.rglob("*")]:
            if not path.is_symlink():
                mode = path.stat().st_mode
                path.chmod(mode | stat.S_IWUSR if on else mode & ~(stat.S_IWUSR | stat.S_IWGRP | stat.S_IWOTH))

    # Le premier démarrage prépare les programmes graphiques, les suivants les relisent. Le pilote garde aussi les siens d'une
    # recette à l'autre : l'étape travaille donc sur une copie dont chaque programme reçoit une constante jamais vue.
    def second_start(self, config, binary):
        began, folder = time.monotonic(), self.out / config / "secondstart"
        folder.mkdir(parents=True, exist_ok=True)
        target = folder / "BBFx Studio"
        if not self.install(binary, target, folder / "install.log"):
            return self.add(config, "secondstart", "installation en échec", ["voir install.log"], time.monotonic() - began)
        shutil.copytree(PROJECT / "lua/tests", target / "lua/tests", dirs_exist_ok=True)
        for rank, path in enumerate(path for path in target.rglob("*") if path.suffix in SHADERS):
            text = path.read_text(encoding="utf-8")
            if "void main" in text or "RTShaderLib" in str(path):
                path.write_text(f"{text.rstrip()}\nconst float bbfxCold{random.randrange(100000, 999999)}_{rank} = {random.random():.6f};\n", encoding="utf-8")
        failures, times = [], []
        for turn in ("premier", "deuxieme", "troisieme"):
            run = Run(self, config, f"secondstart/{turn}", [target / "bbfx-studio", "lua/tests/v360_start.lua"], {"BBFX_TURN": turn}, folder / "user").wait(180)
            failures += [f"{turn} : {line}" for line in run.failures]
            times.append(run.took)
        second, text = min(times[1:]), ""
        if run.has("NON JUG"):
            text = ", 1 non jugé (ce pilote ne garde pas les programmes)"
        elif second > times[0] * 2 / 3:
            failures.append("attendu : un tiers de moins au moins")
        self.add(config, "secondstart", f"{times[0]:.1f} s puis {second:.1f} s{text}", failures, time.monotonic() - began)
        shutil.rmtree(target, ignore_errors=True)       # 200 Mo, faits ici

    # ── Rien ne doit bouger chez l'utilisateur ──
    @staticmethod
    def user_state():
        home = pathlib.Path.home()
        documents = subprocess.run(["xdg-user-dir", "DOCUMENTS"], capture_output=True, text=True).stdout.strip() if shutil.which("xdg-user-dir") else ""
        settings = pathlib.Path(os.environ.get("XDG_CONFIG_HOME") or home / ".config")
        data = pathlib.Path(os.environ.get("XDG_DATA_HOME") or home / ".local/share")
        places = {pathlib.Path(documents or home / "Documents") / "BBFx", home / "Documents/BBFx", settings / "BBFx",
                  data / "applications/bbfx-studio.desktop", data / "mime/packages/bbfx-studio.xml"}
        state = set()
        for place in places:
            for path in [place, *place.rglob("*")] if place.exists() else []:
                if path.is_file():
                    state.add(f"{path}|{path.stat().st_size}|{path.stat().st_mtime_ns}")
        return state

    def passes(self, config, studio, beside):
        """Les passages voulus, dans l'ordre : les longs d'abord, puis, seuls, ceux qui jugent une vitesse."""
        found = [Pass(name, work=beside[name]) for name in BESIDE if self.wanted(name) and not (name == "package" and config != "Release")]
        if self.wanted("autotest"):
            found.append(Pass("autotest", script="lua/dbg_autotest.lua"))
        for script, names in RUNNERS.items():
            for suite in names:
                if config == "Debug" and suite in UNTIMED:
                    continue
                for language in ["", "-fr"] if suite in FRENCH else [""]:
                    stage, values = suite + language, dict({"BBFX_TESTS": suite}, **({"BBFX_LANGUAGE": "fr"} if language else {}))
                    if not self.wanted(stage):
                        continue
                    if suite in ALONE:
                        found.append(Pass(stage, "", JUDGED or suite not in UNTIMED, script, values))
                        continue
                    count = SHARES.get(suite, 1)
                    found += [Pass(stage, f"{i}/{count}", False, script, values, f"{stage}/{i}" if count > 1 else stage) for i in range(1, count + 1)]
                    if suite in TIMED:
                        found.append(Pass(stage, "timed", JUDGED, script, values, f"{stage}/timed"))
        rank = lambda one: (one.alone, ALONE.index(one.stage) + 1 if one.alone and one.stage in ALONE else 0,
                            LONG.index(one.stage.removesuffix("-fr")) if one.stage.removesuffix("-fr") in LONG else len(LONG))
        return sorted(found, key=rank)

    def finish_pass(self, one, ended, expected):
        """Un passage fini attend les autres de son étape : elle n'a qu'une ligne au rapport, avec la somme de ses contrôles."""
        if one.work:
            return
        if one.stage == "autotest":
            return self.finish(one.run)
        one.run.wait(self.options.limit)
        done = ended.setdefault(one.stage, [])
        done.append(one)
        if len(done) < expected:
            return
        sums, failures, skipped, took, played, parts = [0, 0, 0], [], 0, 0.0, 0, 0
        for each in done:
            said, run = f"passage {each.share} : " if len(done) > 1 else "", each.run
            failures += [said + line for line in run.failures]
            skipped += sum(bool(re.match(r"\s*NON JUG", line)) for line in run.lines)
            took += run.took
            text = "\n".join(run.lines)
            result = re.findall(r"=== Results: (\d+) PASS, (\d+) FAIL, (\d+) connus", text)
            if not result:
                failures.append(said + "pas de résultat : le programme s'est arrêté avant la fin")
                continue
            sums = [total + int(value) for total, value in zip(sums, result[-1])]
            if each.share:
                count = re.findall(r"=== Share \S+: (\d+) of (\d+) ===", text)
                if count:
                    played, parts = played + int(count[-1][0]), max(parts, int(count[-1][1]))
                else:
                    failures.append(said + "le nombre de parties jouées n'est pas dit")
        if played != parts:
            failures.append(f"{played} parties ou contenus joués sur {parts} : la suite n'est pas couverte (listes Timed et Shares)")
        text = f"Results: {sums[0]} PASS, {sums[1]} FAIL, {sums[2]} connus" + (f", {skipped} non jugés" if skipped else "")
        self.add(one.run.config, one.stage, text, failures, took)

    def suites(self, config, studio, beside):
        """Plusieurs passages à la fois. Ceux qui jugent une vitesse passent seuls, à la fin, là où elle se juge."""
        waiting = self.passes(config, studio, beside)
        expected, ended = {}, {}
        for one in waiting:
            expected[one.stage] = expected.get(one.stage, 0) + 1
        # La suite « answers » a de faux programmes et un faux service en ligne : un service par passage, chacun relit ce que le sien a reçu.
        services, port = [], 34000 + os.getpid() % 900
        running = []
        while waiting or running:
            while True:
                busy = {one.lock for one in running if one.lock}
                place = next((i for i, one in enumerate(waiting) if one.lock not in busy), None)
                if place is None or len(running) >= (1 if waiting[place].alone else self.options.parallel) or (running and not has_room()):
                    break
                one = waiting.pop(place)
                if one.stage.startswith("answers"):
                    if not (studio.parent / "bbfx-fake-claude").exists() or not (studio.parent / "bbfx-fake-codex").exists():
                        self.add(config, one.stage, "faux programmes absents", ["compiler les cibles bbfx-fake-claude et bbfx-fake-codex, ou relancer avec --build"], 0)
                        continue
                    port, requests = port + 1, self.out / config / f"{one.stage}.requests.json"
                    services.append(subprocess.Popen([sys.executable, "-B", PROJECT / "tests/fake_service.py", str(port), requests]))
                    one.values.update({"BBFX_FAKE_FOLDER": str(studio.parent), "BBFX_FAKE_SERVICE": str(port), "BBFX_FAKE_REQUESTS": str(requests),
                                       "BBFX_FAKE_AGENT": str(self.out / config / f"{one.stage}.json")})
                one.begin(self, config, studio)
                running.append(one)
            time.sleep(0.3)
            for one in [one for one in running if one.over(self.options.limit)]:
                self.finish_pass(one, ended, expected[one.stage])
                running.remove(one)
        for service in services:
            service.terminate()
            service.wait()

    def nomic(self, config, studio):
        run = Run(self, config, "nomic", [studio, "lua/tests/run_v353.lua"], {"BBFX_TESTS": "nomic", "SDL_AUDIO_DRIVER": "aucun"})
        self.finish(run)
        warnings = sum(line.startswith("[Audio") for line in run.lines)
        self.add(config, "nomic-log", f"{warnings} avertissement(s) au journal", [] if warnings == 1 else ["un seul avertissement attendu"], 0)

    def configuration(self, config):
        binary = PROJECT / "build" / f"linux-{config.lower()}"
        studio, engine = binary / "bbfx-studio", binary / "bbfx"
        if self.options.build:
            print(f"Compilation {config}…", flush=True)
            if not (binary / "build.ninja").exists():         # écrit à la fin d'une configuration réussie
                environment = dict(os.environ)
                environment.setdefault("VCPKG_ROOT", str(pathlib.Path.home() / "vcpkg"))
                subprocess.run(["cmake", "--preset", f"linux-{config.lower()}"], cwd=PROJECT, env=environment, check=True)
            subprocess.run(["cmake", "--build", binary, "--target", "bbfx-studio", "bbfx", "bbfx-mcp", "bbfx-fake-claude", "bbfx-fake-codex", "test_runner"], check=True)
        if not studio.exists():
            return self.add(config, "studio", f"absent : {studio}", ["compiler d'abord : bash bbfx-tests --build"], 0)
        if self.wanted("regression"):
            runner = next((path for path in binary.rglob("test_runner") if path.is_file()), None)
            if runner:
                self.finish(Run(self, config, "regression", [runner, "--headless", PROJECT / "tests/lua/test_regression.lua"], folder=binary))
            else:
                self.add(config, "regression", "test_runner absent", ["compiler la cible test_runner"], 0)
        self.suites(config, studio, {
            "engine": lambda: self.engine(config, engine), "demos": lambda: self.demos(config, engine), "startup": lambda: self.startup(config, studio),
            "port": lambda: self.port(config, studio), "bridge": lambda: self.bridge(config, studio), "nomic": lambda: self.nomic(config, studio),
            "package": lambda: self.package(config, binary)})
        if self.wanted("link"):
            self.link(config, studio)
        if config == "Release" and self.wanted("secondstart"):
            self.second_start(config, binary)

    def run(self):
        configs = ["Debug", "Release"] if self.options.config == "Both" else [self.options.config]
        now = datetime.datetime.now().strftime("%d/%m/%Y %H:%M")
        print(f"Recette BBFx — {now} — {self.out}", flush=True)
        before, began = self.user_state(), time.monotonic()
        for config in configs:
            (self.out / config).mkdir(parents=True, exist_ok=True)
            self.configuration(config)
        if self.wanted("texts"):
            for script, what in (("tools/lang/check.py", "textes de l'interface dans les deux langues"), ("docs/documentation/outils/verifier.py", "documentation : pages, liens, images, noms")):
                checked = subprocess.run([sys.executable, "-B", str(PROJECT / script), str(PROJECT)], capture_output=True, text=True)
                self.add("—", "texts", what, checked.stdout.splitlines() if checked.returncode else [], 0)
        if self.wanted("intact"):
            changes = sorted({line.split("|")[0] for line in before ^ self.user_state()})
            changes += [str(path) for config in configs for path in (PROJECT / "build" / f"linux-{config.lower()}").rglob("*.bbfx_lock")]
            self.add("—", "intact", "dossiers personnels et association bbfx://", [f"modifié : {path}" for path in changes], 0)
        failed = [result for result in self.results if result[3]]
        verdict = "RECETTE RÉUSSIE" if self.results and not failed else f"RECETTE EN ÉCHEC ({len(failed)} étape(s))"
        report = [f"# {verdict}", "", f"{now} — {len(self.results)} étapes en {(time.monotonic() - began) / 60:.0f} minutes, {self.options.parallel} essais à la fois", "", "| Version | Étape | Verdict | Résultat | Durée |", "|---|---|---|---|---|"]
        report += [f"| {config} | {stage} | {'**échec**' if failures else 'réussie'} | {summary} | {seconds} s |" for config, stage, summary, failures, seconds in self.results]
        for config, stage, _, failures, _ in failed:
            report += ["", f"## {config} — {stage}", ""] + [f"- {line}" for line in failures]
        (self.out / "rapport.md").write_text("\n".join(report) + "\n", encoding="utf-8")
        print(f"\n{verdict} — {self.out / 'rapport.md'}")
        return 0 if self.results and not failed else 1


def own_vault():
    """Un trousseau jetable pour la recette, dans une session de bureau à elle : celui de l'utilisateur n'est jamais touché.

    Sans les programmes qu'il faut, les essais tournent sans trousseau : BBFx ne garde alors aucun secret.
    """
    if os.environ.get("BBFX_RECIPE_VAULT") == "asked":
        with tempfile.TemporaryDirectory(prefix="bbfx_vault_") as folder:
            environment = dict(os.environ, XDG_DATA_HOME=folder, XDG_RUNTIME_DIR=folder)
            keeper = subprocess.Popen(["gnome-keyring-daemon", "--foreground", "--unlock", "--components=secrets"], env=environment,
                                      stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            keeper.stdin.write(b"essai")
            keeper.stdin.close()
            os.environ["BBFX_RECIPE_VAULT"] = "open"
            try:
                return subprocess.run([sys.executable, "-B", *sys.argv]).returncode
            finally:
                keeper.terminate()
                keeper.wait()
    if os.environ.get("BBFX_RECIPE_VAULT") == "open":
        return None
    if shutil.which("dbus-run-session") and shutil.which("gnome-keyring-daemon"):
        environment = dict(os.environ, BBFX_RECIPE_VAULT="asked")
        return subprocess.run(["dbus-run-session", "--", sys.executable, "-B", *sys.argv], env=environment).returncode
    os.environ["DBUS_SESSION_BUS_ADDRESS"] = "disabled:"
    return None


if __name__ == "__main__":
    parser = argparse.ArgumentParser(prog="bash bbfx-tests", description="Recette de BBFx.")
    parser.add_argument("--config", "-c", choices=["Both", "Debug", "Release"], default="Release", help="version essayée : Release d'office, Both pour les deux")
    parser.add_argument("--only", "-o", action="append", default=[], help="étapes voulues, séparées par des virgules")
    parser.add_argument("--build", "-b", action="store_true", help="compile avant")
    parser.add_argument("--parallel", type=int, default=3, help="essais menés en même temps ; ceux qui jugent une vitesse passent seuls, à la fin (sous WSL, aucune ne se juge)")
    parser.add_argument("--limit", type=int, default=5400, help="durée maximale d'une suite, en secondes")
    parser.add_argument("--out", help="dossier des journaux et du rapport")
    options = parser.parse_args()
    ended = own_vault()
    sys.exit(ended if ended is not None else Recipe(options).run())
