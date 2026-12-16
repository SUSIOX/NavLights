/*
 * NavLights v3 - V1772 / CH32V003F4P6
 *
 * Inputs : PD2 = switch A (position), PD3 = switch B (strobe/beacon) - plain ON/OFF GPIO
 *          PC0 = BOOT button (press = next mode)
 * Mode indication on the lights: preset N = N blue blinks, then the preset runs.
 *          TEST loops the self-test sequence, OFF goes dark. PD1 is SWD only.
 * Modes  : AIRMOBIS -> BOEING -> AIRBUS -> FIGHTER -> LANDING -> TEST -> OFF -> ...
 * Outputs: 4x TM1814 chains on PC1..PC4 (outputs.h, TIM1 + DMA)
 */
#include "engine.h"
#include "config.h"
#include "v1772.h"
#include "outputs.h"

// self-test white strobe cadence
#define SELFTEST_FLASHES    3
#define SELFTEST_PERIOD_MS  800

static uint8_t  mode = DEFAULT_PRESET;
static uint32_t modeAt;                 // millis() of last mode change (indication phase)
static uint8_t swMask;                  // debounced SW_A_BIT | SW_B_BIT

// ---------------------------------------------------------------------------
// inputs
// ---------------------------------------------------------------------------
// read once per ms, so digitalRead() cost is irrelevant
static uint8_t readSwitches()
{
    uint8_t m = 0;
    // fail-safe: external device holds HIGH = OFF. If it dies (LOW or
    // floating, pulled down) the switch reads ON and the lights come on.
    if (digitalRead(PIN_SW_A) == LOW) m |= SW_A_BIT;
    if (digitalRead(PIN_SW_B) == LOW) m |= SW_B_BIT;
    return m;
}

static inline bool btnPressed()
{
    return digitalRead(PIN_MODE_BTN) == (BTN_ACTIVE_HIGH ? HIGH : LOW);
}

static void beginInputs()
{
    pinMode(PIN_SW_A, INPUT_PULLDOWN);     // unconnected / dead driver reads ON
    pinMode(PIN_SW_B, INPUT_PULLDOWN);
    pinMode(PIN_MODE_BTN, BTN_ACTIVE_HIGH ? INPUT_PULLDOWN : INPUT_PULLUP);
    delay(2);
    swMask = readSwitches();
}

// called once per ms
static void pollInputs(uint32_t now)
{
    // switches: accept a new state once it has been stable for SW_DEBOUNCE_MS
    static uint8_t  swRaw;
    static uint32_t swAt;
    uint8_t s = readSwitches();
    if (s != swRaw) { swRaw = s; swAt = now; }
    else if (s != swMask && now - swAt >= SW_DEBOUNCE_MS) swMask = s;

    // button: next mode on a debounced press edge
    static bool     btnRaw, btnState;
    static uint32_t btnAt;
    bool b = btnPressed();
    if (b != btnRaw) { btnRaw = b; btnAt = now; }
    else if (b != btnState && now - btnAt >= BTN_DEBOUNCE_MS) {
        btnState = b;
        if (b) { mode = (mode + 1) % NUM_MODES; modeAt = now; }
    }
}

// ---------------------------------------------------------------------------
// rendering
// ---------------------------------------------------------------------------
// apply per-output channel remap (wiring), then stage for the driver
static void fillOut(uint8_t c, uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
    uint8_t v[4] = {r, g, b, w};
    const uint8_t* m = OUT_CHMAP[c];
    outSet(c, v[pgm_read_byte(&m[0])], v[pgm_read_byte(&m[1])],
              v[pgm_read_byte(&m[2])], v[pgm_read_byte(&m[3])]);
}

static void fillAll(uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
    for (uint8_t c = 0; c < NUM_CHIPS; c++) fillOut(c, r, g, b, w);
}

// Self-test sequence (as NavLights_test), stateless so TEST mode stays
// responsive to the button:
//   0    .. 1000 ms  chains light up blue one by one (identifies PC1..PC4)
//   1000 .. 3700 ms  3x blue, 3x green, 3x red (150 ms on / 150 ms off)
//   3700 .. 5200 ms  white strobe, all channels (3 flashes per 800 ms)
#define ST_CHAIN_MS   250
#define ST_BLINK_MS   150
#define ST_PROG_MS    (NUM_CHIPS * ST_CHAIN_MS)
#define ST_COLOR_MS   (3 * 3 * 2 * ST_BLINK_MS)
#define ST_STROBE_MS  1500
#define ST_LEN_MS     (ST_PROG_MS + ST_COLOR_MS + ST_STROBE_MS)

static void selfTestFrame(uint32_t t)
{
    outClear();
    if (t < ST_PROG_MS) {
        for (uint8_t i = 0; i <= t / ST_CHAIN_MS; i++) fillOut(i, 0, 0, 255, 0);
        return;
    }
    t -= ST_PROG_MS;
    if (t < ST_COLOR_MS) {
        if ((t / ST_BLINK_MS) & 1) return;             // off half of each blink
        switch (t / (3 * 2 * ST_BLINK_MS)) {
            case 0:  fillAll(0, 0, 255, 0); break;     // blue
            case 1:  fillAll(0, 255, 0, 0); break;     // green
            default: fillAll(255, 0, 0, 0); break;     // red
        }
        return;
    }
    t -= ST_COLOR_MS;
    if (timedSlot(t, SELFTEST_FLASHES, SELFTEST_PERIOD_MS, 60, 140))
        fillAll(255, 255, 255, 255);
}

// preset N (index N-1): N blinks + pause, then the preset itself
static bool renderIndication(uint32_t now)
{
    if (mode >= NUM_PRESETS) return false;
    constexpr uint16_t slot = IND_ON_MS + IND_OFF_MS;
    uint16_t len = (mode + 1) * slot + IND_PAUSE_MS;
    uint32_t t = now - modeAt;
    if (t >= len) return false;
    if (timedSlot(t, mode + 1, len, IND_ON_MS, IND_OFF_MS)) fillAll(IND_R, IND_G, IND_B, IND_W);
    else outClear();
    return true;
}

static void render(uint32_t now)
{
    if (renderIndication(now)) return;
    if (mode < NUM_PRESETS) {
        uint8_t v[4];
        for (uint8_t c = 0; c < NUM_CHIPS; c++) {
            resolve_chip(PRESETS[mode][c], swMask, now, v);
            fillOut(c, v[0], v[1], v[2], v[3]);
        }
    } else if (mode == MODE_TEST) {
        selfTestFrame((now - modeAt) % ST_LEN_MS);     // looped self-test, switches ignored
    } else {
        outClear();                                    // MODE_OFF
    }
}

// boot self-test, played once (blocking) - same sequence as TEST mode
static void selfTest()
{
    uint32_t start = millis(), t;
    while ((t = millis() - start) < ST_LEN_MS) {
        selfTestFrame(t);
        outShow();
    }
    outClear();
    outHold(1);
}

// ---------------------------------------------------------------------------
void setup()
{
    // WCH 1.0.4 leaves the CPU on 24 MHz HSI if the EVT crystal is absent.
    if ((RCC->CFGR0 & RCC_SWS) == RCC_SWS_HSI) {
        FLASH->ACTLR |= FLASH_ACTLR_LATENCY_1;
        RCC->CFGR0 &= ~RCC_PLLSRC;
        RCC->CTLR |= RCC_PLLON;
        while (!(RCC->CTLR & RCC_PLLRDY)) {}
        RCC->CFGR0 = (RCC->CFGR0 & ~RCC_SW) | RCC_SW_PLL;
        while ((RCC->CFGR0 & RCC_SWS) != RCC_SWS_PLL) {}
        SystemCoreClockUpdate();
        SysTick->CMP = SystemCoreClock / 1000 - 1;
    }
    beginInputs();
    beginOutputs();
    selfTest();
    modeAt = millis();      // show the start-up mode (1 blink = AIRMOBIS)
}

void loop()
{
    // Evaluate once per millisecond: effects have 1 ms resolution, and RV32EC
    // has no divider, so spinning resolve_chip() would only burn cycles.
    static uint32_t lastMs;
    uint32_t now = millis();
    if (now == lastMs) return;
    lastMs = now;

    pollInputs(now);
    render(now);
    outShow();          // sends only on change (or keep-alive), never blocks

}
