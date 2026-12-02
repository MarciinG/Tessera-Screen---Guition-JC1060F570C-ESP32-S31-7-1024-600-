# Tessera for the Guition JC1060F570C

A fork of [Tessera](https://github.com/MaxGramser/homeassistant_espscreen) that adds one screen: the
**Guition JC1060F570C** (sold as JC1060F570C_I_W_Y, with or without its case), a 7-inch 1024 x 600 touch screen built
around the **ESP32-S31**. Tessera turns ESP32 touch screens into Home Assistant control panels: you build pages of
tiles in an editor in Home Assistant, and the screen shows them and controls your home.

> [!WARNING]
> **Experimental.** The firmware for this board builds, but it has not yet been tried on a real screen. The panel
> timings, the colour order, the touch panel and Ethernet come from Guition's own board files and have to be confirmed
> on the hardware. See the test checklist in [docs/JC1060F570C.md](docs/JC1060F570C.md) and please report what you
> find in this repository's issues.

## The screen

| | |
|---|---|
| Chip | ESP32-S31 (RISC-V, 320 MHz), 16 MB flash, octal PSRAM |
| Display | 7 inch, 1024 x 600 RGB panel, about 170 dpi |
| Touch | GT911, capacitive |
| Network | Wi-Fi and Fast Ethernet (IP101 PHY on RMII) |
| Audio | ES8389 codec, two speakers (NS4150 amplifiers), two microphones |
| Other | microSD slot (not used by Tessera yet) |
| USB | one USB-C port, the chip's own USB (flashing and logs) |

Tessera lays it out like the other 7-inch screens: a 4 x 4 grid lying down and 2 x 7 standing up.

Not to be confused with the **JC1060P470**, an ESP32-P4 screen of the same size, which Tessera itself supports.

## What is different from Tessera

- **The board.** `packages/boards/guition-jc1060f570c.yaml` (the panel, touch, backlight and logger) and
  `packages/hardware/esp32s31-rgb.yaml` (the chip, its PSRAM and ESP-IDF 6.1).
- **Ethernet.** ESPHome does not yet allow an RMII PHY on the ESP32-S31, so this repository carries a patched copy of
  ESPHome's `ethernet` component in [components/ethernet](components/ethernet/README.md). It is used only by this
  board. When ESPHome supports it natively, the copy goes away. A request to ESPHome is drafted in
  [docs/research/esphome-issue-s31-rmii.md](docs/research/esphome-issue-s31-rmii.md).
- **Audio.** ESPHome has no driver for the board's ES8389 codec, so this repository has one,
  [components/es8389](components/es8389/README.md), built from Espressif's own driver. The speakers and microphones
  work as on Tessera's other boards with sound: media player, announcements, voice assistant, calls.
- **The ESP32-S31 in the app.** The add-on, the web flasher and the troubleshooting reports know the chip.
- **The addresses.** The add-on and the screens fetch their packages, fonts and firmware from this repository instead
  of the original, so a screen installed from here builds with this board in it.

Everything else (the editor, the cards, the add-on) is Tessera's, unchanged.

## Requirements

- Home Assistant with the Supervisor (Home Assistant OS or Supervised), to run the app.
- The app builds with its own **ESPHome 2026.11.1**. This board needs ESPHome 2026.11.x and ESP-IDF 6.1, which the
  app's build takes care of. The patched Ethernet component accepts only ESPHome 2026.11.x.
- A USB-C cable for the first flash.

## Install

[![Add this repository to your Home Assistant](https://my.home-assistant.io/badges/supervisor_add_addon_repository.svg)](https://my.home-assistant.io/redirect/supervisor_add_addon_repository/?repository_url=https%3A%2F%2Fgithub.com%2FMarciinG%2FTessera-Screen---Guition-JC1060F570C-ESP32-S31-7-1024-600-)

The button adds this repository (not the official Tessera one). In the App store the app is then listed under
**Tessera (fork with the Guition JC1060F570C)** as **Tessera Screen Manager (dev)**. The official app is called
Tessera Screen Manager and sits under its own repository: install this one, not that one.

1. In Home Assistant, open Settings, Apps (Add-ons), App store, the menu at the top right, Repositories, and add:

   ```
   https://github.com/MarciinG/Tessera-Screen---Guition-JC1060F570C-ESP32-S31-7-1024-600-
   ```

2. Install **Tessera Screen Manager** from that repository and start it. Home Assistant builds the app from this
   repository on the first install, which takes a few minutes.
3. Open Tessera, choose New screen, and pick **Guition JC1060F570C**.
4. Connect the screen over USB-C and flash it from the app. If the browser or the app does not find the chip, flash the
   firmware file with esptool instead (docs/JC1060F570C.md says how).
5. The screen joins Wi-Fi (or Ethernet, when a cable is plugged in) and Home Assistant, and Tessera sends it its pages.

This app is separate from the official Tessera app: it has its own data. If you already run the official app, your
other screens stay with it; you can run both side by side, or move your screens over to this one.

## Ethernet

The board's IP101 PHY runs at 100 Mbit/s on the ESP32-S31's RMII pins, with its 50 MHz reference clock in on GPIO13,
MDC on GPIO53, MDIO on GPIO10 and the PHY's reset on GPIO17. When both are present the screen prefers Ethernet and
falls back to Wi-Fi. The configuration is in `packages/hardware/guition-jc1060f570c-ethernet.yaml`.

## Not done yet

- A test on a real screen (display, touch, colours, backlight, Ethernet, sound and microphones).
- The microSD slot.
- A standby key: the board's boot pins are lines of the panel, so there is none.

## Documentation

- [docs/JC1060F570C.md](docs/JC1060F570C.md): this board in detail, flashing, Ethernet and the test checklist.
- [components/ethernet/README.md](components/ethernet/README.md): what the Ethernet patch changes and how to keep it
  up to date.
- [components/es8389/README.md](components/es8389/README.md): the audio codec's driver.
- Tessera's own documentation for everything else: [docs/README.md](docs/README.md) and
  [README_EXTENDED.md](README_EXTENDED.md). Those files describe Tessera as a whole and list all of its screens.

## Credits and license

Tessera is made by its original author and contributors, at
[github.com/MaxGramser/homeassistant_espscreen](https://github.com/MaxGramser/homeassistant_espscreen). This fork
only adds the board above; the goal is to offer it back to Tessera
([docs/research/upstream-pull-request.md](docs/research/upstream-pull-request.md) says how). If Tessera is useful to you,
please support its author through the links in the original repository.

The license is the same as Tessera's, see [LICENSE](LICENSE). The Ethernet component is based on ESPHome and keeps
its license, see [components/ethernet/LICENSE](components/ethernet/LICENSE). The ES8389 driver carries Espressif's
register sequences under the Apache License 2.0, see [components/es8389/LICENSE](components/es8389/LICENSE). Both
are listed in [NOTICE](NOTICE).
