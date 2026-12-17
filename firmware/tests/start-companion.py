"""Build the native lab and start QR pairing on a trusted private LAN."""

import argparse
from ipaddress import IPv4Address, IPv4Network
import os
from pathlib import Path
import runpy
import shutil
import socket
import subprocess
import sys


TESTS = Path(__file__).resolve().parent
BUILD = TESTS.parent / "build-host"
PRIVATE = tuple(map(IPv4Network, ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")))


def lan_address(value):
    if value:
        address = IPv4Address(value)
        if not any(address in network for network in PRIVATE):
            raise ValueError("Choose the PC's private Wi-Fi or Ethernet IPv4 address.")
        return address
    addresses = {IPv4Address(info[4][0]) for info in socket.getaddrinfo(
        socket.gethostname(), None, socket.AF_INET, socket.SOCK_STREAM)}
    candidates = sorted(ip for ip in addresses if any(ip in network for network in PRIVATE))
    if len(candidates) != 1:
        found = ", ".join(map(str, candidates)) or "none"
        raise ValueError(f"Detected private addresses ({found}). Specify --lan with the PC's Wi-Fi or Ethernet IP.")
    return candidates[0]


def build():
    # The project-local CMake environment need not contain the dashboard's OpenCV.
    # Only the build subprocesses get this PATH.
    local = TESTS.parent / ".local"
    tools = [local / "host/Lib/site-packages/cmake/data/bin", local / "host/Scripts",
             *sorted(local.glob("llvm-mingw-*/bin"), reverse=True)]
    path = os.pathsep.join([str(tool) for tool in tools if tool.is_dir()] + [os.environ["PATH"]])
    env = dict(os.environ, PATH=path)
    cmake = shutil.which("cmake", path=path)
    if not cmake:
        raise ValueError("CMake is missing. Follow the native build instructions in firmware/README.md.")
    if not (BUILD / "CMakeCache.txt").exists():
        args = [cmake, "-S", TESTS, "-B", BUILD, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release"]
        if "CXX" not in env and shutil.which("clang++", path=path):
            args.append("-DCMAKE_CXX_COMPILER=clang++")
        subprocess.run(args, env=env, check=True)
    subprocess.run([cmake, "--build", BUILD, "--target", "openshd_desktop"], env=env, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lan", help="PC IPv4 address (auto-select a single private address)")
    parser.add_argument("--port", type=int, help="Loopback developer port (default 8217 or a free port)")
    parser.add_argument("--phone-port", type=int, default=8218, help="Phone port (default 8218, 0 for a free port)")
    args = parser.parse_args()
    try:
        address = lan_address(args.lan)
        build()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Cannot start the companion: {error}\n")

    dashboard = TESTS / "party-dashboard.py"
    sys.argv = [str(dashboard), "--lan", str(address), "--phone-port", str(args.phone_port)]
    if args.port is not None:
        sys.argv.extend(["--port", str(args.port)])
    runpy.run_path(str(dashboard), run_name="__main__")


if __name__ == "__main__":
    main()
