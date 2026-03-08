## Interactive Serial/WiFi Terminal

A Python test suite for SerialWrapper-enabled ESP32 devices. Provides an interactive terminal to send commands and receive responses over Serial or WiFi.

### Features

- **Dual Transport**: Connect via USB-CDC (auto-detect) or WiFi (IP/hostname)
- **Interactive Prompt**: Type commands and see responses in real-time
- **Protocol Aware**: Automatically parses sensor data, button presses, status messages
- **No External Dependencies**: Reuses the Mishka GUI transport stack

### Usage

#### Auto-Detect Serial Port
```bash
python serial.py
```

#### Connect via WiFi (IP address)
```bash
python serial.py 192.168.1.42
python serial.py 192.168.1.42 --port 9000    # Custom port
```

#### Connect via WiFi (hostname)
```bash
python serial.py mishka.local
```

#### Explicit Serial Port
```bash
python serial.py COM3           # Windows
python serial.py /dev/ttyUSB0   # Linux
```

#### Force WiFi Mode
```bash
python serial.py --wifi mishka.local
```

### Interactive Commands

Once connected, you can type commands:

```
>>> help                    # Show help text
>>> status                  # Show connection status
>>> info                    # Request firmware version
>>> ver?                    # Same as 'info'
>>> pid p 1.5               # Set P gain
>>> motor speed 150         # Set motor speed
>>> mode line               # Switch to line-follower mode
>>> clear                   # Clear screen
>>> exit                    # Disconnect and quit
```

Any other text is sent as-is to the robot.

### Example Session

```
============================================================
TransportWrapper Interactive Terminal
============================================================
Connecting...
✓ Connected!

Status: Connected
  Transport: Serial
  Baudrate: 115200

[Built-in help text...]

>>> status
  Status: Connected
  Transport: Serial
  Baudrate: 115200

>>> ver?
  → ver?
  ← VER: 1.0.0

>>> pid p?
  → pid p?
  ← PARAM: p=1.5

>>> motor start
  → motor start
  ← moving...

>>> ^C
(Interrupted)
Disconnected.
```

### Architecture

The terminal uses the same `Transport` abstraction as the Mishka GUI:
- `SerialTransport` — Auto-scans COM ports, validates with regex
- `WiFiTransport` — Plain TCP socket, newline-delimited protocol
- `DataParser` — Parses robot output and dispatches to callbacks
- `RobotCommunicator` — High-level command/response wrapper

### Callback System

The terminal registers callbacks with `DataParser` to display responses:

| Callback | Format | Display |
|----------|--------|---------|
| `sensor_callback` | `S,v0,v1,v2,v3` | `S: [v0, v1, v2, v3]` |
| `line_position_callback` | `L,<pos>` | `L: 0.75 (96)` |
| `pid_output_callback` | `O,<output>` | `O: 42` |
| `dist_callback` | `DIST,d0,d1,d2,d3` | `DIST: 100,200,150,175` |
| `battery_callback` | `BAT,<mv>` | `BAT: 4200mV` |
| `button_callback` | `BTN,<UP|DOWN|SET>,<adc>` | `BTN: UP` |
| `version_callback` | `VER,<x.y.z>` | `VER: 1.0.0` |
| `mode_callback` | `mode,<name>` | `MODE: line` |
| `parameter_callback` | `pid p <v>` | `PARAM: p=1.5` |

### Requirements

- Python 3.7+
- `pyserial` (for SerialTransport)
- Access to Mishka GUI transport modules (auto-imported from `../gui`)

### Troubleshooting

**"Could not connect to robot"**
- Check USB cable is plugged in (for serial)
- Check WiFi SSID/password matches firmware config
- Run `pio run -e lolin_c3_mini --target monitor` to see firmware serial output

**"ImportError: Could not import transport modules"**
- Make sure you're running from `mishka-wrapper/test/`
- Ensure `../../gui/` exists with communication modules

**Serial port not found**
- Check Device Manager (Windows) or `ls /dev/tty*` (Mac/Linux)
- Try explicit port: `python serial.py COM3`

**WiFi timeout**
- Verify IP address with `pio monitor`
- Check firewall rules on robot
- Try pinging: `ping mishka.local` (or IP)
