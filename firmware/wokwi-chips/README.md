# OpenSHD diffuser ring for Wokwi

The single-agent and paired Wokwi configurations use `chip-openshd-ring`. It receives the existing GPIO11 WS2812B stream, decodes pixels in green-red-blue order, and paints a circular band through the Wokwi framebuffer API. The default remains 16 physical LED positions. The 512 angular samples model the appearance of the diffuser. [Wokwi framebuffer API](https://docs.wokwi.com/chips-api/framebuffer)

## Load the current diagram

Open the `firmware/` folder in VS Code. Close the older **Wokwi Simulator** tab. Run **Wokwi: Select Config File** and select `firmware/wokwi.toml` (shown as `wokwi.toml` when open from the firmware folder). Then run **Wokwi: Start Simulator**. The right side of the new canvas has the diffuser ring, ISAC, PTT, menu controls, and key legend. A firmware reload can refresh the binary while the existing simulator tab still shows its earlier circuit. Starting a fresh simulation loads the saved diagram and chip registration. [Wokwi project configuration](https://docs.wokwi.com/vscode/project-config)

For the same circuit with the original Wokwi ring, select `wokwi-stock/wokwi.toml` and start the simulator. For two agents with diffuser rings, select `wokwi-pair/wokwi.toml`.

## Configure the ring

Select the chip in the running diagram to adjust its controls, or set the numeric values in the part's `attrs` in `diagram.json` before launching.

| Attribute | Default | Meaning |
| --- | ---: | --- |
| `ledCount` | 16 | Number of decoded LED positions, from 1 to 64. Set it to the firmware's configured ring count. |
| `mode` | 2 | 0 shows raw LED dots, 1 shows solid wedge segments, and 2 blends the diffuser. |
| `diffusion` | 100 | Percent of each center-to-center interval used to blend adjacent colors in mode 2. At 0, colors meet at the midpoint. At 100, they blend across the whole interval. |
| `innerDiameter` | 116 | Inside diameter in pixels within the 192 × 192 framebuffer. |
| `outerDiameter` | 172 | Outside diameter in pixels, limited to 188. The inside diameter is limited to four pixels less than the outside diameter. |
| `rotation` | 0 | Angle of LED 0 in degrees clockwise from 12 o'clock. |
| `clockwise` | 1 | 1 places subsequent LEDs clockwise, and 0 reverses the order. |

Each LED lies at the center of its own wedge. The interval from the last LED back to LED 0 blends the same way as every other interval. The controls affect the display and decoder model. GPIO11, the firmware's transmitted pixel count, and production behavior come from the firmware profile.

Try `demo.standby` for a solid color, `demo.receive` for a rotating comet, `demo.startup` for progressive fill, or `demo.lowbattery` for changing brightness.

## Build and test

The compiled WASM is checked into the simulator project. To rebuild it, install WASI SDK and run the following from `firmware/` in Git Bash. Set `wasi_sdk` to its installation directory. This command was tested with WASI SDK 34.

```bash
wasi_sdk="$PWD/.local/wasi-sdk-34.0-x86_64-windows"
"$wasi_sdk/bin/clang" --target=wasm32-wasip1 -std=c11 -O2 \
  -Wall -Wextra -Werror -Wno-unused-function -nostartfiles \
  -Wl,--import-memory -Wl,--export-table -Wl,--no-entry \
  -o wokwi-chips/openshd-ring.chip.wasm wokwi-chips/openshd-ring.chip.c
node --test tests/openshd-ring.test.mjs
```

The test runs the actual WASM under a host that supplies Wokwi's pin, timer, attribute, and framebuffer calls. It derives the input timing from the ESP-IDF source. At 10 MHz, bit 0 uses 400 ns high and 800 ns low, and bit 1 uses 800 ns high and 400 ns low. The decoder latches after at least 50 µs low. A 16-pixel transmission takes about 461 µs, leaving ample reset time at the firmware's 20 ms frame interval. Tests sample the rendered RGBA pixels for solid colors, single LEDs, contrasting neighbors across the seam, rotating comets, fills, brightness, and display controls.

The vendored C API header comes from Wokwi's inverter-chip example and retains its MIT notice in [LICENSE-wokwi-api.txt](LICENSE-wokwi-api.txt). [API header source](https://github.com/wokwi/inverter-chip/blob/main/src/wokwi-api.h) · [Wokwi WASM build guide](https://docs.wokwi.com/guides/custom-chips-to-wasm)
