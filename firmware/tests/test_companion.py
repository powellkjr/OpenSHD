"""Exercise both HTTP listeners against a real desktop lab on loopback."""
import base64
from concurrent.futures import ThreadPoolExecutor
import json
import runpy
import subprocess
import sys
import threading
import time
import unittest
from unittest.mock import patch
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

import cv2
import numpy as np

HERE = Path(__file__).resolve().parent
dashboard = runpy.run_path(str(HERE / "party-dashboard.py"))


def post(url, data, token=""):
    request = Request(url, json.dumps(data).encode(), {
        "Content-Type": "application/json", "Authorization": "Bearer " + token,
    })
    with urlopen(request, timeout=3) as response:
        return json.load(response)


class Pack(unittest.TestCase):
    def test_corrupt_audio(self):
        from hashlib import sha256
        from tempfile import TemporaryDirectory
        from voice_pack import load_pack
        with TemporaryDirectory() as temp:
            root = Path(temp)
            self.assertEqual(load_pack(root), {})
            data = b"\x20\x00"
            manifest = {"format": "openshd.pcm16le.mono.16000.v1",
                        "sha256": dict.fromkeys(("online", "d0", "other"), sha256(data).hexdigest())}
            (root / "pack.json").write_text(json.dumps(manifest))
            for key in manifest["sha256"]:
                (root / (key + ".raw")).write_bytes(data)
            (root / "d0.raw").write_bytes(b"\x10\x00")
            self.assertEqual(load_pack(root), {"online": data})


class Phones(unittest.TestCase):
    def setUp(self):
        binary = HERE.parent / "build-host" / ("openshd_desktop.exe" if sys.platform == "win32" else "openshd_desktop")
        native = self.enterContext(subprocess.Popen([binary], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                                     text=True, encoding="utf-8"))
        self.addCleanup(native.terminate)
        server = self.enterContext(dashboard["DashboardServer"](0, native))
        self.admin = f"http://127.0.0.1:{server.server_port}"
        self.phone = self.enterContext(server.companion("127.0.0.1", 0))
        self.server = server
        threading.Thread(target=server.serve_forever, daemon=True).start()
        self.addCleanup(server.shutdown)

    def invite(self, index):
        invite = post(self.admin + "/invite", {"index": index})
        image = invite["qr"]
        png = np.frombuffer(base64.b64decode(image), np.uint8)
        url = cv2.QRCodeDetector().detectAndDecode(cv2.imdecode(png, 0))[0]
        self.assertTrue(url.startswith(self.phone + "/#"))
        self.assertEqual(url, invite["url"])
        return url.split("#")[1]

    def pair(self, index):
        return post(self.phone + "/pair", {"code": self.invite(index)})["token"]

    def state(self, token):
        return post(self.phone + "/state", {}, token)

    def action(self, token, name, **kwargs):
        state = self.state(token)
        payload = {"action": name, "seq": state["seq"], "generation": state["generation"], **kwargs}
        return post(self.phone + "/action", payload, token)

    def test_voice_playback(self):
        admin = lambda command: post(self.admin + "/command", {"command": command})
        admin("pause")
        pcm = b"\x00\x40" * 16000
        self.server.node.clips = {"online": pcm}
        a, b = self.pair(0), self.pair(1)
        with self.assertRaises(HTTPError) as error:
            post(self.phone + "/clip", {"id": "online"})
        self.assertEqual(error.exception.code, 403)
        with self.assertRaises(HTTPError) as error:
            post(self.phone + "/clip", {"id": "../pack.json"}, a)
        self.assertEqual(error.exception.code, 404)
        request = Request(self.phone + "/clip", b'{"id":"online"}', {
            "Content-Type": "application/json", "Authorization": "Bearer " + a})
        with urlopen(request, timeout=3) as response:
            self.assertEqual(response.read(), pcm)
        self.assertTrue(self.action(a, "voice", text="status", check=None)["ok"])
        state = self.state(a)
        self.assertTrue(state["voiceAvailable"])
        notice = next(n for n in state["notices"] if n.get("phrase") == "system.online")
        self.assertEqual(notice["clips"], ["online"])
        start = lambda token: self.action(token, "playback", id=notice["id"], on=True)["ok"]
        self.assertFalse(start(b))
        self.assertTrue(start(a))
        self.assertFalse(start(a))
        time.sleep(.16)
        agents = admin("state")["agents"]
        self.assertGreater(agents[0]["envelope"], 0)
        self.assertTrue(agents[0]["playingAudio"])
        self.assertFalse(agents[1]["playingAudio"])
        self.action(a, "down")
        time.sleep(.15)
        self.assertFalse(admin("state")["agents"][0]["playingAudio"])
        self.action(a, "up")
        self.server.node.clips = {}
        self.assertFalse(self.state(a)["voiceAvailable"])

    def test_three_member_workflow(self):
        admin = lambda command: post(self.admin + "/command", {"command": command})
        admin("pause")
        a, b = self.pair(1), self.pair(2)
        self.assertTrue(admin("cmd 0 create party channel 0217")["ok"])
        admin("advance 1300")
        for phone in (a, b):
            self.assertTrue(self.action(phone, "voice", text="join party channel 0217", check=None)["ok"])
        admin("advance 2800")
        for phone in (a, b):
            self.assertEqual(len(self.state(phone)["members"]), 3)
            self.assertTrue(self.action(phone, "switch")["ok"])
        admin("cmd 0 switch to party channel")
        admin("cmd 0 start ten-minute party timer")
        admin("cmd 0 initiate ready check")
        snapshot = admin("advance 1500")
        self.assertEqual(snapshot["agents"][3]["timer"], 0)
        self.assertFalse(snapshot["agents"][3]["members"])
        for phone in (a, b):
            state = self.state(phone)
            self.assertLess(abs(state["timer"] - snapshot["agents"][0]["timer"]), 200)
            self.assertTrue(state["checking"])
        self.action(a, "voice", text="ready", check=self.state(a)["check"])
        self.action(b, "menu", check=self.state(b)["check"])
        admin("advance 1500")
        for phone in (a, b):
            state = self.state(phone)
            self.assertFalse(state["checking"])
            notices = [n["text"] for n in state["notices"]]
            self.assertEqual(notices.count("Ready check complete. All agents ready."), 1)
            self.assertEqual(self.state(phone)["notices"], [])
        self.action(a, "down")
        snapshot = admin("advance 500")
        self.assertEqual(self.state(b)["effect"], "receive")
        self.assertNotEqual(snapshot["agents"][3]["effect"], "receive")
        admin("network 40 100 0 0")
        self.action(a, "up")
        admin("advance 2000")
        self.assertNotEqual(self.state(b)["effect"], "receive")
        self.assertTrue(self.state(b)["timer"])

    def test_controls_and_limits(self):
        token = self.pair(1)
        for name in ("menu", "isac-down", "right", "left", "isac-up", "back"):
            args = {"check": None} if name == "menu" else {}
            self.assertTrue(self.action(token, name, **args)["ok"])
            if name == "isac-down":
                self.assertTrue(self.state(token)["isacHeld"])
        for name in ("brightness", "volume"):
            self.assertTrue(self.action(token, name, value=47)["ok"])
            self.assertEqual(self.state(token)[name], 47)
            with self.assertRaises(HTTPError):
                self.action(token, name, value=101)
        for phrase in ("reset", "change agent id 9876", "advance 500", "ptt 2 down"):
            self.assertFalse(self.action(token, "voice", check=None, text=phrase)["ok"])
        with self.assertRaises(HTTPError):
            self.action(token, "voice", check=None, text="status\nreset")
        with patch("companion.monotonic", return_value=time.monotonic() + 2):
            for _ in range(24):
                self.action(token, "right")
            with self.assertRaises(HTTPError) as limited:
                self.action(token, "right")
            self.assertEqual(limited.exception.code, 429)

    def test_session_boundaries(self):
        token = self.pair(1)
        state = self.state(token)
        payload = {"action": "right", "generation": state["generation"], "seq": state["seq"]}
        self.assertTrue(post(self.phone + "/action", payload, token)["ok"])
        with self.assertRaises(HTTPError) as replay:
            post(self.phone + "/action", payload, token)
        self.assertEqual(replay.exception.code, 409)
        with self.assertRaises(HTTPError):
            self.action(token, "left", index=0)
        code = self.invite(2)
        with patch("companion.monotonic", return_value=time.monotonic() + 7210):
            for path, body in [("/pair", {"code": code}), ("/state", {})]:
                with self.assertRaises(HTTPError) as expired:
                    post(self.phone + path, body, token)
                self.assertEqual(expired.exception.code, 403)

    def test_concurrent_and_reconnect(self):
        a, b = self.pair(1), self.pair(2)
        with ThreadPoolExecutor(max_workers=2) as pool:
            results = list(pool.map(lambda t: self.action(t, "volume", value=35 if t == a else 80), (a, b)))
        self.assertTrue(all(r["ok"] for r in results))
        self.assertEqual((self.state(a)["volume"], self.state(b)["volume"]), (35, 80))
        self.assertTrue(self.action(a, "isac-down")["ok"])
        self.assertTrue(self.action(b, "down")["ok"])
        # Deliver the in-flight PTT frame before testing stale notice suppression.
        post(self.admin + "/command", {"command": "pause"})
        post(self.admin + "/command", {"command": "advance 100"})
        with patch("companion.monotonic", return_value=time.monotonic() + 6):
            self.assertFalse(self.state(a)["isacHeld"])
            self.assertFalse(self.state(b)["tx"])
            self.assertFalse(self.state(a)["notices"])

    def test_request_validation(self):
        token = self.pair(0)
        for headers, payload, status in [
            ({"Origin": "http://other.invalid"}, b"{}", 403),
            ({"Host": "other.invalid"}, b"{}", 403),
            ({"Content-Type": "text/plain"}, b"{}", 400),
            ({}, b" " * 2049, 400),
            ({"Authorization": token}, b"{}", 403),
        ]:
            request = Request(self.phone + "/state", payload, {
                "Content-Type": "application/json", "Authorization": "Bearer " + token, **headers})
            with self.assertRaises(HTTPError) as error:
                urlopen(request, timeout=3)
            self.assertEqual(error.exception.code, status)

    def test_two_phones(self):
        admin = lambda command: post(self.admin + "/command", {"command":command})
        admin("navigation 217")
        a, b = self.pair(0), self.pair(2)
        state = lambda token: post(self.phone + "/state", {}, token)
        action = self.action
        before = admin("state")["time"]
        time.sleep(.2)
        self.assertGreater(admin("state")["time"], before)
        self.assertTrue(action(a, "check")["ok"])
        admin("advance 500")
        current = state(b)["check"]
        self.assertTrue(current)
        self.assertTrue(action(b, "not-ready", check=current)["ok"])
        admin("advance 500")
        self.assertEqual([m["ready"] for m in state(a)["members"]], [1, 2])
        self.assertTrue(action(b, "ready", check=current)["ok"])
        admin("advance 500")
        self.assertFalse(state(a)["checking"])
        action(a, "check")
        admin("advance 500")
        with self.assertRaises(HTTPError):
            action(b, "ready", check=current)
        frozen = admin("pause")["time"]
        self.assertTrue(admin("ptt 0 down")["ok"])
        self.assertFalse(action(a, "down")["ok"])
        action(a, "up")
        self.assertEqual(state(a)["effect"], "transmit")
        self.assertEqual(admin("ptt 0 up")["time"], frozen)
        admin("play")
        self.assertTrue(action(a, "down")["ok"])
        self.assertFalse(admin("ptt 0 up")["ok"])
        admin("advance 150")
        self.assertEqual(state(b)["effect"], "receive")
        time.sleep(2.3)
        self.assertNotEqual(state(a)["effect"], "transmit")
        for url, payload in [("/command", {"command":"reset"}), ("/invite", {"index":0}),
                             ("/action", {"action":"check","index":0}), ("/action", {"action":"reset"})]:
            with self.assertRaises(HTTPError):
                post(self.phone + url, payload, b)
        post(self.admin + "/revoke", {"index":0})
        with self.assertRaises(HTTPError):
            state(a)
        self.assertEqual(state(b)["id"], "3904")

    def test_pair_once(self):
        code = self.invite(0)
        token = post(self.phone + "/pair", {"code": code})["token"]
        with self.assertRaises(HTTPError) as error:
            post(self.phone + "/pair", {"code": code})
        self.assertEqual(error.exception.code, 403)
        state = post(self.phone + "/state", {}, token)
        self.assertEqual(state["id"], "2462")
        self.assertNotIn("agents", state)
        self.assertNotIn("events", state)

    def test_replacement_and_reset(self):
        first = self.pair(2)
        second = self.pair(2)
        with self.assertRaises(HTTPError):
            post(self.phone + "/state", {}, first)
        post(self.admin + "/command", {"command": "scenario 217"})
        previous = post(self.phone + "/state", {}, second)["check"]
        self.assertTrue(previous)
        post(self.admin + "/command", {"command": "scenario 217"})
        with self.assertRaises(HTTPError):
            self.action(second, "ready", check=previous)
        self.assertEqual(post(self.phone + "/state", {}, second)["members"][2]["ready"], 0)


if __name__ == "__main__":
    unittest.main()
