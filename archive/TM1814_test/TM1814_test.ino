/*
 * TM1814_test.ino - bench test using the TM1814 driver library
 * 1x TM1814 RGBW chip on Pro Micro D9, 38 mA/channel (max).
 * Cycles R, G, B, W, FULL WHITE, off every 800 ms.
 */

#include <TM1814.h>

TM1814<9> strip;          // D9

void setup()
{
    strip.begin(38.0f);   // 38 mA/channel (max)
}

static void hold(uint8_t r, uint8_t g, uint8_t b, uint8_t w, uint16_t ms)
{
    strip.setColor(r, g, b, w);
    unsigned long end = millis() + ms;
    while (millis() < end) strip.refresh();   // TM1814 needs continuous refresh
}

void loop()
{
    hold(255, 0, 0, 0,       800);   // red
    hold(0, 255, 0, 0,       800);   // green
    hold(0, 0, 255, 0,       800);   // blue
    hold(0, 0, 0, 255,       800);   // white channel
    hold(255, 255, 255, 255, 800);   // full white: RGB + W
    hold(0, 0, 0, 0,         800);   // off
}
