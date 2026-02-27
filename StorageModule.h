#ifndef STORAGE_MODULE_H
#define STORAGE_MODULE_H

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <vector>

struct FileItem {
  String name;
  bool isDirectory;
  size_t size;
};

void setupStorage();
bool ensureStorageReady();
bool createDirIfNotExists(const char *path);
bool writeStringToFile(const char *path, const String &data);
bool appendStringToFile(const char *path, const String &data);
String readFileAsString(const char *path);
std::vector<String> listFilesWithExtension(const char *dirPath,
                                           const char *extension);
std::vector<FileItem> listDirectoryContents(const char *dirPath);

extern bool isStorageReady;

#endif // STORAGE_MODULE_H
