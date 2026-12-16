/*
 * engine.h - pure layer/chip evaluation logic, no hardware dependencies.
 * Mirror of ../engine.js; config.h provides the generated PROGMEM tables.
 *
 * Each physical chip has 3 layers (Main RGB, White W, Virtual White RGBW).
 * Each layer is active when at least one of its assigned switches (A/B) is ON.
 * Layers on the same chip combine via per-channel max (union).
 */
#pragma once
#include <Arduino.h>
#include <avr/pgmspace.h>

#define SW_A_BIT 0x01   // switch A: Position lights
#define SW_B_BIT 0x02   // switch B: Strobe / Beacon lights

// layer modes
enum : uint8_t { LM_OFF, LM_SOLID, LM_STROBE, LM_FADE };

struct LayerCfg {
    uint8_t  switches;  // bitmask: SW_A_BIT | SW_B_BIT
    uint8_t  mode;      // LM_*
    uint8_t  r, g, b, w;// channel intensities 0..255
    uint8_t  flashes;   // flashes per period (LM_STROBE)
    uint16_t period;    // cycle ms (LM_STROBE) or half-cycle ms (LM_FADE)
    uint16_t on;        // flash ON ms (LM_STROBE)
    uint16_t gap;       // flash BREAK ms (LM_STROBE)
    uint8_t  phase;     // 0..255 (strobe: 128 = half period; fade: 255 = inverted)
};

// timed slot: inside `period`, first `count` slots of (on + gap) flash
static inline uint8_t timedSlot(uint32_t t, uint8_t count, uint16_t period,
                                uint16_t on, uint16_t gap)
{
    if (!period || !count) return 0;
    uint16_t slot_len = on + gap;
    if (!slot_len) return 0;
    uint16_t tt = t % period;
    uint8_t slot = tt / slot_len;
    return slot < count && (tt % slot_len) < on;
}

// fade (breathing): 0..255..0 triangle over 2*period, phase 0..255
static inline uint8_t fadeLevel(uint32_t t, uint16_t period, uint8_t phase)
{
    if (!period) return 0;
    uint16_t ph = (((t * 256UL) / period) + phase) & 0x1FF;
    return ph < 256 ? (uint8_t)ph : (uint8_t)(511 - ph);
}

static inline uint8_t layerLevel(const LayerCfg& l, uint32_t t)
{
    switch (l.mode) {
        case LM_SOLID:  return 255;
        case LM_STROBE: {
            uint16_t offset = ((uint32_t)l.phase * l.period) >> 8;
            return timedSlot(t + offset, l.flashes, l.period, l.on, l.gap) ? 255 : 0;
        }
        case LM_FADE:   return fadeLevel(t, l.period, l.phase);
        case LM_OFF:
        default:        return 0;
    }
}

// v * x / 255 without a divide (RV32EC has no hardware divider); exact at x = 0 and 255
static inline uint8_t scale8(uint8_t v, uint8_t x)
{
    return (uint8_t)(((uint16_t)v * x + v) >> 8);
}

// resolve all 3 layers (stored in PROGMEM) for one physical chip into v[4] (R,G,B,W)
static inline void resolve_chip(const LayerCfg layers_p[3], uint8_t swMask,
                                uint32_t t, uint8_t v[4])
{
    v[0] = v[1] = v[2] = v[3] = 0;
    for (uint8_t i = 0; i < 3; i++) {
        LayerCfg l;
        memcpy_P(&l, &layers_p[i], sizeof(LayerCfg));
        if (!(l.switches & swMask)) continue;
        uint8_t x = layerLevel(l, t);
        if (!x) continue;
        uint8_t r = scale8(l.r, x);
        uint8_t g = scale8(l.g, x);
        uint8_t b = scale8(l.b, x);
        uint8_t w = scale8(l.w, x);
        if (r > v[0]) v[0] = r;
        if (g > v[1]) v[1] = g;
        if (b > v[2]) v[2] = b;
        if (w > v[3]) v[3] = w;
    }
}
