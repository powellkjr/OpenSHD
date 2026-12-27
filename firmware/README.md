# OpenSHD firmware development

The firmware uses the ESP32-S3 N16R8 configuration from [architecture v0.4](../design/OpenSHD-Architecture-Update-v0.4.md) and the [GPIO map](../design/OpenSHD-GPIO-Map.md). The Wokwi board has 16 MB flash and 8 MB octal PSRAM.

## Install and build

Use ESP-IDF **v5.5.6**, Git, and Python 3. For Wokwi, install [Wokwi for VS Code](https://docs.wokwi.com/vscode/getting-started) and complete its license setup. The paired circuit requires extension version 5.0.0 or newer. For headless tests, install the [Wokwi CLI](https://docs.wokwi.com/wokwi-ci/cli-installation) and set `WOKWI_CLI_TOKEN` using your Wokwi CI dashboard. Keep the token outside the repository.

In Git Bash on Windows, install the ESP-IDF tools once. Set `idf_dir` to the directory you want to use, or point it to your existing v5.5.6 installation and skip the clone and install commands. [ESP-IDF v5.5.6 release](https://github.com/espressif/esp-idf/releases/tag/v5.5.6)

```bash
idf_dir="$HOME/esp/esp-idf-v5.5.6"
mkdir -p "$(dirname "$idf_dir")"
git clone --branch v5.5.6 --recursive https://github.com/espressif/esp-idf.git "$idf_dir"
OPENSHD_IDF_INSTALL="\"$(cygpath -aw "$idf_dir/install.bat")\"" \
  MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c 'set MSYSTEM=&& call %OPENSHD_IDF_INSTALL% esp32s3'
```

From the repository root, define the build command and build the Wokwi profile. Git Bash invokes Espressif's native Windows launcher in a subprocess. The Wokwi config loads the bootloader, partition table, and application from the generated flash arguments.

```bash
idf_build() {
  OPENSHD_IDF_EXPORT="\"$(cygpath -aw "$idf_dir/export.bat")\"" \
    MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c "set MSYSTEM=&& call %OPENSHD_IDF_EXPORT% && idf.py $*"
}

cd firmware
idf_build -B build -D SDKCONFIG=sdkconfig.wokwi \
  -D 'SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.wokwi' build
```

Build the physical profile from `firmware/` in the same ESP-IDF environment. It uses the same application core, GPIO controls, LED ring, SD mount, and ESP-NOW adapter. The optional physical ES8311, ESP-SR, battery gauge, haptics, and Flipper drivers are integration points. Simulator event injection is disabled in this profile.

```bash
idf_build -B build-physical -D SDKCONFIG=sdkconfig.physical build
```

Build the A16 PCB profile from `firmware/`. The TCA9534 at 0x20 supplies the three active-low buttons in one read every 10 ms. The existing 20 ms debounce applies to fresh samples. After 50 ms without a successful sample, firmware releases PTT and requires an observed button release before rearming. Encoder A/B continue to use GPIO12/13.

```bash
idf_build -B build-a16 -D SDKCONFIG=sdkconfig.a16 \
  -D 'SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.a16' build
```

The A16 GPIO15 pixel uses orange for active PTT transmit and cyan for incoming radio. It overlays a red double pulse every five seconds after three consecutive BQ25798 readings at or below 6.60 V while the charger is inactive. The warning clears at 6.90 V, during active charging, or after three seconds without a valid reading. These are provisional 2S pack-voltage thresholds for the status LED. Spoken battery percentage still needs a fuel gauge. USB and Flipper traffic indicators can be driven by their future application data adapters. The amber USB-C charge light is driven by the charger and needs no firmware.

## Run the simulator

Open `firmware/` in VS Code and run **Wokwi: Start Simulator**. If prompted, select `wokwi.toml` in `firmware/`. Wait for `OpenSHD ready` in the serial monitor. The single-board circuit connects the following parts.

| Wokwi part | ESP32-S3 GPIO |
| --- | --- |
| 16-pixel WS2812 diffuser ring data | 11 |
| KY-040 CLK / DT / click | 12 / 13 / 14 |
| Active-low PTT / ISAC | 4 / 15 |
| microSD SPI SCK / MOSI / MISO / CS | 39 / 40 / 41 / 42 |

Hold PTT to transmit a talk-state event. A rising red band on the left indicates transmit. A falling green band on the right indicates receive. Press ISAC at Home to start listening. Click the encoder to open the menu wheel for three seconds. Left goes to the previous option and Right goes to the next. Turning resets the window and rotates the highlighted option to the top. Click again to choose it, or hold Menu for 600 ms to go back one level. The menu returns to Home on timeout. Press ISAC in the menu to hear the highlighted item. Hold it while turning to hear each new selection. The ring shows the current channel, volume, or simulated low-battery state while idle. The virtual ring uses an always-on supply. GPIO21 LED power control remains a production proposal.

From Home, turn the encoder to switch between joined channels. The wheel puts the active channel at the top and dims the others. A switch flashes briefly, then holds solid until the wheel closes after 1.6 seconds without a turn. With one joined channel, turning shows a solid ring once selected. With none, turning leaves the idle display and PTT route as they are. Open Party and Squad appear in the dashboard as `P0000` and `S0000`. ISAC says “open” for those routes and gives the channel number for nonzero routes. Open is available for PTT and excluded from the wheel.

To try all three in Wokwi, enter `voice channel party patrol`, `voice channel squad red`, and `voice channel private 240ac4000111` in the terminal, then use the left and right arrows with the canvas focused. Use Down to open or select in the menu. The ring shows menu selection and the terminal reports remaining menu time as `menu_ms`.

In the desktop dashboard, select **Load navigation scenario** with seed **217**. Agent **2462** shares Squad **S8456** with **8121**, Party **P0217** with **3904**, and Private **A6408** with **6408**. Focus an agent card to use Left, Right, Down for Menu, and Up for ISAC. Each card uses the same continuous diffuser display and shows the channel IDs below the agent name. The Menu button stays highlighted during the countdown. The dashboard advances simulated time during active navigation so the flash and menu timeout can run while Play is paused.

The command field accepts prefixed four-digit IDs, including `channel squad S8456` and `join party channel P0217`. From agent 2462, use `channel private A6408` to address agent 6408. On agent 6408, use `channel private A2462` for the return route. Each agent sees the other agent's ID.

The single-board and paired diagrams hide wire traces so the simulated controls and displays stay clear. The stock-ring fallback shows the circuit wiring for the parts it includes. See [the Wokwi diffuser ring guide](wokwi-chips/README.md) for display controls, WASM builds, timing tests, and the fallback. If the old circuit is still visible, close its simulator tab and select the current `wokwi.toml` before starting again.

See the [DRV2605L and coin motor guide](wokwi-chips/HAPTIC.md) for the simulated haptic controls, I²C register coverage, and WASM build instructions.

Party has List, Create, Join, Leave, Switch, Status, and Ready Check. Squad has List, Create, Join, Leave, and Switch. Squad membership uses shared numbered PTT routes announced by nearby agents. Agents has List, Change ID, and Block. Change ID advertises a session alias while the radio keeps its device identity. Block filters incoming PTT and private calls to that agent locally. Enter `unblock agent <ID>` to reverse it. Aliases and blocks reset on reboot.

List Parties includes your current party even when you are its leader. During a ready check, the left half of the ring shows four party slots from top to bottom, adding slots for larger parties. Empty slots stay dark. Submitted states are green for Ready, red for Not ready, and amber for pending. Left and Right swap the options on the right half so green on top means **Ready** and amber on top means **Not ready**. A short Menu press submits the top option. Channel selection resumes when the check ends. The dashboard advances time during the check so responses and the timeout work while Play is paused.

In Demos, choose a category and effect to repeat it, or select Demo loop to cycle through the catalog. Short-press Menu to pause or resume the selected demo. Hold Menu to return to Demos. Turn the encoder to exit the demo and return to channel selection. The serial `back` command performs the same action as holding Menu. Actual PTT or incoming radio traffic takes priority over the preview. See the [animation catalog, simulator commands, and firmware interface](LED-ANIMATIONS.md).

To check that Wokwi picked up the updated build, enter `anim.status` in its serial monitor and look for `ANIM engine=1`. If the command is missing, stop the simulator, select `firmware/wokwi.toml`, and start it again after building the Wokwi profile. Keep the simulator tab visible while using the serial port. [Wokwi ESP-IDF build and reload](https://docs.wokwi.com/vscode/esp-idf) · [Wokwi project configuration](https://docs.wokwi.com/vscode/project-config)

With the Wokwi diagram focused, hold **Space** for PTT and press **Up** for ISAC. **Left** steps backward, **Right** steps forward, and **Down** clicks the menu. The legend is above the circuit. You can also type `turn cw`, `turn ccw`, and `click` in the serial monitor. [Wokwi pushbutton shortcuts](https://docs.wokwi.com/parts/wokwi-pushbutton#defining-a-keyboard-shortcut)

To remap a button, edit its `attrs.key`, visible label, and the legend in `diagram.json`, then restart the simulation. In the paired circuit, Alpha uses the same keys and Bravo uses **O** for PTT, **U** for ISAC, and **J/K/L** for previous/menu/next. The three virtual menu buttons per board use GPIO1, GPIO16, and GPIO2 in the Wokwi profile.

Enter commands one line at a time in the simulator's serial monitor at 115200 baud. Use `status` for the current state and `help` for syntax.

The terminal prints an `INPUT` line for each encoder step and each press or release of PTT, ISAC, and encoder click. Each line includes the resulting menu, channel, target, volume, and transmit and receive state. The simulator's serial shortcuts print the same feedback.

Spoken feedback appears as `ISAC says: <message>` in the same terminal. For example, `voice battery` reports the current percentage and charging state. The `AUDIO` line still records which cue and asset were selected.

| Serial input | Effect |
| --- | --- |
| `voice pulse` or `cmd pulse` | Run the local skill through the shared dispatcher and log an audio cue and haptic pulse |
| `voice battery`, `voice accessory`, `voice status` | Run local status commands |
| `voice channel squad red` | Select the named squad and add Squad to the wheel |
| `voice channel private 240ac4000111` | Select a peer by agent ID and add Private to the encoder's channel cycle |
| `cmd volume 35` | Set volume from 0 to 100 |
| `battery 12 discharging` | Set battery state. A transition to 15% or less while discharging raises one alert |
| `battery 95 charging` or `battery absent` | Set charging state or remove the simulated gauge |
| `accessory attach` or `accessory detach` | Set optional Flipper presence and emit an accessory event |
| `rx begin party open demo 1` | Inject PTT from agent `demo` in session 1. Select `party open` first |
| `rx end party open demo 1` | End the matching injected session. A session also expires after 1.2 seconds without a refresh |
| `ptt down` / `ptt up`, `isac`, `click`, `turn cw` / `turn ccw` | Exercise controls by serial command |

`voice` supplies a recognized phrase, and `cmd` supplies typed input to the same dispatcher. Audio and haptics emit log events. Battery and Flipper adapters supply injectable state. The ESP-NOW prototype exchanges PTT start, refresh, and stop frames. Microphone capture, voice streaming, and codec playback are future integration work.

### Run two virtual agents

Stop the single-board simulation. Run **Wokwi: Select Config File** and choose `wokwi-pair/wokwi.toml`, then start the simulator. Both agents run the same firmware image. Alpha has the SD part and agent ID `240ac4000110`. Bravo boots without a card and uses `240ac4000111`. The combined diagram uses Wokwi's shared virtual Wi-Fi radio. [Wokwi multi-board and serial configuration](https://docs.wokwi.com/vscode/project-config) · [Wokwi ESP-NOW](https://docs.wokwi.com/guides/esp32-wifi#esp-now)

Check that the canvas shows two ESP32 boards. You only need Alpha's terminal or RFC2217 port `4000`. In that terminal, enter `status` for Alpha or `bravo status` for Bravo. Bravo's output appears with a `BRAVO` prefix. The paired diagram connects Alpha's simulator-only UART on GPIO17/18 to Bravo's console; both agents still exchange PTT frames over ESP-NOW.

With the paired simulator running and its tab visible, run the regression check from `firmware/` in a separate Git Bash window.

```bash
python -m pip install pyserial
python tests/wokwi-pair-smoke.py
```

The check sends PTT commands to Alpha and reads Bravo's actual ESP-NOW receive results through the virtual UART relay. With both agents on `party open`, it checks Alpha's transmit state, Bravo's receive indicator, and the virtual motor's GO register. Releasing PTT must deliver an accepted end frame and restore Bravo's Accessory Scan and vibration. After Bravo switches to `squad red`, it must report Alpha's frames as filtered and keep scanning. Expect two `PASS` lines. The check sets both agents' channels and starts Bravo's demo, so use it in a simulator session where those state changes are welcome.

After a successful run, both agents are back on `party open` for manual PTT. With the simulator canvas focused, hold **Space** to transmit from Alpha or **O** to transmit from Bravo. You can also hold either green PTT button. The sender sweeps red up the left half, the receiver sweeps green down the right half, and both return to their prior animations on release. **ISAC** starts the teal Listening animation for voice commands. To repeat the filtering check manually, enter `bravo cmd channel squad red` and transmit from Alpha. To test private addressing separately, enter `cmd channel private 240ac4000111` followed by `bravo cmd channel private 240ac4000110`. Private is an application routing filter over unencrypted broadcast frames. Test with synthetic traffic.

### Test an SD voice pack

Place a `voice/manifest.txt` at the root of the simulated card and put clips next to the manifest. With the CLI, pass the directory containing `voice/` using `--sdcard`. The app mounts the card and reads the manifest at boot. [Wokwi CLI SD card support](https://docs.wokwi.com/wokwi-ci/cli-usage)

```text
version=1
language=en
codec=pcm_s16le
sample_rate=16000
ready=welcome.raw
pulse=pulse.raw
```

Use mono 16-bit little-endian PCM at 16 kHz with lowercase `.raw` filenames. Optional fields are `attribution` and `license`. Supported cue IDs are `ready`, `channel`, `battery`, `low_battery`, `pulse`, `accessory`, `unavailable`, `incoming`, `compass`, `gesture`, `party` and `menu`. The simulator logs the resolved file for an available SD cue, a built-in cue ID for common events, or a generic beep ID. These IDs exercise playback selection. The starter firmware ships no audio recordings.

See the [ISAC vocabulary review](ISAC-VOCABULARY.md) for proposed phrase IDs, wording and composition rules. The [Voice B preview](MOBILE-COMPANION.md#voice-b-preview) plays a subset in paired browsers. Those phrase IDs are not version 1 manifest keys.

The single-board and paired diagrams also include the [orientation sensor model and compass commands](ORIENTATION.md). Use the [four-agent desktop dashboard](PARTY-WORKFLOWS.md) to exercise party membership, timers and ready checks with controlled time and network conditions.

To [pair phones by QR code](MOBILE-COMPANION.md), run `python firmware/tests/start-companion.py` from the repository root on a trusted private LAN. The launcher builds the desktop target and prints the developer and phone addresses. In this mode the PC owns the simulation clock. Pause freezes automatic advancement even during menu navigation and ready checks.

## Run tests

### Native desktop tests

Install a native C++17 compiler and CMake 3.22 or newer. On Windows from Git Bash, put a compiler such as [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases) and Ninja on `PATH`. Run from `firmware/` in a fresh Git Bash session.

```bash
cmake -S tests -B build-host -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

The tests cover dispatch, menu transitions, voice-pack fallback, operation without optional hardware, wire-format parsing, and routing among three in-process agents.

### Wokwi circuit and smoke test

Run from `firmware/` after building the Wokwi profile. The single-board smoke scenario checks feedback from the ISAC, PTT, and virtual menu buttons. It also exercises voice, battery, accessory, and receive injection. Run the paired regression check above against the active VS Code simulator to exercise the two-agent radio path.

```bash
wokwi-cli lint --offline --warnings-as-errors .
wokwi-cli lint --offline --warnings-as-errors wokwi-pair
wokwi-cli . --scenario tests/wokwi-smoke.yaml --timeout 30000
```

Simulator and desktop results cover software behavior. Physical GPIO timing, audio, charging and battery behavior, haptic strength, accessory compatibility, and RF performance require bench validation.
