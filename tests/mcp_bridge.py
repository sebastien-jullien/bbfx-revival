#!/usr/bin/env python3
"""Essai du pont `bbfx-mcp`, sans BBFx ni programme d'IA : ce script joue les deux.

    python tests/mcp_bridge.py <bbfx-mcp> <dossier de la documentation>
    python tests/mcp_bridge.py <bbfx-mcp> <dossier de la documentation> --live <dossier de rendez-vous>

Il vérifie ce que le pont dit en MCP, ce qu'il demande à BBFx, et ce qu'il répond quand BBFx est fermé.
Avec `--live`, un vrai BBFx est ouvert en face (lua/tests/v370_bridge.lua) : le même pont le pilote.
"""
import base64
import json
import os
import queue
import socket
import subprocess
import sys
import tempfile
import threading
import time

PIXEL = base64.b64decode("iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg==")
passed, failed = 0, []


def check(name, good, detail=""):
    global passed
    print(("  PASS: " if good else "  FAIL: ") + name + ("" if good else " — " + str(detail)[:300]))
    if good:
        passed += 1
    else:
        failed.append(name)


class Lines:
    """Lit un flux dans son fil et rend ses lignes, avec un délai."""

    def __init__(self, stream):
        self.queue = queue.Queue()
        threading.Thread(target=self.read, args=(stream,), daemon=True).start()

    def read(self, stream):
        for line in stream:
            self.queue.put(line)
        self.queue.put(None)

    def next(self, seconds=5.0):
        try:
            line = self.queue.get(timeout=seconds)
        except queue.Empty:
            return None
        return json.loads(line) if line else None


class Program:
    """Le programme d'IA : il lance le pont et lui parle en MCP."""

    def __init__(self, bridge, channel, docs, *more):
        self.process = subprocess.Popen([bridge, "--channel", channel, "--docs", docs, *more], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.lines = Lines(self.process.stdout)
        self.count = 0

    def write(self, text):
        self.process.stdin.write(text.encode() + b"\n")
        self.process.stdin.flush()

    def send(self, method, params=None, **more):
        self.count += 1
        message = {"jsonrpc": "2.0", "id": self.count, "method": method, **more}
        if params is not None:
            message["params"] = params
        self.write(json.dumps(message))
        return self.count

    def ask(self, method, params=None, seconds=8.0):
        wanted = self.send(method, params)
        while (answer := self.lines.next(seconds)) is not None:
            if answer.get("id") == wanted:
                return answer
        return {}

    def tool(self, name, seconds=8.0, **args):
        return self.ask("tools/call", {"name": name, "arguments": args}, seconds).get("result", {})

    def close(self):
        self.process.stdin.close()
        try:
            return self.process.wait(5)
        except subprocess.TimeoutExpired:
            self.process.kill()
            return None


class Studio:
    """BBFx, ouvert : il écrit `canal.json` et répond comme la boucle locale."""

    def __init__(self, folder, key="the-key"):
        self.key, self.folder = key, folder
        self.server = socket.create_server(("127.0.0.1", 0))
        self.seen, self.hello = [], []
        with open(os.path.join(folder, "canal.json"), "w") as out:
            json.dump({"address": "127.0.0.1", "port": self.server.getsockname()[1], "key": key}, out)
        self.guests = []
        threading.Thread(target=self.accept, daemon=True).start()

    def accept(self):
        while True:
            try:
                guest, _ = self.server.accept()
            except OSError:
                return
            self.guests.append(guest)
            threading.Thread(target=self.serve, args=(guest,), daemon=True).start()

    def serve(self, guest):
        def send(line):
            guest.sendall(json.dumps(line).encode() + b"\n")

        try:
            stream = guest.makefile("r", encoding="utf-8")
            hello = json.loads(stream.readline())
            self.hello.append(hello)
            if hello["key"] != self.key:
                send({"ok": False, "code": "key", "error": "The key is wrong."})
                return
            send({"ok": True, "version": "test"})
            for line in stream:
                asked = json.loads(line)
                self.seen.append(asked)
                if asked.get("cancel"):
                    continue
                name, number = asked["tool"], asked["id"]
                if name == "picture":
                    send({"id": number, "ok": True, "text": "640x360, brightness 74", "picture": "p1.png"})
                elif name == "save_project":
                    send({"id": number, "waiting": "card"})        # la carte attend, longtemps
                elif name == "remove":
                    send({"id": number, "ok": False, "code": "refused", "error": "The user refused: remove 2 nodes"})
                elif name == "measure":
                    threading.Timer(0.6, send, ({"id": number, "ok": True, "text": "slow"},)).start()
                elif name == "nodes":
                    send({"id": number, "ok": True, "text": "fast é"})
                else:
                    send({"id": number, "ok": True, "text": name + " " + json.dumps(asked["args"], ensure_ascii=False)})
        except (OSError, ValueError):
            pass

    def close(self):
        self.server.close()
        for guest in self.guests:
            try:
                guest.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
            guest.close()
        os.remove(os.path.join(self.folder, "canal.json"))


def text_of(result):
    return result.get("content", [{}])[0].get("text", "")


def for_me_only(path):
    """Ce fichier n'est-il lisible que par ce compte ?"""
    if os.name != "nt":
        return os.stat(path).st_mode & 0o077 == 0
    lines = subprocess.run(["icacls", path], capture_output=True, text=True, errors="replace").stdout.splitlines()
    rights = [line.replace(path, "").strip() for line in lines if ":(" in line]
    return len(rights) == 1 and os.environ["USERNAME"].lower() in rights[0].lower()


def live(bridge, docs, meet):
    """Le vrai pont devant un vrai BBFx."""
    note = os.path.join(meet, "open.txt")
    for _ in range(600):
        if os.path.exists(note):
            break
        time.sleep(0.1)
    with open(note, encoding="utf-8") as file:
        channel = file.read()
    with open(channel, encoding="utf-8") as file:
        place = json.load(file)
    print("[bridge] devant un vrai BBFx")
    check("BRG-110 canal.json n'est lisible que par ce compte", for_me_only(channel))
    outside = False
    for address in {info[4][0] for info in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET)} - {"127.0.0.1"}:
        with socket.socket() as knock:
            knock.settimeout(0.5)
            outside = outside or knock.connect_ex((address, place["port"])) == 0
    check("BRG-111 rien n'écoute sur le réseau", not outside and place["address"] == "127.0.0.1", place["address"])
    with socket.create_connection(("127.0.0.1", place["port"]), 3) as guest:
        guest.sendall(json.dumps({"key": "0" * 64, "client": "thief", "conversation": ""}).encode() + b"\n")
        guest.settimeout(3)
        try:
            answer = guest.recv(4096)
        except OSError:
            answer = b""
        check("BRG-112 une mauvaise clé n'entre pas", b'"ok":true' not in answer.replace(b" ", b""), answer)

    program = Program(bridge, channel, docs)
    program.ask("initialize", {"protocolVersion": "2025-06-18", "capabilities": {}, "clientInfo": {"name": "live test", "version": "1"}})
    state = program.tool("state")
    check("BRG-113 l'état de ce BBFx", state.get("isError") is False and "BPM" in text_of(state), state)
    built = program.tool("build", nodes=[{"name": "from_outside", "type": "SceneObjectNode"}, {"name": "beat", "type": "LFONode"}], links=[{"from": "beat.out", "to": "from_outside.rotation.y"}])
    check("BRG-114 un nœud posé de l'extérieur", built.get("isError") is False and "from_outside" in text_of(built), built)
    photo = program.tool("picture", 15.0)
    images = [base64.b64decode(c["data"]) for c in photo.get("content", []) if c["type"] == "image"]
    check("BRG-115 une vraie photo, de 640 de large", len(images) == 1 and images[0][1:4] == b"PNG" and int.from_bytes(images[0][16:20], "big") == 640, text_of(photo))
    code = "node:getOutput('out'):setValue(7)"
    made = program.tool("write_script", 30.0, node="lua_outside", code=code, about="Gives 7")
    check("BRG-116 un code accepté dans BBFx", made.get("isError") is False and "7" in text_of(made), made)
    refused = program.tool("write_script", 30.0, node="never", code=code, about="refuse")
    check("BRG-117 un code refusé dans BBFx", refused.get("isError") is True and "refused" in text_of(refused), refused)
    wrong = program.tool("set", node="nowhere", values={"x": 1})
    check("BRG-118 une erreur dit quoi faire", wrong.get("isError") is True and "nowhere" in text_of(wrong), wrong)
    with open(os.path.join(meet, "done.txt"), "w") as out:
        out.write("done")
    for _ in range(100):
        if not os.path.exists(channel):
            break
        time.sleep(0.1)
    lost = program.tool("state")
    check("BRG-119 refermé : le pont le dit", lost.get("isError") is True and "BBFx is not open" in text_of(lost), lost)
    program.close()


def main():
    bridge, docs = sys.argv[1], sys.argv[2]
    if len(sys.argv) > 4 and sys.argv[3] == "--live":
        live(bridge, docs, sys.argv[4])
        print(f"=== Results: {passed} PASS, {len(failed)} FAIL, 0 connus ===")
        return 1 if failed else 0
    with tempfile.TemporaryDirectory(prefix="bbfx-é-") as folder:       # un dossier accentué, comme chez certains
        channel = os.path.join(folder, "canal.json")
        os.mkdir(os.path.join(folder, "pictures"))
        with open(os.path.join(folder, "pictures", "p1.png"), "wb") as out:
            out.write(PIXEL)
        with open(os.path.join(folder, "secret.png"), "wb") as out:
            out.write(PIXEL)

        print("[bridge] BBFx fermé")
        program = Program(bridge, channel, docs)
        for asked, given in (("2025-06-18", "2025-06-18"), ("2024-11-05", "2024-11-05"), ("1999-01-01", "2025-11-25")):
            answer = program.ask("initialize", {"protocolVersion": asked, "capabilities": {}, "clientInfo": {"name": "test program", "version": "1"}})
            check(f"BRG-001 version {asked}", answer.get("result", {}).get("protocolVersion") == given, answer)
        check("BRG-002 nom et consignes", answer["result"]["serverInfo"]["name"] == "bbfx" and "state" in answer["result"]["instructions"], answer)
        program.write(json.dumps({"jsonrpc": "2.0", "method": "notifications/initialized"}))
        check("BRG-003 ping", program.ask("ping").get("result") == {})
        tools = program.ask("tools/list").get("result", {}).get("tools", [])
        names = [tool["name"] for tool in tools]
        check("BRG-004 cinquante-deux outils, sans doublon", len(names) == 52 and len(set(names)) == 52, names)
        check("BRG-005 chacun décrit, avec ses arguments", all(len(t["description"]) > 20 and t["inputSchema"]["type"] == "object" for t in tools))
        read = {t["name"] for t in tools if t["annotations"]["readOnlyHint"]}
        check("BRG-006 lecture ou écriture", {"state", "picture", "doc_read", "show_me"} <= read and not {"build", "set", "transport", "save_project", "write_script"} & read, read)
        check("BRG-007 ni ressource ni modèle de question", program.ask("resources/list")["result"] == {"resources": []} and program.ask("prompts/list")["result"] == {"prompts": []})
        check("BRG-008 demande inconnue", program.ask("nothing/here").get("error", {}).get("code") == -32601)
        program.write("{ not json")
        check("BRG-009 ligne illisible", program.lines.next().get("error", {}).get("code") == -32700)
        answer = program.ask("tools/call", {"name": "delete_everything", "arguments": {}})
        check("BRG-010 outil hors du catalogue", answer.get("error", {}).get("code") == -32602, answer)
        closed = program.tool("state")
        check("BRG-011 BBFx fermé : il le dit", closed.get("isError") is True and "BBFx is not open" in text_of(closed), closed)
        found = program.tool("doc_search", text="brancher un contrôleur MIDI")
        check("BRG-012 la documentation répond seule", found.get("isError") is False and "guide/midi" in text_of(found), found)
        page = program.tool("doc_read", page="guide/midi")
        check("BRG-013 une page entière", len(text_of(page)) > 1500 and "MIDI" in text_of(page), page)
        wrong = program.tool("doc_read", page="guide/nowhere")
        check("BRG-014 page inconnue", wrong.get("isError") is True and "index" in text_of(wrong), wrong)
        wrong = program.tool("doc_search")
        check("BRG-015 argument absent", wrong.get("isError") is True and "text" in text_of(wrong), wrong)

        print("[bridge] BBFx ouvert, sans relancer le pont")
        studio = Studio(folder)
        done = program.tool("set", node="crystal", values={"scale": 1.5, "nom": "été"})
        check("BRG-020 l'appel arrive entier", text_of(done) == 'set {"node": "crystal", "values": {"nom": "été", "scale": 1.5}}', done)
        check("BRG-021 la clé et le nom du programme", studio.hello == [{"key": "the-key", "client": "test program", "conversation": ""}], studio.hello)
        photo = program.tool("picture")
        images = [c for c in photo.get("content", []) if c["type"] == "image"]
        check("BRG-022 une photo", len(images) == 1 and base64.b64decode(images[0]["data"]) == PIXEL and images[0]["mimeType"] == "image/png", photo)
        refused = program.tool("remove", nodes=["a", "b"])
        check("BRG-023 un refus reste un refus", refused.get("isError") is True and "refused" in text_of(refused), refused)
        slow, fast = program.send("tools/call", {"name": "measure", "arguments": {}}), program.send("tools/call", {"name": "nodes", "arguments": {}})
        first, second = program.lines.next(), program.lines.next()
        check("BRG-024 deux appels de front", first["id"] == fast and second["id"] == slow and text_of(first["result"]) == "fast é", (first, second))
        waiting = program.send("tools/call", {"name": "save_project", "arguments": {}, "_meta": {"progressToken": "abc"}})
        news = program.lines.next(4)
        check("BRG-025 des nouvelles pendant l'attente", news and news.get("method") == "notifications/progress" and news["params"]["progressToken"] == "abc" and "approval" in news["params"]["message"], news)
        program.write(json.dumps({"jsonrpc": "2.0", "method": "notifications/cancelled", "params": {"requestId": waiting}}))
        check("BRG-026 annulé : BBFx l'apprend", program.tool("nodes") and any(one.get("cancel") for one in studio.seen), studio.seen[-3:])
        check("BRG-027 annulé : aucune réponse", program.lines.next(0.5) is None)

        print("[bridge] BBFx se ferme et rouvre")
        program.send("tools/call", {"name": "save_project", "arguments": {}})
        time.sleep(0.3)
        studio.close()
        lost = program.lines.next(6)
        check("BRG-030 fermé en plein appel", lost and lost["result"]["isError"] and "closed" in text_of(lost["result"]), lost)
        studio = Studio(folder, "another-key")
        check("BRG-031 rouvert : port et clé relus", text_of(program.tool("nodes")) == "fast é" and studio.hello[-1]["key"] == "another-key", studio.hello)
        check("BRG-032 fin de l'entrée : le pont s'arrête", program.close() == 0)

        print("[bridge] mauvaise clé, conversation")
        with open(channel) as file:
            place = json.load(file)
        with open(channel, "w") as out:
            json.dump({**place, "key": "old"}, out)
        program = Program(bridge, channel, docs, "--conversation", "2027-01-05-a1b2c3")
        refused = program.tool("state")
        check("BRG-040 clé périmée", refused.get("isError") is True and "refused the connection" in text_of(refused), refused)
        with open(channel, "w") as out:
            json.dump(place, out)
        program.tool("state")
        check("BRG-041 la conversation est transmise", studio.hello[-1]["conversation"] == "2027-01-05-a1b2c3", studio.hello[-1])
        program.close()
        studio.close()
        rude = socket.create_server(("127.0.0.1", 0))

        def hang_up():
            while True:
                try:
                    rude.accept()[0].close()
                except OSError:
                    return

        threading.Thread(target=hang_up, daemon=True).start()
        with open(channel, "w") as out:
            json.dump({"address": "127.0.0.1", "port": rude.getsockname()[1], "key": "the-key"}, out)
        program = Program(bridge, channel, docs)
        answers = [program.tool("state") for _ in range(10)]
        check("BRG-043 BBFx raccroche aussitôt : le pont répond toujours", all(one.get("isError") is True for one in answers), answers)
        program.close()
        rude.close()
        alone = subprocess.run([bridge], capture_output=True, timeout=5)
        check("BRG-042 sans réglage : il dit quoi faire", alone.returncode == 2 and b"Settings" in alone.stderr, alone)

    print(f"=== Results: {passed} PASS, {len(failed)} FAIL, 0 connus ===")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main())
