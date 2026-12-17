# OpenSHD party workflows

The ESP32 firmware and desktop simulator share the command dispatcher, party state machine, packet encoding, and voice, ring and haptic output interfaces. Wokwi remains the simulator for the two ESP32 boards and their virtual peripherals. The desktop simulator starts four agents with IDs `2462`, `8121`, `3904`, and `6408`.

## Run the desktop dashboard

Build the [native desktop targets](README.md#native-desktop-tests). From `firmware/` in Git Bash, run:

```bash
python tests/party-dashboard.py
```

Open the URL printed by the launcher, then choose **Load party scenario**. The preset creates party `0217`, joins the first three agents, starts a ready check and starts the ten-minute timer. Agent `6408` is independent. On each pending agent, turn Left or Right to choose a response and press Menu to submit it. Advance time to hear the warning and expiry. Reset with the same seed before repeating your inputs.

During a ready check, the left half of the ring shows the submitted party states in roster order, from top to bottom. Green means ready, red means not ready, and amber means no response. The right half shows the local choice. Green at the top means Ready, and amber at the top means Not ready. PTT takes ring priority until release.

Press **Menu** to open the device menu, move with **Left** or **Right**, then press **Menu** again to select. Press **ISAC** to read the highlighted item, or hold it while changing items to hear each new selection. From Home, ISAC starts listening. Simulator controls such as battery injection and network faults are in the dashboard itself.

The top controls pause or advance simulated time and set latency, jitter, packet loss and packet duplication. Jitter can change packet delivery order. The device controls disconnect an agent or assign it to a network partition, reboot it, adjust battery and accessory state, set a simulated magnetic heading, or inject a double tap. Hold **PTT** on either a focused keyboard button or a pointer. The native executable returns structured data for the dashboard. The export contains the visible recent event window.

### Two phones and a desktop leader

Start the [companion launcher](MOBILE-COMPANION.md) and use **Reset**. Choose **Add agent** for **8121** and **3904**. Open each link in a separate browser tab or scan its QR code. On desktop agent **2462**, send `create party channel 0217`. After discovery, choose **Party → Join party → Join P0217** on both agents. Confirm all three devices automatically select P0217. Leave **6408** independent.

From 2462 send `start ten-minute party timer` and `initiate ready check`. Compare the timers. Answer independently on the phones, eventually setting both ready. Verify one completion per participant. Hold PTT, interrupt the sending phone's connection, and confirm the transmitter releases and the receiver returns to standby. Reconnect in the same tab. Check that 6408 has no member roster, party timer or party receive effect. Repeat with simulated packet loss and accelerated time, then reset network conditions.

### First scenarios and assertions

| Scenario | Initial state and action | Intended recipients and state checks |
| --- | --- | --- |
| Create and join | Reset. A creates `0217`, then B and C join. | A announces creation. B, C and D receive one public discovery notice. Membership snapshots go to A's admitted party only. B and C each confirm joining and converge on the three-agent roster. D remains a nonmember. The display code retains its leading zero. |
| Shared timer | A starts a ten-minute timer with B and C admitted. C goes offline after receiving the deadline. | A, B and C receive the start, one-minute warning and expiry. Expiry emits a confirmation effect and haptic pulse locally, including for offline C. D receives neither timer cues nor effects. |
| Ready check | A starts a check, B says `ready`, C says `not ready` and later double taps or says `ready`. | A starts as ready. Repeated responses do not inflate counts. A sees state changes, and the admitted participants receive a single completion cue with LED and haptic confirmation. D cannot answer or observe member state. |
| Party PTT | A selects its managed party destination and holds PTT. | B and C receive the talk-state and restore their previous effects after release. D does not receive party audio events. The implemented radio path transports talk state. Audio streaming remains a separate milestone. |

The desktop tests run commands through the same app as Wokwi. The event stream records simulated time, requested command, radio delivery and acceptance, speech, and haptic effects. Inspect the ring state on each agent card. Run the regression directly with `ctest --test-dir build-host -R party --output-on-failure`.

## Commands

Enter the phrase in an agent's ISAC input. In Wokwi, use `voice <phrase>` or `cmd <phrase>`. The paired UART relay accepts `bravo voice <phrase>` or `bravo cmd <phrase>` to address the second agent. Use `party.status` or `bravo party.status` to inspect active state in the Wokwi terminal.

| Phrase | Operation |
| --- | --- |
| `create party channel 0217`, `join party channel 0217`, `leave party` | Create or change party membership |
| `identify nearby agents`, `find nearby parties`, `party status` | Read recently heard discovery IDs, public party codes or the local admitted roster count |
| `switch to party channel` | Select the current managed party as the outgoing PTT destination |
| `start ten-minute party timer`, `time remaining` | Start the party timer as leader or read local time remaining as a member |
| `pause party timer`, `resume party timer`, `add two minutes`, `cancel party timer` | Update the active timer as leader |
| `initiate ready check`, `ready`, `not ready` | Start a ready check as leader, or respond as an eligible member |
| `show compass` | Enable the orientation service's magnetic compass when the heading is calibrated and usable |

The party voice pack key is `party`. Missing clips are handled by the existing fallback. Party notices use bounded local queues and yield during PTT, receive and active playback.

## First protocol and policies

- **Identity and scope.** Wokwi uses each ESP32's MAC-derived identifier. The desktop lab uses the four fixed IDs above. A party has a separate instance ID and four-digit display code. Ambiguous local discovery codes are rejected. Managed PTT validates the sender against the local roster, separately from the selected outgoing destination. The existing open, squad and private PTT routing commands still operate in their original mode.
- **Discovery and admission.** Public `hello` and `advert` frames provide nearby and party discovery. The leader auto-admits callers with a matching discovered instance, up to six members. Membership uses targeted snapshots. The public code is a discovery label. The prototype uses unencrypted ESP-NOW broadcast, so recipient filtering is application-level and provides no confidentiality or authentication against spoofing.
- **Versioning and replay.** `OP1` adds a versioned coordination frame alongside the existing `OS1` talk-state frames. A frame carries its operation, sender, recipient, party instance, sender-local sequence and time. Leaders reject outdated membership and ready responses within the current instance. Members accept only addressed, newer state revisions from the recognized leader. Ready responses and timers have their own operation IDs. The current replay checks are session-local.
- **Timers.** One active timer per party. The leader publishes its absolute monotonic deadline. Clients use a bounded round-trip clock sample and estimate one-way delay as half the round trip. Before synchronization they use the remaining time stamped at the sender. This keeps deadlines local during an outage. Periodic full snapshots converge unchanged members on a newer revision after a missed mutation. Simulated clocks have deliberate offsets. Asymmetric latency can still introduce clock error.
- **Ready check.** The leader starts ready. The check uses the current roster with a 30-second timeout. A late join sits out, and a departing agent is removed from the check. Double tap submits the same ready response when the ready check is active and local feedback is available. A completed or expired check ignores responses.
- **Failure behavior.** Leader-only mutations are suspended when the leader is unavailable. A join with no admission snapshot times out. Existing members retain their last state during an outage. Membership and state are volatile across reboot in this implementation.

## Remaining roadmap

Next coordination work includes synchronized short countdowns, assistance lifecycle, status and regroup/check-in, managed squads and private admission, selective mute, silent mode, and actual PTT audio. Reliability work includes leader transfer or election, disband confirmation, reboot persistence, explicit liveness and recovery notifications, retransmission and partition reconciliation. Motion alerts, fall classification, device settings persistence, additional cosmetic workflow aliases and scaling the dashboard beyond four agents remain follow-ons. The physical radio, audio, and sensor behavior still require bench validation.
