#ifndef WIFI_MODULE_H
#define WIFI_MODULE_H

#include "TouchUI.h"
#include <Arduino.h>

void setupWifiScanner();
void runWifiScanner(TouchDirection dir);

void setupBeaconSpam();
void runBeaconSpam(TouchDirection dir);

#endif // WIFI_MODULE_H
