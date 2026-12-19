![](../../workflows/gds/badge.svg) ![](../../workflows/docs/badge.svg) ![](../../workflows/test/badge.svg) ![](../../workflows/fpga/badge.svg)

# Christmas tree - Maligayang Pasko!
VGA Playground link: https://vga-playground.com/?repo=https://github.com/alexandercoabad/ChristmasTREE


https://github.com/user-attachments/assets/5ccb7ce0-362f-4c48-bbb0-46bcfe8f8fcc

## Layout



<img width="871" height="471" alt="Screenshot 2026-11-13 at 2 15 17 PM" src="https://github.com/user-attachments/assets/395723f4-da3b-4191-8928-f311f8a11a22" />

<img width="1227" height="618" alt="Screenshot 2026-11-13 at 2 15 35 PM" src="https://github.com/user-attachments/assets/b9484671-1ce5-420b-88ad-fe8446d8b911" />

Link to 3D view: https://gds-viewer.tinytapeout.com/?model=https://alexandercoabad.github.io/ChristmasTREE/tinytapeout.oas&pdk=gf180mcuD

## Run it on a XIAO RP2040

The same scene, plus Christmas music, also runs on a Seeed XIAO RP2040 with a TinyVGA Pmod and an Audio Pmod.
Firmware, wiring, a ready-to-flash UF2 and a Verilog-vs-C verification are in [xiao_rp2040/](xiao_rp2040/).
The contest write-up is in [xiao_rp2040/docs/Maligayang_Pasko_XIAO_submission.docx](xiao_rp2040/docs/Maligayang_Pasko_XIAO_submission.docx).
It can also be played with an optional Tiny Tapeout Gamepad Pmod and an SNES-style controller (pause, snow, sky, speed, songs, volume) - see [xiao_rp2040/README.md](xiao_rp2040/README.md).

> **AI assistance disclosure:** This project is AI-assisted. The XIAO RP2040 port in [`xiao_rp2040/`](xiao_rp2040/) (firmware, VGA and audio drivers, verification scripts, documentation and the contest write-up) was developed with **Claude Sonnet 5.5 (Free Account)**, an AI model by Anthropic, and was directed, wired up and tested on real hardware by Alexander Co Abad. The Tiny Tapeout Verilog design in `src/` is by Alexander Co Abad.



https://github.com/user-attachments/assets/b15622c5-ce15-4f9c-928a-5bfb6707b9e6

Demo with gamepad


https://github.com/user-attachments/assets/7dcb4e61-e3f6-4577-b8ce-09bcfed80292




## What is Tiny Tapeout?

Tiny Tapeout is an educational project that aims to make it easier and cheaper than ever to get your digital and analog designs manufactured on a real chip.

To learn more and get started, visit https://tinytapeout.com.

## Set up your Verilog project

1. Add your Verilog files to the `src` folder.
2. Edit the [info.yaml](info.yaml) and update information about your project, paying special attention to the `source_files` and `top_module` properties. If you are upgrading an existing Tiny Tapeout project, check out our [online info.yaml migration tool](https://tinytapeout.github.io/tt-yaml-upgrade-tool/).
3. Edit [docs/info.md](docs/info.md) and add a description of your project.
4. Adapt the testbench to your design. See [test/README.md](test/README.md) for more information.

The GitHub action will automatically build the ASIC files using [LibreLane](https://www.zerotoasiccourse.com/terminology/librelane/).

## Enable GitHub actions to build the results page

- [Enabling GitHub Pages](https://tinytapeout.com/faq/#my-github-action-is-failing-on-the-pages-part)

## Resources

- [FAQ](https://tinytapeout.com/faq/)
- [Digital design lessons](https://tinytapeout.com/digital_design/)
- [Learn how semiconductors work](https://tinytapeout.com/siliwiz/)
- [Join the community](https://tinytapeout.com/discord)
- [Build your design locally](https://www.tinytapeout.com/guides/local-hardening/)

## What next?

- [Submit your design to the next shuttle](https://app.tinytapeout.com/).
- Edit [this README](README.md) and explain your design, how it works, and how to test it.
- Share your project on your social network of choice:
  - LinkedIn [#tinytapeout](https://www.linkedin.com/search/results/content/?keywords=%23tinytapeout) [@TinyTapeout](https://www.linkedin.com/company/100708654/)
  - Mastodon [#tinytapeout](https://chaos.social/tags/tinytapeout) [@matthewvenn](https://chaos.social/@matthewvenn)
  - X (formerly Twitter) [#tinytapeout](https://twitter.com/hashtag/tinytapeout) [@tinytapeout](https://twitter.com/tinytapeout)
  - Bluesky [@tinytapeout.com](https://bsky.app/profile/tinytapeout.com)
