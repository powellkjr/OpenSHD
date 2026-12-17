"""Local development voice pack. Only named, verified PCM assets are served."""
from hashlib import sha256
import json
from pathlib import Path

LAB = Path(__file__).resolve().parents[1] / ".local" / "voice-lab"
PACK = LAB / "pack-b"
RATE = 16000
CLIPS = {
    "online": "Isaac online.",
    "joined": "Joined party.",
    "created_prefix": "Party.",
    "created_suffix": "Created.",
    "party": "Party channel.",
    "squad": "Squad channel.",
    "private": "Private channel.",
    "open": "Open.",
    "check_prefix": "Ready check started by agent.",
    "check_complete": "All agents ready.",
    "check_timeout": "Ready check timed out.",
    "timer_started": "Ten-minute party timer started.",
    "timer_warning": "One minute remaining.",
    "battery_low": "Battery low.",
    "percent": "Percent remaining.",
}
for number, word in enumerate("Zero One Two Three Four Five Six Seven Eight Nine Ten Eleven Twelve Thirteen Fourteen Fifteen".split()):
    CLIPS[("d" if number < 10 else "n") + str(number)] = word + "."


def load_pack(directory=PACK):
    try:
        manifest = json.loads((directory / "pack.json").read_text(encoding="utf8"))
        if not isinstance(manifest, dict) or manifest.get("format") != "openshd.pcm16le.mono.16000.v1":
            return {}
        hashes = manifest["sha256"]
        if not isinstance(hashes, dict):
            return {}
    except (OSError, ValueError, KeyError):
        return {}
    clips = {}
    for key in CLIPS:
        try:
            path = directory / (key + ".raw")
            if path.stat().st_size > RATE * 12:
                continue
            data = path.read_bytes()
            if data and len(data) % 2 == 0 and sha256(data).hexdigest() == hashes.get(key):
                clips[key] = data
        except OSError:
            continue
    return clips
