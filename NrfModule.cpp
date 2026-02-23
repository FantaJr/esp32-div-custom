#include "NrfModule.h"
#include "PinConfig.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Arduino.h>
#include <RF24.h>
#include <SPI.h>
#include <nRF24L01.h>

extern Adafruit_ILI9341 tft;

// Custom SPI Bus for NRF24 Modules
#if CONFIG_IDF_TARGET_ESP32S3
SPIClass nrfSpi(FSPI); // ESP32-S3 uses FSPI
#else
SPIClass nrfSpi(VSPI); // Standard ESP32 uses VSPI
#endif

// Instancing the 3 NRF24 objects
RF24 radio1(NRF1_CE_PIN, NRF1_CSN_PIN);
RF24 radio2(NRF2_CE_PIN, NRF2_CSN_PIN);
RF24 radio3(NRF3_CE_PIN, NRF3_CSN_PIN);

bool isNrfActive = false;

// Attack Groups
const uint8_t ble_channels[] = {2, 26, 80};
const int bluetooth_channels[] = {32, 34, 46, 48, 50, 52, 0,  1,  2,  4, 6,
                                  8,  22, 24, 26, 28, 30, 74, 76, 78, 80};

uint8_t channelGroup1[] = {2, 5, 8, 11};
uint8_t channelGroup2[] = {26, 29, 32, 35};
uint8_t channelGroup3[] = {80, 83, 86, 89};

void configureRadio(RF24 &radio, const uint8_t *channels, size_t size) {
  radio.setAutoAck(false);
  radio.stopListening();
  radio.setRetries(0, 0);
  radio.setPALevel(RF24_PA_MAX, true);
  radio.setDataRate(RF24_2MBPS);
  radio.setCRCLength(RF24_CRC_DISABLED);

  // Initial set
  radio.setChannel(channels[0]);
  radio.startConstCarrier(RF24_PA_MAX, channels[0]);
}

void setupNrfModule() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print("NRF24 Ops");
  tft.drawLine(10, 30, 230, 30, ILI9341_WHITE);

  tft.setTextSize(1);
  tft.setCursor(10, 40);
  tft.print("Initializing Radios...");

  // Initialize the SPI Bus
  nrfSpi.begin(NRF_SCLK_PIN, NRF_MISO_PIN, NRF_MOSI_PIN);
  delay(100);

  bool r1 = radio1.begin(&nrfSpi);
  if (r1)
    radio1.setPALevel(RF24_PA_MIN);
  delay(50);

  bool r2 = radio2.begin(&nrfSpi);
  if (r2)
    radio2.setPALevel(RF24_PA_MIN);
  delay(50);

  bool r3 = radio3.begin(&nrfSpi);
  if (r3)
    radio3.setPALevel(RF24_PA_MIN);
  delay(50);

  tft.setCursor(10, 60);
  tft.print("Radio 1 (CE:");
  tft.print(NRF1_CE_PIN);
  tft.print("): ");
  tft.println(r1 ? "OK" : "FAIL");

  tft.setCursor(10, 75);
  tft.print("Radio 2 (CE:");
  tft.print(NRF2_CE_PIN);
  tft.print("): ");
  tft.println(r2 ? "OK" : "FAIL");

  tft.setCursor(10, 90);
  tft.print("Radio 3 (CE:");
  tft.print(NRF3_CE_PIN);
  tft.print("): ");
  tft.println(r3 ? "OK" : "FAIL");

  if (r1) {
    configureRadio(radio1, channelGroup1, sizeof(channelGroup1));
    radio1.setPALevel(RF24_PA_MAX);
  }
  yield();
  if (r2) {
    configureRadio(radio2, channelGroup2, sizeof(channelGroup2));
    radio2.setPALevel(RF24_PA_MAX);
  }
  yield();
  if (r3) {
    configureRadio(radio3, channelGroup3, sizeof(channelGroup3));
    radio3.setPALevel(RF24_PA_MAX);
  }

  delay(2000);
  isNrfActive = false;
}

void runNrfModule(TouchDirection dir) {
  if (!isNrfActive) {
    tft.fillRect(0, 110, 240, 200, ILI9341_BLACK);
    tft.setCursor(10, 110);
    tft.setTextColor(ILI9341_YELLOW);
    tft.print("Starting BLE/BT 2.4GHz Sweep...");

    tft.setCursor(10, 130);
    tft.setTextColor(ILI9341_RED);
    tft.print("[*] Constant Carrier ON");

    isNrfActive = true;

    tft.setCursor(10, 300);
    tft.setTextColor(ILI9341_CYAN);
    tft.print("Tap anywhere to stop & exit");
  } else {
    // Extremely Fast Attack Sequence (Fungible AFH sweeping)
    int channel1 = ble_channels[random(sizeof(ble_channels))];
    radio1.startConstCarrier(RF24_PA_MAX, channel1);

    int channel2 = bluetooth_channels[random(sizeof(bluetooth_channels) /
                                             sizeof(bluetooth_channels[0]))];
    radio2.startConstCarrier(RF24_PA_MAX, channel2);

    int channel3 = bluetooth_channels[random(sizeof(bluetooth_channels) /
                                             sizeof(bluetooth_channels[0]))];
    radio3.startConstCarrier(RF24_PA_MAX, channel3);

    // Animate frequency sweeps (slowed down visually so we don't block the
    // radios)
    static int loopCount = 0;
    loopCount++;
    if (loopCount % 50 == 0) { // Only draw UI every 50 sweeps
      static int barHeight1 = 10;
      static int barHeight2 = 10;
      static int barHeight3 = 10;

      tft.fillRect(30, 240 - 100, 40, 100, ILI9341_BLACK);
      tft.fillRect(100, 240 - 100, 40, 100, ILI9341_BLACK);
      tft.fillRect(170, 240 - 100, 40, 100, ILI9341_BLACK);

      barHeight1 = random(10, 100);
      barHeight2 = random(10, 100);
      barHeight3 = random(10, 100);

      tft.fillRect(30, 240 - barHeight1, 40, barHeight1, ILI9341_RED);
      tft.fillRect(100, 240 - barHeight2, 40, barHeight2, ILI9341_ORANGE);
      tft.fillRect(170, 240 - barHeight3, 40, barHeight3, ILI9341_YELLOW);
    }

    delay(1); // Micro-yield to prevent watchdog, keeps hopping very fast
  }

  // Handle Exit
  if (dir != TOUCH_NONE) {
    isNrfActive = false;

    // CRITICAL: Stop the radios from broadcasting!
    radio1.stopConstCarrier();
    radio2.stopConstCarrier();
    radio3.stopConstCarrier();

    radio1.powerDown();
    radio2.powerDown();
    radio3.powerDown();

    extern bool isInSubMenu;
    extern void drawMenu();
    isInSubMenu = false;
    drawMenu();
    delay(300);
  }
}
