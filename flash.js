// flash.js - Web Serial flashing for NavLights_v2 (Pro Micro, AVR109/Caterina).
// Chrome/Edge only. Shared by configurator_v2.html and flasher/.

import {
  AVR109,
  WebSerialTransport,
  BOARDS,
  STK500SyncError,
  STK500SignatureMismatchError,
  STK500VerifyError,
} from 'https://esm.sh/webserial-flasher';

export const BOARD = BOARDS['arduino-leonardo']; // ATmega32U4

export function webSerialSupported() {
  return WebSerialTransport.isSupported();
}

// Step 1: 1200-baud touch -> board reboots into Caterina bootloader.
// Requires a user gesture (port picker). Returns true if a port was picked.
export async function resetToBootloader() {
  // v1.x API: static requestPort() opens the picker and returns a transport
  let t;
  try {
    t = await WebSerialTransport.requestPort();
    await t.open(1200);
    await t.write(new Uint8Array([0x00]));
    await t.close();
    return true;
  } catch (err) {
    const name = err?.name || '';
    if (name === 'NotFoundError' || name === 'SecurityError') return false; // cancelled
    throw err;
  }
}

// Step 2: open bootloader port and flash + verify the hex.
// onProgress(label, pct) is called during upload/verify.
export async function flashHex(hex, onProgress = () => {}) {
  const t = await WebSerialTransport.requestPort();
  try {
    await t.open(BOARD.baudRate);
    const avr = new AVR109(t, BOARD, { retry: { syncAttempts: 5 } });
    await avr.bootload(hex, onProgress);
  } finally {
    try { await t.close(); } catch { /* ignore */ }
  }
}

// Human-readable troubleshooting hint for a flash error.
export function flashErrorHint(err) {
  if (err instanceof STK500SyncError) {
    return 'Sync selhal — zkus: double-tap RST→GND na desce a pak znovu Flash, ' +
           'pripadne nejdriv Reset do bootloaderu.';
  }
  if (err instanceof STK500SignatureMismatchError) {
    return 'Nesedi signature cipku — mozna jsi vybral app port misto bootloader portu.';
  }
  if (err instanceof STK500VerifyError) {
    return `Verify mismatch na 0x${err.address.toString(16)} — zkus flashnout znovu.`;
  }
  return 'Zkontroluj kabel (musi byt datovy) a zkus znovu.';
}
