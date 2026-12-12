# OpenSHD mobile companion plan

The first phone release is a browser companion for an existing OpenSHD agent. It shows the party roster, timer, ready-check ring, and submitted responses. The phone can submit **Ready** or **Not ready** on behalf of its paired agent. The agent validates commands through the shared OpenSHD core. The first release leaves independent phone agent IDs and live PTT audio for later.

## 1. Test with phones and the desktop simulator

- Adapt the existing dashboard to narrow screens and touch. Provide direct response buttons and preserve the ring's party status and pending selection.
- Add an explicit LAN mode on the desktop server. Keep loopback as the default and give each phone an expiring session paired to one simulated agent. Expose party snapshots and scoped companion commands separately from simulator reset, time, and fault controls.
- Send a fresh snapshot on connect or reconnect. Push changes to roster, timer, and readiness. Pass submissions to the existing dispatcher and display the resulting state from the simulator.
- Test Safari on iPhone and Chrome on Android on the same Wi-Fi as the simulator. With two phones paired to different agents, confirm that both see the same party timer and roster, can submit independent responses, and recover after disconnecting. Confirm sessions cannot submit for another agent or replay a response from a completed check.

## 2. Validate an ESP32-S3 gateway

- Have one OpenSHD unit host the same page and a WebSocket endpoint on its local Wi-Fi network. Use the ESP-IDF HTTP server and keep phone connection handling out of the firmware control loop. [ESP-IDF WebSocket support](https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32s3/api-reference/protocols/esp_http_server.html#websocket-server)
- Start with a phone paired to the gateway unit itself. The gateway submits actions through its local OpenSHD core. Other units continue to exchange party state over ESP-NOW. Configure the hotspot on the same radio channel as the ESP-NOW peers, currently channel 6. [ESP-NOW channel requirements](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/network/esp_now.html)
- With two ESP32s and a phone, validate operation without internet, response delivery, reconnects, and the effect of Wi-Fi traffic on PTT, audio, and radio timing. Record hardware results separately from the two-phone simulator test.

Evaluate independent phone agents, pairing a phone to an agent other than the gateway, and live PTT audio as separate milestones.
