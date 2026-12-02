# Draft: ESPHome issue for RMII Ethernet on the ESP32-S31

Paste into https://github.com/esphome/esphome/issues/new (feature request / bug). Title:

**[ethernet] Allow RMII PHYs (IP101, LAN8720, ...) on the ESP32-S31**

---

### The problem

ESPHome's `ethernet` component refuses an RMII PHY on the ESP32-S31:

```
IP101 PHY requires RMII interface and is only supported on ESP32 classic and ESP32-P4, not esp32s31
```

On the S31 it only allows the RGMII types (`GENERIC`, `YT8531`), and it starts the EMAC with ESP-IDF's
`ETH_ESP32_EMAC_DEFAULT_CONFIG()` for the chip, which is RGMII.

The ESP32-S31's EMAC supports RMII as well, and ESP-IDF 6.1 drives it: `esp_hal_emac/esp32s31/emac_periph.c` has
the RMII IO MUX pads (REF_CLK on GPIO13 or GPIO43, TX_EN 12, TXD0 8, TXD1 9, CRS_DV 15, RXD0 19, RXD1 18), and
`esp_eth_mac_esp.c` configures RMII on any chip with `interface = EMAC_DATA_INTERFACE_RMII`.

Boards with an ESP32-S31 and a Fast Ethernet PHY on RMII are sold now, for example the Guition JC1060F570C
(7-inch 1024 x 600 display, IP101 on RMII, 50 MHz reference clock in on GPIO13, MDC GPIO53, MDIO GPIO10, PHY reset
GPIO17). Guition's own ESP-IDF firmware uses Ethernet on it this way.

### What would fix it

1. In `_validate()`, allow `VARIANT_ESP32S31` for the RMII PHY types (with ESP-IDF 6.1 or newer, as for RGMII).
2. In `ethernet_component_esp32.cpp`, for an RMII type on the S31 (where the default config is RGMII), set
   `interface = EMAC_DATA_INTERFACE_RMII`, `emac_dataif_gpio.rmii` to the RMII pads above, and
   `clock_config_out_in.rmii = {EMAC_CLK_EXT_IN, -1}`, before the existing `clock_config.rmii` lines.

A working patch of exactly this, on top of 2026.11.1, is in
https://github.com/MarciinG/Tessera-Screen---Guition-JC1060F570C-ESP32-S31-7-1024-600-/tree/main/components/ethernet
(each change marked `Tessera:`). It builds with ESPHome 2026.11.1 and ESP-IDF 6.1; it has not been tried on the
hardware yet.

The data pads could also become optional config keys (`rmii_pins:`) for a future chip with more than one choice.

### Example configuration

```yaml
esp32:
  variant: esp32s31
  framework:
    type: esp-idf
    version: 6.1.0

ethernet:
  type: IP101
  mdc_pin: GPIO53
  mdio_pin: GPIO10
  clk:
    mode: CLK_EXT_IN
    pin: GPIO13
  phy_addr: 1
  power_pin: GPIO17
```
