#!/usr/bin/env python3
"""
Interactive Serial/WiFi Terminal for TransportWrapper-enabled devices.

Usage:
    python test/serial.py               # Auto-detect serial port
    python test/serial.py COM3          # Try COM3 first
    python test/serial.py 192.168.1.42  # Connect via WiFi to IP
    python test/serial.py mishka.local  # Connect via WiFi to hostname
    python test/serial.py --help        # Show more options

Commands:
    help, ?         — Show this help
    exit, quit      — Close connection and exit
    clear           — Clear screen
    status          — Show transport status
    info            — Request FW version and status from robot
    Any other text  — Send as-is to the robot

Protocol:
    Lines are newline-terminated UTF-8 text, sent to both USB-CDC and WiFi.
    Responses are displayed as they arrive.
"""

import sys
import time
import threading
import argparse
from typing import Optional

# Try to import from local gui module
try:
    sys.path.insert(0, str(__import__('pathlib').Path(__file__).parent.parent / 'gui'))
    from communication import (
        Transport, SerialTransport, WiFiTransport, DataParser, RobotCommunicator
    )
except ImportError as e:
    print(f"Error: Could not import transport modules: {e}")
    print(f"Make sure mishka GUI is available in ../gui/")
    sys.exit(1)


class InteractiveTerminal:
    """Interactive terminal for robot communication."""

    def __init__(self, transport: Transport):
        self._transport = transport
        self._parser = DataParser()
        self._running = False
        self._response_ready = threading.Event()
        self._last_response = ""

        # Wire up parser callbacks to display responses
        self._setup_callbacks()

    def _setup_callbacks(self) -> None:
        """Register parser callbacks to display data."""
        def on_sensor(values):
            self._display_response(f"S: {values}")

        def on_line_pos(norm, raw):
            self._display_response(f"L: {norm:.2f} ({raw})")

        def on_pid_output(out):
            self._display_response(f"O: {out}")

        def on_dist(d0, d1):
            self._display_response(f"DIST: {d0},{d1}")

        def on_battery(mv):
            self._display_response(f"BAT: {mv}mV")

        def on_button(btn_name):
            self._display_response(f"BTN: {btn_name}")

        def on_version(ver):
            self._display_response(f"VER: {ver}")

        def on_mode(mode):
            self._display_response(f"MODE: {mode}")

        def on_parameter(key, val):
            self._display_response(f"PARAM: {key}={val}")

        self._parser.sensor_callback = on_sensor
        self._parser.line_position_callback = on_line_pos
        self._parser.pid_output_callback = on_pid_output
        self._parser.dist_callback = on_dist
        self._parser.battery_callback = on_battery
        self._parser.button_callback = on_button
        self._parser.version_callback = on_version
        self._parser.mode_callback = on_mode
        self._parser.parameter_callback = on_parameter

    def _display_response(self, msg: str) -> None:
        """Display a response from the robot."""
        print(f"  ← {msg}")
        self._last_response = msg
        self._response_ready.set()

    def _reader_thread_func(self) -> None:
        """Background thread: read from transport and parse."""
        while self._running:
            try:
                line = self._transport.readline(timeout=0.1)
                if line:
                    self._parser.parse_line(line)
            except Exception as e:
                print(f"Reader error: {e}")
                break

    def _show_status(self) -> None:
        """Show current connection status."""
        status = "Connected" if self._transport.is_connected() else "Disconnected"
        print(f"\nStatus: {status}")
        if isinstance(self._transport, WiFiTransport):
            print(f"  Transport: WiFi")
            print(f"  Host: {self._transport._host}")
            print(f"  Port: {self._transport._port}")
        elif isinstance(self._transport, SerialTransport):
            print(f"  Transport: Serial")
            print(f"  Baudrate: {self._transport.baudrate}")
        print()

    def _show_help(self) -> None:
        """Show help text."""
        print("\n" + __doc__)

    def _process_command(self, cmd: str) -> bool:
        """Process a built-in command. Returns True to continue, False to exit."""
        cmd_lower = cmd.lower().strip()

        if cmd_lower in ("exit", "quit"):
            return False

        if cmd_lower in ("help", "?"):
            self._show_help()
            return True

        if cmd_lower == "clear":
            print("\033[2J\033[H" if sys.platform != "win32" else "\n" * 100)
            return True

        if cmd_lower == "status":
            self._show_status()
            return True

        if cmd_lower == "info":
            # Send a request for firmware info
            self._transport.send("ver?")
            print("  → ver?")
            return True

        # Not a built-in command — send to robot
        self._transport.send(cmd)
        print(f"  → {cmd}")
        return True

    def run(self) -> None:
        """Start the interactive terminal."""
        print(f"\n{'='*60}")
        print("TransportWrapper Interactive Terminal")
        print(f"{'='*60}")

        # Connect
        if not self._transport.is_connected():
            print("Connecting...")
            attempts = 0
            while not self._transport.is_connected() and attempts < 10:
                if self._transport.connect():
                    break
                attempts += 1
                time.sleep(0.5)
                print(".", end="", flush=True)

        if not self._transport.is_connected():
            print("\n[ERROR] Could not connect to robot")
            return

        print("\n✓ Connected!")
        self._show_status()
        self._show_help()

        # Start background reader
        self._running = True
        reader = threading.Thread(target=self._reader_thread_func, daemon=True, name="Reader")
        reader.start()

        # Interactive loop
        try:
            while True:
                try:
                    cmd = input(">>> ").strip()
                    if not cmd:
                        continue
                    if not self._process_command(cmd):
                        break
                except KeyboardInterrupt:
                    print("\n(Interrupted)")
                    break
        finally:
            self._running = False
            self._transport.disconnect()
            print("\nDisconnected.")


def main():
    parser = argparse.ArgumentParser(
        description="Interactive terminal for TransportWrapper devices",
        epilog="Examples: %(prog)s  |  %(prog)s COM3  |  %(prog)s 192.168.1.42  |  %(prog)s mishka.local"
    )
    parser.add_argument(
        "target",
        nargs="?",
        default=None,
        help="Serial port (COM3, /dev/ttyUSB0), IP address, or hostname (mishka.local)"
    )
    parser.add_argument(
        "--wifi",
        action="store_true",
        help="Force WiFi mode (instead of auto-detecting)"
    )
    parser.add_argument(
        "--port",
        type=int,
        default=8080,
        help="WiFi port (default: 8080)"
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=115200,
        help="Serial baudrate (default: 115200)"
    )

    args = parser.parse_args()

    # Decide transport
    transport: Optional[Transport] = None

    if args.wifi:
        # Force WiFi
        host = args.target or "mishka.local"
        print(f"Connecting to WiFi {host}:{args.port}...")
        transport = WiFiTransport(host=host, port=args.port)
    elif args.target and (args.target.startswith("COM") or args.target.startswith("/dev/")):
        # Explicit serial port
        print(f"Connecting to serial {args.target}...")
        transport = SerialTransport(baudrate=args.baud)
    elif args.target:
        # Looks like IP/hostname
        if "." in args.target or ":" in args.target:
            print(f"Connecting to WiFi {args.target}:{args.port}...")
            transport = WiFiTransport(host=args.target, port=args.port)
        else:
            print(f"Assuming WiFi hostname {args.target}...")
            transport = WiFiTransport(host=args.target, port=args.port)
    else:
        # Auto-detect: try serial first
        print("Auto-detecting serial port...")
        transport = SerialTransport(baudrate=args.baud)

    if transport is None:
        print("[ERROR] Could not create transport!")
        return 1

    # Run terminal
    term = InteractiveTerminal(transport)
    term.run()
    return 0


if __name__ == "__main__":
    sys.exit(main())
