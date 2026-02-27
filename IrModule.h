#ifndef IR_MODULE_H
#define IR_MODULE_H

#include "TouchUI.h"
#include <Arduino.h>

void setupIrModule();
bool runIrModule(TouchDirection dir);
void irSendTestSignal();

#endif // IR_MODULE_H
