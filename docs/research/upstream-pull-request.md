# Offering the JC1060F570C to Tessera

How to get this board into Tessera itself, so it comes with the official app and its updates. Tessera takes requests
for new boards on its website and code through pull requests to its `dev` branch; GitHub issues are for bugs only.

## 1. The wish on the website

Open https://tessera-maxgramser.on-forge.com/wishlist?category=board, search for "JC1060F570C". Upvote it if it is
there; otherwise add it (New wish, category Board) with:

> **Guition JC1060F570C (ESP32-S31, 7 inch, 1024 x 600)**
>
> Sold as JC1060F570C_I_W_Y. ESP32-S31, 16 MB flash, octal PSRAM, RGB panel 1024 x 600, GT911 touch, ES8389 codec with
> two speakers and two microphones, Fast Ethernet (IP101 on RMII), microSD. Not the JC1060P470 (ESP32-P4).
> A working port (builds with ESPHome 2026.11.1 and ESP-IDF 6.1) is ready as a pull request: board file, ESP32-S31
> support in the app and the flasher, Ethernet and audio through two small components.

## 2. The pull request

The pull request has to come from a GitHub fork of Tessera's repository (the Fork button on its page), with the branch
`upstream-jc1060f570c` of this repository pushed to it. That branch has the board, Ethernet and audio on top of
Tessera's `dev`, without what only this fork needs (its own addresses, its README, its Docker image name).

Open it against `dev` with this text:

---

## What changes

A new experimental board: the Guition JC1060F570C (sold as JC1060F570C_I_W_Y), 7 inch, 1024 x 600, the first
ESP32-S31 board.

- `packages/hardware/esp32s31-rgb.yaml`: the ESP32-S31 with octal PSRAM and ESP-IDF 6.1.0 (the S31 needs it).
- `packages/boards/guition-jc1060f570c.yaml`: RGB panel (ESPHome's `mipi_rgb` RPI model with Guition's pins and
  timings), GT911 touch (polled), LEDC backlight, logger on USB Serial/JTAG. Standard look at 170 dpi, 4 x 4 and 2 x 7.
- Ethernet: ESPHome 2026.11 refuses an RMII PHY on the S31, so `components/ethernet` is ESPHome 2026.11.1's component
  with two marked changes (RMII allowed on the S31, the S31's RMII pads and interface set). It is used by this board
  only and refuses any ESPHome other than 2026.11.x.
- Audio: ESPHome has no ES8389 driver, so `components/es8389` (an `audio_dac` platform that is also an `audio_adc`)
  ports the register sequences of Espressif's esp_codec_dev driver (Apache-2.0, in NOTICE). The board uses
  `features/audio.yaml` with half duplex at 16 kHz and the amplifier part on GPIO42.
- The app: `ESP32-S31` in the web flasher's chip table, `esp32s31` in the RISC-V list of reports, the S31's picture
  engine is `software`.
- IDF 6 moved `esp_private/freertos_debug.h` to `freertos/freertos_debug.h`: `abort_record.cpp` and `loop_record.cpp`
  include whichever exists.
- Docs: docs/JC1060F570C.md, the board tables, the CHANGELOG under Unreleased.

## Related request

(link to the board wish from step 1)

## Validation

- `tools/check.sh --firmware --board jc1060f570c` passes with ESPHome 2026.11.1 (ESP-IDF 6.1).
- The Guition 4848S040 (ESP32-S3, IDF 5.5) still builds.
- Python tests pass, apart from 6 subtests in `tests/test_pictures.py` that fail on `dev` as well.
- **Not tested on a physical screen yet.** The colour order, touch, audio and Ethernet need a real unit;
  docs/JC1060F570C.md has the checklist.

- [x] This pull request targets `dev`.
- [x] I linked the related bug or website wish, when applicable.
- [x] I described relevant tests and limitations.
