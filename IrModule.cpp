#include "IrModule.h"
#include "PinConfig.h"
#include "StorageModule.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Arduino.h>
#include <IRrecv.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRutils.h>
#include <XPT2046_Touchscreen.h>

extern Adafruit_ILI9341 tft;
extern int currentMenuIndex;

enum IrMode {
  IR_MODE_MENU,
  IR_MODE_RECEIVE,
  IR_MODE_LIST_SAVED,
  IR_MODE_MANUAL
};
IrMode currentIrMode = IR_MODE_MENU;
int currentIrMenuIndex = 0;
bool isIrUiDrawn = false;
bool receiverLocked = false;

// IR Objects (Static allocation prevents heap fragmentation crashes)
IRrecv irrecv(IR_RECEIVE_PIN);
IRsend irsend(IR_SEND_PIN);
decode_results results;

// Storage for captured signal
bool hasCapturedSignal = false;
uint16_t rawData[512]; // Storage for raw signal
uint16_t rawDataLen = 0;
uint16_t captureFreq = 38; // 38 kHz default

// Directory for IR signals on SD card
const char *IR_DIR = "/IR_Signals";

void drawIrMenu() {
  tft.fillRect(0, 31, 320, 209, ILI9341_BLACK);
  const char *irMenuItems[] = {"1. Capture & Save", "2. Saved Internal Ops",
                               "3. Manual Payload Tx"};

  for (int i = 0; i < 3; i++) {
    int yPos = 50 + (i * 30);
    if (i == currentIrMenuIndex) {
      tft.fillRect(5, yPos - 2, 230, 25, ILI9341_BLUE);
      tft.setTextColor(ILI9341_WHITE);
    } else {
      tft.setTextColor(ILI9341_LIGHTGREY);
    }
    tft.setCursor(10, yPos);
    tft.setTextSize(2);
    tft.print(irMenuItems[i]);
  }

  tft.setCursor(10, 215);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_CYAN);
  tft.print("UP/DWN: Sel | R: Enter | L/B: Exit");
}

void drawIrUi() {
  tft.fillRect(0, 70, 240, 200, ILI9341_BLACK);
  tft.setCursor(10, 70);
  tft.setTextColor(ILI9341_YELLOW);

  if (currentIrMode == IR_MODE_RECEIVE) {
    tft.print("Mode: Receive/Transmit");
    tft.setCursor(10, 90);
    tft.setTextColor(ILI9341_LIGHTGREY);
    tft.print("Waiting for IR signal...");
    tft.setCursor(10, 110);
    tft.print("Tap TOP to Transmit Test");
    tft.setCursor(10, 130);
    tft.print("Tap RIGHT to Name & Save");
    tft.setCursor(10, 150);
    tft.setTextColor(ILI9341_ORANGE);
    tft.print("Tap LEFT to Clear Lock");
  } else if (currentIrMode == IR_MODE_MANUAL) {
    tft.print("Mode: Manual Input");
    tft.setCursor(10, 90);
    tft.setTextColor(ILI9341_LIGHTGREY);
    tft.print("Write custom payloads!");
    tft.setCursor(10, 110);
    tft.print("Tap TOP to create payload");
  }

  tft.setCursor(10, 215);
  tft.setTextColor(ILI9341_CYAN);
  tft.print("BOT/LEFT: Back to IR Menu");
}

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
    createDirIfNotExists(IR_DIR);

    irrecv.enableIRIn();
    yield();
    irsend.begin();
    yield();
    isIrInitialized = true;
  }

  delay(100);
  isIrUiDrawn = false;
  hasCapturedSignal = false;
  receiverLocked = false;
  currentIrMenuIndex = 0;
  currentIrMode = IR_MODE_MENU;
}

// --- SERIAL PARSER ---
void parseSerialCommand() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.startsWith("send ")) {
      // Ex: "send NEC 0x20DF10EF 32"
      int firstSpace = cmd.indexOf(' ');
      int secondSpace = cmd.indexOf(' ', firstSpace + 1);
      int thirdSpace = cmd.indexOf(' ', secondSpace + 1);

      if (secondSpace > 0 && thirdSpace > 0) {
        String protStr = cmd.substring(firstSpace + 1, secondSpace);
        String hexStr = cmd.substring(secondSpace + 1, thirdSpace);
        String bitStr = cmd.substring(thirdSpace + 1);

        uint64_t val = (uint64_t)strtoull(hexStr.c_str(), NULL, 16);
        int bits = bitStr.toInt();

        Serial.print("Serial Send -> Val: 0x");
        Serial.print((uint32_t)val, HEX);
        Serial.print(" Bits: ");
        Serial.println(bits);

        // Disable receiver temporarily
        irrecv.disableIRIn();

        // Simple protocol match
        if (protStr.equalsIgnoreCase("NEC"))
          irsend.sendNEC(val, bits);
        else if (protStr.equalsIgnoreCase("SAMSUNG"))
          irsend.sendSAMSUNG(val, bits);
        else if (protStr.equalsIgnoreCase("SONY"))
          irsend.sendSony(val, bits);

        // Re-enable receiver
        irrecv.enableIRIn();
      }
    }
  }
}

// --- VIRTUAL KEYBOARD ---
extern XPT2046_Touchscreen ts; // Defined in TouchUI.cpp

String runVirtualKeyboard(String promptText) {
  String inputBuffer = "";
  const char *keyboardLayout[4][10] = {
      {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
      {"A", "S", "D", "F", "G", "H", "J", "K", "L", "-"},
      {"Z", "X", "C", "V", "B", "N", "M", "DEL", " ", ">"},
      {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"}};

  bool kbDone = false;

  int cursorRow = 0;
  int cursorCol = 0;
  bool inBottomMenu = false; // false = typing, true = Save/Cancel selection
  int bottomMenuIndex = 0;   // 0 = Save, 1 = Cancel

  // Draw base Keyboard UI
  auto drawKbState = [&]() {
    tft.fillScreen(ILI9341_BLACK);
    tft.setTextColor(ILI9341_WHITE);
    tft.setTextSize(2);
    tft.setCursor(10, 10);
    tft.print(promptText);

    tft.fillRect(10, 35, 300, 30, ILI9341_DARKGREY);
    tft.setCursor(15, 42);
    tft.setTextColor(ILI9341_YELLOW);
    tft.print(inputBuffer);
    tft.print("_");

    // Draw Buttons
    int startY = 80;
    for (int row = 0; row < 4; row++) {
      for (int col = 0; col < 10; col++) {
        int bx = 5 + (col * 31);
        int by = startY + (row * 35);

        if (!inBottomMenu && row == cursorRow && col == cursorCol) {
          tft.fillRect(bx, by, 29, 32, ILI9341_BLUE); // Highlighted
          tft.setTextColor(ILI9341_WHITE);
        } else {
          tft.drawRect(bx, by, 29, 32, ILI9341_WHITE); // Normal
          tft.setTextColor(ILI9341_CYAN);
        }

        tft.setCursor(bx + 8, by + 8);
        tft.print(keyboardLayout[row][col]);
      }
    }

    // Enter / Cancel buttons at bottom
    if (inBottomMenu && bottomMenuIndex == 0) {
      tft.fillRect(5, 220, 150, 20, ILI9341_BLUE); // Highlighted Save
    } else {
      tft.fillRect(5, 220, 150, 20, ILI9341_DARKGREEN);
    }
    tft.setCursor(30, 223);
    tft.setTextColor(ILI9341_WHITE);
    tft.print("SAVE / ENTER");

    if (inBottomMenu && bottomMenuIndex == 1) {
      tft.fillRect(165, 220, 150, 20, ILI9341_BLUE); // Highlighted Cancel
    } else {
      tft.fillRect(165, 220, 150, 20, ILI9341_MAROON);
    }
    tft.setCursor(190, 223);
    tft.setTextColor(ILI9341_WHITE);
    tft.print("CANCEL");
  };

  drawKbState();
  delay(500); // Debounce initial entry

  while (!kbDone) {
    TouchDirection d = readTouchDirection();

    if (d != TOUCH_NONE) {
      if (inBottomMenu) {
        if (d == TOUCH_UP) {
          inBottomMenu = false;
          cursorRow = 3; // Go back to the bottom row of the keyboard
        } else if (d == TOUCH_LEFT || d == TOUCH_RIGHT) {
          bottomMenuIndex =
              (bottomMenuIndex == 0) ? 1 : 0; // Toggle Save/Cancel
        } else if (d == TOUCH_ENTER) {
          if (bottomMenuIndex == 0) {
            kbDone = true; // Save
          } else {
            inputBuffer = ""; // Cancel
            kbDone = true;
          }
        }
      } else {
        // In Keyboard Grid
        if (d == TOUCH_UP && cursorRow > 0) {
          cursorRow--;
        } else if (d == TOUCH_DOWN) {
          if (cursorRow < 3) {
            cursorRow++;
          } else {
            inBottomMenu = true; // Move down into the save/cancel menu
            bottomMenuIndex = (cursorCol < 5) ? 0 : 1;
          }
        } else if (d == TOUCH_LEFT && cursorCol > 0) {
          cursorCol--;
        } else if (d == TOUCH_RIGHT && cursorCol < 9) {
          cursorCol++;
        } else if (d == TOUCH_ENTER) {
          String key = keyboardLayout[cursorRow][cursorCol];
          if (key == "DEL") {
            if (inputBuffer.length() > 0)
              inputBuffer.remove(inputBuffer.length() - 1);
          } else if (key == ">") {
            // Space placeholder
          } else {
            if (inputBuffer.length() < 11) {
              inputBuffer += key;
            }
          }
        }
      }

      drawKbState();
      delay(250); // Debounce next move
    }
  }

  tft.fillScreen(ILI9341_BLACK); // Clear string back up
  return inputBuffer;
}

void saveToUniversal(decode_type_t protocol, uint64_t code, uint16_t bits,
                     String customName) {
  if (!ensureStorageReady()) {
    tft.fillRect(0, 170, 240, 40, ILI9341_BLACK);
    tft.setCursor(10, 170);
    tft.setTextColor(ILI9341_RED);
    tft.print("Storage not ready!");
    delay(2000);
    return;
  }

  String protoName = typeToString(protocol);

  String fileContent = "Filetype: IR signals file\n";
  fileContent += "Version: 1\n#\n";
  fileContent += "name: " + customName + "\n";
  fileContent += "type: parsed\n";
  fileContent += "protocol: " + protoName + "\n";
  fileContent += "address: 00 00 00 00\n";
  fileContent += "command: " + String((unsigned long)(code >> 32), HEX) +
                 String((unsigned long)(code & 0xFFFFFFFF), HEX) + "\n";
  fileContent += "bits: " + String(bits) + "\n";

  String filePath = String(IR_DIR) + "/" + customName + ".ir";

  if (writeStringToFile(filePath.c_str(), fileContent)) {
    tft.fillRect(0, 170, 240, 40, ILI9341_BLACK);
    tft.setCursor(10, 170);
    tft.setTextColor(ILI9341_GREEN);
    tft.print("Saved Internal: ");
    tft.print(customName);
  } else {
    tft.fillRect(0, 170, 240, 40, ILI9341_BLACK);
    tft.setCursor(10, 170);
    tft.setTextColor(ILI9341_RED);
    tft.print("Save Failed!");
  }
  delay(1500);
}

void irSendTestSignal() {
  if (!hasCapturedSignal || rawDataLen == 0) {
    tft.fillRect(0, 170, 240, 40, ILI9341_BLACK);
    tft.setCursor(10, 170);
    tft.setTextColor(ILI9341_RED);
    tft.print("No signal captured yet!");
    return;
  }

  tft.fillRect(0, 170, 240, 40, ILI9341_BLACK);
  tft.setCursor(10, 170);
  tft.setTextColor(ILI9341_ORANGE);
  tft.print("Transmitting signal...");

  // Disable receiver temporarily
  irrecv.disableIRIn();

  // Send raw data directly to mimic exact pulse timings
  irsend.sendRaw(rawData, rawDataLen, captureFreq);

  // Re-enable receiver to keep the lock going until explicitly cleared
  irrecv.enableIRIn();

  delay(100);

  tft.fillRect(0, 170, 240, 40, ILI9341_BLACK);
  tft.setCursor(10, 170);
  tft.setTextColor(ILI9341_GREEN);
  tft.print("Transmission complete!");
}

void runUniversalRemote() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setCursor(10, 10);
  tft.setTextColor(ILI9341_YELLOW);
  tft.setTextSize(2);
  tft.print("Saved IR List (INT)");
  tft.drawLine(10, 30, 230, 30, ILI9341_WHITE);

  if (!ensureStorageReady()) {
    tft.setCursor(10, 50);
    tft.setTextColor(ILI9341_RED);
    tft.print("Storage not ready!");
    delay(2000);
    isIrUiDrawn = false;
    return;
  }

  std::vector<String> files = listFilesWithExtension(IR_DIR, ".ir");

  if (files.empty()) {
    tft.setCursor(10, 50);
    tft.setTextColor(ILI9341_RED);
    tft.print("No saved signals.");
    tft.setCursor(10, 80);
    tft.setTextColor(ILI9341_LIGHTGREY);
    tft.print("Tap anywhere to exit.");
    while (!ts.touched()) {
      delay(50);
    }
    isIrUiDrawn = false; // Force redraw of main menu
    return;
  }

  int listIndex = 0;
  bool listDone = false;
  int numSavedIr = files.size();

  auto drawList = [&]() {
    tft.fillRect(0, 31, 320, 180, ILI9341_BLACK);
    // Draw up to 6 items to fit on screen, scroll if more
    int startIdx = max(0, listIndex - 2);
    int endIdx = min(numSavedIr, startIdx + 6);

    for (int i = startIdx; i < endIdx; i++) {
      int screenIdx = i - startIdx;
      int yPos = 40 + (screenIdx * 30);
      if (i == listIndex) {
        tft.fillRect(5, yPos - 2, 230, 25, ILI9341_BLUE);
        tft.setTextColor(ILI9341_WHITE);
      } else {
        tft.setTextColor(ILI9341_LIGHTGREY);
      }
      tft.setCursor(10, yPos);
      tft.print(i + 1);
      tft.print(". ");

      String displayName = files[i];
      if (displayName.endsWith(".ir")) {
        displayName = displayName.substring(0, displayName.length() - 3);
      }
      tft.print(displayName);
    }
    tft.setCursor(10, 215);
    tft.setTextColor(ILI9341_CYAN);
    tft.print("UP/DWN: Sel | R: FIRE | L: Back");
  };

  drawList();
  delay(300); // Debounce entry

  while (!listDone) {
    TouchDirection d = readTouchDirection();
    if (d == TOUCH_UP && listIndex > 0) {
      listIndex--;
      drawList();
      delay(200);
    } else if (d == TOUCH_DOWN && listIndex < numSavedIr - 1) {
      listIndex++;
      drawList();
      delay(200);
    } else if (d == TOUCH_LEFT || d == TOUCH_ENTER) {
      listDone = true; // Exit list without firing
    } else if (d == TOUCH_RIGHT) {
      // Fire the selected IR
      String selectedFile = files[listIndex];
      String filePath = String(IR_DIR) + "/" + selectedFile;
      String content = readFileAsString(filePath.c_str());

      tft.fillRect(0, 215, 320, 25, ILI9341_BLACK);
      tft.setCursor(10, 215);

      if (content.length() == 0) {
        tft.setTextColor(ILI9341_RED);
        tft.print("Failed to read IR file.");
      } else {
        // Parse the file lightly
        String protoStr = "";
        String codeStr = "";
        String bitsStr = "";

        int pIdx = content.indexOf("protocol: ");
        if (pIdx > 0) {
          int eIdx = content.indexOf('\n', pIdx);
          protoStr = content.substring(pIdx + 10, eIdx);
          protoStr.trim();
        }

        int cIdx = content.indexOf("command: ");
        if (cIdx > 0) {
          int eIdx = content.indexOf('\n', cIdx);
          codeStr = content.substring(cIdx + 9, eIdx);
          codeStr.trim();
        }

        int bIdx = content.indexOf("bits: ");
        if (bIdx > 0) {
          int eIdx = content.indexOf('\n', bIdx);
          bitsStr = content.substring(bIdx + 6, eIdx);
          bitsStr.trim();
        }

        if (protoStr != "" && codeStr != "") {
          tft.setTextColor(ILI9341_ORANGE);
          tft.print("Firing: ");
          String displayName = selectedFile;
          if (displayName.endsWith(".ir")) {
            displayName = displayName.substring(0, displayName.length() - 3);
          }
          tft.print(displayName);

          uint64_t code = (uint64_t)strtoull(codeStr.c_str(), NULL, 16);
          uint16_t bits = (bitsStr != "") ? bitsStr.toInt() : 32;

          irrecv.disableIRIn();
          if (protoStr.equalsIgnoreCase("NEC"))
            irsend.sendNEC(code, bits);
          else if (protoStr.equalsIgnoreCase("SAMSUNG"))
            irsend.sendSAMSUNG(code, bits);
          else if (protoStr.equalsIgnoreCase("SONY"))
            irsend.sendSony(code, bits);
          else
            irsend.sendNEC(code, bits); // Fallback generic

          irrecv.enableIRIn();
        } else {
          tft.setTextColor(ILI9341_RED);
          tft.print("Invalid file format.");
        }
      }

      delay(500);
      drawList(); // Redraw menu UI
    }
  }

  isIrUiDrawn = false;
}

void runManualInput() {
  String hexInput = runVirtualKeyboard("Enter Hex Code (w/o 0x):");
  if (hexInput.length() == 0)
    return;

  String bitsInput = runVirtualKeyboard("Enter Bits (e.g. 32):");
  if (bitsInput.length() == 0)
    return;

  String nameInput = runVirtualKeyboard("Name to Save:");
  if (nameInput.length() == 0)
    return;

  uint64_t code = (uint64_t)strtoull(hexInput.c_str(), NULL, 16);
  uint16_t bits = (bitsInput != "") ? bitsInput.toInt() : 32;

  // Default to NEC for manual typing for simplicity
  saveToUniversal(NEC, code, bits, nameInput);
}

bool runIrModule(TouchDirection dir) {
  if (!isIrUiDrawn) {
    if (currentIrMode == IR_MODE_MENU) {
      drawIrMenu();
    } else if (currentIrMode == IR_MODE_LIST_SAVED) {
      // Defer drawing to runUniversalRemote since it blocks
    } else {
      drawIrUi();
    }
    isIrUiDrawn = true;
  }

  // Monitor serial for "send NEC <hex>" command
  parseSerialCommand();

  // Mode Logic
  if (currentIrMode == IR_MODE_MENU) {
    if (dir == TOUCH_UP && currentIrMenuIndex > 0) {
      currentIrMenuIndex--;
      drawIrMenu();
      delay(200);
    } else if (dir == TOUCH_DOWN && currentIrMenuIndex < 2) {
      currentIrMenuIndex++;
      drawIrMenu();
      delay(200);
    } else if (dir == TOUCH_LEFT || dir == TOUCH_DOWN) {
      // Since we hijack DOWN for navigation, if user hits very bottom or left,
      // exit
      if (dir == TOUCH_LEFT) {
        isIrUiDrawn = false;
        return false;
      } else if (dir == TOUCH_DOWN &&
                 currentIrMenuIndex == 2) { // Already at bottom? Exit maybe?
        // Safer to use LEFT to exit menu, but let's allow it if we detect it's
        // past items
      }
    } else if (dir == TOUCH_RIGHT || dir == TOUCH_ENTER) {
      if (currentIrMenuIndex == 0)
        currentIrMode = IR_MODE_RECEIVE;
      else if (currentIrMenuIndex == 1)
        currentIrMode = IR_MODE_LIST_SAVED;
      else if (currentIrMenuIndex == 2)
        currentIrMode = IR_MODE_MANUAL;

      tft.fillRect(0, 31, 320, 209, ILI9341_BLACK); // Clear menu area
      isIrUiDrawn = false;
      return true;
    }
  } else if (currentIrMode == IR_MODE_LIST_SAVED) {
    // Blocks internally until user presses LEFT
    runUniversalRemote();
    currentIrMode = IR_MODE_MENU; // Once done, loop back to menu
    isIrUiDrawn = false;
    return true;
  } else if (currentIrMode == IR_MODE_MANUAL) {
    if (dir == TOUCH_UP) {
      runManualInput();
      currentIrMode = IR_MODE_MENU;
      isIrUiDrawn = false;
    } else if (dir == TOUCH_LEFT || dir == TOUCH_DOWN || dir == TOUCH_RIGHT) {
      currentIrMode = IR_MODE_MENU;
      isIrUiDrawn = false;
      return true;
    }
  } else {
    // Receive Mode
    if (dir == TOUCH_UP) {
      irSendTestSignal();
    } else if (dir == TOUCH_ENTER) {
      if (hasCapturedSignal) {
        String enteredName = runVirtualKeyboard("Enter Name for IR:");
        if (enteredName.length() > 0) {
          saveToUniversal(results.decode_type, results.command, results.bits,
                          enteredName);
        }
        currentIrMode = IR_MODE_MENU;
        isIrUiDrawn = false;
        return true;
      }
    } else if (dir == TOUCH_LEFT || dir == TOUCH_DOWN) {
      if (dir == TOUCH_LEFT && receiverLocked) {
        // First left touch unlocks if locked
        receiverLocked = false;
        hasCapturedSignal = false;
        rawDataLen = 0;
        tft.fillRect(0, 170, 240, 40, ILI9341_BLACK);
        tft.setCursor(10, 170);
        tft.setTextColor(ILI9341_GREEN);
        tft.print("Receiver Unlocked!");
      } else {
        // Second left touch or DOWN goes back to menu
        currentIrMode = IR_MODE_MENU;
        isIrUiDrawn = false;
        return true;
      }
    }

    if (!receiverLocked && irrecv.decode(&results)) {
      if (results.bits > 0 && results.decode_type != UNKNOWN) {
        hasCapturedSignal = true;
        receiverLocked =
            true; // Lock the receiver so tiny repeats don't overwrite!

        rawDataLen = results.rawlen - 1;
        if (rawDataLen > 512)
          rawDataLen = 512;
        for (uint16_t i = 1; i <= rawDataLen; i++) {
          rawData[i - 1] = results.rawbuf[i] * kRawTick;
        }

        String protoName = typeToString(results.decode_type);

        // Flipper Zero .ir format emulation
        Serial.println("\nFiletype: IR signals file");
        Serial.println("Version: 1");
        Serial.println("#");
        Serial.println("name: Captured_Signal");
        Serial.println("type: parsed");
        Serial.print("protocol: ");
        Serial.println(protoName);
        Serial.println("address: 00 00 00 00"); // Simulating Flipper format
        Serial.print("command: ");
        Serial.println(uint64ToString(results.command, 16));

        tft.fillRect(0, 170, 240, 40, ILI9341_BLACK);
        tft.setCursor(10, 170);
        tft.setTextColor(ILI9341_GREEN);
        tft.print("Locked: ");
        tft.print(protoName);
        tft.setCursor(10, 185);
        tft.print("Cmd: 0x");
        tft.print(uint64ToString(results.command, 16));
        tft.setCursor(10, 200);
        tft.print(results.bits);
        tft.print(" Bits. Tx/Save ready.");
      }
      irrecv.resume();
    }
  }

  return true;
}
