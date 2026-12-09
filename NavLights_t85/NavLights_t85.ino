/*
 * NavLights_t85.ino
 *
 * Port of NavLights_2016 (ATmega328) for Pro Micro (ATmega32U4) + Pixhawk AUX PWM input.
 *
 * Pinout (Pro Micro):
 *   D8  (PB4/PCINT4) - PWM_IN from Pixhawk/Cube AUX6 (1000-2000 us, 50 Hz)
 *                      + test button to GND (cycles modes when no PWM)
 *   D6  (PD7)        - WS2812B DIN via 330 ohm resistor
 *   D9  (PB5)        - TM1814 DIN (1x RGBW chip, mirrors mode color)
 *   D5  (PC6, HW PWM)- MOSFET gate -> J4 LED output, ~1A (strobe/beacon)
 *
 * RC switch decoding: single channel PWM split into bands -> ledMode.
 *   < 1150 us .... OFF
 *   1150-1350 ... MODE 1  standard nav (WS2812 red/green breathe + tail strobe on J4)
 *   1350-1550 ... MODE 3  taxi (L/R alternate)
 *   1550-1750 ... MODE 4  full alarm strobe
 *   1750-1900 ... MODE 5  solid blue
 *   > 1900 ...... MODE 6  beacon pulse on J4 MOSFET
 *   (adjust bands to taste; failsafe/no signal -> hold last mode)
 */

#include <FastLED.h>

#define NUM_LEDS     10         // 2x 5 ks WS2812: [0-4] left/red, [5-9] right/green
#define HALF_LEDS    5
#define LED_DT       6          // D6 = DIN
#define LED_TYPE     WS2812B
#define COLOR_ORDER  GRB

#define TM1814_DT    9          // D9 = PB5, TM1814 DIN (1x RGBW chip)

#define PWM_IN_PIN   8          // D8 = PB4/PCINT4
#define LED2_PIN     5          // D5 = PC6, HW PWM -> Q1 gate (J4 output)

struct CRGB leds[NUM_LEDS];

int  ledMode  = 1;                    // TEST: start in nav mode without PWM
int  lastMode = -1;
uint8_t max_bright = 255;

unsigned long last_frame_ms = 0;      // last valid PWM frame time

// ---- PWM capture via pin-change interrupt on PB3 ----
volatile uint16_t pwm_us = 0;
volatile uint32_t pwm_start = 0;
volatile uint8_t  pwm_new  = 0;

ISR(PCINT0_vect)
{
    if (PINB & _BV(PINB4)) {            // rising edge
        pwm_start = micros();
    } else {                            // falling edge
        uint32_t w = micros() - pwm_start;
        if (w >= 500 && w <= 2500) {
            pwm_us  = (uint16_t)w;
            pwm_new = 1;
        }
    }
}

// ---- non-blocking strobe for J4 MOSFET output ----
unsigned long strobe_prev   = 0;
uint8_t  strobe_phase = 0;              // 0=idle wait, 1=on, 2=off gap
uint8_t  strobe_count = 0;
uint8_t  strobe_active = 0;

void strobeStart(uint8_t flashes)
{
    strobe_count  = flashes;
    strobe_phase  = 1;
    strobe_prev   = millis();
    digitalWrite(LED2_PIN, HIGH);
}

void strobeUpdate()
{
    if (!strobe_phase) return;
    unsigned long now = millis();
    if (strobe_phase == 1 && now - strobe_prev >= 60) {          // ON 60 ms
        digitalWrite(LED2_PIN, LOW);
        strobe_prev = now;
        strobe_phase = (--strobe_count == 0) ? 0 : 2;
    }
    else if (strobe_phase == 2 && now - strobe_prev >= 140) {    // gap 140 ms
        digitalWrite(LED2_PIN, HIGH);
        strobe_prev = now;
        strobe_phase = 1;
    }
}

// ---- beacon: sine pulse on J4 via hardware PWM (D5) ----
void beaconUpdate()
{
    analogWrite(LED2_PIN, beatsin8(30, 0, 255));
}

void change_mode(int newMode)
{
    if (newMode == lastMode) return;
    fill_solid(leds, NUM_LEDS, CRGB(0,0,0));
    FastLED.show();
    digitalWrite(LED2_PIN, LOW);
    strobe_phase = 0;
    lastMode = ledMode = newMode;
}

// ---- TM1814 single-chip driver (bit-bang, ~800 kHz, GRBW order) ----
void tm1814_show(uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
    uint8_t data[4] = {g, r, b, w};
    const uint8_t mask = _BV(PORTB5);          // D9 = PB5
    uint8_t oldSREG = SREG;
    cli();
    for (uint8_t i = 0; i < 32; i++) {
        uint8_t bit = data[i >> 3] & (0x80 >> (i & 7));
        PORTB |= mask;
        if (bit) {                                     // T1H ~0.9 us
            asm volatile("nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop");
        }                                              // T0H ~0.35 us falls through
        PORTB &= ~mask;
        asm volatile("nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop");  // low pad
    }
    SREG = oldSREG;
    delayMicroseconds(80);                             // reset/latch
}

// ---- startup self-test: sweep WS2812 colors + flash J4 ----
void selfTest()
{
    const CRGB cols[] = {CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::White};
    for (uint8_t i = 0; i < 4; i++) {
        fill_solid(leds, NUM_LEDS, cols[i]);
        tm1814_show(cols[i].r, cols[i].g, cols[i].b, 0);
        FastLED.show();
        delay(400);
    }
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
    for (uint8_t i = 0; i < 3; i++) {
        digitalWrite(LED2_PIN, HIGH); delay(80);
        digitalWrite(LED2_PIN, LOW);  delay(150);
    }
}

// ---- button test: button PB3 -> GND, cycles modes when no PWM signal ----
void buttonUpdate()
{
    static uint8_t prev = 1;
    static unsigned long t = 0;
    if (millis() - last_frame_ms < 500) return;     // PWM active -> ignore button
    uint8_t b = PINB & _BV(PINB4);                  // pull-up: pressed = LOW
    if (!b && prev && millis() - t > 50) {          // debounced press
        change_mode((ledMode + 1) % 7);
        t = millis();
    }
    prev = b;
}

void setup()
{
    pinMode(LED2_PIN, OUTPUT);
    digitalWrite(LED2_PIN, LOW);
    pinMode(PWM_IN_PIN, INPUT_PULLUP);

    // PCINT on PB4 (D8 = PCINT4)
    PCICR  |= _BV(PCIE0);
    PCMSK0 |= _BV(PCINT4);
    sei();

    FastLED.addLeds<LED_TYPE, LED_DT, COLOR_ORDER>(leds, NUM_LEDS);
    pinMode(TM1814_DT, OUTPUT);
    digitalWrite(TM1814_DT, LOW);
    FastLED.setBrightness(max_bright);
    fill_solid(leds, NUM_LEDS, CRGB(0,0,0));
    FastLED.show();

    selfTest();
}

void loop()
{
    strobeUpdate();
    buttonUpdate();

    // TM1814 mirrors the mode color (left half), one frame lag is invisible
    tm1814_show(leds[0].r, leds[0].g, leds[0].b, 0);

    uint16_t us;
    if (pwm_new) { pwm_new = 0; us = pwm_us; last_frame_ms = millis(); }
    else us = 0;                                  // no new frame -> hold last mode

    if (us) {
        if      (us < 1150) change_mode(0);
        else if (us < 1350) change_mode(1);
        else if (us < 1550) change_mode(3);
        else if (us < 1750) change_mode(4);
        else if (us < 1900) change_mode(5);
        else                change_mode(6);
    }

    switch (ledMode) {
        case 0: break;                                             // all off
        case 1:                                                    // nav: sinus breathe + strobe every 1.5 s
            {
                uint8_t x = beatsin8(25, 0, 255);
                fill_solid(leds, HALF_LEDS, CRGB(x, 0, 0));        // left red
                fill_solid(leds + HALF_LEDS, HALF_LEDS, CRGB(0, x, 0)); // right green
                FastLED.show();
                static unsigned long st_t = 0;
                if (millis() - st_t > 1500) { st_t = millis(); strobeStart(5); }
            }
            break;
        case 3:                                                    // taxi L/R alternate
            {
                uint8_t x = beatsin8(22, 0, 255);
                fill_solid(leds, HALF_LEDS, CRGB(x, 0, 0));
                fill_solid(leds + HALF_LEDS, HALF_LEDS, CRGB(0, 255 - x, 0));
                FastLED.show();
            }
            break;
        case 4:                                                    // alarm: fast strobe + white flash
            {
                static unsigned long st_t = 0;
                if (millis() - st_t > 800) { st_t = millis(); strobeStart(3); }
                uint8_t x = beatsin8(60, 0, 255);
                fill_solid(leds, NUM_LEDS, CRGB(x, x, x));
                FastLED.show();
            }
            break;
        case 5:                                                    // solid blue
            fill_solid(leds, NUM_LEDS, CRGB(0, 0, 255));
            FastLED.show();
            break;
        case 6:                                                    // beacon on J4
            beaconUpdate();
            break;
    }
}
