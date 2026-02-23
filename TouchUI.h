#ifndef TOUCH_UI_H
#define TOUCH_UI_H

#include <Arduino.h>

enum TouchDirection {
  TOUCH_NONE,
  TOUCH_UP,
  TOUCH_DOWN,
  TOUCH_LEFT,
  TOUCH_RIGHT,
  TOUCH_ENTER
};

void setupTouch();
TouchDirection readTouchDirection();

#endif // TOUCH_UI_H
