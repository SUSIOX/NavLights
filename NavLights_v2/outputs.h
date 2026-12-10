/*
 * outputs.h - hardware output abstraction.
 * Engine-facing interface is Output; Tm1814Out adapts the TM1814 driver.
 */
#pragma once
#include <Arduino.h>
#include <TM1814.h>
#include "engine.h"

struct Output {
    virtual void begin(float currentMa) = 0;
    virtual void fill(uint8_t r, uint8_t g, uint8_t b, uint8_t w) = 0;
    virtual void clear() = 0;
    virtual void refresh() = 0;
};

template<int PIN, int N>
struct Tm1814Out : Output {
    TM1814<PIN, N> strip;
    void begin(float currentMa) override            { strip.begin(currentMa); }
    void fill(uint8_t r, uint8_t g, uint8_t b, uint8_t w) override { strip.fill(r, g, b, w); }
    void clear() override                           { strip.clear(); }
    void refresh() override                         { strip.refresh(); }
};
