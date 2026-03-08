/**
 * @file main.cpp
 * @brief Example usage of TransportWrapper — unified Serial/WiFi interface.
 *
 * This demonstrates how to use the wrapper in place of Arduino Serial:
 * - Automatically routes to USB-CDC if connected
 * - Routes to WiFi TCP if connected
 * - Sends to both if both are connected
 *
 * Usage:
 *   pio run -e lolin_c3_mini --target upload --target monitor
 *   # Then interact via: python test/serial.py
 */

#include <Arduino.h>
#include "SerialWrapper.h"
#include <ArduinoOTA.h>

#if __has_include("secrets.h")
#  include "secrets.h"
#else
#  warning "Create include/secrets.h or credentials will be loaded from NVS only"
#  define WIFI_SSID     ""
#  define WIFI_PASSWORD ""
#endif

// WiFi credentials (optional for demo)
const char *SSID = WIFI_SSID;
const char *PASSWORD = WIFI_PASSWORD;

// Timing
static unsigned long last_status_ms = 0;
static const unsigned long STATUS_INTERVAL_MS = 1000;

void setup() {
    // Initialize USB + WiFi in one call
    SerialWrapper.begin(115200, SSID, PASSWORD);
    delay(500);

    SerialWrapper.println("\n=== TransportWrapper Example ===");
    SerialWrapper.printf("Connecting to WiFi '%s'...\n", SSID);

    // Configure ArduinoOTA
    ArduinoOTA.setHostname("mishka-wrapper");
    ArduinoOTA.setPassword("");  // Set empty password or your own
    
    ArduinoOTA.onStart([]() {
        SerialWrapper.println("\nOTA: Update Start");
    });
    
    ArduinoOTA.onEnd([]() {
        SerialWrapper.println("\nOTA: Update End");
    });
    
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        SerialWrapper.printf("OTA: %u%%\r", (progress / (total / 100)));
    });
    
    ArduinoOTA.onError([](ota_error_t error) {
        SerialWrapper.printf("OTA Error[%u]: ", error);
        if (error == OTA_AUTH_ERROR) {
            SerialWrapper.println("Auth Failed");
        } else if (error == OTA_BEGIN_ERROR) {
            SerialWrapper.println("Begin Failed");
        } else if (error == OTA_CONNECT_ERROR) {
            SerialWrapper.println("Connect Failed");
        } else if (error == OTA_RECEIVE_ERROR) {
            SerialWrapper.println("Receive Failed");
        } else if (error == OTA_END_ERROR) {
            SerialWrapper.println("End Failed");
        }
    });
    
    ArduinoOTA.begin();

    last_status_ms = millis();
    pinMode(8, OUTPUT); // For LED blinking test
}

void loop() {
    // Handle OTA updates
    ArduinoOTA.handle();

    // Periodically print status
    unsigned long now = millis();
    if (now - last_status_ms >= STATUS_INTERVAL_MS) {
        last_status_ms = now;

        SerialWrapper.print("Status: USB=");
        SerialWrapper.print(SerialWrapper.isUSBConnected() ? "OK" : "no");
        SerialWrapper.print(" WiFi=");
        SerialWrapper.print(SerialWrapper.isWiFiConnected() ? "OK" : "no");
        if (SerialWrapper.isWiFiConnected()) {
            SerialWrapper.print(" IP=");
            SerialWrapper.print(SerialWrapper.getWiFiIP());
        }
        SerialWrapper.println();
    }

    // Echo any received data (simple test)
    if (SerialWrapper.available()) {
        int c = SerialWrapper.read();
        if (c >= 0) {
            SerialWrapper.write(c);
        }
    }
    digitalWrite(8, HIGH);
    delay(100);
    digitalWrite(8, LOW);
    delay(100);
}