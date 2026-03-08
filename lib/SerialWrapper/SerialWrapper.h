#pragma once

/**
 * @file transport_wrapper.h
 * @brief Unified Serial/WiFi transport — inherits from Stream for Arduino compatibility.
 *
 * SerialWrapper derives from Arduino's Stream class, making it a drop-in replacement
 * for Serial. Automatically routes to USB-CDC, WiFi TCP, or both.
 *
 * Usage (fully compatible with Serial):
 *   SerialWrapper.begin(115200);
 *   SerialWrapper.println("Hello, world!");
 *   if (SerialWrapper.available()) {
 *       char c = SerialWrapper.read();
 *   }
 *   String line = SerialWrapper.readStringUntil('\n');  // Stream method
 *
 * Auto-routes to:
 *   - USB-CDC (Serial0) if connected
 *   - WiFi TCP (port 8080) if WiFi connected, no USB
 *   - Both if connected
 */

#include <Arduino.h>
#include <Stream.h>
#include <esp_wifi_types.h>   // wifi_mode_t only — keeps WiFi.h out of user files
#include <cstddef>
#include <cstdint>

class TransportWrapper : public Stream {
public:
    /**
     * @brief Initialize the transport (USB and optionally WiFi).
     * 
     * Usage:
     *   SerialWrapper.begin(115200);                      // USB only
     *   SerialWrapper.begin(115200, "SSID", "pass");      // USB + WiFi
     *   SerialWrapper.begin(115200, "SSID", "pass", WIFI_MODE_AP);  // USB + WiFi (AP mode)
     * 
     * @param baudrate Serial baud rate (default: 115200)
     * @param ssid WiFi network SSID (optional, nullptr = skip WiFi)
     * @param password WiFi network password (required if ssid is provided)
     * @param mode WiFi mode (default: WIFI_MODE_STA for station mode)
     */
    void begin(unsigned long baudrate = 115200,
               const char *ssid = nullptr,
               const char *password = nullptr,
               wifi_mode_t mode = WIFI_MODE_STA);

    /**
     * @brief Stop the transport (close USB and/or WiFi).
     */
    void end();

    // ── Stream interface (required pure virtuals) ────────────────
    /**
     * @brief Returns number of bytes available to read from USB or WiFi.
     */
    virtual int available() override;

    /**
     * @brief Read one byte from USB or WiFi. Returns -1 if nothing available.
     */
    virtual int read() override;

    /**
     * @brief Peek at next byte without consuming it. Returns -1 if nothing available.
     */
    virtual int peek() override;

    /**
     * @brief Flush any pending writes (ensures data is sent).
     */
    virtual void flush() override;

    // ── Print interface (inherited, uses write()) ───────────────
    /**
     * @brief Write one byte to USB and WiFi (both if connected).
     * @return Number of bytes written (1 on success, 0 on failure)
     */
    virtual size_t write(uint8_t byte) override;

    /**
     * @brief Write buffer to USB and WiFi.
     */
    virtual size_t write(const uint8_t *buffer, size_t size) override;

    // ── Status queries ─────────────────────────────────────────
    /**
     * @brief Check if USB is connected.
     */
    bool isUSBConnected() const;

    /**
     * @brief Check if WiFi is connected.
     */
    bool isWiFiConnected() const;

    /**
     * @brief Get WiFi IP address (returns "0.0.0.0" if not connected).
     */
    String getWiFiIP() const;

    /**
     * @brief Get WiFi SSID (returns empty string if not connected).
     */
    String getWiFiSSID() const;

    /**
     * @brief Returns true if at least one transport is active.
     */
    bool isConnected() const;

private:
    // Source lock — prevents interleaving reads from USB and WiFi.
    // Once locked, all reads come from that source until it is drained.
    enum SourceType { SOURCE_NONE, SOURCE_USB, SOURCE_WIFI };
    SourceType _current_source = SOURCE_NONE;

    bool _usb_enabled = false;
    bool _wifi_enabled = false;
    bool _usb_connected = false;
    bool _wifi_connected = false;

    // WiFi server/client state
    void *_wifi_server = nullptr;  // WiFiServer*
    void *_wifi_client = nullptr;  // WiFiClient*

    // Helper methods
    void _update_wifi_client();
    void _update_source_lock();
};

// Global instance for user code to use
extern TransportWrapper SerialWrapper;
