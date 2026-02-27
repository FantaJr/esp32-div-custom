#include "StorageModule.h"

bool isStorageReady = false;

void setupStorage() {
  Serial.println("Initializing Internal LittleFS...");

  // Set to true to format SPIFFS/LittleFS if mounting fails (e.g. first boot)
  if (LittleFS.begin(true)) {
    isStorageReady = true;
    Serial.println("LittleFS Mounted Successfully.");

    // Print total bytes and used bytes
    size_t totalBytes = LittleFS.totalBytes();
    size_t usedBytes = LittleFS.usedBytes();
    Serial.printf("LittleFS Size: %u Bytes\n", totalBytes);
    Serial.printf("LittleFS Used: %u Bytes\n", usedBytes);
  } else {
    Serial.println("LittleFS Mount Failed!");
    isStorageReady = false;
  }
}

bool ensureStorageReady() {
  if (isStorageReady)
    return true;

  Serial.println("Attempting dynamic LittleFS mount...");
  if (LittleFS.begin(true)) {
    isStorageReady = true;
    Serial.println("Dynamic mount successful!");
    return true;
  }
  Serial.println("Dynamic mount failed!");
  return false;
}

bool createDirIfNotExists(const char *path) {
  if (!ensureStorageReady())
    return false;

  if (!LittleFS.exists(path)) {
    Serial.printf("Creating Dir: %s\n", path);
    if (LittleFS.mkdir(path)) {
      return true;
    } else {
      Serial.println("mkdir failed");
      return false;
    }
  }
  return true; // Directory already exists
}

bool writeStringToFile(const char *path, const String &data) {
  if (!ensureStorageReady())
    return false;

  Serial.printf("Writing file: %s\n", path);

  File file = LittleFS.open(path, FILE_WRITE);
  if (!file) {
    Serial.println("Failed to open file for writing");
    return false;
  }

  size_t written = file.print(data);
  file.close();

  return (written == data.length());
}

bool appendStringToFile(const char *path, const String &data) {
  if (!ensureStorageReady())
    return false;

  Serial.printf("Appending to file: %s\n", path);

  File file = LittleFS.open(path, FILE_APPEND);
  if (!file) {
    Serial.println("Failed to open file for appending");
    return false;
  }

  size_t written = file.print(data);
  file.close();

  return (written == data.length());
}

String readFileAsString(const char *path) {
  String contents = "";
  if (!ensureStorageReady())
    return contents;

  Serial.printf("Reading file: %s\n", path);
  File file = LittleFS.open(path);
  if (!file || file.isDirectory()) {
    Serial.println("Failed to open file for reading");
    if (file)
      file.close();
    return contents;
  }

  while (file.available()) {
    contents += (char)file.read();
  }
  file.close();
  return contents;
}

std::vector<String> listFilesWithExtension(const char *dirPath,
                                           const char *extension) {
  std::vector<String> fileList;
  if (!ensureStorageReady())
    return fileList;

  File root = LittleFS.open(dirPath);
  if (!root) {
    Serial.println("Failed to open directory");
    return fileList;
  }

  if (!root.isDirectory()) {
    Serial.println("Not a directory");
    root.close();
    return fileList;
  }

  String extStr(extension);
  extStr.toLowerCase();

  File file = root.openNextFile();
  while (file) {
    if (!file.isDirectory()) {
      String fileName = file.name();
      String lowerName = fileName;
      lowerName.toLowerCase();
      // Ensure file ends with our extension
      if (lowerName.endsWith(extStr)) {
        // Strip the dir prefix if it's there
        int lastSlash = fileName.lastIndexOf('/');
        if (lastSlash >= 0) {
          fileList.push_back(fileName.substring(lastSlash + 1));
        } else {
          fileList.push_back(fileName);
        }
      }
    }
    file = root.openNextFile();
  }
  root.close();
  return fileList;
}

std::vector<FileItem> listDirectoryContents(const char *dirPath) {
  std::vector<FileItem> fileList;
  if (!ensureStorageReady())
    return fileList;

  File root = LittleFS.open(dirPath);
  if (!root) {
    Serial.println("Failed to open directory");
    return fileList;
  }

  if (!root.isDirectory()) {
    Serial.println("Not a directory");
    root.close();
    return fileList;
  }

  File file = root.openNextFile();
  while (file) {
    FileItem item;
    String fileName = file.name();

    int lastSlash = fileName.lastIndexOf('/');
    if (lastSlash >= 0) {
      item.name = fileName.substring(lastSlash + 1);
    } else {
      item.name = fileName;
    }

    item.isDirectory = file.isDirectory();
    item.size = file.size();

    fileList.push_back(item);
    file = root.openNextFile();
  }
  root.close();
  return fileList;
}
