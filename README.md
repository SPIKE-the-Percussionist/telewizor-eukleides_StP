# EUKLEIDES StP

19 geometric patterns for the Razmasynth Telewizor FR-4, a black-and-white video synth module for eurorack.

By SPIKE the Percussionist ([@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist)). Telewizor hardware and original firmware by [Razmasynth](#credits).

![The title screen](images/title.png)

**[How to install](#how-to-install)**

**[Read the manual (PDF)](EUKLEIDES_StP_manual.pdf)**: every pattern, and what CV, TRIG and FX do in it.

## The patterns

All nineteen patterns by [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist).

![All the patterns](images/patterns.png)

| | Pattern | What it does |
|---|---|---|
| 0 | **Wireframe** | A 3D wire shape turning in space: cube, pyramid, octahedron and star. |
| 1 | **Ripples** | Drops land on a pond and send out pairs of rings, up to six drops at once. |
| 2 | **Harmonograph** | Two swinging pendulums steer a pen, like the Victorian drawing machine. The swing dies down, so the figure spirals inward. |
| 3 | **Moiré fans** | Two fans of straight lines spread from two drifting points and make moiré patterns, like flickering lasers. |
| 4 | **Ribbon** | A line whose two ends follow different looping paths. Its last 14 places stay behind as echoes, so it sweeps out a twisting ribbon. |
| 5 | **Phase loop** | An X/Y scope with one input: the CV now against the CV a moment ago. A sine LFO draws an oval, a triangle draws a diamond. An LFO of about 1 Hz or faster works best. |
| 6 | **String art** | Each trig stretches a thread between two edges, by turns top to bottom and left to right. One end is the CV now, the other the CV at the last trig. After 48 threads the screen wipes. |
| 7 | **Truchet** | A grid of 80 tiles that join up into long winding paths. Tiles flip one at a time, so the paths keep changing. |
| 8 | **Polygon whirl** | Fourteen shapes nested inside each other, each a little twisted, so the corners trace spiral arms. |
| 9 | **Polar trace** | An oscilloscope bent into a circle: the last 64 CV readings go round a loop that slowly turns. An LFO becomes a flower or a cog. |
| 10 | **Maurer rose** | Points jump round a rose curve and straight lines join them, weaving a lace of 120 threads. |
| 11 | **Epicycles** | Circles riding on each other's rims, like the old machines of the planets. A pen on the last one draws a looping trail. |
| 12 | **Compass & ruler** | Euclid's constructions, drawn live: the equilateral triangle, the hexagon flower, the square and the pentagon with its star. |
| 13 | **Golden spiral** | Golden rectangles, each cut into a square and a smaller golden rectangle, with the spiral running through them. The zoom never ends. |
| 14 | **Möbius strip** | A band with a half twist, turning in space, with ribs flowing round it. |
| 15 | **Shape breather** | Seven copies of one outline, one inside the other, turning against each other. |
| 16 | **Tesseract** | A 4D cube, 16 corners and 32 edges, turning through the fourth dimension. |
| 17 | **Wave ridges** | Sixteen lines from back to front with four peaks rolling through them. The nearer lines hide the ones behind. |
| 18 | **Circle packing** | Seeds drop at random and grow into circles until they touch a neighbour or the edge, up to 46 of them. |

## Files

| | |
|---|---|
| `EUKLEIDES_StP.hex` | compiled and ready to upload |
| `SPIKE_Telewizor_Geometries/` | the full sketch, as it runs on my module |
| `EUKLEIDES_StP_manual.pdf` | the manual |

## How to install

For the **Telewizor FR-4 Edition**. Not tested on the newer Telewizor 26'. You need a USB cable that fits the Arduino Nano on the module and carries data (some only charge).

> **First: rack power off. Then take the module out, and unplug the ribbon cable and every patch cable.** Never connect USB while the module has rack power. A patched cable can also make the upload fail.

### 1. Get ready

1. On this page, click **Code**, then **Download ZIP**, and unzip it.
2. Install the [Arduino IDE](https://www.arduino.cc/en/software) and open it.
3. In **Tools > Board > Boards Manager**, install **Arduino AVR Boards**.
4. In **Tools > Manage Libraries**, install **TVout** (1.0.2).
5. In your `Documents/Arduino/libraries` folder, open `TVout` and copy the `TVoutfonts` folder that's inside it up into `libraries`, next to `TVout`.

### 2. Connect the module

1. Plug the module into your computer by USB.
2. Choose **Tools > Board > Arduino AVR Boards > Arduino Nano**.
3. Choose **Tools > Processor > ATmega328P (Old Bootloader)**.
4. Choose the module in **Tools > Port**. Not sure which it is? It's the one that disappears when you unplug the cable.

### 3. Save the firmware that's on it now

Installing replaces the module's firmware, so make a copy first. This step uses `avrdude`, which comes with Arduino AVR Boards. It's in:

- **Mac:** `~/Library/Arduino15/packages/arduino/tools/avrdude/`
- **Windows:** `%LOCALAPPDATA%\Arduino15\packages\arduino\tools\avrdude\`

In there, open the version folder, then `bin`. Run it in a terminal, with your own port in place of `PORT`:

```
avrdude -c arduino -b 57600 -p atmega328p -P PORT -U flash:r:my_backup.hex:i
```

### 4. Install

1. In the Arduino IDE, open `SPIKE_Telewizor_Geometries/SPIKE_Telewizor_Geometries.ino`.
2. Click **Upload** (the arrow) and wait for it to say it's done.

Or skip the sketch and send the ready-made file with `avrdude`:

```
avrdude -c arduino -b 57600 -p atmega328p -P PORT -D -U flash:w:EUKLEIDES_StP.hex:i
```

### 5. Put it back

Unplug USB **first**. Then reconnect the ribbon cable, the same way round as before, and turn the rack on. **MENU** steps through the patterns, and the module remembers the last one.

### If it doesn't work

- **"not in sync" or it can't connect:** check that every patch cable is out, then try the other bootloader: **ATmega328P** in the IDE, or `-b 115200` with `avrdude`.
- **No port shows up:** try another USB cable. Some Nano copies also need a CH340 driver.
- **"fontALL.h: No such file":** the `TVoutfonts` folder isn't in place (step 1.5).
- **The picture stays inverted, or MENU acts up:** your buttons are wired the other way. Change `#define FR4_BUTTONS 1` to `0` in the sketch and upload it again. The `.hex` is the `1` version.

## Building from the command line

```
arduino-cli compile -b arduino:avr:nano SPIKE_Telewizor_Geometries
```

29120 / 30720 bytes of flash, 339 bytes of RAM globals.

## Credits

- **Telewizor** hardware and original firmware: Razmasynth, (c) Benoit Bender & Kévin Tkac 2016/2026
- **CV reading**: from TVout-Oscilloscope v1.1, (c) Juerg Wullschleger 2011, [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), modified; its fast analog reading is based on code by Anatoly Kuzmenko
- **TVout** library: (c) 2010 Myles Metzer, MIT-style licence (not included here)

## Licence

Shared with Razmasynth's permission under [Creative Commons Attribution 4.0 (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/): use it, change it and share it, as long as you give credit and say what you changed. Credit line:

> Telewizor by Razmasynth (Benoit Bender & Kévin Tkac), patterns by SPIKE the Percussionist

Other people's work keeps its own licence:

- the parts from **TVout-Oscilloscope** by Juerg Wullschleger are under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/)
