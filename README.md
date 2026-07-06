# ESP32 Marauder — CSI Integration

<p align="center"><img alt="Marauder logo" src="https://github.com/justcallmekoko/ESP32Marader/blob/master/pictures/marauder_skull_patch_04_full_final.png?raw=true" width="300"></p>

**Fork of [ESP32 Marauder](https://github.com/justcallmekoko/ESP32Marauder) with WiFi Channel State Information (CSI) capture and analysis, built for M5StickC Plus 2.**

---

## What's New: CSI Sensing

This fork adds a **CSI Sensing** module that captures and analyzes WiFi Channel State Information — the fine-grained signal amplitude/phase data from OFDM subcarriers.

### Features

- **Real-time CSI visualization** — bar chart of amplitude per subcarrier on the M5StickC display
- **Motion detection** — variance-based analysis of subcarrier amplitude changes
- **Presence detection** — detects when a person enters/exits the monitored area
- **Dual view modes** — press **D** to toggle between CSI chart and detection stats
- **Serial output** — raw CSI binary frames with `0xAB 0xCD` sync bytes for PC-side capture
- **Clean UI** — dedicated display layout with header, chart, stats, and hint sections

### Controls (in CSI mode)

| Button | Action |
|--------|--------|
| **C**   | Stop CSI capture, return to main menu |
| **D**   | Toggle between amplitude chart and detection view |

### How CSI Works

When CSI capture is active, the ESP32's WiFi modem is configured in promiscuous mode to capture 802.11 packet frames. The `wifi_csi_capture` callback receives per-subcarrier amplitude/phase data for each packet. The firmware:

1. Collects a sliding window of CSI frames
2. Computes per-subcarrier variance to detect motion
3. Triggers presence/motion events when variance exceeds configurable thresholds
4. Outputs raw frames over Serial for external processing

---

## Build & Flash (M5StickC Plus 2)

### Prerequisites

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- Python 3.x

### Build

```bash
pio run -e m5stickc_plus2
```

### Flash

```bash
pio run -e m5stickc_plus2 -t upload
```

Or merge + flash manually:

```bash
pio run -e m5stickc_plus2 -t uploadfs
python esptool.py --chip esp32 merge_bin \
  -o marauder_csi_full.bin \
  0x1000 bootloader.bin \
  0x8000 partitions.bin \
  0x10000 firmware.bin
esptool.py --chip esp32 --port COM4 write_flash 0x0 marauder_csi_full.bin
```

The `platformio.ini` uses a `huge_app` partition table (3 MB app partition) to fit the CSI module alongside the full Marauder feature set.

---

## Files Modified

| File | Change |
|------|--------|
| `esp32_marauder/CSI.h` | New — CSI module header |
| `esp32_marauder/CSI.cpp` | New — CSI implementation (capture, display, detection) |
| `esp32_marauder/MenuFunctions.h` | Added `CSI_SENSING` menu entry |
| `esp32_marauder/MenuFunctions.cpp` | Added CSI Sensing submenu handler |
| `esp32_marauder/esp32_marauder.ino` | CSI init in `setup()`, CSI loop in `loop()`, cleanup on stop |
| `esp32_marauder/WiFiScan.h` | Enabled `WIFI_CSI_CAPTURE` define |
| `platformio.ini` | Changed partition table to `huge_app.csv` |
| `esp32_marauder/WiFiScan.cpp` | Added `__attribute__((weak))` to `ieee80211_raw_frame_sanity_check` |
| `esp32_marauder/GpsInterface.cpp` | Removed duplicate `HardwareSerial Serial2(...)` |
| `esp32_marauder/EvilPortal.h` | Made `index_html` static |

---

## Original Project

The base ESP32 Marauder by **justcallmekoko** is a suite of WiFi/Bluetooth offensive and defensive tools for the ESP32.

- [Original Repository](https://github.com/justcallmekoko/ESP32Marauder)
- [Wiki](https://github.com/justcallmekoko/ESP32Marauder/wiki)
- [Latest Release](https://github.com/justcallmekoko/ESP32Marauder/releases/latest)

## License

MIT License — see [LICENSE](LICENSE)
