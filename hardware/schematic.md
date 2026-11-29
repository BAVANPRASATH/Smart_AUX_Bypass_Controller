# Circuit schematic (concept v0.1)

> A KiCad project and exported `schematic.pdf` are still TODO. This file is the
> authoritative netlist-level description until then.

## Audio path (passes through relay K1, DPDT)

```
 Source-side plug J1            Relay K1 (DPDT, contacts shown de-energised)      AUX OUT jack J2
 ----------------           --------------------------------------------      ---------------
 TIP  (Left)  ───────────── COM1 ──[NO1]──────────────────────────────────── TIP  (Left)
                                  [NC1]── (open / unconnected)
 RING (Right) ───────────── COM2 ──[NO2]──────────────────────────────────── RING (Right)
                                  [NC2]── (open / unconnected)
 SLEEVE (GND) ──────────────────────────(hard-wired, never switched)──────── SLEEVE (GND)
```

* Coil energised (ESP32 GPIO HIGH) = ON / DETECT: audio flows to J2.
* Coil de-energised = OFF / BYPASS: L and R open. Ground stays common.
* Optional: footprint for a dummy load on NC1/NC2 (experimental, see PAPER.md §6).

## Control

```
 ESP32 GPIO26 ──[R1 1k]──┬── Q1 gate/base
                         └──[R2 100k]── GND
 Q1 drain/collector ──── K1 coil(-)
 +5V ───────────────┬─── K1 coil(+)
                    └─── D1 cathode;   D1 anode ── Q1 drain/collector   (flyback)
 GPIO27 ── SW1 ── GND      (INPUT_PULLUP)
 GPIO2  ──[330R]── LED1 ── GND
 GPIO14 ── IR receiver OUT (optional)
```

## Why a relay and not an analog switch IC

Headphone outputs are ground-referenced: the signal swings both above and
below 0 V. Single-supply analog switches such as the TS5A23159 specify an
analog range of roughly 0 V to Vcc, so the negative half-cycle can clip or
forward-bias ESD diodes unless the audio is AC-coupled and biased to Vcc/2.
A signal relay has no such limit and adds negligible distortion. An
analog-switch variant (AC-coupled + biased, or dual-supply part) can be
explored as a v2 for size/cost.
