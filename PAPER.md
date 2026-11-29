# A Switchable Detection-Bypass Layer for 3.5 mm Audio Outputs

**Author:** <YOUR NAME> - **Version:** 0.1 (draft) - **Date:** November 2026
**Status:** Design proposal. No experimental results are reported; Section 8 defines the planned validation.

## Abstract

Televisions, laptops, phones, car stereos and other devices commonly mute or
re-route their internal speakers when a plug is detected in the 3.5 mm headphone
jack. Users who want to drive an external amplifier occasionally, while keeping
the built-in speakers otherwise, must repeatedly plug and unplug a cable. We propose a small inline controller with (i) a
retractable 3.5 mm plug that determines whether the jack's detection mechanism is
actuated and (ii) a relay-based signal path, controlled by button, BLE or IR, that
connects the audio to an AUX OUT port. We describe the design space, a reference
architecture, risks, and an experimental plan.

## 1. Introduction and problem statement

When a device's headphone jack detects a plug, the device typically (a) disables
internal speakers and (b) enables the headphone/line output. Our goal is an
accessory that can present itself as *plugged* (DETECT) or *not plugged* (BYPASS)
on demand while remaining physically attached to the source device, and that offers a standard 3.5 mm output
for an external amplifier.

## 2. Background: how 3.5 mm jack detection works

1. **Mechanical switch contact.** A normally-closed contact inside the jack opens
   when a plug displaces a spring contact. Detection depends on *plug geometry and
   insertion depth*, not on what the plug is wired to. (Common in TVs, amplifiers,
   older laptops.)
2. **Electrical sensing.** A codec/MCU monitors impedance or a dedicated sense
   pin. Detection depends on *what the plug presents electrically*. (Common in
   phones, tablets and many modern laptops, often with 4-pole TRRS headset logic
   that also senses a microphone and buttons.)
3. **Hybrid** implementations exist.

The v0.1 scope is 3-pole (TRS) stereo output jacks; TRRS support is future work.

This distinction is the central design constraint: **an electronic switch inside
our device cannot change the state of a purely mechanical contact.**

## 3. Requirements

| ID | Requirement |
|---|---|
| R1 | User-selectable DETECT / BYPASS without unplugging |
| R2 | Standard 3.5 mm TRS output to an amplifier |
| R3 | Transparent audio (low THD, no audible noise or clicks) |
| R4 | Safe default (BYPASS) at power-up |
| R5 | Low cost, USB-powered |
| R6 | Works with as many source-device jack types as practical (TV, laptop, phone, car stereo) |

## 4. Proposed architecture

![Architecture](docs/architecture.png)

* **Retractable plug (mechanical).** Two positions: *extended* (jack contact
  actuated -> DETECT) and *retracted* (contact released, audio contacts optionally
  still touching or disconnected -> BYPASS). Travel (~2-3 mm initially) must be
  measured per target jack. Concept housing: `hardware/cad/retractable_plug.scad`.
* **Signal switching (electrical).** A DPDT signal relay opens/closes L and R;
  ground is never switched, which avoids ground-lift hum and pops.
* **Control (MCU).** ESP32: push button, BLE GATT characteristic, optional IR.
  Boots in BYPASS. Relay is driven through a transistor with flyback diode and
  a pull-down so it stays off during MCU boot.
* **Power.** 5 V from a USB port or charger. Audio path is passive, so no audio
  supply rails are needed.

### 4.1 Component choices and revisions to the initial sketch

* **Relay instead of analog switch IC.** Headphone outputs are ground-referenced
  (bipolar swing). Many single-supply analog switches (e.g. TS5A23159) specify a
  0-Vcc analog range; unbiased negative swings may distort or stress ESD diodes.
  A signal relay avoids this. An AC-coupled, Vcc/2-biased analog-switch variant
  is a candidate for v2.
* **No DAC.** The source device already provides an analog signal; a DAC adds cost and
  latency without benefit. A DAC/ADC would only be needed for a digital (e.g.
  optical/ARC) input, which is out of scope.
* **Dummy impedance load.** Considered only for electrically-sensed jacks where
  a plug must present a minimum load to be recognised. It is an experiment, not
  a core feature; the sketch's "Dummy Impedance Logic" cannot trick a mechanical contact.

## 5. Operating modes

| Mode | Plug position | Relay | Expected source-device behaviour | Audio at AUX OUT |
|---|---|---|---|---|
| DETECT / ON | Extended | Closed | Jack detected, speakers muted/line-out active | Yes |
| BYPASS / OFF | Retracted | Open | Jack not detected (mechanical jacks); open L/R (electrical jacks) | No |

## 6. Risks and open questions

1. **Retractable plug reliability.** Partial insertion may give intermittent
   contact or wear the jack. Needs mechanical testing; may require a custom
   contact design.
2. **Jack diversity.** Detection method and switch geometry vary by device; some
   TVs also require a setting change ("Audio out: headphone/line out"), and
   phones/laptops may apply volume limiting or a different output profile on
   headphone detection.
3. **TRRS headset jacks.** Not handled in v0.1; a missing mic line may cause the
   source to misdetect or mute.
4. **Source output behaviour.** Some devices only output audio on the jack when detection
   is active; in BYPASS this is intended, but test per model.
5. **Audio quality.** Relay contact resistance and capacitance are expected to be
   negligible but must be measured.
6. **Safety.** Only line/headphone-level sources. Do not connect speaker-level outputs.
7. **Devices without a 3.5 mm output** (optical, ARC, USB-C, Bluetooth only). Out of scope.

## 7. Implementation

Firmware: `firmware/esp32_audio_switch/esp32_audio_switch.ino` (button, BLE
GATT, optional IR, safe-boot, optional state persistence). Netlist-level
schematic: `hardware/schematic.md`. BOM: `hardware/bom.csv`.

## 8. Validation plan

| Test | Method | Pass criterion |
|---|---|---|
| T1 Jack survey | Identify detection method and measure switch geometry on >= 5 devices (TVs, laptops, phones, car stereo) | Table of method and travel/position per model |
| T2 Detection | Toggle modes; observe speaker mute state | Correct state in >= 95 % of 100 toggles per device |
| T3 Audio quality | 1 kHz sine, 0 dBFS, audio analyzer / sound-card loopback | THD+N and crosstalk within 3 dB of direct cable (targets to be finalised) |
| T4 Switching noise | Record during toggles | No audible click above noise floor in A/B listening |
| T5 Durability | 5,000 plug-position cycles | No intermittent contact |
| T6 Control | Button / BLE / IR latency | < 300 ms perceived |

## 9. Related work

Headphone-jack detection mechanisms are documented in codec datasheets and
application notes; hardware "headphone detect defeat" and audio switch boxes exist
for other contexts. A literature/prior-art survey should be added before publication.

## 10. Conclusion and future work

The device's novelty is the **combination of a mechanically controlled detection
state with an electronically switched audio path** behind a single user control.
Next steps: prototype the retractable plug, run T1-T6, publish measured results.

## References

*(To be completed - add codec datasheets, jack mechanical drawings, relay and ESP32 datasheets.)*
