/*
 * outputs.h - parallel TM1814 driver for CH32V003 (TIM1 + DMA1, zero CPU while shifting).
 *
 * All four chains (PC1..PC4) are clocked out simultaneously. One bit = 60 TIM1
 * ticks @ 48 MHz = 1.25 us. TM1814 is inverted (idle HIGH), so per bit:
 *   UPDATE t=0   DMA1_CH5: GPIOC->BCR  = OUT_MASK  -> all lines LOW
 *   CC1    t=17  DMA1_CH2: GPIOC->BSHR = buf[i]    -> lines sending '0' go HIGH (0.35 us LOW)
 *   CC2    t=35  DMA1_CH3: GPIOC->BSHR = OUT_MASK  -> all lines HIGH            (0.73 us LOW = '1')
 *
 * Usage: outSet() per chain, then outShow() every loop. outShow() is
 * non-blocking: it only encodes + starts DMA when the colours changed (or a
 * keep-alive is due) and the previous frame + reset gap has finished.
 */
#pragma once
#include <Arduino.h>
#include "config.h"

#ifndef CH32V00x
#error Select WCH CH32V003F4 EVT
#endif

// Chains may differ in length: every chain gets OUT_N chips of data. A TM1814
// passes data it does not consume to DOUT, so a shorter chain just drops the rest.
#define OUT_MAX2(a, b)   ((a) > (b) ? (a) : (b))
#define OUT_N            OUT_MAX2(OUT_MAX2(N_OUT0, N_OUT1), OUT_MAX2(N_OUT2, N_OUT3))
static_assert(NUM_CHIPS == 4 && N_OUT0 > 0 && N_OUT1 > 0 && N_OUT2 > 0 && N_OUT3 > 0,
              "Four chains with at least one chip each");
static_assert(CURRENT_MA >= 6.5f && CURRENT_MA <= 38.0f, "Invalid TM1814 current");

#define OUT_MASK         0x1E                         // PC1..PC4
#define OUT_HDR_BITS     64                           // 4x current byte + 4x complement
#define OUT_BITS         (OUT_HDR_BITS + 32 * OUT_N)
#define OUT_FRAME_US     ((OUT_BITS * 5 + 3) / 4)     // 1.25 us per bit
#define OUT_RESET_US     300                          // idle HIGH between frames
#define OUT_KEEPALIVE_MS 100                          // resend unchanged frame (glitch recovery)

static_assert(OUT_FRAME_US + OUT_RESET_US < 60000, "Chain too long for 16-bit timing");

// One byte per bit slot: set bits = lines that send '0'. DMA zero-extends to
// the 16-bit BSHR write (MSIZE=8, PSIZE=16), so the buffer is half the size.
static uint8_t  outBuf[OUT_BITS];
static uint16_t outMask16 = OUT_MASK;                 // DMA source for CH5/CH3 (RAM)

static uint8_t  outPx[NUM_CHIPS][4];                  // wanted R,G,B,W per chain
static uint8_t  outSent[NUM_CHIPS][4];                // last frame on the wire
static bool     outBusy;                              // DMA started, not yet cleaned up
static bool     outGap;                               // waiting for reset gap
static uint16_t outStartUs;                           // TIM2 (1 MHz) at frame start
static uint32_t outStartMs;
static uint32_t outLastMs;

static inline void outSet(uint8_t c, uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
    uint8_t* p = outPx[c];
    p[0] = r; p[1] = g; p[2] = b; p[3] = w;
}

static inline void outClear() { memset(outPx, 0, sizeof(outPx)); }

static void beginOutputs()
{
    // TIM2: free-running 1 MHz microsecond counter (frame/reset timing).
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    TIM2->PSC = SystemCoreClock / 1000000 - 1;
    TIM2->ATRLR = 0xffff;
    TIM2->SWEVGR = TIM_EventSource_Update;
    TIM2->CTLR1 = TIM_CEN;

    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1 | RCC_APB2Periph_GPIOC, ENABLE);
    GPIOC->BSHR = OUT_MASK;                           // idle HIGH before enabling outputs
    GPIO_InitTypeDef pins = {};
    pins.GPIO_Pin = OUT_MASK;
    pins.GPIO_Mode = GPIO_Mode_Out_PP;
    pins.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &pins);

    // Constant-current header, MSB first: 4x code, then 4x ~code. Same on all chains.
    constexpr uint8_t code = (CURRENT_MA - 6.5f) * 2 + 0.5f;
    for (uint8_t i = 0; i < 32; ++i) {
        uint8_t zero = (code & (0x80 >> (i & 7))) ? 0 : OUT_MASK;
        outBuf[i] = zero;
        outBuf[i + 32] = zero ^ OUT_MASK;
    }

    TIM1->ATRLR = 59;
    TIM1->CH1CVR = 17;
    TIM1->CH2CVR = 35;
    TIM1->SWEVGR = TIM_EventSource_Update;
    TIM1->DMAINTENR = TIM_DMA_Update | TIM_DMA_CC1 | TIM_DMA_CC2;
    DMA1_Channel5->PADDR = (uint32_t)&GPIOC->BCR;
    DMA1_Channel5->MADDR = (uint32_t)&outMask16;
    DMA1_Channel2->PADDR = (uint32_t)&GPIOC->BSHR;
    DMA1_Channel2->MADDR = (uint32_t)outBuf;
    DMA1_Channel3->PADDR = (uint32_t)&GPIOC->BSHR;
    DMA1_Channel3->MADDR = (uint32_t)&outMask16;

    memset(outSent, 0xFF, sizeof(outSent));           // force first frame
    outStartUs = TIM2->CNT - (OUT_FRAME_US + OUT_RESET_US);
    outStartMs = millis();
}

// true when a new frame may start (previous frame shifted out + reset gap elapsed)
static bool outReady()
{
    if (outBusy) {
        if (!(DMA1->INTFR & DMA1_FLAG_TC3)) return false;
        // Last CC2 write done -> lines are HIGH. Stop TIM1 so no more DMA requests.
        TIM1->CTLR1 = 0;
        DMA1_Channel5->CFGR = 0;
        DMA1_Channel2->CFGR = 0;
        DMA1_Channel3->CFGR = 0;
        outBusy = false;
        outGap = true;
    }
    if (outGap) {
        // 16-bit us counter wraps after 65 ms; the millis() term covers long stalls.
        if (uint16_t(TIM2->CNT - outStartUs) < OUT_FRAME_US + OUT_RESET_US &&
            millis() - outStartMs < 2 + (OUT_FRAME_US + OUT_RESET_US) / 1000)
            return false;
        outGap = false;
    }
    return true;
}

// Transpose 4 chains x 32 bits into bit slots (wire order W,R,G,B, MSB first).
static void outEncode()
{
    static const uint8_t wireCh[4] = {3, 0, 1, 2};
    uint8_t* p = outBuf + OUT_HDR_BITS;
    for (uint8_t k = 0; k < 4; ++k) {
        uint8_t ch = wireCh[k];
        // inverted: a set bit in nX means "send 0" on that chain
        uint8_t n0 = ~outPx[0][ch], n1 = ~outPx[1][ch], n2 = ~outPx[2][ch], n3 = ~outPx[3][ch];
        for (uint8_t i = 0; i < 8; ++i) {
            *p++ = ((n0 >> 6) & 0x02) | ((n1 >> 5) & 0x04) |
                   ((n2 >> 4) & 0x08) | ((n3 >> 3) & 0x10);
            n0 <<= 1; n1 <<= 1; n2 <<= 1; n3 <<= 1;
        }
    }
    // every LED in a chain shows the same colour: replicate the 32 slots
    for (uint8_t n = 1; n < OUT_N; ++n)
        memcpy(outBuf + OUT_HDR_BITS + 32 * n, outBuf + OUT_HDR_BITS, 32);
}

static void outKick()
{
    constexpr uint32_t base = DMA_DIR_PeripheralDST | DMA_Priority_VeryHigh |
                              DMA_PeripheralDataSize_HalfWord | DMA_CFGR1_EN;
    DMA1->INTFCR = DMA1_FLAG_GL5 | DMA1_FLAG_GL2 | DMA1_FLAG_GL3;
    DMA1_Channel5->CNTR = OUT_BITS;
    DMA1_Channel2->CNTR = OUT_BITS;
    DMA1_Channel3->CNTR = OUT_BITS;
    asm volatile("" ::: "memory");
    DMA1_Channel5->CFGR = base | DMA_MemoryDataSize_HalfWord;
    DMA1_Channel2->CFGR = base | DMA_MemoryDataSize_Byte | DMA_MemoryInc_Enable;
    DMA1_Channel3->CFGR = base | DMA_MemoryDataSize_HalfWord;
    outStartUs = TIM2->CNT;
    outStartMs = millis();
    TIM1->CNT = 59;               // first event must be UPDATE (all LOW), not a compare
    TIM1->CTLR1 = TIM_CEN;
    outBusy = true;
}

// Send outPx if it changed or keep-alive is due. Returns true if a frame was started.
static bool outShow(bool force = false)
{
    uint32_t ms = millis();
    bool changed = memcmp(outPx, outSent, sizeof(outPx)) != 0;
    if (!force && !changed && ms - outLastMs < OUT_KEEPALIVE_MS) return false;
    if (!outReady()) return false;    // retried on next call
    if (changed) {
        outEncode();
        memcpy(outSent, outPx, sizeof(outPx));
    }
    outKick();
    outLastMs = ms;
    return true;
}

// Blocking helper for start-up / test sequences: keep frames flowing for `ms`.
static void outHold(uint32_t ms)
{
    uint32_t start = millis();
    do outShow(); while (millis() - start < ms);
}
