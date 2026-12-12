# Wokwi DRV2605L and coin motor

`chip-openshd-haptic` is registered next to the OpenSHD diffuser ring in the single-agent and paired Wokwi configurations. It shares the existing I²C bus on **GPIO5 SDA** and **GPIO6 SCL** and responds at **7-bit address 0x5A**. The Wokwi firmware routes its existing `Haptics::pulse()` call to a simulator-only I²C worker. The physical profile continues to use the existing haptic interface and has no simulator adapter. [OpenSHD GPIO allocation](../../design/OpenSHD-GPIO-Map.md) · [Wokwi I²C device API](https://docs.wokwi.com/chips-api/i2c)

## Try it in Wokwi

Build the Wokwi firmware, close any old simulator tab, select `firmware/wokwi.toml`, and start the simulator. The terminal acknowledges the queued command first, then the I²C result. `haptic status` confirms the virtual driver answered on the bus. If it reports `HAPTIC I2C unavailable (0x5a)`, reopen the simulator with the current diagram and configuration.

| Command | Behavior |
| --- | --- |
| `haptic status` | Read device ID, mode, RTP value, and GO over I²C |
| `voice pulse` or `haptic play 1` | Play a single click. Pulse also produces the existing ISAC cue and LED effect. |
| `haptic play 10` | Play a double click |
| `haptic heartbeat` | Play a strong click, wait 70 ms, then play a softer click |
| `haptic play 82` or `haptic play 70` | Ramp up or down |
| `haptic play 15` | Play a pulsed alert |
| `haptic play 118` | Hold a long buzz until stopped |
| `haptic rtp 64`, `haptic rtp 128`, or `haptic rtp 255` | Try low, medium, and high continuous drive |
| `haptic stop` | Clear RTP and GO, then return to internal trigger mode |
| `haptic demo on` or `haptic demo off` | Enable paired LED and haptic previews or run the LED demos with the motor muted |

Every LED demo has a finite waveform. `demo.loop` previews them in order and `demo.<effect>` repeats one. For example, `demo.accessoryscan` starts each up-and-down teal sweep with one rising vibration, and `demo.error` plays an alert. Actual PTT and incoming radio suspend demo haptics. Manual haptic playback pauses automatic vibration until you run `haptic demo on`. Use the playback commands in the table for a motor-only preview.

## Register and effect coverage

The model supports a register pointer, auto-incrementing multibyte reads and writes, and repeated-START reads. Internal trigger mode plays up to eight sequence slots. Zero ends a sequence. The upper bit marks a wait in units of 10 ms. GO clears when a finite sequence finishes, and writing zero cancels it. RTP mode drives from the RTP input register independently of GO. [TI DRV2605L datasheet, programming and register map](https://www.ti.com/lit/ds/symlink/drv2605l.pdf)

| Register | Simulated behavior |
| --- | --- |
| `0x00` | Read-only status with device ID 7 |
| `0x01` | Mode, standby, and software reset. Modes 0 and 5 drive the model. Modes 6 and 7 simulate timed diagnostic and calibration completion for software bring-up. |
| `0x02` | RTP amplitude |
| `0x03` | Library selection and high impedance. ERM libraries use the same approximate envelopes. Empty and LRA selections produce no ERM drive. |
| `0x04–0x0B` | Waveform IDs, wait slots, and sequence terminator |
| `0x0C` | Start, cancel, and completion readback |
| `0x0D–0x20` | Register storage and readback. Feedback braking disable, bidirectional input, and signed/unsigned RTP affect the model. Voltage, timing offsets, and other analog tuning registers are stored for initialization compatibility. |
| `0x21–0x22` | Read-only battery and LRA period fields return zero in this model |

Waveform IDs **1–123** are grouped into approximate envelopes for clicks, double and triple clicks, buzz, pulses, alerts, smooth hums, and ramps. ID **118** holds until stopped. IDs **124–127** are accepted as quiet steps. The heartbeat command composes two click IDs and a wait in the standard sequencer. [TI waveform library table](https://www.ti.com/lit/ds/symlink/drv2605l.pdf#page=63)

## Motor and framebuffer model

Set **Motor rated RPM** in the chip controls or set `attrs.ratedRpm` in the diagram. The default is **12,000 RPM**. The model steps acceleration, coast-down, and braking every 5 ms and renders at about 30 FPS. The eccentric rotates at 1/64 of the estimated shaft speed on screen. Housing displacement, outgoing waves, and the **STOPPED**, **LOW**, **MEDIUM**, and **HIGH** indicator follow the estimated intensity.

This is a visual and protocol model. Physical motor acceleration, vibration strength, current draw, braking, calibration, and fault response require measurements on the actual driver and motor.

## Build and test

The project includes the compiled WASM. To rebuild it with WASI SDK 34, run from `firmware/` in Git Bash. Point `wasi_sdk` at your installation.

```bash
wasi_sdk="$PWD/.local/wasi-sdk-34.0-x86_64-windows"
"$wasi_sdk/bin/clang" --target=wasm32-wasip1 -std=c11 -O2 \
  -Wall -Wextra -Werror -Wno-unused-function -nostartfiles \
  -Wl,--import-memory -Wl,--export-table -Wl,--no-entry \
  -o wokwi-chips/openshd-haptic.chip.wasm wokwi-chips/openshd-haptic.chip.c
node --test tests/openshd-haptic.test.mjs
```

The test drives the compiled WASM through the Wokwi I²C and timer callbacks and checks the framebuffer. The chip uses the vendored Wokwi C API header with its [MIT notice](LICENSE-wokwi-api.txt).
