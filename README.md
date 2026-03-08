# mishka-wrapper

Unified Serial/WiFi transport for ESP32-C3. Drop-in replacement for Arduino `Serial` that routes reads and writes through USB-CDC, WiFi TCP (port 8080), or both.

## Quick Start

```bash
# Create include/secrets.h with your WiFi credentials:
#   #define WIFI_SSID     "YourSSID"
#   #define WIFI_PASSWORD "YourPassword"

# Build & upload via USB
pio run -e esp32c3-supermini --target upload --target monitor

# Or upload over-the-air (after first USB flash)
pio run -e esp32c3-supermini-ota --target upload
```

## Usage

```cpp
#include "SerialWrapper.h"

void setup() {
    SerialWrapper.begin(115200, "MySSID", "MyPassword");
}

void loop() {
    if (SerialWrapper.available()) {
        int c = SerialWrapper.read();
        SerialWrapper.write(c);  // Echo to USB + WiFi
    }
}
```

`SerialWrapper` inherits from Arduino `Stream`, so all familiar methods work: `println()`, `printf()`, `readStringUntil()`, `readBytesUntil()`, etc.

## Test

```bash
python test/serial.py               # Auto-detect USB serial port
python test/serial.py COM3          # Specific port
python test/serial.py 192.168.1.42  # Connect via WiFi TCP
python test/serial.py mishka.local  # Connect via mDNS hostname
```

## Architecture

```
┌─────────────────────────────────────────────┐
│  Firmware (uses SerialWrapper like Serial)   │
└──────────────────────┬──────────────────────┘
                       │
┌──────────────────────▼──────────────────────┐
│  SerialWrapper (lib/SerialWrapper/)         │
│  • Writes broadcast to all active transports│
│  • Reads lock to one source at a time       │
│    (USB priority, drains fully before       │
│     switching — no data interleaving)       │
│  • WiFiServer on port 8080 (lazy-init)      │
│  • ArduinoOTA on port 3232                  │
└──────────┬──────────────────┬───────────────┘
       ┌───▼────┐       ┌────▼───────┐
       │ USB-CDC│       │ WiFi TCP   │
       │(Serial)│       │(port 8080) │
       └────────┘       └────────────┘
```

### Source Locking (Read Path)

When data arrives on both USB and WiFi simultaneously, reads are **locked** to one source until it is fully drained, then the lock switches. USB has priority. This prevents interleaving bytes from two unrelated messages.

### Write Path

Writes always broadcast to **all** connected transports (USB + WiFi).

## Features

- **Stream-compatible** — drop-in replacement for `Serial`
- **Dual transport** — USB-CDC + WiFi TCP simultaneously
- **Source locking** — prevents read interleaving when both transports have data
- **ArduinoOTA** — over-the-air firmware updates
- **WiFi TCP server** — listens on port 8080, accepts one client at a time
- **Status queries** — `isUSBConnected()`, `isWiFiConnected()`, `getWiFiIP()`, `getWiFiSSID()`

## PlatformIO Environments

| Environment | Upload | Notes |
|---|---|---|
| `esp32c3-supermini` | USB | Default, for development |
| `esp32c3-supermini-ota` | WiFi (espota) | OTA to `192.168.0.164:3232` |

## File Structure

```
mishka-wrapper/
├── platformio.ini              # Build config (shared base + 2 envs)
├── include/
│   └── secrets.h               # WiFi credentials (git-ignored)
├── lib/
│   └── SerialWrapper/          # The library
│       ├── SerialWrapper.h
│       └── SerialWrapper.cpp
├── src/
│   └── main.cpp                # Example firmware with OTA
└── test/
    └── serial.py               # Interactive CLI terminal
```

## API Reference

```cpp
// Initialization
SerialWrapper.begin(115200);                             // USB only
SerialWrapper.begin(115200, "SSID", "pass");             // USB + WiFi STA
SerialWrapper.begin(115200, "SSID", "pass", WIFI_AP);   // USB + WiFi AP
SerialWrapper.end();

// Stream interface (inherited)
int  available();
int  read();
int  peek();
void flush();
size_t write(uint8_t byte);
size_t write(const uint8_t *buf, size_t len);

// Status
bool   isUSBConnected();
bool   isWiFiConnected();
bool   isConnected();          // true if either transport is active
String getWiFiIP();
String getWiFiSSID();
```

## Troubleshooting

**Build error: `SerialWrapper.h: No such file`**
- Verify `lib/SerialWrapper/` directory exists with both `.h` and `.cpp` files
- Run `pio run --target clean` then rebuild

**Upload fails**
- USB: check cable, try `--upload-port COM3`
- OTA: verify device IP in `platformio.ini`, confirm WiFi is connected

**No serial output**
- Re-plug USB or power-cycle the board
- Confirm `ARDUINO_USB_CDC_ON_BOOT=1` in build flags

## License

MIT (part of Mishka project)
