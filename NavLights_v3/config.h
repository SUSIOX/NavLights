/*
 * Snapshot of v2 presets with CH32V003F4 wiring.
 *
* Tables mirror model.js: 5 MODE presets x 4 chips x 3 layers (Main, White, RGBW).
 * Wiring (pins, chips per output) lives here.
 */
#pragma once

// CONFIG_BEGIN
#define CURRENT_MA        38.0f   // constant current per channel (max 38)

// physical outputs: TM1814 chains
#define N_OUT0  2              // Posi - L (PC1)
#define N_OUT1  2              // Posi - R (PC2)
#define N_OUT2  2              // Tail - beacon (PC3)
#define N_OUT3  2              // Down - beacon (PC4)

// inputs (wiring)
#define PIN_SW_A        PD2     // switch A: position lights (ON/OFF GPIO)
#define PIN_SW_B        PD3     // switch B: strobe / beacon (ON/OFF GPIO)
// switches (fail-safe): HIGH = OFF, LOW or unconnected = ON (internal pull-down)
#define SW_DEBOUNCE_MS  20

#define PIN_MODE_BTN    PC0     // V1772 BOOT button: each press = next mode
#define BTN_ACTIVE_HIGH 1       // 1: pressed = HIGH (BOOT has external 10k pull-down)
                                // 0: button to GND (internal pull-up), e.g. on PD4
#define BTN_DEBOUNCE_MS 30

// mode indicator on the TM1814 lights (PD1 stays SWD only - never locked out).
// After a mode change to preset N all chains blink N times in IND colour,
// stay dark for IND_PAUSE_MS, then the preset starts. TEST/OFF start at once.
#define IND_R           0
#define IND_G           0
#define IND_B           255     // blue: no navigation-light meaning
#define IND_W           0
#define IND_ON_MS       200
#define IND_OFF_MS      250
#define IND_PAUSE_MS    600
// CONFIG_END

#define NUM_CHIPS   4
#define NUM_LAYERS  3

enum : uint8_t { PR_AIRMOBIS, PR_BOEING, PR_AIRBUS, PR_FIGHTER, PR_LANDING, NUM_PRESETS };
#define DEFAULT_PRESET PR_AIRMOBIS

// Button cycles: presets 0..NUM_PRESETS-1 -> TEST -> OFF -> preset 0 ...
enum : uint8_t { MODE_TEST = NUM_PRESETS, MODE_OFF, NUM_MODES };
// TEST mode loops the power-up self-test sequence (see selfTestFrame)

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
