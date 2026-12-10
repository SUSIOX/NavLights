// hexpatch.js - pure Intel HEX + PRESETS table patching. No dependencies.
// Firmware is data-driven: PRESETS (config.h) sits in PROGMEM and can be
// rewritten in the .hex directly - the rest of the firmware stays untouched.
// Layout (avr-gcc, packed LayerCfg = 14 B):
//   [sw, mode, r, g, b, w, flashes, period_lo, period_hi,
//    on_lo, on_hi, gap_lo, gap_hi, phase]
// Verified against NavLights_v2.ino.elf (symbol _ZL7PRESETS).

export const LAYER_SIZE = 14;

const MODE_MAP = { off: 0, solid: 1, strobe: 2, fade: 3 };

const u8  = (v) => Math.max(0, Math.min(255, v | 0));
const u16 = (v) => Math.max(0, Math.min(65535, v | 0));

// ---- Intel HEX ----

// hex text -> { bytes: Uint8Array (dense from 0), maxAddr }
export function parseHex(text) {
  const mem = new Map();
  let extBase = 0;
  let maxAddr = 0;
  for (const raw of text.split(/\r?\n/)) {
    const line = raw.trim();
    if (!line.startsWith(':')) continue;
    const n = parseInt(line.slice(1, 3), 16);
    const addr = parseInt(line.slice(3, 7), 16);
    const type = parseInt(line.slice(7, 9), 16);
    if (type === 0) {
      const a = extBase + addr;
      for (let i = 0; i < n; i++) {
        mem.set(a + i, parseInt(line.slice(9 + 2 * i, 11 + 2 * i), 16));
        if (a + i > maxAddr) maxAddr = a + i;
      }
    } else if (type === 4) {
      extBase = parseInt(line.slice(9, 13), 16) << 16;
    } else if (type === 1) {
      break;
    }
  }
  const bytes = new Uint8Array(maxAddr + 1).fill(0xff);
  for (const [a, b] of mem) bytes[a] = b;
  return { bytes, maxAddr };
}

// dense bytes -> Intel HEX text (16 B records + EOF)
export function serializeHex(bytes) {
  const lines = [];
  for (let a = 0; a < bytes.length; a += 16) {
    const chunk = bytes.subarray(a, Math.min(a + 16, bytes.length));
    let sum = chunk.length + (a >> 8) + (a & 0xff) + 0;
    let rec = `:${chunk.length.toString(16).padStart(2, '0')}${a.toString(16).padStart(4, '0')}00`;
    for (const b of chunk) {
      rec += b.toString(16).padStart(2, '0');
      sum += b;
    }
    rec += ((-sum) & 0xff).toString(16).padStart(2, '0');
    lines.push(rec);
  }
  lines.push(':00000001FF');
  return lines.join('\n') + '\n';
}

// ---- PRESETS serialization (mirror of genConfig() in configurator_v2.html) ----

function layerBytes(l) {
  const sw  = (l.swA ? 1 : 0) | (l.swB ? 2 : 0);
  const mode = MODE_MAP[l.mode] ?? 0;
  const timed = l.mode === 'strobe' || l.mode === 'fade';
  const b = new Uint8Array(LAYER_SIZE);
  b[0] = sw;
  b[1] = mode;
  b[2] = u8(l.r); b[3] = u8(l.g); b[4] = u8(l.b); b[5] = u8(l.w);
  b[6] = l.mode === 'strobe' ? u8(l.flashes || 0) : 0;
  const dv = new DataView(b.buffer);
  dv.setUint16(7,  timed ? u16(l.period_ms || 0) : 0, true);
  dv.setUint16(9,  l.mode === 'strobe' ? u16(l.on_ms || 0) : 0, true);
  dv.setUint16(11, l.mode === 'strobe' ? u16(l.gap_ms || 0) : 0, true);
  b[13] = timed ? u8(l.phase || 0) : 0;
  return b;
}

// model (window.MODEL shape) -> packed PRESETS bytes
export function serializePresets(model) {
  const out = [];
  for (const modeKey of model.modeOrder) {
    for (const chip of model.chips) {
      const layers = model.presets[modeKey][chip.id] || [];
      for (let i = 0; i < 3; i++) out.push(layerBytes(layers[i] || {}));
    }
  }
  const total = out.length * LAYER_SIZE;
  const bytes = new Uint8Array(total);
  out.forEach((l, i) => bytes.set(l, i * LAYER_SIZE));
  return bytes;
}

// base firmware.hex + model -> patched hex text
export async function patchedHex(model, { hexUrl = 'firmware.hex', layoutUrl = 'layout.json' } = {}) {
  const [hexText, layout] = await Promise.all([
    fetch(hexUrl).then((r) => {
      if (!r.ok) throw new Error(`firmware.hex: HTTP ${r.status}`);
      return r.text();
    }),
    fetch(layoutUrl).then((r) => {
      if (!r.ok) throw new Error(`layout.json: HTTP ${r.status}`);
      return r.json();
    }),
  ]);
  const patch = serializePresets(model);
  if (patch.length !== layout.presets_size) {
    throw new Error(
      `Model structure changed: ${patch.length} B presets vs ${layout.presets_size} B ` +
      `in firmware - needs a rebuild (push to master).`
    );
  }
  const { bytes } = parseHex(hexText);
  if (layout.presets_addr + patch.length > bytes.length) {
    throw new Error('PRESETS address outside firmware image');
  }
  bytes.set(patch, layout.presets_addr);
  return serializeHex(bytes);
}
