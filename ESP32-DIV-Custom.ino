#include "BluetoothModule.h"
#include "IrModule.h"
#include "NrfModule.h"
#include "PinConfig.h"
#include "SdExplorerModule.h"
#include "StorageModule.h"
#include "TouchUI.h"
#include "WifiModule.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Arduino.h>
#include <SPI.h>

// Instantiate Display globally
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS_PIN, TFT_DC_PIN, TFT_RST_PIN);

// Global State
int currentMenuIndex = 0;
bool isInSubMenu = false;
const int totalMenuOptions = 7;
const char *menuOptions[] = {"1. WiFi Network Scan",   "2. WiFi Beacon Spam",
                             "3. Bluetooth Broadcast", "4. NRF24 (2.4GHz) Ops",
                             "5. IR Send/Receive",     "6. Internal Storage",
                             "7. Battery Status"};

void drawMenu() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setCursor(10, 10);
  tft.setTextColor(ILI9341_GREEN);
  tft.setTextSize(2);
  tft.println("ESP32-DIV Menu");
  tft.drawLine(10, 30, 230, 30, ILI9341_WHITE);

  // Draw simple menu text
  for (int i = 0; i < totalMenuOptions; i++) {
    int yPos = 49 + (i * 22);

    if (i == currentMenuIndex) {
      tft.fillRect(5, yPos - 2, 230, 20, ILI9341_BLUE); // Highlight
      tft.setTextColor(ILI9341_WHITE);
    } else {
      tft.setTextColor(ILI9341_LIGHTGREY);
    }
    tft.setCursor(10, yPos);
    tft.setTextSize(2);
    tft.println(menuOptions[i]);
  }

  // Draw D-Pad Visual Guide (Pale outlines on the right side)
  // UP Zone
  tft.drawRect(250, 10, 60, 60, ILI9341_DARKGREY);
  tft.fillTriangle(280, 20, 265, 40, 295, 40, ILI9341_DARKGREY);

  // DOWN Zone
  tft.drawRect(250, 150, 60, 60, ILI9341_DARKGREY);
  tft.fillTriangle(280, 200, 265, 180, 295, 180, ILI9341_DARKGREY);

  // ENTER Zone (Center block)
  tft.drawRect(250, 80, 60, 60, ILI9341_DARKGREY);
  tft.fillCircle(280, 110, 15, ILI9341_DARKGREY);
}

void setup() {
  Serial.begin(115200);
  Serial.println("Starting ESP32-DIV-Custom...");

  // Dim the screen backlight to ~50% (128 out of 255) to save power
  // and prevent SD card brownouts during writes.
  pinMode(TFT_LED_PIN, OUTPUT);
  analogWrite(TFT_LED_PIN, 100); // 100/255 brightness

  // Prevent SPI Bus Collisions: Pull all CS pins HIGH before initializing SPI
  pinMode(TFT_CS_PIN, OUTPUT);
  digitalWrite(TFT_CS_PIN, HIGH);
  pinMode(NRF1_CSN_PIN, OUTPUT);
  digitalWrite(NRF1_CSN_PIN, HIGH);
  pinMode(NRF2_CSN_PIN, OUTPUT);
  digitalWrite(NRF2_CSN_PIN, HIGH);
  pinMode(NRF3_CSN_PIN, OUTPUT);
  digitalWrite(NRF3_CSN_PIN, HIGH);
  pinMode(TOUCH_CS_PIN, OUTPUT);
  digitalWrite(TOUCH_CS_PIN, HIGH);

  // Initialize main SPI (TFT, SD, NRF24)
  SPI.begin(SPI_SCLK_PIN, SPI_MISO_PIN, SPI_MOSI_PIN);

  setupStorage();

  // Initialize Display
  tft.begin();
  tft.setRotation(1); // Landscape

  // Initialize Touch
  setupTouch();

  drawMenu();
}

void handleMenuSelection(int index) {
  Serial.print("Selected Option: ");
  Serial.println(menuOptions[index]);

  isInSubMenu = true;

  if (index == 0) {
    setupWifiScanner();
  } else if (index == 1) {
    setupBeaconSpam();
  } else if (index == 2) {
    setupBluetoothBroadcast();
  } else if (index == 3) {
    setupNrfModule();
  } else if (index == 4) {
    setupIrModule();
  } else if (index == 5) {
    setupSdExplorer();
  } else {
    // Stub for unimplemented modules
    tft.fillScreen(ILI9341_BLACK);
    tft.setCursor(10, 10);
    tft.setTextColor(ILI9341_YELLOW);
    tft.setTextSize(2);
    tft.print("Executing:");
    tft.setCursor(10, 40);
    tft.setTextColor(ILI9341_WHITE);
    tft.println(menuOptions[index]);
    tft.setCursor(10, 100);
    tft.setTextColor(ILI9341_RED);
    tft.println("Module not ready.");
    tft.setTextColor(ILI9341_WHITE);
    tft.println("\nTap anywhere to exit.");
  }
}

void loop() {
  TouchDirection dir = readTouchDirection();

  // If we are in a sub-module, route control there
  if (isInSubMenu) {
    if (currentMenuIndex == 0) {
      runWifiScanner(dir);
    } else if (currentMenuIndex == 1) {
      runBeaconSpam(dir);
    } else if (currentMenuIndex == 2) {
      runBluetoothBroadcast();
      // Exit on any touch for generic modules
      if (dir != TOUCH_NONE) {
        isInSubMenu = false;
        drawMenu();
        delay(300); // debounce exit
      }
    } else if (currentMenuIndex == 3) {
      runNrfModule(dir);
    } else if (currentMenuIndex == 4) {
      if (!runIrModule(dir)) {
        isInSubMenu = false;
        drawMenu();
        delay(300); // debounce exit
      }
    } else if (currentMenuIndex == 5) {
      if (!runSdExplorer(dir)) {
        isInSubMenu = false;
        drawMenu();
        delay(300); // debounce exit
      }
    } else {
      // Catch exit from stub modules
      if (dir != TOUCH_NONE) {
        isInSubMenu = false;
        drawMenu();
        delay(300); // debounce exit
      }
    }
    return; // Skip main menu logic
  }

  // --- Main Menu D-Pad Navigation ---
  if (dir == TOUCH_UP) {
    if (currentMenuIndex > 0) {
      currentMenuIndex--;
      drawMenu(); // Highlight
      delay(200); // debounce scroll
    }
  } else if (dir == TOUCH_DOWN) {
    if (currentMenuIndex < totalMenuOptions - 1) {
      currentMenuIndex++;
      drawMenu(); // Highlight
      delay(200); // debounce scroll
    }
  } else if (dir == TOUCH_ENTER) {
    handleMenuSelection(currentMenuIndex);
    delay(300); // debounce entry
  }
}
