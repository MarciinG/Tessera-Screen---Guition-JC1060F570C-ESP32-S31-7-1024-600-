# Ethernet with an RMII PHY on the ESP32-S31

Based on ESPHome 2026.11.1's `esphome/components/ethernet` (license alongside). It replaces ESPHome's own component
for the boards whose files have an `ethernet:` block (tools/generate_entries.py lists it beside `smart_display`), which
is the Guition JC1060F570C alone.

Why: the JC1060F570C has an IP101 PHY on RMII (Fast Ethernet). The ESP32-S31's EMAC takes RMII as well as RGMII, and
ESP-IDF 6.1 drives it, but ESPHome 2026.11 refuses an RMII PHY on the ESP32-S31 ("requires RMII interface and is only
supported on ESP32 classic and ESP32-P4") and starts the S31's EMAC with ESP-IDF's default configuration for the chip,
which is RGMII. Until ESPHome allows it, this copy does.

What differs from upstream, and nothing else:

- `__init__.py`: an RMII PHY type is allowed on the ESP32-S31 (with ESP-IDF 6.1 or newer), and then sets the define
  `USE_ETHERNET_S31_RMII`. `_check_esphome_version()` refuses any ESPHome but 2026.11.x, with a message that says
  what to do: the component reaches into ESPHome's core and network component, and a copy of another release is not
  known to build.
- `ethernet_component_esp32.cpp`: under `USE_ETHERNET_S31_RMII`, the EMAC's interface is RMII and its data pads are
  the S31's RMII pads (TX_EN 12, TXD0 8, TXD1 9, CRS_DV 15, RXD0 19, RXD1 18, the only ones its IO MUX has for RMII,
  esp_hal_emac/esp32s31/emac_periph.c), and the clock that would loop back is unused. The reference clock pin, MDC,
  MDIO, the PHY's address and its reset pin come from the YAML as on any RMII board.

When ESPHome allows an RMII PHY on the ESP32-S31 itself, delete this folder and keep the board's `ethernet:` block.
When the app moves to another ESPHome release before that, copy that release's component here again and apply the two
changes above (each is marked `Tessera:`).
