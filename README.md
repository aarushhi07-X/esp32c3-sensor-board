# ESP32-C3 Wi-Fi Temperature & Humidity Sensor Board

A small USB-C powered board that reads temperature and humidity from an SHT31 sensor and reports it over Wi-Fi. Designed from scratch in KiCad 10 as a second-year ECE project: schematic, two-layer PCB layout, manufacturing files, firmware, and a working simulation of the firmware on an emulated ESP32-C3.
**Live simulation:** [wokwi.com/projects/482629762518115329](https://wokwi.com/projects/482629762518115329)

![3D render of the board](docs/images/render-3d.png)

| Stage | Status |
|---|---|
| Schematic | Done, ERC clean |
| PCB layout (2 layers, 56 × 40 mm) | Done, DRC: 0 errors, 0 unconnected items |
| Fabrication files (Gerber, drill, BOM, pick-and-place) | Done |
| Firmware | Written, tested in the Wokwi simulator |
| Physical board | Not built yet |

## What it does

- Powered from any USB-C charger or laptop port (5 V in, 3.3 V on board).
- Reads temperature and humidity from an SHT31 module plugged into a 4-pin header.
- Blinks a status LED once per reading, and flashes it fast when a reading crosses an alert limit.
- Connects to Wi-Fi and can log readings online (ThingSpeak), so you can watch them from any browser.
- Programs straight over USB-C using the ESP32-C3's built-in USB. No separate USB-serial chip is needed.

## Specifications

| | |
|---|---|
| Microcontroller | ESP32-C3-WROOM-02-N4 (RISC-V, Wi-Fi 802.11 b/g/n, Bluetooth LE, 4 MB flash) |
| Power input | USB-C, 5 V |
| Regulator | AP2112K-3.3, 3.3 V LDO, 600 mA |
| Sensor | SHT31 breakout on J2, I²C address 0x44 |
| Indicators | D1 red power LED, D2 green status LED on GPIO3 |
| Buttons | SW1 RESET (EN), SW2 BOOT (GPIO9) |
| Board | 56 × 40 mm, 2 layers, 1.6 mm FR-4, ground pour on both layers |
| Passives | 0805 with hand-solder pads |

## Schematic

![Schematic](docs/images/schematic.png)

Full schematic: [hardware/esp32c3-sensor-schematic.pdf](hardware/esp32c3-sensor-schematic.pdf)

### Pin map

| ESP32-C3 pin | Net | Connected to |
|---|---|---|
| 3V3 (pin 1) | +3V3 | C3 0.1 µF + C4 10 µF decoupling |
| EN (pin 2) | EN | R3 10k pull-up, C5 1 µF, SW1 RESET |
| GPIO4 (pin 3) | SDA net | J2 pin 3 |
| GPIO5 (pin 4) | SCL net | J2 pin 4 |
| GPIO8 (pin 7) | IO8 | R5 10k pull-up (strapping pin) |
| GPIO9 (pin 8) | IO9 | SW2 BOOT to GND (strapping pin) |
| GPIO18 (pin 13) | USB_D− | J1 D− (A7, B7) |
| GPIO19 (pin 14) | USB_D+ | J1 D+ (A6, B6) |
| GPIO3 (pin 15) | LED | R7 330 Ω → D2 status LED |
| GPIO2 (pin 16) | IO2 | R4 10k pull-up (strapping pin) |
| GND (pin 9, pad 19) | GND | Ground pour |

Unused pins (GPIO0, 1, 6, 7, 10, RXD, TXD) are marked no-connect.

## Design decisions

**USB-C power.** USB-C chargers only supply 5 V once they see a 5.1 kΩ pull-down on each CC pin, so R1 and R2 sit on CC1 and CC2. Without them, many chargers and C-to-C cables would not power the board.

**Native USB instead of a USB-serial chip.** The ESP32-C3 has a USB Serial/JTAG controller on GPIO18/19, so J1's D+/D− go straight to the module. The connector's two D+ pads and two D− pads are joined so the cable works either way up. Because the pairs interleave, one pair is joined on the front layer and the other through vias on the back.

**3.3 V regulator.** The AP2112K-3.3 gives up to 600 mA, enough for the ESP32-C3's current peaks during Wi-Fi transmit. It has 10 µF on its input and output, and its EN pin is tied to 5 V so it is always on.

**Decoupling.** A 10 µF and a 0.1 µF capacitor sit right at the module's 3V3 pin, with the 0.1 µF closest. The large one handles the slower bursts, the small one the fast spikes.

**Reset circuit.** EN has a 10k pull-up and a 1 µF capacitor to ground. The RC delay holds the chip in reset for a few milliseconds at power-up, until the 3.3 V rail has settled. SW1 pulls EN low to restart.

**Strapping pins.** The ESP32-C3 reads GPIO2, GPIO8 and GPIO9 at reset to decide how to boot. GPIO2 and GPIO8 have 10k pull-ups so the chip always boots normally. GPIO9 has an internal pull-up and goes to SW2: hold BOOT while pressing RESET to enter download mode for recovery flashing.

**Antenna.** The module's PCB antenna hangs off the top edge of the board, and the footprint's keep-out zone keeps copper and the ground pour away from it so the Wi-Fi signal isn't blocked.

**Sensor placement.** The SHT31 plugs into J2 on the left edge, away from the regulator and the module, which both warm up and would push the temperature reading high.

**Hand-solderable parts.** Resistors, capacitors and LEDs use 0805 footprints with enlarged hand-solder pads. Buttons and the header are through-hole.

**Ground.** Both layers are filled with ground copper, with vias joining isolated patches to the back plane. Most pads use thermal reliefs for easier soldering; U1, C4 and J1, where tracks left room for only one spoke, connect solidly.

**SHT31 pin order.** Common SHT31 modules are pinned VIN, GND, SCL, SDA. Plugged into J2, that puts SCL on GPIO4 and SDA on GPIO5, the reverse of the net names. The ESP32-C3 can route I²C to any GPIO, so the firmware simply swaps them (`Wire.begin(SDA=5, SCL=4)`) and the board needs no change. Check the order on your module before plugging it in.

## Bill of materials

| Ref | Qty | Value | Part number | Package |
|---|---|---|---|---|
| U2 | 1 | ESP32-C3-WROOM-02 | ESP32-C3-WROOM-02-N4 | RF module |
| U1 | 1 | AP2112K-3.3 | AP2112K-3.3TRG1 | SOT-23-5 |
| J1 | 1 | USB-C receptacle (USB 2.0, 16 pin) | TYPE-C-31-M-12 | SMD |
| J2 | 1 | SHT31 header | 1×4 female header, 2.54 mm | THT |
| C1, C2, C4 | 3 | 10 µF | CL21A106KOQNNNE | 0805 |
| C3 | 1 | 0.1 µF | CL21B104KBCNNNC | 0805 |
| C5 | 1 | 1 µF | CL21B105KBFNNNE | 0805 |
| R1, R2 | 2 | 5.1 kΩ | 0805W8F5101T5E | 0805 |
| R3, R4, R5 | 3 | 10 kΩ | 0805W8F1002T5E | 0805 |
| R6, R7 | 2 | 330 Ω | 0805W8F3300T5E | 0805 |
| D1, D2 | 2 | LED, red (D1) and green (D2) | any 0805 LED | 0805 |
| SW1, SW2 | 2 | Tactile switch | 6 × 6 mm through-hole | THT |
| — | 1 | SHT31 breakout module | plugs into J2 | — |

Machine-readable files: [BOM](hardware/assembly/esp32c3-sensor-bom.csv) · [pick-and-place](hardware/assembly/esp32c3-sensor-all-pos.csv)

## Ordering the board

Upload [`esp32c3-sensor-gerbers.zip`](hardware/fabrication/esp32c3-sensor-gerbers.zip) to any PCB maker and choose:

- 2 layers, 1.6 mm, 1 oz copper, green mask, HASL finish
- **Minimum drill 0.2 mm.** The ESP32-C3-WROOM-02 footprint has 0.2 mm holes in its centre ground pad; some fabs list this as an advanced option.

For assembled boards, also upload the BOM and pick-and-place files. Check the assembly preview for the rotation of U2, J1, U1 and the LEDs before paying.

## Firmware

[`firmware/esp32c3-sensor/esp32c3-sensor.ino`](firmware/esp32c3-sensor/esp32c3-sensor.ino) (Arduino)

1. In the Arduino IDE, install the **esp32** board package by Espressif and the **Adafruit SHT31 Library** (it pulls in Adafruit BusIO).
2. Select **ESP32C3 Dev Module** and set **USB CDC On Boot: Enabled**, so serial output goes over the built-in USB.
3. Set `WIFI_SSID` and `WIFI_PASS` at the top of the sketch. Optionally paste a ThingSpeak Write API Key into `THINGSPEAK_KEY`.
4. Plug in USB-C and upload. If the board ever stops responding to uploads, hold BOOT, tap RESET, and upload again.

Behaviour: a reading every 3 s (BOOT toggles 1 s), a short blink of D2 per reading, fast flashing above `tempLimit` (31.5 °C) or `humLimit` (80 %), and an upload to ThingSpeak every 20 s when a key is set.

## Simulation

The same firmware runs on an emulated ESP32-C3 in [Wokwi](https://wokwi.com), with an SHT31 model whose temperature and humidity you set with sliders.
[Try it live on Wokwi](https://wokwi.com/projects/482629762518115329): press play, then click the SHT31 to change the readings.

![Custom board drawing for Wokwi](docs/images/wokwi-custom-board.png)

Files in [`simulation/wokwi/`](simulation/wokwi):

| File | Purpose |
|---|---|
| `sketch.ino` | Firmware (same as `firmware/`) |
| `diagram.json` | Wiring on Wokwi's ESP32-C3-DevKitM-1, with the board's exact pins: sensor on GPIO4/5, BOOT on GPIO9, status LED on GPIO3 |
| `sht31.chip.json`, `sht31.chip.c` | SHT31 model: answers at 0x44 with real SHT31 status and measurement responses, including CRC |
| `libraries.txt` | Adafruit SHT31 Library, Adafruit BusIO |
| `my-board/` + `diagram-custom-board.json` | Optional: this board's own outline as a Wokwi custom board (experimental) |

To run it: create a new ESP32-C3 project on Wokwi (wokwi.com/projects/new/esp32-c3), paste `sketch.ino` and `diagram.json`, add a Custom Chip named `sht31` (C) and paste the two chip files into it, fill in `libraries.txt`, then press play. Click the SHT31 to move the sliders.

## Repository layout

```
hardware/
  kicad/          KiCad 10 project (.kicad_pro, .kicad_sch, .kicad_pcb)
  fabrication/    Gerber and drill files, plus a ready-to-upload zip
  assembly/       BOM and pick-and-place (CPL) files
  esp32c3-sensor-schematic.pdf
firmware/         Arduino sketch
simulation/wokwi/ Wokwi project files and SHT31 model
docs/images/      Render, schematic and simulation images
```

## Known limitations and ideas for v1.1

- **No ESD protection on USB.** Add a TVS array such as USBLC6-2SC6 on D+/D−.
- **No fuse on VBUS.** A small polyfuse would protect against shorts.
- **No mounting holes.** Add M2 or M3 holes in the corners for an enclosure.
- **No UART or test-point header.** GPIO20/21 (RXD/TXD) are unused and could be broken out for debugging.
- **0.2 mm drill requirement** comes from the module footprint's centre-pad holes. Enlarging them to 0.3 mm would keep the board on standard fab settings.
- **Simulation:** RESET is not modelled; use Wokwi's restart button.

## License

[MIT](LICENSE) © 2026 Aarushhi Mitra
