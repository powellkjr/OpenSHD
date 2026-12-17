# OpenSHD mobile companion

## Phase 1 · PC control node

The PC runs the shared native simulator. Each phone controls one existing agent in a browser. PTT simulates radio state and ring effects. It does not capture audio. No ESP32, Wokwi or cloud service is needed.

Use a trusted private network. This prototype uses unencrypted HTTP. Anyone who obtains a fresh code can claim that agent, and a captured session token can be reused. Keep codes private. Do not forward the port to the internet.

### Start in Git Bash

From the repository root, run the launcher below. It uses the [native build tools](README.md#native-desktop-tests), rebuilds the desktop executable as needed, and selects the PC's private IPv4 address when there is exactly one. The regular Python environment needs OpenCV with QR encoding. If missing, install it once with `python -m pip install opencv-python-headless`.

```bash
python firmware/tests/start-companion.py
```

If multiple network adapters are present, use `ipconfig` and pass the PC's address, for example `python firmware/tests/start-companion.py --lan 192.168.1.50`. For desktop-only use, run `python firmware/tests/party-dashboard.py` directly. The dedicated companion launcher explicitly enables LAN access.

1. Open the printed **desktop dashboard** URL on the PC. Only the phone listener binds to the chosen address, on TCP 8218 by default. Use `--phone-port 0` for a free port.
2. Select **Load navigation scenario** with seed **217**. Under Agent **2462**, choose **Add agent**. Scan the QR code on a phone, click the URL to open a separate desktop tab, or use **Copy link**. Each invitation works once within two minutes across all three methods. Repeat for **3904**. Both should show P0217. The desktop agent panel is 390 × 844 CSS pixels and scrolls on shorter screens.
3. On 2462, expand **Party P0217**, start the timer and select **Ready check**. The leader starts ready. Try **Not ready** on 3904, check both rosters, then choose **Ready**. All-ready ends the check. Hold PTT on either phone and verify the receive animation on the other.
4. Disable Wi-Fi briefly on one phone, then reconnect in the same tab. Verify the timer and roster catch up. The session lasts two hours. Reloading the tab retains it. **Disconnect** revokes it and **Replace device** transfers control when the new invitation is used. Reset and scenario changes preserve pairings by simulator slot.
5. To test from scratch, choose **Reset**. Create 0217 on one phone, wait for party discovery, then join 0217 on the other. Creating or joining selects the party radio once PTT and ready-check locks clear. Verify the destination below Hold PTT.

If scanning opens a blank or unreachable page, check that both phones can reach the PC on the same network, guest isolation is off and the private-network firewall permits the phone port. A paused clock stops packet delivery until you resume or advance time. Stop the process with Ctrl+C to end all sessions.

## Phase 2 · Phone controls

**PC linked** indicates the browser connection. **Radio online** indicates simulated network availability. The enlarged ring identifies your agent. Hold PTT shows the current route in orange for party, blue for squad or violet for private. Expand a channel row for details. The four shortcuts list, create, join and leave. Private connections use the other agent’s ID for both create and join. Only the party leader can start a ready check or timer.

| Control | Action |
| --- | --- |
| Ring or arrows | Drag clockwise for next, counterclockwise for previous. Left and Right also work. From Home, cycle joined channels. |
| Menu or Down | Tap to open or select. The highlight counts down the three-second menu window. Hold for 600 ms and release for Back, or use Escape. |
| Party → Join party | Browse discovered parties with the dial or arrows. Select **Join P0217** to request membership. Select **Current P0217** to switch the radio to your existing party. Leave your current party before joining another. |
| Hold ISAC or Up | Read a highlighted selection while navigating. At Home, release to submit a typed command or focus the empty input. The phone displays ISAC text. |
| Type an ISAC command | Try `join party channel 0217`, `switch to party channel`, `find nearby parties`, `demo.pulse` or `demo.stop`. Only scoped commands reach the shared dispatcher. Agent identity changes stay on the PC. |
| Ready check | Choose Ready or Not ready directly, or rotate the choice to the top and select with Menu. The left arc shows party responses. Channel switching is locked during the check. |
| Hold PTT or Space | Transmit simulated talk state on the displayed route. Release to stop. PTT and ISAC are separate inputs. |
| Settings | Set simulated volume and brightness, inspect channel IDs, and optionally enable vibration for this tab where supported. The haptic indicator remains visible without vibration support. |

Shortcuts are inactive while typing or editing settings. The PC shows each paired phone as connected or idle based on recent snapshots. An idle session can reconnect until it expires.

### Voice B preview

Tap **Enable voice B** under the ring on each paired browser. This enables Web Audio for that tab and requests `status` so you can hear the online announcement. Reloading requires another tap. **Mute** leaves text and haptics active. Set the volume in Settings. With seed 217, switch agent 2462 to the party channel to hear all four digits of 0217. Start a ready check and listen on 3904. Hold PTT mid-sentence to interrupt it.

The shared [phrase composer](components/openshd_core/voice_pack.cpp) maps events to ordered clip keys. The phone plays one buffer per complete phrase. The PC feeds the same signed 16-bit mono PCM at 16 kHz to the simulated agent's speech envelope in roughly 50 ms windows. Network delay can shift the ring slightly. Radio transmit, receive and ISAC input interrupt speech. Unvoiced events, missing fragments and unavailable packs retain the text. Pausing the simulated network clock leaves browser audio on real time.

The development pack lives under `firmware/.local/voice-lab/pack-b/` on the PC. It contains 31 raw clips and a `pack.json` SHA-256 index. The server checks them at startup. Paired clients can request a named clip with authenticated `POST /clip`. Only a recent notice sent to that session can start its ring feedback. There is no microphone capture or audio upload.

Voice B is a provisional synthetic audition for local testing. The ignored audio, reference, model and Python environment are separate from the code. A fresh checkout works in text mode. To regenerate on the prepared development PC, run the following from the repository root and restart the companion.

```bash
firmware/.local/voice-lab/env/Scripts/python.exe firmware/tests/generate-voice-pack.py
```

The offline builder uses qwen-tts 0.1.1, the local Qwen3-TTS-12Hz-0.6B-Base model in `base/` and the original synthetic reference in `baselines/01-B/B.wav` relative to the voice lab. The [clip script](tests/voice_pack.py) holds the wording. Keep alternate takes in a separate directory with `--out`. The simulator index is independent of the SD card v1 manifest.

### Implementation and test coverage

The Python server serializes requests to one C++ lab. The PC advances time every 50 ms in LAN mode, including when the dashboard is closed. Each visible phone requests a fresh snapshot about every 120 ms. The PC dashboard alone can reset scenarios, change network conditions or issue invitations.

The QR fragment is exchanged through `POST /pair` for a bearer token stored in tab session storage. `POST /state` returns only the assigned agent, its roster, and fresh notifications from a rolling window of 12. Per-session cursors prevent duplicate announcements. After a gap over five seconds the UI shows recent speech as history and skips stale notifications. Delivery is best effort.

`POST /action` accepts named controls with the next sequence number and scenario generation. Ready, voice and menu submissions include the current check identity. The server rejects stale inputs with HTTP 409, expired credentials with 403, and excessive requests with 429. Per second it allows 12 pairing attempts across the listener and 80 authenticated requests including up to 24 actions per session. Phone PTT and ISAC expire after two seconds without renewal, including while paused.

Run `python firmware/tests/test_companion.py` with Python 3.11+ and OpenCV after rebuilding. It exercises both listeners on loopback, decodes QR images and tests two sessions against the real desktop executable. For a three-member test, use the [party workflow](PARTY-WORKFLOWS.md). Verify Galaxy S23 Chrome and iPhone Safari separately on physical phones.

### Packaging boundary

| Status | Scope |
| --- | --- |
| Implemented | Local `tests/companion.html`, `companion.css` and `companion.js` render one Web Component. `client.js` handles the API with a configurable `openshd-api` base. `platform.js` contains browser storage and vibration. No CDN or mobile SDK is required. |
| Phase 3 planned | Trusted local HTTPS, microphone permissions, half-duplex audio, offline ISAC recognition and production voice playback. Add platform adapters as those capabilities arrive. |
| Phase 4 planned | Reuse the web assets in a separate Android-first Capacitor wrapper. Package the HTML as `index.html`, configure a trusted server origin and verify TLS, origin checks, permissions and lifecycle on device. A PWA also requires trusted HTTPS. |
| Phase 5 planned | Evaluate a Wokwi bridge and physical gateway. Production beacons retain standalone ESP-NOW. |

## Future work · Validate an ESP32-S3 gateway

- Have one OpenSHD unit host the same page and a WebSocket endpoint on its local Wi-Fi network. Use the ESP-IDF HTTP server and keep phone connection handling out of the firmware control loop. [ESP-IDF WebSocket support](https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32s3/api-reference/protocols/esp_http_server.html#websocket-server)
- Start with a phone paired to the gateway unit itself. The gateway submits actions through its local OpenSHD core. Other units continue to exchange party state over ESP-NOW. Configure the hotspot on the same radio channel as the ESP-NOW peers, currently channel 6. [ESP-NOW channel requirements](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/network/esp_now.html)
- With two ESP32s and a phone, validate operation without internet, response delivery, reconnects, and the effect of Wi-Fi traffic on PTT, audio, and radio timing. Record hardware results separately from the two-phone simulator test.

Evaluate independent phone agents, pairing a phone to an agent other than the gateway, and live PTT audio as separate milestones.
