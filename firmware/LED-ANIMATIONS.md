# OpenSHD LED animation engine

The ESP-IDF profiles share the animation engine. The GPIO11 driver sends frames to the 16-pixel WS2812B ring in GRB order. It submits at most 50 frames per second. The RMT completion interrupt releases the frame buffer. When the buffer is busy, the next render is skipped and the app loop continues servicing controls, audio, and radio.

## Simulator controls

Enter commands in the Wokwi serial monitor, or use **Demos** in the menu to choose a category and effect. Once a demo is selected, short-press **Menu** or **Down** to pause or resume it. Hold for 600 ms to return to the Demos menu. Turning the encoder or pressing **Left/Right** exits the demo and returns to channel selection. Transmitting or receiving takes visual priority over the preview.

| Command | Action |
| --- | --- |
| `anim.status` | Show the running engine version, effect, PCM envelope, and brightness setting |
| `anim.list` | List every individual preview command |
| `demo.loop` | Visit every preset in order, spending at least two seconds on each |
| `demo.stop` | Exit Demo and return to the Party channel |
| `demo.readycheck` | Preview four ready-check quadrants |
| `demo.<effect>` | Repeat the selected animation and its Wokwi haptic pattern |
| `haptic demo on` or `haptic demo off` | Enable or mute the motor during LED demos |
| `cmd brightness 75` | Set ring brightness to 75% of the profile's ceiling and show a brightness bar |
| `cmd effect dark-zone` | Run a cosmetic effect once. Other choices are `rogue`, `recovery`, `pulse`, `banshee`, and `jammer` |
| `cmd accessory scan` | Run the cosmetic accessory-scan indicator |
| `voice pulse` | Run the local Pulse skill with its voice cue, haptic event, and animation |
| `isac`, then `voice status` | Show listening, processing, and the speech-reactive response |

| Group | Individual `demo.` suffixes |
| --- | --- |
| First Wave-inspired | `startup`, `standby`, `rogue`, `recovery`, `pulse`, `darkzone`, `banshee`, `jammer` |
| Activity and feedback | `listening`, `processing`, `speaking`, `transmit`, `receive`, `confirmation`, `error`, `accessoryscan` |
| Ring readouts | `battery`, `lowbattery`, `charging`, `volume`, `brightness`, `channelpreview` |
| Channel colors | `party`, `squad`, `private` |

The Dark Zone, Pulse, Banshee, Jammer, rogue, and accessory-scan animations are visual effects. Battery readouts use the gauge adapter, radio activity indicators use actual application transmit and receive state, and accessory confirmation comes from the accessory adapter. Demo battery and level readouts use fixed sample values.

Pulse fills the ring in orange, briefly holds, and fades. Dark Zone uses a continuously rotating magenta scan with a tapered trailing arc. Accessory Scan sweeps a teal band up both sides from six o'clock to twelve o'clock and back down in a continuous loop.

OpenSHD's radio indicators use complementary half-ring sweeps. Transmit repeats a rising red band on the left, and Receive repeats a falling green band on the right.

The orientation service can align Accessory Scan with projected gravity and supplies the compass pointer. Use `demo.compass` for a preview. [Orientation controls](ORIENTATION.md)

## Interface

- Use `App::request_animation(effect)` from a skill on the app task. It uses the preset's duration. Pass a second argument in milliseconds to choose a different hold time. A new request replaces the previous transient. Set up the matching `Audio::play` and `Haptics::pulse` events in the same skill as needed. The Pulse command is an example.
- Use `App::submit_pcm(samples, count)` on decoded signed 16-bit playback blocks. It publishes the normalized mean absolute amplitude from the samples. The app task consumes it with a 180 ms release when fresh blocks stop arriving. The audio worker may call `submit_pcm` concurrently. Set or clear `App::set_audio_playing` from the app task at playback boundaries. Wokwi feeds original synthetic PCM through this interface. The physical ES8311 codec and playback pipeline remain integration points.
- Use `led::Engine::render` with a preset or a `led::Sequence` of timed `led::Step` entries. Supply elapsed milliseconds, current level/brightness/envelope inputs, and a caller-owned pixel buffer. Primitives include solid, breathing, comet, sweep, sparkle, fill, audio-reactive brightness, arc, flash, and fade. A repeating sequence wraps by duration. A finite sequence holds its final frame. Sparkles are deterministic for the same seed, step, elapsed time, and pixel.
- Configure pixel count (1–64), first pixel offset, direction, channel ceiling, speed, and sparkle seed under **OpenSHD** in ESP-IDF menuconfig. The default ceilings are 36 on hardware and 180 in Wokwi. Keep the diagram pixel count aligned with the firmware for simulation. Advanced callers can supply a custom RGB `led::Config::palette` or compose custom sequences with their own timings. The default palette lives in [animation.hpp](components/openshd_core/include/openshd/animation.hpp).

## References and attribution

The engine uses original OpenSHD source, patterns, and timing. These projects informed the choice of effects and APIs.

- WedgeTheJedi, First Wave ISAC Beacon, copyright © 2019 WedgeTheJedi, MIT. [Animation sketch](https://github.com/WedgeTheJedi/First-Wave-ISAC-Beacon/blob/master/Software/FirstWave_ISAC_Beacon/FirstWave_ISAC_Beacon.ino) · [Upstream license notice](https://github.com/WedgeTheJedi/First-Wave-ISAC-Beacon/blob/master/LICENSE)
- kitesurfer1404, WS2812FX, MIT. [Repository](https://github.com/kitesurfer1404/WS2812FX) · [Upstream license notice](https://github.com/kitesurfer1404/WS2812FX/blob/master/LICENSE)
- FastLED contributors, FastLED, MIT. [Repository and license](https://github.com/FastLED/FastLED)
- Dennis Hoelscher / FluxGarage, LED Animator, copyright © 2026 Dennis Hoelscher, GPL-3.0-or-later. [Repository](https://github.com/FluxGarage/LED-Animator) · [Published license notice](https://registry.platformio.org/libraries/fluxgarage/FluxGarage%20LED%20Animator)

The firmware distribution contains original dialogue text and synthetic PCM fixtures.
