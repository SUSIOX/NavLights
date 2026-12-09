# NavLights — navigační světla pro dron na Pro Micro (ATmega32U4)

Port původního sketchu `NavLights_2016` (ATmega328) na **Pro Micro**.
Původně port na ATtiny85 (`attiny85_neopixel` KiCad deska) — přesunuto na Pro Micro
kvůli jednoduchému programování přes USB a více pinům/výkonu.

## Bodová intenzita — přepočet viditelnosti

Měření: **1200 lx ze 30 cm** (pásek „master“, 7× RGBW + 7× bílá, TM1814 @ 38 mA/kanál, plná bílá)

- Intenzita: `I = E·r² = 1200 × 0,09 ≈ **108 cd**` (on-axis, kolmo na pásek)
- Ve 45–60° úhlu: ~50–70 % (Lambert)
- Pozn.: 30 cm je blízké pole → skutečná far-field intenzita spíš o 20–40 % níž; pro přesnost měř z ~1 m

Osvětlenost na pozorovateli ve 500 m: `E = 108 / 250 000 ≈ 4,3×10⁻⁴ lx`

| Podmínky | Potřebné E | Viditelnost na 500 m |
|---|---|---|
| Noc | ~10⁻⁵ lx | ano — rezerva ~40×, reálně 2–3+ km |
| Soumrak | ~10⁻⁴ lx | ano |
| Zatažený den | ~10⁻³ lx | hraniční — pomáhá strobe |
| Jasné slunce | ~10⁻² lx | ne |

Závěr: v noci/soumraku na 500 m bez problému; ve dne jen za šera nebo strobe. FAA anticollision (3 NM / ~5,5 km) to samo o sobě nesplňuje — jako pomocná nav/orientační světla v noci ano.

## Zapojení (Pro Micro, 5 V verze)

| Pin | Funkce | Připojeno na |
|---|---|---|
| D8 (PB4/PCINT4) | PWM_IN + test tlačítko | Pixhawk/Cube **AUX6** PWM výstup; tlačítko na GND |
| D6 (PD7) | WS2812 DIN | přes 330 Ω → NeoPixel pásek 10 ks (0–4 levá/červená, 5–9 pravá/zelená) |
| D9 (PB5) | TM1814 DIN | „master“ RGBW pásek (7× RGBW + 7× bílá), knihovna `TM1814.h` |
| D5 (PC6, HW PWM) | GATE Q1 | AO3400 → J4 LED výstup ~1 A (strobe/beacon) |
| VCC | 5 V | napájení z USB nebo 5 V BEC |
| GND | — | společná zem s Pixhawkem i LED |

## Test tlačítko (D8 → GND)

Bez PWM signálu (>500 ms žádný rámec) každý stisk přepne režim pořadí:
OFF → nav → taxi → alarm → modrá → beacon → OFF.
S připojeným AUX6 PWM má přednost a tlačítko se ignoruje.

## Režimy podle šířky PWM na AUX6

| PWM [µs] | Režim |
|---|---|
| < 1150 | OFF |
| 1150–1350 | Nav: červená/zelená dýchání WS2812 + strobe J4 |
| 1350–1550 | Taxi: L/R střídání WS2812 |
| 1550–1750 | Alarm: rychlý strobe J4 + bílé blikání |
| 1750–1900 | Modrá pevná |
| > 1900 | Beacon: sinus na J4 (HW PWM) |

Hranice pásem upravíš v `loop()` (podmínky `us < xxxx`).
Bez signálu se drží poslední režim — failsafe řeš případně
nastavením AUX6 na <1150 µs při výpadku RC.

Po startu běží **self-test**: WS2812 + TM1814 projedou R→G→B→W a J4 3× blikne.

## Programování

Standardní USB upload — žádný ISP programátor není potřeba:

```bash
arduino-cli compile --fqbn arduino:avr:leonardo NavLights_t85
arduino-cli upload  --fqbn arduino:avr:leonardo -p /dev/cu.usbmodemXXXX NavLights_t85
```

- Board: **Arduino Leonardo** (Pro Micro se hlásí jako Leonardo, ATmega32U4)
- Knihovny: **FastLED**, **TM1814** (vlastní — `~/Documents/Arduino/libraries/TM1814`, repo github.com/SUSIOX/TM1814)
- Upload občas zlobí na re-enumeraci Caterina bootloaderu — při selhání stačí zopakovat,
  případně double-tap RST→GND pro ruční vstup do bootloaderu

## TM1814 — poznámky k driveru

- Invertovaný 1-wire protokol (idle HIGH, pulzy dolů), ~769 kHz
- 8B prefix `[C1..C4, ~C1..~C4]` = nastavení konstantního proudu 0–63 (6,5–38 mA/kanál)
- Pixel data v pořadí **WRGB**, 4 B na chip
- **Nemá interní latch** — rámec se musí posílat kontinuálně, jinak výstupy zhasnou
- Změřená spotřeba při 38 mA × 4 kanály: ~160 mA/chip v plné bílé

## Poznámky k portu

- Dva RC kanály (Gear/Flaps) nahrazeny **jedním kanálem** s pásmy PWM
- Pin-change interrupt na PB4 (PCINT4, nativní ISR PCINT0)
- `Button`/tlačítko obnoveno jako **test button** na PWM_IN pinu
- Beacon na J4 má na D5 HW PWM → hezký sinus
