"""Drive the paired Wokwi simulator through Alpha's RFC2217 console."""

import argparse
from collections import deque
from contextlib import suppress
import sys
import time


ALPHA_ID = "240ac4000110"
BRAVO_ID = "240ac4000111"
DEMO = "demo.accessoryscan"
DEMO_PLAY = "HAPTIC demo effect=accessory-scan waveform=108 queued"
DEMO_STOP = "HAPTIC demo effect=accessory-scan stop queued"


def fields(line):
    return dict(word.split("=", 1) for word in line.split() if "=" in word)


class PairedPort:
    def __init__(self, port):
        self.port = port
        self.partial = bytearray()
        self.lines = {name: deque(maxlen=128) for name in ("Alpha", "Bravo")}

    def send(self, name, command):
        prefix = "bravo " if name == "Bravo" else ""
        self.port.write(f"{prefix}{command}\n".encode("ascii"))

    def read(self, name):
        if not self.lines[name]:
            chunk = self.port.read_until()
            self.partial.extend(chunk)
            if chunk.endswith(b"\n"):
                line = self.partial.decode("utf-8", errors="replace").strip()
                self.partial.clear()
                if line.startswith("BRAVO "):
                    self.lines["Bravo"].append(line.removeprefix("BRAVO "))
                elif line == "RESULT Bravo relay unavailable":
                    raise RuntimeError("Alpha could not open the virtual UART relay to Bravo.")
                else:
                    self.lines["Alpha"].append(line)
        return self.lines[name].popleft() if self.lines[name] else None


class Console:
    def __init__(self, name, port, timeout):
        self.name = name
        self.port = port
        self.timeout = timeout
        self.recent = deque(maxlen=12)

    def fail(self, message):
        tail = "\n".join(self.recent) or "(no serial output)"
        raise RuntimeError(f"{self.name}: {message}\nRecent serial output:\n{tail}")

    def send(self, command):
        self.port.send(self.name, command)

    def wait(self, prefix, forbid=None, deadline=None):
        if deadline is None:
            deadline = time.monotonic() + self.timeout
        while time.monotonic() < deadline:
            line = self.port.read(self.name)
            if line is None:
                continue
            self.recent.append(line)
            if forbid and line.startswith(forbid):
                self.fail(f"unexpected {line!r}")
            if line.startswith(prefix):
                return line
        self.fail(f"timed out waiting for {prefix!r}")

    def check(self, line, **expected):
        actual = fields(line)
        mismatches = {key: value for key, value in expected.items() if actual.get(key) != value}
        if mismatches:
            self.fail(f"expected {mismatches!r} in {line!r}")
        return actual

    def state(self, command="status", forbid=None, **expected):
        self.send(command)
        return self.check(self.wait("STATE ", forbid=forbid), **expected)

    def motor(self, running):
        deadline = time.monotonic() + self.timeout
        while time.monotonic() < deadline:
            self.send("haptic status")
            line = self.wait("HAPTIC ", deadline=deadline)
            while line.startswith("HAPTIC demo "):
                line = self.wait("HAPTIC ", deadline=deadline)
            self.check(line, address="0x5a", id="7")
            if fields(line).get("go") == str(int(running)):
                return
            time.sleep(0.05)
        self.fail(f"motor GO did not become {int(running)}")


def run_pair(alpha, bravo):
    # Check both agents before sending any PTT or channel commands.
    # A new RFC2217 connection can inherit a partial line from the VS Code terminal.
    alpha.send("")
    alpha.state(agent=ALPHA_ID)
    bravo.state(agent=BRAVO_ID)
    try:
        alpha.state("ptt up", tx="off")
        bravo.state("ptt up", tx="off")
        for console in (alpha, bravo):
            console.state("cmd channel party open", channel="party", target="open")
        bravo.send("haptic demo on")
        bravo.wait("HAPTIC demo on")
        bravo.state(DEMO, menu="demo", rx="-", led="accessory-scan", demo=DEMO)
        bravo.wait(DEMO_PLAY)
        bravo.motor(running=True)

        alpha.state("ptt down", tx="on", led="transmit")
        packet = bravo.check(bravo.wait("RADIO rx event=begin "), channel="party", target="open",
                             sender=ALPHA_ID, result="accepted")
        bravo.wait(DEMO_STOP)
        bravo.state(rx=ALPHA_ID, led="receive", demo=DEMO)
        bravo.motor(running=False)
        alpha.state("ptt up", tx="off")
        bravo.check(bravo.wait("RADIO rx event=end "), sender=ALPHA_ID, session=packet["session"],
                    result="accepted")
        bravo.wait(DEMO_PLAY)
        bravo.state(rx="-", led="accessory-scan", demo=DEMO)
        bravo.motor(running=True)
        print("PASS  Party PTT overrides Bravo's scan and motor, then both resume on release.", flush=True)

        bravo.state("cmd channel squad red", channel="squad", target="red", demo=DEMO)
        alpha.state("ptt down", tx="on", led="transmit")
        packet = bravo.check(bravo.wait("RADIO rx event=begin ", forbid=DEMO_STOP),
                             channel="party", target="open", sender=ALPHA_ID, result="filtered")
        bravo.state(forbid=DEMO_STOP, rx="-", led="accessory-scan", demo=DEMO)
        alpha.state("ptt up", tx="off")
        bravo.check(bravo.wait("RADIO rx event=end ", forbid=DEMO_STOP),
                    sender=ALPHA_ID, session=packet["session"], result="filtered")
        print("PASS  Bravo received the off-channel radio frames and kept its demo running.", flush=True)
        bravo.state("cmd channel party open", channel="party", target="open", demo=DEMO)
        print("Both agents are on party open for manual PTT.", flush=True)
    finally:
        # Release PTT even on a failing assertion so a second run starts cleanly.
        with suppress(OSError):
            alpha.send("ptt up")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--alpha-port", type=int, default=4000)
    parser.add_argument("--timeout", type=float, default=8, help="seconds to wait for each expected event")
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be positive")
    try:
        import serial
    except ImportError:
        parser.exit(1, "Install the serial client with `python -m pip install pyserial`.\n")

    try:
        with serial.serial_for_url(f"rfc2217://127.0.0.1:{args.alpha_port}",
                                   baudrate=115200, timeout=0.15) as serial_port:
            consoles = PairedPort(serial_port)
            run_pair(Console("Alpha", consoles, args.timeout), Console("Bravo", consoles, args.timeout))
    except (OSError, RuntimeError) as error:
        print(f"FAIL  {error}\nStart wokwi-pair/wokwi.toml with the rebuilt firmware and keep its tab visible.",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
