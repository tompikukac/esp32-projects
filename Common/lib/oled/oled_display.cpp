#include "oled_display.h"
#include "i2c_pins.h"

OledDisplay::OledDisplay()
  : u8g2(U8G2_R0, U8X8_PIN_NONE, I2C_SCL_PIN, I2C_SDA_PIN),
    bufferText(nullptr),
    bufferX(0),
    bufferY(0)
{
}

void OledDisplay::begin() {
  u8g2.begin();
}

void OledDisplay::setFont(const uint8_t* font) {
  u8g2.setFont(font);
}

void OledDisplay::setText(const String& text, int x, int y) {
  tempBuffer = text;      // store String internally
  bufferText = tempBuffer.c_str();
  bufferX = x;
  bufferY = y;
}

void OledDisplay::show() {
  u8g2.clearBuffer();
  if (bufferText) {
    u8g2.drawStr(bufferX, bufferY, bufferText);
  }
  u8g2.sendBuffer();
}
