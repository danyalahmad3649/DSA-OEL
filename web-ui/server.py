"""Local web bridge for the priority scheduler.

- Serves the web page at http://127.0.0.1:8000
- Passes each button press to scheduler_web.exe (the C++ program, built from
  cpp/priority_scheduler_simple.cpp with -DWEB_API into build/) and returns its answer

Only Python's standard library is used. Nothing is sent over the internet.
"""
import json
import os
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse

ROOT = os.path.dirname(os.path.abspath(__file__))                  # web-ui/
EXE = os.path.normpath(os.path.join(ROOT, "..", "build", "scheduler_web.exe"))
PORT = 8000
COMMANDS = {"STATE", "ADD", "SEND", "SENDALL", "SHOW", "SAMPLE", "CANCEL", "PRIO", "TESTS", "TIMING"}

if not os.path.exists(EXE):
    sys.exit("build\\scheduler_web.exe not found. Build it first (run_ui.bat does this).")


def start_worker():
    return subprocess.Popen([EXE], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                            text=True, encoding="utf-8", bufsize=1, cwd=ROOT)


# One C++ process stays running. The lock makes sure only one command runs at a time.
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


class Handler(BaseHTTPRequestHandler):
    def _send(self, status, body, content_type):
        data = body.encode("utf-8") if isinstance(body, str) else body
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if urlparse(self.path).path == "/":
            with open(os.path.join(ROOT, "index.html"), "rb") as f:
                self._send(200, f.read(), "text/html; charset=utf-8")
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
