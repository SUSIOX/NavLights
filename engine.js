/*
 * engine.js - pure layer/chip evaluation logic, mirror of NavLights_v2/engine.h.
 * Shared by configurator_v2.html (simulator) and Node tests.
 * No DOM, no hardware - semantics match the C side bit-for-bit.
 */
"use strict";

const CH_ORDER = ["r", "g", "b", "w"];

function scale8(v, x) {
  return Math.floor(((v & 0xFF) * (x & 0xFF)) / 255);
}

// returns 0..255 intensity of a layer at time t (ms)
// phase is 0..255:
//   strobe: offset = floor((phase * period) / 256) -> 128 = exact half period
//   fade:   0..255..0 triangle over 2*period, shifted by phase -> 255 = inverted
function layerLevel(layer, t) {
  switch (layer.mode) {
    case "solid":
      return 255;
    case "strobe": {
      const period = layer.period_ms || 0;
      const slotLen = (layer.on_ms || 0) + (layer.gap_ms || 0);
      if (!period || !slotLen || !layer.flashes) return 0;
      const offset = Math.floor(((layer.phase || 0) * period) / 256);
      const tt = (((t + offset) % period) + period) % period;
      const slot = Math.floor(tt / slotLen);
      return (slot < layer.flashes && (tt % slotLen) < layer.on_ms) ? 255 : 0;
    }
    case "fade": {
      const period = layer.period_ms || 0;
      if (!period) return 0;
      const ph = (Math.floor((t * 256) / period) + (layer.phase || 0)) & 0x1FF;
      return ph < 256 ? ph : 511 - ph;
    }
    case "off":
    default:
      return 0;
  }
}

function layerActive(layer, swA, swB) {
  return (layer.swA && !!swA) || (layer.swB && !!swB);
}

function evalLayer(layer, swA, swB, t) {
  if (!layerActive(layer, swA, swB)) return { r: 0, g: 0, b: 0, w: 0 };
  const x = layerLevel(layer, t);
  if (!x) return { r: 0, g: 0, b: 0, w: 0 };
  return {
    r: scale8(layer.r || 0, x),
    g: scale8(layer.g || 0, x),
    b: scale8(layer.b || 0, x),
    w: scale8(layer.w || 0, x),
  };
}

// combine 3 layers of one chip using per-channel max (union)
function resolveChip(layers, swA, swB, t) {
  const out = { r: 0, g: 0, b: 0, w: 0 };
  for (const layer of layers) {
    const v = evalLayer(layer, swA, swB, t);
    for (const k of CH_ORDER) {
      if (v[k] > out[k]) out[k] = v[k];
    }
  }
  return out;
}

// resolve all 4 chips for current { swA, swB, mode } at time t (ms)
function resolveAll(states, t, model) {
  const modeKey = states.mode || model.defaultMode;
  const preset = model.presets[modeKey] || model.presets[model.defaultMode];
  const res = {};
  for (const chip of model.chips) {
    const layers = (preset && preset[chip.id]) || [];
    res[chip.id] = resolveChip(layers, states.swA, states.swB, t);
  }
  return res;
}

function bandState(input, us) {
  for (const b of input.bands) {
    if (b.min_us != null && us < b.min_us) continue;
    if (b.max_us != null && us >= b.max_us) continue;
    return b.state;
  }
  return null;
}

const ENGINE = {
  CH_ORDER,
  scale8,
  layerLevel,
  layerActive,
  evalLayer,
  resolveChip,
  resolveAll,
  bandState,
};

if (typeof module !== "undefined" && module.exports) module.exports = ENGINE;
if (typeof window !== "undefined") window.ENGINE = ENGINE;
