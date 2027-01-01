"""Un petit site Web pour les essais, sur ce PC seulement.

python -B tests/fake_web.py <port> <dossier>

GET, POST, PUT et PATCH rendent le fichier <dossier>/<chemin, « / » remplacé par « _ »> : /a/b.json est a_b.json. Un fichier
voisin nommé <nom>.status donne un autre code que 200. Rien de tel : 404, avec une page d'erreur. Chaque demande ajoute une ligne
à <dossier>/requests.txt : méthode, chemin tel que reçu, autorisation (ou « - »). /stop l'arrête ; seul, il s'arrête après
cinq minutes.
"""
import os
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

port, folder = int(sys.argv[1]), sys.argv[2]
lock = threading.Lock()


class Site(BaseHTTPRequestHandler):
    def answer(self):
        self.rfile.read(int(self.headers.get("Content-Length") or 0))
        with lock, open(os.path.join(folder, "requests.txt"), "a", encoding="utf-8", newline="\n") as asked:
            asked.write(f"{self.command} {self.path} {self.headers.get('Authorization') or '-'}\n")
        name = os.path.join(folder, self.path.split("?")[0].strip("/").replace("/", "_"))
        code, body = 404, b"<html>nothing here</html>"
        if self.path == "/stop":
            code, body = 200, b"bye"
            threading.Thread(target=self.server.shutdown).start()
        elif os.path.isfile(name):
            with open(name, "rb") as page:
                code, body = 200, page.read()
            if os.path.isfile(name + ".status"):
                with open(name + ".status") as other:
                    code = int(other.read())
        self.send_response(code)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    do_GET = do_POST = do_PUT = do_PATCH = answer

    def log_message(self, *_):
        pass


site = ThreadingHTTPServer(("127.0.0.1", port), Site)
site.daemon_threads = True
threading.Timer(300, site.shutdown).start()
with open(os.path.join(folder, "requests.txt"), "w", encoding="utf-8"):
    pass                                    # sa présence dit que le site est ouvert
site.serve_forever()
os._exit(0)
