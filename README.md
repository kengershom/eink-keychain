# Pebl: an e-ink keychain

A pocket-sized keychain with a red, black and white e-paper display. It shows a to-do list or a picture, and keeps showing it for days with no battery: e-paper only uses power while it changes.

This repo holds the two pieces of software that make it work:

- **[`firmware/eink_frame`](firmware/eink_frame/eink_frame.ino)**: Arduino C++ for a Seeed XIAO ESP32-S3. You upload it once; after that it takes pictures over USB.
- **[`docs/index.html`](docs/index.html)**: the Pebl web tool. A single HTML file, no install and no build step, that turns any photo into the panel's two colour layers and sends it over Web Serial. **[Open the live tool →](https://kengershom.github.io/eink-keychain/)** (Chrome or Edge).

<p align="center"><img src="media/keychain.jpg" width="420" alt="Pebl on a key ring, showing a checklist"></p>

![The Pebl web tool with a checklist loaded](media/web-tool.png)

## How it works

```
 photo ──► web tool (JavaScript) ──► Web Serial over USB-C ──► firmware (C++) ──► SPI ──► e-paper
           crop, tune, dither          "IMG" + 10,000 bytes      draw + report          refresh, then sleep
```

1. **Web tool.** Drop in a photo, then crop, rotate, mirror or invert it and tune brightness, contrast and how much red it picks up. It splits the image into red pixels and the rest, then dithers the rest (Atkinson or Floyd-Steinberg) into two 200 × 200 one-bit layers: black and red. A true-size preview shows exactly what the panel will draw.
2. **Transfer.** The tool finds the board by its USB vendor ID, pings it with `?` until it answers `READY`, then sends `IMG\n` followed by the black layer (5,000 bytes) and the red layer (5,000 bytes).
3. **Firmware.** The board replies `GOT`, draws both layers with GxEPD2, puts the panel to sleep and replies `TIME <ms>` and `DONE`.
4. **Unplug.** The picture stays on the panel at 0 mA.

### Protocol

| Host sends | Board replies |
|---|---|
| `?\n` | `READY` |
| `IMG\n` + 5,000 B black + 5,000 B red | `GOT`, then `TIME <ms>`, then `DONE` |

Each layer is 200 × 200 pixels at 1 bit per pixel, most significant bit first, 25 bytes per row, where 1 means ink. Serial runs at 115200 baud over the board's native USB.

### Why the firmware reports the refresh time

The first build worked once and then stopped with a "busy timeout". It looked like a code bug, but the real cause was jumper wires pushed loosely into the XIAO's holes. A real tri-colour refresh takes about 15 seconds, so the firmware now reports how long each one took and the web tool checks it: a refresh of a few milliseconds means the panel never ran, and the tool tells you which wires to check.

![Firmware excerpt](media/firmware.png)

## Hardware

| Part | Notes |
|---|---|
| Seeed XIAO ESP32-S3 | Native USB, so a browser can talk to it directly |
| Waveshare 1.54" e-Paper (B) V2 | 200 × 200, red / black / white, holds its image unpowered |
| 8-wire cable | Comes with the panel |
| Enclosure | Clear SLA resin shell and back cover, glass window glued with B-7000 |

### Wiring

| Panel | XIAO ESP32-S3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| DIN | D10 (MOSI) |
| CLK | D8 (SCK) |
| CS | D1 |
| DC | D3 |
| RST | D2 |
| BUSY | D4 |

Solder these. Loose jumpers cause exactly the silent failure described above.

## Setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software), the ESP32 board package, and the **GxEPD2** library.
2. Open `firmware/eink_frame/eink_frame.ino`, select **XIAO_ESP32S3**, set **USB CDC On Boot** to Enabled, and upload.
3. Close the Serial Monitor, which would hold the port.
4. Open the [web tool](https://kengershom.github.io/eink-keychain/) in Chrome or Edge (or `docs/index.html` from a local server), drop in an image and press **Send to Pebl**. A refresh takes about 20 seconds.

## The enclosure

The shell went through two SLA prints. The first one looked right in CAD but would not close around the real module: the connector sat 4.4 mm further out than the supplier's CAD, and the ribbon needed about 3 mm more room to bend. Version 2 fixed everything from the inside, so the outer form never changed: connector relief, a pocket for the ribbon, snaps that catch 4× deeper, seven crush ribs to hold the panel, and a groove for a gasket.

| First print fitted to the module | Section cuts, first print vs v2 |
|---|---|
| ![First print](media/first-print.jpg) | ![Section cuts](media/sections.png) |

![Exploded view: shell, module and back cover](media/exploded.jpg)

## Pictures made for the panel

| Dithered in the web tool | On the real panel |
|---|---|
| ![Dithered dog](media/dither-dog.png) | ![The panel showing the dog](media/panel-dog.jpg) |

## Built with

Arduino C++ and [GxEPD2](https://github.com/ZinggJM/GxEPD2) for the firmware; plain HTML, CSS and JavaScript with the Web Serial API for the tool; Rhino for the enclosure.

## License

MIT. See [LICENSE](LICENSE).
