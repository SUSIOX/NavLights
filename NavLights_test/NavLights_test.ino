/*
 * NavLights_test.ino - hardware test: 4x TM1814 outputs only, no inputs/model.
 * Same pin assignment as NavLights_v2, loops the self-test (INIT) sequence
 * forever so every chain can be checked visually.
 */

#include "outputs.h"
#include "config.h"

Tm1814Out<3, N_OUT0> out0;   // D3 - Posi - L
Tm1814Out<4, N_OUT1> out1;   // D4 - Posi - R
Tm1814Out<9, N_OUT2> out2;   // D9 - Tail - beacon
Tm1814Out<7, N_OUT3> out3;   // D7 - Down - beacon

Output* outputs[NUM_CHIPS];

#define SELFTEST_FLASHES    3
#define SELFTEST_PERIOD_MS  800

static void selfTestColor(uint8_t r, uint8_t g, uint8_t b);

static void selfTest()
{
    for (uint8_t i = 0; i < NUM_CHIPS; i++) {
        fillOut(i, 0, 0, 255, 0);
        for (unsigned long e = millis()+250; millis()<e;) refreshAll();
    }
    for (uint8_t i = 0; i < NUM_CHIPS; i++) outputs[i]->clear();

    selfTestColor(0, 0, 255);
    selfTestColor(0, 255, 0);
    selfTestColor(255, 0, 0);
    unsigned long end = millis() + 1500;
    while (millis() < end) {
        uint8_t on = timedSlot(millis(), SELFTEST_FLASHES, SELFTEST_PERIOD_MS, 60, 140);
        for (uint8_t i = 0; i < NUM_CHIPS; i++)
            fillOut(i, on*255, on*255, on*255, on*255);
        refreshAll();
    }
    for (uint8_t i = 0; i < NUM_CHIPS; i++) outputs[i]->clear();
}

static void refreshAll()
{
    for (uint8_t i = 0; i < NUM_CHIPS; i++) outputs[i]->refresh();
}

// apply per-output channel remap (wiring), then fill
static void fillOut(uint8_t c, uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
    uint8_t v[4] = {r, g, b, w};
    uint8_t o[4];
    for (uint8_t i = 0; i < 4; i++)
        o[i] = v[pgm_read_byte(&OUT_CHMAP[c][i])];
    outputs[c]->fill(o[0], o[1], o[2], o[3]);
}

static void selfTestColor(uint8_t r, uint8_t g, uint8_t b)
{
    for (uint8_t i = 0; i < 3; i++) {
        for (uint8_t k = 0; k < NUM_CHIPS; k++) fillOut(k, r, g, b, 0);
        unsigned long end = millis() + 150;
        while (millis() < end) refreshAll();
        for (uint8_t k = 0; k < NUM_CHIPS; k++) outputs[k]->clear();
        end = millis() + 150;
        while (millis() < end) refreshAll();
    }
}

void setup()
{
    outputs[0] = &out0;
    outputs[1] = &out1;
    outputs[2] = &out2;
    outputs[3] = &out3;

    for (uint8_t i = 0; i < NUM_CHIPS; i++) outputs[i]->begin(CURRENT_MA);
}

void loop()
{
    selfTest();
}
