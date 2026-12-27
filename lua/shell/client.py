#!/usr/bin/env python3
"""Envoie des commandes Lua à un BBFx ouvert (port 33195).

    python client.py                  BBFx de ce PC
    python client.py 192.168.1.20     BBFx d'un autre PC : demande le mot de passe choisi dans Stage > Network

Le mot de passe ne voyage jamais : chacun prouve à l'autre qu'il le connaît, puis chaque ligne est signée.
"""

import getpass
import hashlib
import hmac
import secrets
import socket
import sys
import threading

DEFAULT_HOST = "127.0.0.1"
DEFAULT_PORT = 33195


def sign(key, text):
    return hmac.new(key, text, hashlib.sha256).digest()


class SignedLines:
    """Lignes numérotées et signées : ni modifiées, ni répétées en route."""

    def __init__(self, key):
        self.key, self.sent, self.seen = key, 0, 0

    def signature(self, side, number, text):
        return sign(self.key, f"{side}{number} ".encode() + text).hex()[:32]

    def wrap(self, text):
        line = text.replace("\\", "\\\\").replace("\r", "").replace("\n", "\\n").encode("utf-8")
        self.sent += 1
        return f"{self.sent} {self.signature('v', self.sent, line)} ".encode() + line

    def open(self, line):
        number, signature, text = line.split(b" ", 2)
        if int(number) != self.seen + 1 or not hmac.compare_digest(signature.decode(), self.signature("s", int(number), text)):
            raise ValueError("une ligne reçue n'est pas signée")
        self.seen += 1
        out, i, raw = [], 0, text.decode("utf-8", errors="replace")
        while i < len(raw):
            if raw[i] == "\\" and i + 1 < len(raw):
                i += 1
                out.append("\n" if raw[i] == "n" else raw[i])
            else:
                out.append(raw[i])
            i += 1
        return "".join(out)


def enter(reader, sock, password):
    """Présente la clé et vérifie que BBFx connaît aussi le mot de passe."""
    hello = reader.readline().decode().split()
    if len(hello) < 6 or hello[0] != "BBFX":
        raise ConnectionError(" ".join(hello) or "aucune réponse")
    _, purpose, version, salt, rounds, server = hello[:6]
    stretched = hashlib.pbkdf2_hmac("sha256", password.encode("utf-8"), bytes.fromhex(salt), int(rounds))
    client_key = sign(stretched, b"visitor")
    stored = hashlib.sha256(client_key).digest()
    nonce = secrets.token_hex(16)
    said = "|".join((purpose, version, "password", server, nonce)).encode()
    proof = bytes(a ^ b for a, b in zip(client_key, sign(stored, said)))
    sock.sendall(f"KEY password {nonce} {proof.hex()}\n".encode())
    answer = reader.readline().decode().strip()
    if not answer.startswith("OPEN "):
        raise ConnectionError(answer.removeprefix("NO "))
    if not hmac.compare_digest(answer[5:], sign(sign(stretched, b"server"), said).hex()):
        raise ConnectionError("ce BBFx ne connaît pas le mot de passe")
    return SignedLines(sign(stored, b"lines|" + said))


def receive(reader, lines):
    try:
        for line in reader:
            line = line.rstrip(b"\n")
            print(lines.open(line) if lines else line.decode("utf-8", errors="replace"))
    except (OSError, ValueError) as error:
        print(error)
    print("\n[déconnecté]")


def main():
    host = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_HOST
    port = int(sys.argv[2]) if len(sys.argv) > 2 else DEFAULT_PORT
    try:
        sock = socket.create_connection((host, port), timeout=5)
        reader = sock.makefile("rb")
        lines = None if host in ("127.0.0.1", "localhost") else enter(reader, sock, getpass.getpass("Mot de passe : "))
        sock.settimeout(None)
    except OSError as error:
        print(f"Connexion refusée : {error}")
        return 1

    print("Connecté. Tape une commande Lua, « quit » pour finir.\n")
    threading.Thread(target=receive, args=(reader, lines), daemon=True).start()
    try:
        while (line := input("> ")).strip().lower() != "quit":
            sock.sendall((lines.wrap(line) if lines else line.encode("utf-8")) + b"\n")
    except (KeyboardInterrupt, EOFError):
        pass
    sock.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
