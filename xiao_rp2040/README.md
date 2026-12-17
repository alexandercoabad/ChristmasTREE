# Run the tree on a Seeed XIAO RP2040 (with Christmas music)

This folder is an add-on to the Tiny Tapeout design in `../src`. It draws the **same picture** on a
[Seeed Studio XIAO RP2040](https://www.seeedstudio.com/XIAO-RP2040-v1-0-p-5026.html) and plays two
carols through a Tiny Tapeout Audio Pmod. It does not touch `src/`, `info.yaml` or the CI workflows.

![preview](docs/preview.png)

*The real setup: XIAO RP2040 + Tiny VGA Pmod + Audio Pmod, running on a Dell VGA monitor.*

![setup](docs/setup_photo.jpg)

> **AI assistance disclosure:** This project is AI-assisted. The XIAO RP2040 port in [`xiao_rp2040/`](xiao_rp2040/) (firmware, VGA and audio drivers, verification scripts, documentation and the contest write-up) was developed with **Claude Sonnet 5.5 (Free Account)**, an AI model by Anthropic, and was directed, wired up and tested on real hardware by Alexander Co Abad. The Tiny Tapeout Verilog design in `src/` is by Alexander Co Abad.

Contest write-up: [docs/Maligayang_Pasko_XIAO_submission.docx](docs/Maligayang_Pasko_XIAO_submission.docx)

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
| 3V3 | -    | **VCC (required!)** | 6 or 12 |

Audio ([Audio Pmod](https://github.com/MichaelBell/tt-audio-pmod), mono PWM input):

| XIAO pin | GPIO | Audio Pmod |
|---|---|---|
| D1  | GP27 | audio input (pin 10 on the standard Pmod layout - check the board's silkscreen) |
| GND | -    | GND |
| 3V3 | -    | VCC (connect it, the Pmods need power) |

Pin numbers are defined in `firmware/main.c` (`PIN_PIXEL_BASE`, `PIN_VSYNC`, `PIN_AUDIO`) and the pixel byte
layout in `firmware/engine.h`. GP5 is not exposed on the XIAO and is left unused.

## No picture? Troubleshooting
1. **Watch the XIAO's small LED** after flashing: it lights up while the picture is prepared (a second or so), then
   blinks once a second. Blinking means the video output is running, so check wiring/monitor. Solid on or never
   blinking means the firmware is not running properly.
2. **Flash `diagnostics/xmas_vga_testbars.uf2`** (same drag-and-drop steps). It shows 8 colour bars with a white
   frame and does not use the tree code. Bars visible: wiring and monitor are fine. No bars: wiring, GND, cable or monitor input.
3. Wiring checks: **3V3 connected to the Pmod's VCC pin (the VGA Pmod does not work without it)**; GND connected to the Pmod; Pmod pin 1 is at the end marked 1 on its silkscreen; pins D6, D8, D9, D0
   (top row) and D7, D10, D4, D5 (bottom row) match the table; use the monitor's VGA input; try another VGA cable or monitor.
4. Some monitors show "no signal" for a second or two after power-up. Wait a few seconds.

## No sound? (Audio Pmod)
The Audio Pmod input is **J1 pin 10 ("pwm")**, i.e. the 4th pin of the row that holds pins 7-10 on the pin header
(the header that plugs into a Tiny Tapeout board, not the socket next to it). Connect D1 there, plus GND and 3V3.
Flash `diagnostics/xmas_vga_squaretone.uf2`: it sends plain 1-bit 440/660 Hz tones on D1, the same kind of signal a
Tiny Tapeout design sends. Tones heard: wiring is right, and the normal firmware plays the song as square waves the same way. Silent: check the pin,
the jumper (jack vs piezo), the volume trim pot, and 3V3/GND.

## How it works
* **Video** - 640x480 @ 60 Hz, system clock 252 MHz (10 x 25.2 MHz pixel clock). The picture is 320x240,
  pixel-doubled. One PIO state machine sends one byte per sample (6 colour bits + HSync); DMA streams one
  scan line at a time from a pointer table, so the CPU is free.
* **Picture** - `firmware/scene.c` is a bit-exact C model of `src/project.v`. `firmware/engine.c` draws it
  once, then each frame only updates the falling snow, and every 16 frames the twinkling lights, baubles and star.
* **Audio** - core 1 plays "Jingle Bells" and "We Wish You a Merry Christmas" (public domain) in a loop as plain
  square waves on D1, like a Tiny Tapeout design would (the PWM hardware makes each note, so the CPU does almost nothing).
  This is what the Audio Pmod needs. `diagnostics/xmas_vga_pwm_audio.uf2` is the smoother 250 kHz PWM synth version
  (build option `-DAUDIO_PWM_WAVE=ON`) - quieter through the Pmod. Edit the note tables in `audio.c` to change the tune.
  `audio/xmas_tune_preview.wav` is a computer-rendered preview of the PWM version.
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
* Tiny Tapeout scene design (Verilog, `../src`): **Alexander Co Abad**.
* XIAO RP2040 port, VGA driver and music synthesiser: developed with **Claude Sonnet 5.5 (Free Account)** (Anthropic),
  directed and hardware-tested by Alexander Co Abad. The picture was verified against the Verilog as described above,
  and the finished build (picture and sound) was tested on a real XIAO RP2040 with the Tiny VGA Pmod and Audio Pmod.
* Music: "Jingle Bells" and "We Wish You a Merry Christmas" (public domain), arranged for the firmware.
* Built with the Raspberry Pi Pico SDK. Pmods by Tiny Tapeout (https://github.com/mole99/tiny-vga, https://github.com/MichaelBell/tt-audio-pmod).
