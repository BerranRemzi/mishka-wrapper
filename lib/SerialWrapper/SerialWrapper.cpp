#include "SerialWrapper.h"
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WiFiServer.h>
#include <WiFiClient.h>

// Global instance
TransportWrapper SerialWrapper;

void TransportWrapper::begin(unsigned long baudrate, const char *ssid, const char *password, wifi_mode_t mode) {
    _usb_enabled = true;
    _wifi_enabled = (ssid != nullptr);
    _current_source = SOURCE_NONE;

    if (_usb_enabled) {
        // USB-CDC (already started by Arduino framework on ESP32)
        // Just mark as "attempting to use"
        _usb_connected = true;
        Serial.begin(baudrate);
    }

    if (_wifi_enabled && ssid && password) {
        // Start WiFi connection with provided credentials
        WiFi.mode(mode);
        WiFi.begin(ssid, password);
    }
}

void TransportWrapper::end() {
    _usb_enabled = false;
    _wifi_enabled = false;
    _usb_connected = false;
    _wifi_connected = false;
    _current_source = SOURCE_NONE;

    // Close WiFi client if open
    if (_wifi_client != nullptr) {
        WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
        if (client->connected()) {
            client->stop();
        }
        delete client;
        _wifi_client = nullptr;
    }

    // Stop and delete WiFi server
    if (_wifi_server != nullptr) {
        WiFiServer *server = static_cast<WiFiServer *>(_wifi_server);
        server->stop();
        delete server;
        _wifi_server = nullptr;
    }
}

int TransportWrapper::available() {
    _update_source_lock();

    if (_current_source == SOURCE_USB) {
        return ::Serial.available();
    }
    if (_current_source == SOURCE_WIFI && _wifi_client != nullptr) {
        WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
        if (client->connected()) return client->available();
    }
    return 0;
}

int TransportWrapper::read() {
    if (_current_source == SOURCE_USB && _usb_enabled && ::Serial.available()) {
        return ::Serial.read();
    }
    if (_current_source == SOURCE_WIFI && _wifi_client != nullptr) {
        WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
        if (client->connected() && client->available()) return client->read();
    }
    return -1;
}

int TransportWrapper::peek() {
    if (_current_source == SOURCE_USB && _usb_enabled && ::Serial.available()) {
        return ::Serial.peek();
    }
    if (_current_source == SOURCE_WIFI && _wifi_client != nullptr) {
        WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
        if (client->connected() && client->available()) return client->peek();
    }
    return -1;
}

void TransportWrapper::flush() {
    if (_usb_enabled) {
        ::Serial.flush();
    }
    if (_wifi_client != nullptr) {
        WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
        if (client->connected()) {
            client->flush();
        }
    }
}

size_t TransportWrapper::write(uint8_t byte) {
    size_t written = 0;

    if (_usb_enabled) {
        written += ::Serial.write(byte);
    }

    _update_wifi_client();
    if (_wifi_client != nullptr) {
        WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
        if (client->connected()) {
            written += client->write(byte);
        }
    }

    return (written > 0) ? 1 : 0;
}

size_t TransportWrapper::write(const uint8_t *buffer, size_t size) {
    size_t written = 0;

    if (_usb_enabled) {
        written += ::Serial.write(buffer, size);
    }

    _update_wifi_client();
    if (_wifi_client != nullptr) {
        WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
        if (client->connected()) {
            written += client->write(buffer, size);
        }
    }

    return written;
}

bool TransportWrapper::isUSBConnected() const {
    return _usb_enabled && _usb_connected;
}

bool TransportWrapper::isWiFiConnected() const {
    return _wifi_enabled && WiFi.isConnected();
}

String TransportWrapper::getWiFiIP() const {
    if (WiFi.isConnected()) {
        return WiFi.localIP().toString();
    }
    return "0.0.0.0";
}

String TransportWrapper::getWiFiSSID() const {
    if (WiFi.isConnected()) {
        return String(WiFi.SSID());
    }
    return "";
}

bool TransportWrapper::isConnected() const {
    return _usb_enabled || (_wifi_enabled && WiFi.isConnected());
}

// ── Private helpers ──────────────────────────────────────────

void TransportWrapper::_update_wifi_client() {
    if (!_wifi_enabled || !WiFi.isConnected()) {
        return;
    }

    // Create and start the TCP server on first call after WiFi is up
    if (_wifi_server == nullptr) {
        WiFiServer *server = new WiFiServer(8080);
        server->begin();
        _wifi_server = server;
    }

    // If we already have a connected client, nothing to do
    if (_wifi_client != nullptr) {
        WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
        if (client->connected()) {
            return;
        }
        // Client disconnected — clean up so we can accept a new one
        client->stop();
        delete client;
        _wifi_client = nullptr;
        _wifi_connected = false;
    }

    // Accept a new incoming connection if one is waiting
    WiFiServer *server = static_cast<WiFiServer *>(_wifi_server);
    WiFiClient incoming = server->accept();
    if (incoming) {
        _wifi_client = new WiFiClient(incoming);
        _wifi_connected = true;
    }
}

void TransportWrapper::_update_source_lock() {
    // If already locked, check whether the source still has data
    if (_current_source == SOURCE_USB) {
        if (_usb_enabled && ::Serial.available()) return;  // stay locked
        _current_source = SOURCE_NONE;                     // drained — release
    }
    if (_current_source == SOURCE_WIFI) {
        _update_wifi_client();
        if (_wifi_client != nullptr) {
            WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
            if (client->connected() && client->available()) return;  // stay locked
        }
        _wifi_connected = false;
        _current_source = SOURCE_NONE;  // drained — release
    }

    // No lock — acquire one (USB has priority)
    if (_usb_enabled && ::Serial.available()) {
        _current_source = SOURCE_USB;
        return;
    }

    _update_wifi_client();
    if (_wifi_client != nullptr) {
        WiFiClient *client = static_cast<WiFiClient *>(_wifi_client);
        if (client->connected() && client->available()) {
            _wifi_connected = true;
            _current_source = SOURCE_WIFI;
            return;
        }
    }
    _wifi_connected = false;
}
