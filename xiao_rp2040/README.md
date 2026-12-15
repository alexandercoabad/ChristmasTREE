# Run the tree on a Seeed XIAO RP2040 (with Christmas music)

This folder is an add-on to the Tiny Tapeout design in `../src`. It draws the **same picture** on a
[Seeed Studio XIAO RP2040](https://www.seeedstudio.com/XIAO-RP2040-v1-0-p-5026.html) and plays two
carols through a Tiny Tapeout Audio Pmod. It does not touch `src/`, `info.yaml` or the CI workflows.

![preview](docs/preview.png)

## Quick start
1. Hold the **B (BOOT)** button on the XIAO, plug in USB-C, release. A drive named `RPI-RP2` appears.
2. Drag [`xmas_vga.uf2`](xmas_vga.uf2) onto it. The board restarts by itself.
3. Wire it as below, connect a monitor, and the tree appears.

## Wiring
The XIAO takes the place of the chip: same signals, same [TinyVGA Pmod](https://github.com/mole99/tiny-vga).

| XIAO pin | GPIO | Signal (see `info.yaml`) | TinyVGA Pmod pin |
|---|---|---|---|
| D6  | GP0  | R1 (`uo[0]`)    | 1 |
| D8  | GP2  | G1 (`uo[1]`)    | 2 |
| D9  | GP4  | B1 (`uo[2]`)    | 3 |
| D0  | GP26 | VSync (`uo[3]`) | 4 |
| D7  | GP1  | R0 (`uo[4]`)    | 7 |
| D10 | GP3  | G0 (`uo[5]`)    | 8 |
| D4  | GP6  | B0 (`uo[6]`)    | 9 |
| D5  | GP7  | HSync (`uo[7]`) | 10 |
| GND | -    | GND             | 5 or 11 |

Audio ([Audio Pmod](https://github.com/MichaelBell/tt-audio-pmod), mono PWM input):

| XIAO pin | GPIO | Audio Pmod |
|---|---|---|
| D1  | GP27 | audio input (pin 10 on the standard Pmod layout - check the board's silkscreen) |
| GND | -    | GND |

Pin numbers are defined in `firmware/main.c` (`PIN_PIXEL_BASE`, `PIN_VSYNC`, `PIN_AUDIO`) and the pixel byte
layout in `firmware/engine.h`. GP5 is not exposed on the XIAO and is left unused.

## How it works
* **Video** - 640x480 @ 60 Hz, system clock 252 MHz (10 x 25.2 MHz pixel clock). The picture is 320x240,
  pixel-doubled. One PIO state machine sends one byte per sample (6 colour bits + HSync); DMA streams one
  scan line at a time from a pointer table, so the CPU is free.
* **Picture** - `firmware/scene.c` is a bit-exact C model of `src/project.v`. `firmware/engine.c` draws it
  once, then each frame only updates the falling snow, and every 16 frames the twinkling lights, baubles and star.
* **Audio** - core 1 synthesises a music-box tone (`firmware/audio.c`) and outputs it as 250 kHz PWM.
  Plays "Jingle Bells" and "We Wish You a Merry Christmas" (public domain) in a loop. Edit the note tables
  to change the tune; `AUDIO_VOLUME_PCT` sets the level. `audio/xmas_tune_preview.wav` is a computer-rendered preview.

## Check it against the Verilog
```
cd xiao_rp2040/verify
./run_verify.sh        # needs iverilog + gcc, about a minute
```
It simulates `../../src` at 12 animation-frame values and compares: the C model at full 640x480 and the
frame-buffer engine at its 320x240 sample points. Both report 0 mismatches. If you change `src/project.v`,
re-run `python3 tools/gen_tables.py` (rebuilds the font/star/bauble tables) and port the logic change into
`firmware/scene.c`.

## Build the firmware yourself
Install the [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk) (or use the VS Code
"Raspberry Pi Pico" extension), then:
```
cd xiao_rp2040/firmware
cmake -B build -DPICO_SDK_PATH=/path/to/pico-sdk
cmake --build build -j
```
The result is `build/xmas_vga.uf2` (board: `seeed_xiao_rp2040`, runs from RAM).

## Credits
Scene design (Verilog): Alexander Co Abad. XIAO RP2040 port, VGA driver and music synth: written with the help of
Claude (Anthropic) and verified against the Verilog as described above. Built with the Raspberry Pi Pico SDK.
The PIO/DMA video and PWM audio output were compiled but not hardware-tested when this was written.
