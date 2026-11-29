# Smart AUX Bypass Controller

A pocket device that plugs into the 3.5 mm headphone/AUX-out jack of **any audio
device** (TV, laptop, phone, car stereo, set-top box, mixer...) and lets you
**choose whether that device "sees" an external audio plug or not** - with one
switch (button, BLE or IR) - without unplugging anything.

> **Status: concept / pre-prototype.** Nothing here has been validated on real
> devices yet. See [PAPER.md](PAPER.md) for the design reasoning and test plan, and
> please open issues with results from your own device.

![Concept sketch](docs/concept_sketch.jpg)

## The problem

Most devices silence (or re-route) their internal speakers as soon as a plug is
inserted in the headphone jack. If an external amplifier is permanently
connected, you lose the built-in speakers; if you unplug it, you lose the
amplifier. This project adds a switchable layer between the jack and the
amplifier.

| Switch state | What the source device sees | Result |
|---|---|---|
| **ON (detect)** | A plug is inserted | Device sends audio to jack -> AUX OUT -> amplifier |
| **OFF (bypass)** | Nothing is inserted | Device keeps its own speakers active |

## How it works

![Architecture](docs/architecture.png)

1. **Retractable 3.5 mm plug** goes into the source device's jack. Its position decides
   whether the jack's mechanical detect-switch is actuated.
2. **DPDT signal relay** connects/disconnects the left and right channels to the
   **AUX OUT** jack (ground stays common).
3. **ESP32** drives the relay from a button, BLE command or optional IR remote.
   Boots in OFF/bypass for safety.

### Kinds of source-device jack (important)

* **Mechanical detect-switch jacks** - the plug physically opens a contact.
  Only a *mechanical* approach (the retractable plug) can control detection.
* **Electrical / codec-sensed jacks** - the device measures impedance or a sense
  line (typical for phones, tablets, many laptops). Opening L/R (relay OFF) can
  make the jack look empty; a dummy load can help in the other direction. This is
  where the "dummy impedance" idea applies.

**Scope of v0.1:** 3-pole (TRS) stereo audio-out jacks. 4-pole (TRRS) headset
jacks carry a microphone/button line that v0.1 does not pass or emulate, and
phones/laptops may react to a missing mic or to impedance changes. Devices with
no 3.5 mm jack (USB-C audio, Bluetooth-only) are out of scope.

Details and caveats: [PAPER.md](PAPER.md).

## Repository layout

```
README.md  PAPER.md  LICENSE
docs/        architecture.png, concept_sketch.jpg, ai_concept_blueprint.png
hardware/    bom.csv, schematic.md, cad/retractable_plug.scad
firmware/    esp32_audio_switch/esp32_audio_switch.ino
```

`docs/ai_concept_blueprint.png` is an AI-generated illustration kept only for
reference - it contains wiring/labelling inconsistencies; use `hardware/schematic.md`.

## Build & flash

1. Wire per [hardware/schematic.md](hardware/schematic.md).
2. Arduino IDE -> board "ESP32 Dev Module" -> open the `.ino` -> Upload.
3. Press the button to toggle, or write `0x00/0x01/0x02` (off/on/toggle) to the
   BLE characteristic `6e5a0002-5a1b-4c0e-9a4e-000000000001` (use nRF Connect).
4. Optional IR: uncomment `ENABLE_IR`, install *IRremote*, set `IR_CMD_TOGGLE`.

## Safety / limits

* Intended for **line-level / headphone-level** outputs only. Never connect to
  speaker-level (amplified) outputs.
* Some devices change volume or output mode on headphone detection (e.g.
  phones, laptops); behaviour varies by model.
* Don't force a plug beyond its normal insertion; test the retractable plug
  with a spare jack first.

## Roadmap

- [ ] Characterise detect method / switch geometry of common devices - TVs, laptops, phones, car stereos (data table in PAPER.md)
- [ ] TRRS (headset jack) support
- [ ] Prototype and test retractable plug (3D print + metal contacts)
- [ ] KiCad schematic + PCB, export `schematic.pdf`
- [ ] Measure THD+N / crosstalk with relay in path
- [ ] Analog-switch (no relay) v2 variant
- [ ] Mobile app / Home Assistant integration

## License

MIT for software and docs; hardware files recommended under CERN-OHL-P-2.0. See [LICENSE](LICENSE).
