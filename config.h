#pragma once

// ============================================================================
//  ESP32 Smart Switch — Configuration
//  Update your Wi-Fi credentials and calibrate servo angles before flashing.
// ============================================================================

// --- Wi-Fi & Network --------------------------------------------------------
#define WIFI_SSID           "YOUR_WIFI_SSID"
#define WIFI_PASSWORD       "YOUR_WIFI_PASSWORD"
#define MDNS_HOSTNAME       "smartswitch"   // Reachable at http://smartswitch.local
#define DEVICE_NAME         "Room Light"    // Shown on Web UI & OLED header

#define WIFI_CONNECT_TIMEOUT_MS   15000UL
#define WIFI_RECONNECT_INTERVAL_MS 15000UL

// --- Servo Motor (SG90 / MG90S on GPIO 13) ----------------------------------
#define SERVO_PIN           13
#define SERVO_MIN_US        500
#define SERVO_MAX_US        2400

// Calibrate these angles to match your physical rocker/toggle switch mount:
#define SERVO_NEUTRAL_ANGLE 90
#define SERVO_ON_ANGLE      135
#define SERVO_OFF_ANGLE     45

// Non-blocking actuation timings (milliseconds)
#define SERVO_PRESS_MS      400UL   // How long the horn holds the switch down
#define SERVO_SETTLE_MS     350UL   // Time allowed to return to neutral before detach

// --- OLED Display (0.96" I2C SSD1306 128x64) --------------------------------
#define I2C_SDA_PIN         21
#define I2C_SCL_PIN         22
#define OLED_WIDTH          128
#define OLED_HEIGHT         64
#define OLED_RESET_PIN      -1
#define OLED_ADDR_PRIMARY   0x3C
#define OLED_ADDR_FALLBACK  0x3D

// --- Serial Debug -----------------------------------------------------------
#define SERIAL_BAUD_RATE    115200
