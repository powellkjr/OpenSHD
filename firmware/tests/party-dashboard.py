"""Serve the OpenSHD dashboard and drive the shared native simulator."""

import argparse
import errno
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
from tempfile import TemporaryDirectory
from threading import Lock


DEFAULT_PORT = 8217


def port_in_use(error):
    # Windows can report access denied when the existing listener owns the port exclusively.
    return error.errno == errno.EADDRINUSE or getattr(error, "winerror", None) in (10013, 10048)


def serve(binary, port):
    html = Path(__file__).with_name("party-dashboard.html").read_bytes()
    lock = Lock()
    with subprocess.Popen([str(binary)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          encoding="utf-8", text=True, bufsize=1) as native:
        class DashboardServer(ThreadingHTTPServer):
            if os.name == "nt":
                allow_reuse_address = False

                def server_bind(self):
                    self.socket.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
                    super().server_bind()

        class Handler(BaseHTTPRequestHandler):
            def reply(self, body, kind):
                self.send_response(200)
                self.send_header("Content-Type", kind)
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                self.wfile.write(body)

            def do_GET(self):
                if self.path == "/":
                    self.reply(html, "text/html; charset=utf-8")
                else:
                    self.send_error(404)

            def do_POST(self):
                if self.path != "/command":
                    self.send_error(404)
                    return
                origin = f"http://127.0.0.1:{self.server.server_port}"
                if self.headers.get("Origin") not in (None, origin):
                    self.send_error(403)
                    return
                try:
                    length = int(self.headers.get("Content-Length", "0"))
                    if not 2 <= length <= 2048 or self.headers.get_content_type() != "application/json":
                        raise ValueError
                    command = json.loads(self.rfile.read(length))["command"]
                    if not isinstance(command, str) or not 1 <= len(command) <= 160 or not command.isascii() or any(
                        ord(char) < 32 for char in command
                    ):
                        raise ValueError
                except (ValueError, TypeError, KeyError):
                    self.send_error(400, "Expected a single ASCII command.")
                    return
                try:
                    with lock:
                        native.stdin.write(command + "\n")
                        native.stdin.flush()
                        result = native.stdout.readline()
                    if not result:
                        raise OSError("Native simulator stopped")
                except OSError:
                    self.send_error(502, "Native simulator stopped.")
                    return
                self.reply(result.encode("utf-8"), "application/json")

        try:
            requested_port = DEFAULT_PORT if port is None else port
            try:
                server = DashboardServer(("127.0.0.1", requested_port), Handler)
            except OSError as error:
                if port is not None or not port_in_use(error):
                    raise
                server = DashboardServer(("127.0.0.1", 0), Handler)
                print(f"Port {DEFAULT_PORT} is occupied. Using port {server.server_port}.", flush=True)
            with server:
                print(f"OpenSHD desktop dashboard running at http://127.0.0.1:{server.server_port}", flush=True)
                server.serve_forever()
        except KeyboardInterrupt:
            pass
        finally:
            native.terminate()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, help=f"Local port (default: {DEFAULT_PORT} or a free port if occupied)")
    parser.add_argument("--binary", type=Path, default=Path(__file__).resolve().parents[1] / "build-host" / "openshd_desktop")
    args = parser.parse_args()
    if args.port is not None and not 0 <= args.port <= 65535:
        parser.error("--port must be between 0 and 65535.")
    binary = args.binary.resolve()
    if not binary.is_file():
        binary = binary.with_suffix(".exe")
    if not binary.is_file():
        parser.error("Build the firmware/build-host desktop targets first.")
    try:
        probe = subprocess.run([str(binary)], input="state\n", capture_output=True,
                               encoding="utf-8", text=True, timeout=5)
        if probe.returncode & 0xFFFFFFFF == 0xC0000135:
            parser.exit(1, "The simulator could not load a runtime DLL. Rebuild the openshd_desktop target.\n")
        if probe.returncode:
            parser.exit(1, f"The simulator exited during startup (code {probe.returncode}).\n")
        snapshot = json.loads(probe.stdout)
        if not isinstance(snapshot, dict) or not snapshot.get("agents"):
            parser.exit(1, "The simulator returned no agents during startup.\n")
        fields = {"partyChannel", "squadChannel", "privateChannel", "activeChannelId", "radioId", "menuHeld",
                  "demoSelected", "demoPlaying", "readyChoice"}
        if not all(fields <= agent.keys() for agent in snapshot["agents"]):
            parser.exit(1, "The native simulator is out of date. Rebuild the openshd_desktop target.\n")
    except (OSError, ValueError, subprocess.TimeoutExpired) as error:
        parser.exit(1, f"The simulator did not start: {error}\n")
    try:
        if os.name == "nt":
            # The Windows desktop target is static. Run a copy so it can be rebuilt while the dashboard is open.
            with TemporaryDirectory(prefix="openshd-desktop-") as runtime:
                launch = Path(runtime) / binary.name
                shutil.copy2(binary, launch)
                serve(launch, args.port)
        else:
            serve(binary, args.port)
    except OSError as error:
        if args.port is not None and port_in_use(error):
            parser.exit(1, f"Port {args.port} is already in use. Omit --port to use an available port.\n")
        parser.exit(1, f"The dashboard did not start: {error}\n")


if __name__ == "__main__":
    main()
