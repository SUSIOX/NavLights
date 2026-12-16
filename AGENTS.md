# AGENTS.md – NavLights v3 (CH32V003 / V1772)

Tento soubor obsahuje poznámky pro programování firmware **NavLights_v3** na desku **V1772** s mikrokontrolérem **WCH CH32V003F4P6**.

## Hardware

- **Deska:** V1772 (zadní strana, nápis V1772), MCU **CH32V003F4P6** (48 MHz, RISC-V, 16 KB flash, 2 KB RAM).
- **Programátor:** WCH-LinkE, firmware **2.16** (hlásí se jako `WCH-Link v3.0 (v36)`).
- **Programovací header:** tři plošky u USB-C konektoru – **G, V, SWD**.

## Zapojení programátoru

| WCH-LinkE | V1772 |
|---|---|
| **GND** | **G** |
| **3V3** | **V** |
| **SWDIO** | **SWD** |

**Důležité:**
- **GND musí být vždy připojené.** Plovoucí zem způsobuje chybu `nothing connected to linker` / `link error`.
- **USB-C na V1772 odpoj**, když desku napájíš z programátoru. Deska nemá stabilizátor – USB-C 5 V a 3V3 programátoru by se spojily napřímo. Používej jen jeden zdroj napájení.
- Po zapnutí 3V3 by měla na V1772 svítit **zelená LED** (napájení). Červená LED je na PD1/SWIO a může blikat při komunikaci.

### ⚠️ Napěťové úrovně – POZOR

- **V1772 nemá stabilizátor:** ploška V i 5 V z USB-C jdou přímo na VDD čipu.
  Čip běží na tom, co dostane (2,7–5,5 V): USB-C → 5 V, 3V3 z WCH-LinkE → 3,3 V.
- Pravidlo: **žádný pin nesmí být nad VDD + 0,3 V.** Jinak teče proud přes ochranné diody → latch-up / zničení.
  **Takhle už byly zničeny dvě desky** (5 V na PD1/SWD a PD2/PD3 při VDD 3,3 V nebo bez napájení:
  jedna má trvale obě LED, druhá trvalý zkrat V–G).
- **Systém provozuj na 5 V** (USB-C / BEC) – pak jsou 5V signály na PD2/PD3 v pořádku a TM1814 má 5V data.
- **Nikdy nespojuj USB-C a 3V3 z WCH-LinkE zároveň** – bez stabilizátoru jde 5 V přímo do výstupu programátoru.
- **Programování s deskou na USB-C:** připoj jen GND + SWDIO (3V3 nech volné).
- **Programování z 3V3 programátoru:** nejdřív odpoj USB-C a všechny 5V signály (PD2/PD3, napájení TM1814).
- **PD1 / ploška SWD:** jen SWDIO z WCH-LinkE. Nikdy 5V ani 3V3.
- Doporučení: pevný kabel s konektorem a **sériovým odporem 220–470 Ω v SWDIO** (funguje s `--speed low`),
  10 kΩ do PD2/PD3. Piny 5V/3V3/SWDIO jsou na WCH-LinkE vedle sebe.
- Příznaky zničeného čipu: obě LED trvale svítí a SWD neodpoví, nebo zkrat V–G (≈ 0 Ω bez napájení).

## Nástroje

### wlink (doporučeno, funguje na macOS arm64)

Stáhni nightly build:
```bash
curl -L -o wlink.tar.gz https://github.com/ch32-rs/wlink/releases/download/nightly/wlink-macos-arm64.tar.gz
tar -xzf wlink.tar.gz
chmod +x wlink-macos-arm64/wlink
```

### Ostatní nástroje (také funkční, ale wlink je nejpohodlnější)
- `minichlink` – `~/Library/Arduino15/packages/alexandermandera/tools/minichlink/1.0.0/minichlink`
- `rvprog` – Python balíček `rvprog` (vyžaduje `pyusb`)
- `openocd` – `~/Library/Arduino15/packages/WCH/tools/openocd/1.0.0/bin/openocd`

## Příkazy

### 1. Zkontroluj připojení
```bash
/tmp/wlink-macos-arm64/wlink status --chip CH32V003 --speed low
```
Očekávaný výstup:
```
Attached chip: CH32V003 [CH32V003F4P6] (ChipID: 0x00300510)
FlashSize(16KB)
Flash protected: false
```

### 2. Zkompiluj firmware
```bash
arduino-cli compile --fqbn WCH:ch32v:CH32V00x_EVT \
  --build-path /tmp/navlights_v3_build --export-binaries \
  NavLights_v3
```
Výstup: `/tmp/navlights_v3_build/NavLights_v3.ino.bin`

### 3. Nahraj firmware
```bash
/tmp/wlink-macos-arm64/wlink flash --chip CH32V003 --speed low \
  -e -a 0x08000000 /tmp/navlights_v3_build/NavLights_v3.ino.bin
```

### 4. Ověř flash (volitelné)
```bash
/tmp/wlink-macos-arm64/wlink dump --chip CH32V003 --speed low \
  -o /tmp/dump.bin 0x08000000 32
xxd /tmp/dump.bin
xxd -l 32 /tmp/navlights_v3_build/NavLights_v3.ino.bin
```
Prvních 32 bajtů by mělo souhlasit.

## Pinout NavLights_v3 na V1772

| Pin | Funkce |
|---|---|
| PC0 | Tlačítko BOOT → MODE (každý stisk = další mód: presety → TEST → OFF) |
| PC1 | TM1814 Levé poziční |
| PC2 | TM1814 Pravé poziční |
| PC3 | TM1814 Tail beacon |
| PC4 | TM1814 Down beacon |
| PD2 | Spínač A – poziční (GPIO: HIGH = OFF, LOW/nezapojeno = ON) |
| PD3 | Spínač B – strobe/beacon (GPIO: HIGH = OFF, LOW/nezapojeno = ON) |
| PD1 | SWIO – **programování, firmware nepoužívá** |

## Troubleshooting

| Příznak | Příčina | Řešení |
|---|---|---|
| `nothing connected to linker` / `link error` | Špatné zapojení, chybí GND, nebo deska nemá napájení | Zkontroluj GND → G, 3V3 → V, SWDIO → SWD; ověř zelenou LED |
| `protocol error: 0x55` | Stejné jako výše | Zkontroluj GND a napájení |
| Obě LED trvale svítí, SWD neodpoví ani po zapnutí | Pin nad VDD (5 V na PD1/PD2/PD3 při 3,3 V) – čip poškozen | Zkontroluj, jestli čip hřeje; vyměň CH32V003F4P6 |
| Trvalý zkrat V–G | Čip zničen (vnitřní zkrat VDD–GND) | Vyměň CH32V003F4P6 |
| Firmware nefunguje po nahrání | PD1/SWIO použitý jako GPIO | Použij `wlink erase --method power-off` nebo připoj NRST a zkus `--method pin-rst` |
| Programátor nevidí desku | USB-C na V1772 připojený | Odpoj USB-C, nechej jen programátor |

## Poznámky

- Firmware **nepoužívá PD1/SWIO**, programování zůstává vždy dostupné.
- Indikace módu je na TM1814: po přepnutí bliknou všechna světla modře N× (preset N), pak běží preset.
  TEST hned spustí self-test ve smyčce (řetězce postupně modře, 3× modrá/zelená/červená, bílý strobe), OFF hned zhasne. Barva a časy: `IND_*` v `config.h`.
- CH32V003 nemá hardwarové USB – deska se v `ioreg` neukáže, dokud na ni nenahraješ firmware s software USB (např. rv003usb).
- Pro produkční použití zvaž externí napájení 5 V / BEC pro TM1814 LED řetězce.
