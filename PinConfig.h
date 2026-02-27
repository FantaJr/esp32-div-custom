#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

#include <Arduino.h>

// ==========================================
// PIN CONFIGURATION FOR ESP32-DIV-Custom
// ==========================================

// --- MAIN SPI BUS (TFT, SD, NRF24) ---
#define SPI_SCLK_PIN 12
#define SPI_MISO_PIN 13
#define SPI_MOSI_PIN 11

// --- DISPLAY (Adafruit ILI9341) ---
#define TFT_CS_PIN 10
#define TFT_DC_PIN 9
#define TFT_RST_PIN 14 // Can be set to -1 if connected to ESP EN pin
#define TFT_LED_PIN                                                            \
  3 // Connect screen's VCC/LED/BLK pin here to dim the backlight

// --- TOUCH SCREEN (XPT2046) - SECONDARY SPI ---
#define TOUCH_SCLK_PIN 18
#define TOUCH_MISO_PIN 17
#define TOUCH_MOSI_PIN 16

#define TOUCH_CS_PIN 15
#define TOUCH_IRQ_PIN 255 // Set to 255 if not used

// --- NRF24 MODULES (SPI) ---
// Module 1 (e.g. 2.4GHz monitoring)
#define NRF1_CE_PIN 7
#define NRF1_CSN_PIN 8

// Module 2 (e.g. 2.4GHz Jamming/Spoofing)
#define NRF2_CE_PIN 1
#define NRF2_CSN_PIN 2

// Refined NRF mapping:
#define NRF3_CE_PIN 38
#define NRF3_CSN_PIN 39

// --- INFRARED (IR) ---
#define IR_RECEIVE_PIN 40
#define IR_SEND_PIN 41

// --- INTERNAL STORAGE (LittleFS) ---
// No pins needed, uses internal Flash memory

// Note: Battery pins omitted per user request.

// ==========================================

#endif // PIN_CONFIG_H
