#include "SdExplorerModule.h"
#include "StorageModule.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

extern Adafruit_ILI9341 tft;
extern int currentMenuIndex;

String currentPath = "/";
std::vector<FileItem> currentFiles;
int sdListIndex = 0;
bool isSdUiDrawn = false;

void drawSdExplorerUi() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setCursor(10, 10);
  tft.setTextColor(ILI9341_YELLOW);
  tft.setTextSize(2);
  tft.print("Storage Explorer");
  tft.drawLine(10, 30, 230, 30, ILI9341_WHITE);

  if (!ensureStorageReady()) {
    tft.setCursor(10, 50);
    tft.setTextColor(ILI9341_RED);
    tft.print("Storage not ready!");
    tft.setCursor(10, 80);
    tft.setTextColor(ILI9341_LIGHTGREY);
    tft.print("Tap anywhere to exit.");
    return;
  }

  tft.setTextSize(1);
  tft.setCursor(10, 35);
  tft.setTextColor(ILI9341_CYAN);
  tft.print("Path: ");
  tft.print(currentPath);

  tft.fillRect(0, 50, 320, 160, ILI9341_BLACK);

  if (currentFiles.empty()) {
    tft.setCursor(10, 60);
    tft.setTextColor(ILI9341_LIGHTGREY);
    tft.print("Directory is empty.");
  } else {
    int startIdx = max(0, sdListIndex - 3);
    int endIdx = min((int)currentFiles.size(), startIdx + 8);

    for (int i = startIdx; i < endIdx; i++) {
      int screenIdx = i - startIdx;
      int yPos = 55 + (screenIdx * 20);

      if (i == sdListIndex) {
        tft.fillRect(5, yPos - 2, 230, 18, ILI9341_BLUE);
        tft.setTextColor(ILI9341_WHITE);
      } else {
        tft.setTextColor(ILI9341_LIGHTGREY);
      }

      tft.setCursor(10, yPos);
      if (currentPath != "/" && i == 0) {
        tft.print("[..] (UP DIR)");
      } else {
        if (currentFiles[i].isDirectory) {
          tft.print("[DIR] ");
        } else {
          tft.print("      ");
        }
        tft.print(currentFiles[i].name);
      }
    }
  }

  tft.setCursor(10, 220);
  tft.setTextColor(ILI9341_GREEN);
  tft.print("UP/DWN: Sel | R: Open | L: Back");
}

void setupSdExplorer() {
  currentPath = "/";
  if (ensureStorageReady()) {
    currentFiles = listDirectoryContents(currentPath.c_str());
    if (currentPath != "/") {
      FileItem upDir = {"..", true, 0};
      currentFiles.insert(currentFiles.begin(), upDir);
    }
  }
  sdListIndex = 0;
  isSdUiDrawn = false;
}

bool runSdExplorer(TouchDirection dir) {
  if (!isSdUiDrawn) {
    drawSdExplorerUi();
    isSdUiDrawn = true;
  }

  if (!ensureStorageReady()) {
    if (dir != TOUCH_NONE) {
      isSdUiDrawn = false;
      return false; // Exit to main
    }
    return true;
  }

  if (dir == TOUCH_UP && sdListIndex > 0) {
    sdListIndex--;
    drawSdExplorerUi();
    delay(200);
  } else if (dir == TOUCH_DOWN && sdListIndex < (int)currentFiles.size() - 1) {
    sdListIndex++;
    drawSdExplorerUi();
    delay(200);
  } else if (dir == TOUCH_LEFT) {
    isSdUiDrawn = false;
    return false; // Exit to main menu
  } else if (dir == TOUCH_RIGHT || dir == TOUCH_ENTER) {
    if (currentFiles.empty())
      return true;

    FileItem selected = currentFiles[sdListIndex];
    if (selected.name == "..") {
      // Go up one directory
      int lastSlash = currentPath.lastIndexOf('/', currentPath.length() - 2);
      if (lastSlash >= 0) {
        currentPath = currentPath.substring(0, lastSlash + 1);
      } else {
        currentPath = "/";
      }

      currentFiles = listDirectoryContents(currentPath.c_str());
      if (currentPath != "/") {
        FileItem upDir = {"..", true, 0};
        currentFiles.insert(currentFiles.begin(), upDir);
      }
      sdListIndex = 0;
      drawSdExplorerUi();
      delay(300);
    } else if (selected.isDirectory) {
      // Enter directory
      if (!currentPath.endsWith("/")) {
        currentPath += "/";
      }
      currentPath += selected.name;

      currentFiles = listDirectoryContents(currentPath.c_str());
      FileItem upDir = {"..", true, 0};
      currentFiles.insert(currentFiles.begin(), upDir);

      sdListIndex = 0;
      drawSdExplorerUi();
      delay(300);
    } else {
      // It's a file, maybe show info
      tft.fillRect(0, 215, 320, 25, ILI9341_BLACK);
      tft.setCursor(10, 215);
      tft.setTextColor(ILI9341_ORANGE);
      tft.print("File: ");
      tft.print(selected.name);
      tft.print(" (");
      tft.print(selected.size);
      tft.print(" B)");
      delay(1500);
      drawSdExplorerUi();
    }
  }

  return true;
}
