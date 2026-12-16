# NavLights

Navigační světla pro dron, 4× TM1814 LED řetězce. Dvě hardwarové verze:

| Verze | Deska | Vstupy | Složka |
|---|---|---|---|
| **v2** ⚠️ zastaralá | Pro Micro (ATmega32U4) | servo PWM (KNOB A/B, MODE) | `NavLights_v2/` |
| **v3** | V1772 (WCH CH32V003F4P6) | GPIO ON/OFF (fail-safe), tlačítko BOOT | `NavLights_v3/` → [README](NavLights_v3/README.md) |

Model je datový — režimy a barvy se nastavují v konfigurátoru, firmware jen čte tabulky.
V konfigurátoru zvol **Deska / čip** (ATmega32U4 nebo WCH CH32V003): presety a pořadí barev
jsou společné, vygeneruje se `config.h` pro `NavLights_v2/` nebo `NavLights_v3/`.

## Struktura

| Soubor | Účel |
|---|---|
| `index.html` / `configurator_v2.html` | Webový konfigurátor + simulátor (otevři v browseru) |
| `model.js` | **Jediný zdroj pravdy** — model světel |
| `engine.js` | Logika vrstev (zrcadlo `engine.h`), sdílená se simem |
| `NavLights_v2/` | Firmware v2 — `config.h` se generuje z konfigurátoru, needituj ho ručně |
| `NavLights_v3/` | Firmware v3 pro CH32V003 (V1772) — `config.h` z konfigurátoru (čip WCH), pevné zapojení v `v1772.h` |
| `NavLights_test/` | HW test v2: self-test ve smyčce |
| `AGENTS.md` | Programování V1772 (WCH-LinkE, wlink), napěťové úrovně |
| `archive/` | Staré verze, jen pro referenci |

## v2 — Pro Micro (zastaralá)

> ⚠️ **ATmega32U4 / Pro Micro je zastaralá verze.** Nové desky: **v3 (WCH CH32V003)**.

### Jak to funguje

- 4 fyzické čipy: Posi-L (D3), Posi-R (D4), Tail (D9), Down (D7 — D6/PD7 opuštěn, pin nereagoval)
- 3 vrstvy na čip (Main RGB, White W, Virtual RGBW), kombinace přes max
- 5 presetů: AIRMOBIS (default), BOEING, AIRBUS, FIGHTER, LANDING
- 2 vypínače (servo PWM, >1500 µs = ON): KNOB A = position, KNOB B = strobe/beacon
- Pořadí barev (RGB/GRB/BGR…) per výstup: v konfigurátoru „Pořadí barev“ → `OUT_CHMAP`

### Vstupy

| Pin | Funkce |
|---|---|
| D8 | KNOB A — position lights (servo PWM) |
| D10 | KNOB B — strobe/beacon (servo PWM) |
| D15 | Selector MODE — PWM: <1200 AIRMOBIS, <1400 BOEING, <1600 AIRBUS, <1800 FIGHTER, jinak LANDING (pin D11–D13 na Pro Micro neexistují, D15 = SCK) |
| D16 | MODE tlačítko na GND — **hold >600 ms**: test režim (serva ignorována, obě pozice ON, jednou self-test); **dvojklik do 1 s**: další preset |

Po startu i při hold-testu proběhne self-test (postupné rozsvěcování + RGB + bílý strobe).

## v3 — V1772 (CH32V003F4P6)

Detaily, programování a troubleshooting: [NavLights_v3/README.md](NavLights_v3/README.md), [AGENTS.md](AGENTS.md).

| Pin | Funkce |
|---|---|
| PC1 / PC2 / PC3 / PC4 | TM1814 Posi-L / Posi-R / Tail / Down (TIM1 + DMA, paralelně) |
| PD2 | Spínač A — position lights. **HIGH = OFF**, LOW / odpojeno = ON (fail-safe) |
| PD3 | Spínač B — strobe/beacon. **HIGH = OFF**, LOW / odpojeno = ON (fail-safe) |
| PC0 | Tlačítko BOOT — každý stisk = další mód |
| PD1 | SWIO — jen programování (WCH-LinkE) |

- Módy: AIRMOBIS → BOEING → AIRBUS → FIGHTER → LANDING → TEST → OFF → …
- Po přepnutí bliknou světla modře N× (preset N), TEST = self-test ve smyčce, OFF = tma.
- ⚠️ Deska nemá stabilizátor (VDD = napájení). Žádný pin nesmí být nad VDD + 0,3 V —
  5 V signály jen když čip běží na 5 V (USB-C/BEC). Viz [AGENTS.md](AGENTS.md).

## Online flasher (v2)

Konfigurátor (`index.html`) má vestavěné tlačítko **Flash do Arduina**
(Chrome/Edge, Web Serial): nahraje **aktuální model z hlavní stránky** —
tabulka `PRESETS` se přepíše v `.hexu`, zbytek firmware zůstane.
`firmware.hex` + `layout.json` buildí GitHub Actions při pushi do `master`.

> ⚠️ Webový flasher přepisuje **jen tabulku `PRESETS`**. **Pořadí barev (`OUT_CHMAP`) a počet čipů
> se nezapíší** — platí hodnoty z `NavLights_v2/config.h` v repozitáři. Pro jejich změnu vlož
> vygenerovaný `config.h` do `NavLights_v2/` a přelož/nahraj přes Arduino (nebo commitni do `master`).

Samostatná stránka `/flasher/` flashuje neupravený `firmware.hex`
(načte se z `/NavLights/firmware.hex`, umí i vlastní .hex soubor).

## Programování v2

```bash
arduino-cli compile --fqbn arduino:avr:leonardo NavLights_v2
arduino-cli upload  --fqbn arduino:avr:leonardo -p /dev/cu.usbmodemXXXX NavLights_v2
```

Knihovna **TM1814**: `~/Documents/Arduino/libraries/TM1814` (github.com/SUSIOX/TM1814).

## Poznámky

- TM1814 nemá latch — `refresh()` se posílá kontinuálně
- `engine.js` a `engine.h` musí zůstat sémanticky shodné
- 4 čipy × ~160 mA ≈ 2,5 A — napájej z BEC, ne z USB Pro Micro

## Viditelnost (stručně)

Měření na "master" pásku (7× RGBW + 7× bílá, TM1814 @ 38 mA/kanál):
**1200 lx ze 30 cm** → ~108 cd on-axis, ve 45–60° jen ~50–70 % (Lambert).
Osvětlenost na pozorovateli `E = I/r²`: ve 500 m to je ~4×10⁻⁴ lx →
v noci/soumraku viditelné s rezervou, za bílého dne spíš ne (jen strobe). 
Plný FAA anticollision (3 NM) nutno ověřit; vhodné jako orientační světla na dron v noci.
