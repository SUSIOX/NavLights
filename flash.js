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

const hex16 = (v) => (v === undefined ? '?' : '0x' + v.toString(16).padStart(4, '0'));

// Ports the user already granted access to (Web Serial cannot enumerate
// the rest - the browser picker is the only way to authorize a new one).
// Returns [{ transport, label, info }] for a <select>.
export async function knownPorts() {
  if (!webSerialSupported()) return [];
  const ports = await WebSerialTransport.getPorts();
  return ports.map((transport, i) => {
    const info = transport.port?.getInfo?.() || {};
    const label = info.usbVendorId !== undefined
      ? `Port ${i + 1} — ${hex16(info.usbVendorId)}:${hex16(info.usbProductId)}`
      : `Port ${i + 1}`;
    return { transport, label, info };
  });
}

// Step 1: 1200-baud touch -> board reboots into Caterina bootloader.
// Pass a transport from knownPorts() to skip the port picker.
// Returns true if a port was picked/opened, false if picker cancelled.
export async function resetToBootloader(transport) {
  let t = transport;
  try {
    t = t ?? await WebSerialTransport.requestPort();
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
// Pass a transport from knownPorts() to skip the port picker.
// onProgress(label, pct) is called during upload/verify.
export async function flashHex(hex, onProgress = () => {}, transport) {
  const t = transport ?? await WebSerialTransport.requestPort();
  try {
    await t.open(BOARD.baudRate);
    // longer timeout + explicit sync probe: fails fast with a clear error
    // when the app port (running firmware) was picked instead of bootloader
    const avr = new AVR109(t, { ...BOARD, timeout: 20000 }, {
      retry: { syncAttempts: 5 },
      // surface protocol debug lines to the page log when available
      logger: (level, msg) => {
        if (level !== 'debug') return;
        try { globalThis.__flashLog?.(msg); } catch { /* ignore */ }
      },
    });
    await avr.sync(3);
    await avr.bootload(hex, onProgress);
  } finally {
    try { await t.close(); } catch { /* ignore */ }
  }
}

// Human-readable troubleshooting hint for a flash error.
export function flashErrorHint(err) {
  if (err instanceof STK500SyncError) {
    return 'Sync selhal — pravděpodobně jsi vybral APP port (normální firmware) ' +
           'místo BOOTLOADER portu. Po resetu je to JINÉ USB zařízení: ' +
           'zkus znovu krok 1 (Reset) a pak vyber ten nový port.';
  }
  if (err instanceof STK500SignatureMismatchError) {
    return 'Nesedi signature cipku — mozna jsi vybral app port misto bootloader portu.';
  }
  if (err instanceof STK500VerifyError) {
    return `Verify mismatch na 0x${err.address.toString(16)} — zkus flashnout znovu.`;
  }
  return 'Zkontroluj kabel (musi byt datovy) a zkus znovu.';
}
