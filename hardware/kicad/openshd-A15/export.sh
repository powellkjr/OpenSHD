#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
cli="${KICAD_CLI:-/c/Program Files/KiCad/9.0/bin/kicad-cli.exe}"
mkdir -p build faceplate/build
export_board() {
  "$cli" pcb export "$1" --force --subst-models --user-origin 140x120mm -o "$2" "${@:3}"
}
export_board step models/FaceAssembly.step faceplate/faceplate.kicad_pcb
cp models/FaceAssembly.step build/A15-daughterboard.step
export_board step build/A15-main.step --component-filter 'BT*,C*,D*,FB*,J*,L*,M1,R*,SW*,U*,Y*' openshd.kicad_pcb
for format in step stl; do
  export_board "$format" "build/A15-assembly.$format" openshd.kicad_pcb
done

