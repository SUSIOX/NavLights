/*
 * v1772.h - fixed V1772 (CH32V003F4P6) wiring and behaviour. Not generated.
 * Model data (presets, chains, colour order) comes from config.h.
 */
#pragma once
#include "config.h"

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

// Button cycles: presets 0..NUM_PRESETS-1 -> TEST -> OFF -> preset 0 ...
// TEST mode loops the power-up self-test sequence (see selfTestFrame)
enum : uint8_t { MODE_TEST = NUM_PRESETS, MODE_OFF, NUM_MODES };
