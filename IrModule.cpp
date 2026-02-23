#include "IrModule.h"
#include "PinConfig.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Arduino.h>
#include <IRrecv.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRutils.h>

extern Adafruit_ILI9341 tft;
extern int currentMenuIndex;

bool isIrActive = false;

// IR Objects (Static allocation prevents heap fragmentation crashes)
IRrecv irrecv(IR_RECEIVE_PIN);
IRsend irsend(IR_SEND_PIN);
decode_results results;

// Storage for captured signal
bool hasCapturedSignal = false;
uint16_t rawData[512]; // Storage for raw signal
uint16_t rawDataLen = 0;
uint16_t captureFreq = 38; // 38 kHz default

void setupIrModule() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print("IR Ops");
  tft.drawLine(10, 30, 230, 30, ILI9341_WHITE);

  tft.setTextSize(1);
  tft.setCursor(10, 40);
  tft.print("Init Receiver: GPIO ");
  tft.print(IR_RECEIVE_PIN);
  tft.setCursor(10, 50);
  tft.print("Init Transmitter: GPIO ");
  tft.print(IR_SEND_PIN);

  static bool isIrInitialized = false;
  if (!isIrInitialized) {
    irrecv.enableIRIn();
    yield();
    irsend.begin();
    yield();
    isIrInitialized = true;
  }

  delay(100);
  isIrActive = false;
  hasCapturedSignal = false;
}

void runIrModule() {
  if (!isIrActive) {
    tft.fillRect(0, 70, 240, 200, ILI9341_BLACK);
    tft.setCursor(10, 70);
    tft.setTextColor(ILI9341_YELLOW);
    tft.print("Mode: Receive/Transmit");
    tft.setCursor(10, 90);
    tft.setTextColor(ILI9341_LIGHTGREY);
    tft.print("Waiting for IR signal...");
    tft.setCursor(10, 110);
    tft.print("Touch TOP HALF to send capture");

    isIrActive = true;

    tft.setCursor(10, 215);
    tft.setTextColor(ILI9341_CYAN);
    tft.print("Touch BOTTOM to exit");
  }

  // Check for received IR signals
  if (irrecv.decode(&results)) {
    // We captured something
    hasCapturedSignal = true;

    // Convert to raw format for replaying (accurate reproduction)
    rawDataLen = results.rawlen - 1;
    if (rawDataLen > 512)
      rawDataLen = 512;
    for (uint16_t i = 1; i <= rawDataLen; i++) {
      rawData[i - 1] = results.rawbuf[i] * kRawTick;
    }

    Serial.println("\n--- IR SIGNAL CAPTURED ---");
    String protoName = typeToString(results.decode_type);
    Serial.print("Protocol: ");
    Serial.println(protoName);
    Serial.print("Cmd: 0x");
    Serial.println(uint64ToString(results.command, 16));
    Serial.print("Val: 0x");
    Serial.println(uint64ToString(results.value, 16));
    Serial.print("Bits: ");
    Serial.println(results.bits);

    tft.fillRect(0, 130, 240, 100, ILI9341_BLACK);
    tft.setCursor(10, 130);
    tft.setTextColor(ILI9341_GREEN);

    tft.print("Protocol: ");
    tft.print(protoName);

    tft.setCursor(10, 145);
    tft.print("Cmd: 0x");
    tft.print(uint64ToString(results.command, 16));

    tft.setCursor(10, 160);
    tft.print("Val: 0x");
    tft.print(uint64ToString(results.value, 16));

    tft.setCursor(10, 175);
    tft.print("Bits: ");
    tft.print(results.bits);

    tft.setCursor(10, 190);
    tft.print("Ready to transmit!");

    irrecv.resume(); // Prepare for next value
  }
}

// Global hook for ESP32-DIV-Custom.ino to trigger sending
void irSendTestSignal() {
  if (!hasCapturedSignal || rawDataLen == 0) {
    tft.fillRect(0, 215, 240, 25, ILI9341_BLACK);
    tft.setCursor(10, 215);
    tft.setTextColor(ILI9341_RED);
    tft.print("No signal captured yet!");
    return;
  }

  tft.fillRect(0, 215, 240, 25, ILI9341_BLACK);
  tft.setCursor(10, 215);
  tft.setTextColor(ILI9341_ORANGE);
  tft.print("Transmitting signal...");

  // Disable receiver temporarily
  irrecv.disableIRIn();

  // Send raw data directly to mimic exact pulse timings
  irsend.sendRaw(rawData, rawDataLen, captureFreq);

  // Re-enable receiver
  irrecv.enableIRIn();

  delay(100);

  tft.fillRect(0, 215, 240, 25, ILI9341_BLACK);
  tft.setCursor(10, 215);
  tft.setTextColor(ILI9341_GREEN);
  tft.print("Transmission complete!");
}
