"""Fabrique resources/fixtures/catalogue.zip : les fiches de lampes libres, converties au format de BBFx.

    python -I tools/fixtures/build.py --studio <bbfx-studio.exe> --ofl <open-fixture-library> --qlc <qlcplus> [--work <dossier>] [--out <fichier>]

Sources, à télécharger soi-même :
  Open Fixture Library (MIT)  https://github.com/OpenLightingProject/open-fixture-library
  QLC+ (Apache-2.0)           https://github.com/mcallegari/qlcplus  (resources/fixtures ; COPYING à côté)

La conversion est celle de l'import de BBFx (src/light/FixtureImport.cpp, QlcImport.cpp) : le Studio la fait, par
convert.lua. Ici : le choix des fichiers, les contrôles, les doublons, l'archive. Un appareil présent des deux côtés vient
d'Open Fixture Library. Une fiche qui échoue à un contrôle est retirée, et comptée dans <travail>/rejected.txt.
"""
import argparse, collections, io, json, os, re, shutil, subprocess, sys, tempfile, unicodedata, zipfile
import xml.etree.ElementTree as ET
from pathlib import Path

HERE = Path(__file__).resolve().parent
LARGEST = 5 * 1024 * 1024
KINDS = {"beam", "spot", "wash", "par", "profile", "bar", "tube", "matrix", "strobe", "blinder", "single", "dimmer"}
# Ce que BBFx ne montre pas.
OUT = {"Laser", "Smoke", "Hazer", "Fan", "Stand"}
OUT_MAKERS = {"magicfx", "explo", "galaxis", "showven", "mdg", "look", "looksolutions", "antari", "smokefactory", "hazebase", "ultratec", "bitfocus", "panasonic", "oase", "laserworld", "leplaser", "reelefx"}
# Une marque, un nom : celui d'Open Fixture Library quand il l'a.
MAKERS = {"Chauvet": "Chauvet DJ", "Ibiza": "Ibiza light", "UKing": "U`King", "Pro-Lights": "Prolights", "Blizzard Lighting": "Blizzard", "MEGA-Lite": "MegaLite", "Kam": "KAM",
          "GLX Lighting": "GLX", "Cameo": "cameo", "Fun-Generation": "Fun Generation", "Involight": "Involight", "PR Lighting": "PR LIGHTING", "beamZ": "BeamZ", "Ledj": "LEDJ",
          "Martin Professional": "Martin", "Robe Lighting": "Robe", "SGM Light": "SGM", "Elation Professional": "Elation", "American DJ": "American DJ", "ADJ": "American DJ"}


def plain(text):
    text = unicodedata.normalize("NFKD", text)
    return re.sub(r"[^a-z0-9+]", "", "".join(c for c in text if not unicodedata.combining(c)).lower().replace("mk2", "mkii").replace("mk3", "mkiii"))


def same(maker, model):
    """Ce qui fait que deux fiches parlent du même appareil."""
    maker = re.sub(r"(professional|lighting|light|dj)$", "", plain(maker))
    model = plain(model)
    return maker, model[len(maker):] if maker and model.startswith(maker) and len(model) > len(maker) + 2 else model


def is_lamp(maker, model, types):
    """Ni laser, ni fumée, ni flamme : BBFx ne les montre pas."""
    return not types & OUT and plain(maker) not in OUT_MAKERS and not re.search(r"laser|flame|spark(?!le ?wall)", model, re.I)


# ── Sources ──

def ofl_size(fixture, mode):
    """Canaux d'un mode d'Open Fixture Library, comptés sans la conversion."""
    matrix = fixture.get("matrix") or {}
    if "pixelKeys" in matrix:
        pixels = [k for z in matrix["pixelKeys"] for y in z for k in y if k is not None]
    else:
        x, y, z = matrix.get("pixelCount", [1, 1, 1])
        pixels = [None] * (x * y * z)
    total = 0
    for channel in mode["channels"]:
        if isinstance(channel, dict):
            over = channel["repeatFor"]
            count = len(over) if isinstance(over, list) else len(matrix.get("pixelGroups", {})) if over == "eachPixelGroup" else len(pixels)
            total += count * len(channel["templateChannels"])
        else:
            total += 1
    return total


def from_ofl(root):
    root = root / "fixtures"
    makers = {k: v["name"] for k, v in json.loads((root / "manufacturers.json").read_text("utf-8")).items() if isinstance(v, dict) and "name" in v}
    for file in sorted(root.glob("*/*.json")):
        fixture = json.loads(file.read_text("utf-8"))
        if "redirectTo" in fixture:
            yield file, None, "renamed", {}
        elif not is_lamp(file.parent.name, fixture["name"], set(fixture.get("categories", []))):
            yield file, None, "not a lamp", {}
        elif str(fixture.get("meta", {}).get("importPlugin", {}).get("plugin")).startswith(("qlcplus", "gdtf")):
            yield file, None, "came from another library", {}      # l'originale de QLC+ est lue plus bas ; GDTF-Share ne se redistribue pas
        else:
            yield file, makers.get(file.parent.name, file.parent.name), "", {ofl_size(fixture, mode) for mode in fixture["modes"]}


def from_qlc(root):
    namespace = re.compile(r"\{[^}]*\}")
    for file in sorted((root / "resources" / "fixtures").glob("*/*.qxf")):
        tree = ET.fromstring(file.read_bytes())
        for node in tree.iter():
            node.tag = namespace.sub("", node.tag)
        if not is_lamp(file.parent.name, tree.findtext("Model") or "", {tree.findtext("Type")}):
            yield file, None, "not a lamp", {}
            continue
        maker = (tree.findtext("Manufacturer") or "").strip()
        yield file, MAKERS.get(maker, maker), "", {max((int(c.get("Number")) for c in mode.findall("Channel")), default=-1) + 1 for mode in tree.findall("Mode")}


# ── Contrôles ──

def width(channel):
    if isinstance(channel, str):
        return 2 if channel.endswith(" 16") else 1
    if "each_cell" in channel:
        return sum(width(c) for c in channel["each_cell"]) * len(channel["cells"]) if "cells" in channel else None
    return 2 if channel.get("does", "").endswith((" 16", "16")) else channel.get("bytes", 1)


def size_of(mode, cells):
    total = 0
    for channel in mode["channels"]:
        if isinstance(channel, dict) and "each_cell" in channel and "cells" not in channel:
            total += sum(width(c) for c in channel["each_cell"]) * cells
        else:
            total += width(channel)
    return total


UNDRIVEN = {"effect", "fixed", "speed"}
LIT = {"dimmer", "red", "green", "blue", "white", "warm", "amber", "cell"}
# Une position qu'une fiche ne tient jamais : elle couperait la lampe ou son ventilateur, ou remettrait l'appareil à zéro.
HARMFUL = re.compile(r"\b(lamp|bulb|leds?|fans?|ballast|power)( is| power)? off\b|\bshut ?down\b|\breset\b(?! to )")
SHUT = re.compile(r"\b(off|black ?-?out|closed?|no laser)\b")


def channels_of(mode):
    """Les canaux d'un mode, ceux des cellules compris, sans leur nombre d'octets."""
    for channel in mode["channels"]:
        for one in channel["each_cell"] if isinstance(channel, dict) and "each_cell" in channel else [channel]:
            one = {"does": one} if isinstance(one, str) else one
            yield {**one, "does": one["does"].split(" ")[0]}


def danger(mode):
    """Ce qu'un mode a de dangereux, ou qui l'empêcherait d'éclairer et de s'éteindre ; vide s'il est bon."""
    dark, uv, colored = False, False, False
    for channel in channels_of(mode):
        does, label = channel["does"], channel.get("label", "").lower()
        held = label.rsplit(": ", 1)[1] if ": " in label else ""    # la position tenue par un canal qui n'est pas conduit
        if "laser" in label and (does not in UNDRIVEN or (channel.get("rest", 0) and not SHUT.search(held))):
            return f"a laser: {label}"
        if does in UNDRIVEN and HARMFUL.search(held) and "no reset" not in held:
            return f"holds {label}"
        is_ = {one.get("is") for one in channel.get("ranges", [])}
        dark = dark or does in LIT or ("closed" in is_ and (does in {"color_wheel", "gobo"} or (does == "strobe" and "open" in is_)))
        uv = uv or does == "uv"
        colored = colored or does in {"color_wheel", "cyan", "magenta", "yellow"}
    return "" if dark or (uv and not colored) else "nothing turns it off"


def fault(fixture, sizes):
    """Pourquoi écarter cette fiche ; vide si elle passe."""
    if not re.fullmatch(r"[a-z0-9][a-z0-9-]*/[a-z0-9][a-z0-9-]*", fixture["id"]):
        return "bad name"
    if fixture["kind"] not in KINDS:
        return "unknown kind"
    cells = fixture.get("cells", {})
    count = cells.get("columns", 1) * cells.get("rows", 1)
    for mode in fixture["modes"]:
        if size_of(mode, count) not in sizes:
            return f"mode {mode['name']} has {size_of(mode, count)} channels, not one of {sorted(sizes)}"
        if why := danger(mode):
            return f"mode {mode['name']}: {why}"
    low, high = fixture["beam"]["angle"] if isinstance(fixture["beam"]["angle"], list) else [fixture["beam"]["angle"]] * 2
    if not 0.5 <= low <= high <= 180:
        return f"beam of {low} to {high} degrees"
    if not 5 <= fixture["beam"]["lumens"] <= 300000:
        return "impossible output"
    if not all(0.01 <= side <= 10 for side in fixture["size"]):
        return "impossible size"
    if max(fixture["size"]) > 4 and fixture["kind"] != "bar":
        return f"{max(fixture['size'])} m wide"
    if not fixture["body"].get("like", "").startswith("bbfx/"):
        return "no body"
    return ""


def main():
    parser = argparse.ArgumentParser(description="Fabrique le catalogue de lampes de BBFx.")
    parser.add_argument("--studio", required=True, type=Path)
    parser.add_argument("--ofl", required=True, type=Path)
    parser.add_argument("--qlc", required=True, type=Path)
    parser.add_argument("--work", type=Path, default=Path(tempfile.gettempdir()) / "bbfx_fixtures")
    parser.add_argument("--out", type=Path, default=HERE.parents[1] / "resources" / "fixtures" / "catalogue.zip")
    parser.add_argument("--keep", action="store_true", help="reprend la conversion du passage précédent")
    args = parser.parse_args()
    args.work.mkdir(parents=True, exist_ok=True)

    counts, rejected, wanted = collections.Counter(), [], {}
    for origin, files in (("ofl", from_ofl(args.ofl)), ("qlc", from_qlc(args.qlc))):
        for file, maker, why, sizes in files:
            counts[origin, "read"] += 1
            if why:
                counts[origin, why] += 1
            else:
                wanted[file.as_posix()] = (origin, maker, sizes)

    listed, done = args.work / "in.txt", args.work / "out.txt"
    if not (args.keep and done.exists()):
        # Le Studio lit des chemins sans accent : les rares fichiers accentués passent par une copie.
        lines, real = [], {}
        for number, (path, (origin, maker, sizes)) in enumerate(wanted.items()):
            given = path
            if not path.isascii():
                copy = args.work / f"copy_{number}{Path(path).suffix}"
                shutil.copyfile(path, copy)
                given = copy.as_posix()
            real[given] = path
            lines.append(f"{given}\t{maker}")
        listed.write_text("\n".join(lines) + "\n", "utf-8", newline="\n")
        (args.work / "real.json").write_text(json.dumps(real), "utf-8")
        environment = dict(os.environ, BBFX_FIXTURES_IN=listed.resolve().as_posix(), BBFX_FIXTURES_OUT=done.resolve().as_posix(), SDL_AUDIO_DRIVER="dummy", BBFX_MIDI="off", BBFX_CAMERA="off", BBFX_DMX="off")
        environment.setdefault("BBFX_USER_DIR", str(args.work / "user"))
        code = subprocess.run([str(args.studio.resolve()), (HERE / "convert.lua").as_posix()], cwd=args.studio.resolve().parent, env=environment, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=540).returncode
        if code:
            sys.exit(f"Le Studio a rendu le code {code}.")
    real = json.loads((args.work / "real.json").read_text("utf-8"))

    kept = {}                                                       # appareil : (origine, fiche)
    for line in done.read_text("utf-8").splitlines():
        good, path, rest = line.split("\t", 2)
        origin, maker, sizes = wanted[real[path]]
        why = rest
        if good == "ok":
            fixture = json.loads(rest)
            why = fault(fixture, sizes)
        if good != "ok" or why:
            counts[origin, "rejected"] += 1
            rejected.append(f"{origin}\t{Path(real[path]).parent.name}/{Path(real[path]).name}\t{why}")
            continue
        key = same(fixture["maker"], fixture["model"])
        if key in kept:                                             # Open Fixture Library est lue la première
            counts[origin, "twice"] += 1
            continue
        kept[key] = (origin, fixture)
        counts[origin, "kept"] += 1

    names, parts, index = set(), collections.defaultdict(list), []
    for origin, fixture in sorted(kept.values(), key=lambda one: (one[1]["id"], one[0])):
        base = fixture["id"]
        for number in range(2, 100):
            if fixture["id"] not in names:
                break
            fixture["id"] = f"{base}-{number}"
        names.add(fixture["id"])
        ordered = {"id": fixture.pop("id"), **fixture}
        parts[ordered["id"].split("/")[0]].append(json.dumps(ordered, ensure_ascii=False, separators=(",", ":")))
        index.append([ordered["id"], ordered["maker"], ordered["model"], ordered["kind"]])

    def add(archive, name, text):
        info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))         # deux fabrications donnent le même fichier
        info.compress_type = zipfile.ZIP_DEFLATED
        info.external_attr = 0o644 << 16
        archive.writestr(info, text.encode("utf-8"), compresslevel=9)

    packed = io.BytesIO()
    with zipfile.ZipFile(packed, "w") as archive:
        add(archive, "index.json", json.dumps({"fixtures": index}, ensure_ascii=False, separators=(",", ":")))
        for maker in sorted(parts):
            add(archive, f"{maker}.jsonl", "\n".join(parts[maker]) + "\n")
    if len(packed.getvalue()) > LARGEST:
        sys.exit(f"Le catalogue pèse {len(packed.getvalue())} octets : 5 Mo au plus.")
    args.out.write_bytes(packed.getvalue())
    (args.work / "rejected.txt").write_text("\n".join(sorted(rejected)) + "\n", "utf-8")

    for origin in ("ofl", "qlc"):
        print(origin, ", ".join(f"{what} {number}" for (who, what), number in sorted(counts.items()) if who == origin))
    print("kinds", dict(collections.Counter(one[3] for one in index).most_common()))
    print(f"{len(index)} appareils, {len(parts)} marques, {len(packed.getvalue()) / 1024:.0f} Ko -> {args.out}")


if __name__ == "__main__":
    main()
