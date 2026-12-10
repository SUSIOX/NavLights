/*
 * model.js - single source of truth for the aircraft lighting model.
 * Pure data: hardware chips/outputs, 5 MODE memories (each 4 chips x 3 layers),
 * per-layer switch bindings (KNOB A = Position, KNOB B = Strobe/Beacon), inputs.
 * Consumed by: configurator_v2.html (UI+sim), gen of NavLights_v2/config.h.
 */
const L = (swA, swB, mode, r, g, b, w, flashes = 0, period_ms = 0, on_ms = 0, gap_ms = 0, phase = 0) => ({
  swA: !!swA,
  swB: !!swB,
  mode,
  r, g, b, w,
  flashes,
  period_ms,
  on_ms,
  gap_ms,
  phase,
});

const MODEL = {
  current_ma: 38.0,

  // 4 physical TM1814 chains; each chip has 3 independently configurable layers:
  //   main (RGB), w (dedicated W channel), rgbw (virtual white on RGB channels)
  chips: [
    {
      id: "A", name: "Posi - L", out: 0, pin: "D5", n: 1,
      layers: [
        { key: "main", label: "Posi - L",       kind: "rgb" },
        { key: "w",    label: "Posi L - White", kind: "w"   },
        { key: "rgbw", label: "Posi L - RGBW",  kind: "rgb" },
      ],
    },
    {
      id: "B", name: "Posi - R", out: 1, pin: "D4", n: 1,
      layers: [
        { key: "main", label: "Posi - R",       kind: "rgb" },
        { key: "w",    label: "Posi R - White", kind: "w"   },
        { key: "rgbw", label: "Posi R - RGBW",  kind: "rgb" },
      ],
    },
    {
      id: "C", name: "Tail - beacon", out: 2, pin: "D9", n: 1,
      layers: [
        { key: "main", label: "Tail - beacon",  kind: "rgb" },
        { key: "w",    label: "Tail - White",   kind: "w"   },
        { key: "rgbw", label: "Tail - RGBW",    kind: "rgb" },
      ],
    },
    {
      id: "D", name: "Down - beacon", out: 3, pin: "D6", n: 1,
      layers: [
        { key: "main", label: "Down - beacon",  kind: "rgb" },
        { key: "w",    label: "Down - White",   kind: "w"   },
        { key: "rgbw", label: "Down - RGBW",    kind: "rgb" },
      ],
    },
  ],

  defaultMode: "AIRMOBIS",
  modeOrder: ["AIRMOBIS", "BOEING", "AIRBUS", "FIGHTER", "LANDING"],

  // 5 selectable memories (presets), each maps chip id (A..D) -> 3 LayerCfgs
  presets: {
    AIRMOBIS: {
      A: [
        L(true,  false, "solid",  255,   0,   0,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 3,  800, 60, 140,   0),
        L(false, true,  "strobe", 255, 255, 255,   0, 3,  800, 60, 140, 128),
      ],
      B: [
        L(true,  false, "solid",    0, 255,   0,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 3,  800, 60, 140,   0),
        L(false, true,  "strobe", 255, 255, 255,   0, 3,  800, 60, 140, 128),
      ],
      C: [
        L(false, true,  "off",    255,   0,   0,   0, 2, 1000, 40, 100,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 2, 1000, 40, 100,   0),
        L(false, true,  "off",    255, 255, 255,   0, 2, 1000, 40, 100, 128),
      ],
      D: [
        L(false, true,  "off",    255, 255, 255,   0, 2, 1000, 40, 100, 128),
        L(false, true,  "strobe",   0,   0,   0, 255, 2, 1000, 40, 100, 128),
        L(false, true,  "off",    255, 255, 255,   0, 2, 1000, 40, 100, 128),
      ],
    },

    BOEING: {
      A: [
        L(true,  false, "solid",  255,   0,   0,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 1, 1500, 40, 100,   0),
        L(false, true,  "strobe", 255, 255, 255,   0, 1, 1500, 40, 100,   0),
      ],
      B: [
        L(true,  false, "solid",    0, 255,   0,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 1, 1500, 40, 100,   0),
        L(false, true,  "strobe", 255, 255, 255,   0, 1, 1500, 40, 100,   0),
      ],
      C: [
        L(false, true,  "strobe", 255,   0,   0,   0, 2, 1200, 40, 100,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 2, 1200, 40, 100,   0),
        L(false, true,  "off",    255, 255, 255,   0, 2, 1200, 40, 100, 128),
      ],
      D: [
        L(false, true,  "strobe", 255, 255, 255,   0, 1, 1500, 40, 100,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 1, 1500, 40, 100,   0),
        L(false, true,  "off",    255, 255, 255,   0, 1, 1500, 40, 100, 128),
      ],
    },

    AIRBUS: {
      A: [
        L(true,  false, "solid",  255,   0,   0,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 2, 1500, 40, 100,   0),
        L(false, true,  "strobe", 255, 255, 255,   0, 2, 1500, 40, 100,   0),
      ],
      B: [
        L(true,  false, "solid",    0, 255,   0,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 2, 1500, 40, 100,   0),
        L(false, true,  "strobe", 255, 255, 255,   0, 2, 1500, 40, 100,   0),
      ],
      C: [
        L(false, true,  "strobe", 255,   0,   0,   0, 2, 1500, 40, 100,   0),
        L(false, true,  "off",      0,   0,   0, 255, 2, 1500, 40, 100,   0),
        L(false, true,  "off",    255, 255, 255,   0, 2, 1500, 40, 100, 128),
      ],
      D: [
        L(false, true,  "strobe", 255, 255, 255,   0, 2, 1500, 40, 100, 128),
        L(false, true,  "strobe",   0,   0,   0, 255, 2, 1500, 40, 100, 128),
        L(false, true,  "off",    255, 255, 255,   0, 2, 1500, 40, 100, 128),
      ],
    },

    FIGHTER: {
      A: [
        L(true,  false, "solid",  255,   0,   0,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 5,  750, 30,  60, 128),
        L(false, true,  "strobe", 255, 255, 255,   0, 5,  750, 30,  60, 128),
      ],
      B: [
        L(true,  false, "solid",    0, 255,   0,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 5,  750, 30,  60,   0),
        L(false, true,  "strobe", 255, 255, 255,   0, 5,  750, 30,  60,   0),
      ],
      C: [
        L(false, true,  "strobe", 255, 255, 255,   0, 3,  925, 30,  60, 128),
        L(false, true,  "strobe",   0,   0,   0, 255, 3,  925, 30,  60, 128),
        L(false, true,  "off",    255, 255, 255,   0, 3,  925, 30,  60, 128),
      ],
      D: [
        L(false, true,  "strobe", 255, 255, 255,   0, 3,  925, 60,  60,   0),
        L(false, true,  "strobe",   0,   0,   0, 255, 3,  925, 60,  60,   0),
        L(false, true,  "off",    255, 255, 255,   0, 3,  925, 60,  60,   0),
      ],
    },

    LANDING: {
      A: [
        L(true,  false, "fade",   255,   0,   0,   0, 0, 3000,  0,   0,   0),
        L(true,  false, "solid",    0,   0,   0, 255),
        L(false, false, "off",    255, 255, 255,   0),
      ],
      B: [
        L(true,  false, "fade",     0, 255,   0,   0, 0, 3000,  0,   0, 255),
        L(true,  false, "solid",    0,   0,   0, 255),
        L(false, false, "off",    255, 255, 255,   0),
      ],
      C: [
        L(false, true,  "solid",  255, 255, 255,   0),
        L(false, true,  "solid",    0,   0,   0, 255),
        L(false, false, "off",    255, 255, 255,   0),
      ],
      D: [
        L(true,  true,  "solid",  255, 255, 255,   0),
        L(true,  true,  "solid",    0,   0,   0, 255),
        L(false, false, "off",    255, 255, 255,   0),
      ],
    },
  },

  inputs: {
    SW_A: { type: "pwm", bands: [{ max_us: 1500, state: false }, { state: true }] },
    SW_B: { type: "pwm", bands: [{ max_us: 1500, state: false }, { state: true }] },
    SW_MODE: {
      type: "pwm",
      bands: [
        { max_us: 1200, state: "AIRMOBIS" },
        { max_us: 1400, state: "BOEING"   },
        { max_us: 1600, state: "AIRBUS"   },
        { max_us: 1800, state: "FIGHTER"  },
        { state: "LANDING" },
      ],
      alt: { type: "button", action: "cycle_next", inhibit_ms: 500 },
    },
  },
};

if (typeof module !== "undefined" && module.exports) module.exports = MODEL;
if (typeof window !== "undefined") window.MODEL = MODEL;
