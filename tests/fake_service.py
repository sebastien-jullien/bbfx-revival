#!/usr/bin/env python3
"""Un faux service en ligne, compatible avec l'API d'OpenAI, pour essayer l'assistant sans clé ni Internet.

    python -B tests/fake_service.py <port> <fichier des demandes reçues>

Le nom du modèle demandé dit ce qu'il joue : `plain`, `five` (cinq outils enchaînés), `both` (deux outils à la fois),
`blind` (refuse les images), `toolless` (refuse les outils), `poor` (plus de crédit), `locked` (clé refusée),
`broken` (réponse coupée), `slow`, `chatty` (les à-côtés d'OpenRouter et de Gemini : commentaires, signatures à rendre),
`whole` (réponse d'un bloc).
"""
import json
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

heard = []


class Service(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *_):
        pass

    def refuse(self, status, message, code=None):
        body = json.dumps({"error": {"message": message, "code": code}}).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def send(self, data):
        self.wfile.write(("data: " + (data if isinstance(data, str) else json.dumps(data)) + "\n\n").encode())
        self.wfile.flush()

    def begin(self):
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Connection", "close")
        self.end_headers()

    def words(self, text):
        for i in range(0, len(text), 9):
            self.send({"choices": [{"index": 0, "delta": {"content": text[i:i + 9]}}]})
            time.sleep(0.01)

    def calls(self, wanted, **more):
        """Des outils demandés comme le font les vrais services : le nom, puis les arguments en morceaux."""
        for at, (name, args) in enumerate(wanted):
            self.send({"choices": [{"index": 0, "delta": {"tool_calls": [{"index": at, "id": f"c{len(heard)}_{at}", "type": "function", "function": {"name": name, "arguments": ""}, **more}]}}]})
            written = json.dumps(args)
            for i in range(0, len(written), 7):
                self.send({"choices": [{"index": 0, "delta": {"tool_calls": [{"index": at, "function": {"arguments": written[i:i + 7]}}]}}]})
        self.end("tool_calls")

    def end(self, why="stop"):
        self.send({"choices": [{"index": 0, "delta": {}, "finish_reason": why}]})
        self.send({"choices": [], "usage": {"prompt_tokens": 100, "completion_tokens": 10}})
        self.send("[DONE]")

    def do_POST(self):
        try:
            self.play()
        except ConnectionError:
            pass                    # BBFx a arrêté la réponse

    def play(self):
        self.close_connection = True
        asked = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        heard.append({"path": self.path, "key": self.headers.get("Authorization"), "asked": asked})
        with open(sys.argv[2], "w", encoding="utf-8") as out:
            json.dump(heard, out)
        model = asked.get("model", "")
        messages = asked["messages"]
        done = sum(1 for m in messages if m["role"] == "tool")
        pictures = any(isinstance(m["content"], list) for m in messages)
        if model == "locked":
            return self.refuse(401, "Incorrect API key provided.", "invalid_api_key")
        if model == "poor":
            return self.refuse(429, "You exceeded your current quota.", "insufficient_quota")
        if model == "toolless":
            return self.refuse(400, "This model does not support tools")
        if model == "blind" and pictures:
            return self.refuse(400, "This model does not support image input")
        if model == "whole":
            message = {"role": "assistant", "content": None, "tool_calls": [{"id": "w1", "type": "function", "function": {"name": "state", "arguments": "{}"}}]} if done == 0 else {"role": "assistant", "content": "D'un bloc : tout va bien."}
            body = json.dumps({"choices": [{"index": 0, "message": message, "finish_reason": "stop" if done else "tool_calls"}], "usage": {"prompt_tokens": 100, "completion_tokens": 10}}, indent=2).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        self.begin()
        if model == "chatty":
            self.wfile.write(b": OPENROUTER PROCESSING\n\nevent: message\nid: 1\nretry: 3000\n")
            self.send({"error": None, "choices": [{"index": 0, "delta": {"role": "assistant", "content": "", "reasoning_details": [{"type": "reasoning.encrypted", "data": "abc", "index": 0}]}, "finish_reason": None}]})
            if done == 0:
                return self.calls([("state", {})], extra_content={"google": {"thought_signature": "sig-1"}})
        if model == "broken":
            self.words("Je commence")
            return
        if model == "slow":
            for _ in range(600):
                self.words("encore ")
                time.sleep(0.2)
        if model == "five" and done < 5:
            return self.calls([[("state", {})], [("nodes", {})], [("music", {})], [("outputs", {})], [("problems", {})]][done])
        if model == "both" and done == 0:
            return self.calls([("state", {}), ("nodes", {"links": True})])
        if model in ("blind", "sees") and done == 0:
            return self.calls([("picture", {})])
        if model == "check" and done == 0:
            return self.calls([("state", {})])
        self.words("Voilà ce que je lis : tout va bien.")
        self.end()


try:
    ThreadingHTTPServer(("127.0.0.1", int(sys.argv[1])), Service).serve_forever()
except KeyboardInterrupt:
    pass
