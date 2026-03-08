## TransportWrapper Library

A unified Serial/WiFi communication library for ESP32-based robots. **Derives from Arduino's `Stream` class**, making it a true drop-in replacement for `Serial`. Automatically routes messages to USB-CDC, WiFi TCP, or both.

### Features

- **Stream-Derived** — Inherits from Arduino's Stream; fully compatible with Serial and all Stream-based libraries
- **Dual Transport** — Automatically routes to USB-CDC (if connected) and/or WiFi TCP (if connected)
- **No Configuration** — Works out-of-the-box with minimal setup
- **Thread-Safe** — Handles concurrent reads/writes from multiple transports
- **Status Methods** — Query connection status with `isUSBConnected()`, `isWiFiConnected()`, `getWiFiIP()`
- **All Stream Methods** — `readStringUntil()`, `readBytesUntil()`, `available()`, `read()`, `peek()`, etc.

### API

```cpp
#include "transport_wrapper.h"

void setup() {
    // USB only
    SerialWrapper.begin(115200);
    
    // USB + WiFi in one call
    SerialWrapper.begin(115200, "MySSID", "MyPassword");
    
    // Custom WiFi mode (AP instead of STA)
    SerialWrapper.begin(115200, "MySSID", "MyPassword", WIFI_AP);
}

void loop() {
    // Use Stream methods (inherited)
    if (SerialWrapper.available()) {
        String line = SerialWrapper.readStringUntil('\n');  // Stream method
        SerialWrapper.println(line);  // Print method
    }
    
    // Or classic read/write
    int c = SerialWrapper.read();
    SerialWrapper.write(c);  // Echo
    
    // Query transport status
    if (SerialWrapper.isWiFiConnected()) {
        SerialWrapper.print("WiFi IP: ");
        SerialWrapper.println(SerialWrapper.getWiFiIP());
    }
    
    SerialWrapper.println("Hello, world!");
    delay(1000);
}
```

### Stream Methods (Inherited)

Since `SerialWrapper` derives from `Stream`, you get all these automatically:

- `available()` — Check how many bytes are available
- `read()` — Read one byte
- `peek()` — Peek at next byte
- `readString()` — Read until timeout
- `readStringUntil(terminator)` — Read until character
- `readBytes(buffer, length)` — Read into buffer
- `readBytesUntil(terminator, buffer, length)` — Read until character into buffer
- `find(target)` — Search for byte sequence
- `findUntil(target, terminator)` — Search until character
- `parseInt()` — Parse integer
- `parseFloat()` — Parse floating point

### Print Methods (Inherited)

Since `Stream` inherits from `Print`, you also get:

- `print(...)` — Output strings, numbers, etc.
- `println(...)` — Output with newline
- `write(byte)` — Write one byte
- `write(buffer, size)` — Write buffer

### Building

```bash
# Build for LOLIN C3 Mini (ESP32-C3)
pio run -e lolin_c3_mini

# Upload and monitor
pio run -e lolin_c3_mini --target upload --target monitor
```

### Interactive Testing

Use the provided test CLI in `test/serial.py`:

```bash
# Auto-detect serial port
python test/serial.py

# Connect to WiFi
python test/serial.py 192.168.1.42
python test/serial.py mishka.local

# Explicit serial port
python test/serial.py COM3

# Force WiFi with custom port
python test/serial.py --wifi --port 9000 mishka.local
```

### How It Works

1. **Stream Inheritance**: `TransportWrapper` extends Arduino's `Stream` class, providing a unified I/O interface
2. **Dual-Send**: `write()` sends to USB_CDC and any connected WiFi client simultaneously
3. **Dual-Read**: `read()` checks USB first, then WiFi (returns first available byte)
4. **Status Queries**: Use `isUSBConnected()` / `isWiFiConnected()` to determine active transports

### Advantages

| Feature | Arduino Serial | SerialWrapper |
|---------|---|---|
| USB support | ✅ | ✅ |
| WiFi support | ❌ | ✅ |
| Dual routing | ❌ | ✅ Auto |
| Stream methods | ✅ | ✅ Inherited |
| Unified API | N/A | ✅ Single class |
| Third-party lib compatible | ✅ | ✅ (same interface) |

### Limitations

- WiFi client support is currently basic (USB-CDC is primary)
- A full WiFiServer implementation would handle multiple clients
- EEPROM/NVS configuration of WiFi credentials is separate

### Future Enhancements

- [ ] Full WiFiServer support (accept multiple connections)
- [ ] Configurable routing policy (USB only, WiFi only, both, preferred)
- [ ] Buffered I/O for high-throughput scenarios
- [ ] Built-in line-based protocol (automatic newline handling)
