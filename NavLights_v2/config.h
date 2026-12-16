/*
 * config.h - GENERATED from model.js via configurator_v2.html. Do not edit by hand.
 *
 * Tables mirror model.js: 5 MODE presets x 4 chips x 3 layers (Main, White, RGBW).
 * Wiring (pins, chips per output) lives here.
 */
#pragma once

// CONFIG_BEGIN
#define CURRENT_MA        38.0f   // constant current per channel (max 38)

// physical outputs: TM1814 chains
#define N_OUT0  2               // chips on Posi - L (D3)
#define N_OUT1  2               // chips on Posi - R (D4)
#define N_OUT2  2               // chips on Tail - beacon (D9)
#define N_OUT3  2               // chips on Down - beacon (D7)

// inputs (wiring)
#define PIN_SW_A      8         // D8  = PB4/PCINT4 (KNOB A - Position)
#define PIN_SW_B      10        // D10 = PB6/PCINT6 (KNOB B - Strobe/Beacon)
#define PIN_SW_MODE   15        // D15 = PB1/PCINT1 (Selector MODE, SCK pin)
#define PIN_MODE_BTN  16        // D16 = PB2, MODE cycle button to GND
#define BTN_INHIBIT_MS 500      // button works only without fresh MODE frames
// CONFIG_END

#define NUM_CHIPS   4
#define NUM_LAYERS  3

enum : uint8_t { PR_AIRMOBIS, PR_BOEING, PR_AIRBUS, PR_FIGHTER, PR_LANDING, NUM_PRESETS };
#define DEFAULT_PRESET PR_AIRMOBIS

// ---- presets (from MODEL.presets, stored in PROGMEM) ----
// LayerCfg: {switches, mode, r, g, b, w, flashes, period, on, gap, phase}
static const LayerCfg PRESETS[NUM_PRESETS][NUM_CHIPS][NUM_LAYERS] PROGMEM = {
    // AIRMOBIS (default)
    {
        { // Chip A: Posi - L
            {SW_A_BIT         , LM_SOLID , 255,   0,   0,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  3,   800,  60, 140,   0},
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  3,   800,  60, 140, 128},
        },
        { // Chip B: Posi - R
            {SW_A_BIT         , LM_SOLID ,   0, 255,   0,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  3,   800,  60, 140,   0},
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  3,   800,  60, 140, 128},
        },
        { // Chip C: Tail - beacon
            {SW_B_BIT         , LM_OFF   , 255,   0,   0,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  2,  1000,  40, 100,   0},
            {SW_B_BIT         , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
        { // Chip D: Down - beacon
            {SW_B_BIT         , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  2,  1000,  40, 100, 128},
            {SW_B_BIT         , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
    },
    // BOEING
    {
        { // Chip A: Posi - L
            {SW_A_BIT         , LM_SOLID , 255,   0,   0,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  1,  1500,  40, 100,   0},
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  1,  1500,  40, 100,   0},
        },
        { // Chip B: Posi - R
            {SW_A_BIT         , LM_SOLID ,   0, 255,   0,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  1,  1500,  40, 100,   0},
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  1,  1500,  40, 100,   0},
        },
        { // Chip C: Tail - beacon
            {SW_B_BIT         , LM_STROBE, 255,   0,   0,   0,  2,  1200,  40, 100,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  2,  1200,  40, 100,   0},
            {SW_B_BIT         , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
        { // Chip D: Down - beacon
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  1,  1500,  40, 100,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  1,  1500,  40, 100,   0},
            {SW_B_BIT         , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
    },
    // AIRBUS
    {
        { // Chip A: Posi - L
            {SW_A_BIT         , LM_SOLID , 255,   0,   0,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  2,  1500,  40, 100,   0},
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  2,  1500,  40, 100,   0},
        },
        { // Chip B: Posi - R
            {SW_A_BIT         , LM_SOLID ,   0, 255,   0,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  2,  1500,  40, 100,   0},
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  2,  1500,  40, 100,   0},
        },
        { // Chip C: Tail - beacon
            {SW_B_BIT         , LM_STROBE, 255,   0,   0,   0,  2,  1500,  40, 100,   0},
            {SW_B_BIT         , LM_OFF   ,   0,   0,   0, 255,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
        { // Chip D: Down - beacon
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  2,  1500,  40, 100, 128},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  2,  1500,  40, 100, 128},
            {SW_B_BIT         , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
    },
    // FIGHTER
    {
        { // Chip A: Posi - L
            {SW_A_BIT         , LM_SOLID , 255,   0,   0,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  5,   750,  30,  60, 128},
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  5,   750,  30,  60, 128},
        },
        { // Chip B: Posi - R
            {SW_A_BIT         , LM_SOLID ,   0, 255,   0,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  5,   750,  30,  60,   0},
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  5,   750,  30,  60,   0},
        },
        { // Chip C: Tail - beacon
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  3,   925,  30,  60, 128},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  3,   925,  30,  60, 128},
            {SW_B_BIT         , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
        { // Chip D: Down - beacon
            {SW_B_BIT         , LM_STROBE, 255, 255, 255,   0,  3,   925,  60,  60,   0},
            {SW_B_BIT         , LM_STROBE,   0,   0,   0, 255,  3,   925,  60,  60,   0},
            {SW_B_BIT         , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
    },
    // LANDING
    {
        { // Chip A: Posi - L
            {SW_A_BIT         , LM_FADE  , 255,   0,   0,   0,  0,  3000,   0,   0,   0},
            {SW_A_BIT         , LM_SOLID ,   0,   0,   0, 255,  0,     0,   0,   0,   0},
            {0                , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
        { // Chip B: Posi - R
            {SW_A_BIT         , LM_FADE  ,   0, 255,   0,   0,  0,  3000,   0,   0, 255},
            {SW_A_BIT         , LM_SOLID ,   0,   0,   0, 255,  0,     0,   0,   0,   0},
            {0                , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
        { // Chip C: Tail - beacon
            {SW_B_BIT         , LM_SOLID , 255, 255, 255,   0,  0,     0,   0,   0,   0},
            {SW_B_BIT         , LM_SOLID ,   0,   0,   0, 255,  0,     0,   0,   0,   0},
            {0                , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
        { // Chip D: Down - beacon
            {SW_A_BIT|SW_B_BIT, LM_SOLID , 255, 255, 255,   0,  0,     0,   0,   0,   0},
            {SW_A_BIT|SW_B_BIT, LM_SOLID ,   0,   0,   0, 255,  0,     0,   0,   0,   0},
            {0                , LM_OFF   , 255, 255, 255,   0,  0,     0,   0,   0,   0},
        },
    },
};

// ---- channel remap per output (wiring) ----
// OUT_CHMAP[c][i] = which logical channel {R=0,G=1,B=2,W=3} feeds output channel i
// in R,G,B,W order. Identity = {0,1,2,3}.
static const uint8_t OUT_CHMAP[NUM_CHIPS][4] PROGMEM = {
    {0, 1, 2, 3},
    {0, 1, 2, 3},
    {2, 1, 0, 3},
    {0, 1, 2, 3},
};

// ---- input band decoding ----
#define THR_A_US  1500
#define THR_B_US  1500

// MODE bands (top-down first match): <1200 AIRMOBIS, <1400 BOEING, <1600 AIRBUS, <1800 FIGHTER, else LANDING
static const uint16_t MODE_BAND_MAX[NUM_PRESETS] = {1200, 1400, 1600, 1800, 0xFFFF};

static inline uint8_t modeBand(uint16_t us)
{
    for (uint8_t i = 0; i < NUM_PRESETS; i++)
        if (us < MODE_BAND_MAX[i]) return i;
    return NUM_PRESETS - 1;
}
