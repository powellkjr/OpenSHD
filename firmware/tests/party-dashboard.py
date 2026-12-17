"""Serve the OpenSHD dashboard and drive the shared native simulator."""

import argparse
import errno
from contextlib import ExitStack
from http.server import ThreadingHTTPServer
from ipaddress import IPv4Address
from companion import ApiHandler, Companion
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


class DashboardServer(ThreadingHTTPServer):
    def __init__(self, port, native):
        self.html = Path(__file__).with_name("party-dashboard.html").read_bytes()
        self.native = native
        self.lock = Lock()
        self.node = None
        super().__init__(("127.0.0.1", port), Handler)

    def companion(self, address, port):
        self.node = Companion(self)
        return self.node.listen(address, port)

    def native_command(self, command):
        self.native.stdin.write(command + "\n")
        self.native.stdin.flush()
        result = self.native.stdout.readline()
        if not result:
            raise OSError("Native simulator stopped")
        return json.loads(result)

    if os.name == "nt":
        allow_reuse_address = False

        def server_bind(self):
            self.socket.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
            super().server_bind()


class Handler(ApiHandler):
    def log_error(self, message, *args):
        if not args or not isinstance(args[0], TimeoutError):
            super().log_error(message, *args)

    def log_request(self, code="-", size="-"):
        if code != 200:
            super().log_request(code, size)

    def do_GET(self):
        if self.path == "/":
            self.reply(self.server.html, "text/html; charset=utf-8")
        else:
            self.send_error(404)

    def post(self, data):
        with self.server.lock:
            node = self.server.node
            if node and self.path in ("/invite", "/revoke"):
                return node.invite(data["index"], self.path == "/revoke")
            if self.path == "/command":
                command = data["command"]
                if not isinstance(command, str) or not command.strip() or len(command) > 160 or not (
                    command.isascii() and command.isprintable()
                ):
                    raise ValueError
                return node.admin(command) if node else self.server.native_command(command)


def serve(binary, port, lan, phone_port):
    with subprocess.Popen([str(binary)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          encoding="utf-8", text=True, bufsize=1) as native:
        try:
            requested_port = DEFAULT_PORT if port is None else port
            try:
                server = DashboardServer(requested_port, native)
            except OSError as error:
                if port is not None or not port_in_use(error):
                    raise
                server = DashboardServer(0, native)
                print(f"Port {DEFAULT_PORT} is occupied. Using port {server.server_port}.", flush=True)
            with server, ExitStack() as stack:
                if lan:
                    origin = stack.enter_context(server.companion(str(lan), phone_port))
                    print(f"Agent listener {origin} - Choose Add agent on the desktop dashboard for a join link.", flush=True)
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
    parser.add_argument("--lan", type=IPv4Address, help="Serve phones on this private LAN IPv4 address")
    parser.add_argument("--phone-port", type=int, default=8218)
    args = parser.parse_args()
    if args.lan:
        if not (args.lan.is_private and not (args.lan.is_unspecified or args.lan.is_loopback or args.lan.is_reserved
                                            or args.lan.is_link_local)):
            parser.error("Use the PC's private Wi-Fi or Ethernet IPv4 address.")
        if not 0 <= args.phone_port <= 65535:
            parser.error("Invalid phone port.")
        try:
            import cv2
            cv2.QRCodeEncoder_create()
        except (ImportError, AttributeError):
            parser.error("QR pairing requires OpenCV. Run python -m pip install opencv-python-headless")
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
        if args.lan:
            fields.update(("rx", "playingAudio", "envelope", "checkId", "tx", "notices", "isacHeld", "volume", "brightness", "inputPrompt"))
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
                serve(launch, args.port, args.lan, args.phone_port)
        else:
            serve(binary, args.port, args.lan, args.phone_port)
    except OSError as error:
        if args.lan and port_in_use(error):
            parser.exit(1, "A listener port is occupied. Try --phone-port 0 and omit --port.\n")
        if args.port is not None and port_in_use(error):
            parser.exit(1, f"Port {args.port} is already in use. Omit --port to use an available port.\n")
        parser.exit(1, f"The dashboard did not start: {error}\n")


if __name__ == "__main__":
    main()
