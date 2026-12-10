/*
 * TM1814.h - minimal bit-bang driver for TM1814 RGBW constant-current LED driver
 *
 * Protocol (verified against WLED driver + bench test):
 *   - inverted data line: idle HIGH, bit pulses go LOW
 *   - bit timing: T0H ~360ns, T1H ~720ns, period ~1.25us, reset/latch ~250-300us
 *   - frame: 8-byte current prefix [C1..C4, ~C1..~C4] (W,R,G,B order),
 *            then 4 bytes per chip in W,R,G,B order (chips are daisy-chained,
 *            each grabs the first 4 bytes of pixel data and passes the rest on)
 *   - current code 0..63 = 6.5..38 mA per channel (0.5 mA steps), max = 63
 *   - NO internal latch/PWM: frames must be resent continuously (~kHz) or
 *     the outputs go dark (WLED marks the type as must-refresh)
 *
 * PIN is a template parameter so the compiler folds port/bit lookup into
 * fast port writes - required for the tight bit timing on AVR.
 *
 * Usage:
 *   TM1814<9, 7> strip;           // pin 9, 7 chips
 *   strip.begin(38);              // 38 mA/channel (max, default)
 *   strip.setPixel(i, r,g,b,w);   // set chip i color
 *   strip.refresh();              // call continuously (~every <1ms)
 */

#pragma once
#include <Arduino.h>

template<uint8_t PIN, uint8_t NUM_PIXELS = 1>
class TM1814 {
public:
    void begin(float mA = 38.0f) {
        int code = (int)((mA - 6.5f) / 0.5f + 0.5f);
        _current = (uint8_t)constrain(code, 0, 63);
        volatile uint8_t* port = portOutputRegister(digitalPinToPort(PIN));
        uint8_t mask = digitalPinToBitMask(PIN);
        pinMode(PIN, OUTPUT);
        *port |= mask;                      // inverted idle = HIGH
        for (uint8_t i = 0; i < 4; i++) {
            _prefix[i]     = _current;      // C1..C4 = W,R,G,B
            _prefix[i + 4] = ~_current;     // complements
        }
        delayMicroseconds(300);
    }

    // pixel index 0 = chip nearest the data pin
    void setPixel(uint8_t i, uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
        if (i >= NUM_PIXELS) return;
        _px[i].w = w; _px[i].r = r; _px[i].g = g; _px[i].b = b;
    }

    void fill(uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
        for (uint8_t i = 0; i < NUM_PIXELS; i++) setPixel(i, r, g, b, w);
    }

    void clear() { fill(0, 0, 0, 0); }

    // send one frame; call continuously (~every <1ms) - chip has no latch
    void refresh() {
        volatile uint8_t* port = portOutputRegister(digitalPinToPort(PIN));
        const uint8_t mask = digitalPinToBitMask(PIN);
        const uint8_t lo = *port & ~mask;
        const uint8_t hi = *port | mask;
        uint8_t oldSREG = SREG;
        cli();
        for (uint8_t i = 0; i < 8; i++) _byte(port, mask, lo, hi, _prefix[i]);
        for (uint8_t i = 0; i < NUM_PIXELS; i++) {
            _byte(port, mask, lo, hi, _px[i].w);
            _byte(port, mask, lo, hi, _px[i].r);
            _byte(port, mask, lo, hi, _px[i].g);
            _byte(port, mask, lo, hi, _px[i].b);
        }
        SREG = oldSREG;
        delayMicroseconds(300);
    }

private:
    uint8_t _current;
    uint8_t _prefix[8];
    struct { uint8_t w, r, g, b; } _px[NUM_PIXELS];

    // inverted: idle HIGH, LOW pulse for each bit
    // T0H ~360ns, T1H ~720ns, period ~1250ns
    static inline void _bit(volatile uint8_t* port, uint8_t mask,
                            uint8_t lo, uint8_t hi, uint8_t bit) {
        if (bit) {
            *port = lo;
            asm volatile("nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop");  // T1H
            *port = hi;
            asm volatile("nop\n\tnop\n\tnop");
        } else {
            *port = lo;
            asm volatile("nop\n\tnop\n\tnop");                            // T0H
            *port = hi;
            asm volatile("nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop");
        }
    }

    static inline void _byte(volatile uint8_t* port, uint8_t mask,
                             uint8_t lo, uint8_t hi, uint8_t v) {
        for (uint8_t i = 0; i < 8; i++)
            _bit(port, mask, lo, hi, v & (0x80 >> i));
    }
};
