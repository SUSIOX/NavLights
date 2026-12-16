/*
 * NavLights_v2.ino - declarative nav lights, Pro Micro (ATmega32U4) + TM1814
 *
 * Data-driven model (see ../model.js):
 *   - 2 ON/OFF switches: KNOB A (Position lights) & KNOB B (Strobe/Beacon)
 *   - 1 Selector MODE: 5 selectable memories (AIRMOBIS default, BOEING,
 *     AIRBUS, FIGHTER, LANDING), each configuring 4 chips x 3 layers
 *     (Main RGB, White W, Virtual White RGBW).
 *
 * Inputs (wiring in config.h):
 *   SW_A     -> D8  (PB4/PCINT4)  servo PWM, >THR_A_US = ON
 *   SW_B     -> D10 (PB6/PCINT6)  servo PWM, >THR_B_US = ON
 *   SW_MODE  -> D15 (PB1/PCINT1)  servo PWM bands -> preset 0..4
 *              (Pro Micro has no D11-D13 pins; D15 = SCK is free)
 *   MODE btn -> D16 (PB2)         button to GND:
 *                                   HOLD        -> test mode: servos ignored,
 *                                                  both switches forced ON
 *                                   DOUBLE-CLICK -> next MODE preset
 *                                               (within BTN_DOUBLE_MS)
 *                                 Button only cycles presets when no fresh
 *                                 MODE PWM frames arrive (BTN_INHIBIT_MS).
 *
 * TM1814 chips have no latch -> refresh() is sent continuously.
 */

#include "engine.h"
#include "outputs.h"
#include "config.h"

// self-test white strobe cadence
#define SELFTEST_FLASHES    3
#define SELFTEST_PERIOD_MS  800

Tm1814Out<3,  N_OUT0> out0;   // D3 - Posi - L
Tm1814Out<4,  N_OUT1> out1;   // D4 - Posi - R
Tm1814Out<9,  N_OUT2> out2;   // D9 - Tail - beacon
Tm1814Out<7,  N_OUT3> out3;   // D7 - Down - beacon

Output* outputs[NUM_CHIPS];

// ---- PWM capture (pin-change interrupts) ----
volatile uint16_t usA = 0, usB = 0, usMODE = 0;
volatile uint32_t tA = 0, tB = 0, tMODE = 0;      // rise timestamps
volatile uint32_t fMODE = 0;                      // last MODE frame ms

static inline void capture(uint8_t pinBit, volatile uint32_t& start,
                           volatile uint16_t& us, volatile uint32_t* frame)
{
    if (PINB & pinBit) start = micros();
    else {
        uint32_t w = micros() - start;
        if (w >= 500 && w <= 2500) {
            us = (uint16_t)w;
            if (frame) *frame = millis();
        }
    }
}

ISR(PCINT0_vect)
{
    capture(_BV(PB4), tA,    usA,    nullptr);   // D8  = KNOB A
    capture(_BV(PB6), tB,    usB,    nullptr);   // D10 = KNOB B
    capture(_BV(PB1), tMODE, usMODE, &fMODE);    // D15 = Selector MODE
}

// ---- MODE button (D16, to GND) ----
//   hold  -> test mode: PWM inputs ignored, both switches ON (field test)
//   2x click within BTN_DOUBLE_MS -> next preset (only without fresh MODE PWM)
#define BTN_HOLD_MS     600     // press longer than this counts as hold, not click
#define BTN_DOUBLE_MS   1000    // max gap between two clicks = double-click
#define BTN_DEBOUNCE_MS 50

static uint8_t  btnPreset     = DEFAULT_PRESET;
static uint8_t  btnLevel      = HIGH;   // last debounced pin state
static uint32_t btnLastChange = 0;
static bool     btnDown       = false;  // currently pressed
static bool     btnTest       = false;  // hold -> test mode active
static uint32_t btnDownAt     = 0;
static uint32_t btnFirstClick = 0;      // release time of 1st click in burst
static uint8_t  btnClicks     = 0;
static bool     btnSelfTested = false;  // self-test already replayed this hold

static void pollModeButton(uint32_t now)
{
    uint8_t b = digitalRead(PIN_MODE_BTN);   // pull-up: pressed = LOW
    if (b == btnLevel) return;               // no change
    if (now - btnLastChange < BTN_DEBOUNCE_MS) return;
    btnLevel = b;
    btnLastChange = now;

    if (!b) {                                // press edge
        btnDown = true;
        btnDownAt = now;
        btnTest = true;                      // held -> test right away
        btnSelfTested = false;               // allow self-test replay on hold
        return;
    }

    // release edge
    btnDown = false;
    btnTest = false;
    if (now - btnDownAt >= BTN_HOLD_MS)      // was a hold, not a click
        return;

    // short press = click; two clicks within BTN_DOUBLE_MS -> next preset
    if (!btnClicks || now - btnFirstClick > BTN_DOUBLE_MS) {
        btnClicks = 0;
        btnFirstClick = now;
    }
    if (++btnClicks == 2) {
        btnPreset = (btnPreset + 1) % NUM_PRESETS;
        btnClicks = 0;
    }
}

// MODE preset: fresh MODE PWM wins, otherwise the button-selected preset
static uint8_t activePreset(uint32_t now)
{
    if (fMODE && (now - fMODE < BTN_INHIBIT_MS))
        return modeBand(usMODE);
    return btnPreset;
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

static void selfTestColor(uint8_t r, uint8_t g, uint8_t b);
static void selfTest();

void setup()
{
    outputs[0] = &out0;
    outputs[1] = &out1;
    outputs[2] = &out2;
    outputs[3] = &out3;

    pinMode(PIN_SW_A, INPUT);
    pinMode(PIN_SW_B, INPUT);
    pinMode(PIN_SW_MODE, INPUT);
    pinMode(PIN_MODE_BTN, INPUT_PULLUP);
    PCICR  |= _BV(PCIE0);
    PCMSK0 |= _BV(PCINT4) | _BV(PCINT6) | _BV(PCINT1);
    sei();

    for (uint8_t i = 0; i < NUM_CHIPS; i++) outputs[i]->begin(CURRENT_MA);

    selfTest();
}

void loop()
{
    uint32_t now = millis();
    pollModeButton(now);

    // long hold -> replay self-test once, then continue with selected preset
    if (btnDown && !btnSelfTested && now - btnDownAt >= BTN_HOLD_MS) {
        btnSelfTested = true;
        selfTest();
        now = millis();
    }

    uint8_t preset = activePreset(now);

    // button held -> test mode: both switches ON, servo inputs ignored
    uint8_t swMask = btnTest ? (SW_A_BIT | SW_B_BIT) : 0;
    if (!btnTest) {
        if (usA > THR_A_US) swMask |= SW_A_BIT;
        if (usB > THR_B_US) swMask |= SW_B_BIT;
    }

    uint8_t v[4];
    for (uint8_t c = 0; c < NUM_CHIPS; c++) {
        resolve_chip(PRESETS[preset][c], swMask, now, v);
        fillOut(c, v[0], v[1], v[2], v[3]);
    }

    refreshAll();
}

// self-test: progressive light-up, 3x blue, 3x green, 3x red, white strobe 1.5 s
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
