# ISAC vocabulary review

The [English phrase catalog](isac-vocabulary.csv) is a draft for Phase 3A.1. It compares the current firmware with proposed voice lines. It does not change the device, ship audio or replace the [version 1 pack manifest](README.md#test-an-sd-voice-pack).

## Listen on paper

Imagine Agent 8121 joining P0217, led by 2462. The proposed voice is calm, concise and matter-of-fact. Say ISAC like “Isaac.” Leave a short pause before an identifier. Reserve urgency for actionable warnings.

| Moment | Proposed speech | Who hears it |
| --- | --- | --- |
| Startup | ISAC online. | Local agent |
| Discovery | Party zero two one seven detected. | Nearby agents, once per discovery |
| Join succeeds | Joined party zero two one seven. | Joining agent |
| Roster change | Use the team join line in the catalog. Show 8121 in the roster and log. | Existing members |
| Leader starts a check | Ready check started by agent two four six two. | Participants |
| Agent turns the dial | Not ready. | Selecting agent only |
| Agent presses Menu | Not ready response sent. | Selecting agent only |
| Leader receives response | Agent eight one two one not ready. | Leader |
| Everyone is ready | All agents ready. | Participants, once each |
| Timer starts | Ten-minute party timer started. | Party |
| Time query | One minute, five seconds remaining. | Requesting agent |
| Low power | Battery low. Fifteen percent remaining. | Affected agent |

Keep “Only the party leader can start a ready check.” It explains a failed action. Keep membership confirmation distinct from selecting a radio channel. Say “Party channel. Open.” for a deliberate switch to P0000, even when the agent still belongs to P0217.

## Matching existing ISAC dialogue

Match the event by meaning, audience and timing before drafting a line. Use one spoken line per event in our own voice. Preserve the specific agent ID in the displayed text and log. Store alternate takes under the same event ID. These references are community clip labels, not an official script or an audio audit. Punctuation is editorial.

| Event | Decision | Reference |
| --- | --- | --- |
| `party.member_joined` | Use the completed team join line for existing members. The joining agent still needs their own channel confirmation. | [Division 2 join clip listing](https://www.101soundboards.com/sounds/32620624-another-agent-has-joined-your-team) |
| `party.member_left` | Use the completed team departure line after a confirmed roster change. A transient disconnect does not qualify. | [Division 2 ISAC clip index](https://www.101soundboards.com/boards/1135576-isac-voicelines-from-division-2) |
| Future Rogue proximity event | Reserve “Rogue agent detected.” Do not add a synonym or trigger it from the Rogue demo, the wearer's own transition or generic agent discovery. No proximity event currently exists. | [Clip listing](https://www.voicy.network/sounds/smgrLKzp10CaVjh1-WBbgA-rogue-agent-detected) and [player reports](https://www.reddit.com/r/thedivision/comments/1hlmoyd/) |

Other lines remain drafts. Check any new source against the same event before recording. Keep reminders, numbered routes and ready checks specific to OpenSHD unless a matching line is established. Use original recordings and review redistribution rights before publishing a pack.

## Read the catalog

Filter by `status`. All IDs in `proposed_id` are candidates. Only `legacy_cue` names are recognized by the current pack loader. Empty source and current-text fields identify new proposals.

| Status | Rows | Meaning |
| --- | ---: | --- |
| current | 76 | Existing messages, parameterized variants and reusable list fragments |
| label | 78 | Menu choices in firmware order, including demo categories and effects |
| prompt | 6 | Instructions for supplying a code or agent ID |
| simulator | 1 | “Listening.” is a speech-input log message. Keep it silent during capture. |
| proposed | 18 | Candidate additions requiring review and a reliable trigger |

Rows count meanings and contexts, not unique recordings. Reuse identical clips across menus. `current_text` retains existing wording with placeholders for runtime values. `review_text` is the suggested English script. Menu labels have no forced sentence punctuation. A leading space on a list item belongs to the text join and should become a brief pause in speech.

The audit covers [App cues, prompts and menu choices](components/openshd_core/app.cpp), [party notices and squad discovery](components/openshd_core/party.cpp), [demo names](components/openshd_core/animation.cpp), and the listening logs in [the desktop lab](tests/party_lab.cpp) and [Wokwi](main/simulator.cpp). Browser errors, serial debug lines and connection indicators are UI text. They are not voice lines.

## Composition rules

| Parameter | Rendering |
| --- | --- |
| `{code}` | Preserve all four digits as a string. Party notices currently spell digits, while squad and picker text display numerals. Speak 0217 as “zero two one seven.” P and S are display prefixes. |
| `{agent}` | Read numeric IDs digit by digit. Use an authorized name clip for a known alias. Otherwise spell supported letters and digits, or use “agent” with the full identifier on screen. Never read an internal party instance as a name. |
| `{kind}`, `{target}` | Party, squad or private. Use “open” for open routes, digits for numbered routes and the peer ID for private. Use a known label or spell a named channel. |
| `{count}`, `{agent_unit}` | Speak a quantity, with “agent” for one and “agents” otherwise. Use “No nearby parties detected” for zero. |
| `{percent}`, `{degrees}` | Speak quantities, including zero and one hundred. Use singular “degree” for one. Normalize a rounded 360 to north for spoken bearings. |
| `{minutes}`, `{seconds}`, `{duration}` | Compose hours, minutes and seconds. Skip zero units, handle singulars, and distinguish an inactive timer from the moment of expiry. |
| `{parties}`, `{squads}`, `{agents}` | Repeat the corresponding item rows. Identify the current party first. Keep long lists interruptible. |
| `{effect}` | Use “loop” or the active effect name with hyphens expanded. Preserve menu names such as “Dark Zone scan.” Demo names describe previews and imply no sensor result. |

Start the fragment library with digits zero through nine, teens, tens, hundred, units and their plurals, channel types, “open,” “agent,” “party,” “squad,” “private” and “remaining.” Add letters for IDs. Record whole fixed lines where possible. Compare a complete sentence with a composed one before generating the full pack.

## Playback decisions to review

1. **Avoid redundant speech.** Creating or joining a party can currently produce both a membership announcement and automatic radio selection. Speak one confirmation when they agree. Preserve manual channel changes. Cancel obsolete menu selections and stale ready checks.
2. **Protect PTT.** Keep ISAC local. Use a short original receive chirp by default and display the sender. Reserve the spoken incoming-agent line for an optional mode that does not obscure live speech. Keep transmit start, transmit end and input acknowledgement as separate nonverbal sounds.
3. **Use precise triggers.** A member sending a response has not received an acknowledgement. Do not claim delivery. A failed join may be a timeout, collision or full party. Only use “Party full” with an explicit result. Squad selection alone does not verify remote membership. Suppress charge and accessory notices without a confirmed state change.
4. **Keep failures quiet when needed.** Preserve on-screen text when muted, when a pack is missing or during PTT. A missing pack should never recursively request its own missing announcement. Rate-limit repeat alerts.

## First playback milestone

The [Voice B preview](MOBILE-COMPANION.md#voice-b-preview) covers `system.online`, party creation and admission, radio selection, ready check start, completion and timeout, timer start and warning, and low battery (0 to 15 percent). The shared C++ composer preserves leading zeros in four-digit identifiers. Desktop notices carry a stable phrase ID and ordered fragment keys alongside the text. The numeric notice ID handles deduplication.

Only complete sequences play in the browser. For future SD support, resolve exact phrases or complete sequences before compatible legacy cues and default assets. Avoid generic party announcements that imply an incorrect outcome. Keep the version 1 reader compatible. Use original or appropriately licensed speech per [architecture section 11](../design/OpenSHD-Architecture-Update-v0.4.md#11-intelligence-voice-packs-and-skill-architecture).

Verify with agents 2462, 8121 and 3904 in P0217 and 6408 independent. Check leading zeros, simultaneous responses, one completion per participant, no party audio on 6408, no repeat on refresh, PTT interruption, missing clips and menu cancellation. Verify speaking animation against the samples actually played. Browser tests cannot validate the physical codec.
