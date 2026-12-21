"""Local web bridge for the priority scheduler.

- Serves the web page at http://127.0.0.1:8000
- Forwards each button press to scheduler_api.exe (the C++ program)
- Shows the C++ source of the main functions, so the page can explain the code

Only Python's standard library is used. Nothing is sent over the internet.
"""
import json
import os
import re
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

ROOT = os.path.dirname(os.path.abspath(__file__))
EXE = os.path.join(ROOT, "scheduler_api.exe")
PORT = 8000
COMMANDS = {"STATE", "ADD", "SEND", "SENDALL", "PEEK", "SHOW", "SAMPLE", "CANCEL", "PRIO", "TESTS", "TIMING"}
SOURCE_FUNCTIONS = {"insertPacket", "takeOutPacket", "makePacket"}

if not os.path.exists(EXE):
    sys.exit("scheduler_api.exe not found. Build it first (run_ui.bat does this).")

def start_worker():
    return subprocess.Popen([EXE], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                            text=True, encoding="utf-8", bufsize=1, cwd=ROOT)


# One C++ process stays running. The lock makes sure only one command is in progress at a time.
worker = start_worker()
lock = threading.Lock()


def ask_cpp(cmd, args):
    """Send one line to the C++ program and return its one-line JSON reply."""
    global worker
    clean = [str(a).replace("\t", " ").replace("\n", " ") for a in args]
    line = "\t".join([cmd] + clean)
    with lock:
        for attempt in range(2):           # if the C++ program has stopped, start it again once
            try:
                worker.stdin.write(line + "\n")
                worker.stdin.flush()
                reply = worker.stdout.readline().strip()
                if reply:
                    return reply
            except (OSError, ValueError):
                pass
            worker.kill()
            worker = start_worker()
        return ""


def read_function(name):
    """Return the source text of one function from packet_queue.h."""
    with open(os.path.join(ROOT, "packet_queue.h"), encoding="utf-8") as f:
        lines = f.read().split("\n")
    start = next(i for i, line in enumerate(lines) if re.match(r"^[A-Za-z].*\b" + name + r"\(", line))
    end = next(i for i in range(start, len(lines)) if lines[i] == "}")
    return {"name": name, "startLine": start + 1, "code": "\n".join(lines[start:end + 1])}


class Handler(BaseHTTPRequestHandler):
    def _send(self, status, body, content_type):
        data = body.encode("utf-8") if isinstance(body, str) else body
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        url = urlparse(self.path)
        if url.path == "/":
            with open(os.path.join(ROOT, "ui", "index.html"), "rb") as f:
                self._send(200, f.read(), "text/html; charset=utf-8")
        elif url.path == "/api/source":
            name = parse_qs(url.query).get("name", [""])[0]
            if name not in SOURCE_FUNCTIONS:
                self._send(400, '{"error":"unknown function"}', "application/json")
            else:
                self._send(200, json.dumps(read_function(name)), "application/json")
        else:
            self._send(404, "Not found", "text/plain")

    def do_POST(self):
        if urlparse(self.path).path != "/api/command":
            self._send(404, "Not found", "text/plain")
            return
        length = int(self.headers.get("Content-Length", 0))
        try:
            body = json.loads(self.rfile.read(length) or b"{}")
            cmd, args = body.get("cmd", ""), body.get("args", [])
        except (ValueError, AttributeError):
            self._send(400, '{"error":"bad request"}', "application/json")
            return
        if cmd not in COMMANDS:
            self._send(400, '{"error":"unknown command"}', "application/json")
            return
        reply = ask_cpp(cmd, args)
        if not reply:
            self._send(500, '{"error":"the C++ program stopped"}', "application/json")
            return
        self._send(200, reply, "application/json")

    def log_message(self, *args):
        pass   # keep the console quiet


if __name__ == "__main__":
    class StrictServer(ThreadingHTTPServer):
        allow_reuse_address = False    # on Windows, reuse would let a second server steal the port

    try:
        server = StrictServer(("127.0.0.1", PORT), Handler)
    except OSError:
        worker.kill()
        sys.exit(f"Port {PORT} is already in use. Close the other scheduler window first.")
    print(f"Scheduler UI running at http://127.0.0.1:{PORT}   (press Ctrl+C to stop)")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        worker.kill()
