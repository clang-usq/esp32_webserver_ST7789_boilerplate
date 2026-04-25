# ST7789 Screen Prototype for ESP32 Sensor Webserver

This project prototypes a `240x280` ST7789 display connected to an ESP32 using ESP-IDF, LVGL, and SPI. The intended role of the display is to act as a local dashboard for an ESP32 webserver that receives data from external sensors. This is used as boilerplate for my future sensor productions and to remove the time spent setting up the ST789 driver/config through esp-idf.

At the moment, the screen renders a simple weather-style dashboard with placeholder values for:

- Humidity
- Wind speed
- Wind direction
- Rainfall

The values are refreshed on a FreeRTOS task every 5 seconds and are structured so the data source can later be replaced with real values from the webserver or sensor ingestion pipeline.

## Current Status

The prototype currently includes:

- ST7789 panel setup over `SPI2`
- LVGL-based dashboard layout using a grid
- PNG icons loaded from a SPIFFS partition
- Periodic UI updates with placeholder sensor data

The next intended step is to replace the hardcoded values in `main/main.c` with live data received by the ESP32 webserver.

## Hardware Assumptions

The current pin configuration in `main/main.c` is:

- `MOSI`: `GPIO22`
- `SCLK`: `GPIO23`
- `RST`: `GPIO1`
- `DC`: `GPIO2`
- `CS`: `GPIO21`

Display settings:

- Driver: `ST7789`
- Resolution: `240x280`
- X gap: `0`
- Y gap: `20`

If your wiring differs, update the pin definitions near the top of `main/main.c`.

## Software Stack

- ESP-IDF `>= 5.1`
- `espressif/esp_lvgl_port`
- `lvgl/lvgl`
- SPIFFS for bundled image assets

Dependencies are declared in `main/idf_component.yml`.

## Project Layout

- `main/main.c` - display initialization, LVGL UI, and periodic data updates
- `assets/` - PNG icons used by the dashboard
- `partitions.csv` - includes a dedicated `assets` SPIFFS partition
- `.devcontainer/` - container setup for ESP-IDF development in VS Code

## Building

Use a standard ESP-IDF workflow:

```bash
idf.py build
```

To flash the firmware:

```bash
idf.py flash
```

To monitor serial output:

```bash
idf.py monitor
```

Or run all three together:

```bash
idf.py flash monitor
```

## Asset Files

The UI loads icons from these SPIFFS paths:

- `A:/assets/humidity.png`
- `A:/assets/rainfall.png`
- `A:/assets/wind_speed.png`
- `A:/assets/wind_direction.png`

Those files are stored in the repository under `assets/` and are expected to be available in the flashed `assets` partition defined in `partitions.csv`.

## Notes

- The dashboard currently uses hardcoded demo values for development.
- The UI update task runs every 5 seconds.
- The code is structured as a prototype rather than a finished production application.
- This repo is focused on validating the display pipeline and dashboard layout before integrating the live webserver data path.
![Prototype Screen](potential_screen_ESP32_webserver.jpg)