#include "TouchUI.h"
#include "PinConfig.h"
#include <SPI.h>
#include <XPT2046_Touchscreen.h>

SPIClass touchSpi(HSPI);
XPT2046_Touchscreen ts(TOUCH_CS_PIN,
                       TOUCH_IRQ_PIN != 255 ? TOUCH_IRQ_PIN : 255);

void setupTouch() {
  touchSpi.begin(TOUCH_SCLK_PIN, TOUCH_MISO_PIN, TOUCH_MOSI_PIN, TOUCH_CS_PIN);
  ts.begin(touchSpi);
  ts.setRotation(1); // Should match TFT rotation
}

TouchDirection readTouchDirection() {
  if (ts.touched()) {
    TS_Point p = ts.getPoint();

    // Standard unswapped mapping, often ILI9341 needs both axes inverted.
    int x = map(p.x, 300, 3800, 320, 0);
    int y = map(p.y, 300, 3800, 240, 0);

    Serial.print("Touch => RAW: X=");
    Serial.print(p.x);
    Serial.print(" Y=");
    Serial.print(p.y);
    Serial.print(" | MAP: X=");
    Serial.print(x);
    Serial.print(" Y=");
    Serial.println(y);

    // If touching the Right Side (where the D-Pad is visually drawn)
    if (x > 200) {
      if (y < 80)
        return TOUCH_UP;
      if (y > 150)
        return TOUCH_DOWN;
      return TOUCH_ENTER; // Between 80 and 150
    }

    // For the rest of the screen, allow intuitive Top/Bottom/Center taps
    if (y < 80)
      return TOUCH_UP;
    if (y > 160)
      return TOUCH_DOWN;
    if (x < 100)
      return TOUCH_LEFT;

    return TOUCH_ENTER; // Catch-all for middle
  }
  return TOUCH_NONE;
}
