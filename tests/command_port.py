# Essais du port de commande du Studio (127.0.0.1:33195). Le Studio doit tourner ; il est fermé à la fin.
# Mêmes contrôles que command_port.ps1, pour Linux. Rend une ligne « PASS: … » ou « FAIL: … » par contrôle.
import socket
import subprocess
import threading
import time

PORT = 33195


def connect(address="127.0.0.1"):
    return socket.create_connection((address, PORT), 2)


def send(link, text):
    link.sendall(text.encode("latin-1"))


def receive(link, seconds=20.0):
    """Lit jusqu'à une fin de ligne, la fermeture ou le délai, large pour un PC chargé. Rend le texte, et si la liaison est fermée."""
    link.settimeout(seconds)
    data = b""
    try:
        while True:
            part = link.recv(65536)
            if not part:
                return data.decode("latin-1"), True
            data += part
            if part.endswith(b"\n"):
                return data.decode("latin-1"), False
    except socket.timeout:
        return data.decode("latin-1"), False
    except OSError:
        return data.decode("latin-1"), True


def is_closed(link):
    return any(receive(link, 0.3)[1] for _ in range(60))


def run():
    lines = []

    def check(name, ok, detail=""):
        lines.append(f"PASS: {name}" if ok else f"FAIL: {name} — {detail}")

    def ask(link, text, seconds=20.0):
        send(link, text + "\n")
        return receive(link, seconds)[0].strip()

    first = connect()
    # Le port s'ouvre avant la préparation du premier démarrage, plus longue quand d'autres essais tournent : la première réponse l'attend.
    answer = ask(first, "1+1", 180.0)
    check("POR-001 connexion locale acceptée", answer == "--> 2", answer)
    # Lancé avec un lien bbfx:// : sa question se voit, la galerie ne la couvre pas.
    time.sleep(2)
    answer = ask(first, "tostring(dbg.popup_open()) .. ' ' .. tostring(dbg.gallery_state().shown)")
    check("POR-010 la question d'un lien est devant", answer == "--> true false", answer)

    found = subprocess.run(["hostname", "-I"], capture_output=True, text=True).stdout.split()
    addresses = [a for a in found if ":" not in a]
    accepted = []
    for address in addresses:
        try:
            connect(address).close()
            accepted.append(address)
        except OSError:
            pass
    check(f"POR-002 connexion par l'adresse réseau refusée ({len(addresses)} essayées)", not accepted, "acceptée")

    requests = {
        "POST": "POST / HTTP/1.1\r\nHost: localhost:33195\r\nContent-Length: 30\r\n\r\n_piege=1\n_piege=1\n",
        "GET": "GET /_piege=1 HTTP/1.1\r\n\r\n_piege=1\n",
        "chiffrée": "\x16\x03\x01\x02\x00\n_piege=1\n",
    }
    for name, text in requests.items():
        web = connect()
        send(web, text)
        closed = is_closed(web)
        web.close()
        time.sleep(0.3)
        answer = ask(first, "tostring(_piege)")
        check(f"POR-003 requête web {name} fermée sans rien exécuter", closed and answer == "--> nil", f"fermée={closed} {answer}")

    second = connect()
    answer = ask(second, "2+2")
    check("POR-004 deuxième client accepté", answer == "--> 4", answer)
    third = connect()
    text, closed = receive(third)
    check("POR-005 troisième client refusé avec un message", "too many clients" in text and (closed or is_closed(third)), text)
    third.close()
    answer = ask(first, "3+3")
    check("POR-006 le premier client n'est pas gêné", answer == "--> 6", answer)
    try:
        send(second, "return " + "1" * 70000)
    except OSError:
        pass
    text, closed = receive(second)
    check("POR-007 ligne de plus de 64 Kio refusée", "longer than 64 KiB" in text and (closed or is_closed(second)), text[-200:])
    second.close()
    time.sleep(0.3)
    answer = ask(first, "#('" + "x" * 60000 + "')")
    check("POR-008 ligne de 60 Kio acceptée", answer == "--> 60000", answer[:200])
    send(first, "('y'):rep(900000)\n")
    text = receive(first)[0]
    check("POR-009 longue réponse reçue en entier", len(text) == 900005, len(text))
    half = connect()
    send(half, "5+5\n")
    half.shutdown(socket.SHUT_WR)
    text = receive(half)[0].strip()
    check("POR-011 un client qui a fini d'écrire lit encore sa réponse", text == "--> 10", text)
    half.close()
    time.sleep(0.3)
    flood = connect()

    def pour():
        try:
            flood.sendall(b"\n" * (1 << 25))
        except OSError:
            pass

    threading.Thread(target=pour, daemon=True).start()
    from_ = time.monotonic()
    answer = ask(first, "6+6")
    waited = time.monotonic() - from_
    check("POR-012 un client qui n'arrête pas d'écrire ne retient pas les autres", answer == "--> 12" and waited < 2.0, f"{answer} en {waited:.1f} s")
    flood.close()
    send(first, "dbg.quit(0)\n")
    first.close()
    return lines


if __name__ == "__main__":
    print("\n".join(run()))
