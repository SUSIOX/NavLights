// NavLights v2 — online flasher (Web Serial + AVR109/Caterina)
// Funguje ve Chrome/Edge. Knihovna: webserial-flasher (MIT).

import {
  AVR109,
  WebSerialTransport,
  BOARDS,
  STK500SyncError,
  STK500SignatureMismatchError,
  STK500VerifyError,
} from 'https://esm.sh/webserial-flasher';

const $ = (id) => document.getElementById(id);
const btnReset = $('btnReset');
const btnFlash = $('btnFlash');
const prog     = $('prog');
const logEl    = $('log');
const hintEl   = $('hint');
const hexFile  = $('hexFile');

const BOARD = BOARDS['arduino-leonardo']; // ATmega32U4, AVR109/Caterina

let hexOverride = null;   // text .hexu z file pickeru
let hexPromise  = null;   // cache fetch firmware.hex

function log(msg, cls = '') {
  const line = document.createElement('div');
  if (cls) line.className = cls;
  line.textContent = msg;
  logEl.appendChild(line);
  logEl.scrollTop = logEl.scrollHeight;
}

function setHint(msg) { hintEl.textContent = msg || ''; }

function setProgress(pct, label) {
  prog.value = pct;
  if (label) log(label);
}

// ---------- firmware.hex ----------

async function getHex() {
  if (hexOverride) return hexOverride;
  if (!hexPromise) {
    hexPromise = fetch('firmware.hex')
      .then((r) => {
        if (!r.ok) throw new Error(`firmware.hex: HTTP ${r.status}`);
        return r.text();
      })
      .catch((e) => { hexPromise = null; throw e; });
  }
  return hexPromise;
}

hexFile.addEventListener('change', async () => {
  const f = hexFile.files?.[0];
  if (!f) return;
  hexOverride = await f.text();
  log(`Načten vlastní hex: ${f.name} (${hexOverride.length} B)`, 'ok');
});

// ---------- step 1: 1200-baud touch reset ----------

btnReset.addEventListener('click', async () => {
  if (!WebSerialTransport.isSupported()) return unsupported();
  btnReset.disabled = true;
  setHint('');
  log('Vyber port připojeného Pro Micro…');

  const t = new WebSerialTransport();
  try {
    await t.requestPort();
    // Caterina: otevření na 1200 baud + odeslání bajtu = reset do bootloaderu
    await t.open(1200);
    await t.write(new Uint8Array([0x00]));
    await t.close();
    log('Reset odeslán — deska se restartuje do bootloaderu (~2 s).', 'ok');
    setHint('Teď klikni „2. Connect & Flash" a vyber NOVÝ port (bootloader).');
    btnFlash.disabled = false;
  } catch (err) {
    const name = err?.name || '';
    if (name === 'NotFoundError' || name === 'SecurityError') {
      log('Výběr portu zrušen.');
    } else {
      log(`Reset selhal: ${err.message || err}`, 'err');
      setHint('Zkus double-tap RST→GND na desce a pak rovnou krok 2.');
      btnFlash.disabled = false;
    }
  } finally {
    btnReset.disabled = false;
  }
});

// ---------- step 2: AVR109 bootload ----------

btnFlash.addEventListener('click', async () => {
  if (!WebSerialTransport.isSupported()) return unsupported();
  btnFlash.disabled = true;
  prog.value = 0;

  let hex;
  try {
    hex = await getHex();
  } catch (err) {
    log(`Nepodařilo se načíst firmware.hex — vyber soubor níž: ${err.message}`, 'err');
    btnFlash.disabled = false;
    return;
  }

  log('Vyber port BOOTLOADERU (nově připojené zařízení)…');
  const t = new WebSerialTransport();
  try {
    await t.requestPort();
    log(`Připozuji ${BOARD.name} na ${BOARD.baudRate} baud…`);
    await t.open(BOARD.baudRate);

    const avr = new AVR109(t, BOARD, { retry: { syncAttempts: 5 } });
    await avr.bootload(hex, (label, pct) => setProgress(pct, `[${pct}%] ${label}`));

    prog.value = 100;
    log('Hotovo — firmware nahráno a ověřeno.', 'ok');
    setHint('Deska se restartuje do normálního režimu.');
  } catch (err) {
    prog.value = 0;
    log(`Chyba: ${err.message || err}`, 'err');
    hintFor(err);
  } finally {
    try { await t.close(); } catch { /* ignore */ }
    btnFlash.disabled = false;
  }
});

// ---------- helpers ----------

function unsupported() {
  log('Web Serial není v tomto prohlížeči podporován — použij Chrome nebo Edge.', 'err');
}

function hintFor(err) {
  if (err instanceof STK500SyncError) {
    setHint('Sync selhal — zkus: double-tap RST→GND na desce a pak znovu Flash, ' +
            'případně nejdřív krok 1 (Reset do bootloaderu).');
  } else if (err instanceof STK500SignatureMismatchError) {
    setHint('Nesedí signature čipu — možná jsi vybral app port místo bootloader portu, ' +
            'nebo máš špatně zvolený board.');
  } else if (err instanceof STK500VerifyError) {
    setHint(`Verify mismatch na 0x${err.address.toString(16)} — zkus flashnout znovu.`);
  } else {
    setHint('Zkontroluj kabel (musí být datový) a zkus znovu.');
  }
}
