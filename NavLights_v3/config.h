/*
 * config.h - GENERATED from model.js via configurator_v2.html (target WCH CH32V003). Do not edit by hand.
 *
 * Tables mirror model.js: 5 MODE presets x 4 chips x 3 layers (Main, White, RGBW).
 * Chains per output and colour order live here; fixed V1772 wiring is in v1772.h.
 */
#pragma once

// CONFIG_BEGIN
#define CURRENT_MA        38.0f   // constant current per channel (max 38)

// physical outputs: TM1814 chains
#define N_OUT0  2               // chips on Posi - L (PC1)
#define N_OUT1  2               // chips on Posi - R (PC2)
#define N_OUT2  2               // chips on Tail - beacon (PC3)
#define N_OUT3  2               // chips on Down - beacon (PC4)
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
