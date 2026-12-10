// flasher/app.js - standalone manual flasher (stock firmware.hex).
// The configurator page has the same flow but flashes the live model.

import { resetToBootloader, flashHex, flashErrorHint, webSerialSupported, knownPorts }
  from '../flash.js?v=3';

const $ = (id) => document.getElementById(id);
const btnReset = $('btnReset');
const btnFlash = $('btnFlash');
const prog     = $('prog');
const logEl    = $('log');
const hintEl   = $('hint');
const hexFile  = $('hexFile');
const portSel  = $('portSel');
const btnPorts = $('btnPorts');

let portList = [];
async function refreshPorts() {
  portList = await knownPorts();
  const sel = portSel.value;
  portSel.innerHTML = '<option value="">— Automaticky vybrat port —</option>';
  portList.forEach((p, i) => {
    const o = document.createElement('option');
    o.value = i;
    o.textContent = p.label;
    portSel.appendChild(o);
  });
  if (portList[sel]) portSel.value = sel;
}
btnPorts.addEventListener('click', () => refreshPorts().catch(() => {}));
refreshPorts().catch(() => {});
const selectedTransport = () =>
  portSel.value === '' ? undefined : portList[+portSel.value]?.transport;
globalThis.__flashLog = (msg) => log(msg);

let hexOverride = null;
let hexPromise  = null;

function log(msg, cls = '') {
  const line = document.createElement('div');
  if (cls) line.className = cls;
  line.textContent = msg;
  logEl.appendChild(line);
  logEl.scrollTop = logEl.scrollHeight;
}

function setHint(msg) { hintEl.textContent = msg || ''; }

async function getHex() {
  if (hexOverride) return hexOverride;
  if (!hexPromise) {
    hexPromise = fetch('../firmware.hex')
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

btnReset.addEventListener('click', async () => {
  if (!webSerialSupported()) return unsupported();
  btnReset.disabled = true;
  setHint('');
  log('Vyber port připojeného Pro Micro…');
  try {
    const ok = await resetToBootloader(selectedTransport());
    if (!ok) { log('Výběr portu zrušen.'); return; }
    log('Reset odeslán — deska se restartuje do bootloaderu (~2 s).', 'ok');
    setHint('Teď klikni „2. Connect & Flash" a vyber NOVÝ port (bootloader).');
    btnFlash.disabled = false;
    refreshPorts().catch(() => {});
  } catch (err) {
    log(`Reset selhal: ${err.message || err}`, 'err');
    setHint('Zkus double-tap RST→GND na desce a pak rovnou krok 2.');
    btnFlash.disabled = false;
  } finally {
    btnReset.disabled = false;
  }
});

btnFlash.addEventListener('click', async () => {
  if (!webSerialSupported()) return unsupported();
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
  try {
    await flashHex(hex, (label, pct) => {
      prog.value = pct;
      log(`[${pct}%] ${label}`);
    }, selectedTransport());
    prog.value = 100;
    log('Hotovo — firmware nahráno a ověřeno.', 'ok');
    setHint('Deska se restartuje do normálního režimu.');
  } catch (err) {
    prog.value = 0;
    log(`Chyba: ${err.message || err}`, 'err');
    setHint(flashErrorHint(err));
  } finally {
    btnFlash.disabled = false;
  }
});

function unsupported() {
  log('Web Serial není v tomto prohlížeči podporován — použij Chrome nebo Edge.', 'err');
}
