/*
 * model.js - single source of truth for the aircraft lighting model.
 * Pure data: hardware chips/outputs, 5 MODE memories (each 4 chips x 3 layers),
 * per-layer switch bindings (KNOB A = Position, KNOB B = Strobe/Beacon), inputs.
 * Consumed by: configurator_v2.html (UI+sim), gen of NavLights_v2/config.h.
 */
const MODEL = {
  "current_ma": 38,
  "chips": [
    {
      "id": "A",
      "name": "Posi - L",
      "out": 0,
      "pin": "D3",
      "n": 2,
      "layers": [
        {
          "key": "main",
          "label": "Posi - L",
          "kind": "rgb"
        },
        {
          "key": "w",
          "label": "Posi L - White",
          "kind": "w"
        },
        {
          "key": "rgbw",
          "label": "Posi L - RGBW",
          "kind": "rgb"
        }
      ]
    },
    {
      "id": "B",
      "name": "Posi - R",
      "out": 1,
      "pin": "D4",
      "n": 2,
      "layers": [
        {
          "key": "main",
          "label": "Posi - R",
          "kind": "rgb"
        },
        {
          "key": "w",
          "label": "Posi R - White",
          "kind": "w"
        },
        {
          "key": "rgbw",
          "label": "Posi R - RGBW",
          "kind": "rgb"
        }
      ]
    },
    {
      "id": "C",
      "name": "Tail - beacon",
      "out": 2,
      "pin": "D9",
      "n": 2,
      "chmap": [
        2,
        1,
        0,
        3
      ],
      "layers": [
        {
          "key": "main",
          "label": "Tail - beacon",
          "kind": "rgb"
        },
        {
          "key": "w",
          "label": "Tail - White",
          "kind": "w"
        },
        {
          "key": "rgbw",
          "label": "Tail - RGBW",
          "kind": "rgb"
        }
      ]
    },
    {
      "id": "D",
      "name": "Down - beacon",
      "out": 3,
      "pin": "D7",
      "n": 2,
      "layers": [
        {
          "key": "main",
          "label": "Down - beacon",
          "kind": "rgb"
        },
        {
          "key": "w",
          "label": "Down - White",
          "kind": "w"
        },
        {
          "key": "rgbw",
          "label": "Down - RGBW",
          "kind": "rgb"
        }
      ]
    }
  ],
  "defaultMode": "AIRMOBIS",
  "modeOrder": [
    "AIRMOBIS",
    "BOEING",
    "AIRBUS",
    "FIGHTER",
    "LANDING"
  ],
  "presets": {
    "AIRMOBIS": {
      "A": [
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 255,
          "g": 0,
          "b": 0,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 3,
          "period_ms": 800,
          "on_ms": 60,
          "gap_ms": 140,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 3,
          "period_ms": 800,
          "on_ms": 60,
          "gap_ms": 140,
          "phase": 128
        }
      ],
      "B": [
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 0,
          "g": 255,
          "b": 0,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 3,
          "period_ms": 800,
          "on_ms": 60,
          "gap_ms": 140,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 3,
          "period_ms": 800,
          "on_ms": 60,
          "gap_ms": 140,
          "phase": 128
        }
      ],
      "C": [
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 0,
          "b": 0,
          "w": 0,
          "flashes": 2,
          "period_ms": 2000,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 2,
          "period_ms": 1000,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 2,
          "period_ms": 1600,
          "on_ms": 60,
          "gap_ms": 140,
          "phase": 128
        }
      ],
      "D": [
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 2,
          "period_ms": 1000,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 128
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 2,
          "period_ms": 1000,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 128
        },
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 2,
          "period_ms": 2000,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        }
      ]
    },
    "BOEING": {
      "A": [
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 255,
          "g": 0,
          "b": 0,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 1,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 1,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        }
      ],
      "B": [
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 0,
          "g": 255,
          "b": 0,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 1,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 1,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        }
      ],
      "C": [
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 0,
          "b": 0,
          "w": 0,
          "flashes": 2,
          "period_ms": 1200,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 2,
          "period_ms": 1200,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 2,
          "period_ms": 1200,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 128
        }
      ],
      "D": [
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 1,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 1,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 1,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 128
        }
      ]
    },
    "AIRBUS": {
      "A": [
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 255,
          "g": 0,
          "b": 0,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        }
      ],
      "B": [
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 0,
          "g": 255,
          "b": 0,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        }
      ],
      "C": [
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 0,
          "b": 0,
          "w": 0,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 128
        }
      ],
      "D": [
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 128
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 128
        },
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 40,
          "gap_ms": 100,
          "phase": 128
        }
      ]
    },
    "FIGHTER": {
      "A": [
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 255,
          "g": 0,
          "b": 0,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 5,
          "period_ms": 750,
          "on_ms": 30,
          "gap_ms": 60,
          "phase": 128
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 5,
          "period_ms": 750,
          "on_ms": 30,
          "gap_ms": 60,
          "phase": 128
        }
      ],
      "B": [
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 0,
          "g": 255,
          "b": 0,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 5,
          "period_ms": 750,
          "on_ms": 30,
          "gap_ms": 60,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 5,
          "period_ms": 750,
          "on_ms": 30,
          "gap_ms": 60,
          "phase": 0
        }
      ],
      "C": [
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 3,
          "period_ms": 925,
          "on_ms": 30,
          "gap_ms": 60,
          "phase": 128
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 3,
          "period_ms": 925,
          "on_ms": 30,
          "gap_ms": 60,
          "phase": 128
        },
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 3,
          "period_ms": 925,
          "on_ms": 30,
          "gap_ms": 60,
          "phase": 128
        }
      ],
      "D": [
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 3,
          "period_ms": 925,
          "on_ms": 60,
          "gap_ms": 60,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "strobe",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 3,
          "period_ms": 925,
          "on_ms": 60,
          "gap_ms": 60,
          "phase": 0
        },
        {
          "swA": false,
          "swB": true,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 3,
          "period_ms": 925,
          "on_ms": 60,
          "gap_ms": 60,
          "phase": 0
        }
      ]
    },
    "LANDING": {
      "A": [
        {
          "swA": true,
          "swB": false,
          "mode": "fade",
          "r": 255,
          "g": 0,
          "b": 0,
          "w": 0,
          "flashes": 2,
          "period_ms": 3000,
          "on_ms": 150,
          "gap_ms": 80,
          "phase": 0
        },
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 0,
          "period_ms": 1000,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": false,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        }
      ],
      "B": [
        {
          "swA": true,
          "swB": false,
          "mode": "fade",
          "r": 0,
          "g": 255,
          "b": 0,
          "w": 0,
          "flashes": 2,
          "period_ms": 3000,
          "on_ms": 150,
          "gap_ms": 80,
          "phase": 255
        },
        {
          "swA": true,
          "swB": false,
          "mode": "solid",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 0,
          "period_ms": 1000,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": false,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        }
      ],
      "C": [
        {
          "swA": false,
          "swB": true,
          "mode": "solid",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 1,
          "period_ms": 200,
          "on_ms": 120,
          "gap_ms": 100,
          "phase": 128
        },
        {
          "swA": false,
          "swB": true,
          "mode": "solid",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 2,
          "period_ms": 1500,
          "on_ms": 80,
          "gap_ms": 80,
          "phase": 0
        },
        {
          "swA": false,
          "swB": false,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 1,
          "period_ms": 1000,
          "on_ms": 100,
          "gap_ms": 0,
          "phase": 0
        }
      ],
      "D": [
        {
          "swA": true,
          "swB": true,
          "mode": "solid",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": true,
          "swB": true,
          "mode": "solid",
          "r": 0,
          "g": 0,
          "b": 0,
          "w": 255,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        },
        {
          "swA": false,
          "swB": false,
          "mode": "off",
          "r": 255,
          "g": 255,
          "b": 255,
          "w": 0,
          "flashes": 0,
          "period_ms": 0,
          "on_ms": 0,
          "gap_ms": 0,
          "phase": 0
        }
      ]
    }
  },
  "inputs": {
    "SW_A": {
      "type": "pwm",
      "bands": [
        {
          "max_us": 1500,
          "state": false
        },
        {
          "state": true
        }
      ]
    },
    "SW_B": {
      "type": "pwm",
      "bands": [
        {
          "max_us": 1500,
          "state": false
        },
        {
          "state": true
        }
      ]
    },
    "SW_MODE": {
      "type": "pwm",
      "bands": [
        {
          "max_us": 1200,
          "state": "AIRMOBIS"
        },
        {
          "max_us": 1400,
          "state": "BOEING"
        },
        {
          "max_us": 1600,
          "state": "AIRBUS"
        },
        {
          "max_us": 1800,
          "state": "FIGHTER"
        },
        {
          "state": "LANDING"
        }
      ],
      "alt": {
        "type": "button",
        "action": "cycle_next",
        "inhibit_ms": 500
      }
    }
  }
};

if (typeof module !== "undefined" && module.exports) module.exports = MODEL;
if (typeof window !== "undefined") window.MODEL = MODEL;
