# esp-ble-peripheral

BLE peripheral for ESP32: two GATT services (main: read/notify/write; write-only). Send data to a phone via notify or from Serial Monitor; receive writes from the phone and see them on Serial. Uses NimBLE. Advertising name: **Bilal-BLE-221Baker**.

**Requirements:** ESP32, data-capable USB cable, **Python 3** + **pip**, and a USB driver (Windows: [CP210x](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers) or [CH340](https://www.wch.cn/downloads/CH341SER_EXE.html)).

---

## Manual install (no IDE)

1. **Python 3** — Install from [python.org](https://www.python.org/downloads/). Ensure **“Add Python to PATH”** is checked. Verify: `python --version` and `pip --version`.
2. **PlatformIO** — In a terminal: `pip install platformio`. (If `pio` isn’t found in PATH, use the scripts below or `python -m platformio` instead of `pio`.)
3. **Driver** — Install CP210x or CH340 so the board shows as a COM port (Windows: Device Manager → Ports). Linux: `sudo usermod -a -G dialout $USER` and re-login.
4. **Project deps** — From the project folder run **once**:
   - PowerShell: `.\install.ps1`  
   - Or: `python -m platformio pkg install`  
   (Downloads ESP32 platform and libraries; can take a few minutes.)
5. **Plug in** the ESP32. If upload hangs later: hold **BOOT**, press **RESET**, release **BOOT**, then upload again.

**Scripts (PowerShell, from project folder):**

| Script | Does |
|--------|------|
| `.\install.ps1` | Install PlatformIO + project deps (run once) |
| `.\build.ps1` | Build firmware |
| `.\upload.ps1` | Upload to ESP32 (optional: `.\upload.ps1 COM5`) |
| `.\monitor.ps1` | Serial Monitor at 115200 |

Or without scripts: `python -m platformio run`, `python -m platformio run --target upload`, `python -m platformio device monitor -b 115200`.

---

## Usage
- **Phone:** Scan for **Bilal-BLE-221Baker** (e.g. nRF Connect), connect, read the main characteristic (initially `{"response":"Hello from ESP32"}`), subscribe to notifications, and write JSON to ESP32.
- **Central -> ESP32:** write the UTF-8 JSON string to either characteristic: `SERVICE_UUID` + `CHAR_UUID` (main) or `WRITE_SERVICE_UUID` + `WRITE_CHAR_UUID` (write-only).
- **Stream format (one JSON per chunk):** ESP32 only acknowledges **once** when the stream ends (`"e":1`).
  - `{"msg":"0xNN","i":0,"s":1,"e":0}`
  - `{"msg":"0xNN","i":1,"s":0,"e":0}`
  - ...
  - `{"msg":"0xNN","i":N,"s":0,"e":1}`  ← end of stream
- **ESP32 -> Phone (ACK):** on end-of-stream, ESP32 notifies on SEND characteristic with:
  - `{"response":"message received","actions":[{"code":"0x00","action":"start machine"}]}`
- **On connect:** ESP32 sends `{"response":"hello from esp32"}` on the SEND characteristic.
- **SEND service UUIDs (subscribe here for notifications):**
  - Service: `F3A1B2C3-D4E5-4F60-8A91-0B2C3D4E5F60`
  - Characteristic: `0A1B2C3D-4E5F-4061-8B92-0C1D2E3F4051`

---

## Troubleshooting

No port → install driver, use data cable. Upload fails → set `upload_port` in `platformio.ini` or use `--upload-port`. Upload hangs → BOOT + RESET then upload. Can’t see device → confirm upload succeeded and Serial shows "BLE Peripheral started".

---

**License:** [GPL-3.0](LICENSE)
