/*
 * NavLights_PM.ino - nav lights for Pro Micro (ATmega32U4) + TM1814 strips
 *
 * Inputs: 4 servo-style PWM channels (1000-2000us); >threshold = ON, < = OFF
 *   A = D8  (PB4/PCINT4)   B = D10 (PB6/PCINT6)
 *   C = D11 (PB7/PCINT7)   D = D16 (PB2/PCINT2)
 *   Priority: C > D > B > A (first active program wins)
 *
 * Outputs: 4 independent TM1814 chains, each pin its own function:
 *   NAV_L   -> D5   (left nav chips)
 *   NAV_R   -> D4   (right nav chips)
 *   BEACON1 -> D9
 *   BEACON2 -> D6
 *
 * Each (program, output) pair has its own sequence: mode OFF/SOLID/STROBE/
 * BREATHE + flashes + period + color (R,G,B,W channels). Configure in the
 * CONFIG block or generate it with configurator.html.
 *
 * TM1814 chips have no latch -> refresh() is sent continuously.
 */

#include <TM1814.h>

// ---- output modes ----
enum : uint8_t { OM_OFF, OM_SOLID, OM_STROBE, OM_BREATHE, OM_TRANSPARENT };
struct OutCfg {
    uint8_t  mode;      // OM_*
    uint8_t  flashes;   // strobe flashes per period
    uint16_t period;    // strobe/breathe period ms
    uint16_t on;        // strobe flash ON time ms
    uint16_t gap;       // strobe flash OFF gap ms
    uint8_t  inv;       // invert phase (shift by period/2) for alternating outputs
    uint8_t  r, g, b, w;// output color channels
};

// ---- config (generated values can be pasted over this block) ----
// CONFIG_BEGIN
#define CURRENT_MA        38.0f   // constant current per channel (max 38)
#define N_BEACON1         1       // TM1814 chips on beacon1 pin (D9)
#define N_BEACON2         1       // TM1814 chips on beacon2 pin (D6)
#define N_NAV_L           1       // TM1814 chips on nav left pin (D5)
#define N_NAV_R           1       // TM1814 chips on nav right pin (D4)
#define PWM_THRESHOLD_US  1500    // servo pulse ON threshold

// per-program output table: {mode, flashes, period, on, gap, inv, r,g,b,w}
// order: NAV_L, NAV_R, BEACON1, BEACON2
static const OutCfg PROG_A[4] = {               // A: position lights
    {OM_SOLID, 0, 0,    0,0,  0,  255,0,0,0},
    {OM_SOLID, 0, 0,    0,0,  0,  0,255,0,0},
    {OM_TRANSPARENT, 0, 0,    0,0,  0,  0,0,0,0},
    {OM_TRANSPARENT, 0, 0,    0,0,  0,  0,0,0,0},
};
static const OutCfg PROG_B[4] = {               // B: anticollision double-flash 60/min, beacons alternate (inv)
    {OM_TRANSPARENT, 0, 0,    0,0,    0,  0,0,0,0},
    {OM_TRANSPARENT, 0, 0,    0,0,    0,  0,0,0,0},
    {OM_STROBE, 2, 1200, 40,100, 0,  255,0,0,255},
    {OM_STROBE, 1, 1500, 40,100, 0,  255,255,255,255},
};
static const OutCfg PROG_C[4] = {               // C: flight - white strobes + red beacon
    {OM_STROBE, 1, 1500, 40,100, 0,  255,255,255,255},
    {OM_STROBE, 1, 1500, 40,100, 0,  255,255,255,255},
    {OM_STROBE, 2, 1200, 40,100, 0,  255,0,0,255},
    {OM_STROBE, 1, 1500, 40,100, 0,  255,255,255,255},
};
static const OutCfg PROG_D[4] = {               // D: landing breathe + white
    {OM_BREATHE, 0, 3000, 0,0,  0,  255,0,0,0},
    {OM_BREATHE, 0, 3000, 0,0,  1,  0,255,0,0},
    {OM_SOLID,   0, 0,    0,0,  0,  255,255,255,255},
    {OM_SOLID,   0, 0,    0,0,  0,  255,255,255,255},
};
// CONFIG_END

// nav outputs keep their own color between combo strobes instead of black
#define COMBO_KEEP_NAV   1
static const uint8_t COMBO_NAV_L[4] = {255,0,0,0};
static const uint8_t COMBO_NAV_R[4] = {0,255,0,0};

// self-test white strobe cadence
#define SELFTEST_FLASHES    3
#define SELFTEST_PERIOD_MS  800

#define PIN_A         8         // D8  = PCINT4
#define PIN_B         10        // D10 = PCINT6
#define PIN_C         11        // D11 = PCINT7
#define PIN_D         16        // D16 = PCINT2 (MOSI pin)

TM1814<9, N_BEACON1> beacon1;   // D9
TM1814<6, N_BEACON2> beacon2;   // D6
TM1814<5, N_NAV_L>   navL;      // D5
TM1814<4, N_NAV_R>   navR;      // D4

// ---- PWM capture (pin-change interrupts on D8/D10/D11/D16) ----
volatile uint16_t usA = 0, usB = 0, usC = 0, usD = 0;
volatile uint32_t tA = 0, tB = 0, tC = 0, tD = 0;

static inline void capture(uint8_t pinBit, volatile uint32_t& start, volatile uint16_t& us)
{
    if (PINB & pinBit) start = micros();
    else {
        uint32_t w = micros() - start;
        if (w >= 500 && w <= 2500) us = (uint16_t)w;
    }
}

ISR(PCINT0_vect)
{
    capture(_BV(PB4), tA, usA);   // D8  = A
    capture(_BV(PB6), tB, usB);   // D10 = B
    capture(_BV(PB7), tC, usC);   // D11 = C
    capture(_BV(PB2), tD, usD);   // D16 = D
}

static bool chOn(uint16_t us) { return us > PWM_THRESHOLD_US; }

// strobe cadence: o.on ms on, o.gap ms off per flash
static uint8_t strobeSlot(uint32_t t, uint8_t flashes, uint16_t period,
                          uint16_t on, uint16_t gap)
{
    uint16_t tt = t % period;
    const uint16_t slot_len = on + gap;
    uint8_t slot = tt / slot_len;
    return slot < flashes && (tt % slot_len) < on;
}

// breathing: 0..255..0 triangle over 2*period
static uint8_t breathe(uint16_t period, uint8_t inv)
{
    uint32_t t = millis() + (inv ? period : 0);   // inv = shift by half triangle
    uint16_t ph = (t * 256 / period) & 0x1FF;
    return ph < 256 ? (uint8_t)ph : (uint8_t)(511 - ph);
}

static uint8_t scale8(uint8_t v, uint8_t x) { return ((uint16_t)v * x) / 255; }

static uint8_t outLevel(const OutCfg& o)
{
    switch (o.mode) {
        case OM_SOLID:   return 255;
        case OM_STROBE:  return strobeSlot(millis() + (o.inv ? o.period/2 : 0),
                                          o.flashes, o.period, o.on, o.gap) ? 255 : 0;
        case OM_BREATHE: return breathe(o.period, o.inv);
        default:         return 0;
    }
}

// apply winning row IDX to strip S; combo mode: nav outputs keep BASE color
// between strobes while program C is active
#define APPLY_SEL(S, IDX, COMBO, BASE) do { \
    const OutCfg* _o = win[IDX]; \
    if (!_o) (S).clear(); \
    else { \
        uint8_t _x = outLevel(*_o); \
        if ((COMBO) && (IDX) < 2 && !_x) \
            (S).fill((BASE)[0], (BASE)[1], (BASE)[2], (BASE)[3]); \
        else \
            (S).fill(scale8(_o->r, _x), scale8(_o->g, _x), \
                     scale8(_o->b, _x), scale8(_o->w, _x)); \
    } \
} while (0)

// send one frame on every output; TM1814 has no latch -> call constantly
static void refreshAll()
{
    beacon1.refresh();
    beacon2.refresh();
    navL.refresh();
    navR.refresh();
}

static void selfTestColor(uint8_t r, uint8_t g, uint8_t b);
static void selfTest();

void setup()
{
    pinMode(PIN_A, INPUT);
    pinMode(PIN_B, INPUT);
    pinMode(PIN_C, INPUT);
    pinMode(PIN_D, INPUT);
    PCICR  |= _BV(PCIE0);
    PCMSK0 |= _BV(PCINT4) | _BV(PCINT6) | _BV(PCINT7) | _BV(PCINT2);
    sei();

    beacon1.begin(CURRENT_MA);
    beacon2.begin(CURRENT_MA);
    navL.begin(CURRENT_MA);
    navR.begin(CURRENT_MA);

    selfTest();
}

void loop()
{
    bool a = chOn(usA);
    bool b = chOn(usB);
    bool c = chOn(usC);
    bool d = chOn(usD);

    // active programs in priority order; TRANSPARENT rows fall through to next
    const OutCfg* progs[4];
    uint8_t n = 0;
    if (c) progs[n++] = PROG_C;
    if (d) progs[n++] = PROG_D;
    if (b) progs[n++] = PROG_B;
    if (a) progs[n++] = PROG_A;

    const OutCfg* win[4];
    for (uint8_t i = 0; i < 4; i++) {
        win[i] = nullptr;
        for (uint8_t j = 0; j < n; j++)
            if (progs[j][i].mode != OM_TRANSPARENT) { win[i] = &progs[j][i]; break; }
    }

    bool cActive = c && COMBO_KEEP_NAV;
    APPLY_SEL(navL,    0, cActive, COMBO_NAV_L);
    APPLY_SEL(navR,    1, cActive, COMBO_NAV_R);
    APPLY_SEL(beacon1, 2, false,   COMBO_NAV_L);
    APPLY_SEL(beacon2, 3, false,   COMBO_NAV_R);

    refreshAll();
}

// self-test: progressive light-up, 3x blue, 3x green, 3x red, white strobe 1.5 s
static void selfTest()
{
    // sweep: each output lights blue one after another (250 ms steps)
    navL.fill(0,0,255,0);
    for (unsigned long e = millis()+250; millis()<e;) refreshAll();
    navR.fill(0,0,255,0);
    for (unsigned long e = millis()+250; millis()<e;) refreshAll();
    beacon1.fill(0,0,255,0);
    for (unsigned long e = millis()+250; millis()<e;) refreshAll();
    beacon2.fill(0,0,255,0);
    for (unsigned long e = millis()+250; millis()<e;) refreshAll();
    beacon1.clear(); beacon2.clear(); navL.clear(); navR.clear();

    selfTestColor(0, 0, 255);
    selfTestColor(0, 255, 0);
    selfTestColor(255, 0, 0);
    unsigned long end = millis() + 1500;
    while (millis() < end) {
        uint8_t on = comboPhase();
        beacon1.fill(on*255, on*255, on*255, on*255);
        beacon2.fill(on*255, on*255, on*255, on*255);
        navL.fill(on*255, on*255, on*255, on*255);
        navR.fill(on*255, on*255, on*255, on*255);
        refreshAll();
    }
    beacon1.clear(); beacon2.clear(); navL.clear(); navR.clear();
}

static uint8_t comboPhase()
{
    return strobeSlot(millis(), SELFTEST_FLASHES, SELFTEST_PERIOD_MS, 60, 140);
}

static void selfTestColor(uint8_t r, uint8_t g, uint8_t b)
{
    for (uint8_t i = 0; i < 3; i++) {
        beacon1.fill(r, g, b, 0); beacon2.fill(r, g, b, 0);
        navL.fill(r, g, b, 0);    navR.fill(r, g, b, 0);
        unsigned long end = millis() + 150;
        while (millis() < end) refreshAll();
        beacon1.clear(); beacon2.clear(); navL.clear(); navR.clear();
        end = millis() + 150;
        while (millis() < end) refreshAll();
    }
}
