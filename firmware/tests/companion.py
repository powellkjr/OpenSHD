"""Optional LAN listener. Only the PC dashboard can issue or revoke invitations."""
import base64
from contextlib import contextmanager
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import secrets
from threading import Event, Thread
from dataclasses import dataclass, field
from voice_pack import RATE, load_pack
from time import monotonic


class StaleRequest(Exception):
    pass


class RateLimit(Exception):
    pass


class ApiHandler(BaseHTTPRequestHandler):
    timeout = 5
    protocol_version = "HTTP/1.1"

    def reply(self, body, kind="application/json"):
        self.send_response(200)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("X-Frame-Options", "DENY")
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        host = "%s:%d" % self.server.server_address
        if self.headers.get("Host") != host or self.headers.get("Origin") not in (None, "http://" + host):
            self.send_error(403)
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 2 <= length <= 2048 or self.headers.get_content_type() != "application/json":
                raise ValueError
            data = json.loads(self.rfile.read(length))
            if not isinstance(data, dict):
                raise ValueError
            result = self.post(data)
        except StaleRequest:
            self.send_error(409)
        except RateLimit:
            self.send_error(429)
        except PermissionError:
            self.send_error(403)
        except (ValueError, KeyError, TypeError, RecursionError):
            self.send_error(400)
        except OSError:
            self.send_error(502, "Simulator unavailable")
        else:
            if result is None:
                self.send_error(404)
            elif isinstance(result, bytes):
                self.reply(result, "application/octet-stream")
            else:
                self.reply(json.dumps(result, separators=(",", ":")).encode())


@dataclass
class Session:
    index: int
    expires: float
    cursor: int
    number: int
    last_seen: float
    seq: int = 1
    window: float = 0
    requests: int = 0
    actions: int = 0
    offered: dict = field(default_factory=dict)

    def limit(self, action):
        now = monotonic()
        if now - self.window >= 1:
            self.window = now
            self.requests = self.actions = 0
        self.requests += 1
        self.actions += int(action)
        if self.requests > 80 or self.actions > 24:
            raise RateLimit


class PhoneHandler(ApiHandler):
    def log_request(self, *args):
        pass

    def log_error(self, *args):
        # Never log pairing URLs, tokens or malformed input.
        pass

    def do_GET(self):
        if self.headers.get("Host") != "%s:%d" % self.server.server_address:
            self.send_error(403)
            return
        asset = self.server.assets.get(self.path)
        if asset:
            self.reply(*asset)
        else:
            self.send_error(404)

    def post(self, data):
        node = self.server.node
        with node.dashboard.lock:
            node.expire()
            if self.path == "/pair":
                if set(data) != {"code"}:
                    raise ValueError
                return node.claim(data["code"])
            if self.path not in ("/state", "/action", "/clip"):
                return None
            scheme, _, token = self.headers.get("Authorization", "").partition(" ")
            session = node.sessions.get(token)
            if scheme != "Bearer" or not session:
                raise PermissionError
            session.limit(self.path == "/action")
            if self.path == "/clip":
                if set(data) != {"id"} or not isinstance(data["id"], str):
                    raise ValueError
                return node.clips.get(data["id"])
            if self.path == "/state":
                if data:
                    raise ValueError
                return node.snapshot(session)
            seq = data.pop("seq")
            generation = data.pop("generation")
            if type(seq) is not int or type(generation) is not int:
                raise ValueError
            if seq != session.seq or generation != node.generation or monotonic() - session.last_seen > 5:
                raise StaleRequest
            if data.get("action") == "playback":
                result = node.playback(session, data)
            else:
                result = node.action(session.index, data)
            session.seq += 1
            return result


class Companion:
    """Session and lab changes are serialized by the dashboard lock."""
    def __init__(self, dashboard):
        import cv2
        self.cv = cv2
        self.dashboard = dashboard
        self.invites = {}
        self.sessions = {}
        self.session_number = 0
        self.pair_window = self.attempts = 0
        self.held = {}
        self.clips = load_pack()
        self.playbacks = {}
        self.playing = True
        self.stopped = False
        self.generation = 0
        self.state = dashboard.native_command("state")

    @contextmanager
    def listen(self, address, port):
        with ThreadingHTTPServer((address, port), PhoneHandler) as server:
            server.node = self
            assets = {"playback.js": "text/javascript", "companion.html": "text/html", "companion.css": "text/css",
                      "companion.js": "text/javascript", "client.js": "text/javascript", "platform.js": "text/javascript"}
            server.assets = {"/" + name: (Path(__file__).with_name(name).read_bytes(), kind + "; charset=utf-8")
                             for name, kind in assets.items()}
            server.assets["/"] = server.assets["/companion.html"]
            self.origin = f"http://{address}:{server.server_port}"
            stop = Event()
            clock = Thread(target=self.tick, args=(stop,), daemon=True)
            listener = Thread(target=server.serve_forever, daemon=True)
            listener.start()
            clock.start()
            try:
                yield self.origin
            finally:
                stop.set()
                server.shutdown()
                listener.join()
                clock.join()

    def tick(self, stop):
        last = monotonic()
        while not stop.wait(0.05):
            with self.dashboard.lock:
                now = monotonic()
                elapsed = int((now - last) * 1000)
                last += elapsed / 1000
                try:
                    self.expire()
                    if self.playing:
                        self.run(f"advance {min(elapsed, 1000)}")
                    self.feed_audio(now)
                except (OSError, ValueError):
                    self.stopped = True
                    return

    def interrupted(self, index):
        agent = self.state["agents"][index]
        return agent["tx"] or agent["rx"] or agent["isacHeld"] or not agent["volume"]

    def stop_audio(self, index):
        if self.playbacks.pop(index, None):
            self.run(f"playback {index} off")

    def playback(self, session, data):
        if set(data) != {"action", "id", "on"} or type(data["id"]) is not int or type(data["on"]) is not bool:
            raise ValueError
        index, event = session.index, data["id"]
        if not data["on"]:
            if index in self.playbacks and self.playbacks[index][0] == event:
                self.stop_audio(index)
            return {"ok": True}
        # Only play a complete, recently delivered utterance once. No client PCM.
        deadline, keys = session.offered.pop(event, (0, ()))
        if deadline < monotonic() or self.interrupted(index):
            return {"ok": False}
        self.stop_audio(index)
        pcm = b"".join(self.clips[k] for k in keys)
        if not self.run(f"playback {index} on"):
            return {"ok": False}
        self.playbacks[index] = (event, monotonic(), pcm)
        return {"ok": True}

    def feed_audio(self, now):
        # Follow wall time even when the simulation clock is paused or fast-forwarded.
        for index, (_, start, pcm) in list(self.playbacks.items()):
            end = int((now - start) * RATE) * 2
            if end >= len(pcm) or self.interrupted(index) or not self.state["agents"][index]["playingAudio"]:
                self.stop_audio(index)
            elif end > 0:
                chunk = pcm[max(0, end - 1600):end]
                self.run(f"pcm {index} {chunk.hex()}")

    def run(self, command):
        self.state = self.dashboard.native_command("live " + command)
        for index, button in list(self.held):
            field = "tx" if button == "ptt" else "isacHeld"
            if not self.state["agents"][index].get(field):
                del self.held[index, button]
        return self.state["ok"]

    def admin(self, command):
        if self.stopped:
            raise OSError
        if command in ("play", "pause"):
            self.playing = command == "play"
        elif command != "state":
            parts = command.split()
            if len(parts) >= 3 and parts[1].isdigit():
                index = int(parts[1])
                if ((parts[0] == "ptt" and (index, "ptt") in self.held) or
                    (parts[0] == "control" and parts[2].startswith("isac") and (index, "isac") in self.held)):
                    return {**self.admin("state"), "ok": False}
            if parts[0] in ("navigation", "scenario", "reset"):
                self.generation += 1
                self.held.clear()
                self.playbacks.clear()
                for session in self.sessions.values():
                    session.offered.clear()
            elif parts[0] == "reboot" and len(parts) == 2 and parts[1].isdigit():
                self.stop_audio(int(parts[1]))
                for session in self.sessions.values():
                    if session.index == int(parts[1]):
                        session.offered.clear()
            self.run(command)
        phones = {s.index: {"number": s.number, "active": monotonic() - s.last_seen < 5}
                  for s in self.sessions.values()}
        return {**self.state, "playing": self.playing, "paired": list(phones), "phones": phones}

    def invite(self, index, revoke):
        if type(index) is not int or not 0 <= index < len(self.state["agents"]):
            raise ValueError
        self.invites = {k:v for k,v in self.invites.items() if v[0] != index}
        if revoke:
            self.disconnect(index)
            return {"ok": True}
        cv = self.cv
        for _ in range(8):
            code = secrets.token_urlsafe(24)
            url = self.origin + "/#" + code
            pixels = cv.QRCodeEncoder_create().encode(url)
            pixels = cv.copyMakeBorder(pixels, 4, 4, 4, 4, cv.BORDER_CONSTANT, value=255)
            image = cv.resize(pixels, None, fx=8, fy=8, interpolation=cv.INTER_NEAREST)
            if cv.QRCodeDetector().detectAndDecode(image)[0] == url:
                break
        else:
            raise OSError("Could not verify QR code")
        _, png = cv.imencode(".png", image)
        self.invites[code] = (index, monotonic() + 120)
        return {"qr": base64.b64encode(png).decode(), "url": url, "id": self.state["agents"][index]["id"]}

    def claim(self, code):
        now = monotonic()
        if now - self.pair_window >= 1:
            self.pair_window, self.attempts = now, 0
        self.attempts += 1
        if self.attempts > 12:
            raise RateLimit
        if not isinstance(code, str) or code not in self.invites:
            raise PermissionError
        index, _ = self.invites.pop(code)
        self.disconnect(index)
        token = secrets.token_urlsafe(32)
        notices = self.state["agents"][index]["notices"]
        self.session_number += 1
        self.sessions[token] = Session(index, now + 7200, notices[-1]["id"] if notices else 0,
                                       self.session_number, now)
        return {"token": token}

    def disconnect(self, index):
        self.stop_audio(index)
        self.sessions = {k:v for k,v in self.sessions.items() if v.index != index}
        for button in ("ptt", "isac"):
            self.release(index, button)

    def release(self, index, button):
        if self.held.pop((index, button), None) is not None:
            self.run(f"ptt {index} up" if button == "ptt" else f"control {index} isac-up")

    def expire(self):
        if self.stopped:
            raise OSError
        now = monotonic()
        for code, (_, deadline) in list(self.invites.items()):
            if deadline <= now:
                del self.invites[code]
        for session in list(self.sessions.values()):
            if session.expires <= now:
                self.disconnect(session.index)
        for key, deadline in list(self.held.items()):
            if deadline <= now:
                self.release(*key)

    def check_id(self, index):
        agent = self.state["agents"][index]
        return f"{self.generation}/{agent['checkId']}" if agent["checking"] else None

    def snapshot(self, session):
        agent = self.state["agents"][session.index]
        fields = ("id", "role", "party", "partyChannel", "channel", "activeChannelId", "effect",
                  "pixels", "timer", "members", "checking", "speech", "online", "tx", "rx", "squadChannel",
                  "privateChannel", "menu", "menuHeld", "isacHeld", "menuRemaining", "readyChoice",
                  "demoSelected", "demoPlaying", "haptic", "volume", "brightness", "inputPrompt")
        notices = [n for n in agent["notices"] if n["id"] > session.cursor]
        if notices:
            session.cursor = notices[-1]["id"]
        # After a break, render history but don't buzz for obsolete notifications.
        now = monotonic()
        if now - session.last_seen > 5:
            notices = []
            session.offered.clear()
        for notice in notices:
            keys = notice.get("clips")
            if keys and all(k in self.clips for k in keys):
                session.offered[notice["id"]] = (now + 5, keys)
                if len(session.offered) > 12:
                    del session.offered[next(iter(session.offered))]
        session.last_seen = now
        return {**{k:agent[k] for k in fields}, "check": self.check_id(session.index),
                "playing": self.playing, "generation": self.generation, "seq": session.seq, "notices": notices,
                "voiceAvailable": "online" in self.clips}

    def button(self, index, button, event):
        key = (index, button)
        if event == "up":
            self.release(*key)
            return True
        if key not in self.held:
            field = "tx" if button == "ptt" else "isacHeld"
            if event != "down" or self.state["agents"][index].get(field):
                return False
            if not self.run(f"ptt {index} down" if button == "ptt" else f"control {index} isac-down"):
                return False
        self.held[key] = monotonic() + 2
        return True

    def action(self, index, data):
        action = data.pop("action")
        if action in ("ready", "not-ready", "voice", "menu"):
            if data.pop("check") != self.check_id(index):
                raise StaleRequest
        if action in ("create", "join"):
            party = data.pop("party")
            if not isinstance(party, str) or len(party) != 4 or not party.isascii() or not party.isdecimal() or party == "0000":
                raise ValueError
            command = f"cmd {index} {action} party channel {party}"
        elif action in ("volume", "brightness"):
            level = data.pop("value")
            if type(level) is not int or not 0 <= level <= 100:
                raise ValueError
            command = f"voice {index} {action} {level}"
        elif action in ("left", "right", "menu", "back"):
            command = f"control {index} {action}"
        elif action in ("up", "down", "hold", "isac-down", "isac-up", "isac-hold"):
            if data:
                raise ValueError
            button = "isac" if action.startswith("isac-") else "ptt"
            return {"ok": self.button(index, button, action.removeprefix("isac-"))}
        else:
            if action == "voice":
                text = data.pop("text")
                if not isinstance(text, str) or not text.isascii() or not text.isprintable() or not 1 <= len(text) <= 105:
                    raise ValueError
                phrase = text.strip().lower()
                if not phrase:
                    raise ValueError
            else:
                phrases = {"check": "initiate ready check", "ready": "ready", "not-ready": "not ready",
                           "switch": "switch to party channel", "timer": "start ten-minute party timer"}
                phrase = phrases[action]
            if phrase in ("ready", "not ready"):
                if not self.check_id(index):
                    raise StaleRequest
                command = f"cmd {index} {phrase}"
            else:
                command = f"voice {index} {phrase}"
        if data:
            raise ValueError
        return {"ok": self.run(command)}
